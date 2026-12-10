// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// Host test for src/imagekey_se.c with a fake ATECC608 on a fake I2C bus.
// Build: see tools/test_se.sh
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "imagekey_se.h"
#include "mbedtls/hkdf.h"
#include "mbedtls/md.h"

static uint8_t last_cmd[80];
static size_t last_len;
static int state;           // 0 asleep, 1 just woken, 2 command done
static bool chip_present = true;
static const uint8_t fake_secret[32] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
                                         17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32 };

bool se_open(void) { return true; }
void se_wake_pulse(void) { if (chip_present) state = 1; }
void se_delay_ms(uint32_t ms) { (void)ms; }
bool se_write(const uint8_t *b, size_t n) {
    if (!chip_present) return false;
    memcpy(last_cmd, b, n);
    last_len = n;
    if (b[0] == 0x03) state = 2;
    if (b[0] == 0x01) state = 0;
    return true;
}
bool se_read(uint8_t *b, size_t n) {
    if (!chip_present || state == 0) return false;
    if (state == 1) {
        assert(n == 4);
        memcpy(b, (const uint8_t[]){ 0x04, 0x11, 0x33, 0x43 }, 4);
        return true;
    }
    // ECDH: check the packet, answer with count + 32 bytes + CRC
    assert(last_cmd[1] == 7 + 64 && last_cmd[2] == 0x43 && last_cmd[3] == 0x0C && last_cmd[4] == 2 && last_cmd[5] == 0);
    uint8_t crc[2];
    imagekey_se_crc(last_cmd + 1, 5 + 64, crc);
    assert(crc[0] == last_cmd[70] && crc[1] == last_cmd[71]);
    assert(n == 35);
    b[0] = 35;
    memcpy(b + 1, fake_secret, 32);
    imagekey_se_crc(b, 33, b + 33);
    return true;
}

int main(void) {
#ifdef NO_CHIP
    chip_present = false;
    assert(!imagekey_se_init() && !imagekey_se_ready());
    puts("test_se (no chip): passed");
    return 0;
#endif
    uint8_t crc[2];
    imagekey_se_crc((const uint8_t[]){ 0x04, 0x11 }, 2, crc);   // the chip's own wake answer
    assert(crc[0] == 0x33 && crc[1] == 0x43);

    uint8_t pkt[16];
    size_t n = imagekey_se_packet(pkt, 0x30, 0x00, 0x0000, NULL, 0);   // Info, revision
    assert(n == 8 && pkt[0] == 0x03 && pkt[1] == 7 && pkt[2] == 0x30);

    assert(imagekey_se_init() && imagekey_se_ready());
    assert(last_cmd[0] == 0x01 && last_len == 1);   // put back to sleep afterwards

    uint8_t board_key[32];
    memset(board_key, 0xAB, sizeof(board_key));
    const uint8_t *k = board_key;
    picokeys_otp_key_hook(&k);
    uint8_t want[32];
    static const char info[] = "ImageKey SE master v1";
    assert(mbedtls_hkdf(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), fake_secret, 32, board_key, 32,
                        (const uint8_t *)info, sizeof(info) - 1, want, 32) == 0);
    assert(k != board_key && memcmp(k, want, 32) == 0);

    const uint8_t *none = NULL;      // no board key: left alone
    picokeys_otp_key_hook(&none);
    assert(none == NULL);
    puts("test_se: all passed");
    return 0;
}
