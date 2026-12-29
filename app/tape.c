/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the tape. Six reels, each a loop of notes (a phrase: pitch, start, length, velocity) played again each pass,
 * with its own length and its own settings (docs: the guide's REELS; the design's "Six reels"). The notes of all six
 * share one store of RL_NOTES, reel 0's first, then reel 1's, each reel's in order of start, so a preset keeps them in
 * a fixed room (presets.c) and a reel can hold many while another holds one.
 *
 * Times are in ticks, RL_TPB a beat (as the MIDI clock), so a loop follows the tempo: up to RL_TICKS (170 beats; the
 * ODD lengths are 13 .. 31 beats). An empty reel has length 0 and no notes.
 * Included by app.c before presets.c. The store sits in the pool (not .bss, which is nearly full). */

#define RL_REELS 6u
#define RL_NOTES 88u                                    /* the notes of all six together (a preset's room) */
#define RL_TPB 24u                                      /* ticks a beat */
#define RL_TICKS 4095u                                  /* a loop's longest, and a note's (12 bits) */
#define RL_VEL 31u                                      /* velocity: 0 .. 31 */
#define RL_MID 10u                                      /* LEVEL's and PAN's middle (0 .. 20) */
#define RL_SPEEDS 27u                                   /* SPEED: 0 .. 24 the semitones -12 .. +12 (12: as played), 25 HALF, 26 DOUBLE */
#define RL_SPEED0 12u
#define RL_AGE_MAX 0xFFFFu
enum { RLF_FROZEN = 1, RLF_TWIN = 2, RLF_MUTE = 4, RLF_REV = 8, RLF_QU = 48, RLF_ALL = 63 };   /* (REV: DIRECTION, it plays backwards; QU: QUANTISE, two bits, RL_Q's) */
static const uint8_t RL_Q[4] = {0, RL_TPB / 4u, RL_TPB / 2u, RL_TPB};   /* QUANTISE: OFF, 1/16, 1/8, 1/4, in ticks */
/* REEL ARP (kept by number: new ones at the end): the step, in ticks, OFF, 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32; the orders */
#define RL_ARPS 7u
static const uint8_t RL_ARP[RL_ARPS] = {0, 24, 12, 8, 6, 4, 3};
enum { AO_UP, AO_DOWN, AO_UPDOWN, AO_PLAYED, AO_RANDOM, AO_COUNT };
static const uint8_t RL_LEN[RL_REELS] = {13, 17, 19, 23, 29, 31};   /* the ODD lengths, in beats: a reel's own (A .. F), primes so none line up */

/* LAYERS (Theo 2026-12-30, after Fripp and Eno's two tape machines): with PASSES on, a reel's notes age one by one instead of the
 * reel: each comes back quieter and darker every pass and is gone after PASSES of them, while what is played since is fresh */
#define RL_PASSES 12u
static const uint8_t RL_PASS[RL_PASSES] = {0, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64};   /* kept by number */
#define RL_SPENT 19200u                                 /* a note's age when it is gone (every one of RL_PASS divides it) */
#define RL_LAY_ENDS 16u                                 /* RlReel.lay: REC STAYS off */
typedef struct { uint16_t at, len; uint8_t note, vel; uint16_t age; } RlNote;  /* at: from the loop's start; len: held; note: MIDI; age: LAYERS' */
typedef struct {
    uint16_t len;                                       /* the loop's length in ticks (0: an empty reel) */
    uint16_t age;                                       /* WEAR's: the passes it has aged (FROZEN keeps it) */
    uint8_t n;                                          /* its notes in the store */
    uint8_t level, pan, speed, drift, wear, sound;      /* 0 .. 20; 0 .. 20 (10 the middle); RL_SPEEDS; 0 .. 20; 0 .. 20; RS_* */
    uint8_t flags;                                      /* RLF_* */
    uint8_t tone, att, rel, echo, rev;                  /* its voice (EDIT) and sends (REEL 3): 0 .. 20 each */
    uint8_t arp;                                        /* REEL ARP: its rate (RL_ARP's) | its order (AO_*) << 4 */
    uint8_t lay;                                        /* LAYERS: PASSES (RL_PASS's; 0: OFF) | RL_LAY_ENDS */
} RlReel;

