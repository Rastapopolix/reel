// SPDX-License-Identifier: GPL-3.0-only
// An FM-1's own panel plays the simulator, and the page films itself (the same file in Soft Wax's and Reel's sims).
//
// PANEL: an FM-1 on USB running this firmware (any app on Tessera's platform, panel_link.c) mirrors its panel here.
// The page finds its port by name (every platform app keeps "FM-1" in it) and asks with PANEL, editor SysEx 75
// (F0 7D 46 4C 4B k F7), every second: k 1 listens, k 3 also asks for SIM CONTROL (the FM-1 stops and plays only
// this page; FX + GLO held 1 s on the FM-1 takes it back). While it answers (F0 7D 46 4C 4B 01 F7), the FM-1 sends
// on channel 16 its buttons (CC 80..93 by printed label), keys (notes 0..26), knobs (CC 20..26, relative, sign bit)
// and MASTER (CC 27), which press, turn and set this panel. Its other messages are left out, so a key plays once.
//
// RECORD: the screen, enlarged pixel for pixel (SCREEN), or the whole FM-1 as drawn here, its lights, keys going down,
// knobs turning and the screen in place (WHOLE FM-1: paintPanel, the drawing's own colours each frame), and this
// page's sound, as one video file (WebM), and beside it a take
// (.take.gz): the whole device as it was when RECORD was pressed (the wasm's memory) and every input since, from the
// FM-1, this page and MIDI IN, at the frame it arrived. tools/replay.mjs plays a take again through the same wasm, so
// a performance renders again exactly, at any size and frame rate, from a file of a few MB.
const RE_FM1_PORT = /(^|[^a-z0-9])fm-?1($|[^a-z0-9])|tessera|melodee/i;
const PANEL = 75;

