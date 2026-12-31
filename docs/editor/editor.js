/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Theo Dainis
 * The preset editor: the firmware's own code (the simulator's WebAssembly, ../sim/) holds the sound, the loops and the seven slots,
 * so what is set, shown, heard and saved here is what the FM-1 does. One file, the same in Reel and Soft Wax; index.html gives what
 * differs (edit({...})). Its pieces without a page are tested by tests/editor_test.mjs. */
import { smf } from "../install/midirec.js";

/* a count or a part's number in the backup's messages: Reel has two bytes (the high seven bits first), Soft Wax one (their app/presets.c) */
const nb = (hdr) => (hdr[0] === 0x52 ? 2 : 1), num = (m, hdr) => (nb(hdr) === 2 ? m[5] << 7 | m[6] : m[5]);

/* ---- the engine: the wasm's exports, with words and bytes made easy ---- */
export class Engine {
  constructor(ex, hdr) { this.ex = ex; this.id = hdr; this.hdr = [0xF0, 0x7D, ...hdr]; }
  static async make(module, hdr) {
    const ex = (await WebAssembly.instantiate(module, {})).exports;
    ex._initialize(); ex.web_nor_erase(); ex.web_master(700); ex.web_boot();
    const e = new Engine(ex, hdr); e.frame(2); return e;
  }
  mem(at, n) { return new Uint8Array(this.ex.memory.buffer, at, n); }
  buf(n = this.ex.ed_slot_len()) { return this.mem(this.ex.ed_buf(), n); }
  str(at) { const m = new Uint8Array(this.ex.memory.buffer); let e = at; while (m[e]) e++; return new TextDecoder().decode(m.slice(at, e)); }
  find(name) { for (let k = 0; k < this.ex.ed_count(); k++) if (this.str(this.ex.ed_name(k)) === name) return k; throw new Error(`no setting ${name}`); }
  frame(n = 1) { while (n--) this.ex.ed_frame(); }
  set(k, v) { this.ex.ed_set(k, v); this.frame(2); }
  state() { this.ex.ed_state_get(); return this.buf().slice(); }
  restore(b) { this.buf().set(b); this.ex.ed_state_put(); this.frame(2); }
  used(n) { return !!(this.ex.ed_used() >> n & 1); }
  slot(n) { return this.ex.ed_slot_get(n) ? this.buf().slice() : null; }
  put(n, b) { const m = this.buf(); if (b) m.set(b); else m.fill(0); return !!this.ex.ed_slot_put(n); }
  /* the backup's messages (the install page's file: 02 ih il data.., 03), in and out */
  ask(m) {
    for (let t = 0; t < 8; t++) { this.mem(this.ex.web_sx_in(), m.length).set(m); if (this.ex.web_sysex(m.length)) break; this.frame(); }
    const out = []; let quiet = 0, cur = null;
    while (quiet < 3) {
      this.frame(); const n = this.ex.web_sysex_out(); if (!n) { quiet++; continue; } quiet = 0;
      for (const b of this.mem(this.ex.web_sx_out(), n).slice()) { if (b === 0xF0) cur = []; if (cur) cur.push(b); if (b === 0xF7 && cur) { out.push(cur); cur = null; } }
    }
    return out;
  }
  backup() {                                              /* [] : nothing kept */
    const got = this.ask([...this.hdr, 1, 0xF7]), n = got[0] && got[0][4] === 0x10 ? num(got[0], this.id) : 0, parts = got.filter((m) => m[4] === 0x11);
    if (!n) return [];
    if (parts.length !== n) throw new Error("The presets didn't come out whole.");
    return [...parts.map((m) => [...this.hdr, 2, ...m.slice(5)]), [...this.hdr, 3, 0xF7]];
  }
  load(msgs) { let r = null; for (const m of msgs) for (const a of this.ask(m)) if (a[4] === 0x13) r = a[5]; this.frame(2); return r === 0; }
}
/* a backup file's messages, or null when it isn't one of this firmware's */
export function messages(bytes, hdr) {
  const out = [], H = [0xF0, 0x7D, ...hdr];
  for (let i = 0; i < bytes.length; i++) if (bytes[i] === 0xF0) { const j = bytes.indexOf(0xF7, i); if (j < 0) return null; out.push([...bytes.slice(i, j + 1)]); i = j; }
  const parts = out.slice(0, -1), last = out[out.length - 1];
  const ours = (m, c) => m && H.every((b, i) => m[i] === b) && m[4] === c;
  return ours(last, 3) && parts.length && parts.every((m, i) => ours(m, 2) && m.length === 70 + nb(hdr) && num(m, hdr) === i) ? out : null;
}
/* one preset as a file: a line that says whose it is, then the slot's bytes */
export const packPreset = (b, kind) => new Uint8Array([...new TextEncoder().encode(`${kind} preset 1\n`), ...b]);
export function readPreset(bytes, kind, len) {
  const h = new TextEncoder().encode(`${kind} preset 1\n`);
  return bytes.length === h.length + len && h.every((b, i) => bytes[i] === b) ? bytes.slice(h.length) : null;
}