static RlReel rl_reel[RL_REELS] REC_POOL;
static RlNote rl_note[RL_NOTES] REC_POOL;
static uint16_t rl_cur[RL_REELS] REC_POOL;               /* REEL's PLACE: where each reel's head is when stopped, in 16ths */
static volatile float rl_tail[RL_REELS];               /* REVERSE: each reel's swell before a note, ticks (app.c rl_block; the screen's marks) */
static volatile float rl_ph[RL_REELS];                  /* each reel's playhead, ticks, 0 .. its length (app.c rl_block: the audio's;
                                                         * the screen turns its spool by it, HEAD slips it) */
/* SPEED: a tape's, pitch and time together. 0 .. 24: -12 .. +12 semitones (2^(s/12)), 25 HALF, 26 DOUBLE */
static const float RL_RATE[RL_SPEEDS] = {
    0.5f, 0.529732f, 0.561231f, 0.594604f, 0.629961f, 0.667420f, 0.707107f, 0.749154f, 0.793701f, 0.840896f, 0.890899f,
    0.943874f, 1.0f, 1.059463f, 1.122462f, 1.189207f, 1.259921f, 1.334840f, 1.414214f, 1.498307f, 1.587401f, 1.681793f,
    1.781797f, 1.887749f, 2.0f, 0.5f, 2.0f};
static int rl_semis(uint32_t speed) { return speed == 25u ? -12 : speed == 26u ? 12 : speed < 25u ? (int)speed - (int)RL_SPEED0 : 0; }
static float rl_rate(const RlReel *r)                   /* SPEED and DRIFT (0 .. 20: up to 1 % fast) */
{
    return RL_RATE[r->speed < RL_SPEEDS ? r->speed : RL_SPEED0] * (1.0f + 0.0005f * (float)r->drift);
}

#define RL_TONE0 7u                                     /* a new reel's TONE, ATTACK, RELEASE, ECHO SEND, REVERB SEND */
#define RL_ATT0 12u
#define RL_REL0 14u
#define RL_ECHO0 6u
#define RL_REV0 10u
static void rl_voice0(RlReel *r) { r->tone = RL_TONE0; r->att = RL_ATT0; r->rel = RL_REL0; r->echo = RL_ECHO0; r->rev = RL_REV0; }
static void rl_blank(RlReel *r)                         /* an empty reel, its settings as at power-on */
{
    r->len = 0; r->age = 0; r->n = 0;
    r->level = 16; r->pan = RL_MID; r->speed = RL_SPEED0; r->drift = 0; r->wear = 0; r->sound = RS_PAD; r->flags = 0; r->arp = 0; r->lay = 0;
    rl_voice0(r);
}
static void rl_clear(void)                              /* all six empty */
{
    uint32_t i;
    for (i = 0; i < RL_REELS; i++) rl_blank(&rl_reel[i]);
    memset(rl_note, 0, sizeof rl_note);
}
static uint32_t rl_layers(const RlReel *r) { return r->sound == RS_DRUMS ? 0u : RL_PASS[(r->lay & 15u) % RL_PASSES]; }   /* its PASSES; 0: OFF, or no notes to fade */
static uint32_t rl_qu(const RlReel *r) { return (uint32_t)(r->flags & RLF_QU) >> 4; }
/* QUANTISE (REEL 3; Theo 2026-12-26): where a note written at `at` plays on its reel: the nearest place of a grid that starts at
 * the loop's splice, rounded as the pulse's (half up). The tape keeps it as played, so OFF is as you played it */
