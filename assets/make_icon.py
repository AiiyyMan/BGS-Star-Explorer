#!/usr/bin/env python3
"""Draws the launcher icon: a ringed planet on a starry sky.
Run: python3 assets/make_icon.py   (needs Pillow)"""
import math, os, random
from PIL import Image, ImageDraw

N, S = 25, 4  # 25x25 art pixels, each 4x4 on the 100x100 icon
img = Image.new("RGB", (N, N), (5, 6, 15))
d = ImageDraw.Draw(img)
random.seed(7)
for _ in range(22):
    x, y = random.randrange(N), random.randrange(N)
    v = random.choice((90, 140, 220))
    img.putpixel((x, y), (v, v, min(255, v + 30)))

def ring(front):
    for i in range(400):
        a = i * math.pi * 2 / 400
        if (math.sin(a) > 0) != front:
            continue
        for r, c in ((11.5, (184, 160, 112)), (10, (222, 200, 150)),
                     (8.6, (150, 128, 90))):
            x = 12 + math.cos(a) * r
            y = 13 + math.sin(a) * r * .32
            xr = x * math.cos(-.35) - (y - 13) * math.sin(-.35)
            yr = 13 + (x - 12) * math.sin(-.35) + (y - 13) * math.cos(-.35)
            if 0 <= int(xr) < N and 0 <= int(yr) < N:
                img.putpixel((int(xr), int(yr)), c)

ring(False)
bands = [(232, 208, 150), (214, 184, 120), (240, 220, 168), (200, 168, 104)]
for y in range(N):
    for x in range(N):
        dx, dy = x - 12, y - 13
        if dx * dx + dy * dy <= 42:
            c = bands[(y // 2) % 4]
            if dx + dy > 5:  # night side
                c = tuple(v * 6 // 10 for v in c)
            img.putpixel((x, y), c)
ring(True)
d.point([(20, 3), (19, 4), (20, 4), (21, 4), (20, 5)], fill=(255, 210, 63))
out = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                   "starexplorer_100.png")
img.resize((N * S, N * S), Image.NEAREST).save(out)
print("wrote", out)
# the store's icon: the same art at 250x250 on a 256x256 square
big = Image.new("RGB", (256, 256), (5, 6, 15))
big.paste(img.resize((N * 10, N * 10), Image.NEAREST), (3, 3))
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "store",
                   "icon.png")
os.makedirs(os.path.dirname(out), exist_ok=True)
big.save(out)
print("wrote", os.path.normpath(out))
