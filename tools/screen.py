#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Soft Wax: a sketch of the main screen, drawn from the engine (host only; not the firmware's UI code).

  SW_VIS=1 build/render out SCENE              writes out/SCENE.vis beside out/SCENE.wav
  python3 tools/screen.py out/SCENE OUT.mp4 [--font PATH/mo_font.h] [--ink RRGGBB]

The screen is a record. It turns once a bar under a fixed needle at the top. The 16 steps sit on its rim: a stab
leaves a mark on its step. The four delay lines are four grooves (A outermost): wherever a line's echo sounds, it
cuts a mark into its groove at that point of the bar, as bright as the echo is loud, and the mark wears away over
about a bar. A 3/16 echo lands three steps after its stab, the next repeat three later and fainter; high feedback
fills a groove; PURGE wipes the record. HOLD locks a groove (its marks stop wearing); REVERSE is shown by its letter.
1-bit, one ink: everything is drawn in grey, then dithered, with dust that turns with the record and a little grain.
"""
import argparse
import re
import subprocess
from pathlib import Path

import cv2
import numpy as np

W = 240
SCALE = 3
NB = 256                                   # bins of a groove (a bar)
CX = CY = 120
GROOVES = [(96, 7), (85, 7), (74, 7), (63, 7)]    # radius, width: A..D
RIM_R = 109
LABEL_R = 40
NOTE = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"]


def load_font(path):
    body = re.search(r"MO_FONT\[\d+\]\[7\] = \{(.*?)\n\};", Path(path).read_text(), re.S).group(1)
    rows = [tuple(int(v) for v in m.split(",")) for m in re.findall(r"\{([\d,\s]+)\}", body)]
    return {chr(0x20 + i): r for i, r in enumerate(rows[:91])}


def text(img, font, s, x, y, v=1.0, scale=1):
    """the 5 x 7 face; x, y the top left; v the grey to draw with"""
    for ch in s:
        g = font.get(ch, font["?"])
        for r, bits in enumerate(g):
            for c in range(5):
                if bits >> (4 - c) & 1:
                    img[y + r * scale:y + (r + 1) * scale, x + c * scale:x + (c + 1) * scale] = v
        x += 6 * scale
    return x


def text_w(s, scale=1):
    return 6 * scale * len(s) - scale


LS = 4                                     # the label is drawn this many times finer, then turned and brought down


def make_label(font, chord, bpm, grain):
    """the label as a texture: ink with a fixed grain, the chord and the tempo printed on it, LS times finer"""
    n = (2 * LABEL_R + 2) * LS
    c = n / 2
    yy, xx = np.mgrid[0:n, 0:n].astype(np.float32)
    r = np.hypot(xx + 0.5 - c, yy + 0.5 - c)
    lab = np.where(r <= LABEL_R * LS, 0.92, 0.0).astype(np.float32)
    lab *= 1.0 - grain
    text(lab, font, chord, int(c - text_w(chord, 2 * LS) / 2), int(c - 18 * LS), 0.0, 2 * LS)
    text(lab, font, bpm, int(c - text_w(bpm, LS) / 2), int(c + 8 * LS), 0.0, LS)
    return lab


BAYER = (np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) + 0.5) / 16.0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("base", help="out/SCENE: SCENE.wav and SCENE.vis")
    ap.add_argument("out")
    ap.add_argument("--font", default=str(Path(__file__).resolve().parents[1] / "tessera/firmware/src/mo_font.h"))
    ap.add_argument("--ink", default="e8e0cc")
    ap.add_argument("--chord", default="m9")
    a = ap.parse_args()
    font = load_font(a.font)
    vis = np.fromfile(a.base + ".vis", dtype=np.float32).reshape(-1, 16)
    ink = np.array([int(a.ink[i:i + 2], 16) for i in (0, 2, 4)], np.float32)
    bg = np.array([8, 8, 8], np.float32)
    rng = np.random.default_rng(7)

    yy, xx = np.mgrid[0:W, 0:W].astype(np.float32)
    dx, dy = xx + 0.5 - CX, yy + 0.5 - CY
    rad = np.hypot(dx, dy)
    theta = np.mod(np.arctan2(dx, -dy), 2 * np.pi)       # 0 at the top, clockwise
    thbin = (theta / (2 * np.pi) * NB).astype(np.int32)
    rings = [(np.abs(rad - r) <= w / 2) for r, w in GROOVES]
    hair = [(np.abs(rad - r) <= 0.6) for r, w in GROOVES]
    disc = rad <= RIM_R + 4
    label = rad <= LABEL_R
    hole = rad <= 3

    # dust and scratches, fixed to the record: (record angle bin, radius) -> grey
    dust = np.zeros((NB * 4, 128), np.float32)
    for _ in range(140):
        dust[rng.integers(0, NB * 4), rng.integers(LABEL_R + 2, RIM_R)] = rng.uniform(0.5, 1.0)
    for _ in range(3):                                   # scratches: short arcs
        r0, b0, n = rng.integers(LABEL_R + 6, RIM_R - 4), rng.integers(0, NB * 4), rng.integers(20, 90)
        dust[(b0 + np.arange(n)) % (NB * 4), r0] = np.maximum(dust[(b0 + np.arange(n)) % (NB * 4), r0], 0.35)
    thbin4 = (theta / (2 * np.pi) * NB * 4).astype(np.int32)
    radi = np.clip(rad.astype(np.int32), 0, 127)

    groove = np.zeros((4, NB), np.float32)
    steps = np.zeros(16, np.float32)
    last_pos = 0.0
    chord = "C" + a.chord
    label_chord, label_tex = None, None
    g1 = rng.normal(0, 0.09, ((2 * LABEL_R + 2), (2 * LABEL_R + 2))).astype(np.float32)
    label_grain = np.clip(np.repeat(np.repeat(np.abs(g1), LS, 0), LS, 1), 0, 0.5)   # fixed to the label

    W3 = W * SCALE
    wav = a.base + ".wav"
    ff = subprocess.Popen(["ffmpeg", "-loglevel", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W3}x{W3}",
                           "-r", "30", "-i", "-", "-i", wav, "-c:v", "libx264", "-preset", "veryfast", "-crf", "18",
                           "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "192k", "-shortest", a.out], stdin=subprocess.PIPE)
    for f in vis:
        t, pos = f[0], f[1]
        rms = f[2:6]
        stab, root_purge = f[6], f[7]
        purge = (root_purge - np.floor(root_purge)) > 0.0005
        holds, revs = f[8:12] > 0.5, f[12:16] > 0.5
        bar_pos = (pos % 16.0) / 16.0                       # 0..1 round the record
        # the grooves: cut where the needle is now, wear everything else
        b0, b1 = int(last_pos * NB), int(bar_pos * NB)
        span = range(b0, b1 + 1) if b1 >= b0 else list(range(b0, NB)) + list(range(0, b1 + 1))
        lvl = np.clip((20 * np.log10(np.maximum(rms, 1e-6)) + 55.0) / 33.0, 0.0, 1.0)   # -55..-22 dB
        for i in range(4):
            wear = 0.6 if purge else (1.0 if holds[i] else 0.986)
            groove[i] *= wear
            for b in span:
                groove[i, b % NB] = max(groove[i, b % NB], lvl[i])
        last_pos = bar_pos
        steps *= 0.995
        if stab > 0.5:
            steps[int(pos) % 16] = 1.0
            root = int(np.floor(root_purge))
            chord = NOTE[root % 12] + a.chord

        rot = int(bar_pos * NB)
        img = np.zeros((W, W), np.float32)
        for i in range(4):
            idx = (rot - thbin) % NB                        # clockwise: what was cut moves off to the right
            v = groove[i][idx]
            img[hair[i]] = np.maximum(img[hair[i]], 0.13)
            m = rings[i]
            img[m] = np.maximum(img[m], v[m] ** 0.8)
        # dust turning with the record
        d = dust[(rot * 4 - thbin4) % (NB * 4), radi]
        img = np.maximum(img, d * disc * (1 - label))
        # the rim's 16 steps: a dot each, a square where a stab was, the one under the needle bigger
        for s in range(16):
            ang = (bar_pos - (s + 0.5) / 16.0) * 2 * np.pi        # steps to come approach from the left
            x, y = CX + RIM_R * np.sin(ang), CY - RIM_R * np.cos(ang)
            k = 2 if steps[s] > 0.3 else 1
            v = 1.0 if steps[s] > 0.3 else 0.5
            img[int(y) - k:int(y) + k + 1, int(x) - k:int(x) + k + 1] = np.maximum(
                img[int(y) - k:int(y) + k + 1, int(x) - k:int(x) + k + 1], v)
        # the label turns with the record: its grain, the chord and the tempo printed on it
        if chord != label_chord:
            label_tex, label_chord = make_label(font, chord, "110", label_grain), chord
        n = label_tex.shape[0]
        M = cv2.getRotationMatrix2D((n / 2, n / 2), -bar_pos * 360.0, 1.0)
        turned = cv2.warpAffine(label_tex, M, (n, n), flags=cv2.INTER_LINEAR, borderValue=0.0)
        small = cv2.resize(turned, (n // LS, n // LS), interpolation=cv2.INTER_AREA)
        y0, x0 = CY - n // LS // 2, CX - n // LS // 2
        sub = img[y0:y0 + n // LS, x0:x0 + n // LS]
        lm = label[y0:y0 + n // LS, x0:x0 + n // LS]
        sub[lm] = small[lm]
        img[hole] = 0.0
        # the needle: fixed at the top
        img[2:CY - LABEL_R - 2, CX] = 1.0
        img[2:6, CX - 2:CX + 3] = 1.0
        # the lines' letters beside the needle, with HOLD / REVERSE
        for i, (r, w) in enumerate(GROOVES):
            tag = "ABCD"[i] + ("H" if holds[i] else "R" if revs[i] else "")
            text(img, font, tag, CX + 4, CY - r - 3, 1.0)
        text(img, font, "SOFT WAX", 4, W - 10, 1.0)
        if purge:
            text(img, font, "PURGE", W - text_w("PURGE") - 4, W - 10, 1.0)
        # 1-bit: grain, then ordered dither
        grain = rng.normal(0, 0.06, img.shape).astype(np.float32) * (img > 0.02) * ~label   # the label has its own
        img = np.clip(img + grain, 0, 1)
        bits = img > np.tile(BAYER, (W // 4, W // 4))
        rgb = np.where(bits[..., None], ink, bg).astype(np.uint8)
        rgb = np.repeat(np.repeat(rgb, SCALE, 0), SCALE, 1)
        ff.stdin.write(rgb.tobytes())
    ff.stdin.close()
    ff.wait()


if __name__ == "__main__":
    main()