static uint32_t rl_q_at(const RlReel *r, uint32_t at)
{
    uint32_t q = RL_Q[rl_qu(r)], g;
    if (!q || !r->len) return at;
    g = (at + q / 2u) / q * q;
    return g >= r->len || (g < at && (uint32_t)r->len - at < at - g) ? 0u : g;   /* (nearest the end: the splice, the next pass) */
}
static uint32_t rl_arp(const RlReel *r) { return RL_ARP[(r->arp & 15u) % RL_ARPS]; }   /* its step in ticks; 0: OFF */
/* REEL ARP (Theo 2026-12-26: "held only for as long as the note is there on the reel"): the notes that sound together on a reel
 * play one at a time instead, a step each, for as long as they are held on the tape. The steps are the loop's, from its splice.
 * A note takes the steps from the one nearest its start until it is let go: one at least. Its first step; *span: how long */
static uint32_t rl_arp_at(const RlReel *r, const RlNote *e, uint32_t g, uint32_t *span)
{
    uint32_t s = (rl_q_at(r, e->at) + g / 2u) / g * g;
    *span = e->len < g ? g : e->len;
    return s >= r->len ? 0u : s;
}
/* the note of the step at tick p (a multiple of g) on reel r, notes from first: its place among them, -1: none held. n: a
 * random number (RANDOM). The count starts again at each new note, so a loop plays the same every pass */
static int rl_arp_pick(const RlReel *r, uint32_t first, uint32_t p, uint32_t g, uint32_t rnd)
{
    uint32_t k, j, n = 0, c = 0xFFFFFFFFu, o = r->arp >> 4;
    uint8_t held[16];
    for (k = 0; k < r->n && first + k < RL_NOTES; k++) {
        const RlNote *e = &rl_note[first + k];
        uint32_t span, s = rl_arp_at(r, e, g, &span), in = p >= s ? p - s : p + r->len - s;
        if (r->flags & RLF_REV) {                       /* (backwards: its span's mirror) */
            s = ((uint32_t)r->len * 2u - s - span % r->len) % r->len; s = (s + g / 2u) / g * g; if (s >= r->len) s = 0;
            in = p >= s ? p - s : p + r->len - s;
        }
        if (in >= span) continue;
        if (in / g < c) c = in / g;
        for (j = 0; j < n && rl_note[first + held[j]].note != e->note; j++) {}   /* (a pitch held twice: once) */
        if (j < n || n >= sizeof held) continue;
        for (j = n++; j && o != AO_PLAYED && rl_note[first + held[j - 1u]].note > e->note; j--) held[j] = held[j - 1u];
        held[j] = (uint8_t)k;
    }
    if (!n) return -1;
    if (o == AO_UPDOWN && n > 2u) { c %= 2u * n - 2u; if (c >= n) c = 2u * n - 2u - c; }
    else c = o == AO_RANDOM ? rnd % n : c % n;
    return held[o == AO_DOWN ? n - 1u - c : c];
}
static uint32_t rl_first(uint32_t r)                    /* reel r's first note's place in the store */
{
    uint32_t i, at = 0;
    for (i = 0; i < r && i < RL_REELS; i++) at += rl_reel[i].n;
    return at;
}
static uint32_t rl_count(void) { return rl_first(RL_REELS); }   /* the notes in the store */

