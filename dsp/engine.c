/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the signal path. */
#include "engine.h"
#ifndef EP_AT                                           /* (the probe build times each part; here: nothing) */
#define EP_AT() ((void)0)
#define EP_ADD(k) ((void)0)
#endif

static Reels eb_reels SW_POOL;                          /* (the reels' voices: 3 KB, too many for the main RAM) */
void engine_init(Engine *e, int16_t *pool, int pool_samples)
{
    memset(e, 0, sizeof *e);
    chord_init(&e->chord);
    chorus_init(&e->chorus);
    delay_init(&e->delay, pool, pool_samples);
    reverb_init(&e->reverb);
    spring_init(&e->spring);
    tape_init(&e->tape);
    drums_init(&e->drums);
    bass_init(&e->bass);
    pad_init(&e->pad);
    e->reels = &eb_reels; reels_init(e->reels);
    e->m = (MixParams){ .dry = 0.8f, .send = 0.5f, .wet = 2.4f, .rv_dry = 0.15f, .rv_wet = 0.35f, .rv_level = 0.6f, .master = 3.5f, .brake = 1.0f };
    e->brake_now = 1.0f;
}

void engine_stab(Engine *e, int root, float vel)
{
    e->m.brake = 1.0f;                                  /* (after a BRAKE: the dry parts back with the next stab) */
    e->throw_g = e->throw_armed ? 1.0f : 0.0f;          /* a throw lasts this stab, until the next */
    e->throw_armed = 0;
    chord_on(&e->chord, root, vel);
}

void engine_release(Engine *e) { chord_off(&e->chord); }
void engine_throw(Engine *e) { e->throw_armed = 1; }

/* The signal path a block, in two parts, so the FM-1's second core can take one (Theo: past 100 % with the echoes held
 * and CRUSH, DROP, HALO or FOLD up, while CPU1 sat nearly idle):
 *   engine_side: what needs nothing from this block's stab: the drums, the bass, the pad; the reverb of the LAST block's
 *     send, and the tape and limiter over the LAST block's mix. On CPU1, beside its share of the voices.
 *   engine_main: the chorus, the echoes, this block's reverb send and mix. On CPU0, after the voices are summed.
 * So the reverb comes a block late (0.7 ms, inside its own build-up) and the whole output a block later (0.7 ms more
 * latency; MIDI to sound was 5.8 ms). engine_post runs the two in turn: the PC's path, and the FM-1's without CPU1. */
static float eb_sl[BLOCK], eb_sr[BLOCK], eb_dl[BLOCK], eb_dr[BLOCK], eb_pv[BLOCK], eb_wl[BLOCK], eb_wr[BLOCK], eb_ql[BLOCK], eb_qr[BLOCK], eb_xl[BLOCK], eb_xr[BLOCK];
static float eb_sp[BLOCK] SW_POOL;                       /* (a thrown hit, for SPRING: zeroed each block) */
static float eb_rvb[2][BLOCK], eb_mxl[2][BLOCK], eb_mxr[2][BLOCK];   /* the reverb's send and the mix: this block's, the last's */
static int eb_cur;                                          /* (which of them is this block's) */

SW_HOT int engine_held(const Engine *e)                  /* a chord still held (HAND: a key down): the pad keeps on */
{
    for (int k = 0; k < VOICES; k++)
        if (e->chord.v[k].on && !e->chord.v[k].choke && e->chord.v[k].amp.stage > 0 && e->chord.v[k].amp.stage < 3) return 1;
    return 0;
}

SW_HOT void engine_side(Engine *e, int held)
{
    EP_AT();
    for (int i = 0; i < BLOCK; i++) { eb_wl[i] = 0.0f; eb_wr[i] = 0.0f; eb_ql[i] = 0.0f; eb_qr[i] = 0.0f; eb_xl[i] = 0.0f; eb_xr[i] = 0.0f; eb_pv[i] = 0.0f; }
    for (int i = 0; i < BLOCK; i++) eb_sp[i] = 0.0f;
    e->drums.thrown = eb_sp;
    drums_block(&e->drums, eb_ql, eb_qr, eb_xl, eb_xr, BLOCK);     /* (eb_xl, eb_xr: the drums' sends, into the echoes) */
    EP_ADD(EP_DRUMS);
    if (e->drums.kick_hit) { e->drums.kick_hit = 0; e->bass.duck_to = 1.0f; }   /* the bass dips under each kick (bass_duck) */
    bass_block(&e->bass, eb_ql, eb_qr, BLOCK);
    EP_ADD(EP_BASS);
    if (held) pad_hold(&e->pad);
    {   /* PAD DUCK's sidechain: the kick's level now, as a share of its hit's (0 when no kick sounds) */
        const DrumVoice *k = &e->drums.v[DR_KICK];
        e->pad.sc = k->on && k->vel > 0.0f ? k->amp / k->vel : 0.0f;
    }
    pad_block(&e->pad, eb_ql, eb_qr, eb_pv, BLOCK);             /* (eb_pv: its send into the reverb) */
    EP_ADD(EP_PAD);
    spring_block(&e->spring, eb_sp, eb_ql, eb_qr, eb_pv, BLOCK);   /* SPRING: the thrown snare (nothing once rung out) */
    reverb_block(&e->reverb, eb_rvb[eb_cur ^ 1], eb_wl, eb_wr, BLOCK);   /* the last block's send */
    EP_ADD(EP_REVERB);
    tape_block(&e->tape, eb_mxl[eb_cur ^ 1], eb_mxr[eb_cur ^ 1], BLOCK); /* the last block's mix, in place */
    EP_ADD(EP_TAPE);
}

