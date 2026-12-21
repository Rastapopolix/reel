// SPDX-License-Identifier: GPL-3.0-only
// A take plays again exactly (web/sim/panel.js RECORD, tools/replay.mjs): the device runs as in the worklet (a groove,
// echoes in the lines), RECORD takes its memory, then knob turns, buttons, keys, MASTER and MIDI arrive between render
// quanta as they do from the page; the take is written as the page writes it, and replay.mjs's sound and screens
// (--hash) must equal this run's to the bit.   node tools/take_test.mjs build/sim/reel.wasm
import fs from "fs";
import zlib from "zlib";
import crypto from "crypto";
import { execFileSync } from "child_process";

const wasmFile = process.argv[2] || "build/sim/reel.wasm";
const wasm = fs.readFileSync(wasmFile);
const ex = (await WebAssembly.instantiate(wasm, {})).instance.exports;
(ex._initialize || ex.__wasm_call_ctors || (() => {}))();
ex.web_nor_erase(); ex.web_master(700); ex.web_boot();

// the worklet (worklet.js onMessage, input, process), as it runs in the browser
const BLOCK = 128, HOLD_MS = 24, RATE = 44100, FPS = 30;
let queue = [], nextOk = 0, total = 0, take = null;
function message(m) {
  if (m.type === "take_start") {
    take = { t0: total, memory: new Uint8Array(ex.memory.buffer).slice(), events: [],
      queue: queue.map((q) => [q.type, q.mask >>> 0]), hold: Math.max(0, nextOk - ex.web_now_ms()) };
    return;
  }
  if (take) take.events.push([total - take.t0, m.type, m.type === "enc" ? [m.role, m.n | 0] : m.type === "midi" ? Array.from(m.data) : m.mask ?? m.value]);
  if (m.type === "buttons" || m.type === "keys") queue.push(m);
  else if (m.type === "enc") ex.web_enc(m.role, m.n | 0);
  else if (m.type === "master") ex.web_master(m.value | 0);
  else if (m.type === "midi") ex.web_midi(m.data[0] | 0, m.data[1] | 0, m.data[2] | 0);
}
function render() {
  const now = ex.web_now_ms();
  while (queue.length && now - nextOk >= 0) {
    const m = queue.shift();
    if (m.type === "buttons") ex.web_buttons(m.mask >>> 0); else ex.web_keys(m.mask >>> 0);
    nextOk = now + HOLD_MS;
  }
  ex.web_render(BLOCK);
  total += BLOCK;
}
const at = (s) => Math.round(s * RATE / BLOCK) * BLOCK;
function run(to, script, onBlock) {                  // render to frame count `to`, the script's messages on the way
  while (total < to) {
    while (script.length && script[0][0] <= total) message(script.shift()[1]);
    render();
    if (onBlock) onBlock();
  }
}

// before RECORD: a key, PLAY, the lines filling
run(at(1), [[at(0.2), { type: "keys", mask: 1 << 7 }], [at(0.3), { type: "keys", mask: 0 }],
  [at(0.5), { type: "buttons", mask: 1 << 10 }], [at(0.52), { type: "buttons", mask: 0 }]]);
run(at(3), []);
// RECORD, then a performance: turns (fast and slow), HOME, keys held over a quantum, MASTER, a MIDI note, PLAY off
const T = total;
message({ type: "take_start" });
const script = [
  [T + at(0.3), { type: "enc", role: 4, n: 3 }], [T + at(0.31), { type: "enc", role: 4, n: 2 }],
  [T + at(0.6), { type: "buttons", mask: 1 << 6 }], [T + at(0.6), { type: "buttons", mask: 0 }],   // (a tap inside one quantum)
  [T + at(1.0), { type: "keys", mask: 1 << 3 }], [T + at(1.4), { type: "keys", mask: 0 }],
  [T + at(1.7), { type: "enc", role: 5, n: -4 }], [T + at(2.0), { type: "master", value: 900 }],
  [T + at(2.3), { type: "midi", data: [0x90, 60, 100] }], [T + at(2.6), { type: "midi", data: [0x80, 60, 0] }],
  [T + at(3.0), { type: "enc", role: 3, n: 1 }], [T + at(3.5), { type: "buttons", mask: 1 << 10 }], [T + at(3.6), { type: "buttons", mask: 0 }]];
const end = T + at(5);
const hs = crypto.createHash("sha256"), hv = crypto.createHash("sha256");
let nextFrame = T;
run(end, script, () => {
  if (total - BLOCK < T) return;
  const l = new Float32Array(ex.memory.buffer, ex.web_out_l(), BLOCK), r = new Float32Array(ex.memory.buffer, ex.web_out_r(), BLOCK);
  const b = Buffer.alloc(BLOCK * 4);
  for (let i = 0; i < BLOCK; i++) {
    b.writeInt16LE(Math.max(-32768, Math.min(32767, Math.round(l[i] * 32767))), i * 4);
    b.writeInt16LE(Math.max(-32768, Math.min(32767, Math.round(r[i] * 32767))), i * 4 + 2);
  }
  hs.update(b);
  while (total >= nextFrame && nextFrame < end) { hv.update(new Uint8Array(ex.memory.buffer, ex.web_screen(), 240 * 240 * 2)); nextFrame += RATE / FPS; }
});
// the take, as the page writes it
const sha = crypto.createHash("sha256").update(wasm).digest("hex");
const head = Buffer.from(JSON.stringify({ format: "fm1-take/1", firmware: "reel", started: "test", wasm_sha256: sha, sample_rate: RATE,
  frames: end - T, hold_ms: HOLD_MS, hold: take.hold, queue: take.queue, fm1: false, events: take.events }));
const u32 = (n) => { const b = Buffer.alloc(4); b.writeUInt32LE(n); return b; };
const file = "build/take_test.take.gz";
fs.mkdirSync("build", { recursive: true });
fs.writeFileSync(file, zlib.gzipSync(Buffer.concat([Buffer.from("FM1TAKE1"), u32(head.length), head, u32(wasm.length), wasm, Buffer.from(take.memory)])));
const out = execFileSync("node", ["tools/replay.mjs", file, "--hash"]).toString();
const want = `sound ${hs.digest("hex")}\nscreen ${hv.digest("hex")}\n`;
let fails = 0;
const ok = (c, what) => { if (!c) { fails++; console.log("FAIL " + what); } };
const [gs, gv] = out.trim().split("\n"), [ws, wv] = want.trim().split("\n");
ok(gs === ws, "the replayed sound is the recorded one");
ok(gv === wv, "the replayed screens are the recorded ones");
ok(take.events.length === 13, `the take logged every input (${take.events.length})`);
ok(fs.statSync(file).size < 4e6, `the take is small (${(fs.statSync(file).size / 1e6).toFixed(2)} MB)`);
console.log(`take_test: ${fails ? fails + " failed" : "the take plays again exactly"} (${(fs.statSync(file).size / 1e6).toFixed(2)} MB)`);
process.exit(fails ? 1 : 0);
