#!/usr/bin/env python3
"""The cheat sheet (docs/cheatsheet/index.html): two printed pages, A4 or Letter. The page buttons, their pages and
every page's four knobs come from the firmware's own tables (tests/cheat_dump.c through tests/app_host.py), so the sheet
follows the firmware; the keys and the held combinations are written here, from docs/GUIDE.md. --check (make test):
the page is as this script makes it. tools/gen_pdf.py prints it to softwax-cheatsheet.pdf."""
import html, json, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs/cheatsheet/index.html"
BUTTONS = ["FX", "EDIT", "HOME", "SEL", "ARP", "ENV", "LFO", "GLO", "SEQ"]   # PB_LIST's order (the guide's table)
KNOBS_BY_HAND = {                                       # pages whose knobs are not settings of their own
    "VOICE": ["the ENGINE's", "own four:", "page 1", ""],
    "PERFORM": ["MACRO KEY", "WHICH KNOB", "SETTING", "DEPTH"],
    "ABOUT": ["< MARK · MANUAL >", "", "", ""],
}
BLACK = [("1", "THROW", "the next stab into the delay"), ("2", "HOLD", "the lines loop; held + KNOB 1-4: one line"),
         ("3", "REVERSE", "the lines backwards"), ("4", "PURGE", "the delay fades and empties"),
         ("5-9", "MACROS", "SPIRAL FILTER SPACE DIRT DARK: hold + turn"), ("10", "DRUMS", "mute, on the next bar"),
         ("11", "BASS", "mute, on the next bar")]
SAVE = [("REC", "TAP tempo"), ("GLO", "next look: NIGHT DAY OXBLOOD BOTTLE DUB BLUE"),
        ("PURGE", "INIT (UNDO brings it back)"), ("OCT-", "UNDO / REDO"), ("OCT+", "the herdboy on the label"),
        ("THROW", "DICE the echo times"), ("REVERSE", "DICE the synth"), ("a controller", "MIDI LEARN the knob last turned"),
        ("SEQ", "USB HOST on / off: gear follows"), ("PLAY", "BRAKE: the echoes wind down in a beat"), ("HOLD DRUMS BASS", "at once, not on the beat or bar")]
ENGINES = [("VA", "WAVE · DETUNE · SUB · PW"), ("FM", "RATIO · INDEX · I DECAY · FM FB"), ("ORGAN", "8' · 4' · 2 2/3' · PERC"),
           ("PHASE", "WAVE · BEND · B DECAY · DETUNE"), ("RESON", "MATERIAL · BRIGHT · RING · STRIKE"),
           ("WAVE", "TABLE · POSITION · MOTION · DETUNE")]
HELD = [("Page button", "its pages; SELECT or any knob picks"), ("OCT- + a knob", "FINE: eighths of a step"),
        ("OCT+ + a knob", "what the knob does (nothing changes)"),
        ("SAVE, 0.5 s", "everything SAVE does"), ("Macro key + KNOB 1-4", "push its four moves; let go, they glide back"),
        ("Macro key + HOLD", "keep the moves")]
OTHER = [("SELECT", "the pages of the button you are on"), ("ALGORITHM", "CHORD, from any page"), ("PRESETS", "ENGINE, from any page"),
         ("MASTER", "volume"), ("PLAY", "the groove on / off"), ("REC", "record roots into the LOOP; REC again: stop"),
         ("SAVE tapped", "PRESETS page; again: back"), ("OCT- OCT+", "tapped: an octave down / up")]


def dump():
    subprocess.run([sys.executable, "tests/app_host.py", "tests/cheat_dump.c", "build/cheat_dump"], cwd=ROOT, check=True,
                   stdout=subprocess.DEVNULL)
    return json.loads(subprocess.run([str(ROOT / "build/cheat_dump")], check=True, capture_output=True, text=True).stdout)


def e(s):
    return html.escape(s)


def rows(pairs):
    return "\n".join(f"<tr><th>{e(a)}</th><td>{e(b)}</td></tr>" for a, b in pairs)


