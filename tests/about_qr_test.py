#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""ABOUT's QR code (app/about_qr.h, made by tools/about_qr.py) opens Reel's manual, not another firmware's, and is the
29 x 29 modules the card is drawn for (make test). Where OpenCV is installed the code itself is read back too."""
import re, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
URL = "https://rastapopolix.github.io/reel/manual/"
s = (ROOT / "app/about_qr.h").read_text()
n = int(re.search(r"#define ABOUT_QR_N (\d+)", s)[1])
rows = [int(v, 16) for v in re.findall(r"0x([0-9A-F]{8})u", s)]
bad = []
if f"a QR code of {URL} " not in s.splitlines()[0]:
    bad.append(f"about_qr.h's first line doesn't name {URL}")
if n != 29 or len(rows) != n:
    bad.append(f"{n} modules, {len(rows)} rows: the card is drawn for 29")
if not (ROOT / "docs/manual/index.html").exists():
    bad.append("docs/manual/ is gone: the code opens nothing")
read = "not read back (no OpenCV)"
try:
    import cv2
    import numpy as np
except ImportError:
    cv2 = None
if cv2 and not bad:
    m = np.array([[0 if r >> (n - 1 - x) & 1 else 255 for x in range(n)] for r in rows], np.uint8)
    im = np.pad(m, 4, constant_values=255).repeat(8, 0).repeat(8, 1)
    got = cv2.QRCodeDetector().detectAndDecode(im)[0]
    read = "read back"
    if got != URL:
        bad.append(f"the code reads as {got!r}")
print("\n".join("FAIL " + b for b in bad) or f"about_qr_test: opens {URL}, {read}")
sys.exit(bool(bad))
