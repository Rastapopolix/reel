#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Reel's identity is its own, and the same in the package (app.json), the firmware (app/app.c: what the FM-1 answers after
an install) and the install page, which would otherwise refuse the package or say the install failed (make test)."""
import json, re, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REEL, SOFT_WAX = "FM-1_733", "FM-1_382"
app = json.loads((ROOT / "app.json").read_text())
page = (ROOT / "docs/install/index.html").read_text()
got = {
    "app.json identity": app["identity"],
    "app.json release_identity": app["release_identity"],
    "app/app.c MELODEE_ID": re.search(r'#define MELODEE_ID "([^"]+)"', (ROOT / "app/app.c").read_text())[1],
    "the install page's REEL": re.search(r'const REEL = "([^"]+)"', page)[1],
}
bad = [f"{k} is {v}, not {REEL}" for k, v in got.items() if v != REEL]
if re.search(r'const OLD = "([^"]+)"', page)[1] != SOFT_WAX:
    bad.append("the install page no longer finds an older Reel's presets")
print("\n".join("FAIL " + b for b in bad) or f"identity_test: {REEL} in all {len(got)} places")
sys.exit(bool(bad))
