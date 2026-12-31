/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Theo Dainis */
/* Reel: SHED (ENV) and MEET (LFO), what the reels do to each other. After rl_block's helpers, before rl_block (reel_ui.c).
 *
 * SHED: a worn reel drops notes (AGEING's DROPOUTS). Turned up, a note dropped may come off its tape for good and stick to another
 * reel's, where that one's head is: from then on it plays there, at the pitch it had, a little fainter each time it moves. A piece wears
 * into another piece. Nothing is lost by it: a note that finds no place stays, and is only missing on this pass, as without SHED.
 *   it leaves: a reel that wears; not one that is FROZEN, a DRUMS one, one with LAYERS or an ARP, or the one being recorded
 *   it lands: on a reel with a loop; not a FROZEN or DRUMS one, nor the one being recorded. NEXT: the first of those after it, round; ANY: one of them
 * The audio hears the note drop out and puts it here; the main loop, the tape's only writer, moves it.
 *
 * MEET: two loops come round at the same moment. Both rings light, and with BELL up a bell sounds: higher the more of them meet. Loops that always
 * come round together (a TWIN in step, two of one length) are not news: a pair counts only if it was apart the time before. */
#define SH_N 8u
#define SH_FAINT 0.8f                                   /* each move */
static volatile struct { uint16_t at, len; uint8_t note, reel; } sh_q[SH_N] REC_POOL;
static volatile uint32_t sh_w, sh_r;
static void sh_drop(uint32_t i, const RlReel *r, const RlNote *e)      /* audio: note e of reel i dropped out */
{
    if (!sw_kv[K_SHED] || (r->flags & RLF_FROZEN) || rl_arp(r) || rl_layers(r) || rl_rndf() * 20.0f >= (float)sw_kv[K_SHED] || sh_w - sh_r >= SH_N) return;
    { const uint32_t w = sh_w % SH_N; sh_q[w].at = e->at; sh_q[w].len = e->len; sh_q[w].note = e->note; sh_q[w].reel = (uint8_t)i; }
    RING_PUBLISH(); sh_w++;
}
static int sh_takes(uint32_t d) { const RlReel *r = &rl_reel[d]; return r->len && !(r->flags & RLF_FROZEN) && r->sound != RS_DRUMS && rl_arm != d + 1u; }
static uint32_t sh_to(uint32_t from)                    /* where it lands; RL_REELS: nowhere */
{
    uint32_t j, n = 0, k;
    for (j = 1; j < RL_REELS; j++) if (sh_takes((from + j) % RL_REELS)) { if (!knob[K_SHED_TO]) return (from + j) % RL_REELS; n++; }
    if (!n) return RL_REELS;
    k = rl_rnd() % n;
    for (j = 1; j < RL_REELS; j++) if (sh_takes((from + j) % RL_REELS) && !k--) break;
    return (from + j) % RL_REELS;
}
static void sh_frame(void)                              /* main loop */
{
    while (sh_r != sh_w) {
        const uint32_t q = sh_r % SH_N, i = sh_q[q].reel, at = sh_q[q].at, len = sh_q[q].len, note = sh_q[q].note;
        uint32_t f, k, d, j;
        RING_PUBLISH(); sh_r++;
        if (i >= RL_REELS || rl_arm == i + 1u || !rl_reel[i].len || rl_reel[i].sound == RS_DRUMS || (rl_reel[i].flags & RLF_FROZEN)) continue;
        f = rl_first(i);
        for (k = 0; k < rl_reel[i].n && f + k < RL_NOTES && !(rl_note[f + k].at == at && rl_note[f + k].note == note && rl_note[f + k].len == len); k++) {}
        if (k >= rl_reel[i].n || (d = sh_to(i)) >= RL_REELS) continue;    /* (gone meanwhile; nowhere to go) */
        {
            const RlReel *t = &rl_reel[d];
            const float fl = (float)t->len;
            float p = rl_ph[d] < 0.0f ? 0.0f : rl_ph[d], l = (float)len * rl_rate(t) / rl_rate(&rl_reel[i]);   /* (as long as it was, on a tape of another speed) */
            const int n = (int)note + rl_semis(rl_reel[i].speed) - rl_semis(t->speed);                        /* (and as high) */
            const uint32_t v = (uint32_t)((float)rl_note[f + k].vel * SH_FAINT + 0.5f);
            RlNote e;
            if (n < 0 || n > 127) continue;
            if (l < 3.0f) l = 3.0f;
            if (l > fl) l = fl;
            if (t->flags & RLF_REV) { p = fl - p - l - rl_tail[d]; while (p < 0.0f) p += fl; }
            e.at = (uint16_t)((uint32_t)p % t->len); e.len = (uint16_t)(l + 0.5f); e.note = (uint8_t)n; e.vel = (uint8_t)(v < 3u ? 3u : v); e.age = 0;
            for (f = rl_first(d), j = 0; j < t->n && f + j < RL_NOTES && !(rl_note[f + j].note == e.note && rl_q_at(t, rl_note[f + j].at) == rl_q_at(t, e.at)); j++) {}
            if (j < t->n) continue;                     /* (that note is there already) */
            rl_fresh_one(d, &e);
            { const uint32_t s = irq_save(); rl_del(i, k); (void)rl_add(d, e.at, e.len, e.note, e.vel); irq_restore(s); }   /* (one off, one on: there is always room) */
            if (!rl_reel[i].n) { const uint32_t s = irq_save(); rl_erase(i); irq_restore(s); }                /* (its last: the reel is free) */
        }
    }
}

