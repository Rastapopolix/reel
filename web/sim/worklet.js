// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
// Reel in an AudioWorklet: Tessera's web/sim/worklet.js (Felucca's web/emu/worklet.js, hugelton/Felucca), the
// Tessera-only messages (the screen reader, project files, the ink, the demo) and the MIDI CC knobs left out: Reel
// reads those CCs itself. reel.wasm is the whole FM-1 firmware against a simulated FM-1 (web/sim/sim.c, which
// exports Felucca's web_* interface). Each render quantum asks it for 128 frames, which runs the device's clock
// forward; between quanta the page's input goes in and, about 30 times a second (4 when the page is hidden), the
// screen, the lights and any changed flash go out. After X0X's web/emu/worklet.js (charlesvestal/fm1-x0x, GPL-3.0).

// The flash the page keeps: the presets' two sectors (app/presets.c: 0xF8000 and 0xF9000, seven slots, FADERS and the
// look), each only if it holds something (an erased sector is all 0xFF). {offset: bytes}
export const STORE_AREAS = [[0xF8000, 0xFA000]];
export function storeSectors(nor) {
  const out = {};
  for (const [a, b] of STORE_AREAS)
    for (let off = a; off < b; off += 4096) {
      const s = nor.subarray(off, off + 4096);
      if (s.some((v) => v !== 0xFF)) out[off] = s.slice();
    }
  return out;
}
export function restoreSectors(nor, sectors) {
  for (const [k, v] of Object.entries(sectors || {})) {
    const off = +k, b = v instanceof Uint8Array ? v : new Uint8Array(v);
    if (STORE_AREAS.some(([a, e]) => off >= a && off + 4096 <= e && off % 4096 === 0) && b.length === 4096)
      nor.set(b, off);
  }
}

export const HOLD_MS = 24;

