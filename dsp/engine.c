/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the signal path. */
#include "engine.h"

void engine_init(Engine *e, int16_t *pool, int pool_samples)
{
    memset(e, 0, sizeof *e);
    chord_init(&e->chord);
    chorus_init(&e->chorus);
    delay_init(&e->delay, pool, pool_samples);
    reverb_init(&e->reverb);
    tape_init(&e->tape);
    drums_init(&e->drums);
    bass_init(&e->bass);
    pad_init(&e->pad);
    e->m = (MixParams){ .dry = 0.8f, .send = 0.5f, .wet = 2.4f, .rv_dry = 0.15f, .rv_wet = 0.35f, .rv_level = 0.6f, .master = 3.5f };
}

void engine_stab(Engine *e, int root, float vel)
{
    e->throw_g = e->throw_armed ? 1.0f : 0.0f;          /* a throw lasts this stab, until the next */
    e->throw_armed = 0;
    chord_on(&e->chord, root, vel);
}

void engine_release(Engine *e) { chord_off(&e->chord); }
void engine_throw(Engine *e) { e->throw_armed = 1; }

SW_HOT void engine_post(Engine *e, float *cl, float *cr, float *L, float *R)
{
    /* the block's buffers, static: on the FM-1 this runs in the audio interrupt, on its small stack */
    static float sl[BLOCK], sr[BLOCK], dl[BLOCK], dr[BLOCK], rv[BLOCK], pv[BLOCK], wl[BLOCK], wr[BLOCK], ql[BLOCK], qr[BLOCK], xl[BLOCK], xr[BLOCK];
    for (int i = 0; i < BLOCK; i++) { wl[i] = 0.0f; wr[i] = 0.0f; ql[i] = 0.0f; qr[i] = 0.0f; xl[i] = 0.0f; xr[i] = 0.0f; pv[i] = 0.0f; }
    drums_block(&e->drums, ql, qr, xl, xr, BLOCK);     /* (xl, xr: the drums' sends, into the echoes below) */
    if (e->drums.kick_hit) { e->drums.kick_hit = 0; bass_duck(&e->bass); }   /* the bass dips under each kick */
    bass_block(&e->bass, ql, qr, BLOCK);
    for (int k = 0; k < VOICES; k++)                    /* a chord still held (HAND: a key down): the pad keeps on */
        if (e->chord.v[k].on && !e->chord.v[k].choke && e->chord.v[k].amp.stage > 0 && e->chord.v[k].amp.stage < 3) { pad_hold(&e->pad); break; }
    pad_block(&e->pad, ql, qr, pv, BLOCK);             /* (pv: its send into the reverb, below) */
    chorus_block(&e->chorus, cl, cr, BLOCK);
    const ChordBlock *lb = &e->chord.blk;               /* MOVE / MOVE 2 on the echoes and the reverb (chord_prep's, this block) */
    float target = fm_maxf(clampf(e->m.send + 0.5f * lb->send_lfo, 0.0f, 1.0f), e->throw_g);
    for (int i = 0; i < BLOCK; i++) {
        e->send_now += (target - e->send_now) * 0.02f;   /* no zipper on the send */
        sl[i] = cl[i] * e->send_now + xl[i]; sr[i] = cr[i] * e->send_now + xr[i];
    }
    if (e->in_send > 0.0f || e->in_rev > 0.0f) {         /* USB IN: the outside input, its lows cut (one pole), sent */
        for (int i = 0; i < BLOCK; i++) {
            float xl = e->in_l[i], xr = e->in_r[i];
            if (e->in_hp > 0.0f) {
                e->in_hy[0] += e->in_hp * (xl - e->in_hy[0]); xl -= e->in_hy[0];
                e->in_hy[1] += e->in_hp * (xr - e->in_hy[1]); xr -= e->in_hy[1];
            }
            e->in_l[i] = xl; e->in_r[i] = xr;
            sl[i] += xl * e->in_send; sr[i] += xr * e->in_send;
        }
    }
    if (lb->fb_lfo != 0.0f || lb->ecut_lfo != 0.0f || lb->ereso_lfo != 0.0f) {   /* the knobs' values kept, moved for this block */
        DelayParams *dp = &e->delay.p;
        float fb[LINES], cut = dp->cutoff, reso = dp->reso, top = e->fb_top > 0.0f ? e->fb_top : 1.1f;
        for (int i = 0; i < LINES; i++) { fb[i] = dp->l[i].fb; dp->l[i].fb = clampf(fb[i] + 0.35f * lb->fb_lfo, 0.0f, fm_maxf(fb[i], top)); }
        dp->cutoff = cut * fm_exp2f(2.0f * lb->ecut_lfo);   /* (+-2 octaves) */
        dp->reso = clampf(reso + 0.5f * lb->ereso_lfo, 0.0f, 1.0f);
        delay_block(&e->delay, sl, sr, dl, dr, BLOCK);
        for (int i = 0; i < LINES; i++) dp->l[i].fb = fb[i];
        dp->cutoff = cut; dp->reso = reso;
    } else delay_block(&e->delay, sl, sr, dl, dr, BLOCK);
    for (int i = 0; i < BLOCK; i++) {
        rv[i] = e->m.rv_dry * 0.5f * (cl[i] + cr[i]) + e->m.rv_wet * 0.5f * (dl[i] + dr[i]) + e->in_rev * 0.5f * (e->in_l[i] + e->in_r[i]) + pv[i];
        dl[i] *= e->m.wet; dr[i] *= e->m.wet;
        L[i] = e->m.dry * cl[i] + dl[i];
        R[i] = e->m.dry * cr[i] + dr[i];
    }
    reverb_block(&e->reverb, rv, wl, wr, BLOCK);
    float rvl = clampf(e->m.rv_level + 0.6f * lb->rev_lfo, 0.0f, 1.2f);
    for (int i = 0; i < BLOCK; i++) {
        L[i] = (L[i] + wl[i] * rvl + ql[i]) * e->m.master;
        R[i] = (R[i] + wr[i] * rvl + qr[i]) * e->m.master;
    }
    tape_block(&e->tape, L, R, BLOCK);
}

SW_HOT void engine_block(Engine *e, float *L, float *R)
{
    static float cl[BLOCK], cr[BLOCK];
    for (int i = 0; i < BLOCK; i++) { cl[i] = 0.0f; cr[i] = 0.0f; }
    chord_block(&e->chord, cl, cr, BLOCK);
    engine_post(e, cl, cr, L, R);
}