def page(d):
    if len(d["buttons"]) != len(BUTTONS):
        sys.exit(f"cheat sheet: {len(d['buttons'])} page buttons in the firmware, {len(BUTTONS)} names here")
    knobs = dict(d["pages"], **KNOBS_BY_HAND)
    btn = "\n".join(f"<tr><th>{b}</th><td>{e(' · '.join(p))}</td></tr>" for b, p in zip(BUTTONS, d["buttons"]))
    black = "\n".join(f"<tr><th>{n}</th><td><b>{e(name)}</b> {e(what)}</td></tr>" for n, name, what in BLACK)
    groups = []
    for b, pages in zip(BUTTONS, d["buttons"]):
        cells = []
        for pg in pages:
            ks = knobs.get(pg, ["", "", "", ""])
            cells.append(f'<div class="pg"><h3>{e(pg)}</h3><ol>' + "".join(f"<li>{e(k) or '&nbsp;'}</li>" for k in ks)
                         + "</ol></div>")
        groups.append(f'<section class="btn"><h2>{b}</h2><div class="pgs">{"".join(cells)}</div></section>')
    pr = knobs["PRESETS"]
    groups.append('<section class="btn"><h2>SAVE</h2><div class="pgs"><div class="pg"><h3>PRESETS</h3><ol>'
                  + "".join(f"<li>{e(k)}</li>" for k in pr) + "</ol></div></div></section>")
    return TEMPLATE.replace("@BUILD@", e(d["build"])).replace("@BUTTONS@", btn).replace("@BLACK@", black) \
        .replace("@SAVE@", rows(SAVE)).replace("@HELD@", rows(HELD)).replace("@OTHER@", rows(OTHER)).replace("@ENGINES@", rows(ENGINES)) \
        .replace("@PAGES@", "\n".join(groups))


