#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The manual on the site (docs/manual/index.html) from the user guide (docs/GUIDE.md), in the project page's look.

  python3 tools/gen_manual.py           write docs/manual/index.html
  python3 tools/gen_manual.py --check   exit 1 if it is out of date (make test)

The guide stays the one source: change GUIDE.md, then run this. Only the Markdown the guide uses is read: headings,
paragraphs, lists (- and 1.), tables, > quotes, **bold**, `code`, [links](...), and lines of HTML (the pictures).
Headings get GitHub's anchors, so the guide's #links work on both."""
import html
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC, OUT = ROOT / "docs/GUIDE.md", ROOT / "docs/manual/index.html"


def slug(t):                                            # GitHub's anchor for a heading
    t = re.sub(r"[`*]", "", t).strip().lower()
    return re.sub(r"[^\w\- ]", "", t).replace(" ", "-")


def url(u):                                             # the guide's links, from docs/ to docs/manual/
    if re.match(r"[a-z]+:|#|/", u):
        return u.replace("https://rastapopolix.github.io/soft-wax/", "../")
    return "../" + u


def inline(t):
    out, i = [], 0
    for m in re.finditer(r"`([^`]+)`", t):              # code first: nothing inside it is read
        out.append(inline_plain(t[i:m.start()]))
        out.append("<code>" + html.escape(m.group(1)) + "</code>")
        i = m.end()
    out.append(inline_plain(t[i:]))
    return "".join(out)


def inline_plain(t):
    t = html.escape(t, quote=False)
    t = re.sub(r"!\[([^\]]*)\]\(([^)]+)\)", lambda m: f'<img class="pix" src="{url(m.group(2))}" alt="{m.group(1)}">', t)
    t = re.sub(r"\[([^\]]+)\]\(([^)]+)\)", lambda m: f'<a href="{url(m.group(2))}">{m.group(1)}</a>', t)
    t = re.sub(r"\*\*(.+?)\*\*", r"<b>\1</b>", t)
    t = re.sub(r"(?<![\w*])\*(?!\s)(.+?)(?<!\s)\*(?![\w*])", r"<i>\1</i>", t)
    return t


def html_line(s):                                       # a picture line: its src from docs/manual/
    s = re.sub(r'src="(?![a-z]+:|/)([^"]+)"', lambda m: f'src="../{m.group(1)}"', s)
    s = s.replace('<img ', '<img class="pix" ').replace(' align="center"', ' class="shot"')
    s = s.replace('<img class="pix" src="../img/logo.svg"', '<img class="pix" id="logo" src="../img/logo.svg"')   # (the record: side B by night)
    return re.sub(r' width="\d+"', "", s)


def convert(md):
    lines, out, toc, i = md.split("\n"), [], [], 0
    title = lines[0].lstrip("# ").strip()
    i = 1
    while i < len(lines):
        l = lines[i]
        if not l.strip() or l.strip() == "---":     # (a rule: the page draws its own line above each section)
            i += 1
            continue
        m = re.match(r"(#{2,4}) (.*)", l)
        if m:
            n, t = len(m.group(1)), m.group(2)
            if n == 2:
                toc.append((slug(t), t))
            out.append(f'<h{n} id="{slug(t)}">{inline(t)}</h{n}>')
            i += 1
            continue
        if l.startswith("<"):
            out.append(html_line(l))
            i += 1
            continue
        if l.startswith("|"):
            rows = []
            while i < len(lines) and lines[i].startswith("|"):
                rows.append([c.strip() for c in lines[i].strip().strip("|").split(" | ")])
                i += 1
            head, body = rows[0], [r for r in rows[1:] if not re.match(r"^-+$", r[0].replace(" ", ""))]
            t = ["<div class=\"tbl\"><table>", "<tr>" + "".join(f"<th>{inline(c)}</th>" for c in head) + "</tr>"]
            t += ["<tr>" + "".join(f"<td>{inline(c)}</td>" for c in r) + "</tr>" for r in body]
            out.append("\n".join(t) + "</table></div>")
            continue
        if l.startswith(">"):
            q = []
            while i < len(lines) and lines[i].startswith(">"):
                q.append(lines[i][1:].strip())
                i += 1
            out.append("<blockquote><p>" + inline(" ".join(q)) + "</p></blockquote>")
            continue
        m = re.match(r"(\s*)(- |\d+\. )", l)
        if m:
            tag = "ol" if m.group(2)[0].isdigit() else "ul"
            items = []
            while i < len(lines) and lines[i].strip():
                mm = re.match(r"(- |\d+\. )(.*)", lines[i])
                if mm:
                    items.append(mm.group(2))
                else:
                    items[-1] += " " + lines[i].strip()
                i += 1
            out.append(f"<{tag}>" + "".join(f"<li>{inline(x)}</li>" for x in items) + f"</{tag}>")
            continue
        p = []
        while i < len(lines) and lines[i].strip() and not re.match(r"#|<|\||>|- |\d+\. ", lines[i]):
            p.append(lines[i].strip())
            i += 1
        out.append("<p>" + inline(" ".join(p)) + "</p>")
    return title, toc, "\n".join(out)


