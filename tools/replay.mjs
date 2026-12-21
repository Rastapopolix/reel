// SPDX-License-Identifier: GPL-3.0-only
// Plays a take (the simulator's RECORD, web/sim/panel.js: .take.gz) again through the same softwax.wasm, exactly: the
// wasm's memory as it was when RECORD was pressed, then each input at the frame it arrived (as the worklet applies
// them), so the screen and the sound come out as they were, at any size and frame rate.
//   node tools/replay.mjs TAKE.take.gz OUT.mp4 [--fps 30] [--scale 4] [--from S] [--to S] [--tail S]
//   node tools/replay.mjs TAKE.take.gz --info          what the take holds
//   node tools/replay.mjs TAKE.take.gz --hash          the SHA-256 of its sound and of its screens (tools/take_test.mjs)
// OUT.mp4: the screen at --scale (nearest neighbour) and the sound (needs ffmpeg). OUT.wav beside it: the sound alone.
// A take: gzip("FM1TAKE1", u32 header length, header JSON, u32 wasm length, the wasm, the wasm's memory), web/sim/panel.js.
import fs from "fs";
import zlib from "zlib";
import crypto from "crypto";
import { spawn } from "child_process";

const args = process.argv.slice(2);
const opt = (k, d) => { const i = args.indexOf(k); return i >= 0 ? Number(args[i + 1]) : d; };
const takeFile = args[0], outFile = args[1] && !args[1].startsWith("--") ? args[1] : null;
if (!takeFile) { console.error("usage: node tools/replay.mjs TAKE.take.gz OUT.mp4 [--fps 30] [--scale 4] [--from S] [--to S] [--tail S] | --info | --hash"); process.exit(2); }
const raw = zlib.gunzipSync(fs.readFileSync(takeFile));
if (raw.toString("latin1", 0, 8) !== "FM1TAKE1") { console.error("replay: not a take"); process.exit(2); }
const hl = raw.readUInt32LE(8), take = JSON.parse(raw.toString("utf8", 12, 12 + hl));
const wl = raw.readUInt32LE(12 + hl), wasm = raw.subarray(16 + hl, 16 + hl + wl), mem = raw.subarray(16 + hl + wl);
const sha = crypto.createHash("sha256").update(wasm).digest("hex");
const RATE = take.sample_rate || 44100, BLOCK = 128;
if (take.wasm_sha256 && take.wasm_sha256 !== sha) console.error("replay: the take's wasm doesn't match its SHA-256: damaged?");
if (args.includes("--info")) {
  const kinds = {};
  for (const e of take.events) kinds[e[1]] = (kinds[e[1]] || 0) + 1;
  console.log(`${take.firmware} take ${take.started}: ${(take.frames / RATE).toFixed(1)} s, ${take.events.length} inputs`, kinds,
    `memory ${(mem.length / 1048576).toFixed(1)} MB, wasm ${sha.slice(0, 12)}`);
  process.exit(0);
}

// the device, as it was
const ex = (await WebAssembly.instantiate(wasm, {})).instance.exports;
(ex._initialize || ex.__wasm_call_ctors || (() => {}))();
const grow = Math.ceil((mem.length - ex.memory.buffer.byteLength) / 65536);
if (grow > 0) ex.memory.grow(grow);
new Uint8Array(ex.memory.buffer).set(mem);
const queue = take.queue.map(([type, mask]) => ({ type, mask }));
let nextOk = ex.web_now_ms() + (take.hold || 0);
const HOLD_MS = take.hold_ms || 24;
function input() {                                   // (worklet.js input: each button / key change held HOLD_MS)
  const now = ex.web_now_ms();
  while (queue.length && now - nextOk >= 0) {
    const m = queue.shift();
    if (m.type === "buttons") ex.web_buttons(m.mask >>> 0); else ex.web_keys(m.mask >>> 0);
    nextOk = now + HOLD_MS;
  }
}
function apply([, type, v]) {                        // (worklet.js onMessage)
  if (type === "buttons" || type === "keys") queue.push({ type, mask: v });
  else if (type === "enc") ex.web_enc(v[0], v[1] | 0);
  else if (type === "master") ex.web_master(v | 0);
  else if (type === "midi") ex.web_midi(v[0] | 0, v[1] | 0, v[2] | 0);
}

