#!/usr/bin/env python3
"""The PDFs (make pdf): the manual (docs/manual/softwax-manual.pdf) and the cheat sheet
(docs/cheatsheet/softwax-cheatsheet.pdf), each its page printed by headless Chromium (Playwright: pip install
playwright; playwright install chromium) with the page's own print styles, A4. Run after gen_manual.py and
gen_cheatsheet.py. CI makes them when it publishes the site (build.yml, pages); they are not committed, so PRs that
change the guide don't conflict on them. make pdf: to look at them here."""
import functools, http.server, threading
from pathlib import Path
from playwright.sync_api import sync_playwright

DOCS = Path(__file__).resolve().parent.parent / "docs"
JOBS = [("manual/", "manual/softwax-manual.pdf"), ("cheatsheet/", "cheatsheet/softwax-cheatsheet.pdf")]


class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *a):
        pass


srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Quiet, directory=str(DOCS)))
threading.Thread(target=srv.serve_forever, daemon=True).start()
with sync_playwright() as p:
    b = p.chromium.launch()
    pg = b.new_page()
    pg.add_init_script("try { localStorage.setItem('softwax-theme', 'day'); } catch (e) {}")   # (the day side, on paper)
    for page, pdf in JOBS:
        pg.goto(f"http://127.0.0.1:{srv.server_port}/{page}", wait_until="networkidle")
        pg.evaluate("document.fonts.ready")
        pg.pdf(path=str(DOCS / pdf), format="A4", print_background=True, prefer_css_page_size=True,
               display_header_footer=page == "manual/", header_template="<span></span>",
               footer_template='<div style="font: 8px monospace; width: 100%; text-align: center">SOFT WAX MANUAL · '
                               '<span class="pageNumber"></span> / <span class="totalPages"></span></div>')
        print(f"pdf: docs/{pdf} ({(DOCS / pdf).stat().st_size // 1024} KB)")
    b.close()
srv.shutdown()
