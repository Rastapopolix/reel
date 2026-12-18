#!/usr/bin/env python3
"""The eighth picture (ox and herdsman both forgotten): Soft Wax's own ensō (docs/img/logo.png), nothing inside it,
its outer edge on the frame's circle.  enso8.py LOGO OUT_DIR"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
from scipy import ndimage

logo = np.asarray(Image.open(sys.argv[1]).convert("L"), np.float32) / 255.0   # 1200 px: the 240 px logo five times
ink = logo < 0.5
lab, n = ndimage.label(ink)
sizes = ndimage.sum(ink, lab, range(1, n + 1))
big = np.isin(lab, 1 + np.nonzero(sizes > 4000)[0])          # the stroke's pieces (not the lettering, dots, specks)
ys, xs = np.nonzero(big)
cy, cx = (ys.min() + ys.max()) / 2.0, (xs.min() + xs.max()) / 2.0
d = np.hypot(xs - cx, ys - cy)
R = np.percentile(d, 99.7)                                   # the stroke's outer edge
Y, X = np.mgrid[0:ink.shape[0], 0:ink.shape[1]]
D = np.hypot(X - cx, Y - cy)
inner = np.percentile(d, 0.3)
keep = ink & (D >= inner * 0.97) & (D <= R * 1.01)           # the stroke and its grain; inside it, nothing
out = Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
for size, tag in ((176, "about"), (82, "label")):
    r = R * 1.0
    crop = Image.fromarray(np.where(keep, 0, 255).astype(np.uint8)).crop((int(cx - r), int(cy - r), int(cx + r), int(cy + r)))
    a = np.asarray(crop.resize((size, size), Image.BOX), np.float32) / 255.0
    B8 = np.array([[0, 32, 8, 40, 2, 34, 10, 42], [48, 16, 56, 24, 50, 18, 58, 26], [12, 44, 4, 36, 14, 46, 6, 38],
                   [60, 28, 52, 20, 62, 30, 54, 22], [3, 35, 11, 43, 1, 33, 9, 41], [51, 19, 59, 27, 49, 17, 57, 25],
                   [15, 47, 7, 39, 13, 45, 5, 37], [63, 31, 55, 23, 61, 29, 53, 21]], np.float32)
    dark = np.clip((1.0 - a - 0.08) / 0.84, 0, 1)        # the grooves' grey: dithered, as the mark's washes
    on = dark * 64.0 > np.tile(B8, (size // 8 + 1, size // 8 + 1))[:size, :size] + 0.5
    yy, xx = np.mgrid[0:size, 0:size]
    on &= np.hypot(xx + 0.5 - size / 2, yy + 0.5 - size / 2) <= size / 2
    Image.fromarray(np.where(on, 0, 255).astype(np.uint8)).convert("1").save(out / f"ox-08-{tag}.png")
print(f"centre {cx:.0f},{cy:.0f}  outer r {R:.0f}  inner r {inner:.0f} (of 1200)")
