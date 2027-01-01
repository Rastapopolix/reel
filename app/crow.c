/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Theo Dainis */
/* crow: with USB HOST on, Reel drives a monome crow, a eurorack module that takes Lua over its USB serial port, and
 * Just Friends on crow's ii bus. Trimmed from Tessera's crow.c; the USB side is its usb_host.c (UH_CDC). The protocol is
 * crow's own (monome/crow, GPL-3.0): short Lua lines, whole ones to a USB packet. No crow code is used here.
 *
 * GLO > CROW: each of the four outputs OFF, or
 *   SWAY   SWAY's wave, -5 .. 5 V at a DEPTH of 100 %
 *   CLOCK, BEAT   a 10 ms pulse of 5 V each 16th, each beat, while PLAY runs     START   one as PLAY starts
 *   PITCH  a reel's latest note, 1 V an octave, C3 (MIDI 48) at 0 V, as it is heard (SPEED, a worn tape's waver)
 *   GATE   5 V while a note of the reel sounds      TRIG   a pulse at each of its notes
 *   ROUND  a pulse as the reel comes round to its start
 * PITCH .. ROUND: of the reel at the top, or of one, A .. F.
 * GLO > JF, W/: the reels' notes on Just Friends' six voices (its synth mode) and on W/ synth's four. REELS on JF: a
 * voice a reel, A the first, F the sixth, so of two notes at once the last. TOP or one reel (and REELS on W/): each
 * note a voice of its own, so chords are whole: a voice at rest, the one let go longest ago; none: the one that ends
 * soonest. HELD: a note's end is its voice at level 0 (JF's SUSTAIN; W/ gated); PLUCK: none sent (W/'s AR mode).
 * GLO > CROW IN: crow streams each input in use 50 times a second; 0 .. 5 V as 0 .. 127 to what it moves (app.c).
 * W/ and the inputs as Soft Wax's sw_crow.c has them.
 *
 * Nothing goes to crow while all of these are OFF. The first one set (or crow plugged in with one set) sends
 * crow.reset() first, which stops crow's own script.
 * Contexts: cw_note, cw_round, cw_hush, cw_clock and cw_block in the audio block; TIMER5 (usb_host.c) takes the lines
 * (crow_take) and hands crow's text in (crow_in). The queue has one writer and one reader */
#define CR_Q 512u                                       /* the text queue, bytes (a power of two) */
#define CW_EV 40u                                       /* JF's and W/'s calls waiting: every voice let go and played, twice */
#define CW_MODS 2u                                      /* 0 Just Friends, 1 W/ (K_WS .. after K_JF .., in the same order) */
_Static_assert(K_WS == K_JF + 4 && K_WS_HOLD == K_JF_HOLD + 4, "W/'s settings as JF's");
#define CW_BURST 12u                                    /* JF's calls at once, then one each CW_RATE blocks (crow drops */
#define CW_RATE 2u                                      /* ii messages past 16 waiting) */
#define CW_REST 414u                                    /* blocks JF has to itself after mode(1), 0.3 s: it rings its voices, and crow gives a call up after two tries */
#define CW_EVERY 24u                                    /* blocks between two values of SWAY (~17 ms) */
static char cr_q[CR_Q] SW_POOL;
static volatile uint32_t cr_qw, cr_qr;
typedef struct { int16_t mv, lv; uint8_t m, v; } cw_ev_t;  /* ii.jf (or .wsyn) .play_voice(v, mv, lv), mV */
typedef struct { uint32_t left, at; int16_t mv; uint8_t on, reel; } cw_vo_t;   /* a voice: the blocks its note still sounds, when it was let go or struck */
static struct {
    cw_ev_t ev[CW_EV];
    uint8_t nev, live, used, tb, go, step;              /* live: reset sent, crow is ours. go: PLAY was on */
    uint8_t mode[CW_MODS], src[CW_MODS];                /* each module's synth mode as sent (0 off; W/: 1 gated, 2 AR), what it played */
    cw_vo_t vo[CW_MODS][6];
    uint8_t in_was[2], in_v[2], in_seq[2];              /* the inputs: streaming, the last value passed on (+ 1), the count seen */
    uint8_t held[RL_REELS], heard[RL_REELS];            /* each reel: a note sounds; one was heard (its PITCH is known) */
    int16_t mv[RL_REELS];                               /* its latest pitch */
    uint32_t left[RL_REELS];                            /* the blocks it still sounds */
    uint32_t drum;                                      /* the drums hit this block (DR_*, bits) */
    uint32_t trig, round;                               /* the reels with a note, come round, this block (bits) */
    uint8_t was[4], known[4], owed[4];                  /* the outputs: the setting crow has; volts sent; a pulse owed */
    int16_t sent[4];
    uint16_t blk, at[4], rest;                          /* rest: blocks until JF takes calls */
    uint32_t clk;                                       /* blocks, for the voices */
} cw SW_POOL;
static struct {                                         /* crow's text, read by TIMER5 */
    char ln[48]; uint8_t n;
    volatile int16_t mv[2]; volatile uint8_t seq[2];    /* each input's last value, mV, and how many came */
} ci SW_POOL;

