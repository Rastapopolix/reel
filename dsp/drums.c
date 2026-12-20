/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the drums (drums.h). */
#include "drums.h"

static const float DR_HZ[DR_N] = {48.0f, 185.0f, 0.0f, 820.0f};   /* each voice's pitch at TUNE 0 (HATS: none) */
static const float DR_PAN[DR_N] = {0.0f, 0.05f, 0.35f, -0.35f};
/* SNARE's sounds: the tone's pitch (Hz), its upper partial (a ratio, and its level), the tone's decay (s), the strike's
 * pitch drop, then the noise: level, decay (s), and how bright (the high-pass's coefficient). All short: under 0.12 s */
typedef struct { float hz, r2, t2, dec, drop, nz, ndec, nb; } SnareKind;
static const SnareKind SN[SN_TYPES] = {
    {1650.0f, 2.41f, 0.30f, 0.045f, 0.08f, 0.40f, 0.003f, 0.50f},   /* BLOCK: a high wood block */
    { 820.0f, 2.32f, 0.35f, 0.060f, 0.08f, 0.35f, 0.003f, 0.40f},   /* WOOD: a low one */
    {2450.0f, 1.00f, 0.00f, 0.070f, 0.00f, 0.25f, 0.0015f, 0.50f},  /* CLAVE: one bright ring */
    { 390.0f, 4.30f, 0.70f, 0.040f, 0.20f, 0.60f, 0.006f, 0.35f},   /* STICK: a cross-stick, body and ring */
    { 470.0f, 3.60f, 0.60f, 0.028f, 0.30f, 0.90f, 0.009f, 0.30f},   /* RIM: a rimshot, the crack in front */
    { 200.0f, 1.52f, 0.50f, 0.050f, 0.50f, 1.00f, 0.110f, 0.25f},   /* SNARE: a tight, snappy snare */
};

/* KICK's sounds: pitch (Hz), the fall's height (x the pitch) and time (s), the click, the decay (x DECAY), a low-pass
 * (Hz, 0: none) and the drive (tanh's gain, 1: none). THUMP and SOFT low-passed, DUB the first kick, then harder */
typedef struct { float hz, drop, dt, click, dec, lp, drv; } KickKind;
static const KickKind KK[KK_TYPES] = {
    {45.0f, 1.2f, 0.035f, 0.00f, 1.25f,  95.0f, 1.0f},    /* THUMP: low-passed, felt more than heard */
    {48.0f, 1.8f, 0.030f, 0.15f, 1.10f, 220.0f, 1.0f},    /* SOFT: rounder, a little attack */
    {48.0f, 2.5f, 0.025f, 0.60f, 1.00f,   0.0f, 1.0f},    /* DUB: the first kick */
    {52.0f, 3.5f, 0.018f, 0.80f, 0.80f,   0.0f, 1.6f},    /* PUNCH: tighter, a little pushed */
    {50.0f, 3.0f, 0.025f, 0.70f, 1.10f,   0.0f, 4.0f},    /* DRIVEN: saturated */
    {47.0f, 4.0f, 0.030f, 1.00f, 1.50f, 6000.0f, 9.0f},   /* HARD: driven hard, long (dub techno), its fizz cut */
};
/* PERC's: the shape as KIT's TUNE/DECAY would make it (semitones, x DECAY); SHAKER: noise, band-passed, a soft onset */
static const float PC_TUNE[PC_TYPES] = {6.0f, 0.0f, -5.0f, -11.0f, 0.0f}, PC_DEC[PC_TYPES] = {0.55f, 1.0f, 1.5f, 2.6f, 0.6f};

void drums_init(Drums *d)
{
    *d = (Drums){0};
    d->rng.s = 0x6C078965u;
    d->level = 0.4f;
    d->sn = SN_RIM; d->kk = KK_DUB; d->pc = PC_WOOD;
    d->p[DR_KICK] = (DrumParams){0.0f, 0.45f, 0.9f};
    d->p[DR_SNARE] = (DrumParams){0.0f, 0.18f, 0.6f};
    d->p[DR_HATS] = (DrumParams){0.0f, 0.05f, 0.35f};
    d->p[DR_PERC] = (DrumParams){0.0f, 0.12f, 0.45f};
}

