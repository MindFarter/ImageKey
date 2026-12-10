// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// ATECC608B-TNGTLS driver, just enough for ImageKey: wake, ECDH with slot 2, sleep.
// Packet format and CRC follow Microchip's ATECC608B datasheet (CryptoAuthLib does the same).
#include "imagekey_se.h"

#include <stdlib.h>
#include <string.h>
#include "mbedtls/hkdf.h"
#include "mbedtls/md.h"
#include "mbedtls/platform_util.h"

#define WORD_SLEEP   0x01
#define WORD_COMMAND 0x03
#define OP_ECDH      0x43
#define ECDH_MODE    0x0C    // private key from a slot, result returned in clear
#define ECDH_MS      60      // datasheet maximum execution time is 58 ms

// ---- I2C transport -------------------------------------------------------------
#if defined(ESP_PLATFORM)
#include "driver/i2c_master.h"
#include "esp_rom_sys.h"

static i2c_master_bus_handle_t bus;
static i2c_master_dev_handle_t dev;

static bool se_open(void) {
    if (dev) return true;
    i2c_master_bus_config_t bc = {
        .i2c_port = -1,                        // any free controller
        .sda_io_num = IMAGEKEY_SE_SDA,
        .scl_io_num = IMAGEKEY_SE_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,  // the Unit has its own pull-ups too
    };
    if (i2c_new_master_bus(&bc, &bus) != ESP_OK) return false;
    i2c_device_config_t dc = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = IMAGEKEY_SE_ADDR,
        .scl_speed_hz = 100000,                // 100 kHz: slow enough for the wake pulse
    };
    return i2c_master_bus_add_device(bus, &dc, &dev) == ESP_OK;
}
// Address 0x00 holds SDA low for 8 clocks (80 us at 100 kHz): the chip's wake pulse.
static void se_wake_pulse(void) { (void)i2c_master_probe(bus, 0x00, 10); }
static bool se_write(const uint8_t *b, size_t n) { return i2c_master_transmit(dev, b, n, 50) == ESP_OK; }
static bool se_read(uint8_t *b, size_t n) { return i2c_master_receive(dev, b, n, 50) == ESP_OK; }
static void se_delay_ms(uint32_t ms) { esp_rom_delay_us(ms * 1000); }

#elif defined(IMAGEKEY_PICO)
#include "hardware/i2c.h"
#include "hardware/gpio.h"
#include "pico/time.h"

#define SE_I2C i2c_get_instance((IMAGEKEY_SE_SDA / 2) % 2)   // GPIO 4/5 -> i2c0

