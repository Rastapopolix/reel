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
 * GLO > JF: the reels' notes on Just Friends' six voices, reel A the first, F the sixth (its synth mode, on while
 * JF is REELS): one voice a reel, so of two notes at once the last. HELD: a note's end is its voice at level 0 (JF's
 * SUSTAIN); PLUCK: none sent.
 *
 * Nothing goes to crow while all of these are OFF. The first one set (or crow plugged in with one set) sends
 * crow.reset() first, which stops crow's own script.
 * Contexts: cw_note, cw_round, cw_hush, cw_clock and cw_block in the audio block; TIMER5 (usb_host.c) takes the lines
 * (crow_take) and hands crow's text in (crow_in: nothing is read yet). The queue has one writer and one reader */
#define CR_Q 512u                                       /* the text queue, bytes (a power of two) */
#define CW_EV 18u                                       /* JF's calls waiting: every voice let go and played, and again */
#define CW_BURST 12u                                    /* JF's calls at once, then one each CW_RATE blocks (crow drops */
#define CW_RATE 2u                                      /* ii messages past 16 waiting) */
#define CW_EVERY 24u                                    /* blocks between two values of SWAY (~17 ms) */
static char cr_q[CR_Q] SW_POOL;
static volatile uint32_t cr_qw, cr_qr;
typedef struct { int16_t mv, lv; uint8_t v; } cw_ev_t;  /* ii.jf.play_voice(v, mv, lv), mV */
static struct {
    cw_ev_t ev[CW_EV];
    uint8_t nev, live, jf, used, tb, go, step;          /* live: reset sent, crow is ours. jf: synth mode on. go: PLAY was on */
    uint8_t held[RL_REELS], heard[RL_REELS];            /* each reel: a note sounds; one was heard (its PITCH is known) */
    int16_t mv[RL_REELS];                               /* its latest pitch */
    uint32_t left[RL_REELS];                            /* the blocks it still sounds */
    uint32_t trig, round;                               /* the reels with a note, come round, this block (bits) */
    uint8_t was[4], known[4], owed[4];                  /* the outputs: the setting crow has; volts sent; a pulse owed */
    int16_t sent[4];
    uint16_t blk, at[4];
} cw SW_POOL;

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
    cr_qw += n;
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
static void crow_in(const uint8_t *b, uint32_t n) { (void)b; (void)n; }   /* (crow's inputs: not yet) */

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

