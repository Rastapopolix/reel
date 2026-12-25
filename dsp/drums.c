/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the drums (drums.h). Soft Wax's sounds, at half its rate. */
#include "drums.h"

#define DRUM_GAIN 2.6f                                  /* (against RL_GAIN: the kit about as loud as a PAD chord, tests/drums_test.c) */
static const float DR_PAN[DR_N] = {0.0f, 0.05f, 0.35f, -0.35f}, DR_DEC[DR_N] = {0.45f, 0.18f, 0.05f, 0.12f};
/* SNARE's: Hz, the upper partial (ratio, level), decay (s), the strike's drop, noise: level, decay, high-pass (its coefficient) */
typedef struct { float hz, r2, t2, dec, drop, nz, ndec, nb; } SnareKind;
static const SnareKind SN[SN_TYPES] = {
    {1650.0f, 2.41f, 0.30f, 0.045f, 0.08f, 0.40f, 0.003f, 0.75f},
    { 820.0f, 2.32f, 0.35f, 0.060f, 0.08f, 0.35f, 0.003f, 0.64f},
    {2450.0f, 1.00f, 0.00f, 0.070f, 0.00f, 0.25f, 0.0015f, 0.75f},
    { 390.0f, 4.30f, 0.70f, 0.040f, 0.20f, 0.60f, 0.006f, 0.58f},
    { 470.0f, 3.60f, 0.60f, 0.028f, 0.30f, 0.90f, 0.009f, 0.51f},
    { 200.0f, 1.52f, 0.50f, 0.050f, 0.50f, 1.00f, 0.110f, 0.44f},
};
/* KICK's: Hz, the fall (x the pitch, s), the click, decay (x 0.45 s), low-pass (Hz, 0: none), drive (1: none) */
typedef struct { float hz, drop, dt, click, dec, lp, drv; } KickKind;
static const KickKind KK[KK_TYPES] = {
    {45.0f, 1.2f, 0.035f, 0.00f, 1.25f,   95.0f, 1.0f},
    {48.0f, 1.8f, 0.030f, 0.15f, 1.10f,  220.0f, 1.0f},
    {48.0f, 2.5f, 0.025f, 0.60f, 1.00f,    0.0f, 1.0f},
    {52.0f, 3.5f, 0.018f, 0.80f, 0.80f,    0.0f, 1.6f},
    {50.0f, 3.0f, 0.025f, 0.70f, 1.10f,    0.0f, 4.0f},
    {47.0f, 4.0f, 0.030f, 1.00f, 1.50f, 6000.0f, 9.0f},
};
static const float PC_TUNE[PC_TYPES] = {6.0f, 0.0f, -5.0f, -11.0f, 0.0f}, PC_DEC[PC_TYPES] = {0.55f, 1.0f, 1.5f, 2.6f, 0.6f};

void drums_hit(DrumKit *d, const DrumSet *s, int k, float vel, float rt)
{
    DrumVoice *v;
    float g, dec;
    if (k < 0 || k >= DR_N || vel <= 0.0f || s->level[k] <= 0.0f) return;
    v = &d->v[k];
    if (rt < 0.05f) rt = 0.05f;
    dec = DR_DEC[k] / rt;                                 /* (a slower tape: longer, as it is lower) */
    g = DRUM_GAIN * vel * s->level[k];
    v->l = 0.5f * (1.0f - DR_PAN[k]) * g; v->r = 0.5f * (1.0f + DR_PAN[k]) * g; v->x = 0.5f * g * s->send[k];
    v->amp = 1.0f; v->ph = v->ph2 = 0.0f; v->noise = 0;
    if (k == DR_KICK) {
        const KickKind *q = &KK[s->kk < 0 || s->kk >= KK_TYPES ? KK_DUB : s->kk];
        v->dp = (s->kick_hz > 0.0f ? s->kick_hz : q->hz) / DR;
        v->ka = fm_expf(-6.9f / (dec * q->dec * DR));
        v->pe = q->drop; v->kp = fm_expf(-1.0f / (q->dt * DR));
        v->ne = 0.3f * q->click; v->kn = fm_expf(-1.0f / (0.002f * DR));
        v->kl = q->lp > 0.0f ? onepole(q->lp, DR) : 0.0f; v->lp = v->lp2 = 0.0f;
        v->drv = q->drv; v->dn = q->drv > 1.0f ? 1.0f / tanh_a(q->drv) : 1.0f;
        if (q->lp > 0.0f && q->lp < 1000.0f) v->dn = 1.0f + 120.0f / q->lp;
    } else if (k == DR_SNARE) {
        const SnareKind *q = &SN[s->sn < 0 || s->sn >= SN_TYPES ? SN_RIM : s->sn];
        v->dp = q->hz / DR; v->dp2 = q->r2 * v->dp; v->t2 = q->t2;
        if (v->dp2 * rt * (1.0f + q->drop) > 0.45f) v->t2 = 0.0f;      /* (past what the rate holds: left out) */
        v->ka = fm_expf(-6.9f * rt / (q->dec * DR));
        v->pe = q->drop; v->kp = fm_expf(-1.0f / (0.004f * DR));
        v->ne = q->nz; v->kn = fm_expf(-6.9f * rt / (q->ndec * DR)); v->kl = q->nb;
    } else if (k == DR_HATS) {
        dec *= fm_exp2f(0.18f * s->hats);
        v->ka = fm_expf(-6.9f / (dec * DR));
        v->kl = onepole(clampf(6500.0f * rt * fm_exp2f(-0.8f / 12.0f * s->hats), 1500.0f, 9500.0f), DR);
    } else {
        int c = s->pc < 0 || s->pc >= PC_TYPES ? PC_WOOD : s->pc;
        dec *= PC_DEC[c];
        v->ka = fm_expf(-6.9f / (dec * DR));
        if (c == PC_SHAKER) {                             /* noise from 4 kHz, in over ~10 ms (the beads' throw) */
            v->noise = 1; v->dp = 1.0f / (0.010f * DR); v->kl = onepole(clampf(4000.0f * rt, 1000.0f, 9000.0f), DR); v->hp1 = 0.0f;
        } else {
            v->dp = 820.0f * fm_exp2f(PC_TUNE[c] * (1.0f / 12.0f)) / DR; v->dp2 = 2.76f * v->dp;
            v->pe = v->dp2 * rt > 0.45f ? 0.0f : 0.6f; v->kp = fm_expf(-6.9f / (0.3f * dec * DR));
        }
    }
    v->on = 1;
}
int drums_on(const DrumKit *d) { return d->v[0].on | d->v[1].on | d->v[2].on | d->v[3].on; }

