#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The maker's mark (app/mark.h): the herdboy riding the ox home, playing his flute (the sixth of the Ten Oxherding
Pictures), from Theo's photo of a temple painting, drawn in Soft Wax's ink. Two sizes, each a one-bit PNG in docs/img:
mark-label.png (82 x 82, the record's label at power-on) and mark-about.png (176 x 176, ABOUT's card). Black: ink.

  python3 tools/gen_mark.py          write app/mark.h
  python3 tools/gen_mark.py --check  exit 1 if it is out of date (make test)"""
import sys
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "app/mark.h"


def rows(name, path):
    im = Image.open(path).convert("L")
    w, h = im.size
    px = im.load()
    stride = (w + 7) // 8
    out = [f"#define {name}_N {w}", f"static const uint8_t {name}[{h} * {stride}] = {{   /* a row each, {stride} bytes, bit 0 the left */"]
    for y in range(h):
        b = []
        for i in range(stride):
            v = 0
            for k in range(8):
                x = 8 * i + k
                if x < w and px[x, y] < 128:
                    v |= 1 << k
            b.append(f"0x{v:02X}")
        out.append("    " + ", ".join(b) + ",")
    out.append("};")
    return out


def main():
    text = ["/* made by tools/gen_mark.py from docs/img/mark-label.png and docs/img/mark-about.png: the maker's mark,",
            " * the herdboy riding the ox home, playing his flute. One bit a pixel, set: ink */",
            "#ifndef SOFTWAX_MARK_H", "#define SOFTWAX_MARK_H",
            *rows("MARK_LABEL", ROOT / "docs/img/mark-label.png"), *rows("MARK_ABOUT", ROOT / "docs/img/mark-about.png"), "#endif"]
    text = "\n".join(text) + "\n"
    if "--check" in sys.argv:
        if not OUT.exists() or OUT.read_text() != text:
            print("app/mark.h is out of date: python3 tools/gen_mark.py")
            sys.exit(1)
        return
    OUT.write_text(text)
    print("mark: app/mark.h")


main()
