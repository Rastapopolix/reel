#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Soft Wax's logo: the power-on picture as it stands when drawn (app/boot_picture.h), each pixel a crisp square.
  python3 tools/logo.py      writes docs/img/logo.svg and docs/img/logo.png (1200 x 1200)   (needs Pillow)"""
import re
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
INK, PAPER = "#080808", "#e8e0cc"
text = (ROOT / "app/boot_picture.h").read_text()
b = bytes(int(v) for v in re.search(r"= \{(.*?)\};", text, re.S).group(1).replace("\n", "").split(",") if v.strip())
assert len(b) == 7200
on = lambda x, y: b[30 * y + (x >> 3)] >> (x & 7) & 1
path = []
for y in range(240):
    x = 0
    while x < 240:
        n = x
        while n < 240 and on(n, y):
            n += 1
        if n > x:
            path.append(f"M{x} {y}h{n - x}v1H{x}z")
        x = n + 1
out = ROOT / "docs/img"
out.mkdir(parents=True, exist_ok=True)
(out / "logo.svg").write_text(
    '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 240 240" shape-rendering="crispEdges" role="img" '
    f'aria-label="Soft Wax"><path fill="{PAPER}" d="M0 0h240v240H0z"/><path fill="{INK}" d="{"".join(path)}"/></svg>\n')
im = Image.new("P", (240, 240))
im.putpalette([int(c[i:i + 2], 16) for c in (PAPER, INK) for i in (1, 3, 5)])
im.putdata([on(x, y) for y in range(240) for x in range(240)])
im.resize((1200, 1200), Image.NEAREST).save(out / "logo.png")