/* ---- the text queue ---- */
static int crow_wants(void) { return cr_qw != cr_qr; }
static uint32_t cr_room(void) { return CR_Q - (cr_qw - cr_qr); }
static void cr_line(char *b, char *e)                   /* b .. e and a newline into the queue (the caller checked room) */
{
    uint32_t n, i;
    *e++ = '\n';
    n = (uint32_t)(e - b);
    if (cr_room() < n) return;                          /* (never) */
    for (i = 0; i < n; i++) cr_q[(cr_qw + i) % CR_Q] = b[i];
    RING_PUBLISH();
    cr_qw += n; mon_line(mon_out, b, n - 1u);
}
static uint32_t crow_take(uint8_t *b, uint32_t max)     /* TIMER5: as many whole lines as fit in max bytes */
{
    uint32_t n = 0, r = cr_qr, w = cr_qw, i, k;
    RING_PUBLISH();
    while (r != w) {
        for (k = 0; r + k != w && cr_q[(r + k) % CR_Q] != '\n'; k++) {}
        if (r + k == w) break;
        k++;
        if (n + k > max) { if (n) break; k = max; }     /* (a line longer than a packet: in pieces) */
        for (i = 0; i < k; i++) b[n + i] = (uint8_t)cr_q[(r + i) % CR_Q];
        n += k; r += k;
    }
    RING_PUBLISH();
    cr_qr = r;
    return n;
}
static int32_t ci_num(const char *p)                    /* "-0.12345678", "3", "1e-05" as mV */
{
    int32_t s = 1, v = 0, f = 0, k = 1000;
    if (*p == '-') { s = -1; p++; }
    while (*p >= '0' && *p <= '9') { if (v < 100) v = v * 10 + (*p - '0'); p++; }
    if (*p == '.') for (p++; *p >= '0' && *p <= '9'; p++) if (k > 1) { k /= 10; f += (*p - '0') * k; }
    if (*p == 'e' && p[1] == '-') return 0;             /* (tiny) */
    return s * (v * 1000 + f);
}
static void ci_line(const char *l)                      /* "^^stream(1,2.5)" */
{
    static const char W[] = "^^stream(";
    uint32_t i, ch;
    int32_t v;
    for (i = 0; W[i]; i++) if (l[i] != W[i]) return;
    ch = (uint32_t)(l[i] - '1');
    if (ch > 1u || l[i + 1u] != ',') return;
    v = ci_num(l + i + 2u);
    ci.mv[ch] = (int16_t)(v < -10000 ? -10000 : v > 10000 ? 10000 : v);
    RING_PUBLISH();
    ci.seq[ch]++;
}
static void crow_in(const uint8_t *b, uint32_t n)       /* TIMER5: crow's text as it comes (its lines end "\n\r") */
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        char c = (char)b[i];
        if (c == '\n' || c == '\r') {
            if (ci.n && ci.n < sizeof ci.ln) { ci.ln[ci.n] = 0; mon_line(mon_in, ci.ln, ci.n); ci_line(ci.ln); }
            ci.n = 0;
        } else if (ci.n < sizeof ci.ln) ci.ln[ci.n++] = c;   /* (full: too long, not one of ours) */
    }
}

