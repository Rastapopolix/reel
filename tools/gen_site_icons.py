#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The site's icon and link card in MOSAIC's look: the six reels as rings, A to F from the outside in, a dash a beat of
each loop, as the FM-1 draws its deck. Writes docs/img/reel-icon.svg, favicon-32.png, icon-180.png and og.png (the
deck screen, docs/img/screen-deck.png from `make screens`, beside the name in the FM-1's letters).
Run: python3 tools/gen_site_icons.py (needs cairosvg, Pillow)"""
import io, math, pathlib, re
import cairosvg
from PIL import Image, ImageDraw
ROOT = pathlib.Path(__file__).resolve().parent.parent
IMG = ROOT / "docs/img"
INKS = ["#FFD020", "#88C0FF", "#FF58B0", "#60FF80", "#C096FF", "#40E0D0"]
LENS = [13, 17, 19, 23, 29, 31]


def rings(n_dash):
    o = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32">',
         '<!-- Made by tools/gen_site_icons.py: Reel, the six reels as MOSAIC\'s rings -->',
         '<rect width="32" height="32" rx="4" fill="#000"/>']
    for i in range(6):
        r, w = 14.2 - i * 2.1, 1.5
        n = n_dash[i]
        for k in range(n):
            a0 = -math.pi / 2 + 2 * math.pi * k / n + 0.45 * i
            a1 = a0 + 2 * math.pi / n * 0.7
            x0, y0, x1, y1 = 16 + r * math.cos(a0), 16 + r * math.sin(a0), 16 + r * math.cos(a1), 16 + r * math.sin(a1)
            o.append(f'<path d="M{x0:.2f} {y0:.2f}A{r:.2f} {r:.2f} 0 0 1 {x1:.2f} {y1:.2f}" stroke="{INKS[i]}" stroke-width="{w}" fill="none"/>')
    o.append('<circle cx="16" cy="16" r="2" fill="#F0F0F0"/></svg>\n')
    return "\n".join(o)


svg = rings([10, 9, 8, 7, 6, 5])                         # (fewer dashes than the loops' beats: legible at 16 px)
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
og.paste(Image.open(IMG / "screen-deck.png").convert("RGB").resize((480, 480), Image.NEAREST), (75, 75))
text(og, "REEL", 640, 190, 22, INKS[0])
text(og, "TAPE LOOPS", 644, 380, 6, "#F0F0F0")
text(og, "FOR THE FM-1", 644, 440, 6, "#F0F0F0")
d = ImageDraw.Draw(og)
for i, c in enumerate(INKS):
    d.rectangle([i * 200, 0, i * 200 + 199, 11], fill=c)
    d.rectangle([i * 200, 618, i * 200 + 199, 629], fill=c)
og.save(IMG / "og.png")
print("reel-icon.svg, favicon-32.png, icon-180.png, og.png")
