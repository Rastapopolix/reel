#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Soft Wax: the WAVE engine's eight tables, made here from nothing but sums of harmonics and simple shapes (no samples,
# no one else's tables). Each table: 8 frames, each its first 64 harmonics (cosine and sine parts, int16), every frame
# as loud as a saw (RMS 0.55), its peak 1.8 at most. Writes dsp/wavetables.h; the FM-1 makes its band-limited cycles from these.
#   python3 tools/wavetables.py            (numpy)
import numpy as np, os
F, H, N = 8, 64, 4096
NAMES = ["VOCAL", "GLASS", "REED", "HOLLOW", "METAL", "WORN", "CHORD", "SID"]
h = np.arange(1, H + 1, dtype=float)
rng = np.random.default_rng(382)

def spec_frames(fn):                          # fn(t) -> complex spectrum over h (a frame at t, 0..1)
    return [fn(i / (F - 1)) for i in range(F)]

def from_wave(x):                             # a cycle (N samples) -> its first H harmonics
    X = np.fft.rfft(x) / (N / 2)
    return X[1:H + 1]

def vocal(t):                                 # vowels from oo to ee, three formants over a voice at 130 Hz
    V = [(300, 870, 2240), (460, 900, 2400), (590, 880, 2540), (730, 1090, 2440),
         (660, 1720, 2410), (530, 1840, 2480), (400, 2100, 2600), (270, 2290, 3010)]
    u = t * (len(V) - 1); i = min(int(u), len(V) - 2); f = u - i
    fm = [(1 - f) * a + f * b for a, b in zip(V[i], V[i + 1])]
    hz = 130.0 * h
    a = sum(g * np.exp(-((hz - F0) / bw) ** 2) for F0, bw, g in zip(fm, (90, 120, 180), (1.0, 0.7, 0.35)))
    return (a + 0.02) / h ** 0.4 * np.exp(1j * np.pi * 0.5)

PH_GLASS = rng.uniform(0, 2 * np.pi, H)
def glass(t):                                 # a few far apart partials, the bright ones rising
    P = [1, 2, 4, 7, 11, 17, 24, 33, 45, 58]
    a = np.zeros(H); c = 1 + t * 7
    for k, p in enumerate(P): a[p - 1] = (1.0 if k == 0 else 0.0) + 0.8 * np.exp(-((k - c) ** 2) / 3.0)
    return a * np.exp(1j * PH_GLASS)

def reed(t):                                  # odd harmonics, then the even ones and brightness come in
    b = 4 + 26 * t
    a = np.where(h % 2 == 1, 1.0, 0.55 * t) / h * np.exp(-h / b) * (1 + 1.5 * np.exp(-((h - 3 - 4 * t) ** 2) / 4))
    return a * np.exp(-1j * np.pi / 2)

def hollow(t):                                # a square narrowing to a thin pulse
    d = 0.5 - 0.44 * t
    return np.sin(np.pi * h * d) / h * np.exp(-h / 48) + 0j

PH_METAL = rng.uniform(0, 2 * np.pi, H)
def metal(t):                                 # a ring modulator's comb over the harmonics
    k = 0.13 + 0.27 * t
    return np.abs(np.sin(np.pi * h * k)) / h ** 0.35 * np.exp(-h / 40) * np.exp(1j * PH_METAL)

WEAR = rng.uniform(0.3, 1.0, H); SMEAR = rng.uniform(-1, 1, H)
def worn(t):                                  # a soft saturated saw, darker and more worn along
    ph = np.arange(N) / N
    x = np.tanh(2.2 * (1 - 2 * ph) + 0.4 * np.sin(2 * np.pi * ph))
    X = from_wave(x) * np.exp(-h / (34 - 28 * t))
    return X * (1 - t + t * WEAR) * np.exp(1j * 1.4 * t * SMEAR)

DUST = rng.uniform(0, 1, H) * (rng.uniform(0, 1, H) < 0.3)
def chord(t):                                 # a minor 7th in the harmonics (10:12:15:18) over a soft root, dusting up
    a = np.zeros(H); a[0] = 1.0; a[1] = 0.45
    for k, g in zip((10, 12, 15, 18), (0.6, 0.5, 0.55, 0.4)):
        for m, gm in ((1, 1.0), (2, 0.35 * t), (3, 0.15 * t)):
            if k * m <= H: a[k * m - 1] += g * gm * (0.6 + 0.6 * t)
    a += 0.08 * t * DUST
    return a * np.exp(1j * np.pi * 0.5 * (h % 3))

def sid(t):                                   # the 6581's shapes, as 12-bit numbers: TRI, SAW, their AND, PULSE and its mixes
    i = int(round(t * (F - 1)))
    p = (np.arange(N) * 4096 // N).astype(int)
    tri = np.where(p < 2048, p * 2, (4095 - p) * 2) & 0xFFF; saw = p
    pul = lambda w: np.where(p < int(4096 * w), 0xFFF, 0)
    W = [tri, saw, tri & saw, pul(0.5), pul(0.5) & saw, pul(0.5) & tri, pul(0.25), pul(0.125)][i]
    x = W / 2047.5 - 1.0
    return from_wave(x - x.mean())

out = []
for fn in (vocal, glass, reed, hollow, metal, worn, chord, sid):
    frames = []
    for X in spec_frames(fn):
        ph = np.arange(256) / 256
        y = sum((X[k].real * np.cos(2 * np.pi * (k + 1) * ph) - X[k].imag * np.sin(2 * np.pi * (k + 1) * ph)) for k in range(H))
        X = X * min(0.55 / np.sqrt((y * y).mean()), 1.8 / np.abs(y).max())   # as loud as a saw, the peak 1.8 at most
        frames.append(X)
    out.append(frames)
q = lambda v: int(np.clip(round(v * 16384), -32767, 32767))
path = os.path.join(os.path.dirname(__file__), "..", "dsp", "wavetables.h")
with open(path, "w") as f:
    f.write("/* SPDX-License-Identifier: GPL-3.0-only\n * Soft Wax: the WAVE engine's tables, made by tools/wavetables.py (don't edit). "
            "WT_SPEC[table][frame][harmonic 1..64]: cosine, sine parts, 16384 = 1 */\n")
    f.write("static const char *const WT_NAME[%d] = {%s};\n" % (len(NAMES), ", ".join('"%s"' % n for n in NAMES)))
    f.write("static const int16_t WT_SPEC[%d][%d][%d][2] = {\n" % (len(out), F, H))
    for frames in out:
        f.write(" {\n")
        for X in frames:
            f.write("  {" + ",".join("{%d,%d}" % (q(c.real), q(-c.imag)) for c in X) + "},\n")
        f.write(" },\n")
    f.write("};\n")
print("wrote", path)