void drums_hit(Drums *d, int k, float vel)
{
    if (k < 0 || k >= DR_N) return;
    DrumVoice *v = &d->v[k];
    const DrumParams *p = &d->p[k];
    float hz = DR_HZ[k] * fm_exp2f(p->tune * (1.0f / 12.0f)), dec = fm_maxf(p->decay, 0.005f);
    v->on = 1;
    v->vel = vel * p->level;
    if (k == DR_KICK && v->vel > 0.0f) d->kick_hit = 1;
    v->sg = -1.0f;
    if (k == DR_SNARE && d->throw_armed) { v->sg = 1.0f; d->throw_armed = 0; }   /* a throw: this hit alone */
    v->spr = k == DR_SNARE && d->spring_armed;
    if (v->spr) d->spring_armed = 0;                     /* THROW TO SPRING: this hit alone into the spring */
    v->amp = 1.0f;
    v->ka = fm_expf(-6.9f / (dec * SR));                   /* -60 dB in DECAY */
    v->dp = hz / SR;
    switch (k) {
    case DR_KICK: {                                       /* a fall in pitch, a click; low-passed or driven */
        const KickKind *q = &KK[d->kk < 0 || d->kk >= KK_TYPES ? KK_DUB : d->kk];
        v->dp = q->hz * fm_exp2f(p->tune * (1.0f / 12.0f)) / SR;
        v->ka = fm_expf(-6.9f / (dec * q->dec * SR));
        v->ph = 0.0f; v->pe = q->drop; v->kp = fm_expf(-1.0f / (q->dt * SR));
        v->ne = q->click; v->kn = fm_expf(-1.0f / (0.002f * SR));
        v->kl = q->lp > 0.0f ? onepole(q->lp, SR) : 0.0f; v->lp = 0.0f; v->lp2 = 0.0f;
        v->drv = q->drv; v->dn = q->drv > 1.0f ? 1.0f / tanh_a(q->drv) : 1.0f;   /* (its peak as the undriven kick's) */
        if (q->lp > 0.0f && q->lp < 1000.0f) v->dn = 1.0f + 120.0f / q->lp;   /* (low-passed: its level made up) */
        break;
    }
    case DR_SNARE: {                                      /* SN: a tone (two partials) and a burst of noise */
        const SnareKind *q = &SN[d->sn < 0 || d->sn >= SN_TYPES ? SN_RIM : d->sn];
        v->dp = q->hz * fm_exp2f(p->tune * (1.0f / 12.0f)) / SR;
        v->ph = 0.0f; v->ph2 = 0.0f; v->dp2 = q->r2 * v->dp; v->t2 = q->t2;
        v->ka = fm_expf(-6.9f / (q->dec * SR));
        v->pe = q->drop; v->kp = fm_expf(-1.0f / (0.004f * SR));
        v->ne = q->nz; v->kn = fm_expf(-6.9f / (q->ndec * SR)); v->lp = q->nb;
        break;
    }
    case DR_HATS:                                         /* TUNE moves the high-pass */
        v->dp = clampf(6500.0f * fm_exp2f(p->tune * (1.0f / 12.0f)), 2000.0f, 14000.0f);
        v->dp = onepole(v->dp, SR);
        v->ne = 1.0f; v->kn = v->ka;
        break;
    default: {                                            /* PERC: two partials, the upper shorter; or the shaker */
        int c = d->pc < 0 || d->pc >= PC_TYPES ? PC_WOOD : d->pc;
        float pd = dec * PC_DEC[c];
        v->dp = DR_HZ[DR_PERC] * fm_exp2f((p->tune + PC_TUNE[c]) * (1.0f / 12.0f)) / SR;
        v->ka = fm_expf(-6.9f / (pd * SR));
        if (c == PC_SHAKER) {                             /* noise 4-11 kHz; in over ~10 ms (the beads' throw) */
            v->ph = 0.0f; v->dp = 1.0f / (0.010f * SR);
            v->kl = onepole(4000.0f, SR); v->kp = onepole(11000.0f, SR); v->hp1 = 0.0f; v->lp = 0.0f;
            v->ne = 1.0f;
        } else {
            v->ph = 0.0f; v->ph2 = 0.0f; v->dp2 = 2.76f * v->dp;
            v->pe = 0.6f; v->kp = fm_expf(-6.9f / (0.3f * pd * SR)); v->ne = 0.0f;
        }
        break;
    }
    }
}

