/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: ANSWER, a note delay. Each stab you play (keys, MIDI notes) and each the groove or the loop plays comes back
 * REPEATS times, ANSWER's time apart (in time with the tempo, on the 16ths), as a stab of its own before the audio
 * echoes take it: CHANGE moves each repeat (a fifth or a fourth and back, an octave, a drift) and FADE makes each softer. A
 * repeat is never heard again (no runaway). Theo: the call-and-response ANSWER was hard to use and no dub techno; a delay
 * for the notes already there is. Runs in the audio interrupt, on the 16ths (an_tick). Included by app.c after the
 * engine and the record. */

#define AN_Q 64u                                        /* repeats waiting (a full bar of 16ths, four repeats each) */
static struct {
    uint32_t t;                                         /* 16ths since power-on */
    uint32_t heard_t, heard_id, id;                     /* the last stab heard: when, which (its repeats' hold follows it) */
    uint32_t rel, rng;                                  /* 16ths to the last repeat's release; the noise */
    uint32_t n;
    struct { uint32_t due, id; uint8_t root, vel, hold; } q[AN_Q];
} an = {.rng = 0x51A7u};

static uint32_t an_rnd(uint32_t n)
{
    an.rng = an.rng * 1664525u + 1013904223u;
    return (an.rng >> 16) % (n ? n : 1u);
}

/* note moved d degrees along SCALE's scale (from the scale note at or below it) */
static int an_degrees(int note, int d)
{
    static const uint16_t BITS[SC_TYPES] = {0x5AD, 0x6AD, 0x5AB, 0xAB5, 0x6B5, 0xAD5, 0x9AD, 0x4A9, 0x295};
    uint32_t bits = BITS[sw_kv[K_SCALE] % SC_TYPES];
    int key = (int)sw_kv[K_KEY] % 12, rel, base, deg[12], nd = 0, i, k = 0;
    for (i = 0; i < 12; i++) if ((bits >> i) & 1u) deg[nd++] = i;
    rel = ((note - key) % 12 + 12) % 12;
    base = note - rel;
    for (i = 0; i < nd; i++) if (deg[i] <= rel) k = i;
    k += d;
    while (k < 0) { k += nd; base -= 12; }
    return base + 12 * (k / nd) + deg[k % nd];
}

/* note moved by about semis semitones, to the nearest note of SCALE's scale (a tie: the lower). A scale with no
 * perfect fifth or fourth (LOCRIAN's fifth, LYDIAN's fourth) gives the one it has */
static int an_interval(int note, int semis)
{
    int want = note + semis, lo = an_degrees(want, 0), hi = an_degrees(lo, 1);
    return want - lo <= hi - want ? lo : hi;
}

/* a stab played: its repeats, each moved and softer. hold: its 16ths if known (the groove's GATE), else 0: its
 * release sets them (an_release) */
static void an_hear(uint32_t root, uint32_t vel, uint32_t hold)
{
    uint32_t step = AN_T16[sw_kv[K_AN_MODE] % AN_TIMES], reps = sw_kv[K_AN_SPACE] + 1u, k;
    float g = 1.0f - 0.045f * (float)sw_kv[K_AN_FADE], v = (float)(vel > 127u ? 127u : vel);
    int r = (int)root, drift = 0;
    if (!step) return;
    an.id++; an.heard_id = an.id; an.heard_t = an.t;
    for (k = 1; k <= reps; k++) {
        int x;
        v *= g;
        if (v < 8.0f) break;                            /* (faded out: the rest too) */
        switch (sw_kv[K_AN_VARY] % AN_CHANGES) {
        case AN_FIFTH: x = k & 1u ? an_interval(r, 7) : r; break;   /* I - V - I - V: the dub answer */
        case AN_FOURTH: x = k & 1u ? an_interval(r, 5) : r; break;  /* I - IV - I - IV */
        case AN_OCT: x = r + (k & 1u ? 12 : 0); break;
        case AN_DRIFT: drift += (int)an_rnd(3u) - 1; x = an_degrees(r, drift); break;
        default: x = r; break;
        }
        while (x < 36) x += 12;
        while (x > 71) x -= 12;
        if (an.n >= AN_Q) {                             /* full: the soonest-forgotten (the oldest's last) gives way */
            uint32_t i;
            for (i = 1; i < AN_Q; i++) an.q[i - 1u] = an.q[i];
            an.n--;
        }
        an.q[an.n].due = an.t + step * k; an.q[an.n].id = an.id;
        an.q[an.n].root = (uint8_t)x; an.q[an.n].vel = (uint8_t)v;
        an.q[an.n].hold = (uint8_t)(hold ? (hold > step ? step : hold) : 1u);
        an.n++;
    }
}
static void an_release(void)                            /* the stab heard is let go: its repeats last as long */
{
    uint32_t i, h = an.t - an.heard_t, step = AN_T16[sw_kv[K_AN_MODE] % AN_TIMES];
    if (h < 1u) h = 1u;
    if (step && h > step) h = step;                      /* (never past the next repeat) */
    for (i = 0; i < an.n; i++) if (an.q[i].id == an.heard_id) an.q[i].hold = (uint8_t)(h > 15u ? 15u : h);
}

/* each 16th (audio): the repeats due now */
static void an_tick(void)
{
    uint32_t i, j;
    an.t++;
    if (!AN_T16[sw_kv[K_AN_MODE] % AN_TIMES]) {         /* OFF: none waiting, the last let go */
        if (an.rel) { an.rel = 0; sw_release(); }
        an.n = 0;
        return;
    }
    if (an.rel && !--an.rel) sw_release();
    for (i = j = 0; i < an.n; i++) {
        if ((int32_t)(an.t - an.q[i].due) >= 0) {
            sw_stab_x(an.q[i].root, 0.3f + 0.7f * (float)an.q[i].vel / 127.0f, 0);   /* (the pad stays on the chord played) */
            rec_stab(&REC, sw_vpos16());
            an.rel = an.q[i].hold;
        } else an.q[j++] = an.q[i];
    }
    an.n = j;
}
