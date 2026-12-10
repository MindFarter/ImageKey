// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// ImageKey: owners' pictures on the micro SD card (ESP32-S3-LCD-1.47), as many as the
// card holds. Used instead of imagekey_store.c on boards with an SD slot.
//
// A card can be taken out and changed, so every file is encrypted and authenticated
// (AES-256-GCM) with a key derived from Pico FIDO's master key. The site name is part
// of the authenticated data and must hash to the site asked for: a file copied or
// renamed to another site, edited, or made on another key is refused, and that site
// just shows its own pattern.
#include "imagekey_store.h"

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "picokeys.h"
#include "otp.h"
#include "random.h"
#include "mbedtls/gcm.h"
#include "mbedtls/hkdf.h"
#include "mbedtls/sha256.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/sdmmc_host.h"

#ifndef IMAGEKEY_SD_MOUNT
#define IMAGEKEY_SD_MOUNT "/sdcard"
#endif
#define MOUNT IMAGEKEY_SD_MOUNT
#define DIR_PATH MOUNT "/imagekey"

// File: "IKP1", name length, name (64, zero padded), IV, tag, encrypted pixels.
#define MAGIC "IKP1"
#define AAD_LEN (4 + 1 + IMAGEKEY_NAME_MAX)
#define IV_LEN 12
#define TAG_LEN 16
#define FILE_LEN (AAD_LEN + IV_LEN + TAG_LEN + IMAGEKEY_PIXELS)

static bool mounted;
static uint8_t key[32];
static bool have_key;
static uint8_t pixels[IMAGEKEY_PIXELS];   // the last picture found, decrypted
static uint8_t file_buf[FILE_LEN];

bool imagekey_sd_mount(void) {
    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
    slot.width = 4;   // Waveshare ESP32-S3-LCD-1.47 wiring
    slot.clk = 14;
    slot.cmd = 15;
    slot.d0 = 16;
    slot.d1 = 18;
    slot.d2 = 17;
    slot.d3 = 21;
    esp_vfs_fat_sdmmc_mount_config_t cfg = { .format_if_mount_failed = false, .max_files = 4 };
    sdmmc_card_t *card;
    mounted = esp_vfs_fat_sdmmc_mount(MOUNT, &host, &slot, &cfg, &card) == ESP_OK;
    if (mounted) mkdir(DIR_PATH, 0755);
    return mounted;
}

static bool get_key(void) {
    if (!have_key && otp_key_1) {
        static const char info[] = "ImageKey SD pictures v1";
        have_key = mbedtls_hkdf(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), NULL, 0, otp_key_1, 32,
                                (const uint8_t *)info, sizeof(info) - 1, key, sizeof(key)) == 0;
    }
    return mounted && have_key;
}

static void path_for(const uint8_t hash[32], char out[300]) {
    char *p = out + sprintf(out, DIR_PATH "/");
    for (int i = 0; i < 16; i++) p += sprintf(p, "%02x", hash[i]);
    strcpy(p, ".ikp");
}

// Reads and checks a whole file into file_buf; the name in it must hash to `hash`.
static bool load(const char *path, const uint8_t hash[32]) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    size_t n = fread(file_buf, 1, FILE_LEN, f);
    fclose(f);
    if (n != FILE_LEN || memcmp(file_buf, MAGIC, 4) || file_buf[4] < 1 || file_buf[4] > IMAGEKEY_NAME_MAX) return false;
    uint8_t h[32];
    mbedtls_sha256(file_buf + 5, file_buf[4], h, 0);
    return memcmp(h, hash, 32) == 0;
}

const uint8_t *imagekey_store_find(const uint8_t hash[32]) {
    char path[300];
    if (!get_key()) return NULL;
    path_for(hash, path);
    if (!load(path, hash)) return NULL;
    mbedtls_gcm_context gcm;
    mbedtls_gcm_init(&gcm);
    int r = mbedtls_gcm_setkey(&gcm, MBEDTLS_CIPHER_ID_AES, key, 256);
    if (r == 0) {
        r = mbedtls_gcm_auth_decrypt(&gcm, IMAGEKEY_PIXELS, file_buf + AAD_LEN, IV_LEN, file_buf, AAD_LEN,
                                     file_buf + AAD_LEN + IV_LEN, TAG_LEN,
                                     file_buf + AAD_LEN + IV_LEN + TAG_LEN, pixels);
    }
    mbedtls_gcm_free(&gcm);
    return r == 0 ? pixels : NULL;
}

