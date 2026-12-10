// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// PC check for imagekey_mandelbrot.c:
//   cc -O2 -I../src test_mandelbrot.c ../src/imagekey_mandelbrot.c -lm -o test_mandelbrot && ./test_mandelbrot
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "imagekey_mandelbrot.h"
#include "imagekey_store.h"   // palette, shared with the browser extension

#define W 128
#define H 128

static void draw(const uint8_t hash[32], uint16_t *buf) {
    imagekey_mandel_t m;
    imagekey_mandel_begin(&m, hash, W, H, buf);
    while (!imagekey_mandel_step(&m, 7)) {}   // odd step size checks row bookkeeping
}

// Share of pixels taken by the most common colour.
static double top_colour_share(const uint16_t *buf) {
    static uint32_t count[65536];
    memset(count, 0, sizeof(count));
    uint32_t top = 0;
    for (int i = 0; i < W * H; i++) {
        if (++count[buf[i]] > top) top = count[buf[i]];
    }
    return (double)top / (W * H);
}

int main(void) {
    assert(imagekey_palette565(0) == 0x0000);
    assert(imagekey_palette565(251) == 0xFFFF);   // white
    assert(imagekey_palette565(210) == 0xF800);   // red
    assert(imagekey_palette565(36) == 0x07E0);    // green
    assert(imagekey_palette565(5) == 0x001F);     // blue
    static uint16_t a[W * H], b[W * H];
    uint8_t hash[32];
    srand(1);
    int flat = 0, runs = 500;
    for (int r = 0; r < runs; r++) {
        for (int i = 0; i < 32; i++) hash[i] = (uint8_t)rand();
        draw(hash, a);
        draw(hash, b);
        assert(memcmp(a, b, sizeof(a)) == 0);         // same hash, same picture
        hash[30] ^= 1;                                 // byte the generator ignores
        draw(hash, b);
        assert(memcmp(a, b, sizeof(a)) == 0);
        hash[0] ^= 1;                                  // byte that picks the point
        draw(hash, b);
        assert(memcmp(a, b, sizeof(a)) != 0);          // different hash, different picture
        if (top_colour_share(a) > 0.6) flat++;
    }
    printf("ok: %d pictures, %d mostly one colour (%.1f%%)\n", runs, flat, 100.0 * flat / runs);
    return 0;
}
