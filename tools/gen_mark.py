#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The maker's mark (app/mark.h): the herdboy riding the ox home, playing his flute, from a temple painting of the sixth
of the Ten Oxherding Pictures, drawn as Reel: rings of tape spreading from the flute, in the six reels' colours
(docs/img/mark-120.png, 120 x 120, a dot a cell of the screen's grid; mark.png and mark-day.png are the site's, larger).

  python3 tools/gen_mark.py          write app/mark.h
  python3 tools/gen_mark.py --check  exit 1 if it is out of date (make test)"""
import sys
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "app/mark.h"
# what each of the picture's colours is: 0 the ground, 1 .. 6 reel A .. F's ink, 7 ACCENT, 8 .. 13 the reels' inks faint
INK = ["000000", "FFD020", "88C0FF", "FF58B0", "60FF80", "C098FF", "40E0D0", "F0F0F0",
       "554510", "2D4055", "551D3A", "205530", "403355", "154A45"]


def main():
    im = Image.open(ROOT / "docs/img/mark-120.png").convert("RGB")
    assert im.size == (120, 120)
    v = [INK.index("%02X%02X%02X" % p) for p in (im.get_flattened_data() if hasattr(im, "get_flattened_data") else im.getdata())]
    b = [v[i] | v[i + 1] << 4 for i in range(0, len(v), 2)]
    text = ["/* made by tools/gen_mark.py from docs/img/mark-120.png: the maker's mark, the herdboy riding the ox home, playing",
            " * his flute, in Reel's rings. A nibble a cell, the left one low: 0 the ground, 1 .. 6 reel A .. F's ink, 7 ACCENT,",
            " * 8 .. 13 the reels' inks, faint */", "#ifndef REEL_MARK_H", "#define REEL_MARK_H", "#define MARK_N 120",
            "static const uint8_t MARK[MARK_N * MARK_N / 2] = {"]
    text += ["    " + ", ".join(f"0x{x:02X}" for x in b[i:i + 60]) + "," for i in range(0, len(b), 60)]
    text = "\n".join(text + ["};", "#endif"]) + "\n"
    if "--check" in sys.argv:
        if not OUT.exists() or OUT.read_text() != text:
            print("app/mark.h is out of date: python3 tools/gen_mark.py")
            sys.exit(1)
        return
    OUT.write_text(text)
    print("mark: app/mark.h")


main()
