// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// Checks the extension's colour conversion and USB messages without a browser or a key:
//   node test_extension.mjs
import assert from "node:assert/strict";
import { dither, paletteIndex, paletteRgb } from "../extension/dither.js";
import { ImageKey, KeyError } from "../extension/imagekey-usb.js";

// Palette: corners match the firmware's 6x7x6 layout.
assert.equal(paletteIndex(0, 0, 0), 0);
assert.equal(paletteIndex(5, 6, 5), 251);
assert.deepEqual(paletteRgb(251), [255, 255, 255]);
assert.deepEqual(paletteRgb(210), [255, 0, 0]);

// Dither: flat colours map to their palette entry; every index is in range.
const flat = (r, g, b, n = 16) => Uint8ClampedArray.from({ length: n * n * 4 }, (_, i) => [r, g, b, 255][i % 4]);
assert.ok(dither(flat(255, 255, 255), 16, 16).every((i) => i === 251));
assert.ok(dither(flat(0, 0, 0), 16, 16).every((i) => i === 0));
const grey = dither(flat(100, 150, 200), 16, 16);
assert.ok(grey.every((i) => i <= 251));
assert.ok(new Set(grey).size > 1, "in-between colours are dithered");

// USB: a fake key that answers CCID messages like the firmware does.
class FakeKey {
  constructor() { this.out = []; this.pending = []; this.timeExt = 0; }
  async transferOut(ep, msg) {
    this.out.push(msg);
    const seq = msg[6];
    const reply = (status, data = []) => {
      const m = new Uint8Array(10 + data.length);
      m[0] = 0x80; new DataView(m.buffer).setUint32(1, data.length, true); m[6] = seq; m[7] = status; m.set(data, 10);
      return m;
    };
    if (msg[0] === 0x62) { this.pending.push(reply(0, [0x3B, 0x00])); return; }
    const apdu = msg.slice(10);
    const ins = apdu[1];
    let resp = [0x90, 0x00];
    if (ins === 0x01) resp = [2, 0, 172, 0xFF, 0xFF, 0, 3, 0x90, 0x00];
    if (ins === 0x12) { this.pending.push(reply(0x80), reply(0x80)); resp = [0x69, 0x85]; }  // waits, then "not confirmed"
    if (ins === 0x14) { this.lists = (this.lists || []).concat([[apdu[2], apdu[3]]]); resp = [0x6A, 0x82]; }
    this.pending.push(reply(0, resp));
  }
  async transferIn() {
    const m = this.pending.shift();
    // Split into 64-byte USB packets, like the real thing.
    if (m.length > 64) { this.pending.unshift(m.slice(64)); return { data: new DataView(m.buffer, 0, 64) }; }
    return { data: new DataView(m.buffer, m.byteOffset, m.length) };
  }
}

const fake = new FakeKey();
const key = new ImageKey(fake);
key.epIn = 1; key.epOut = 1;
await key.ccid(0x62);
assert.equal((await key.apdu(0x00, 0xA4, 0x04, 0x00, [0xF0])).sw, 0x9000);
const info = await key.call(0x01);
assert.equal((info[1] << 8) | info[2], 172);
assert.equal((info[3] << 8) | info[4], 65535);   // SD card
await key.call(0x10, 0, 0, [0x61]);
const sent = fake.out.at(-1);
assert.equal(sent[0], 0x6F);                                     // XfrBlock
assert.deepEqual(Array.from(sent.slice(10)), [0x80, 0x10, 0, 0, 1, 0x61, 0x00]);
key.maxPictures = 65535;
assert.deepEqual(await key.listPictures(), []);
assert.deepEqual(fake.lists, [[0, 0]]);   // LIST index goes in P1 P2
await assert.rejects(key.call(0x12), (e) => e instanceof KeyError && e.sw === 0x6985);   // through two time extensions
console.log("ok: palette, dithering and USB messages");
