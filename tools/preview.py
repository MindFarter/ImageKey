#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-only
# SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
"""Draw ImageKey site pictures on a PC, using the same C file as the key.

    python3 preview.py github.com google.com g00gle.com -o preview.png
    python3 preview.py --size 240 bank.co.uk

Needs a C compiler and Pillow (sudo apt install python3-pil).
"""
import argparse, ctypes, hashlib, os, subprocess, tempfile
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "..", "src", "imagekey_mandelbrot.c")


class Mandel(ctypes.Structure):
    _fields_ = [("cx", ctypes.c_float), ("cy", ctypes.c_float), ("step", ctypes.c_float),
                ("hue0", ctypes.c_float), ("hue_speed", ctypes.c_float),
                ("inside", ctypes.c_uint16), ("w", ctypes.c_uint16), ("h", ctypes.c_uint16),
                ("row", ctypes.c_uint16), ("buf", ctypes.POINTER(ctypes.c_uint16))]


def load():
    lib = os.path.join(tempfile.gettempdir(), "imagekey_mandelbrot.so")
    subprocess.run(["cc", "-O2", "-shared", "-fPIC", SRC, "-lm", "-o", lib], check=True)
    return ctypes.CDLL(lib)


def picture(lib, site, size):
    buf = (ctypes.c_uint16 * (size * size))()
    m = Mandel()
    digest = hashlib.sha256(site.encode()).digest()   # the key hashes the site name the same way
    lib.imagekey_mandel_begin(ctypes.byref(m), digest, size, size, buf)
    while not lib.imagekey_mandel_step(ctypes.byref(m), size):
        pass
    img = Image.new("RGB", (size, size))
    img.putdata([(((p >> 11) & 31) * 255 // 31, ((p >> 5) & 63) * 255 // 63, (p & 31) * 255 // 31) for p in buf])
    return img


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("sites", nargs="+")
    ap.add_argument("--size", type=int, default=100, help="picture size in pixels (the design uses 100)")
    ap.add_argument("-o", "--out", default="preview.png")
    a = ap.parse_args()
    lib = load()
    cols = min(len(a.sites), 4)
    rows = (len(a.sites) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * (a.size + 16) + 16, rows * (a.size + 36) + 16), "white")
    draw = ImageDraw.Draw(sheet)
    for i, site in enumerate(a.sites):
        x, y = 16 + (i % cols) * (a.size + 16), 16 + (i // cols) * (a.size + 36)
        sheet.paste(picture(lib, site, a.size), (x, y))
        draw.text((x, y + a.size + 6), site, fill="black")
    sheet.save(a.out)
    print("saved", a.out)


if __name__ == "__main__":
    main()
