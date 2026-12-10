// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// ImageKey: the M5Stack Unit ID (ATECC608B-TNGTLS secure element) on I2C.
//
// The chip keeps a P-256 private key in slot 2 that never leaves it. At start-up
// ImageKey asks it for one ECDH result and mixes that into Pico FIDO's master key
// (otp_key_1), so a copy of the board's flash and eFuses is useless without the
// chip. Build with IMAGEKEY_SE=1 (the default in v0.0.5).
#ifndef IMAGEKEY_SE_H
#define IMAGEKEY_SE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef IMAGEKEY_SE_SDA
#define IMAGEKEY_SE_SDA 4      // GPIO for the yellow wire (SDA); set by the build
#endif
#ifndef IMAGEKEY_SE_SCL
#define IMAGEKEY_SE_SCL 5      // GPIO for the white wire (SCL); set by the build
#endif
#define IMAGEKEY_SE_ADDR 0x60  // ATECC608B-TNGTLS I2C address (7-bit)
#define IMAGEKEY_SE_SLOT 2     // TNGTLS slot 2: user key, secret, ECDH allowed

// Wakes the chip and reads the secret. Safe to call more than once.
// Returns true when the chip answered and the secret is ready.
bool imagekey_se_init(void);
bool imagekey_se_ready(void);

// Pico FIDO calls this from otp_init() (patches/pico-keys-sdk.patch).
void picokeys_otp_key_hook(const uint8_t **otp_key_1);

// Exposed for tools/test_se.c.
void imagekey_se_crc(const uint8_t *data, size_t len, uint8_t crc_le[2]);
size_t imagekey_se_packet(uint8_t *out, uint8_t opcode, uint8_t p1, uint16_t p2,
                          const uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif

#endif
