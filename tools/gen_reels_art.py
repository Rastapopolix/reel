#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Reel's pictures for the site and the README: six tape spools round a capstan (the screen's layout D), in the
leader colours. Writes docs/img/reels.svg (the hero, on the site's blue), docs/img/reel-icon.svg, docs/img/og.png (the link preview, drawn from reels.svg with cairosvg) and three mock-ups of the
FM-1's screen (black). Run: python3 tools/gen_reels_art.py"""
import math, pathlib
ROOT = pathlib.Path(__file__).resolve().parent.parent
LC = ["#F2C14E", "#E8603C", "#5FBF8F", "#4FA3D9", "#E9E4D4", "#C77DD9"]
LENS = [13, 17, 19, 23, 29, 31]; ANG = [-90, -30, 30, 90, 150, 210]
HX = HY = 120; HR = 24; ORB = 74; RR = 4.5
G = ' shape-rendering="geometricPrecision"'

def reel_svg(fg, bg, uid, size=480, off=0.0, sel=None, pointer=False, ticks=True, label=None, place=False):
    """layout D, bold: each loop a belt of its colour, each spool solid colour with a hub; reel E ink on paper, cream on black"""
    cols = list(LC)
    if bg == "#e8e0cc": cols[4] = "#080808"
    if bg == WHITE: cols[4] = NAVY                        # (the site by day: cream would vanish on white)
    band = WHITE if bg != WHITE else NAVY                 # (the notes: bands across the tape, edged in the ground)
    def spool(i):
        a = math.radians(ANG[i] + off); r = 12 + (LENS[i] - 13) * 0.8
        return HX + ORB * math.cos(a), HY + ORB * math.sin(a), r, a
    o = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{size}" height="{size}" viewBox="0 0 240 240" role="img" aria-label="{label or "Reel: six tape spools round a capstan"}">', f'<rect width="240" height="240" fill="{bg}"/>']
    for i in range(6):
        sx, sy, r1, a = spool(i)
        qx, qy = HX + (HR + 1) * math.cos(a), HY + (HR + 1) * math.sin(a)
        dx, dy = qx - sx, qy - sy; d = math.hypot(dx, dy); th = math.atan2(dy, dx); ph = math.acos((r1 - RR) / d)
        pts = [(sx + r1 * math.cos(th + ph + (2 * math.pi - 2 * ph) * k / 40), sy + r1 * math.sin(th + ph + (2 * math.pi - 2 * ph) * k / 40)) for k in range(41)]
        pts += [(qx + RR * math.cos(th - ph + 2 * ph * k / 8), qy + RR * math.sin(th - ph + 2 * ph * k / 8)) for k in range(9)]
        pts.append(pts[0])
        op = 1 if sel is None or sel == i else 0.3
        c = cols[i]
        o.append(f'<g opacity="{op}">')
        o.append(f'<polyline points="{" ".join(f"{x:.1f},{y:.1f}" for x, y in pts)}" fill="none" stroke="{c}" stroke-width="3.5" stroke-linejoin="round"{G}/>')
        o.append(f'<circle cx="{sx:.1f}" cy="{sy:.1f}" r="{r1-2:.1f}" fill="{c}"{G}/>')
        h = max(4.5, r1 * 0.36)
        o.append(f'<circle cx="{sx:.1f}" cy="{sy:.1f}" r="{h:.1f}" fill="{bg}"{G}/>')
        for k in range(3):
            b = math.radians(-90 + 120 * k + 20 * i)
            o.append(f'<line x1="{sx + h*0.9*math.cos(b):.1f}" y1="{sy + h*0.9*math.sin(b):.1f}" x2="{sx + (r1-4)*math.cos(b):.1f}" y2="{sy + (r1-4)*math.sin(b):.1f}" stroke="{bg}" stroke-width="2"{G}/>')
        o.append(f'<circle cx="{sx:.1f}" cy="{sy:.1f}" r="1.4" fill="{fg}"{G}/>')
        if place and sel == i:                            # (its roller lit: a note at the playhead)
            o.append(f'<circle cx="{qx:.1f}" cy="{qy:.1f}" r="3.4" fill="{fg}"{G}/>')
        if ticks:
            for f in ((0.2, 0.7), (0.1, 0.45, 0.8), (0.3, 0.6), (0.15, 0.5, 0.85), (0.25, 0.55, 0.9), (0.4, 0.75))[i]:
                b = th + ph + (2 * math.pi - 2 * ph) * f
                o.append(f'<line x1="{sx + (r1-1.8)*math.cos(b):.1f}" y1="{sy + (r1-1.8)*math.sin(b):.1f}" x2="{sx + (r1+1.8)*math.cos(b):.1f}" y2="{sy + (r1+1.8)*math.sin(b):.1f}" stroke="{bg}" stroke-width="6"{G}/>')
                o.append(f'<line x1="{sx + (r1-1.8)*math.cos(b):.1f}" y1="{sy + (r1-1.8)*math.sin(b):.1f}" x2="{sx + (r1+1.8)*math.cos(b):.1f}" y2="{sy + (r1+1.8)*math.sin(b):.1f}" stroke="{band}" stroke-width="3.6"{G}/>')
        o.append('</g>')
    o.append(f'<circle cx="{HX}" cy="{HY}" r="{HR}" fill="{bg}" stroke="{fg}" stroke-width="2"{G}/>')
    o.append(f'<rect x="{HX-17}" y="{HY-8}" width="34" height="14" fill="{fg}"/>')
    o.append(f'<text x="{HX}" y="{HY+3.5}" font-family="Tessera Mono, monospace" font-size="10" fill="{bg}" text-anchor="middle" letter-spacing="1">0427</text>')
    if pointer:
        o.append(f'<polygon points="115,2 125,2 120,11" fill="{fg}"/>')
    o.append('</svg>')
    return "".join(o)


NAVY, WHITE, SCR = "#16295A", "#FFFFFF", "#E9E4D4"

def main():
    img = ROOT / "docs/img"
    out = {
        "reels.svg": reel_svg(WHITE, NAVY, "hero", 480, label="Reel: six coloured tape spools round a capstan"),
        "reels-day.svg": reel_svg(NAVY, WHITE, "day", 480, label="Reel: six coloured tape spools round a capstan"),
        "reel-icon.svg": reel_svg(WHITE, NAVY, "icon", 64, ticks=False, label="Reel"),
        "screen-reels.svg": reel_svg(SCR, "#000000", "a", 240, label="The screen: six reels round the capstan"),
        "screen-choose.svg": reel_svg(SCR, "#000000", "b", 240, off=-120, sel=2, pointer=True, label="Choosing a reel: the ring turned, the green reel under the pointer"),
        "screen-place.svg": reel_svg(SCR, "#000000", "c", 240, off=-120, sel=2, pointer=True, place=True, label="Placing: a note of the chosen reel turned to its playhead at the capstan"),
    }
    for name, svg in out.items():
        (img / name).write_text(svg + "\n")
        print("wrote", "docs/img/" + name)
    try:                                                  # the link preview (1200 x 630), if cairosvg is here
        import cairosvg, io
        from PIL import Image
        png = cairosvg.svg2png(url=str(img / "reels.svg"), output_width=600, output_height=600)
        can = Image.new("RGB", (1200, 630), (0x16, 0x29, 0x5A)); can.paste(Image.open(io.BytesIO(png)).convert("RGB"), (300, 15))
        can.save(img / "og.png"); print("wrote docs/img/og.png")
    except ImportError:
        print("(og.png not redrawn: pip install cairosvg pillow)")

if __name__ == "__main__":
    main()
