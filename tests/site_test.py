#!/usr/bin/env python3
"""The site (docs/): every page has Soft Wax's icon, and what a page loads from the site is there (make test)."""
import re, sys
from pathlib import Path

DOCS = Path(__file__).resolve().parent.parent / "docs"
bad = []
pages = sorted(DOCS.rglob("*.html"))
for p in pages:
    s = p.read_text()
    if not re.search(r'<link rel="icon" href="[^"]*icon\.svg"', s):
        bad.append(f"{p.relative_to(DOCS)}: no icon")
    for u in re.findall(r'(?:src|href)="([^"#:]+)"|url\("([^":]+)"\)|from "(\./[^"]+)"', s):
        f = p.parent / next(x for x in u if x)
        if not (f / "index.html" if f.is_dir() else f).exists():
            bad.append(f"{p.relative_to(DOCS)}: {next(x for x in u if x)} is missing")
print("\n".join(bad) or f"site: {len(pages)} pages, each with its icon and files")
sys.exit(bool(bad))