static char *cr_s(char *d, const char *s) { while (*s) *d++ = *s++; return d; }
static char *cr_volts(char *d, int32_t mv)              /* mV as volts: "-1.25", "5", "0.083" */
{
    uint32_t v, f, p;
    if (mv < 0) { *d++ = '-'; mv = -mv; }
    v = (uint32_t)mv / 1000u; f = (uint32_t)mv % 1000u;
    if (v > 9u) *d++ = (char)('0' + v / 10u % 10u);
    *d++ = (char)('0' + v % 10u);
    if (f) { *d++ = '.'; for (p = 100u; f; p /= 10u) { *d++ = (char)('0' + f / p); f %= p; } }
    return d;
}
static char *cr_out(char *d, uint32_t o) { d = cr_s(d, "output["); *d++ = (char)('1' + o); *d++ = ']'; return d; }

/* ---- Just Friends, W/ ---- */
static const char *const CW_II[CW_MODS] = {"ii.jf.play_voice(", "ii.wsyn.play_voice("};
static void cw_ev(uint32_t m, uint32_t v, int32_t mv, int32_t lv)   /* (full: a note dropped; a note's end takes a waiting note's place) */
{
    uint32_t i = cw.nev;
    if (i >= CW_EV) {
        if (lv) return;
        for (i = CW_EV; i-- && !cw.ev[i].lv; ) {}
        if (i >= CW_EV) return;                         /* (all of them ends: never, two a voice at most) */
        if (cw.ev[i].m != m || cw.ev[i].v != v) cw.vo[cw.ev[i].m][cw.ev[i].v - 1u].on = 0;
        for (; i + 1u < CW_EV; i++) cw.ev[i] = cw.ev[i + 1u];   /* (in order) */
        cw.nev = (uint8_t)i;
    }
    cw.ev[i].m = (uint8_t)m; cw.ev[i].v = (uint8_t)v; cw.ev[i].mv = (int16_t)mv; cw.ev[i].lv = (int16_t)lv;
    cw.nev++;
}
static int cw_late(uint32_t m, uint32_t v)              /* JF resting: voice v's note still waits for it. Out of the queue; 1 there was one */
{
    uint32_t i, j;
    if (m || !cw.rest) return 0;
    for (i = j = 0; i < cw.nev; i++) if (cw.ev[i].m || cw.ev[i].v != v + 1u) cw.ev[j++] = cw.ev[i];
    i -= j; cw.nev = (uint8_t)j;
    return i != 0;
}
static void cw_let(uint32_t m, uint32_t v)              /* module m's voice v let go */
{
    cw_vo_t *o = &cw.vo[m][v];
    if (!o->on) return;
    o->on = 0; o->at = cw.clk;
    if (cw_late(m, v)) return;                          /* (JF never heard of it) */
    if (cw.mode[m] && !sw_kv[K_JF_HOLD + 4u * m]) cw_ev(m, v + 1u, o->mv, 0);
}
static int32_t cw_tr(uint32_t m, int32_t mv) { return mv + ((int32_t)sw_kv[K_JF_TR + 4u * m] - 24) * 1000 / 12; }
static void cw_voice(uint32_t m, uint32_t reel, int32_t mv, float vel, uint32_t blocks)   /* a reel's note on module m, if it plays that reel */
{
    const uint32_t src = sw_kv[K_JF + 4u * m], nv = m ? 4u : 6u;
    uint32_t v, at = nv;
    int32_t lv = (int32_t)(500.0f * (vel > 1.0f ? 1.0f : vel) * (float)sw_kv[K_JF_LEV + 4u * m] * 0.05f) * 10;   /* (to 10 mV; 5 V the most) */
    cw_vo_t *o;
    if (!cw.mode[m] || lv <= 0 || !src || (src == CV_TOP && reel != knob[K_RL_RING] % RL_REELS) || (src >= CV_A && reel != src - CV_A)) return;
    if (src == CV_REELS && !m) at = reel;               /* (JF: a voice a reel) */
    else {
        for (v = 0; v < nv; v++) if (!cw.vo[m][v].on && (at == nv || (int32_t)(cw.vo[m][v].at - cw.vo[m][at].at) < 0)) at = v;
        if (at == nv) for (at = 0, v = 1; v < nv; v++) if (cw.vo[m][v].left < cw.vo[m][at].left) at = v;
    }
    o = &cw.vo[m][at];
    o->mv = (int16_t)cw_tr(m, mv); o->left = blocks; o->on = 1; o->reel = (uint8_t)reel; o->at = cw.clk;
    (void)cw_late(m, at);
    cw_ev(m, at + 1u, o->mv, lv);
}
static void cw_mods(void)                               /* each block: the modes, then the calls due */
{
    char b[72], *d = b;
    uint32_t i, j, m, v;
    for (m = 0; m < CW_MODS; m++) {
        const uint32_t src = sw_kv[K_JF + 4u * m], want = !src ? 0u : m && sw_kv[K_WS_HOLD] ? 2u : 1u;
        if (src != cw.src[m] && cw.src[m] && src) for (v = 0; v < 6u; v++) cw_let(m, v);   /* (other reels: what it holds let go) */
        cw.src[m] = (uint8_t)src;
        if (want == cw.mode[m]) continue;
        if (cr_room() < 128u) return;
        for (i = j = 0; i < cw.nev; i++) if (cw.ev[i].m != m) cw.ev[j++] = cw.ev[i];
        cw.nev = (uint8_t)j;
        if (!m) cw.rest = want ? CW_REST : 0u;
        if (!m) cr_line(b, cr_s(b, want ? "ii.pullup(true) ii.jf.mode(1)" : "ii.jf.play_voice(0,0,0) ii.jf.mode(0)"));
        else {
            if (cw.mode[m]) {                           /* (no call lets all of W/'s go at once) */
                cr_line(b, cr_s(b, "ii.wsyn.play_voice(1,0,0) ii.wsyn.play_voice(2,0,0)"));
                cr_line(b, cr_s(b, "ii.wsyn.play_voice(3,0,0) ii.wsyn.play_voice(4,0,0)"));
            }
            if (want) cr_line(b, cr_s(b, want == 2u ? "ii.pullup(true) ii.wsyn.ar_mode(1)" : "ii.pullup(true) ii.wsyn.ar_mode(0)"));
        }
        for (v = 0; v < 6u; v++) cw.vo[m][v].on = 0;
        cw.mode[m] = (uint8_t)want;
    }
    if (cw.rest) cw.rest--;
    if (++cw.tb >= CW_RATE) { cw.tb = 0; cw.used -= cw.used > 0; }
    for (i = j = 0; i < cw.nev; i++) {                  /* the calls due, as the rate lets them, whole lines of a packet at most */
        char c[48], *e = c;
        uint32_t n;
        if (cw.used >= CW_BURST || cr_room() < 128u || (!cw.ev[i].m && cw.rest)) { cw.ev[j++] = cw.ev[i]; continue; }
        e = cr_s(e, CW_II[cw.ev[i].m]); *e++ = (char)('0' + cw.ev[i].v); *e++ = ',';
        e = cr_volts(e, cw.ev[i].mv); *e++ = ',';
        e = cr_volts(e, cw.ev[i].lv); *e++ = ')';
        n = (uint32_t)(e - c);
        if (d != b && (uint32_t)(d - b) + 1u + n > 63u) { cr_line(b, d); d = b; }
        if (d != b) *d++ = ' ';
        memcpy(d, c, n); d += n;
        cw.used++;
    }
    cw.nev = (uint8_t)j;
    if (d != b) cr_line(b, d);
}