SW_INLINE float dr_sin(float ph)                          /* (reels.c's rl_sin) */
{
    float x = ph < 0.5f ? ph * 4.0f - 1.0f : 3.0f - ph * 4.0f;
    return x * (1.5f - 0.5f * x * x);
}
#define DR_OUT(y) do { float o_ = (y); L[i] += o_ * vl; R[i] += o_ * vr; X[i] += o_ * vx; } while (0)
SW_HOT void drums_block(DrumKit *d, Rng *g, float rt, float *L, float *R, float *X, int n)   /* (one loop a voice, no tables: CPU1 runs it too) */
{
    int i;
    DrumVoice *v = &d->v[DR_KICK];
    if (v->on) {
        const float vl = v->l, vr = v->r, vx = v->x, dp = v->dp * rt;
        for (i = 0; i < n; i++) {
            float y;
            v->ph += dp * (1.0f + v->pe); if (v->ph >= 1.0f) v->ph -= 1.0f;
            v->pe *= v->kp;
            y = dr_sin(v->ph) * v->amp + rng_f(g) * v->ne;
            v->ne *= v->kn; v->amp *= v->ka;
            if (v->drv > 1.0f) y = tanh_a(v->drv * y);
            if (v->kl > 0.0f) { v->lp += v->kl * (y - v->lp); v->lp2 += v->kl * (v->lp - v->lp2); y = v->lp2; }
            DR_OUT(y * v->dn);
        }
    }
    v = &d->v[DR_SNARE];
    if (v->on) {
        const float vl = v->l, vr = v->r, vx = v->x, dp = v->dp * rt, dp2 = v->dp2 * rt;
        for (i = 0; i < n; i++) {
            float b = 1.0f + v->pe, z = rng_f(g);
            v->pe *= v->kp;
            v->ph += dp * b; if (v->ph >= 1.0f) v->ph -= 1.0f;
            v->ph2 += dp2 * b; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
            v->hp1 += v->kl * (z - v->hp1);
            DR_OUT(0.8f * ((dr_sin(v->ph) + v->t2 * dr_sin(v->ph2)) * v->amp + (z - v->hp1) * v->ne));
            v->ne *= v->kn; v->amp *= v->ka;
        }
    }
    v = &d->v[DR_HATS];
    if (v->on) {
        const float vl = v->l, vr = v->r, vx = v->x;
        for (i = 0; i < n; i++) {
            float z = rng_f(g), h;
            v->hp1 += v->kl * (z - v->hp1); h = z - v->hp1;
            v->hp2 += v->kl * (h - v->hp2);
            DR_OUT(1.6f * (h - v->hp2) * v->amp);         /* (half its band is past this rate: made up) */
            v->amp *= v->ka;
        }
    }
    v = &d->v[DR_PERC];
    if (v->on) {
        const float vl = v->l, vr = v->r, vx = v->x, dp = v->dp * rt, dp2 = v->dp2 * rt;
        if (v->noise) for (i = 0; i < n; i++) {
            float z = rng_f(g);
            v->hp1 += v->kl * (z - v->hp1);
            if (v->ph < 1.0f) v->ph += v->dp;
            DR_OUT(1.4f * (z - v->hp1) * v->amp * fm_minf(v->ph, 1.0f));
            v->amp *= v->ka;
        } else for (i = 0; i < n; i++) {
            v->ph += dp; if (v->ph >= 1.0f) v->ph -= 1.0f;
            v->ph2 += dp2; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
            DR_OUT(dr_sin(v->ph) * v->amp + dr_sin(v->ph2) * v->pe);
            v->pe *= v->kp; v->amp *= v->ka;
        }
    }
    for (i = 0; i < DR_N; i++) {                          /* (falls under -120 dB to 0: denormals are slow) */
        v = &d->v[i];
        if (!v->on) continue;
        if (v->ne < 1e-6f) v->ne = 0.0f;
        if (v->pe < 1e-6f) v->pe = 0.0f;
        if (v->amp < 0.0005f && (i != DR_SNARE || v->ne < 0.0005f)) v->on = 0;
    }
}
#undef DR_OUT
