#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Soft Wax: SURFACE's crackle and hiss, from recordings (three of vinyl crackle, one of tape hiss). Each is cut to a few
# seconds, made mono, 22.05 kHz, a low cut, levelled, and kept as 8-bit mu-law in dsp/surface_samples.h; the FM-1 plays
# them back through two crossfading grains a channel, each from a random place (space.c: surface_block).
#   python3 tools/surface_samples.py CRACKLE1.wav CRACKLE2.wav CRACKLE3.wav HISS.wav     (ffmpeg, numpy)
import sys, os, subprocess, numpy as np
SR = 22050
CRACKLE_S, HISS_S = 2.5, 2.0

def load(path, sec):
    raw = subprocess.run(["ffmpeg", "-loglevel", "error", "-i", path, "-ac", "1", "-ar", str(SR), "-af", "highpass=f=30",
                          "-f", "f32le", "-"], capture_output=True, check=True).stdout
    x = np.frombuffer(raw, np.float32).astype(float)
    n = int(sec * SR)
    best, at = None, 0                              # the quietest-peaked stretch of that length (no one huge pop)
    for s in range(SR // 2, max(SR // 2 + 1, len(x) - n), SR // 4):
        p = np.abs(x[s:s + n]).max()
        if best is None or p < best: best, at = p, s
    y = x[at:at + n]
    f = int(0.01 * SR); y = y - y.mean()
    return y

def level(y, rms_db, peak):
    g = min(10 ** (rms_db / 20) / np.sqrt((y * y).mean()), peak / np.abs(y).max())
    return y * g

MU = 255.0
def mulaw(y):                                       # -1 .. 1 -> 0 .. 255
    y = np.clip(y, -1, 1)
    c = np.sign(y) * np.log1p(MU * np.abs(y)) / np.log1p(MU)
    return np.clip(np.round((c + 1) * 127.5), 0, 255).astype(np.uint8)

if len(sys.argv) != 5: sys.exit(__doc__ if False else "usage: surface_samples.py C1.wav C2.wav C3.wav HISS.wav")
cr = [level(load(p, CRACKLE_S), -14.0, 0.9) for p in sys.argv[1:4]]   # full scale here: SURFACE's gain sets the level
hs = level(load(sys.argv[4], HISS_S), -14.0, 0.9)
out = os.path.join(os.path.dirname(__file__), "..", "dsp", "surface_samples.h")
with open(out, "w") as f:
    f.write("/* SPDX-License-Identifier: GPL-3.0-only\n * Soft Wax: SURFACE's crackle (three recordings) and hiss, Theo Dainis's own (GPL-3.0 as the rest), by "
            "tools/surface_samples.py (don't edit): 22.05 kHz, mono, 8-bit mu-law, each at -14 dBFS RMS */\n")
    f.write("#define SF_SR 22050\n#define SF_CRACKLES 3\n")
    lut = [int(round(32767 * np.sign(c) * ((1 + MU) ** abs(c) - 1) / MU)) for c in (np.arange(256) / 127.5 - 1)]
    f.write("static const int16_t SF_LUT[256] = {" + ",".join(str(v) for v in lut) + "};   /* mu-law back to 16 bits */\n")
    f.write("#define SF_CR_LEN %d\n#define SF_HS_LEN %d\n" % (len(cr[0]), len(hs)))
    def arr(name, y):
        b = mulaw(y)
        f.write("static const uint8_t %s[%d] = {\n" % (name, len(b)))
        for i in range(0, len(b), 32): f.write(" " + ",".join(str(v) for v in b[i:i + 32]) + ",\n")
        f.write("};\n")
    f.write("static const uint8_t SF_CRACKLE[SF_CRACKLES][SF_CR_LEN] = {\n")
    for y in cr:
        b = mulaw(y); f.write(" {")
        f.write(",".join(str(v) for v in b)); f.write("},\n")
    f.write("};\n")
    arr("SF_HISS", hs)
print("wrote", out, sum(len(y) for y in cr) + len(hs), "bytes of samples")
