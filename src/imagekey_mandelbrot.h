// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// ImageKey: draws a site's picture as a Mandelbrot view chosen by a 32-byte hash.
// Pure C, no LVGL or Pico SDK, so the same file runs on the key and on a PC.
#ifndef IMAGEKEY_MANDELBROT_H
#define IMAGEKEY_MANDELBROT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float cx, cy, step;     // centre and size of one pixel in the complex plane
    float hue0, hue_speed;  // colour palette
    uint16_t inside;        // colour for points inside the set
    uint16_t w, h, row;
    uint16_t *buf;          // w*h RGB565 pixels
} imagekey_mandel_t;

// Set up a picture for this hash. buf must hold w*h pixels.
void imagekey_mandel_begin(imagekey_mandel_t *m, const uint8_t hash[32],
                           uint16_t w, uint16_t h, uint16_t *buf);

// Draw up to `rows` more rows. Returns true once the picture is finished.
// Drawing a few rows at a time keeps the USB task running on the key.
bool imagekey_mandel_step(imagekey_mandel_t *m, uint16_t rows);

#ifdef __cplusplus
}
#endif

#endif