export function fm1Panel(api) {
  const { store, btnBy, keyBy, syncButtons, syncKeys, knobs, turn, setMaster, drawKnob, ringKnob, canvas, name } = api;
  const box = document.getElementById("fm1on"), only = document.getElementById("fm1only");
  const state = document.getElementById("fm1state");
  let wanted = false, access = null, timer = 0, port = null, asked = 0;
  const say = (t) => { state.hidden = !t; state.textContent = t; };
  // The one input that answered PANEL plays the panel (Windows can list an FM-1 twice under one id: the object itself)
  const is = (input) => !!port && input === port;
  const mirrors = (input) => !!port && (input === port || input.id === port.id);
  const ports = (m) => [...m.values()].filter((p) => p.state !== "disconnected" && RE_FM1_PORT.test(p.name || ""));
  function release() {                                            // the FM-1's held buttons and keys let go
    let b = 0, k = 0;
    for (const id of [...btnBy.keys()]) if (id[0] === "m") b = btnBy.delete(id);
    for (const id of [...keyBy.keys()]) if (id[0] === "m") k = keyBy.delete(id);
    if (b) syncButtons(); if (k) syncKeys();
  }
  function message(input, d) {
    if (d[0] === 0xF0) {                                          // PANEL's answer: F0 7D 46 4C 4B on F7
      if (d.length >= 7 && d[1] === 0x7D && d[2] === 0x46 && d[3] === 0x4C && d[4] === PANEL && d[5] === 1) {
        if (!port) { release(); port = input; }
        if (input !== port) return;                               // (a second copy of the same FM-1, or another one)
        asked = 0;
        say(only.checked ? "FM-1 connected: it plays only this page" : "FM-1 connected");
      }
      return;
    }
    if (!is(input) || d.length < 3) return;
    const st = d[0], a = d[1], v = d[2];
    if (st === 0xBF && a >= 80 && a < 94) {
      if (v) btnBy.set("m" + (a - 80), a - 80); else btnBy.delete("m" + (a - 80));
      syncButtons();
    } else if ((st === 0x9F || st === 0x8F) && a < 27) {
      if (st === 0x9F && v) keyBy.set("m" + a, a); else keyBy.delete("m" + a);
      syncKeys();
    } else if (st === 0xBF && a === 27) {
      const m = knobs.find((x) => x.role === "master");
      setMaster(Math.round(v * 1023 / 127));
      drawKnob(m);
      ringKnob(m);
    } else if (st === 0xBF && a >= 20 && a < 27) {
      turn(knobs.find((x) => x.role === a - 20), v < 64 ? v : 64 - v);
    }
  }
  const hello = (k) => [0xF0, 0x7D, 0x46, 0x4C, PANEL, k, 0xF7];
  function tick() {                                               // every second: ask each FM-1 port
    if (!access) return;
    const outs = ports(access.outputs);
    if (port && (port.state === "disconnected" || ++asked > 3)) { port = null; release(); }
    if (!port) say(outs.length && asked > 3 ? "No answer: the FM-1 needs a build with PANEL" : "");
    if (!port && outs.length) asked++;
    for (const o of outs) try { o.send(hello(only.checked ? 3 : 1)); } catch {}
  }
  function bind() {
    for (const input of ports(access.inputs))                     // (only these: another app may hold the rest)
      if (!input.fm1Bound) { input.fm1Bound = true; input.addEventListener("midimessage", (e) => { if (access) message(input, e.data); }); }
  }
  async function on() {
    if (!navigator.requestMIDIAccess || !api.node() || access || !wanted) return;
    try {
      const a = await navigator.requestMIDIAccess({ sysex: true });
      if (!wanted || access) return;
      access = a;
      a.addEventListener("statechange", bind);
      bind();
      asked = 0;
      tick();
      timer = setInterval(tick, 1000);
    } catch {                                                     // no permission: the box stays as it is, unticked
      wanted = false;
      box.checked = false;
    }
  }
  function off() {
    clearInterval(timer);
    if (access) for (const o of ports(access.outputs)) try { o.send(hello(0)); } catch {}
    access = null;
    port = null;
    release();
    say("");
  }
  box.addEventListener("change", () => {
    wanted = box.checked;
    try { localStorage.setItem(store, wanted ? "1" : "0"); } catch {}
    if (wanted) on(); else off();
  });
  only.addEventListener("change", () => { if (access) tick(); });
  window.addEventListener("pagehide", () => { if (access) off(); });
  document.getElementById("fm1panel").hidden = !navigator.requestMIDIAccess;
  (async () => {                                                  // ticked: as last chosen; never chosen: on if allowed
    let saved = null;
    try { saved = localStorage.getItem(store); } catch {}
    if (saved === null) {
      try { saved = (await navigator.permissions.query({ name: "midi", sysex: true })).state === "granted" ? "1" : "0"; }
      catch { saved = "0"; }
    }
    wanted = saved === "1";
    box.checked = wanted;
  })();

  // ---------------------------------------------------------------- RECORD: the screen and the sound, as one file
  const rec = document.getElementById("rec"), recState = document.getElementById("recstate");
  const panelSvg = document.getElementById("panel");
  // the panel's drawing (rect, circle, line, text, g with a rotate) into a 2D context, each element in the colours the
  // page shows it in now (getComputedStyle: the lights, a breath half way, a key held), then the screen in its place
  function paintNode(cx, n) {
    const tag = n.tagName, st = getComputedStyle(n), a = (k) => parseFloat(n.getAttribute(k) || "0");
    if (st.display === "none" || st.visibility === "hidden") return;
    if (tag === "g") {
      cx.save();
      const t = /rotate\(([-\d.]+)\s+([-\d.]+)\s+([-\d.]+)\)/.exec(n.getAttribute("transform") || "");
      if (t) { cx.translate(+t[2], +t[3]); cx.rotate(+t[1] * Math.PI / 180); cx.translate(-t[2], -t[3]); }
      for (const c of n.children) paintNode(cx, c);
      cx.restore();
      return;
    }
    const fill = st.fill, stroke = st.stroke, sw = parseFloat(st.strokeWidth) || 0;
    const paint = (c) => c && c !== "none" && c !== "transparent" && !/rgba\([^)]*,\s*0\)$/.test(c);
    cx.save();
    const sh = /drop-shadow\((rgba?\([^)]*\))\s+[-\d.]+px\s+[-\d.]+px\s+([\d.]+)px\)/.exec(st.filter || "")
            || /drop-shadow\([-\d.]+px\s+[-\d.]+px\s+([\d.]+)px\s+(rgba?\([^)]*\))\)/.exec(st.filter || "");
    if (sh) { const col = sh[1].startsWith("rgb") ? sh[1] : sh[2], blur = sh[1].startsWith("rgb") ? sh[2] : sh[1]; cx.shadowColor = col; cx.shadowBlur = +blur * 2; }
    if (tag === "text") {
      cx.font = `${st.fontWeight} ${st.fontSize} ${st.fontFamily}`;
      if ("letterSpacing" in cx) cx.letterSpacing = st.letterSpacing === "normal" ? "0px" : st.letterSpacing;
      cx.textAlign = n.getAttribute("text-anchor") === "middle" ? "center" : "left";
      cx.textBaseline = "alphabetic";
      if (paint(fill)) { cx.fillStyle = fill; cx.fillText(n.textContent, a("x"), a("y")); }
      cx.restore();
      return;
    }
    cx.beginPath();
    if (tag === "rect") cx.roundRect(a("x"), a("y"), a("width"), a("height"), a("rx"));
    else if (tag === "circle") cx.arc(a("cx"), a("cy"), a("r"), 0, 2 * Math.PI);
    else if (tag === "line") { cx.moveTo(a("x1"), a("y1")); cx.lineTo(a("x2"), a("y2")); cx.lineCap = st.strokeLinecap || "butt"; }
    if (tag !== "line" && paint(fill)) { cx.fillStyle = fill; cx.fill(); }
    if (paint(stroke) && sw) { cx.shadowBlur = 0; cx.strokeStyle = stroke; cx.lineWidth = sw; cx.stroke(); }
    cx.restore();
  }
  function paintPanel(cx, w, h) {
    const vb = panelSvg.viewBox.baseVal, k = w / vb.width;
    cx.fillStyle = getComputedStyle(document.body).backgroundColor || "#000";
    cx.fillRect(0, 0, w, h);
    cx.save();
    cx.scale(k, k);
    for (const c of panelSvg.children) paintNode(cx, c);
    cx.restore();
    const pc = (v) => parseFloat(v) / 100;                         // the screen: where the page puts it (% of the drawing)
    cx.imageSmoothingEnabled = false;
    cx.drawImage(canvas, pc(canvas.style.left) * w, pc(canvas.style.top) * h, pc(canvas.style.width) * w, pc(canvas.style.height) * h);
  }
  let recorder = null, film = null, raf = 0;
  function stamp() {
    const d = new Date(), p = (n) => String(n).padStart(2, "0");
    return `${d.getFullYear()}${p(d.getMonth() + 1)}${p(d.getDate())}-${p(d.getHours())}${p(d.getMinutes())}${p(d.getSeconds())}`;
  }
  function save(blob, file) {
    const a = document.createElement("a");
    a.href = URL.createObjectURL(blob);
    a.download = file;
    a.click();
    setTimeout(() => URL.revokeObjectURL(a.href), 10000);
  }
  let pending = null;                                             // the take's name while the worklet sends it
  async function saveTake(m) {                                    // (the worklet's "take")
    if (!pending) return;
    const t = pending;
    pending = null;
    // gzip( "FM1TAKE1", u32 header length, the header (JSON), u32 wasm length, the wasm, the wasm's memory ): a take
    // plays again on its own, whatever the site serves later (tools/replay.mjs)
    const wasm = api.wasm(), u32 = (n) => new Uint8Array(new Uint32Array([n]).buffer);
    const head = new TextEncoder().encode(JSON.stringify({ format: "fm1-take/1", firmware: name, started: t,
      wasm_sha256: api.wasmSha(), sample_rate: 44100, frames: m.frames, hold_ms: m.holdMs, hold: m.hold, queue: m.queue,
      fm1: !!port, note: "events: [frames from the start, type, value], applied before the 128-frame block at that count",
      events: m.events }));
    const parts = [new TextEncoder().encode("FM1TAKE1"), u32(head.length), head, u32(wasm.byteLength), new Uint8Array(wasm), m.memory];
    const gz = new Blob(parts).stream().pipeThrough(new CompressionStream("gzip"));
    save(await new Response(gz).blob(), `${name}-${t}.take.gz`);
  }
  function start() {
    const audio = api.audio();
    if (!audio || !window.MediaRecorder) { recState.textContent = "This browser can't record the page."; return; }
    const whole = document.querySelector('input[name="recwhat"][value="panel"]')?.checked && !!panelSvg;
    film = document.createElement("canvas");
    const fx = film.getContext("2d");
    let draw;
    if (whole) {                                                  // the whole FM-1: 1920 wide, the drawing's proportions
      const vb = panelSvg.viewBox.baseVal;
      film.width = 1920; film.height = Math.round(1920 * vb.height / vb.width / 2) * 2;
      draw = () => { paintPanel(fx, film.width, film.height); raf = requestAnimationFrame(draw); };
    } else {
      const scale = 4, size = 240 * scale;                        // the screen at 4x: each pixel 4 x 4, no smoothing
      film.width = film.height = size;
      fx.imageSmoothingEnabled = false;
      draw = () => { fx.drawImage(canvas, 0, 0, size, size); raf = requestAnimationFrame(draw); };
    }
    draw();
    const stream = new MediaStream([...film.captureStream(60).getVideoTracks(), ...audio.stream.getAudioTracks()]);
    const type = ["video/webm;codecs=vp9,opus", "video/webm;codecs=vp8,opus", "video/webm"].find((t) => MediaRecorder.isTypeSupported(t));
    const parts = [];
    recorder = new MediaRecorder(stream, { mimeType: type, videoBitsPerSecond: 12e6, audioBitsPerSecond: 256e3 });
    recorder.ondataavailable = (e) => { if (e.data.size) parts.push(e.data); };
    const t = stamp();
    api.send({ type: "take_start" });
    recorder.onstop = () => {
      cancelAnimationFrame(raf);
      save(new Blob(parts, { type: "video/webm" }), `${name}-${t}.webm`);
      recorder = null;
      rec.textContent = "RECORD";
      recState.textContent = "Saved to your downloads: the video, and the take (.take.gz) to render it again.";
    };
    pending = t;
    recorder.start(1000);
    rec.textContent = "STOP";
    recState.textContent = whole ? "Recording the whole FM-1 and the sound..." : "Recording the screen and the sound...";
  }
  function stop() { api.send({ type: "take_stop" }); recorder.stop(); }
  rec.addEventListener("click", () => { if (recorder) stop(); else start(); });

  return { on, mirrors, take: saveTake };                         // on: after switching on; mirrors: for MIDI IN; take: the worklet's
}