/* ---- MIDI files in: [{ name, notes: [{ at, len, note, vel }] in beats }], a part a track and channel with notes ---- */
export function readMidi(b) {
  const u = (i, n) => { let v = 0; while (n--) v = v * 256 + b[i++]; return v; }, id = (i) => String.fromCharCode(...b.slice(i, i + 4));
  if (b.length < 14 || id(0) !== "MThd") throw new Error("This isn't a MIDI file.");
  const div = u(12, 2), out = []; let at = 8 + u(4, 4);
  if (div & 0x8000 || !div) throw new Error("This MIDI file is timed in frames, not beats. Save it from the DAW with beats.");
  for (let t = 1; at + 8 <= b.length; t++) {
    const end = Math.min(at + 8 + u(at + 4, 4), b.length), ok = id(at) === "MTrk"; let i = at + 8, now = 0, st = 0, name = ""; at = end;
    if (!ok) { t--; continue; }
    const on = new Map(), parts = new Map(), vlq = () => { let v = 0, c; do { c = b[i++]; v = v * 128 + (c & 127); } while (c & 128 && i < end); return v; };
    while (i < end) {
      now += vlq(); if (b[i] & 128) st = b[i++];
      if (st === 0xFF) { const k = b[i++], n = vlq(); if (k === 3 && !name) name = new TextDecoder().decode(b.slice(i, i + n)); i += n; continue; }
      if (st === 0xF0 || st === 0xF7) { i += vlq(); continue; }
      const kind = st & 0xF0, ch = st & 15, d1 = b[i++], d2 = kind === 0xC0 || kind === 0xD0 ? 0 : b[i++], key = ch << 7 | d1;
      if (kind !== 0x90 && kind !== 0x80) continue;
      const was = on.get(key); if (was) { was.len = Math.max((now - was.t) / div, 0.01); on.delete(key); }
      if (kind === 0x90 && d2) { const n = { t: now, at: now / div, len: 0.25, note: d1, vel: d2 }; on.set(key, n); if (!parts.has(ch)) parts.set(ch, []); parts.get(ch).push(n); }
    }
    for (const n of on.values()) n.len = Math.max((now - n.t) / div, 0.01);
    for (const [ch, notes] of parts) out.push({ name: `${name || `Track ${t}`}${parts.size > 1 ? `, channel ${ch + 1}` : ""}`, notes: notes.map(({ at, len, note, vel }) => ({ at, len, note, vel })) });
  }
  if (!out.length) throw new Error("This MIDI file has no notes.");
  return out;
}
/* notes in beats to a file: parts: [{ name, notes }], each on a channel of its own */
export function writeMidi(parts, bpm, name) {
  const ev = [], names = {}; let end = 0;
  parts.forEach((p, ch) => { names[ch + 1] = p.name; for (const n of p.notes) { ev.push({ beat: n.at + n.len, s: 0x80 | ch, d1: n.note, d2: 0, o: 0 }, { beat: n.at, s: 0x90 | ch, d1: n.note, d2: n.vel, o: 1 }); } end = Math.max(end, p.len || 0, ...p.notes.map((n) => n.at + n.len)); });
  ev.sort((a, b) => a.beat - b.beat || a.o - b.o);          /* (an off before the next on at the same place) */
  return smf(ev, bpm, name, end, names);
}

/* ---- the loops, each a way to read and write notes in units (Reel: 24 a beat; Soft Wax: 16ths, one root a place) ---- */
const r16 = (m, i) => m[i] | m[i + 1] << 8;
export const LOOPS = {
  reels: {
    names: ["A", "B", "C", "D", "E", "F"], unit: 24, velMax: 31, one: false,
    get(e, r) { const n = e.ex.ed_reel_get(r), m = e.buf(n * 8 || 8), notes = []; for (let i = 0; i < n; i++) notes.push({ at: r16(m, 8 * i), len: r16(m, 8 * i + 2), note: m[8 * i + 4], vel: m[8 * i + 5], age: r16(m, 8 * i + 6) }); return { len: e.ex.ed_reel_len(r), notes }; },
    put(e, r, l) {
      const notes = [...l.notes].sort((a, b) => a.at - b.at).slice(0, e.ex.ed_notes_max()), m = e.buf(notes.length * 8 || 8);
      notes.forEach((n, i) => m.set([n.at & 255, n.at >> 8, n.len & 255, n.len >> 8, n.note, n.vel, (n.age || 0) & 255, (n.age || 0) >> 8], 8 * i));
      const got = e.ex.ed_reel_put(r, l.len, notes.length); e.frame(2); return got;
    },
    room(e, r) { return e.ex.ed_notes_max() - e.ex.ed_notes_all(); },
    place(e, r) { return e.ex.ed_reel_place(r); }, off(e, r) { return e.ex.ed_reel_sound(r) === 7 ? "This reel plays DRUMS: set its groove on the DRUMS pages below." : ""; },
  },
  loop: {
    names: null, unit: 4, velMax: 127, one: true, lo: 36, hi: 83,
    get(e) { e.ex.ed_loop_get(); const m = e.buf(256), len = e.ex.ed_loop_places(), notes = []; for (let i = 0; i < len; i++) if (m[4 * i]) notes.push({ at: i, len: m[4 * i + 1], note: m[4 * i], vel: m[4 * i + 2], vox: m[4 * i + 3] }); return { len, notes }; },
    put(e, _, l) {
      e.ex.ed_loop_get(); const m = e.buf(256), n = e.ex.ed_loop_places(); let got = 0;
      for (let i = 0; i < n; i++) m[4 * i] = 0;
      for (const x of l.notes) if (x.at < n) { got += !m[4 * x.at]; m.set([x.note, Math.min(x.len, 16), x.vel, x.vox || 0], 4 * x.at); }
      e.ex.ed_loop_put(); e.frame(2); return got;
    },
    room() { return 64; }, place(e) { return e.ex.ed_loop_place(); }, off() { return ""; },
  },
};
/* notes in beats onto a loop's grid: q units a step; from the first note's bar; what it can't hold is left out */
export function fit(notes, L, q, len, room) {
  const top = Math.floor(Math.min(...notes.map((n) => n.at)) / 4 + 1e-6) * 4, seen = new Set(), out = [];
  for (const n of [...notes].sort((a, b) => a.at - b.at || a.note - b.note)) {
    const at = Math.round((n.at - top) * L.unit / q) * q, key = L.one ? at : at << 7 | n.note;
    if (at >= len || out.length >= room || seen.has(key) || (L.lo && (n.note < L.lo || n.note > L.hi))) continue;
    seen.add(key); out.push({ at, len: Math.max(L.one ? 1 : 2, Math.min(Math.round(n.len * L.unit / q) * q || q, len)), note: n.note, vel: Math.max(1, Math.round(n.vel * L.velMax / 127)) });
  }
  return out;
}

