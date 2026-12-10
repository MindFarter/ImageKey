// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// Talks to the ImageKey firmware over WebUSB. Pico FIDO has a WebUSB smart-card
// interface (USB class 0xFF) that carries CCID messages; inside them go the APDUs
// of the ImageKey application (see src/imagekey_app.c).

const AID = [0xF0, 0x49, 0x4D, 0x47, 0x4B, 0x45, 0x59];   // F0 "IMGKEY"
const CHUNK = 240;                                         // pixel bytes per DATA command

// Plain-English meaning of the status words the firmware returns.
const MESSAGES = {
  0x6985: "It was not confirmed on the key. BOOT was not pressed in time.",
  0x6A84: "The key is full. Remove a picture first.",
  0x6A82: "The key has no picture for that site.",
  0x6700: "The site name is not right. Use letters, numbers, dots and dashes.",
};

export class KeyError extends Error {
  constructor(sw) {
    super(MESSAGES[sw] || `The key answered with code ${sw.toString(16).toUpperCase()}.`);
    this.sw = sw;
  }
}

export class ImageKey {
  // Shows the browser's device chooser. Must be called from a button click.
  static async connect() {
    const device = await navigator.usb.requestDevice({ filters: [{ classCode: 0xFF }] });
    const key = new ImageKey(device);
    await key.open();
    return key;
  }

  constructor(device) {
    this.device = device;
    this.seq = 0;
  }

  async open() {
    const d = this.device;
    await d.open();
    if (!d.configuration) await d.selectConfiguration(1);
    for (const itf of d.configuration.interfaces) {
      const alt = itf.alternates[0];
      if (alt.interfaceClass !== 0xFF) continue;
      const bulk = alt.endpoints.filter((e) => e.type === "bulk");
      const epIn = bulk.find((e) => e.direction === "in");
      const epOut = bulk.find((e) => e.direction === "out");
      if (epIn && epOut) {
        this.itf = itf.interfaceNumber;
        this.epIn = epIn.endpointNumber;
        this.epOut = epOut.endpointNumber;
        break;
      }
    }
    if (this.itf === undefined) throw new Error("This device is not an ImageKey.");
    await d.claimInterface(this.itf);
    await this.ccid(0x62);                        // power on the "card"
    const r = await this.apdu(0x00, 0xA4, 0x04, 0x00, AID);
    if (r.sw !== 0x9000) throw new Error("This key has no ImageKey firmware.");
    const info = await this.call(0x01);
    this.version = info[0];
    this.pictureSize = (info[1] << 8) | info[2];
    this.maxPictures = (info[3] << 8) | info[4];   // 65535 means "as many as the SD card holds"
    this.stored = (info[5] << 8) | info[6];
  }

  async close() {
    try { await this.device.close(); } catch { /* already gone */ }
  }

  // One CCID message out, one back. Waits through "time extension" replies,
  // which the key sends while it waits for BOOT.
  async ccid(type, payload = new Uint8Array(0)) {
    const seq = this.seq++ & 0xFF;
    const msg = new Uint8Array(10 + payload.length);
    msg[0] = type;
    new DataView(msg.buffer).setUint32(1, payload.length, true);
    msg[6] = seq;
    msg.set(payload, 10);
    await this.device.transferOut(this.epOut, msg);
    for (;;) {
      let buf = new Uint8Array(0);
      do {
        const r = await this.device.transferIn(this.epIn, 4096);
        const part = new Uint8Array(r.data.buffer, r.data.byteOffset, r.data.byteLength);
        const joined = new Uint8Array(buf.length + part.length);
        joined.set(buf);
        joined.set(part, buf.length);
        buf = joined;
      } while (buf.length < 10 || buf.length < 10 + new DataView(buf.buffer).getUint32(1, true));
      if ((buf[7] & 0xC0) === 0x80) continue;    // time extension: the key is still busy
      if ((buf[7] & 0x40) !== 0) throw new Error("The key did not answer properly. Unplug it and try again.");
      return buf.slice(10, 10 + new DataView(buf.buffer).getUint32(1, true));
    }
  }

  async apdu(cla, ins, p1, p2, data = []) {
    const cmd = data.length ? [cla, ins, p1, p2, data.length, ...data, 0x00] : [cla, ins, p1, p2, 0x00];
    const r = await this.ccid(0x6F, Uint8Array.from(cmd));
    if (r.length < 2) throw new Error("The key did not answer properly. Unplug it and try again.");
    return { sw: (r[r.length - 2] << 8) | r[r.length - 1], data: r.slice(0, r.length - 2) };
  }

  // An ImageKey command; throws KeyError unless the key says OK.
  async call(ins, p1 = 0, p2 = 0, data = []) {
    const r = await this.apdu(0x80, ins, p1, p2, data);
    if (r.sw !== 0x9000) throw new KeyError(r.sw);
    return r.data;
  }

  // Sends a picture (palette indices, pictureSize squared) for a site. The key then
  // shows it and waits up to 60 s for BOOT; this resolves once it is saved.
  async setPicture(site, indices, onProgress = () => {}) {
    await this.call(0x10, 0, 0, encode(site));
    for (let off = 0; off < indices.length; off += CHUNK) {
      await this.call(0x11, off >> 8, off & 0xFF, Array.from(indices.subarray(off, off + CHUNK)));
      onProgress(Math.min(1, (off + CHUNK) / indices.length));
    }
    await this.call(0x12);
  }

  async removePicture(site) {
    await this.call(0x13, 0, 0, encode(site));
  }

  async listPictures() {
    const names = [];
    for (let i = 0; i < this.maxPictures; i++) {
      const r = await this.apdu(0x80, 0x14, i >> 8, i & 0xFF);
      if (r.sw !== 0x9000) break;
      names.push(new TextDecoder().decode(r.data));
    }
    return names;
  }
}

function encode(site) {
  return Array.from(new TextEncoder().encode(site.trim().toLowerCase()));
}