TEMPLATE = """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Soft Wax cheat sheet</title>
<meta name="description" content="Soft Wax on two printed pages: the keys, the buttons, what SAVE and the held buttons do, and every page's four knobs.">
<link rel="icon" href="../img/icon.svg" type="image/svg+xml">
<!-- Generated by tools/gen_cheatsheet.py from the firmware's tables: change the firmware or the script, then run it. -->
<style>
@font-face { font-family: "Tessera Mono"; font-display: block; src: url("../tessera-mono.woff") format("woff"); }
:root { --bg: #e8e0cc; --ink: #080808; --px: "Tessera Mono", ui-monospace, monospace;
        --body: ui-monospace, "SF Mono", Menlo, Consolas, "Liberation Mono", monospace; }
* { box-sizing: border-box; }
html { background: #b9b2a0; }
body { margin: 0; color: var(--ink); font: 10px/1.35 var(--body); -webkit-font-smoothing: antialiased; }
a { color: var(--ink); }
.bar { max-width: 210mm; margin: 16px auto; display: flex; justify-content: space-between; font: 14px/1 var(--px); }
.bar a { text-decoration: none; padding: 2px 3px; }
.bar a:hover { background: var(--ink); color: var(--bg); }
.sheet { width: 210mm; min-height: 287mm; margin: 0 auto 16px; padding: 11mm 12mm; background: var(--bg);
         display: flex; flex-direction: column; gap: 4mm; }
header { display: flex; justify-content: space-between; align-items: baseline; border-bottom: 2px solid var(--ink); padding-bottom: 2mm; }
header h1 { font: 26px/1 var(--px); margin: 0; letter-spacing: 1px; }
header span { font: 11px/1 var(--px); }
h2 { font: 13px/1 var(--px); margin: 0 0 1.5mm; letter-spacing: 1px; }
h3 { font: 11px/1 var(--px); margin: 0 0 1mm; }
.cols { display: grid; grid-template-columns: 1fr 1fr; gap: 4mm 7mm; }
.box { border-top: 2px dotted var(--ink); padding-top: 2mm; }
table { border-collapse: collapse; width: 100%; }
th { font: 10px/1.35 var(--px); font-weight: 400; text-align: left; vertical-align: top; white-space: nowrap; padding: 0.6mm 3mm 0.6mm 0; }
td { padding: 0.6mm 0; vertical-align: top; }
tr + tr th, tr + tr td { border-top: 1px dotted rgba(8, 8, 8, 0.35); }
p { margin: 0 0 1.5mm; }
.btn { border-top: 2px dotted var(--ink); padding-top: 1.8mm; display: grid; grid-template-columns: 12mm 1fr; gap: 2mm; }
.pgs { display: grid; grid-template-columns: repeat(7, 1fr); gap: 2mm 2.5mm; }
.pg ol { margin: 0; padding: 0 0 0 3.4mm; font-size: 9px; }
.pg li { white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
.pg li::marker { font: 9px var(--px); }
.foot { margin-top: auto; font-size: 9px; display: flex; justify-content: space-between; }
@page { size: A4; margin: 0; }
@media print {
  html, .sheet { background: #fff; }
  .bar { display: none; }
  .sheet { margin: 0; break-after: page; height: 297mm; min-height: 0; }
  .sheet:last-child { break-after: auto; }
}
@media screen and (max-width: 840px) {
  .sheet { width: auto; min-height: 0; margin: 0 8px 16px; padding: 16px; }
  .cols { grid-template-columns: 1fr; }
  .pgs { grid-template-columns: repeat(3, 1fr); }
  .bar { margin: 16px 8px; }
}
</style>
</head>
<body>
<nav class="bar" aria-label="Pages"><a href="../">SOFT WAX</a><span><a href="softwax-cheatsheet.pdf">PDF</a> <a href="../manual/">MANUAL</a></span></nav>

<div class="sheet">
<header><h1>SOFT WAX</h1><span>CHEAT SHEET · @BUILD@ · 1/2</span></header>
<div class="cols">
<div class="box"><h2>THE KEYS</h2>
<p><b>White keys:</b> a chord on that root. PLAY on with a PATTERN other than HAND: the key sets the groove's chord.
NOTES mode (SEL > KEYS > KEYS MODE): the scale's notes; a hand held is the chord.</p>
<table>
@BLACK@
</table></div>
<div class="box"><h2>PAGE BUTTONS</h2>
<p>Press: its page (the one it showed last). Again: its next page. Held: the dark menu of its pages.</p>
<table>
@BUTTONS@
</table></div>
<div class="box"><h2>SAVE HELD +</h2>
<table>
@SAVE@
</table></div>
<div class="box"><h2>HOLD DOWN</h2>
<table>
@HELD@
</table>
<h2 style="margin-top:3mm">THE REST</h2>
<table>
@OTHER@
</table></div>
</div>
<div class="cols">
<div class="box"><h2>A LOOP</h2>
<p>REC (lit): PATTERN goes to LOOP and PLAY starts. Play roots in time; each lands on the nearest QUANTISE place. REC again:
it plays on. A key over it moves the whole loop. SEQ > LOOP: BARS, QUANTISE, SHIFT, CLEAR (right twice). STEPS edits a place.</p></div>
<div class="box"><h2>EDIT > VOICE, BY ENGINE</h2>
<table>
@ENGINES@
</table></div>
<div class="box"><h2>KEEP A SOUND</h2>
<p>Tap SAVE: PRESETS. KNOB 1 picks a slot (1-7 yours, A-J built in). KNOB 2 right: LOADED. KNOB 3 right, then right
again within 1.5 s: SAVED. KNOB 4: LAST or INIT at power-on. What isn't saved is gone at power-off.</p></div>
</div>
<div class="foot"><span>rastapopolix.github.io/soft-wax/manual</span><span>Soft Wax · GPL-3.0 · built on Tessera</span></div>
</div>

<div class="sheet">
<header><h1>THE PAGES</h1><span>KNOB 1 · 2 · 3 · 4 · CHEAT SHEET 2/2</span></header>
@PAGES@
<div class="foot"><span>OCT+ held, turn a knob: its card on the FM-1</span><span>Full detail: the manual</span></div>
</div>
</body>
</html>
"""


def main():
    out = page(dump())
    if "--check" in sys.argv:
        if not OUT.exists() or OUT.read_text() != out:
            print("docs/cheatsheet/index.html is out of date: run python3 tools/gen_cheatsheet.py")
            sys.exit(1)
        print("cheat sheet: up to date with the firmware")
        return
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(out)
    print(f"cheat sheet: {OUT.relative_to(ROOT)}")


main()
