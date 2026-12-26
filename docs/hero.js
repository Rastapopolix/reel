/* SPDX-License-Identifier: GPL-3.0-only
 * The project page's deck, turning: app/rings.c's rg_deck drawn cell for cell in the browser, six loops of the guide's
 * lengths (13 to 31 beats, primes: they never line up again while you look). It starts as img/hero.png, which stays where
 * there is no script or the reader wants less motion. A press stops it. (Its first drawing is that picture, but for two cells of 2,984.) */
"use strict";
(function (root) {
const LEN = [339, 302, 264, 226, 188, 151], BEATS = [13, 17, 19, 23, 29, 31], TICKS = 24, BPM = 72, START = 259;   /* (START: hero.png's moment, in ticks) */
const AT = [[0, 115, 190, 265], [13, 112, 211, 310], [26, 137, 248, 359], [39, 174, 309, 444], [12, 183, 354, 525], [25, 208, 391, 574]], NOTE = 72;
const NIGHT = ["#ffd220", "#8bc2ff", "#ff59b4", "#62ff83", "#c595ff", "#41e2d5"], DAY = ["#623c08", "#18308b", "#8b1029", "#105520", "#622883", "#005052"];
const DIM = {night: "#d5ae18", day: "#7b5929"};
const FONT = {A: "0e11111f111111", B: "1e11111e11111e", C: "0e11101010110e", D: "1c12111111121c", E: "1f10101e10101f", F: "1f10101e101010", P: "1e11111e101010", 0: "0e11131519110e", 1: "040c040404040e", 2: "0e11010204081f", 3: "1f02040201110e", 4: "02060a121f0202", 5: "1f101e0101110e", 6: "0608101e11110e", 7: "1f010204080808", 8: "0e11110e11110e", 9: "0e11110f01020c"};
const cells = [];                                       /* every cell of the rings: x, y, its ring, its angle (1024 a turn), how far off its line */
for (let y = -56; y <= 56; y++) for (let x = -56; x <= 56; x++) {
  const ax = Math.abs(x), ay = Math.abs(y), hi = Math.max(ax, ay), lo = Math.min(ax, ay), d = Math.sqrt(hi * hi + lo * lo);
  if (d < 21 || d >= 57) continue;
  const s = 5 - Math.floor((d - 21) / 6), o = Math.abs(d - (54 - 6 * s)), t = o < 0.5 ? 0 : o < 1 ? 1 : o < 1.5 ? 2 : o < 2.6 ? 3 : 4;
  const z = lo / hi; let a = Math.floor((0.97239411 - 0.19194795 * z * z) * z * (256 / 1.5707963) + 0.5);   /* (the firmware's own arctangent) */
  if (t > 3) continue;
  if (ax > ay) a = 256 - a;
  if (y > 0) a = 512 - a;
  if (x < 0) a = (1024 - a) & 1023;
  cells.push([60 + x, 61 + y, s, ((a * LEN[s] + 512) >> 10) % LEN[s], t]);
}
function text(g, x, y, s, k) {
  for (const c of s) { for (let r = 0; r < 7; r++) { const b = parseInt(FONT[c].substr(2 * r, 2), 16); for (let i = 0; i < 5; i++) if (b & (16 >> i)) g.fillRect(x + i * k, y + r * k, k, k); } x += 6 * k; }
}
function draw(g, ticks, day) {
  const ink = day ? DAY : NIGHT, maps = [], at = [], live = [];
  g.clearRect(0, 0, 120, 120);
  for (let s = 0; s < 6; s++) {
    const n = LEN[s], len = BEATS[s] * TICKS, m = maps[s] = new Uint8Array(n);   /* 1 tape, 2 the splice, 3 a note, 4 the one sounding */
    at[s] = Math.floor((Math.floor(ticks) % len) * n / len) % n;
    for (let i = 0; i < n; i++) m[i] = !s || i % 3 === 0 ? 1 : 0;
    m[0] = 2;
    for (const a of AT[s]) {
      const i0 = Math.floor(a * n / len), w = Math.max(1, Math.floor(NOTE * n / len) - 1), on = (at[s] - i0 + n) % n < w;
      for (let i = 0; i < w; i++) m[(i0 + i) % n] = on ? 4 : 3;
      if (on) live[s] = 1;
    }
  }
  for (const [x, y, s, a, t] of cells) {
    if (t > (live[s] ? 3 : s ? 1 : 2)) continue;
    const v = maps[s][(a + at[s]) % LEN[s]];
    if (v === 4 || (v > 1 && t <= (s ? 1 : 2)) || (v && !t)) { g.fillStyle = ink[s]; g.fillRect(x, y, 1, 1); }
  }
  g.globalCompositeOperation = "xor";                   /* the head: dark over a sounding note */
  g.fillStyle = ink[0]; g.fillRect(60, 2, 1, 40);
  g.globalCompositeOperation = "source-over";
  g.fillRect(58, 2, 5, 1); g.fillRect(59, 3, 3, 1);
  g.clearRect(2, 56, 38, 11);
  for (let s = 1; s < 6; s++) { g.fillStyle = ink[s]; text(g, 4 + 6 * s, 58, "ABCDEF"[s], 1); }
  g.fillStyle = ink[0]; g.fillRect(3, 57, 7, 9);
  g.globalCompositeOperation = "destination-out"; text(g, 4, 58, "A", 1); g.globalCompositeOperation = "source-over";
  text(g, 55, 44, "A", 2); text(g, 52, 61, "PAD", 1);
  g.fillStyle = DIM[day ? "day" : "night"]; text(g, 49, 71, String(Math.floor(ticks / 96) % 10000).padStart(4, "0"), 1);
}
root.reelHero = {draw, START};
if (!root.document) return;
const b = document.querySelector(".hero .reels"), img = b.querySelector("img");
if (matchMedia("(prefers-reduced-motion: reduce)").matches) return;
const c = document.createElement("canvas"), g = c.getContext("2d"), k = document.createElement("button");
let on = true, seen = true, last = 0, ticks = START, shown = "";
c.width = c.height = 120; k.type = "button"; k.append(c); k.title = "Stop or start the reels";
c.setAttribute("role", "img"); c.setAttribute("aria-label", img.alt);
const say = () => { k.setAttribute("aria-label", (on ? "Stop" : "Start") + " the reels. " + img.alt); };
function frame(t) {
  if (on && last) ticks += Math.min(t - last, 100) * BPM * TICKS / 60000;
  last = t;
  const day = document.documentElement.classList.contains("day"), now = Math.floor(ticks) + (day ? "d" : "n");
  if (now !== shown) { draw(g, ticks, day); shown = now; }
  if (seen) requestAnimationFrame(frame); else last = 0;
}
k.addEventListener("click", () => { on = !on; say(); });
new IntersectionObserver((e) => { const was = seen; seen = e[e.length - 1].isIntersecting; if (seen && !was) requestAnimationFrame(frame); }).observe(k);
say(); img.replaceWith(k); requestAnimationFrame(frame);
})(globalThis);