/* ---- Just Friends ---- */
static void cw_ev(uint32_t v, int32_t mv, int32_t lv)   /* (full: a note dropped; a note's end takes the last one's place) */
{
    if (cw.nev >= CW_EV) { if (lv) return; cw.nev = CW_EV - 1u; }
    cw.ev[cw.nev].v = (uint8_t)v; cw.ev[cw.nev].mv = (int16_t)mv; cw.ev[cw.nev].lv = (int16_t)lv;
    cw.nev++;
}
static void cw_off(uint32_t i)                          /* reel i's note over */
{
    if (!cw.held[i]) return;
    cw.held[i] = 0;
    if (cw.jf && !sw_kv[K_JF_HOLD]) cw_ev(i + 1u, cw.mv[i], 0);
}
static int32_t cw_jf_mv(int32_t mv) { return mv + ((int32_t)sw_kv[K_JF_TR] - 24) * 1000 / 12; }
static void cw_jf(void)
{
    char b[72], *d = b;
    uint32_t i, j, on = sw_kv[K_JF] != 0;
    if (on != cw.jf) {
        if (cr_room() < 96u) return;
        cr_line(b, cr_s(b, on ? "ii.pullup(true) ii.jf.mode(1)" : "ii.jf.play_voice(0,0,0) ii.jf.mode(0)"));
        cw.jf = (uint8_t)on; cw.nev = 0;
    }
    if (++cw.tb >= CW_RATE) { cw.tb = 0; cw.used -= cw.used > 0; }
    for (i = j = 0; i < cw.nev; i++) {                  /* the calls due, as the rate lets them, whole lines of a packet at most */
        char c[48], *e = c;
        uint32_t n;
        if (cw.used >= CW_BURST || cr_room() < 128u) { cw.ev[j++] = cw.ev[i]; continue; }
        e = cr_s(e, "ii.jf.play_voice("); *e++ = (char)('0' + cw.ev[i].v); *e++ = ',';
        e = cr_volts(e, cw_jf_mv(cw.ev[i].mv)); *e++ = ',';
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

/* ---- the outputs ---- */
static uint32_t cw_kind(uint32_t s) { return s < CO_REEL ? s : CO_REEL + (s - CO_REEL) / 7u; }
static uint32_t cw_reel(uint32_t s) { uint32_t r = (s - CO_REEL) % 7u; return r ? r - 1u : knob[K_RL_RING] % RL_REELS; }
static void cw_out(uint32_t o)
{
    char b[64], *d = b;
    uint32_t s = sw_kv[K_CR_1 + o], kind = cw_kind(s), r = s >= CO_REEL ? cw_reel(s) : 0u;
    int32_t mv = 0;
    int pulse = kind == CO_CLOCK || kind == CO_BEAT || kind == CO_START || kind == CO_TRIG || kind == CO_ROUND;
    if (kind == CO_TRIG && (cw.trig >> r & 1u)) cw.owed[o] = 1;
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
    int32_t lv;
    reel %= RL_REELS;
    cw.mv[reel] = (int16_t)(mv + (mv < 0.0f ? -0.5f : 0.5f));
    cw.left[reel] = blocks; cw.held[reel] = cw.heard[reel] = 1;
    cw.trig |= 1u << reel;
    lv = (int32_t)(500.0f * (vel > 1.0f ? 1.0f : vel) * (float)sw_kv[K_JF_LEV] * 0.05f) * 10;   /* (to 10 mV; 5 V the most) */
    if (cw.jf && lv > 0) cw_ev(reel + 1u, cw.mv[reel], lv);
}
static void cw_hush(uint32_t reels)                     /* a mute: those reels' notes over */
{
    uint32_t i;
    for (i = 0; i < RL_REELS; i++) if (reels >> i & 1u) cw_off(i);
}
static void cw_round(uint32_t reel) { cw.round |= 1u << reel; }
static void cw_clock(uint32_t step) { cw.step = step & 3u ? 1u : 2u; }   /* a 16th begins, PLAY on: 2 on a beat */
static void cw_block(void)                              /* each block, after the reels */
{
    uint32_t i, any = sw_kv[K_JF];
    for (i = 0; i < RL_REELS; i++) if (cw.held[i] && (!sw_groove || !cw.left[i] || !--cw.left[i])) cw_off(i);
    cw.go = !sw_groove ? 0u : cw.go ? 1u : 2u;          /* (2: PLAY's first block) */
    cw.blk++;
    for (i = 0; i < 4u; i++) any |= sw_kv[K_CR_1 + i];
    if (!uh_crow) cw.live = 0;
    else if (!cw.live) {
        if (any) {                                      /* crow is ours: its script stopped, everything sent from new */
            char b[24];
            cr_qw = cr_qr;
            cr_line(b, cr_s(b, "crow.reset()"));
            cw.live = 1; cw.jf = 0; cw.nev = cw.used = 0;
            memset(cw.was, 0, sizeof cw.was); memset(cw.owed, 0, sizeof cw.owed);
        }
    } else {
        for (i = 0; i < 4u; i++) if (cw_kind(sw_kv[K_CR_1 + i]) == CO_PITCH) cw_out(i);   /* (a note's pitch before its gate) */
        for (i = 0; i < 4u; i++) if (cw_kind(sw_kv[K_CR_1 + i]) != CO_PITCH) cw_out(i);
        cw_jf();
    }
    if (!cw.live) cw.jf = cw.nev = 0;
    cw.trig = cw.round = 0; cw.step = 0;
}
