/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: ANSWER (Tessera's ANSWER, REPLY mode: after Zen-1's koi and petals, the idea only). The stabs you play
 * (keys or MIDI notes, up to 16) are a phrase, each with its root, its velocity, its 16th and how long it was held;
 * a bar with no stab closes it. After SPACE 16ths Soft Wax answers it: your rhythm, the roots in ORDER (as played,
 * reversed, shuffled), changed at VARY (a root a scale degree or two away, an octave, one left out), more changed
 * and softer each answer, until FADE's count is played. At FADE's top it never forgets. A new stab starts a new
 * phrase. The scale is SCALE's page (whatever CHORD is). Runs in the audio interrupt, on the 16ths (sw_step_on).
 * Included by app.c after the engine and the record. */

#define AN_NOTES 16u
enum { AN_OFF, AN_PLAYED, AN_REVERSE, AN_SHUFFLE, AN_MODES };
enum { AN_IDLE, AN_HEAR, AN_GAP, AN_PLAY };
static struct {
    uint8_t root[AN_NOTES], vel[AN_NOTES], at[AN_NOTES], hold[AN_NOTES];
    uint32_t n, phase, cnt, hclk, ans, open;             /* open: the place still held (+ 1) */
    uint8_t ord[AN_NOTES];
    int8_t move[AN_NOTES], oct[AN_NOTES];
    uint8_t drop[AN_NOTES];
    uint32_t rel, rng;                                   /* 16ths to the answer's release; its noise */
} an = {.rng = 0x51A7u};

static uint32_t an_rnd(uint32_t n)
{
    an.rng = an.rng * 1664525u + 1013904223u;
    return (an.rng >> 16) % (n ? n : 1u);
}
static uint32_t an_count(void)                          /* the answers FADE gives; 0: never forgets */
{
    static uint32_t was = 0xFFFFFFFFu;
    uint32_t f = sw_kv[K_AN_FADE];
    if (f != was) { if (was != 0xFFFFFFFFu) an.ans = 0; was = f; }   /* FADE turned: its count starts again from now */
    return f >= K_MAX[K_AN_FADE] ? 0u : f + 1u;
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

/* a new answer's choices: the order, and what VARY changes (more each answer) */
static void an_round(void)
{
    uint32_t i, cnt = an_count(), amt = sw_kv[K_AN_VARY] * 5u, mode = sw_kv[K_AN_MODE];
    if (amt && cnt) amt += (100u - amt) * (an.ans < cnt ? an.ans : cnt) / cnt;
    for (i = 0; i < an.n; i++) {
        an.ord[i] = (uint8_t)(mode == AN_REVERSE ? an.n - 1u - i : i);
        an.move[i] = an.oct[i] = 0; an.drop[i] = 0;
        if (amt && an_rnd(100u) < amt)
            switch (an_rnd(3u)) {
            case 0: an.move[i] = (int8_t)((1 + (int)an_rnd(2u)) * (an_rnd(2u) ? 1 : -1)); break;
            case 1: an.oct[i] = (int8_t)(an_rnd(2u) ? 1 : -1); break;
            default: an.drop[i] = i > 0u; break;          /* (the first always sounds: the answer is heard) */
            }
    }
    if (mode == AN_SHUFFLE)
        for (i = an.n; i > 1u; i--) {
            uint32_t j = an_rnd(i);
            uint8_t x = an.ord[i - 1u];
            an.ord[i - 1u] = an.ord[j]; an.ord[j] = x;
        }
}

/* a stab played (keys, MIDI): heard. The first after an answer (or a closed phrase) starts a new one */
static void an_hear(uint32_t root, uint32_t vel)
{
    uint32_t at;
    if (sw_kv[K_AN_MODE] == AN_OFF) { an.phase = AN_IDLE; return; }
    if (an.phase != AN_HEAR) {
        if (an.phase == AN_PLAY && an.rel) { an.rel = 0; }
        an.n = 0; an.hclk = 0; an.phase = AN_HEAR;
    }
    an.cnt = 0;
    if (an.n >= AN_NOTES) return;
    at = an.hclk;
    if (an.n && at <= an.at[an.n - 1u]) at = an.at[an.n - 1u] + 1u;
    if (at > 255u) return;
    an.root[an.n] = (uint8_t)root; an.vel[an.n] = (uint8_t)(vel > 127u ? 127u : vel);
    an.at[an.n] = (uint8_t)at; an.hold[an.n] = 1;
    an.n++;
    an.open = an.n;
}
static void an_release(void)                            /* the stab heard is let go: its hold */
{
    if (an.phase == AN_HEAR && an.open) {
        uint32_t i = an.open - 1u, h = an.hclk > an.at[i] ? an.hclk - an.at[i] : 1u;
        an.hold[i] = (uint8_t)(h < 1u ? 1u : h > 15u ? 15u : h);
        an.open = 0;
    }
}

/* each 16th (audio): listen, wait, answer */
static void an_tick(void)
{
    uint32_t i, cnt;
    if (sw_kv[K_AN_MODE] == AN_OFF) {
        if (an.phase == AN_PLAY && an.rel) engine_release(&E);
        an.phase = AN_IDLE; an.rel = 0;
        return;
    }
    if (an.rel && !--an.rel) engine_release(&E);
    switch (an.phase) {
    case AN_HEAR:                                       /* a bar with no stab closes the phrase */
        an.hclk++;
        if (++an.cnt >= 16u) {
            an.open = 0;
            an.phase = an.n ? AN_GAP : AN_IDLE; an.cnt = 0; an.ans = 0;
        }
        break;
    case AN_GAP:
        cnt = an_count();
        if (cnt && an.ans >= cnt) { an.phase = AN_IDLE; break; }   /* (FADE's count already played) */
        if (an.cnt++ >= sw_kv[K_AN_SPACE]) { an.phase = AN_PLAY; an.cnt = 0; an_round(); }
        else break;
        /* fall through: the answer's first 16th now */
    case AN_PLAY: {
        uint32_t t = an.cnt++, last = an.at[an.n - 1u] + an.hold[an.n - 1u];
        cnt = an_count();
        for (i = 0; i < an.n; i++)
            if (an.at[i] == t && !an.drop[i]) {
                uint32_t k = an.ord[i] % an.n, vel = an.vel[k];
                int r = an_degrees((int)an.root[k], an.move[i]) + 12 * an.oct[i];
                while (r < 36) r += 12;
                while (r > 71) r -= 12;
                if (cnt) vel = an.ans < cnt ? vel * (cnt - an.ans) / cnt : 0u;   /* (never past FADE's count: no wrap) */
                if (vel > 127u) vel = 127u;
                if (vel < 8u) vel = 8u;
                engine_stab(&E, r, 0.3f + 0.7f * (float)vel / 127.0f);
                rec_stab(&REC, sw_vpos16());
                an.rel = an.hold[i];
            }
        if (t + 1u >= last) {                           /* the answer done: another after SPACE, or forget */
            if (an.ans < 0xFFFFu) an.ans++;
            an.cnt = 0;
            an.phase = cnt && an.ans >= cnt ? AN_IDLE : AN_GAP;
        }
        break;
    }
    default:
        break;
    }
}
