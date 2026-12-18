#!/usr/bin/env python3
"""The other nine ox-herding pictures in the look of Theo's herdboy (docs/img/mark-about.png): the figures close, filling
the circle; thin clean outlines (one or two pixels); a checker (half ink) on robes and the ox's body, solid ink only
for hair, hooves and the darkest strokes; the rest an even ground of dots (one in 32, the mark's); little landscape.
From Tensho Shubun's set (15th c., Shokoku-ji; public domain, Wikimedia Commons).
  ox_mark2.py SRC_DIR OUT_DIR"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
from scipy import ndimage
from skimage.morphology import skeletonize, remove_small_objects, dilation, disk

B8 = np.array([[0, 32, 8, 40, 2, 34, 10, 42], [48, 16, 56, 24, 50, 18, 58, 26], [12, 44, 4, 36, 14, 46, 6, 38],
               [60, 28, 52, 20, 62, 30, 54, 22], [3, 35, 11, 43, 1, 33, 9, 41], [51, 19, 59, 27, 49, 17, 57, 25],
               [15, 47, 7, 39, 13, 45, 5, 37], [63, 31, 55, 23, 61, 29, 53, 21]], dtype=np.float32)
# the figures' crop in the 600 x 600 source (centre x, y, radius), and where they are in it (an ellipse, as fractions
# of the crop: centre x, y, half width, half height): strokes away from them fade, so the landscape thins out
CROP = {"01": ((318, 345, 92), (0.50, 0.50, 0.42, 0.62)),
        "02": ((318, 365, 98), (0.48, 0.48, 0.40, 0.60)),
        "03": ((262, 360, 148), (0.50, 0.52, 0.70, 0.40)),
        "04": ((262, 345, 132), (0.50, 0.52, 0.70, 0.44)),
        "05": ((306, 335, 135), (0.50, 0.50, 0.70, 0.42)),
        "07": ((262, 350, 140), (0.52, 0.50, 0.62, 0.58)),
        "08": ((300, 300, 226), (0.5, 0.5, 0.5, 0.5)),
        "09": ((268, 290, 205), (0.50, 0.50, 0.75, 0.75)),
        "10": ((318, 340, 140), (0.50, 0.52, 0.68, 0.58))}


GAIN = {"05": 1.45, "06": 1.0}                           # a faint picture's ink, darker


def mark(src, size, crop, empty=False, gain=1.0):
    (cx, cy, r), (ex, ey, ew, eh) = crop
    yy, xx = np.mgrid[0:size, 0:size]
    d = np.hypot(xx + 0.5 - size / 2, yy + 0.5 - size / 2) / (size / 2)
    ground = 1.6 * np.clip((1.0 - d) / 0.12, 0, 1)      # a dot in 32 or so, the edge thinning
    dith = np.tile(B8, (size // 8 + 1, size // 8 + 1))[:size, :size]
    if empty:
        on = ground > dith + 0.5
    else:
        k = 4                                            # worked at four times the size, then brought down
        big = k * size
        im = Image.open(src).convert("L").crop((cx - r, cy - r, cx + r, cy + r)).resize((big, big), Image.LANCZOS)
        a = np.asarray(im, np.float32)
        paper = ndimage.gaussian_filter(ndimage.maximum_filter(a, size=big // 8), big / 24) + 1.0
        dark = 1.0 - np.clip(a / paper * 1.02, 0, 1)
        dark = np.clip((dark - 0.06) / 0.80 * gain, 0, 1)
        Y, X = np.mgrid[0:big, 0:big] / big
        near = np.clip(1.6 - np.hypot((X - ex) / ew, (Y - ey) / eh), 0, 1)   # 1 on the figures, 0 far off
        # outlines: the brush's lines, thinned to one line and grown back to a clean pixel or two
        hp = dark - ndimage.gaussian_filter(dark, big / 70)
        lines = hp > (0.10 + 0.16 * (1.0 - near))
        lines = remove_small_objects(lines, max_size=int(big * 0.05))
        lines = dilation(skeletonize(lines), disk(1)).astype(bool)
        # masses: robes, the ox's body (half ink); hair, hooves (solid)
        mass = ndimage.gaussian_filter(dark, big / 90) * (0.10 + 0.90 * near)   # (far off: a tree, a rock: lines only)
        half = remove_small_objects(mass > 0.34, max_size=int(big * big * 0.0015))
        solid = remove_small_objects(ndimage.gaussian_filter(dark, big / 200) > 0.70, max_size=int(big * big * 0.0003)) & (near > 0.55)

        def down(m, t=0.5):
            return m.reshape(size, k, size, k).mean(axis=(1, 3)) > t
        L, H, S = down(lines, 0.30), down(half, 0.5), down(solid, 0.5)
        checker = ((xx + yy) & 1) == 0
        on = L | S | (H & checker) | (~H & (ground > dith + 0.5))
    on &= d <= 1.0
    return Image.fromarray(np.where(on, 0, 255).astype(np.uint8)).convert("1")


def main():
    src, dst = Path(sys.argv[1]), Path(sys.argv[2])
    dst.mkdir(parents=True, exist_ok=True)
    for n, c in CROP.items():
        for size, tag in ((176, "about"), (82, "label")):
            mark(src / f"{n}.jpg", size, c, empty=n == "08", gain=GAIN.get(n, 1.0)).save(dst / f"ox-{n}-{tag}.png")


if __name__ == "__main__":
    main()