static bool se_open(void) {
    i2c_init(SE_I2C, 100000);
    gpio_set_function(IMAGEKEY_SE_SDA, GPIO_FUNC_I2C);
    gpio_set_function(IMAGEKEY_SE_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(IMAGEKEY_SE_SDA);
    gpio_pull_up(IMAGEKEY_SE_SCL);
    return true;
}
// Wake pulse: hold SDA low for 100 us (the I2C block will not address 0x00).
static void se_wake_pulse(void) {
    gpio_init(IMAGEKEY_SE_SDA);
    gpio_set_dir(IMAGEKEY_SE_SDA, GPIO_OUT);
    gpio_put(IMAGEKEY_SE_SDA, 0);
    busy_wait_us(100);
    gpio_set_function(IMAGEKEY_SE_SDA, GPIO_FUNC_I2C);
}
static bool se_write(const uint8_t *b, size_t n) { return i2c_write_timeout_us(SE_I2C, IMAGEKEY_SE_ADDR, b, n, false, 50000) == (int)n; }
static bool se_read(uint8_t *b, size_t n) { return i2c_read_timeout_us(SE_I2C, IMAGEKEY_SE_ADDR, b, n, false, 50000) == (int)n; }
static void se_delay_ms(uint32_t ms) { sleep_ms(ms); }

#else   // host tests (tools/test_se.c) supply the transport
bool se_open(void);
void se_wake_pulse(void);
bool se_write(const uint8_t *b, size_t n);
bool se_read(uint8_t *b, size_t n);
void se_delay_ms(uint32_t ms);
#endif

// ---- Packets -------------------------------------------------------------------
void imagekey_se_crc(const uint8_t *data, size_t len, uint8_t crc_le[2]) {
    uint16_t crc = 0;
    for (size_t i = 0; i < len; i++) {
        for (uint8_t bit = 1; bit; bit <<= 1) {
            uint8_t in = (data[i] & bit) ? 1 : 0;
            uint8_t top = crc >> 15;
            crc <<= 1;
            if (in != top) crc ^= 0x8005;
        }
    }
    crc_le[0] = crc & 0xFF;
    crc_le[1] = crc >> 8;
}

// out: word address, count, opcode, p1, p2 (LE), data, CRC. Returns bytes to send.
size_t imagekey_se_packet(uint8_t *out, uint8_t opcode, uint8_t p1, uint16_t p2,
                          const uint8_t *data, size_t len) {
    out[0] = WORD_COMMAND;
    out[1] = (uint8_t)(7 + len);
    out[2] = opcode;
    out[3] = p1;
    out[4] = p2 & 0xFF;
    out[5] = p2 >> 8;
    if (len) memcpy(out + 6, data, len);
    imagekey_se_crc(out + 1, 5 + len, out + 6 + len);
    return 8 + len;
}

static bool se_wake(void) {
    static const uint8_t woke[4] = { 0x04, 0x11, 0x33, 0x43 };
    for (int tries = 0; tries < 3; tries++) {
        uint8_t r[4] = { 0 };
        se_wake_pulse();
        se_delay_ms(2);   // tWHI 1.5 ms
        if (se_read(r, 4) && memcmp(r, woke, 4) == 0) return true;
    }
    return false;
}

static void se_sleep(void) {
    uint8_t w = WORD_SLEEP;
    (void)se_write(&w, 1);
}

// Sends a command and reads `want` data bytes back. Returns false on any error.
static bool se_command(uint8_t op, uint8_t p1, uint16_t p2, const uint8_t *data, size_t len,
                       uint32_t exec_ms, uint8_t *out, size_t want) {
    uint8_t pkt[8 + 64];
    uint8_t resp[3 + 64];
    if (len > 64 || want > 64) return false;
    size_t n = imagekey_se_packet(pkt, op, p1, p2, data, len);
    if (!se_write(pkt, n)) return false;
    se_delay_ms(exec_ms);
    bool got = false;
    for (int tries = 0; tries < 10 && !got; tries++) {   // the chip NAKs while still busy
        got = se_read(resp, 3 + want);
        if (!got) se_delay_ms(5);
    }
    if (!got || resp[0] != 3 + want) return false;       // a 4-byte answer is an error status
    uint8_t crc[2];
    imagekey_se_crc(resp, 1 + want, crc);
    if (crc[0] != resp[1 + want] || crc[1] != resp[2 + want]) return false;
    memcpy(out, resp + 1, want);
    mbedtls_platform_zeroize(resp, sizeof(resp));
    return true;
}

// ---- ImageKey ------------------------------------------------------------------
// 2G on P-256, a fixed public point. ECDH(slot 2, 2G) is a value only this chip can make.
static const uint8_t point_2g[64] = {
    0x7c, 0xf2, 0x7b, 0x18, 0x8d, 0x03, 0x4f, 0x7e, 0x8a, 0x52, 0x38, 0x03, 0x04, 0xb5, 0x1a, 0xc3,
    0xc0, 0x89, 0x69, 0xe2, 0x77, 0xf2, 0x1b, 0x35, 0xa6, 0x0b, 0x48, 0xfc, 0x47, 0x66, 0x99, 0x78,
    0x07, 0x77, 0x55, 0x10, 0xdb, 0x8e, 0xd0, 0x40, 0x29, 0x3d, 0x9a, 0xc6, 0x9f, 0x74, 0x30, 0xdb,
    0xba, 0x7d, 0xad, 0xe6, 0x3c, 0xe9, 0x82, 0x29, 0x9e, 0x04, 0xb7, 0x9d, 0x22, 0x78, 0x73, 0xd1,
};

static uint8_t secret[32];
static uint8_t mixed_key[32];
static bool tried, ready;

bool imagekey_se_init(void) {
    if (tried) return ready;
    tried = true;
    if (!se_open() || !se_wake()) return false;
    ready = se_command(OP_ECDH, ECDH_MODE, IMAGEKEY_SE_SLOT, point_2g, sizeof(point_2g),
                       ECDH_MS, secret, sizeof(secret));
    se_sleep();
    return ready;
}

bool imagekey_se_ready(void) { return ready; }

// Replaces Pico FIDO's master key with HKDF(salt = chip secret, ikm = board key).
// Without the chip there must be no master key at all, or passkeys would silently
// be made with a different key: stop instead.
void picokeys_otp_key_hook(const uint8_t **otp_key_1) {
    if (!imagekey_se_init()) abort();
    if (!*otp_key_1) return;   // board has no key in OTP/eFuse (e.g. RP2040): nothing to mix
    static const char info[] = "ImageKey SE master v1";
    if (mbedtls_hkdf(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), secret, sizeof(secret),
                     *otp_key_1, 32, (const uint8_t *)info, sizeof(info) - 1,
                     mixed_key, sizeof(mixed_key)) != 0) abort();
    mbedtls_platform_zeroize(secret, sizeof(secret));
    *otp_key_1 = mixed_key;
}
