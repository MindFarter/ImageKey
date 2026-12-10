// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// ImageKey: owners' own site pictures. imagekey_store.c keeps up to 16 in Pico FIDO's
// flash; imagekey_store_sd.c keeps as many as the micro SD card holds.
#ifndef IMAGEKEY_STORE_H
#define IMAGEKEY_STORE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef IMAGEKEY_PIC_SIZE
#define IMAGEKEY_PIC_SIZE 100   // the width of the design's Image_brot; set by the build
#endif

#ifndef IMAGEKEY_MAX_PICTURES
#define IMAGEKEY_MAX_PICTURES 16      // flash store; the SD card store allows 65535
#endif
#define IMAGEKEY_NAME_MAX     64
#define IMAGEKEY_PIXELS       (IMAGEKEY_PIC_SIZE * IMAGEKEY_PIC_SIZE)

// One stored picture: SHA-256 of the site name, name length, name, then one
// byte per pixel indexing the fixed 6x7x6 colour palette below.
#define IMAGEKEY_RECORD_HEADER (32 + 1 + IMAGEKEY_NAME_MAX)
#define IMAGEKEY_RECORD_SIZE   (IMAGEKEY_RECORD_HEADER + IMAGEKEY_PIXELS)

// Pixel indices of the owner's picture for this site, or NULL if there is none.
const uint8_t *imagekey_store_find(const uint8_t hash[32]);
// Save a whole record (replaces the site's old picture). Returns a PICOKEYS_ code.
int imagekey_store_put(const uint8_t *record);
int imagekey_store_remove(const uint8_t hash[32]);
// Name of the index-th stored picture, NUL-terminated. Returns 0, or -1 past the end.
int imagekey_store_name(uint16_t index, char out[IMAGEKEY_NAME_MAX + 1]);
uint16_t imagekey_store_count(void);

// SD card store only: mount the card. Returns false if there is no card.
bool imagekey_sd_mount(void);

// Palette index (0-251: red 0-5, green 0-6, blue 0-5) to RGB565. The browser
// extension dithers photos to the same levels.
static inline uint16_t imagekey_palette565(uint8_t i) {
    uint8_t r = i / 42, g = (i / 6) % 7, b = i % 6;
    return (uint16_t)(((r * 31 + 2) / 5) << 11 | ((g * 63 + 3) / 6) << 5 | ((b * 31 + 2) / 5));
}

// Starts the APDU application the browser extension talks to. Called once.
void imagekey_app_register(void);

// Set by the APDU application while it waits for BOOT, read by the screen code.
extern const char *volatile imagekey_action;     // e.g. "New picture for"; NULL for sign-ins
extern const uint8_t *volatile imagekey_preview; // picture waiting to be saved, or NULL

#ifdef __cplusplus
}
#endif

#endif
