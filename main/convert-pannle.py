#!/usr/bin/env python3
"""Convert an image to the Inkplate 10 raw 3-bit grayscale framebuffer.

Usage:
    python3 convert-pannle.py [input.jpg] [output.bin]

Defaults:
    input  = testpannle.jpg beside this script
    output = pannle.bin beside this script

The output is exactly 1200 * 825 / 2 = 495000 bytes: two 3-bit grayscale
pixels per byte (high nibble = even x, low nibble = odd x, 0 = black,
7 = white). Copy it to a FAT32 SD card as /pannle.bin.
"""
import sys
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent

W, H = 1200, 825

src = Path(sys.argv[1]) if len(sys.argv) > 1 else HERE / "testpannle.jpg"
out = Path(sys.argv[2]) if len(sys.argv) > 2 else HERE / "pannle.bin"

im = Image.open(src).convert("L")

# The panel is physically mounted portrait. Rotate the portrait page 90
# degrees clockwise so it fills the 1200x825 framebuffer and appears upright
# when viewed in portrait. Change to ROTATE_90 if it comes out upside down.
im = im.transpose(Image.Transpose.ROTATE_270)

scale = min(W / im.width, H / im.height)
im = im.resize((round(im.width * scale), round(im.height * scale)),
               Image.Resampling.LANCZOS)

canvas = Image.new("L", (W, H), 255)
canvas.paste(im, ((W - im.width) // 2, (H - im.height) // 2))


# GRAYSCALE framebuffer: 4 bits/pixel, 2 pixels/byte.
# 0 = black, 7 = white; high nibble = even x, low nibble = odd x.
def level(v):
    return round((v / 255) * 7)


data = bytearray()
for y in range(H):
    for x in range(0, W, 2):
        hi = level(canvas.getpixel((x, y)))
        lo = level(canvas.getpixel((x + 1, y)))
        data.append((hi << 4) | lo)

assert len(data) == W * H // 2
out.write_bytes(data)
print(f"Wrote {len(data)} bytes to {out}")
