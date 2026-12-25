#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The site's icon, Reel's logo (turquoise on black, one of Tessera's inks; the family's logos have one each), and the link
card in MOSAIC's look. Writes docs/img/reel-icon.svg, favicon-32.png, icon-180.png and og.png (the
deck, docs/img/hero.png from `make screens`, beside the name in the FM-1's letters).
Run: python3 tools/gen_site_icons.py (needs cairosvg, Pillow)"""
import io, math, pathlib, re
import cairosvg
from PIL import Image, ImageDraw
ROOT = pathlib.Path(__file__).resolve().parent.parent
IMG = ROOT / "docs/img"
INKS = ["#FFD020", "#88C0FF", "#FF58B0", "#60FF80", "#C096FF", "#40E0D0"]


LOGO = "#40E0D0"                                         # turquoise: Reel's ink in the family (one each, on black)


def f(v):
    return ("%.2f" % v).rstrip("0").rstrip(".")


def logo():
    """Reel's logo: four loops of tape round a hub, each its own number of dashes, so they never line up."""
    o = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32">',
         "<!-- Made by tools/gen_site_icons.py: Reel's logo -->", '<rect width="32" height="32" fill="#000"/>']
    for i, (r, n) in enumerate(((14, 13), (10.8, 11), (7.6, 7), (4.4, 5))):
        d = ""
        for k in range(n):
            a, b = ((k + i * .31 + e) * 2 * math.pi / n for e in (-.35, .35))
            d += f"M{f(16 + r * math.cos(a))} {f(16 + r * math.sin(a))}A{f(r)} {f(r)} 0 0 1 {f(16 + r * math.cos(b))} {f(16 + r * math.sin(b))}"
        o.append(f'<path d="{d}" stroke="{LOGO}" stroke-width="2" fill="none"/>')
    o.append(f'<circle cx="16" cy="16" r="1.7" fill="{LOGO}"/></svg>\n')
    return "\n".join(o)


svg = logo()
(IMG / "reel-icon.svg").write_text(svg)
for size, name in ((32, "favicon-32.png"), (180, "icon-180.png")):
    Image.open(io.BytesIO(cairosvg.svg2png(bytestring=svg.encode(), output_width=size, output_height=size))).save(IMG / name)

font = {}
rows = re.findall(r"\{\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+)\}", (ROOT / "tessera/firmware/src/mo_font.h").read_text())
for i, r in enumerate(rows):
    font[chr(32 + i)] = [int(v) for v in r]


def text(im, s, x, y, k, col):
    d = ImageDraw.Draw(im)
    for n, ch in enumerate(s):
        g = font.get(ch, font["?"])
        for ry in range(7):
            for cx in range(5):
                if g[ry] >> (4 - cx) & 1:
                    d.rectangle([x + (n * 6 + cx) * k, y + ry * k, x + (n * 6 + cx) * k + k - 1, y + ry * k + k - 1], fill=col)


og = Image.new("RGB", (1200, 630), "#000000")
deck = Image.open(IMG / "hero.png").resize((480, 480), Image.NEAREST)
og.paste(deck, (75, 75), deck)
text(og, "REEL", 640, 190, 22, INKS[0])
text(og, "TAPE LOOPS", 644, 380, 6, "#F0F0F0")
text(og, "FOR THE FM-1", 644, 440, 6, "#F0F0F0")
d = ImageDraw.Draw(og)
for i, c in enumerate(INKS):
    d.rectangle([i * 200, 0, i * 200 + 199, 11], fill=c)
    d.rectangle([i * 200, 618, i * 200 + 199, 629], fill=c)
og.save(IMG / "og.png")
print("reel-icon.svg, favicon-32.png, icon-180.png, og.png")
