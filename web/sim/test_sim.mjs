// SPDX-License-Identifier: GPL-3.0-only
// The web simulator in Node (no browser): softwax.wasm needs no imports, switches on, draws the record, sounds when a
// key is played and when PLAY runs the groove, lights PLAY, keeps a preset in the flash the page keeps and boots
// with it again, and plays a MIDI note.   node web/sim/test_sim.mjs [build/sim/softwax.wasm]
import fs from "fs";
import { storeSectors, restoreSectors } from "./worklet.js";
const file = process.argv[2] || "build/sim/softwax.wasm";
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
const tap = (ex, f, mask) => { f(mask); level(ex, 0.05); f(0); };
let ex = await boot({});
const quiet = level(ex, 1);
ok(quiet < -90, `silent at power-on (${quiet.toFixed(1)} dB)`);
ok(ex.web_screen_draws() > 10, "draws the screen");
const fb = new Uint16Array(ex.memory.buffer, ex.web_screen(), 240 * 240);
ok(new Set(fb).size >= 2, "the record: ink and paper");
tap(ex, ex.web_keys, 1 << 7);                       // C4: a stab
const stab = level(ex, 1);
ok(stab > -50, `a key: a chord (${stab.toFixed(1)} dB)`);
tap(ex, ex.web_buttons, 1 << 10);                   // PLAY
const groove = level(ex, 3);
ok(groove > -45 && ex.web_playing() === 1, `PLAY: the groove (${groove.toFixed(1)} dB)`);
ok(ex.web_lit_buttons() & (1 << 10), "PLAY lit");
ex.web_enc(3, 5); level(ex, 0.3);                    // KNOB 1 turned: the screen still draws
tap(ex, ex.web_buttons, 1 << 7); level(ex, 0.3);     // SAVE tapped: PRESETS
const w0 = ex.web_flash_writes_count();
ex.web_enc(5, 1); level(ex, 0.3); ex.web_enc(5, 1); level(ex, 0.5);   // KNOB 3 right twice: kept (slot 1)
ok(ex.web_flash_writes_count() === w0, "SAVE while PLAY runs: nothing written yet (no glitch)");
tap(ex, ex.web_buttons, 1 << 10); level(ex, 2);     // PLAY stopped: written 1.5 s later
ok(ex.web_playing() === 0, "PLAY stopped");
const store = storeSectors(new Uint8Array(ex.memory.buffer, ex.web_nor(), ex.web_nor_size()));
ok(ex.web_flash_writes_count() > w0 && Object.keys(store).includes(String(0xFB000)), "SAVE on PRESETS: the presets' sector kept");
ex = await boot(store);
ok(level(ex, 0.5) < -90, "boots again with the kept flash");
ok(ex.web_playing() === 0, "(not playing at power-on)");
ok(ex.web_midi(0x90, 60, 100) === 1, "a MIDI note queued");
const midi = level(ex, 1);
ok(midi > -50, `a MIDI note: a chord (${midi.toFixed(1)} dB)`);
console.log(`test_sim: ${checks} checks, ${fails} failed`);
process.exit(fails ? 1 : 0);