/* a sine from a phase 0..1, parabolic (enough for drums: no table, no sinf) */
SW_INLINE float dr_sin(float ph)
{
    float x = ph < 0.5f ? ph * 4.0f - 1.0f : 3.0f - ph * 4.0f;   /* triangle -1..1 */
    return x * (1.5f - 0.5f * x * x);                             /* shaped towards a sine */
}

void drums_throw(Drums *d) { d->throw_armed = 1; }
void drums_spring(Drums *d) { d->spring_armed = 1; }

SW_HOT void drums_block(Drums *d, float *L, float *R, float *XL, float *XR, int n)
{
    for (int k = 0; k < DR_N; k++) {
        DrumVoice *v = &d->v[k];
        if (!v->on) continue;
        float g = v->vel * d->level, pl = 0.5f * (1.0f - DR_PAN[k]), pr = 0.5f * (1.0f + DR_PAN[k]);
        float s = XL ? (v->sg >= 0.0f ? v->sg : d->send[k]) : 0.0f, sl = s * pl, sr = s * pr;   /* (into the echoes) */
        for (int i = 0; i < n; i++) {
            float y;
            switch (k) {
            case DR_KICK: {
                v->ph += v->dp * (1.0f + v->pe); if (v->ph >= 1.0f) v->ph -= 1.0f;
                v->pe *= v->kp;
                y = dr_sin(v->ph) * v->amp + rng_f(&d->rng) * v->ne * 0.3f;
                v->ne *= v->kn;
                if (v->drv > 1.0f) y = tanh_a(v->drv * y);
                if (v->kl > 0.0f) { v->lp += v->kl * (y - v->lp); v->lp2 += v->kl * (v->lp - v->lp2); y = v->lp2; }   /* (12 dB/oct) */
                y *= v->dn;
                break;
            }
            case DR_SNARE: {
                float bend = 1.0f + v->pe; v->pe *= v->kp;
                v->ph += v->dp * bend; if (v->ph >= 1.0f) v->ph -= 1.0f;
                v->ph2 += v->dp2 * bend; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                float nz = rng_f(&d->rng);
                v->hp1 += v->lp * (nz - v->hp1);                   /* noise minus its lows */
                y = 0.8f * (dr_sin(v->ph) + v->t2 * dr_sin(v->ph2)) * v->amp + 0.8f * (nz - v->hp1) * v->ne;
                v->ne *= v->kn;
                break;
            }
            case DR_HATS: {
                float nz = rng_f(&d->rng);
                v->hp1 += v->dp * (nz - v->hp1);                 /* two high-passes */
                float h = nz - v->hp1;
                v->hp2 += v->dp * (h - v->hp2);
                y = (h - v->hp2) * v->amp;
                break;
            }
            default: {
                if (v->ne > 0.0f) {                       /* SHAKER: band-passed noise, its onset ramped */
                    float nz = rng_f(&d->rng);
                    v->hp1 += v->kl * (nz - v->hp1);
                    v->lp += v->kp * ((nz - v->hp1) - v->lp);
                    if (v->ph < 1.0f) v->ph += v->dp;
                    y = 1.6f * v->lp * v->amp * fm_minf(v->ph, 1.0f);
                    break;
                }
                v->ph += v->dp; if (v->ph >= 1.0f) v->ph -= 1.0f;
                v->ph2 += v->dp2; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                y = (dr_sin(v->ph) * v->amp + dr_sin(v->ph2) * v->pe);
                v->pe *= v->kp;
                break;
            }
            }
            v->amp *= v->ka;
            y *= g;
            L[i] += y * pl; R[i] += y * pr;
            if (s > 0.0f) { XL[i] += y * sl; XR[i] += y * sr; }
            if (v->spr && d->thrown) d->thrown[i] += y;   /* (THROW TO SPRING: into the spring) */
        }
        /* the falls that never end by themselves (the click, the pitch's drop) go to 0 under -120 dB: left to fall they
         * reach denormals, each sample of which costs the FPU many times a normal one (the kick: 20 x, for most of its
         * tail; Theo's overload on the bar's top, with the loop's 16ths 1 and 9 kicked) */
        if (v->ne < 1e-6f) v->ne = 0.0f;
        if (v->pe < 1e-6f && v->pe > -1e-6f) v->pe = 0.0f;
        if (v->amp < 0.0005f && (k != DR_SNARE || v->ne < 0.0005f)) v->on = 0;   /* -66 dB: done */
    }
}
