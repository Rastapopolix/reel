#!/usr/bin/env python3
"""The site (docs/, and the web simulator web/sim/ laid at sim/ by build.yml's pages job): every page has Soft Wax's
icon, and what a page loads from the site is there (make test). (The simulator's softwax.wasm is built: not checked.)"""
import re, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DOCS, SIM = ROOT / "docs", ROOT / "web/sim"


def site(f):                                            # a path in the laid-out site -> the file in the repository
    r = f.resolve().relative_to(DOCS.resolve()) if f.resolve().is_relative_to(DOCS.resolve()) else None
    return SIM / Path(*r.parts[1:]) if r and r.parts[:1] == ("sim",) else f.resolve()


bad = []
pages = sorted(DOCS.rglob("*.html")) + [SIM / "index.html"]
for p in pages:
    at = DOCS / "sim" if p.parent == SIM else p.parent   # (where the page sits in the site)
    s = p.read_text()
    if not re.search(r'<link rel="icon" href="[^"]*icon\.svg"', s):
        bad.append(f"{p.relative_to(ROOT)}: no icon")
    for u in re.findall(r'(?:src|href)="([^"#:]+)"|url\("([^":]+)"\)|from "(\./[^"]+)"', s):
        f = site(at / next(x for x in u if x))
        if not (f / "index.html" if f.is_dir() else f).exists():
            bad.append(f"{p.relative_to(ROOT)}: {next(x for x in u if x)} is missing")
print("\n".join(bad) or f"site: {len(pages)} pages, each with its icon and files")
sys.exit(bool(bad))