/* ---- MEET ---- */
#define MT_NEAR 1.5f                                    /* ticks apart at most: a sixteenth of a beat */
static float mt_at[RL_REELS]; static uint8_t mt_now[RL_REELS], mt_was[RL_REELS];   /* when each came round last; who with; and the time before */
static volatile uint8_t mt_lit;                         /* a bit a reel: just met (the audio sets, the screen takes) */
static uint32_t mt_count;
static float bl_env, bl_s[2], bl_c[2], bl_rs[2], bl_rc[2];
static void mt_start(void) { uint32_t i; for (i = 0; i < RL_REELS; i++) { mt_at[i] = -1000.0f; mt_now[i] = mt_was[i] = 0xFF; } }   /* (PLAY: they all start together, which is no meeting) */
static void bl_strike(uint32_t n)                       /* n reels met: the scale's notes, two octaves over the keys, a step further for each one more */
{
    static const uint8_t DEG[5] = {0, 2, 4, 6, 7};
    const float hz = 440.0f * fm_exp2f(((float)scale_note(sw_kv[K_SCALE], sw_kv[K_KEY], (int)DEG[n < 2u ? 0u : n > 6u ? 4u : n - 2u]) + 24.0f - 69.0f) * (1.0f / 12.0f)), w = TWO_PI * hz / SR;
    uint32_t j;
    for (j = 0; j < 2u; j++) { const float x = j ? 2.756f * w : w; bl_s[j] = 0.0f; bl_c[j] = 1.0f; bl_rs[j] = fm_sinf(x); bl_rc[j] = fm_cosf(x); }   /* (a struck bar's second partial) */
    bl_env = 0.04f * (float)(sw_kv[K_MEET] * sw_kv[K_MEET]) * (1.0f / 400.0f);
}
static void mt_round(uint32_t i)                        /* audio: reel i has come round */
{
    uint32_t j, m = 0, n;
    const float t = rl_clock;
    mt_was[i] = mt_now[i]; mt_now[i] = 0; mt_at[i] = t;
    for (j = 0; j < RL_REELS; j++) {
        const float d = t - mt_at[j];
        if (j == i || !rl_reel[j].len || d > MT_NEAR || d < 0.0f) continue;
        mt_now[i] |= (uint8_t)(1u << j); mt_now[j] |= (uint8_t)(1u << i);
        if (!((mt_was[i] >> j | mt_was[j] >> i) & 1u)) m |= 1u << j;
    }
    if (!m) return;
    for (n = 1, j = 0; j < RL_REELS; j++) n += (uint32_t)mt_now[i] >> j & 1u;
    mt_lit |= (uint8_t)(m | 1u << i); mt_count++;
    if (sw_kv[K_MEET]) bl_strike(n);
}
static void bl_render(void)                             /* the bell, for this block: dry, and into the echoes and the reverb (engine.c) */
{
    uint32_t i;
    E.bell_on = bl_env > 1e-4f;
    if (!E.bell_on) return;
    for (i = 0; i < BLOCK; i++) {
        uint32_t j; float o = 0.0f;
        for (j = 0; j < 2u; j++) { const float s = bl_s[j] * bl_rc[j] + bl_c[j] * bl_rs[j]; bl_c[j] = bl_c[j] * bl_rc[j] - bl_s[j] * bl_rs[j]; bl_s[j] = s; o += j ? 0.25f * s : s; }
        E.bell[i] = o * bl_env; bl_env *= 0.99995f;     /* (a third of it left after half a second) */
    }
}
