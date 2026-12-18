#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The record's dust as a list (app/rec_dust.h): every place on the record (1024 angles x 128 radii) where rec_dust()
(app/record.c) gives anything, specks and the three scratches. The screen draws the dust from it in a pass of its own,
a few pixels a speck, instead of hashing every pixel of every frame. The same sums as rec_hash and REC_SCRATCH: change
them together.

  python3 tools/gen_dust.py          write app/rec_dust.h
  python3 tools/gen_dust.py --check  exit 1 if it is out of date (make test)"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "app/rec_dust.h"
M = 0xFFFFFFFF
SCRATCH = ((52, 130, 60), (77, 610, 85), (101, 900, 30))   # REC_SCRATCH: radius, from, length


def rec_hash(a, b):
    h = ((a * 0x9E3779B1) ^ (b * 0x85EBCA77)) & M
    h ^= h >> 15
    h = (h * 0x2C1B3C6D) & M
    h ^= h >> 12
    return h


def dust(a, r):
    if (rec_hash(a, r) & 0xFFFF) < 0x60:
        return True
    return any(r == sr and ((a - fr) & 1023) < ln for sr, fr, ln in SCRATCH)


def text():
    cells = [(r, a) for r in range(128) for a in range(1024) if dust(a, r)]
    body = ",\n".join("    " + ", ".join(f"{{{r}, {a}}}" for r, a in cells[k:k + 8]) for k in range(0, len(cells), 8))
    return (f"/* SPDX-License-Identifier: GPL-3.0-only\n * Soft Wax: where the record's dust is: {len(cells)} places of 131072, each"
            f" {{radius, angle (1/1024 turn)}},\n * by radius. Made by tools/gen_dust.py: don't edit by hand. */\n"
            f"#define REC_DUSTN {len(cells)}\nstatic const uint16_t REC_DUSTL[REC_DUSTN][2] = {{\n{body}}};\n")


if __name__ == "__main__":
    t = text()
    if "--check" in sys.argv:
        if not OUT.exists() or OUT.read_text() != t:
            sys.exit("app/rec_dust.h is out of date: python3 tools/gen_dust.py")
        print("dust: up to date")
    else:
        OUT.write_text(t)
        print("app/rec_dust.h written")