// play it again: the screen at each frame time in [from, to), the sound throughout
const fps = opt("--fps", 30), scale = opt("--scale", 4), from = opt("--from", 0);
const to = Math.min(opt("--to", Infinity), take.frames / RATE + opt("--tail", 0));
const end = Math.round(to * RATE), size = 240 * scale;
const hash = args.includes("--hash"), hs = crypto.createHash("sha256"), hv = crypto.createHash("sha256");
let ff = null;
if (outFile) {
  ff = spawn("ffmpeg", ["-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", `${size}x${size}`, "-framerate", String(fps),
    "-i", "-", "-c:v", "libx264", "-preset", "veryfast", "-crf", "14", "-pix_fmt", "yuv420p", outFile.replace(/\.mp4$/, ".video.mp4")],
    { stdio: ["pipe", "inherit", "inherit"] });
}
const rgb = Buffer.alloc(size * size * 3), row = Buffer.alloc(240 * 3);
function screen() {                                  // (index.html drawScreen: the panel's byte order -> RGB565 -> RGB)
  const fb = new Uint16Array(ex.memory.buffer, ex.web_screen(), 240 * 240);
  for (let y = 0; y < 240; y++) {
    for (let x = 0; x < 240; x++) {
      const v = fb[y * 240 + x], p = ((v >> 8) | (v << 8)) & 0xFFFF;
      row[x * 3] = Math.round(((p >> 11) & 31) * 255 / 31); row[x * 3 + 1] = Math.round(((p >> 5) & 63) * 255 / 63); row[x * 3 + 2] = Math.round((p & 31) * 255 / 31);
    }
    for (let x = 0; x < 240; x++) for (let k = 0; k < scale; k++) row.copy(rgb, ((y * scale) * size + x * scale + k) * 3, x * 3, x * 3 + 3);
    for (let k = 1; k < scale; k++) rgb.copy(rgb, (y * scale + k) * size * 3, y * scale * size * 3, (y * scale + 1) * size * 3);
  }
  return rgb;
}
async function write(buf) { if (!ff.stdin.write(buf)) await new Promise((r) => ff.stdin.once("drain", r)); }
const pcm = [];
let total = 0, ev = 0, nextFrame = Math.round(from * RATE);
while (total < end) {
  while (ev < take.events.length && take.events[ev][0] <= total) apply(take.events[ev++]);
  if (queue.length) input();
  ex.web_render(BLOCK);
  if (total >= from * RATE) {
    const l = new Float32Array(ex.memory.buffer, ex.web_out_l(), BLOCK), r = new Float32Array(ex.memory.buffer, ex.web_out_r(), BLOCK);
    const b = Buffer.alloc(BLOCK * 4);
    for (let i = 0; i < BLOCK; i++) {
      b.writeInt16LE(Math.max(-32768, Math.min(32767, Math.round(l[i] * 32767))), i * 4);
      b.writeInt16LE(Math.max(-32768, Math.min(32767, Math.round(r[i] * 32767))), i * 4 + 2);
    }
    if (hash) hs.update(b); else pcm.push(b);
  }
  total += BLOCK;
  while ((ff || hash) && total >= nextFrame && nextFrame < end) {
    if (hash) hv.update(new Uint8Array(ex.memory.buffer, ex.web_screen(), 240 * 240 * 2)); else await write(screen());
    nextFrame += RATE / fps;
  }
}
if (hash) { console.log(`sound ${hs.digest("hex")}\nscreen ${hv.digest("hex")}`); process.exit(0); }
if (!outFile) process.exit(0);
ff.stdin.end();
await new Promise((r) => ff.on("close", r));
const data = Buffer.concat(pcm), hdr = Buffer.alloc(44);           // the sound as a WAV (16-bit stereo)
hdr.write("RIFF", 0); hdr.writeUInt32LE(36 + data.length, 4); hdr.write("WAVEfmt ", 8); hdr.writeUInt32LE(16, 16);
hdr.writeUInt16LE(1, 20); hdr.writeUInt16LE(2, 22); hdr.writeUInt32LE(RATE, 24); hdr.writeUInt32LE(RATE * 4, 28);
hdr.writeUInt16LE(4, 32); hdr.writeUInt16LE(16, 34); hdr.write("data", 36); hdr.writeUInt32LE(data.length, 40);
const wav = outFile.replace(/\.mp4$/, ".wav");
fs.writeFileSync(wav, Buffer.concat([hdr, data]));
await new Promise((r) => spawn("ffmpeg", ["-y", "-loglevel", "error", "-i", outFile.replace(/\.mp4$/, ".video.mp4"), "-i", wav, "-c:v", "copy",
  "-c:a", "aac", "-b:a", "256k", "-shortest", outFile], { stdio: "inherit" }).on("close", r));
fs.unlinkSync(outFile.replace(/\.mp4$/, ".video.mp4"));
console.log(`replay: ${outFile} (${((end - from * RATE) / RATE).toFixed(1)} s at ${fps} fps, ${size} px) and ${wav}`);