/* ---- the page ---- */
const NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"], noteName = (n) => NAMES[n % 12] + (Math.floor(n / 12) - 1);
export async function edit(cfg) {
  const $ = (id) => document.getElementById(id), say = (s) => { $("say").textContent = s; };
  const el = (tag, o = {}, ...kids) => { const { aria, ...p } = o, e = Object.assign(document.createElement(tag), p); for (const k in aria || {}) e.setAttribute(`aria-${k}`, aria[k]); e.append(...kids); return e; };
  const btn = (text, fn, o = {}) => { const b = el("button", { type: "button", className: "btn line small", textContent: text, ...o }); b.addEventListener("click", fn); return b; };
  let module;
  try { const r = await fetch(cfg.wasm); if (!r.ok) throw new Error(`HTTP ${r.status}`); module = await WebAssembly.compile(await r.arrayBuffer()); }
  catch (e) { say(`The editor's engine didn't load (${e.message}). Reload the page.`); return null; }
  const E = await Engine.make(module, cfg.hdr), ex = E.ex, L = LOOPS[cfg.loops], KEY = `${cfg.file}-editor`;
  for (const k of ["ring", "tempo", "bars"]) if (cfg[k]) cfg[k] = E.find(cfg[k]);   /* (named in index.html, so a setting can move in the firmware) */
  const store = { get() { try { return localStorage.getItem(KEY); } catch (_) { return null; } }, set(v) { try { localStorage.setItem(KEY, v); } catch (_) { /* not kept, then */ } } };
  const b64 = (b) => { let s = ""; for (const x of b) s += String.fromCharCode(x); return btoa(s); }, un64 = (s) => Uint8Array.from(atob(s), (c) => c.charCodeAt(0));
  const download = (bytes, name) => { const a = el("a", { href: URL.createObjectURL(new Blob([bytes], { type: "application/octet-stream" })), download: name }); a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 4000); };
  const day = () => new Date().toISOString().slice(0, 10), SLOTS = 7;
  let reel = 0, sel = -1, dirty = false, cur = -1, busy = false;
  /* undo: the whole sound before each change; a run of the same change is one step; a slot written over is in its step too */
  const past = [], future = []; let runKey = "", runAt = 0;
  const now = (slot = -1) => ({ s: E.state(), reel, cur, dirty, slot, bytes: slot >= 0 ? E.slot(slot) : null });
  function mark(key = "", slot = -1) {
    const t = Date.now(); if (key && key === runKey && t - runAt < 900) { runAt = t; return; }
    runKey = key; runAt = t; past.push(now(slot)); if (past.length > 80) past.shift(); future.length = 0;
  }
  function back(from, to) {
    const p = from.pop(); if (!p) return;
    to.push(now(p.slot)); E.restore(p.s); if (p.slot >= 0) { E.put(p.slot, p.bytes); keep(); }
    ({ reel, cur, dirty } = p); sel = -1; runKey = ""; pickReel(reel); all();
  }
  const keep = () => { try { store.set(b64(E.backup().flat())); } catch (_) { /* the slots stay as they are */ } };
  const changed = () => { dirty = true; };
  const pickReel = (r) => { reel = r; if (cfg.ring !== undefined) E.set(cfg.ring, r); };

  /* ---- sound: rendered here, a little ahead ---- */
  let ac = null, gain = null, next = 0, pump = 0;
  function audio() {
    if (ac) { ac.resume(); return; }
    ac = new AudioContext({ sampleRate: 44100 }); gain = ac.createGain(); gain.gain.value = 0.8; gain.connect(ac.destination);
    pump = setInterval(() => {
      if (ac.state !== "running") return;
      if (next < ac.currentTime) next = ac.currentTime + 0.03;
      while (next < ac.currentTime + 0.15) {
        const b = ac.createBuffer(2, 1024, 44100); ex.web_render(1024);
        b.copyToChannel(new Float32Array(ex.memory.buffer, ex.web_out_l(), 1024), 0); b.copyToChannel(new Float32Array(ex.memory.buffer, ex.web_out_r(), 1024), 1);
        const s = ac.createBufferSource(); s.buffer = b; s.connect(gain); s.start(next); next += 1024 / 44100;
      }
    }, 30);
  }
  const press = (b) => { ex.web_buttons(1 << b); E.frame(2); ex.web_buttons(0); E.frame(2); };
  function play() { audio(); press(10); playing(); }
  const playing = () => { const on = !!ex.web_playing(); $("play").textContent = on ? "STOP" : "PLAY"; $("play").setAttribute("aria-pressed", on); return on; };
  let hearT = 0;
  function hear(n, vel) { if (ex.web_playing()) return; audio(); ex.web_midi(0x90, n, Math.max(1, Math.round(vel * 127 / L.velMax))); clearTimeout(hearT); hearT = setTimeout(() => ex.web_midi(0xB0, 123, 0), 350); }

  /* ---- the slots ---- */
  function slots() {
    const box = $("slots"); box.textContent = "";
    for (let i = 0; i < SLOTS; i++) {
      const used = E.used(i), row = el("div", { className: `slot${i === cur ? " on" : ""}` });
      row.append(el("b", { className: "px", textContent: String(i + 1) }), el("span", { textContent: !used ? "empty" : i === cur ? dirty ? "open, with changes" : "open" : "a preset" }),
        btn("OPEN", () => { if (dirty && !confirm("Your changes aren't in a slot. Open this preset over them? UNDO brings them back.")) return; mark(); E.restore(E.slot(i)); cur = i; dirty = false; sel = -1; pickReel(reel); all(); say(`Preset ${i + 1} is open.`); }, { disabled: !used, aria: { label: `Open preset ${i + 1}` } }),
        btn("SAVE HERE", () => { if (used && i !== cur && !confirm(`Slot ${i + 1} has a preset. Replace it?`)) return; mark("", i); const ok = E.put(i, E.state()); if (ok) { cur = i; dirty = false; keep(); } all(); say(ok ? `Saved in slot ${i + 1}, here in the browser. SEND puts all seven on the FM-1.` : "It didn't save."); }, { aria: { label: `Save in slot ${i + 1}` } }),
        btn("FILE", () => download(packPreset(E.slot(i), cfg.name), `${cfg.file}-preset-${i + 1}.${cfg.ext}`), { disabled: !used, aria: { label: `Preset ${i + 1} as a file` } }),
        btn("CLEAR", () => { if (!confirm(`Empty slot ${i + 1}?`)) return; mark("", i); E.put(i, null); if (cur === i) { cur = -1; dirty = true; } keep(); all(); say(`Slot ${i + 1} is empty. UNDO brings it back.`); }, { disabled: !used, aria: { label: `Empty slot ${i + 1}` } }));
      box.append(row);
    }
  }

  /* ---- the settings: a card a page, a slider a setting ---- */
  const rows = [];
  let group = 0;
  function cards() {
    const tabs = $("groups"), box = $("cards"); tabs.textContent = box.textContent = ""; rows.length = 0;
    cfg.groups.forEach(([name], i) => tabs.append(btn(name, () => { group = i; cards(); values(); }, { aria: { pressed: i === group } })));
    for (let p = 0; p * 4 < ex.ed_count(); p++) {
      const title = E.str(ex.ed_page(p)); if (!cfg.groups[group][1].includes(title)) continue;
      const card = el("fieldset", { className: "card" }, el("legend", { textContent: title }));
      for (let k = p * 4; k < p * 4 + 4; k++) {
        const name = E.str(ex.ed_name(k)); if (!name || cfg.skip.includes(name)) continue;
        const r = el("input", { type: "range", min: 0 }), out = el("output"), lab = el("span"), help = E.str(ex.ed_help(k));
        r.addEventListener("input", () => { mark(`k${k}`); E.set(k, +r.value); changed(); if (cfg.redraw.includes(name)) { sel = -1; draw(); } values(); slotsSoon(); });
        card.append(el("label", { title: help }, lab, out, r)); rows.push({ k, r, out, lab });
      }
      box.append(card);
    }
  }
  function values() {
    for (const { k, r, out, lab } of rows) {
      const max = cfg.top[E.str(ex.ed_name(k))] ?? ex.ed_max(k), text = E.str(ex.ed_text(k));
      lab.textContent = E.str(ex.ed_name(k)); r.max = max; if (document.activeElement !== r || !r.matches(":active")) r.value = ex.ed_get(k);
      out.textContent = text; r.setAttribute("aria-label", lab.textContent); r.setAttribute("aria-valuetext", text); r.disabled = max === 0 || /^(-|NOT )/.test(text);
    }
    $("undo").disabled = !past.length; $("redo").disabled = !future.length;
  }
  let soon = 0; const slotsSoon = () => { clearTimeout(soon); soon = setTimeout(slots, 120); };

  /* ---- the loop: a piano roll ---- */
  const cv = $("roll"), cx = cv.getContext("2d"), ROW = 12, LEFT = 40, ROWS = 36; let low = 48, drag = null, loop = { len: 0, notes: [] }, wide = 0;
  const css = (n) => getComputedStyle(document.documentElement).getPropertyValue(n).trim() || "#888";
  const grid = () => Math.max(1, Math.round(L.unit * +$("grid").value)), xOf = (t) => LEFT + t * wide, yOf = (n) => (low + ROWS - 1 - n) * ROW;
  function frameNotes() { const l = L.get(E, reel); if (!l.notes.length) return; const a = Math.min(...l.notes.map((n) => n.note)), b = Math.max(...l.notes.map((n) => n.note)); if (a < low || b >= low + ROWS) low = Math.max(0, Math.min(127 - ROWS, Math.round((a + b) / 2) - ROWS / 2)); }
  function draw(head = -1) {
    loop = L.get(E, reel); const beats = loop.len / L.unit, w = Math.max($("scroll").clientWidth - 4, 280), d = devicePixelRatio || 1;
    wide = Math.max((w - LEFT) / Math.max(loop.len, L.unit * 4), 14 / L.unit); const W = Math.max(w, LEFT + Math.ceil(loop.len * wide)), H = ROWS * ROW;
    if (cv.width !== Math.round(W * d) || cv.height !== Math.round(H * d)) { cv.width = Math.round(W * d); cv.height = Math.round(H * d); cv.style.width = `${W}px`; cv.style.height = `${H}px`; }
    cx.setTransform(d, 0, 0, d, 0, 0); cx.fillStyle = css("--bg"); cx.fillRect(0, 0, W, H);
    const ink = css("--ink"), soft = css("--soft"), c = cfg.inks ? css(cfg.inks[reel]) : ink;
    for (let i = 0; i < ROWS; i++) {
      const n = low + i, y = yOf(n);
      if ([1, 3, 6, 8, 10].includes(n % 12)) { cx.globalAlpha = 0.1; cx.fillStyle = soft; cx.fillRect(LEFT, y, W, ROW); cx.globalAlpha = 1; }
      if (n % 12 === 0) { cx.fillStyle = soft; cx.fillRect(LEFT, y + ROW - 1, W, 1); cx.fillStyle = ink; cx.font = "11px ui-monospace, monospace"; cx.fillText(noteName(n), 4, y + ROW - 2); }
    }
    for (let b = 0; b <= beats; b++) { cx.globalAlpha = b % 4 ? 0.3 : 0.9; cx.fillStyle = soft; cx.fillRect(Math.round(xOf(b * L.unit)), 0, 1, H); } cx.globalAlpha = 1;
    loop.notes.forEach((n, i) => {
      if (n.note < low || n.note >= low + ROWS) return;
      const x = xOf(n.at), y = yOf(n.note), ww = Math.max(4, Math.min(n.len, loop.len - n.at) * wide - 1);
      cx.globalAlpha = 0.35 + 0.65 * n.vel / L.velMax; cx.fillStyle = c; cx.fillRect(x, y + 1, ww, ROW - 2); cx.globalAlpha = 1;
      if (i === sel) { cx.strokeStyle = ink; cx.lineWidth = 2; cx.strokeRect(x - 1, y, ww + 2, ROW); }
    });
    if (head >= 0) { cx.fillStyle = ink; cx.fillRect(xOf(head), 0, 2, H); }
    if (!loop.len) { cx.fillStyle = ink; cx.font = "14px ui-monospace, monospace"; cx.fillText("Empty. Click to put a note here.", LEFT + 16, H / 2); }
    const n = loop.notes[sel], off = L.off(E, reel);
    $("note").textContent = off || (n ? `${noteName(n.note)} at beat ${+(n.at / L.unit + 1).toFixed(2)}, ${+(n.len / L.unit).toFixed(2)} beats long` : `${loop.notes.length} note${loop.notes.length === 1 ? "" : "s"}${L.one ? "" : `, room for ${L.room(E, reel)} more on all six reels`}`);
    $("vel").disabled = $("rm").disabled = !n || !!off; if (n) $("vel").value = Math.round(n.vel * 100 / L.velMax);
    if ($("beats")) { if (document.activeElement !== $("beats")) $("beats").value = Math.round(beats); $("beats").disabled = !!off; }
    cv.setAttribute("aria-label", `${L.one ? "The loop" : `Reel ${L.names[reel]}`}: ${$("note").textContent}`);
  }
  /* write the loop back; the note at (at, note) stays the selected one */
  function commit(l, n, key) { mark(key); L.put(E, reel, l); changed(); loop = L.get(E, reel); sel = n ? loop.notes.findIndex((x) => x.at === n.at && x.note === n.note) : -1; draw(); values(); slotsSoon(); }
  const copy = () => ({ len: loop.len, notes: loop.notes.map((n) => ({ ...n })) });
  function change(f, key) { if (sel < 0) return; const l = copy(), n = l.notes[sel]; f(n); n.at = Math.max(0, Math.min(l.len - 1, n.at)); n.note = Math.max(L.lo || 0, Math.min(L.hi || 127, n.note)); n.len = Math.max(1, Math.min(L.one ? 16 : l.len, n.len)); if (l.notes.some((x, i) => i !== sel && x.at === n.at && (L.one || x.note === n.note))) return; commit(l, n, key); }
  function add(at, note) {
    const l = copy(); if (!l.len) l.len = (cfg.lens ? cfg.lens[reel] : 4) * L.unit;
    if (!L.one && L.room(E, reel) < 1) { say("The tape is full: 88 notes on all six reels. Remove one first."); return null; }
    const n = { at: Math.max(0, Math.min(at, l.len - 1)), len: grid(), note: Math.max(L.lo || 0, Math.min(L.hi || 127, note)), vel: Math.round(L.velMax * 0.75) };
    if (L.one) l.notes = l.notes.filter((x) => x.at !== n.at); l.notes.push(n); commit(l, n); if (cfg.onNote) cfg.onNote(E); hear(n.note, n.vel); return n;
  }
  const at = (e) => { const r = cv.getBoundingClientRect(), x = e.clientX - r.left, y = e.clientY - r.top; return { t: Math.max(0, (x - LEFT) / wide), n: low + ROWS - 1 - Math.floor(y / ROW), x }; };
  cv.addEventListener("pointerdown", (e) => {
    if (L.off(E, reel)) return; const p = at(e); let i = loop.notes.findIndex((n) => n.note === p.n && p.t >= n.at && p.t < Math.max(n.at + n.len, n.at + 5 / wide));
    if (i < 0) { const g = grid(), n = add(Math.floor(p.t / g) * g, p.n); if (!n) return; i = sel; } else { sel = i; hear(loop.notes[i].note, loop.notes[i].vel); draw(); }
    const n = loop.notes[i]; if (!n) return; const right = xOf(n.at + n.len); drag = { n: { ...n }, t: p.t, end: right - p.x < 7 && right - xOf(n.at) > 10, key: `d${Date.now()}` }; cv.setPointerCapture(e.pointerId);
  });
  cv.addEventListener("pointermove", (e) => {
    if (!drag) return; const p = at(e), g = grid(), d = Math.round((p.t - drag.t) / g) * g, n = loop.notes[sel]; if (!n) return;
    const to = drag.end ? { at: drag.n.at, note: drag.n.note, len: Math.max(1, drag.n.len + d) } : { at: Math.max(0, drag.n.at + d), note: p.n, len: drag.n.len };
    if (to.at !== n.at || to.note !== n.note || to.len !== n.len) change((x) => Object.assign(x, to), drag.key), runAt = Date.now();
  });
  for (const t of ["pointerup", "pointercancel"]) cv.addEventListener(t, () => { drag = null; runKey = ""; });
  const remove = () => { if (sel < 0) return; const l = copy(); l.notes.splice(sel, 1); commit(l, null); };
  cv.addEventListener("dblclick", remove);
  cv.addEventListener("keydown", (e) => {
    const g = grid(), k = e.key, len = e.shiftKey; let did = true;
    if (e.ctrlKey || e.metaKey || e.altKey) return;
    if (k === "ArrowLeft") change((n) => { if (len) n.len -= g; else n.at -= g; }, "ka"); else if (k === "ArrowRight") change((n) => { if (len) n.len += g; else n.at += g; }, "ka");
    else if (k === "ArrowUp") change((n) => { n.note += len ? 12 : 1; }, "kn"); else if (k === "ArrowDown") change((n) => { n.note -= len ? 12 : 1; }, "kn");
    else if (k === "Delete" || k === "Backspace") remove(); else if (k === "Enter") { const n = loop.notes[sel]; add(n ? n.at + g : 0, n ? n.note : 60); }
    else if (k === "," || k === ".") { const m = loop.notes.length; if (m) { sel = (sel + (k === "." ? 1 : m - 1 + (sel < 0))) % m; hear(loop.notes[sel].note, loop.notes[sel].vel); draw(); } } else did = false;
    if (did) { e.preventDefault(); const n = loop.notes[sel]; if (n && (n.note < low || n.note >= low + ROWS)) { frameNotes(); draw(); } }
  });
  $("vel").addEventListener("input", () => change((n) => { n.vel = Math.max(1, Math.round(+$("vel").value * L.velMax / 100)); }, "kv"));
  $("rm").addEventListener("click", remove);
  $("up").addEventListener("click", () => { low = Math.min(127 - ROWS + 1, low + 12); draw(); }); $("down").addEventListener("click", () => { low = Math.max(0, low - 12); draw(); });
  $("empty").addEventListener("click", () => { if (!loop.notes.length && !loop.len) return; commit({ len: L.one ? loop.len : 0, notes: [] }, null); say(L.one ? "The loop is empty." : `Reel ${L.names[reel]} is empty.`); });
  if ($("beats")) $("beats").addEventListener("change", () => { const b = Math.max(1, Math.min(170, Math.round(+$("beats").value) || 1)), l = copy(); l.len = b * L.unit; l.notes = l.notes.filter((n) => n.at < l.len); commit(l, null); });
  function tabs() { if (!L.names) return; const t = $("reels"); t.textContent = ""; L.names.forEach((n, i) => { const b = btn(n, () => { pickReel(i); sel = -1; frameNotes(); tabs(); draw(); values(); }, { aria: { pressed: i === reel, label: `Reel ${n}` } }); if (cfg.inks) b.style.setProperty("--c", `var(${cfg.inks[i]})`); t.append(b); }); $("empty").textContent = `EMPTY REEL ${L.names[reel]}`; }

  /* .mid in and out */
  let parts = null;
  $("mid-in").addEventListener("change", async () => {
    const f = $("mid-in").files[0]; $("mid-in").value = ""; if (!f) return;
    try { parts = readMidi(new Uint8Array(await f.arrayBuffer())); } catch (e) { say(`${f.name}: ${e.message}`); return; }
    const s = $("mid-part"); s.textContent = ""; parts.forEach((p, i) => s.append(el("option", { value: String(i), textContent: `${p.name} (${p.notes.length} notes)` }))); $("mid-pick").hidden = false; say(`${f.name}: choose a part, then PUT IT HERE.`);
  });
  $("mid-go").addEventListener("click", () => {
    const p = parts && parts[+$("mid-part").value]; if (!p) return; if (L.off(E, reel)) { say(L.off(E, reel)); return; }
    const first = Math.floor(Math.min(...p.notes.map((n) => n.at)) / 4 + 1e-6) * 4, last = Math.max(...p.notes.map((n) => n.at + n.len)) - first;
    if (cfg.bars) { mark(); E.set(cfg.bars, last > 8 ? 2 : last > 4 ? 1 : 0); }
    const len = cfg.bars ? L.get(E, reel).len : Math.min(170, Math.max(1, Math.ceil(last - 0.05))) * L.unit, room = L.one ? 64 : L.room(E, reel) + loop.notes.length, notes = fit(p.notes, L, L.one ? 1 : grid(), len, room);
    if (!notes.length) { say("None of its notes fit here."); return; }
    if (cfg.bars) runKey = "mid", runAt = Date.now(); commit({ len, notes }, null, cfg.bars ? "mid" : ""); if (cfg.onNote) cfg.onNote(E); frameNotes(); all();
    say(`${notes.length} of ${p.notes.length} notes${L.one ? ", the lowest at each 16th" : ""}.${notes.length < p.notes.length ? " The rest didn't fit." : ""}`);
  });
  $("mid-out").addEventListener("click", () => {
    const list = L.names ? L.names.map((n, i) => ({ name: `Reel ${n}`, ...L.get(E, i), off: L.off(E, i) })) : [{ name: "Loop", ...L.get(E, 0) }];
    const ps = list.filter((p) => p.notes.length && !p.off).map((p) => ({ name: p.name, len: p.len / L.unit, notes: p.notes.map((n) => ({ at: n.at / L.unit, len: Math.min(n.len, L.one ? n.len : p.len - n.at) / L.unit, note: n.note, vel: Math.max(1, Math.round(n.vel * 127 / L.velMax)) })) }));
    if (!ps.length) { say("There are no notes yet."); return; }
    download(writeMidi(ps, ex.ed_get(cfg.tempo) + 40, cfg.name), `${cfg.file}-loops-${day()}.mid`); say(L.one ? "Saved: the loop's roots, once round." : "Saved: a track for each reel, once round each. SPEED, wear and the arp aren't in it: RECORD MIDI on the install page records those.");
  });

  /* ---- files, and the FM-1 ---- */
  $("save-all").addEventListener("click", () => { const m = E.backup(); if (!m.length) { say("No slot has a preset yet. SAVE HERE puts this one in a slot."); return; } download(new Uint8Array(m.flat()), `${cfg.file}-presets-${day()}.syx`); say(`Saved: all seven slots, the same file as the install page's backup.${dirty ? " What is open has changes that aren't in a slot." : ""}`); });
  function takeAll(msgs, from) {
    if (!E.load(msgs)) { say(`${from}: the presets in it aren't whole.`); return false; }
    past.length = future.length = 0; cur = -1; dirty = false; keep();
    const i = [...Array(SLOTS).keys()].find((n) => E.used(n)); if (i !== undefined) { E.restore(E.slot(i)); cur = i; } sel = -1; pickReel(0); frameNotes(); all(); return true;
  }
  $("file").addEventListener("change", async () => {
    const f = $("file").files[0]; $("file").value = ""; if (!f) return; const b = new Uint8Array(await f.arrayBuffer()), msgs = messages(b, cfg.hdr), one = readPreset(b, cfg.name, ex.ed_slot_len());
    if (one) { mark(); E.restore(one); cur = -1; dirty = true; sel = -1; pickReel(reel); frameNotes(); all(); say(`${f.name} is open. SAVE HERE puts it in a slot.`); }
    else if (msgs) { if ([...Array(SLOTS).keys()].some((n) => E.used(n)) && !confirm("This file has all seven slots. Open it over the ones here?")) return; if (takeAll(msgs, f.name)) say(`${f.name}: all seven slots are here.`); }
    else say(`${f.name}: not a ${cfg.name} preset or backup.`);
  });
  async function device(work) {
    if (busy) return; busy = true; for (const b of ["get", "send"]) $(b).disabled = true; let d = null;
    try {
      if (!navigator.requestMIDIAccess) throw new Error("This browser has no Web MIDI. Use Chrome or Edge.");
      let midi; say(`Looking for ${cfg.name}...`);
      try { midi = await navigator.requestMIDIAccess({ sysex: true }); } catch (_) { throw new Error("The browser refused MIDI access. Allow it (the icon in the address bar) and try again."); }
      const up = new cfg.Updater(midi, () => {}); d = await up.find((i) => i.text === cfg.id);
      if (!d) throw new Error(up.scan && up.scan.busy && up.scan.busy.length ? "Another app holds the FM-1's MIDI port. Close it (a DAW, another tab) and try again." : `No FM-1 running ${cfg.name} found. Connect it by USB, with USB HOST off, and try again.`);
      await work(d.link);
    } catch (e) { say(e.message); }
    if (d) { d.link.close(); for (const p of [d.link.input, d.link.output]) if (p && p.close) Promise.resolve(p.close()).catch(() => {}); }
    busy = false; for (const b of ["get", "send"]) $(b).disabled = false;
  }
  const H = [0xF0, 0x7D, ...cfg.hdr];
  async function answer(link, cmd, ms = 2000) { const end = Date.now() + ms; while (Date.now() < end) { const m = await link.read(end - Date.now()); if (m && H.every((b, i) => m[i] === b) && m[4] === cmd) return m; } return null; }
  async function read(link) {                             /* the FM-1's backup, as a file's messages; [] when it has none */
    link.drain(); link.send([...H, 1, 0xF7]); const h = await answer(link, 0x10); if (!h) throw new Error("The FM-1 didn't answer. Is it on the newest build?");
    const n = num(h, cfg.hdr), out = [];
    for (let i = 0; i < n; i++) { const m = await answer(link, 0x11); if (!m || num(m, cfg.hdr) !== i) throw new Error(`Reading stopped at part ${i + 1} of ${n}. Try again.`); out.push([...H, 2, ...m.slice(5)]); if (!(i % 10)) say(`Reading: ${Math.round(100 * i / n)}%`); }
    return n ? [...out, [...H, 3, 0xF7]] : [];
  }
  $("get").addEventListener("click", () => device(async (link) => {
    const m = await read(link); if (!m.length) { say("No presets saved on this FM-1 yet."); return; }
    if ((dirty || [...Array(SLOTS).keys()].some((n) => E.used(n))) && !confirm("Take the FM-1's seven presets over the ones here?")) { say("Nothing was changed."); return; }
    if (takeAll(m, "The FM-1")) say("The FM-1's presets are here.");
  }));
  /* SEND: the FM-1's own backup first, into your downloads; then only the seven slots in it are changed, so its FADERS links, MIDI settings and look stay */
  $("send").addEventListener("click", () => {
    if (![...Array(SLOTS).keys()].some((n) => E.used(n))) { say("No slot has a preset yet. SAVE HERE puts this one in a slot."); return; }
    if (!confirm(`${dirty ? "What is open has changes that aren't in a slot: they won't go. " : ""}Replace all seven presets on the FM-1 with the seven slots here? Slots empty here are emptied there. Stop PLAY on the FM-1 first. ${cfg.shares}`)) return;
    device(async (link) => {
      const was = await read(link); if (was.length) download(new Uint8Array(was.flat()), `${cfg.file}-presets-before-${day()}.syx`);
      const T = await Engine.make(module, cfg.hdr); if (was.length && !T.load(was)) throw new Error("The FM-1's own presets couldn't be read whole. Nothing was sent.");
      for (let i = 0; i < SLOTS; i++) { const s = E.slot(i); if ((s || T.used(i)) && !T.put(i, s)) throw new Error("The presets couldn't be put together. Nothing was sent."); }
      const out = T.backup(), n = out.length - 1;
      for (let i = 0; i < n; i++) { let ok = null; for (let t = 0; t < 3 && !ok; t++) { link.send(out[i]); ok = await answer(link, 0x12, 1000); } if (!ok || num(ok, cfg.hdr) !== i) throw new Error(`The FM-1 didn't take part ${i + 1} of ${n}. Nothing was changed there. Try again.`); if (!(i % 10)) say(`Sending: ${Math.round(100 * i / n)}%`); }
      say("Writing..."); link.send(out[n]); const r = await answer(link, 0x13, 4000);
      if (!r) throw new Error("The FM-1 didn't confirm. Open a preset on it to see whether they arrived.");
      say(["Sent. The FM-1 has these seven presets: open one there to hear it." + (was.length ? " What it had before is in your downloads." : ""), "The FM-1 found the presets damaged. Nothing was changed.", "The FM-1's memory refused the write. Try again.", "The FM-1 has no memory to write to."][r[5]] || `The FM-1 answered ${r[5]}.`);
    });
  });

  /* ---- the rest ---- */
  const start = $("start"); start.append(el("option", { value: "", textContent: "Start from..." }), el("option", { value: "init", textContent: "INIT" })); for (let i = 0; i < ex.ed_sounds(); i++) start.append(el("option", { value: String(i), textContent: E.str(ex.ed_sound(i)) }));
  start.addEventListener("change", () => { const v = start.value; start.value = ""; if (!v) return; mark(); if (v === "init") ex.ed_init(); else ex.ed_sound_load(+v); E.frame(2); cur = -1; dirty = true; sel = -1; pickReel(0); frameNotes(); all(); say("SAVE HERE puts it in a slot."); });
  $("play").addEventListener("click", play); $("undo").addEventListener("click", () => back(past, future)); $("redo").addEventListener("click", () => back(future, past));
  addEventListener("keydown", (e) => { const z = e.key.toLowerCase(); if (!(e.ctrlKey || e.metaKey) || (z !== "z" && z !== "y")) return; e.preventDefault(); if (z === "y" || e.shiftKey) back(future, past); else back(past, future); });
  addEventListener("resize", () => draw()); addEventListener("themechange", () => draw()); addEventListener("beforeunload", (e) => { if (dirty) { e.preventDefault(); e.returnValue = ""; } });
  function all() { slots(); tabs(); draw(); cards(); values(); }
  const kept = store.get(); if (kept) try { const m = messages(un64(kept), cfg.hdr); if (m) E.load(m); } catch (_) { /* none, then */ }
  const first = [...Array(SLOTS).keys()].find((n) => E.used(n)); if (first !== undefined) { E.restore(E.slot(first)); cur = first; } else { ex.ed_sound_load(cfg.first); E.frame(2); }
  pickReel(0); frameNotes(); all(); say(first !== undefined ? "The presets you had here are back." : "GET takes the presets from your FM-1. Or start from this one.");
  let tick = 0; const run = () => { if (playing() && !drag) { draw(L.place(E, reel)); if (!(++tick % 12)) values(); } else if (tick) { tick = 0; draw(); values(); } requestAnimationFrame(run); }; run();
  document.documentElement.dataset.ready = "1";
  return E;
}
