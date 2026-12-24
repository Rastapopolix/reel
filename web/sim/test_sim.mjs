// SPDX-License-Identifier: GPL-3.0-only
// The web simulator in Node (no browser): reel.wasm needs no imports, switches on, draws the deck, sounds when a
// key is played and when PLAY runs the loop ADD made of it, lights PLAY, keeps a preset in the flash the page keeps and boots
// with it again, and plays a MIDI note.   node web/sim/test_sim.mjs [build/sim/reel.wasm]
import fs from "fs";
import { storeSectors, restoreSectors } from "./worklet.js";
const file = process.argv[2] || "build/sim/reel.wasm";
const mod = await WebAssembly.compile(fs.readFileSync(file));
let fails = 0, checks = 0;
const ok = (c, what) => { checks++; if (!c) { fails++; console.log("FAIL " + what); } };
ok(WebAssembly.Module.imports(mod).length === 0, "no imports (the worklet gives none)");
async function boot(sectors) {
  const ex = (await WebAssembly.instantiate(mod, {})).exports;
  ex._initialize(); ex.web_nor_erase();
  restoreSectors(new Uint8Array(ex.memory.buffer, ex.web_nor(), ex.web_nor_size()), sectors);
  ex.web_master(700); ex.web_boot();
  return ex;
}
function level(ex, sec) {
  let sum = 0, n = 0;
  for (let i = 0; i < sec * 44100 / 128; i++) {
    ex.web_render(128);
    for (const v of new Float32Array(ex.memory.buffer, ex.web_out_l(), 128)) { sum += v * v; n++; }
  }
  return 10 * Math.log10(sum / n + 1e-12);
}
const tap = (ex, f, mask, sec = 0.05) => { f(mask); level(ex, sec); f(0); };
let ex = await boot({});
const quiet = level(ex, 1);
ok(quiet < -90, `silent at power-on (${quiet.toFixed(1)} dB)`);
ok(ex.web_screen_draws() > 10, "draws the screen");
const fb = new Uint16Array(ex.memory.buffer, ex.web_screen(), 240 * 240);
ok(new Set(fb).size >= 2, "the deck: more than one colour");
tap(ex, ex.web_keys, 1 << 7, 0.5);                       // C4
const chord = level(ex, 1);
ok(chord > -50, `a key: a note (${chord.toFixed(1)} dB)`);
tap(ex, ex.web_keys, 1 << 1); level(ex, 0.1);        // ADD: the note just played, a loop
level(ex, 4);                                        // (its tail gone)
tap(ex, ex.web_buttons, 1 << 10);                   // PLAY
const groove = level(ex, 14);                        // (once round: 13 beats at 72)
ok(groove > -50 && ex.web_playing() === 1, `PLAY: the loop comes round (${groove.toFixed(1)} dB)`);
ok(ex.web_lit_buttons() & (1 << 10), "PLAY lit");
ex.web_enc(3, 5); level(ex, 0.3);                    // KNOB 1 turned: the screen still draws
tap(ex, ex.web_buttons, 1 << 7); level(ex, 0.3);     // SAVE tapped: PRESETS
const w0 = ex.web_flash_writes_count();
ex.web_enc(5, 1); level(ex, 0.3); ex.web_enc(5, 1); level(ex, 0.5);   // KNOB 3 right twice: kept (slot 1)
ok(ex.web_flash_writes_count() === w0, "SAVE while PLAY runs: nothing written yet (no glitch)");
tap(ex, ex.web_buttons, 1 << 10); level(ex, 2);     // PLAY stopped: written 1.5 s later
ok(ex.web_playing() === 0, "PLAY stopped");
const store = storeSectors(new Uint8Array(ex.memory.buffer, ex.web_nor(), ex.web_nor_size()));
ok(ex.web_flash_writes_count() > w0 && Object.keys(store).includes(String(0xF8000)) && Object.keys(store).includes(String(0xF9000)), "SAVE on PRESETS: the presets' two sectors kept");
ex = await boot(store);
ok(level(ex, 0.5) < -90, "boots again with the kept flash");
ok(ex.web_playing() === 0, "(not playing at power-on)");
ok(ex.web_midi(0x90, 60, 100) === 1, "a MIDI note queued");
const midi = level(ex, 1);
ok(midi > -50, `a MIDI note: heard (${midi.toFixed(1)} dB)`);

