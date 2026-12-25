#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The project page's picture: the deck without its dials (tests/screens.c, hero), the ground see-through so the page's
own shows. From `make screens`: hero.ppm and hero-day.ppm to docs/img/hero.png and hero-day.png."""
import pathlib, sys
from PIL import Image
OUT = pathlib.Path(__file__).resolve().parent.parent / "docs/img"
for n in ("hero", "hero-day"):
    im = Image.open(pathlib.Path(sys.argv[1]) / f"{n}.ppm").convert("RGBA")
    g = im.getpixel((0, 0))
    im.putdata([(0, 0, 0, 0) if p == g else p for p in im.getdata()])
    im.save(OUT / f"{n}.png")
print("hero.png, hero-day.png")