static void rl_del(uint32_t r, uint32_t k)              /* reel r's k-th note out */
{
    uint32_t total = rl_count(), i;
    if (r >= RL_REELS || k >= rl_reel[r].n) return;
    for (i = rl_first(r) + k; i + 1u < total; i++) rl_note[i] = rl_note[i + 1u];
    memset(&rl_note[total - 1u], 0, sizeof *rl_note);
    rl_reel[r].n--;
}
/* a note into reel r, in order of start (after any at the same tick), new; 0: no room, or not in the loop */
static int rl_add(uint32_t r, uint32_t at, uint32_t len, uint32_t note, uint32_t vel)
{
    uint32_t first, end, i, total = rl_count();
    RlReel *e;
    if (r >= RL_REELS) return 0;
    e = &rl_reel[r];
    if (!e->len || at >= e->len || note > 127u || e->n >= 255u) return 0;
    if (total >= RL_NOTES) {                            /* full: LAYERS gives up its own oldest, never another reel's */
        uint32_t f = rl_first(r), old = 0;
        if (!rl_layers(e) || !e->n) return 0;
        for (i = 1; i < e->n; i++) if (rl_note[f + i].age > rl_note[f + old].age) old = i;
        rl_del(r, old); total--;
    }
    first = rl_first(r); end = first + e->n;
    for (i = first; i < end && rl_note[i].at <= at; i++) {}
    for (end = total; end > i; end--) rl_note[end] = rl_note[end - 1u];   /* (those after it, one on: no memmove on the FM-1) */
    rl_note[i].at = (uint16_t)at;
    rl_note[i].len = (uint16_t)(len < 1u ? 1u : len > RL_TICKS ? RL_TICKS : len);
    rl_note[i].note = (uint8_t)note;
    rl_note[i].vel = (uint8_t)(vel > RL_VEL ? RL_VEL : vel);
    rl_note[i].age = 0;
    e->n++;
    return 1;
}
static void rl_aged(uint32_t r, uint32_t at, uint32_t note, uint32_t age)   /* the note just added there, as old as it was (TWIN, a preset, UNDO's copy) */
{
    uint32_t f = rl_first(r), k = r < RL_REELS ? rl_reel[r].n : 0u;
    while (k--) if (rl_note[f + k].at == at && rl_note[f + k].note == note) { rl_note[f + k].age = (uint16_t)(age < RL_SPENT ? age : RL_SPENT - 1u); return; }
}
static uint32_t rl_age_mean(const RlReel *e, uint32_t f)     /* LAYERS: how old its notes are together, 0 .. RL_SPENT - 1 */
{
    uint32_t k, n = 0;
    for (k = 0; k < e->n && f + k < RL_NOTES; k++) n += rl_note[f + k].age < RL_SPENT ? rl_note[f + k].age : RL_SPENT - 1u;
    return e->n ? n / e->n : 0u;
}
static int rl_at_head(uint32_t r)                      /* the place in reel r's notes of the note at its head (PLACE's 16th); -1: none */
{
    uint32_t f = rl_first(r), k;
    if (r >= RL_REELS) return -1;
    for (k = 0; k < rl_reel[r].n && f + k < RL_NOTES; k++) if (rl_note[f + k].at / (RL_TPB / 4u) == rl_cur[r]) return (int)k;
    return -1;
}
/* reel r's tape taken off: no loop, no notes, new again, at the speed it is played. What belongs to the reel and not
 * to its tape stays: its SOUND and VOICE, LEVEL, PAN, sends, WEAR, DIRECTION, QUANTISE and ARP, so the next loop on it sounds as you set it */
static void rl_erase(uint32_t r)
{
    RlReel *e = &rl_reel[r % RL_REELS];
    while (r < RL_REELS && e->n) rl_del(r, e->n - 1u);
    if (r >= RL_REELS) return;
    if (e->sound == RS_DRUMS) e->sound = RS_PAD;        /* (a groove is its sound: gone with the tape) */
    e->len = 0; e->age = 0; e->flags &= RLF_REV | RLF_QU; e->speed = RL_SPEED0; e->drift = 0;
}
static volatile float rl_clock;                         /* the tempo's ticks since power-on, running stopped too (app.c rl_block): ADD's */
static volatile uint32_t rl_pulses;                     /* a MIDI clock's pulses followed (24 a beat: a reel's ticks) */
static volatile int32_t rl_seek = -1;                   /* Start, Song Position: where the reels go, in ticks (-1: nowhere) */
/* QUANTISE moves a note on: one just recorded, or ADDed, whose place is still ahead of the playhead would sound again at
 * once. Each is passed over until then (written by the main loop, app.c rl_fresh; read by the audio) */
