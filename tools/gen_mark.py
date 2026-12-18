#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The maker's mark (app/mark.h): the herdboy riding the ox home, playing his flute (the sixth of the Ten Oxherding
Pictures), from Theo's photo of a temple painting, drawn in Soft Wax's ink. Two sizes, each a one-bit PNG in docs/img:
mark-label.png (82 x 82, the record's label at power-on) and mark-about.png (176 x 176, ABOUT's card). Black: ink.
With them the other nine of the ten pictures (docs/img/ox-NN.png, 176 x 176, the herdboy's sixth being the mark itself):
ABOUT past the manual's code, as many as the presets' saves have reached (Theo 2026-12-19). From Tensho Shubun's set
(15th c., Shokoku-ji; public domain, Wikimedia Commons), the herdsman close up as the mark is; the eighth (both
forgotten) is Soft Wax's own enso, empty. Kept PackBits-packed (OX_PICS; OX_AT[i]: where picture i starts).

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


def bits(path):
    im = Image.open(path).convert("L")
    w, h = im.size
    px = im.load()
    out = bytearray()
    for y in range(h):
        for i in range((w + 7) // 8):
            v = 0
            for k in range(8):
                x = 8 * i + k
                if x < w and px[x, y] < 128:
                    v |= 1 << k
            out.append(v)
    return w, bytes(out)


def packbits(b):                                         # n < 128: n + 1 bytes as they are; n > 128: the next byte 257 - n times
    out, i = bytearray(), 0
    while i < len(b):
        j = i
        while j + 1 < len(b) and b[j + 1] == b[i] and j - i < 127:
            j += 1
        if j > i:
            out += bytes([257 - (j - i + 1), b[i]]); i = j + 1; continue
        k = i
        while k < len(b) and k - i < 128 and not (k + 2 < len(b) and b[k] == b[k + 1] == b[k + 2]):
            k += 1
        out.append(k - i - 1); out += b[i:k]; i = k
    return bytes(out)


OX = ["SEEKING THE OX", "FINDING THE TRACKS", "SEEING THE OX", "CATCHING THE OX", "TAMING THE OX", "RIDING HOME",
      "THE OX FORGOTTEN", "BOTH FORGOTTEN", "BACK TO THE SOURCE", "INTO THE MARKET"]


def ox():
    blob, at = bytearray(), []
    for n in range(1, 11):
        if n == 6:
            at.append(len(blob)); continue             # (the sixth: MARK_ABOUT, the herdboy)
        w, b = bits(ROOT / f"docs/img/ox-{n:02d}.png")
        assert w == 176 and len(b) == 176 * 22, n
        at.append(len(blob)); blob += packbits(b)
    at.append(len(blob))
    out = ["#define OX_N 10", f"static const char *const OX_NAME[OX_N] = {{{', '.join(chr(34) + t + chr(34) for t in OX)}}};",
           f"static const uint16_t OX_AT[OX_N + 1] = {{{', '.join(map(str, at))}}};   /* (the sixth: none, the mark) */",
           f"static const uint8_t OX_PICS[{len(blob)}] = {{"]
    for i in range(0, len(blob), 24):
        out.append("    " + ", ".join(f"0x{v:02X}" for v in blob[i:i + 24]) + ",")
    out.append("};")
    return out


def main():
    text = ["/* made by tools/gen_mark.py from docs/img/mark-label.png and docs/img/mark-about.png: the maker's mark,",
            " * the herdboy riding the ox home, playing his flute. One bit a pixel, set: ink */",
            "#ifndef SOFTWAX_MARK_H", "#define SOFTWAX_MARK_H",
            *rows("MARK_LABEL", ROOT / "docs/img/mark-label.png"), *rows("MARK_ABOUT", ROOT / "docs/img/mark-about.png"), *ox(), "#endif"]
    text = "\n".join(text) + "\n"
    if "--check" in sys.argv:
        if not OUT.exists() or OUT.read_text() != text:
            print("app/mark.h is out of date: python3 tools/gen_mark.py")
            sys.exit(1)
        return
    OUT.write_text(text)
    print("mark: app/mark.h")


main()
