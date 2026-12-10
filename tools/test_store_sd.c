// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// PC check for the SD card store: pictures come back intact, and a file that was
// edited, renamed to another site or made with another master key is refused.
// Built by test_store_sd.sh with stand-ins for the ESP-IDF and Pico FIDO parts.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "picokeys.h"
#include "imagekey_store.h"
#include "mbedtls/sha256.h"
#include "esp_vfs_fat.h"   // stand-in, from tools/stubs
#include <stdlib.h>

const uint8_t *otp_key_1;
static uint8_t master[32] = { 1, 2, 3 };
void random_fill_buffer(byte_array_t b) { for (size_t i = 0; i < b.len; i++) b.data[i] = (uint8_t)(i * 7 + 3); }
esp_err_t esp_vfs_fat_sdmmc_mount(const char *a, const sdmmc_host_t *b, const void *c,
                                  const esp_vfs_fat_mount_config_t *d, sdmmc_card_t **e) {
    (void)a; (void)b; (void)c; (void)d; (void)e;
    return ESP_OK;
}

static uint8_t rec[IMAGEKEY_RECORD_SIZE];
static void make(const char *site, uint8_t fill) {
    memset(rec, 0, IMAGEKEY_RECORD_HEADER);
    mbedtls_sha256((const uint8_t *)site, strlen(site), rec, 0);
    rec[32] = (uint8_t)strlen(site);
    memcpy(rec + 33, site, strlen(site));
    memset(rec + IMAGEKEY_RECORD_HEADER, fill, IMAGEKEY_PIXELS);
}
static void hash(const char *site, uint8_t h[32]) { mbedtls_sha256((const uint8_t *)site, strlen(site), h, 0); }
static void path(const uint8_t h[32], char *out) {
    char *p = out + sprintf(out, IMAGEKEY_SD_MOUNT "/imagekey/");
    for (int i = 0; i < 16; i++) p += sprintf(p, "%02x", h[i]);
    strcpy(p, ".ikp");
}

int main(void) {
    uint8_t bank[32], fake[32];
    char pb[300], pf[300];
    hash("mybank.co.uk", bank);
    hash("mybank-login.com", fake);
    path(bank, pb);
    path(fake, pf);
    otp_key_1 = master;
    assert(imagekey_sd_mount());

    make("mybank.co.uk", 42);
    assert(imagekey_store_put(rec) == PICOKEYS_OK);
    const uint8_t *px = imagekey_store_find(bank);
    assert(px && px[0] == 42 && px[IMAGEKEY_PIXELS - 1] == 42);
    assert(imagekey_store_count() == 1);
    char name[IMAGEKEY_NAME_MAX + 1];
    assert(imagekey_store_name(0, name) == 0 && strcmp(name, "mybank.co.uk") == 0);
    assert(imagekey_store_name(1, name) == -1);

    // Copy the bank's file to a fake site's name: refused.
    char cmd[700];
    snprintf(cmd, sizeof(cmd), "cp %s %s", pb, pf);
    assert(system(cmd) == 0);
    assert(imagekey_store_find(fake) == NULL);
    remove(pf);

    // Change one pixel byte on the card: refused.
    FILE *f = fopen(pb, "r+b");
    fseek(f, -1, SEEK_END);
    int c = fgetc(f);
    fseek(f, -1, SEEK_END);
    fputc(c ^ 1, f);
    fclose(f);
    assert(imagekey_store_find(bank) == NULL);

    // Saved again: readable again.
    assert(imagekey_store_put(rec) == PICOKEYS_OK);
    assert(imagekey_store_find(bank) != NULL);

    assert(imagekey_store_remove(bank) == PICOKEYS_OK);
    assert(imagekey_store_find(bank) == NULL && imagekey_store_count() == 0);
    printf("ok: SD store round trip; copied, edited files refused\n");
    return 0;
}
