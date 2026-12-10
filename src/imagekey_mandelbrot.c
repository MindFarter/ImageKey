// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
#include "imagekey_mandelbrot.h"

#include <math.h>

#define MAX_ITER 200

// Points on the edge of the Mandelbrot set, where the detail is. The hash picks one.
// Points inside or far outside the set give flat, all-one-colour pictures.
static const float points[][2] = {
    {-0.743644f, 0.131826f}, {-0.745300f, 0.112700f}, { 0.285000f, 0.010000f},
    {-0.101096f, 0.956287f}, {-1.250660f, 0.020120f}, {-0.748000f, 0.100000f},
    {-0.235125f, 0.827215f}, {-1.768779f,-0.001739f}, {-0.160000f, 1.040500f},
    {-0.722000f, 0.246000f}, {-0.774681f,-0.137417f}, { 0.001644f,-0.822468f},
    {-0.775684f, 0.136467f}, { 0.273226f, 0.595153f}, {-1.629170f,-0.020397f},
    {-0.761574f,-0.084760f}, { 0.428840f,-0.231345f}, { 0.360240f,-0.641313f},
    {-0.045241f, 0.986816f}, {-0.170337f,-1.065060f}, {-0.748600f, 0.053800f},
    { 0.250700f, 0.000100f}, {-0.391000f,-0.587000f}, {-1.256000f, 0.381000f},
};
#define NPOINTS (sizeof(points) / sizeof(points[0]))

static float byte01(uint8_t b) { return b / 255.0f; }

static uint16_t hsv565(float h, float s, float v) {
    h = (h - floorf(h)) * 6.0f;
    int i = (int)h;
    float f = h - i, p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
    float r, g, b;
    switch (i % 6) {
        case 0: r = v; g = t; b = p; break;
        case 1: r = q; g = v; b = p; break;
        case 2: r = p; g = v; b = t; break;
        case 3: r = p; g = q; b = v; break;
        case 4: r = t; g = p; b = v; break;
        default: r = v; g = p; b = q; break;
    }
    return (uint16_t)(((int)(r * 31.0f + 0.5f) << 11) | ((int)(g * 63.0f + 0.5f) << 5) | (int)(b * 31.0f + 0.5f));
}

static int iterations(float cr, float ci) {
    float zr = 0, zi = 0, zr2 = 0, zi2 = 0;
    int n = 0;
    while (n < MAX_ITER && zr2 + zi2 < 4.0f) {
        zi = 2.0f * zr * zi + ci;
        zr = zr2 - zi2 + cr;
        zr2 = zr * zr;
        zi2 = zi * zi;
        n++;
    }
    return n;
}

// A 16x16 sample of the view: is there enough going on to tell pictures apart?
static bool busy_view(float cx, float cy, float width) {
    uint8_t seen[MAX_ITER + 1] = {0};
    int distinct = 0, inside = 0;
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            int n = iterations(cx + (x - 7.5f) * width / 16, cy + (y - 7.5f) * width / 16);
            if (n == MAX_ITER) inside++;
            if (!seen[n]++) distinct++;
        }
    }
    return distinct >= 16 && inside < 128;
}

void imagekey_mandel_begin(imagekey_mandel_t *m, const uint8_t hash[32],
                           uint16_t w, uint16_t h, uint16_t *buf) {
    float width = 0.003f * (float)(1u << (hash[1] % 5));   // 0.003 to 0.048
    // Try up to 8 views picked by the hash; keep the first busy one. Still deterministic.
    for (int k = 0; k < 8; k++) {
        const float *pt = points[(hash[0] + 5 * k) % NPOINTS];
        m->cx = pt[0] + (byte01(hash[2] ^ hash[8 + 2 * k]) - 0.5f) * width * 0.5f;
        m->cy = pt[1] + (byte01(hash[3] ^ hash[9 + 2 * k]) - 0.5f) * width * 0.5f;
        if (busy_view(m->cx, m->cy, width)) break;
    }
    m->step = width / (float)(w > h ? w : h);
    m->hue0 = byte01(hash[4]);
    m->hue_speed = 0.004f + byte01(hash[5]) * 0.026f;
    m->inside = hsv565(m->hue0 + 0.5f, 0.6f, 0.12f);
    m->w = w;
    m->h = h;
    m->row = 0;
    m->buf = buf;
}

bool imagekey_mandel_step(imagekey_mandel_t *m, uint16_t rows) {
    for (; rows && m->row < m->h; rows--, m->row++) {
        float ci = m->cy + ((float)m->row - m->h / 2.0f) * m->step;
        uint16_t *out = m->buf + (uint32_t)m->row * m->w;
        for (uint16_t x = 0; x < m->w; x++) {
            float cr = m->cx + ((float)x - m->w / 2.0f) * m->step;
            int n = iterations(cr, ci);
            if (n == MAX_ITER) {
                out[x] = m->inside;
            } else {
                float v = 0.25f + n / 12.0f;
                out[x] = hsv565(m->hue0 + n * m->hue_speed, 0.75f, v > 1.0f ? 1.0f : v);
            }
        }
    }
    return m->row >= m->h;
}
