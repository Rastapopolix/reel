/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the signal path (engine.h). */
#include "engine.h"
#include "bank.c"                                       /* (Unari's timing test: not for main) */

static Reels eb_reels SW_POOL;                          /* (the voices: too many for the main RAM) */
void engine_init(Engine *e, int16_t *pool, int pool_samples)
{
    memset(e, 0, sizeof *e);
    chorus_init(&e->chorus);
    delay_init(&e->delay, pool, pool_samples);
    reverb_init(&e->reverb);
    tape_init(&e->tape);
    e->reels = &eb_reels; reels_init(e->reels);
    e->m = (MixParams){ .echo = 1.0f, .wet = 1.0f, .rv_wet = 0.25f, .rv_level = 0.6f, .master = 3.5f, .brake = 1.0f };
    e->brake_now = 1.0f; e->echo_now = 1.0f;
}

/* A block in two parts, so the FM-1's second core can take one:
 *   engine_side: what needs nothing from this block's notes: the reverb of the LAST block's send, and the tape and
 *     limiter over the LAST block's mix. On CPU1, beside its share of the voices.
 *   engine_main: the voices summed, the chorus, the echoes, this block's reverb send and mix. On CPU0, after them.
 * So the reverb comes a block late (0.7 ms, inside its own build-up) and the whole output a block later (0.7 ms more) */
static float eb_l[BLOCK], eb_r[BLOCK], eb_sl[BLOCK], eb_sr[BLOCK], eb_dl[BLOCK], eb_dr[BLOCK], eb_wl[BLOCK], eb_wr[BLOCK];
static float eb_rvb[2][BLOCK], eb_mxl[2][BLOCK], eb_mxr[2][BLOCK];   /* the reverb's send and the mix: this block's, the last's */
static int eb_cur;                                      /* (which of them is this block's) */

SW_HOT void engine_side(Engine *e)
{
    for (int i = 0; i < BLOCK; i++) eb_wl[i] = eb_wr[i] = 0.0f;
    reverb_block(&e->reverb, eb_rvb[eb_cur ^ 1], eb_wl, eb_wr, BLOCK);   /* the last block's send */
    tape_block(&e->tape, eb_mxl[eb_cur ^ 1], eb_mxr[eb_cur ^ 1], BLOCK); /* the last block's mix, in place */
}

SW_HOT void engine_side_lost(void)                       /* (a stalled CPU1: its block left out, once) */
{
    for (int i = 0; i < BLOCK; i++) eb_wl[i] = eb_wr[i] = eb_mxl[eb_cur ^ 1][i] = eb_mxr[eb_cur ^ 1][i] = 0.0f;
}

SW_HOT void engine_main(Engine *e, float *L, float *R)
{
    float *rv = eb_rvb[eb_cur], *ml = eb_mxl[eb_cur], *mr = eb_mxr[eb_cur];
    for (int i = 0; i < BLOCK; i++) eb_l[i] = eb_r[i] = eb_sl[i] = eb_sr[i] = rv[i] = 0.0f;
    reels_mix(e->reels, eb_l, eb_r, eb_sl, eb_sr, rv, BLOCK);
    if (bk_ready) for (int i = 0; i < BLOCK; i++) {      /* (Unari's timing test: the bank, dry and into the reverb) */
        const float bl = bk_out[0][0][i] + bk_out[1][0][i], br = bk_out[0][1][i] + bk_out[1][1][i];
        eb_l[i] += bl; eb_r[i] += br; eb_sl[i] += 0.2f * bl; eb_sr[i] += 0.2f * br; rv[i] += 0.4f * (bl + br);
    }
    chorus_block(&e->chorus, eb_l, eb_r, BLOCK);
    for (int i = 0; i < BLOCK; i++) {
        e->echo_now += (e->m.echo - e->echo_now) * 0.005f;   /* (no zipper) */
        const float sg = e->echo_now * e->brake_now;    /* (BRAKE: nothing new into the echoes as they are emptied) */
        eb_sl[i] *= sg; eb_sr[i] *= sg;
    }
    if (e->in_send > 0.0f || e->in_rev > 0.0f) {         /* USB IN: the outside input, its lows cut (one pole), sent */
        for (int i = 0; i < BLOCK; i++) {
            float ix = e->in_l[i], iy = e->in_r[i];
            if (e->in_hp > 0.0f) {
                e->in_hy[0] += e->in_hp * (ix - e->in_hy[0]); ix -= e->in_hy[0];
                e->in_hy[1] += e->in_hp * (iy - e->in_hy[1]); iy -= e->in_hy[1];
            }
            eb_sl[i] += ix * e->in_send; eb_sr[i] += iy * e->in_send;
            rv[i] += e->in_rev * 0.5f * (ix + iy);
        }
    }
    delay_block(&e->delay, eb_sl, eb_sr, eb_dl, eb_dr, BLOCK);
    const float rvl = e->m.rv_level, wet = e->m.wet, rw = 0.5f * e->m.rv_wet, master = e->m.master;
    for (int i = 0; i < BLOCK; i++) {
        e->brake_now += (e->m.brake - e->brake_now) * 0.004f;   /* BRAKE: the deck's sound fades as it slows */
        const float bk = e->brake_now;
        rv[i] = bk * (rv[i] + rw * (eb_dl[i] + eb_dr[i]));
        ml[i] = (bk * (eb_l[i] + eb_dl[i] * wet) + eb_wl[i] * rvl) * master;  /* (eb_wl, eb_wr: the reverb of the last block's send) */
        mr[i] = (bk * (eb_r[i] + eb_dr[i] * wet) + eb_wr[i] * rvl) * master;
        L[i] = eb_mxl[eb_cur ^ 1][i]; R[i] = eb_mxr[eb_cur ^ 1][i];     /* out: the last block's mix, through the tape */
    }
    eb_cur ^= 1;
}

SW_HOT void engine_block(Engine *e, float *L, float *R)
{
    reels_prep(e->reels);
    if (e->reels->sounding || e->reels->dr_any) reels_voices(e->reels, 0, 1);
    engine_side(e);
    engine_main(e, L, R);
}