if (typeof registerProcessor === "function") {
  const clock = globalThis.performance ? () => globalThis.performance.now() : () => Date.now();
  class Reel extends AudioWorkletProcessor {
    constructor() {
      super();
      this.ex = null;
      this.sentDraws = -1;
      this.sentWrites = -1;
      this.sentLeds = "";
      this.lastFrame = 0;
      this.period = 1 / 30;
      this.busy = 0;
      this.frames = 0;
      this.queue = [];                                // button / key changes, each held >= HOLD_MS of device time
      this.nextOk = 0;
      this.total = 0;                                 // frames rendered since the device switched on
      this.take = null;                               // RECORD: the device as it was, and every input since (a take)
      this.port.onmessage = (e) => this.onMessage(e.data);
    }

    async onMessage(m) {
      if (m.type === "load") {
        try {
          const { instance } = await WebAssembly.instantiate(m.wasm, {});
          const ex = instance.exports;
          ex._initialize();
          ex.web_nor_erase();
          restoreSectors(new Uint8Array(ex.memory.buffer, ex.web_nor(), ex.web_nor_size()), m.sectors);
          ex.web_master(m.master ?? 700);
          ex.web_boot();
          this.ex = ex;
          this.sentWrites = ex.web_flash_writes_count();
          this.port.postMessage({ type: "ready", rate: ex.web_sample_rate() });
        } catch (err) {
          this.port.postMessage({ type: "error", message: String(err && err.message || err) });
        }
        return;
      }
      const ex = this.ex;
      if (!ex) return;
      if (m.type === "take_start") { this.takeStart(); return; }
      if (m.type === "take_stop") { this.takeStop(); return; }
      if (m.type === "sysex") {                      // SAVE / LOAD PRESETS: a message to the firmware (not in a take)
        if (!ex.web_sysex) { this.port.postMessage({ type: "sysex_ack", ok: false }); return; }
        new Uint8Array(ex.memory.buffer, ex.web_sx_in(), m.data.length).set(m.data);
        this.port.postMessage({ type: "sysex_ack", ok: !!ex.web_sysex(m.data.length) });
        return;
      }
      if (this.take) this.take.events.push([this.total - this.take.t0, m.type,
        m.type === "enc" ? [m.role, m.n | 0] : m.type === "midi" ? Array.from(m.data) : m.mask ?? m.value]);
      if (m.type === "buttons" || m.type === "keys") this.queue.push(m);
      else if (m.type === "enc") ex.web_enc(m.role, m.n | 0);
      else if (m.type === "master") ex.web_master(m.value | 0);
      else if (m.type === "midi") ex.web_midi(m.data[0] | 0, m.data[1] | 0, m.data[2] | 0);
      else if (m.type === "visible") this.period = m.on ? 1 / 30 : 1 / 4;
    }

    // A take (RECORD; tools/replay.mjs plays it again): the whole device (the wasm's memory: every setting, the generators'
    // dice, the transport, the echoes in the lines) when RECORD is pressed, and each input as it arrives, at the frame
    // count it arrives at (applied from the next render quantum, as here). Same wasm + same inputs = the same frames.
    takeStart() {
      const ex = this.ex;
      this.take = { t0: this.total, memory: new Uint8Array(ex.memory.buffer).slice(), events: [],
        queue: this.queue.map((m) => [m.type, m.mask >>> 0]), hold: Math.max(0, this.nextOk - ex.web_now_ms()) };
    }
    takeStop() {
      const t = this.take;
      if (!t) return;
      this.take = null;
      this.port.postMessage({ type: "take", frames: this.total - t.t0, memory: t.memory, events: t.events, queue: t.queue,
        hold: t.hold, holdMs: HOLD_MS }, [t.memory.buffer]);
    }

    publish() {
      const ex = this.ex, mem = ex.memory.buffer;
      const msg = { type: "frame" };
      const leds = [ex.web_lit_buttons(), ex.web_lit_keys(), ex.web_dim_buttons(), ex.web_dim_keys(), ex.web_dim_level(),
                    ex.web_breath_buttons(), ex.web_breath_keys(), ex.web_mid_keys ? ex.web_mid_keys() : 0];
      const an = ex.web_anim_levels ? ex.web_anim_levels() : 0;   // the power-on sweep: each LED's level
      const anim = an ? Array.from(new Uint8Array(mem, an, 41)) : null;
      const key = leds.join(",") + (anim ? ";" + anim.join(",") : "");
      if (key !== this.sentLeds) {
        this.sentLeds = key;
        msg.leds = leds;
        msg.anim = anim;
      }
      if (this.frames >= 44100) {                     // the share of real time spent running the device
        msg.load = this.busy / (this.frames / 44.1);
        this.busy = this.frames = 0;
      }
      if (ex.web_words) {                              // the page's knobs in words, when they change
        const at = ex.web_words(), b = new Uint8Array(mem, at, ex.web_words_len());
        let w = "";
        for (let i = 0; i < b.length; i++) w += String.fromCharCode(b[i]);
        if (w !== this.sentWords) msg.words = this.sentWords = w;
      }
      const transfer = [];
      const draws = ex.web_screen_draws();
      if (draws !== this.sentDraws) {
        this.sentDraws = draws;
        msg.fb = new Uint16Array(mem, ex.web_screen(), 240 * 240).slice();
        transfer.push(msg.fb.buffer);
      }
      const writes = ex.web_flash_writes_count();
      if (writes !== this.sentWrites) {               // a save is done within one main-loop pass: whole here
        this.sentWrites = writes;
        msg.sectors = storeSectors(new Uint8Array(mem, ex.web_nor(), ex.web_nor_size()));
      }
      if (msg.leds || msg.fb || msg.sectors || msg.load !== undefined || msg.words) this.port.postMessage(msg, transfer);
    }

    // A click's down and up can arrive within one render quantum, but the FM-1's contacts never close for less than
    // its debounce, and the UI reads them once a frame: each change of the buttons or the keys stays HOLD_MS of the
    // device's time before the next one goes in (a tap: down for a frame and more, then up).
    input() {
      const ex = this.ex, now = ex.web_now_ms();
      while (this.queue.length && now - this.nextOk >= 0) {
        const m = this.queue.shift();
        if (m.type === "buttons") ex.web_buttons(m.mask >>> 0);
        else ex.web_keys(m.mask >>> 0);
        this.nextOk = now + HOLD_MS;
      }
    }

    process(inputs, outputs) {
      const ex = this.ex;
      if (!ex) return true;
      if (this.queue.length) this.input();
      const out = outputs[0], n = out[0].length;
      const t0 = clock();
      ex.web_render(n);
      this.busy += clock() - t0;
      this.frames += n;
      this.total += n;
      const sx = ex.web_sysex_out ? ex.web_sysex_out() : 0;   // the firmware's answers (the presets file)
      if (sx) this.port.postMessage({ type: "sysex", data: new Uint8Array(ex.memory.buffer, ex.web_sx_out(), sx).slice() });
      out[0].set(new Float32Array(ex.memory.buffer, ex.web_out_l(), n));
      if (out[1]) out[1].set(new Float32Array(ex.memory.buffer, ex.web_out_r(), n));
      if (currentTime - this.lastFrame >= this.period) {
        this.lastFrame = currentTime;
        this.publish();
      }
      return true;
    }
  }
  registerProcessor("reel", Reel);
}