PAGE = """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Soft Wax manual</title>
<meta name="description" content="The Soft Wax manual: every key, button, knob and page of the dub chord firmware for the M-VAVE FM-1.">
<link rel="icon" href="../img/icon.svg" type="image/svg+xml">
<meta property="og:title" content="Soft Wax manual">
<meta property="og:description" content="Every key, button, knob and page of Soft Wax, the dub chord firmware for the M-VAVE FM-1.">
<meta property="og:image" content="https://rastapopolix.github.io/soft-wax/img/logo.png">
<!-- Generated by tools/gen_manual.py from docs/GUIDE.md: change the guide, then run it. -->
<script>try { if (localStorage.getItem("softwax-theme") === "night") document.documentElement.className = "night"; } catch (e) {}</script>
<style>
@font-face { font-family: "Tessera Mono"; font-display: block; src: url("../tessera-mono.woff") format("woff"); }
:root { --bg: #e8e0cc; --ink: #080808; --px: "Tessera Mono", ui-monospace, monospace;
        --body: ui-monospace, "SF Mono", Menlo, Consolas, "Liberation Mono", monospace; color-scheme: light; }
:root.night { --bg: #080808; --ink: #e8e0cc; color-scheme: dark; }
* { box-sizing: border-box; }
html { background: var(--bg); scroll-padding-top: 16px; }
body { margin: 0; color: var(--ink); font: 15px/1.7 var(--body); -webkit-font-smoothing: antialiased; }
a { color: var(--ink); text-decoration: underline dotted; text-underline-offset: 4px; }
a:hover, a:focus-visible { background: var(--ink); color: var(--bg); text-decoration: none; outline: none; }
::selection { background: var(--ink); color: var(--bg); }
.wrap { max-width: 1120px; margin: 0 auto; padding: 0 24px; }
header.top { display: flex; justify-content: space-between; align-items: center; padding: 24px 0; font: 16px/1 var(--px); }
header.top a { text-decoration: none; padding: 2px 3px; }
header.top .brand { display: flex; align-items: center; gap: 12px; }
header.top .brand img { width: 24px; height: 24px; image-rendering: pixelated; }
header.top .brand:hover img { filter: invert(1); }
header.top nav { display: flex; gap: 24px; }
header.top button { padding: 2px 3px; font: inherit; color: inherit; background: none; border: 0; cursor: pointer; }
header.top button:hover, header.top button:focus-visible { background: var(--ink); color: var(--bg); outline: none; }
.cols { display: grid; grid-template-columns: 220px minmax(0, 1fr); gap: 48px; align-items: start; }
nav.toc { position: sticky; top: 16px; max-height: calc(100vh - 32px); overflow: auto; font: 14px/1.4 var(--px); padding: 8px 0; }
nav.toc .etch { display: block; margin-bottom: 16px; }
nav.toc ol { list-style: none; padding: 0; margin: 0; counter-reset: c; }
nav.toc li { counter-increment: c; margin: 0 0 8px; display: grid; grid-template-columns: 32px 1fr; }
nav.toc li::before { content: counter(c, decimal-leading-zero); }
nav.toc a { text-decoration: none; }
nav.toc a[aria-current] { background: var(--ink); color: var(--bg); }
main { max-width: 760px; padding-bottom: 64px; }
h1 { font: 48px/1 var(--px); margin: 40px 0 32px; }
h2 { font: 24px/1.2 var(--px); margin: 64px 0 24px; padding-top: 32px; border-top: 2px dotted var(--ink); }
h3 { font: 16px/1.3 var(--px); margin: 40px 0 16px; }
h4 { font: 16px/1.3 var(--px); margin: 32px 0 12px; }
p, li { max-width: 68ch; }
code, kbd { font: 14px var(--body); border: 1px solid var(--ink); padding: 0 4px; }
blockquote { margin: 24px 0; padding: 16px 20px; border: 2px solid var(--ink); }
blockquote p { margin: 0; }
.tbl { overflow-x: auto; margin: 16px 0 24px; }
table { border-collapse: collapse; width: 100%; font-size: 14px; }
th, td { text-align: left; vertical-align: top; padding: 8px 16px 8px 0; border-bottom: 2px dotted var(--ink); }
th { font: 14px/1.3 var(--px); font-weight: 400; white-space: nowrap; }
td:first-child { white-space: nowrap; }
img.pix { image-rendering: pixelated; image-rendering: crisp-edges; display: block; width: 480px; max-width: 100%; height: auto; margin: 24px 0; }
.shot img.pix { margin: 24px auto 24px 0; }
footer { border-top: 2px dotted var(--ink); padding: 32px 0 64px; font-size: 13px; }
@media (max-width: 860px) {
  .cols { grid-template-columns: minmax(0, 1fr); gap: 0; }
  td:first-child { white-space: normal; }
  .wrap { padding: 0 16px; }
  nav.toc { position: static; max-height: none; border-bottom: 2px dotted var(--ink); padding-bottom: 24px; }
  h1 { font-size: 32px; }
  header.top nav { gap: 12px; }
  img.pix { width: 240px; }
}
@media (max-width: 480px) { img.pix { width: 100%; } }
.get { font: 14px/1.4 var(--px); margin: -16px 0 32px; }
.get a { text-decoration: none; padding: 2px 3px; border: 1px solid var(--ink); }
/* printed (and tools/gen_pdf.py's PDF): paper, no menus, the pages flowing */
@page { size: A4; margin: 16mm 16mm 18mm; }
@media print {
  :root, :root.night { --bg: #fff; --ink: #080808; color-scheme: light; }
  body { font-size: 10.5pt; line-height: 1.5; }
  header.top nav, nav.toc, .get { display: none; }
  header.top { padding: 0 0 12px; }
  .wrap { max-width: none; padding: 0; }
  .cols { display: block; }
  main { max-width: none; padding: 0; }
  h1 { margin-top: 8px; }
  h2 { break-before: page; border-top: 0; padding-top: 0; margin-top: 0; }
  h2, h3, h4 { break-after: avoid; }
  tr, img, blockquote { break-inside: avoid; }
  img.pix { width: 200px; }
  a { text-decoration: none; }
}
@media (max-width: 520px) { header.top { flex-wrap: wrap; gap: 12px; } header.top nav { flex-wrap: wrap; gap: 4px 12px; } }
</style>
</head>
<body>
<div class="wrap">
<header class="top"><a class="brand" href="../"><img src="../img/icon.svg" alt="">SOFT WAX</a><nav aria-label="Pages"><button type="button" id="theme">NIGHT</button><a href="../install/">INSTALL</a><a href="../sim/">TRY</a><a href="./" aria-current="page">MANUAL</a></nav></header>
<div class="cols">
<nav class="toc" aria-label="Contents"><span class="etch">CONTENTS</span><ol>
@TOC@
</ol></nav>
<main>
<h1>MANUAL</h1>
<p class="get"><a href="softwax-manual.pdf">PDF</a> <a href="../cheatsheet/">CHEAT SHEET</a> <a href="../cheatsheet/softwax-cheatsheet.pdf">CHEAT SHEET PDF</a></p>
@BODY@
</main>
</div>
<footer>Soft Wax is GPL-3.0, built on <a href="https://github.com/Rastapopolix/tessera">Tessera</a>'s FM-1 platform. This
manual is the <a href="https://github.com/Rastapopolix/soft-wax/blob/main/docs/GUIDE.md">user guide</a> in the
repository, as a page. M-VAVE and FM-1 are trademarks of their respective owners.</footer>
</div>
<script>
/* day and night, as on the project page (the same choice) */
const root = document.documentElement, sw = document.getElementById("theme");
const logo = document.getElementById("logo");
const named = () => {
  sw.textContent = root.className === "night" ? "DAY" : "NIGHT";
  if (!logo) return;
  /* day shows side A, night turns the record over to side B (the oxherder), as on the project page */
  const src = root.className === "night" ? "../img/oxherder-night.png" : "../img/logo.svg";
  if (!logo.src.endsWith(src.slice(2))) logo.src = src;
  logo.alt = root.className === "night" ? "Soft Wax, side B: a herder riding an ox home, on the label of a record drawn in one brush stroke" : "Soft Wax: a worn record drawn in one brush stroke, black on paper";
};
named();
/* fetch the other side once the page is in, so turning the record over is instant */
addEventListener("load", () => { for (const src of ["../img/logo.svg", "../img/oxherder-night.png"]) { const im = new Image(); im.src = src; im.decode?.().catch(() => {}); } }, { once: true });
sw.addEventListener("click", () => {
  root.className = root.className === "night" ? "" : "night";
  try { localStorage.setItem("softwax-theme", root.className || "day"); } catch (e) {}
  named();
});
/* the contents: the section being read, marked */
const links = [...document.querySelectorAll("nav.toc a")], heads = links.map((a) => document.getElementById(a.hash.slice(1)));
function mark() {
  let at = 0;
  heads.forEach((h, i) => { if (h && h.getBoundingClientRect().top < 120) at = i; });
  links.forEach((a, i) => (i === at ? a.setAttribute("aria-current", "true") : a.removeAttribute("aria-current")));
}
addEventListener("scroll", mark, { passive: true });
mark();
</script>
</body>
</html>
"""


def main():
    title, toc, body = convert(SRC.read_text())
    page = PAGE.replace("@TOC@", "\n".join(f'<li><a href="#{s}">{inline(t).upper()}</a></li>' for s, t in toc))
    page = page.replace("@BODY@", body)
    if "--check" in sys.argv:
        if not OUT.exists() or OUT.read_text() != page:
            print("docs/manual/index.html is out of date: run python3 tools/gen_manual.py")
            sys.exit(1)
        print("manual: up to date with GUIDE.md")
        return
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(page)
    print(f"manual: {OUT.relative_to(ROOT)} ({len(toc)} sections)")


main()