/* ---- the inputs ---- */
static void cw_ins(void)
{
    char b[48], *d;
    uint32_t i;
    for (i = 0; i < 2u; i++) {
        const uint32_t on = sw_kv[K_CI_1 + i] != 0;
        if (on != cw.in_was[i]) {
            if (cr_room() < 64u) return;
            d = cr_s(b, "input["); *d++ = (char)('1' + i);
            cr_line(b, cr_s(d, on ? "].mode('stream',0.02)" : "].mode('none')"));
            cw.in_was[i] = (uint8_t)on; cw.in_v[i] = 0; cw.in_seq[i] = ci.seq[i];
        }
        if (on && ci.seq[i] != cw.in_seq[i]) {          /* (only what crow sent: not 0 V before it) */
            int32_t mv = ci.mv[i], v = mv <= 0 ? 0 : mv >= 5000 ? 127 : (mv * 127 + 2500) / 5000;
            cw.in_seq[i] = ci.seq[i];
            if ((uint32_t)v + 1u != cw.in_v[i]) { cw.in_v[i] = (uint8_t)(v + 1); sw_cv_in[i] = (uint8_t)(v + 1); }
        }
    }
}

/* ---- the outputs ---- */
static uint32_t cw_kind(uint32_t s) { return s >= CO_DRUM1 ? (uint32_t)CO_DRUM : s < CO_REEL ? s : CO_REEL + (s - CO_REEL) / 7u; }
static uint32_t cw_reel(uint32_t s) { uint32_t r = (s - CO_REEL) % 7u; return r ? r - 1u : knob[K_RL_RING] % RL_REELS; }
static void cw_out(uint32_t o)
{
    char b[64], *d = b;
    uint32_t s = sw_kv[K_CR_1 + o], kind = cw_kind(s), r = s >= CO_REEL && s < CO_DRUM1 ? cw_reel(s) : 0u;
    int32_t mv = 0;
    int pulse = kind == CO_CLOCK || kind == CO_BEAT || kind == CO_START || kind == CO_TRIG || kind == CO_ROUND || kind == CO_DRUM;
    if (kind == CO_TRIG && (cw.trig >> r & 1u)) cw.owed[o] = 1;
    if (kind == CO_DRUM && (cw.drum >> (s - CO_DRUM1) & 1u)) cw.owed[o] = 1;
    if (kind == CO_ROUND && (cw.round >> r & 1u)) cw.owed[o] = 1;
    if (kind == CO_START && cw.go == 2u) cw.owed[o] = 1;
    if ((kind == CO_CLOCK && cw.step) || (kind == CO_BEAT && cw.step == 2u)) cw.owed[o] = 1;
    if (cr_room() < 128u) return;                       /* (crow behind: what is owed goes next block) */
    if (s != cw.was[o]) {                               /* another setting: its slew, 0 V to start from */
        cr_line(b, cr_s(cr_out(cr_s(cr_out(b, o), kind == CO_SWAY ? ".slew=0.02 " : ".slew=0 "), o), ".volts=0"));
        cw.was[o] = (uint8_t)s; cw.known[o] = 0; cw.sent[o] = 0;
        if (!cw_kind(s)) cw.owed[o] = 0;
    }
    if (s == CO_OFF) return;
    if (pulse) {
        if (cw.owed[o]) { cw.owed[o] = 0; cr_line(b, cr_s(cr_out(b, o), "(pulse(0.01,5))")); }
        return;
    }
    if (kind == CO_SWAY) {
        if (cw.known[o] && (uint16_t)(cw.blk - cw.at[o]) < CW_EVERY) return;
        mv = (int32_t)(5000.0f * E.reels->sway.depth * fm_sinf(6.2831853f * E.reels->sway.ph));
        mv = mv > 5000 ? 5000 : mv < -5000 ? -5000 : mv;   /* (fm_sinf's peak: a hair over 1) */
    } else if (kind == CO_PITCH) {
        if (!cw.heard[r]) return;                       /* (no note yet: the volts left as they are) */
        mv = cw.mv[r];
    } else mv = cw.held[r] ? 5000 : 0;
    if (cw.known[o] && mv == cw.sent[o]) return;
    d = cr_volts(cr_s(cr_out(b, o), ".volts="), mv);
    cr_line(b, d);
    cw.known[o] = 1; cw.sent[o] = (int16_t)mv; cw.at[o] = cw.blk;
}

