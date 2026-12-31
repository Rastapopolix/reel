// SPDX-License-Identifier: GPL-3.0-only
// node tests/editor_test.mjs [the simulator's wasm]: the preset editor (docs/editor/editor.js) on the firmware's own code: slots, the backup it
// sends, the loops, MIDI files. The same file in Reel and Soft Wax
import assert from "assert"; import fs from "fs";
import { Engine, LOOPS, messages, packPreset, readPreset, readMidi, writeMidi, fit } from "../docs/editor/editor.js";
const sw = !fs.existsSync("dsp/reels.c"), hdr = sw ? [0x53, 0x57] : [0x52, 0x4C], file = process.argv[2] || `build/sim/${sw ? "softwax" : "reel"}.wasm`;
const mod = await WebAssembly.compile(fs.readFileSync(file)), make = () => Engine.make(mod, hdr), eq = (a, b, what) => assert.deepEqual([...a], [...b], what);
const E = await make(), ex = E.ex, L = LOOPS[sw ? "loop" : "reels"], tempo = E.find("TEMPO");
/* every setting: each value goes in as it is, and comes back from a slot */
let n = 0;
const want = new Map();
for (let k = 0; k < ex.ed_count(); k++) {
  const name = E.str(ex.ed_name(k)), max = ex.ed_max(k); if (!name || !max || !ex.ed_id(k) || ["CLEAR", "PLACE", "BASS PLACE"].includes(name) || (sw && ["LINE", "TIME", "SYNC", "HOLD/REV", "BASS MODE"].includes(name))) continue;
  for (const v of [0, max, max >> 1]) { E.set(k, v); assert.equal(ex.ed_get(k), v, `${name} = ${v}`); } n++; want.set(k, max >> 1);
}
for (const [k] of [...want]) want.set(k, ex.ed_get(k));                 /* (some move others: as they are at the end) */
assert(n > 60, `${n} settings`); const st = E.state(); assert(E.put(3, st)); assert(E.used(3)); eq(E.slot(3), st, "a slot keeps the state");
ex.ed_init(); E.frame(2); E.restore(E.slot(3)); for (const [k, v] of want) assert.equal(ex.ed_get(k), v, `${E.str(ex.ed_name(k))} back from its slot`); eq(E.state(), st, "the state again");
/* a loop: in, out, and in the slot */
ex.ed_init(); E.frame(2); if (sw) E.set(E.find("BARS"), 1);
const loop = sw ? { len: 32, notes: [{ at: 0, len: 3, note: 60, vel: 127, vox: 0 }, { at: 30, len: 2, note: 43, vel: 95, vox: 0 }] } : { len: 13 * 24, notes: [{ at: 0, len: 24, note: 60, vel: 31, age: 0 }, { at: 0, len: 48, note: 67, vel: 12, age: 0 }, { at: 300, len: 12, note: 50, vel: 20, age: 0 }] };
const r = sw ? 0 : 4; assert.equal(L.put(E, r, loop), loop.notes.length); assert.deepEqual(L.get(E, r), loop); const s2 = E.state(); ex.ed_init(); E.frame(2); assert.equal(L.get(E, r).notes.length, 0); E.restore(s2); assert.deepEqual(L.get(E, r), loop, "the loop, from the state");
if (!sw) {                                                             /* the tape is full at 88, whichever reels hold them */
  const many = Array.from({ length: 100 }, (_, i) => ({ at: i, len: 1, note: 60, vel: 10, age: 0 })); L.put(E, 0, { len: 200, notes: many }); assert.equal(L.get(E, 0).notes.length, 85); assert.equal(L.room(E, 0), 0); assert.deepEqual(L.get(E, r), loop); L.put(E, 0, { len: 0, notes: [] }); assert.equal(L.get(E, 0).len, 0);
}
/* PLAY plays it */
const level = (sec) => { let s = 0, c = 0; for (let i = 0; i < sec * 44; i++) { ex.web_render(1000); for (const v of new Float32Array(ex.memory.buffer, ex.web_out_l(), 1000)) { s += v * v; c++; } } return 10 * Math.log10(s / c + 1e-12); };
level(3); if (sw) E.set(E.find("PATTERN"), 1); ex.web_buttons(1 << 10); E.frame(2); ex.web_buttons(0); E.frame(2); assert(ex.web_playing()); assert(level(2) > -60, "PLAY sounds"); ex.web_buttons(1 << 10); E.frame(2); ex.web_buttons(0); E.frame(2); assert(!ex.web_playing());
/* the backup: a file; into another; one slot changed there; the rest, and what isn't a slot, as it was */
const A = await make(); A.ex.ed_sound_load(2); A.frame(2); const a0 = A.state(); assert(A.put(0, a0)); assert(A.put(6, st)); const m = A.backup(); assert(m.length > 60);
assert.deepEqual(messages(new Uint8Array(m.flat()), hdr), m); assert.equal(messages(new Uint8Array(m.flat()).slice(0, 900), hdr), null); assert.equal(messages(new Uint8Array(m.flat()), [1, 2]), null);
const B = await make(); assert.equal(B.backup().length, 0); assert(B.load(m)); assert(B.used(0) && B.used(6) && !B.used(1)); eq(B.slot(0), a0); eq(B.slot(6), st);
assert(B.put(1, st)); assert(B.put(6, null)); assert(!B.used(6)); const C = await make(); assert(C.load(B.backup())); assert(C.used(0) && C.used(1) && !C.used(6)); eq(C.slot(0), a0); eq(C.slot(1), st);
const bad = m.map((x) => [...x]); bad[3][20] ^= 1; assert(!C.load(bad), "a damaged one is refused"); eq(C.slot(1), st, "and changes nothing");
{ /* the device's own settings in the backup (FADERS' links, MIDI OUT, the look) come through a changed slot */
  const raw = (ms) => { const o = []; for (const x of ms.slice(0, -1)) { let acc = 0, nb = 0, k = 0; for (const b of x.slice(sw ? 6 : 7, -1)) { acc |= b << nb; nb += 7; if (nb >= 8 && k++ < 56) { o.push(acc & 255); acc >>>= 8; nb -= 8; } } } return o; };
  const D = await make(); assert(D.put(0, a0)); const before = raw(D.backup()); assert(D.put(5, st)); const after = raw(D.backup()), off = sw ? 16 : 3840 + 16; eq(after.slice(off, off + 96), before.slice(off, off + 96), "FADERS' links kept");
}
/* one preset's file */
const p = packPreset(st, "Reel"); eq(readPreset(p, "Reel", st.length), st); assert.equal(readPreset(p, "Soft Wax", st.length), null); assert.equal(readPreset(p.slice(1), "Reel", st.length), null);
/* MIDI: out, and in again; onto the grid */
const parts = [{ name: "Reel A", len: 13, notes: [{ at: 0, len: 1, note: 60, vel: 100 }, { at: 1, len: 0.5, note: 60, vel: 90 }] }, { name: "Reel C", len: 19, notes: [{ at: 18.5, len: 0.5, note: 40, vel: 1 }] }], mid = writeMidi(parts, 72, "x"), got = readMidi(mid);
assert.deepEqual(got.map((x) => x.name), ["Reel A", "Reel C"]); assert.deepEqual(got[0].notes, parts[0].notes); assert.deepEqual(got[1].notes, parts[1].notes);
assert.throws(() => readMidi(new Uint8Array(20)), /isn't a MIDI file/);
eq(fit([{ at: 4.02, len: 0.9, note: 60, vel: 127 }, { at: 4.03, len: 1, note: 60, vel: 9 }, { at: 9, len: 1, note: 62, vel: 64 }], LOOPS.reels, 6, 96, 88).map((x) => `${x.at} ${x.len} ${x.note} ${x.vel}`), ["0 24 60 31"], "to the bar it starts in; twice the same note once; past the end left out");
eq(fit([{ at: 0, len: 1, note: 64, vel: 127 }, { at: 0, len: 1, note: 60, vel: 127 }, { at: 1, len: 0.1, note: 20, vel: 127 }], LOOPS.loop, 1, 16, 64).map((x) => `${x.at} ${x.len} ${x.note}`), ["0 4 60"], "one root a place, the lowest; out of range left out");
assert.equal(ex.ed_get(tempo) + 40 > 39, true);
console.log(`editor: ok (${n} settings)`);