int imagekey_store_put(const uint8_t *record) {
    char path[300], tmp[300];
    if (!get_key()) return PICOKEYS_ERR_FILE_NOT_FOUND;
    memset(file_buf, 0, AAD_LEN);
    memcpy(file_buf, MAGIC, 4);
    memcpy(file_buf + 4, record + 32, 1 + IMAGEKEY_NAME_MAX);   // length and name
    random_fill_buffer(BYTE_ARRAY(file_buf + AAD_LEN, IV_LEN));
    mbedtls_gcm_context gcm;
    mbedtls_gcm_init(&gcm);
    int r = mbedtls_gcm_setkey(&gcm, MBEDTLS_CIPHER_ID_AES, key, 256);
    if (r == 0) {
        r = mbedtls_gcm_crypt_and_tag(&gcm, MBEDTLS_GCM_ENCRYPT, IMAGEKEY_PIXELS, file_buf + AAD_LEN, IV_LEN,
                                      file_buf, AAD_LEN, record + IMAGEKEY_RECORD_HEADER,
                                      file_buf + AAD_LEN + IV_LEN + TAG_LEN, TAG_LEN, file_buf + AAD_LEN + IV_LEN);
    }
    mbedtls_gcm_free(&gcm);
    if (r != 0) return PICOKEYS_EXEC_ERROR;

    // Write a new file, then swap it in, so a pulled card never leaves half a picture.
    path_for(record, path);
    snprintf(tmp, sizeof(tmp), "%.*s.tmp", (int)(strlen(path) - 4), path);
    FILE *f = fopen(tmp, "wb");
    if (!f) return PICOKEYS_ERR_MEMORY_FATAL;
    bool ok = fwrite(file_buf, 1, FILE_LEN, f) == FILE_LEN;
    ok = fclose(f) == 0 && ok;
    if (ok) {
        remove(path);
        ok = rename(tmp, path) == 0;
    }
    if (!ok) remove(tmp);
    return ok ? PICOKEYS_OK : PICOKEYS_ERR_MEMORY_FATAL;
}

int imagekey_store_remove(const uint8_t hash[32]) {
    char path[300];
    if (!get_key()) return PICOKEYS_ERR_FILE_NOT_FOUND;
    path_for(hash, path);
    return remove(path) == 0 ? PICOKEYS_OK : PICOKEYS_ERR_FILE_NOT_FOUND;
}

// Walks the folder in its own order; `index` counts only real picture files.
static bool nth(uint16_t index, char name[IMAGEKEY_NAME_MAX + 1], uint16_t *count) {
    DIR *d = mounted ? opendir(DIR_PATH) : NULL;
    uint16_t n = 0;
    bool found = false;
    struct dirent *e;
    while (d && (e = readdir(d)) != NULL) {
        size_t len = strlen(e->d_name);
        if (len != 36 || strcmp(e->d_name + 32, ".ikp") != 0) continue;
        if (name && n == index) {
            char path[300];
            snprintf(path, sizeof(path), DIR_PATH "/%s", e->d_name);
            FILE *f = fopen(path, "rb");
            uint8_t hdr[AAD_LEN];
            found = f && fread(hdr, 1, AAD_LEN, f) == AAD_LEN && !memcmp(hdr, MAGIC, 4) &&
                    hdr[4] >= 1 && hdr[4] <= IMAGEKEY_NAME_MAX;
            if (f) fclose(f);
            if (found) {
                memcpy(name, hdr + 5, hdr[4]);
                name[hdr[4]] = 0;
            }
            break;
        }
        if (n < UINT16_MAX) n++;
    }
    if (d) closedir(d);
    if (count) *count = n;
    return found;
}

int imagekey_store_name(uint16_t index, char out[IMAGEKEY_NAME_MAX + 1]) {
    return nth(index, out, NULL) ? 0 : -1;
}

uint16_t imagekey_store_count(void) {
    uint16_t n = 0;
    nth(0, NULL, &n);
    return n;
}
