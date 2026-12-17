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

void drums_init(Drums *d)
{
    *d = (Drums){0};
    d->rng.s = 0x6C078965u;
    d->level = 0.4f;
    d->sn = SN_RIM;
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
    v->amp = 1.0f;
    v->ka = fm_expf(-6.9f / (dec * SR));                   /* -60 dB in DECAY */
    v->dp = hz / SR;
    switch (k) {
    case DR_KICK:                                         /* a fall from ~3.5x the pitch in ~25 ms, a click */
        v->ph = 0.0f; v->pe = 2.5f; v->kp = fm_expf(-1.0f / (0.025f * SR));
        v->ne = 0.6f; v->kn = fm_expf(-1.0f / (0.002f * SR));
        break;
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
    default:                                              /* PERC: two partials, the upper shorter */
        v->ph = 0.0f; v->ph2 = 0.0f; v->dp2 = 2.76f * v->dp;
        v->pe = 0.6f; v->kp = fm_expf(-6.9f / (0.3f * dec * SR));
        break;
    }
}

/* a sine from a phase 0..1, parabolic (enough for drums: no table, no sinf) */
SW_INLINE float dr_sin(float ph)
{
    float x = ph < 0.5f ? ph * 4.0f - 1.0f : 3.0f - ph * 4.0f;   /* triangle -1..1 */
    return x * (1.5f - 0.5f * x * x);                             /* shaped towards a sine */
}

SW_HOT void drums_block(Drums *d, float *L, float *R, int n)
{
    for (int k = 0; k < DR_N; k++) {
        DrumVoice *v = &d->v[k];
        if (!v->on) continue;
        float g = v->vel * d->level, pl = 0.5f * (1.0f - DR_PAN[k]), pr = 0.5f * (1.0f + DR_PAN[k]);
        for (int i = 0; i < n; i++) {
            float y;
            switch (k) {
            case DR_KICK: {
                v->ph += v->dp * (1.0f + v->pe); if (v->ph >= 1.0f) v->ph -= 1.0f;
                v->pe *= v->kp;
                y = dr_sin(v->ph) * v->amp + rng_f(&d->rng) * v->ne * 0.3f;
                v->ne *= v->kn;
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
        }
        if (v->amp < 0.0005f && (k != DR_SNARE || v->ne < 0.0005f)) v->on = 0;   /* -66 dB: done */
    }
}