// the page's knobs in words, and PAGE TIME (SAVE + SEL) kept in the flash the page keeps
const words = (e) => { const at = e.web_words(); return new TextDecoder().decode(new Uint8Array(e.memory.buffer, at, e.web_words_len()).slice()).split("\n").map((l) => l.split("\t")); };
{
  const e = await boot({});
  level(e, 0.3);
  const seen = new Set(), bad = [];
  for (const b of [0, 1, 2, 3, 4, 5, 6, 8, 9]) for (let n = 0; n < 8; n++) {
    tap(e, e.web_buttons, 1 << b); level(e, 0.1);
    const w = words(e);
    if (seen.has(w[0][0])) continue;
    seen.add(w[0][0]);
    if (w.length !== 5 && w[0][0] !== "ABOUT" || w.slice(1).some((c) => c.length !== 3 || c[0] && (!c[1] || c[2].length < 8))) bad.push(w[0][0]);
  }
  ok(seen.size >= 22 && !bad.length, `every page in words: ${seen.size} (${bad})`);
  while (words(e)[0][0] !== "SPACE") { tap(e, e.web_buttons, 1 << 0); level(e, 0.1); }
  const v = words(e)[1]; e.web_enc(3, 3); level(e, 0.1); ok(words(e)[1][1] !== v[1], `a knob turned: its value in words (${v.join(" / ")})`);
  e.web_keys(1 << 13); level(e, 0.1); const m = words(e); e.web_keys(0); level(e, 0.1); ok(m.length === 5 && m[0][0] !== "SPACE" && words(e)[0][0] === "SPACE", `a macro key held: ${m[0][0]}`);
  e.web_buttons(1 << 7); level(e, 0.1); e.web_buttons(1 << 7 | 1 << 1); level(e, 0.1); e.web_buttons(1 << 7); level(e, 0.1); e.web_buttons(0); level(e, 0.2);
  const sec = Object.values(storeSectors(new Uint8Array(e.memory.buffer, e.web_nor(), e.web_nor_size())));
  ok(sec.some((s) => (s[14] >> 3 & 3) === 3), "SAVE + SEL: PAGE TIME STAY kept");
}

// SAVE / LOAD PRESETS (the page's sx): the presets out as the install page's file, into a fresh, empty simulator
const HDR = [0xF0, 0x7D, 0x52, 0x4C], num = (m) => m[5] << 7 | m[6];
function talk(ex, m, sec = 0.3) {                     // a message in (again until taken), then sec: the messages out
  for (let t = 0; t < 20; t++) {
    new Uint8Array(ex.memory.buffer, ex.web_sx_in(), m.length).set(m);
    if (ex.web_sysex(m.length)) break;
    level(ex, 0.02);
  }
  const bytes = [], msgs = [];
  for (let i = 0; i < sec * 44100 / 128; i++) {
    ex.web_render(128);
    const n = ex.web_sysex_out();
    bytes.push(...new Uint8Array(ex.memory.buffer, ex.web_sx_out(), n));
  }
  for (let i = 0; i < bytes.length; i++) if (bytes[i] === 0xF0) { const j = bytes.indexOf(0xF7, i); msgs.push(bytes.slice(i, j + 1)); i = j; }
  return msgs;
}
const out = talk(ex, [...HDR, 0x01, 0xF7], 4);       // (two chunks a frame: 138 in about 1.2 s)
ok(out[0] && out[0][4] === 0x10 && num(out[0]) === out.length - 1 && out.length > 130, `SAVE PRESETS: 10 n and n chunks (${out.length - 1})`);
const syx = out.slice(1).map((m) => [...HDR, 0x02, ...m.slice(5)]).concat([[...HDR, 0x03, 0xF7]]);
const pr = (e) => new Uint8Array(e.memory.buffer, e.web_nor() + 0xF8000, 8192).slice();
const was = pr(ex);
ex = await boot({});
ok(pr(ex)[0] === 0xFF, "a fresh simulator: no presets");
let took = 0;
for (const m of syx.slice(0, -1)) { const a = talk(ex, m); if (a[0] && a[0][4] === 0x12 && num(a[0]) === took) took++; }
ok(took === syx.length - 1, `LOAD PRESETS: each part answered (${took})`);
const end = talk(ex, syx[syx.length - 1]);
ok(end[0] && end[0][4] === 0x13 && end[0][5] === 0, "LOAD PRESETS: written (13 0)");
ok(pr(ex).every((b, i) => b === was[i]), "the presets as they were saved");
console.log(`test_sim: ${checks} checks, ${fails} failed`);
process.exit(fails ? 1 : 0);