/* ---- from the audio block ---- */
static void cw_note(uint32_t reel, float note, float vel, uint32_t blocks)   /* reel's note, as heard, for that long */
{
    float mv = (note - 48.0f) * (1000.0f / 12.0f);
    uint32_t m;
    reel %= RL_REELS;
    cw.mv[reel] = (int16_t)(mv + (mv < 0.0f ? -0.5f : 0.5f));
    cw.left[reel] = blocks; cw.held[reel] = cw.heard[reel] = 1;
    cw.trig |= 1u << reel;
    for (m = 0; m < CW_MODS; m++) cw_voice(m, reel, cw.mv[reel], vel, blocks);
}
static void cw_hush(uint32_t reels)                     /* a mute: those reels' notes over */
{
    uint32_t i, m;
    for (i = 0; i < RL_REELS; i++) if (reels >> i & 1u) cw.held[i] = 0;
    for (m = 0; m < CW_MODS; m++) for (i = 0; i < 6u; i++) if (reels >> cw.vo[m][i].reel & 1u) cw_let(m, i);
}
static void cw_drum(uint32_t reel, uint32_t k)          /* a hit of reel's kit: its trigger, a short gate. (No pitch, and nothing for JF or W/) */
{
    cw.drum |= 1u << k; cw.trig |= 1u << reel;
    cw.left[reel] = 28u; cw.held[reel] = 1;             /* (20 ms) */
}
static void cw_round(uint32_t reel) { cw.round |= 1u << reel; }
static void cw_clock(uint32_t step) { cw.step = step & 3u ? 1u : 2u; }   /* a 16th begins, PLAY on: 2 on a beat */
static void cw_block(void)                              /* each block, after the reels */
{
    uint32_t i, m, any = sw_kv[K_JF] | sw_kv[K_WS] | sw_kv[K_CI_1] | sw_kv[K_CI_2];
    cw.clk++;
    for (i = 0; i < RL_REELS; i++) if (cw.held[i] && (!sw_groove || !cw.left[i] || !--cw.left[i])) cw.held[i] = 0;
    for (m = 0; m < CW_MODS; m++) for (i = 0; i < 6u; i++) {
        cw_vo_t *o = &cw.vo[m][i];
        if (o->on && (!sw_groove || !o->left || !--o->left)) cw_let(m, i);
    }
    cw.go = !sw_groove ? 0u : cw.go ? 1u : 2u;          /* (2: PLAY's first block) */
    cw.blk++;
    for (i = 0; i < 4u; i++) any |= sw_kv[K_CR_1 + i];
    if (!uh_crow) cw.live = 0;
    else if (!cw.live) {
        if (any) {                                      /* crow is ours: its script stopped, everything sent from new */
            char b[24];
            cr_qw = cr_qr;
            cr_line(b, cr_s(b, "crow.reset()"));
            cw.live = 1; cw.nev = cw.used = 0;
            memset(cw.mode, 0, sizeof cw.mode); memset(cw.in_was, 0, sizeof cw.in_was);
            memset(cw.was, 0, sizeof cw.was); memset(cw.owed, 0, sizeof cw.owed);
        }
    } else {
        for (i = 0; i < 4u; i++) if (cw_kind(sw_kv[K_CR_1 + i]) == CO_PITCH) cw_out(i);   /* (a note's pitch before its gate) */
        for (i = 0; i < 4u; i++) if (cw_kind(sw_kv[K_CR_1 + i]) != CO_PITCH) cw_out(i);
        cw_mods();
        cw_ins();
    }
    if (!cw.live) { cw.nev = 0; memset(cw.mode, 0, sizeof cw.mode); }
    cw.trig = cw.round = cw.drum = 0; cw.step = 0;
}