#define RL_FRESH 24u
static volatile struct { float till; uint16_t at; uint8_t reel, note; } rl_new[RL_FRESH] REC_POOL;   /* (till: on rl_clock; note + 1, 0: none) */
/* ADD (the design: "the phrase just played becomes a loop, after the fact: the last bars are always listened to"):
 * the keys' last notes, kept whether anything records or not */
#define RL_HEARD 48u
static struct { float on, len; uint8_t note, vel, key, open, said; } rl_heard[RL_HEARD] REC_POOL;   /* (note: 0 once it is on a tape; said: the note still, for REPLY) */
static uint32_t rl_heard_at;
static float rl_heard_rate = 1.0f;                       /* the deck's speed (DECK SPEED): how much tape goes by in a tick */
static void rl_hear_on(uint32_t key, uint32_t note, uint32_t vel, float at)
{
    uint32_t k = rl_heard_at++ % RL_HEARD;
    rl_heard[k].on = at; rl_heard[k].len = 0.0f; rl_heard[k].note = (uint8_t)note; rl_heard[k].vel = (uint8_t)vel; rl_heard[k].key = (uint8_t)key; rl_heard[k].open = 1; rl_heard[k].said = (uint8_t)note;
}
static void rl_hear_off(uint32_t key, float at)         /* (every note that key held; 0: every key) */
{
    uint32_t k;
    for (k = 0; k < RL_HEARD; k++) if (rl_heard[k].open && (!key || rl_heard[k].key == key)) { rl_heard[k].open = 0; rl_heard[k].len = at - rl_heard[k].on; }
}
/* the last phrase played, for AUTO's REPLY, kept with ADD, recorded or neither: its last RL_CALL notes, back to a gap of
 * RL_CALL_GAP ticks with no key held. to[].at: from its first note. How many (0: nothing played yet) */