SW_HOT void engine_side_lost(void)                       /* (a stalled CPU1: its block left out, once) */
{
    for (int i = 0; i < BLOCK; i++) { eb_wl[i] = 0.0f; eb_wr[i] = 0.0f; eb_ql[i] = 0.0f; eb_qr[i] = 0.0f; eb_xl[i] = 0.0f; eb_xr[i] = 0.0f; eb_pv[i] = 0.0f;
                                      eb_mxl[eb_cur ^ 1][i] = 0.0f; eb_mxr[eb_cur ^ 1][i] = 0.0f; }
}

SW_HOT void engine_main(Engine *e, float *cl, float *cr, float *L, float *R)
{
    EP_AT();
    float *rv = eb_rvb[eb_cur], *ml = eb_mxl[eb_cur], *mr = eb_mxr[eb_cur];
    reels_mix(e->reels, eb_ql, eb_qr, eb_pv, BLOCK);    /* Reel: the reels' notes, both cores' voices (reels_voices) summed */
    chorus_block(&e->chorus, cl, cr, BLOCK);
    EP_ADD(EP_CHORUS);
    const ChordBlock *lb = &e->chord.blk;               /* MOVE / MOVE 2 on the echoes and the reverb (chord_prep's, this block) */
    float target = fm_maxf(clampf(e->m.send + 0.5f * lb->send_lfo, 0.0f, 1.0f), e->throw_g);
    for (int i = 0; i < BLOCK; i++) {
        e->send_now += (target - e->send_now) * 0.02f;   /* no zipper on the send */
        eb_sl[i] = cl[i] * e->send_now + eb_xl[i]; eb_sr[i] = cr[i] * e->send_now + eb_xr[i];
    }
    if (e->in_send > 0.0f || e->in_rev > 0.0f) {         /* USB IN: the outside input, its lows cut (one pole), sent */
        for (int i = 0; i < BLOCK; i++) {
            float ix = e->in_l[i], iy = e->in_r[i];
            if (e->in_hp > 0.0f) {
                e->in_hy[0] += e->in_hp * (ix - e->in_hy[0]); ix -= e->in_hy[0];
                e->in_hy[1] += e->in_hp * (iy - e->in_hy[1]); iy -= e->in_hy[1];
            }
            e->in_l[i] = ix; e->in_r[i] = iy;
            eb_sl[i] += ix * e->in_send; eb_sr[i] += iy * e->in_send;
        }
    }
    if (lb->fb_lfo != 0.0f || lb->ecut_lfo != 0.0f || lb->ereso_lfo != 0.0f) {   /* the knobs' values kept, moved for this block */
        DelayParams *dp = &e->delay.p;
        float fb[LINES], cut = dp->cutoff, reso = dp->reso, top = e->fb_top > 0.0f ? e->fb_top : 1.1f;
        for (int i = 0; i < LINES; i++) { fb[i] = dp->l[i].fb; dp->l[i].fb = clampf(fb[i] + 0.35f * lb->fb_lfo, 0.0f, fm_maxf(fb[i], top)); }
        dp->cutoff = cut * fm_exp2f(2.0f * lb->ecut_lfo);   /* (+-2 octaves) */
        dp->reso = clampf(reso + 0.5f * lb->ereso_lfo, 0.0f, 1.0f);
        delay_block(&e->delay, eb_sl, eb_sr, eb_dl, eb_dr, BLOCK);
        for (int i = 0; i < LINES; i++) dp->l[i].fb = fb[i];
        dp->cutoff = cut; dp->reso = reso;
    } else delay_block(&e->delay, eb_sl, eb_sr, eb_dl, eb_dr, BLOCK);
    EP_ADD(EP_ECHO);
    float rvl = clampf(e->m.rv_level + 0.6f * lb->rev_lfo, 0.0f, 1.2f);
    for (int i = 0; i < BLOCK; i++) {
        e->brake_now += (e->m.brake - e->brake_now) * 0.004f;   /* BRAKE: the dry parts fade as the echoes slow */
        const float bk = e->brake_now, dry = e->m.dry * bk;
        rv[i] = bk * (e->m.rv_dry * 0.5f * (cl[i] + cr[i]) + eb_pv[i]) + e->m.rv_wet * 0.5f * (eb_dl[i] + eb_dr[i]) + e->in_rev * 0.5f * (e->in_l[i] + e->in_r[i]);
        float a = dry * cl[i] + eb_dl[i] * e->m.wet, b = dry * cr[i] + eb_dr[i] * e->m.wet;
        ml[i] = (a + eb_wl[i] * rvl + bk * eb_ql[i]) * e->m.master;  /* (eb_wl, eb_wr: the reverb of the last block's send) */
        mr[i] = (b + eb_wr[i] * rvl + bk * eb_qr[i]) * e->m.master;
        L[i] = eb_mxl[eb_cur ^ 1][i]; R[i] = eb_mxr[eb_cur ^ 1][i];     /* out: the last block's mix, through the tape */
    }
    eb_cur ^= 1;
}

SW_HOT void engine_post(Engine *e, float *cl, float *cr, float *L, float *R)
{
    reels_prep(e->reels); reels_voices(e->reels, 0, 1);   /* (one core: the reels' voices all here) */
    engine_side(e, engine_held(e));
    engine_main(e, cl, cr, L, R);
}

SW_HOT void engine_block(Engine *e, float *L, float *R)
{
    static float cl[BLOCK], cr[BLOCK];
    for (int i = 0; i < BLOCK; i++) { cl[i] = 0.0f; cr[i] = 0.0f; }
    chord_block(&e->chord, cl, cr, BLOCK);
    engine_post(e, cl, cr, L, R);
}
