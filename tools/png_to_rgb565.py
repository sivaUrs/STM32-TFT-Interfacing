#!/usr/bin/env python3
"""Convert a 240x320 PNG to a C array of RGB565 pixels (little-endian) for the slideshow.

Usage: python tools/png_to_rgb565.py image.png     (needs: pip install pillow)
Writes image.c next to the PNG; the array is named after the file.
"""
import pathlib
import sys

from PIL import Image

path = pathlib.Path(sys.argv[1])
img = Image.open(path).convert("RGB")
if img.size != (240, 320):
    sys.exit(f"{path}: expected 240x320, got {img.size[0]}x{img.size[1]}")

data = bytearray()
for y in range(320):
    for x in range(240):
        r, g, b = img.getpixel((x, y))
        data += ((r >> 3) << 11 | (g >> 2) << 5 | b >> 3).to_bytes(2, "little")

rows = ["  " + ", ".join(f"0x{v:02x}" for v in data[i:i + 32]) for i in range(0, len(data), 32)]
path.with_suffix(".c").write_text(
    "#include <stdint.h>\n\n"
    f"/* 240 x 320 RGB565, generated from {path.name} by tools/png_to_rgb565.py */\n"
    f"/* aligned: the DMA and the column transitions read it as 16-bit pixels */\n"
    f"const uint8_t {path.stem}[240*320*2] __attribute__((aligned(4))) = {{\n" + ",\n".join(rows) + "\n};\n")