#define RL_CALL 8u
#define RL_CALL_GAP (4.0f * (float)RL_TPB)
static uint32_t rl_call_take(RlNote *to)
{
    uint32_t j, k, n = 0, idx[RL_CALL];
    float next = 0.0f, t0, at, len;
    for (j = 0; j < RL_HEARD && j < rl_heard_at && n < RL_CALL; j++) {   /* (the newest first) */
        k = (rl_heard_at - 1u - j) % RL_HEARD;
        if (n && !rl_heard[k].open && next - rl_heard[k].on - rl_heard[k].len > RL_CALL_GAP) break;
        next = rl_heard[k].on; idx[n++] = k;
    }
    if (!n) return 0;
    t0 = rl_heard[idx[n - 1u]].on;
    for (j = 0; j < n; j++) {
        k = idx[n - 1u - j];
        at = (rl_heard[k].on - t0) * rl_heard_rate; len = (rl_heard[k].open ? rl_clock - rl_heard[k].on : rl_heard[k].len) * rl_heard_rate;
        to[j].at = (uint16_t)(at > (float)RL_TICKS ? (float)RL_TICKS : at);
        to[j].len = (uint16_t)(len < 3.0f ? 3.0f : len > (float)RL_TICKS ? (float)RL_TICKS : len);
        to[j].note = rl_heard[k].said; to[j].vel = rl_heard[k].vel;
    }
    return n;
}
/* a reel for a new loop: an empty one (not `not`), else the most worn. Never a FROZEN one, nor a DRUMS one: those are kept. RL_REELS: none */
static uint32_t rl_free_reel(uint32_t not)
{
    uint32_t i, best = RL_REELS;
    for (i = 0; i < RL_REELS; i++) if (i != not && !rl_reel[i].len) return i;
    for (i = 0; i < RL_REELS; i++) if (i != not && !(rl_reel[i].flags & RLF_FROZEN) && !rl_layers(&rl_reel[i]) && rl_reel[i].sound != RS_DRUMS && (best == RL_REELS || rl_reel[i].age > rl_reel[best].age)) best = i;
    return best;
}
static int rl_heard_any(uint32_t r)                     /* something played in reel r's own length's time (ADD has something to take) */
{
    uint32_t k;
    for (k = 0; k < RL_HEARD; k++) if (rl_heard[k].note && (rl_clock - rl_heard[k].on) * rl_heard_rate < (float)(RL_LEN[r % RL_REELS] * RL_TPB)) return 1;
    return 0;
}
static float rl_snap(uint32_t r, float t);               /* QUANTISE: a loop's start on the tempo's own grid (app.c) */
static void rl_fresh(uint32_t r);
static int rl_add_heard(uint32_t r)                     /* ADD onto reel r: the notes heard in its own length's time, placed as played */
{
    float now = rl_clock, L, start = -1.0f, rt = rl_heard_rate;
    uint32_t k, n = 0;
    if (r >= RL_REELS) return 0;
    L = (float)(RL_LEN[r] * RL_TPB);
    for (k = 0; k < RL_HEARD; k++) if (rl_heard[k].note && (now - rl_heard[k].on) * rt < L && (start < 0.0f || rl_heard[k].on < start)) start = rl_heard[k].on;
    if (start < 0.0f) return 0;                         /* (nothing played lately) */
    start = rl_snap(r, start);                          /* (a first note a little late doesn't make the whole loop late) */
    rl_erase(r);
    rl_reel[r].len = (uint16_t)L;
    for (k = 0; k < RL_HEARD; k++)
        if (rl_heard[k].note && (now - rl_heard[k].on) * rt < L) {
            float len = (rl_heard[k].open ? now - rl_heard[k].on : rl_heard[k].len) * rt;
            float at = (rl_heard[k].on - start) * rt;
            if (at < 0.0f) at = 0.0f;
            if (at >= L) at -= L;
            n += (uint32_t)rl_add(r, (uint32_t)at, len < 3.0f ? 3u : (uint32_t)len, rl_heard[k].note, rl_heard[k].vel);
        }
    start = now > start ? (now - start) * rt : 0.0f;
    for (k = 0; k < RL_HEARD; k++) rl_heard[k].note = 0;   /* (on the tape now: the next ADD is what you play next) */
    rl_ph[r] = start - (float)(uint32_t)(start / L) * L;   /* (going on from where the phrase is) */
    rl_fresh(r);
    return (int)n;
}
static int rl_forget(void)                              /* SAVE + ADD: what was heard is forgotten (not REPLY's: it still answers the phrase). Was there any */
{
    uint32_t k; int any = 0;
    for (k = 0; k < RL_HEARD; k++) if (rl_heard[k].note) { rl_heard[k].note = 0; any = 1; }
    return any;
}
static void rl_twin(uint32_t src, uint32_t dst, uint32_t drift)   /* TWIN: reel src copied onto dst, that much faster than src (src as fast as it goes: slower, so they always slide) */
{
    uint32_t f, k;
    if (src >= RL_REELS || dst >= RL_REELS || src == dst || !rl_reel[src].len) return;
    rl_erase(dst);                                      /* (a twin is the whole reel again: its voice and settings too) */
    rl_reel[dst] = rl_reel[src]; rl_reel[dst].n = 0; rl_reel[dst].age = 0;
    drift = rl_reel[src].drift + drift <= 20u ? rl_reel[src].drift + drift : rl_reel[src].drift > drift ? rl_reel[src].drift - drift : 0u;
    rl_reel[dst].drift = (uint8_t)drift; rl_reel[dst].flags = (uint8_t)((rl_reel[src].flags & ~RLF_FROZEN) | RLF_TWIN);
    f = rl_first(src);
    for (k = 0; k < rl_reel[src].n && f + k < RL_NOTES; k++) {
        const RlNote e = rl_note[f + k];
        if (rl_count() >= RL_NOTES || !rl_add(dst, e.at, e.len, e.note, e.vel)) break;
        rl_aged(dst, e.at, e.note, e.age);
        if (dst < src) f++;                             /* (dst's notes come before src's in the store) */
    }
    rl_ph[dst] = rl_ph[src];                            /* (in step at first: DRIFT moves it apart) */
}
