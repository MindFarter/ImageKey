// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// Turns a picture into the key's colours: a fixed palette of 6 reds x 7 greens x 6 blues
// (252 colours), one byte per pixel, with Floyd-Steinberg dithering so photos still look
// right. Must match imagekey_palette565() in the firmware.

const LEVELS = [6, 7, 6];

export function paletteIndex(r, g, b) {
  return r * 42 + g * 6 + b;
}

// Index to [r, g, b] 0-255, for drawing the preview.
export function paletteRgb(i) {
  const r = Math.floor(i / 42), g = Math.floor(i / 6) % 7, b = i % 6;
  return [Math.round(r * 255 / 5), Math.round(g * 255 / 6), Math.round(b * 255 / 5)];
}

// rgba: Uint8ClampedArray of width*height*4 (from a canvas). Returns Uint8Array of indices.
export function dither(rgba, width, height) {
  const work = Float32Array.from({ length: width * height * 3 }, (_, k) => rgba[Math.floor(k / 3) * 4 + (k % 3)]);
  const out = new Uint8Array(width * height);
  const spread = (x, y, err, w) => {
    if (x < 0 || x >= width || y >= height) return;
    const p = (y * width + x) * 3;
    for (let c = 0; c < 3; c++) work[p + c] += err[c] * w;
  };
  for (let y = 0; y < height; y++) {
    for (let x = 0; x < width; x++) {
      const p = (y * width + x) * 3;
      const lv = [0, 0, 0], err = [0, 0, 0];
      for (let c = 0; c < 3; c++) {
        const steps = LEVELS[c] - 1;
        const v = Math.min(255, Math.max(0, work[p + c]));
        lv[c] = Math.round(v * steps / 255);
        err[c] = v - lv[c] * 255 / steps;
      }
      out[y * width + x] = paletteIndex(lv[0], lv[1], lv[2]);
      spread(x + 1, y, err, 7 / 16);
      spread(x - 1, y + 1, err, 3 / 16);
      spread(x, y + 1, err, 5 / 16);
      spread(x + 1, y + 1, err, 1 / 16);
    }
  }
  return out;
}
