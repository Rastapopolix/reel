/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the sub-bass (bass.h). */
#include "bass.h"

void bass_init(Bass *b)
{
    *b = (Bass){0};
    b->hz = b->hz_to = 55.0f;
    b->kg = 1.0f - fm_expf(-1.0f / (0.012f * SR));       /* the glide: ~12 ms */
}

void bass_note(Bass *b, int note, float vel, int hold)
{
    b->hold = hold;
    b->hz_to = 440.0f * fm_exp2f((float)(note - 69) * (1.0f / 12.0f));
    if (b->env < 0.01f) b->hz = b->hz_to;                 /* (from silence: no glide in) */
    b->gate = clampf(vel, 0.0f, 1.0f);
}

void bass_off(Bass *b) { b->gate = 0.0f; b->hold = 0; }
void bass_duck(Bass *b) { b->duck_to = 1.0f; }

/* the duck: as a sidechain compressor keyed by the kick, the line dips to -8 dB in 2 ms and comes back over ~100 ms, so
 * the two don't fight over the low end */
#define BS_DUCK 0.6f

SW_HOT void bass_block(Bass *b, float *L, float *R, int n)
{
    const float ka = 1.0f - fm_expf(-1.0f / (0.004f * SR)), kr = 1.0f - fm_expf(-1.0f / (0.03f * SR));
    const float t = clampf(b->tone, 0.0f, 1.0f), klp = 1.0f - fm_expf(-6.2831853f * 200.0f * fm_exp2f(2.6f * t) / SR);
    const float oct = 0.1f + 0.3f * t;
    const float kda = 1.0f - fm_expf(-1.0f / (0.002f * SR)), kdr = fm_expf(-1.0f / (0.06f * SR));
    if (b->gate <= 0.0f && b->env < 1e-5f) { b->env = 0.0f; b->duck = b->duck_to = 0.0f; return; }   /* idle: nothing */
    for (int i = 0; i < n; i++) {
        if (b->hold > 0 && --b->hold == 0) b->gate = 0.0f;   /* LENGTH: let go */
        b->hz += (b->hz_to - b->hz) * b->kg;
        b->ph += b->hz * (1.0f / SR);
        if (b->ph >= 1.0f) b->ph -= 1.0f;
        b->env += (b->gate - b->env) * (b->gate > b->env ? ka : kr);
        float s = fm_sinf(6.2831853f * b->ph), o = fm_sinf(12.566371f * b->ph);
        float x = s + oct * o;
        x = x * (1.5f - 0.5f * x * x * 0.44f);            /* a soft fold: a little weight above the fundamental */
        b->lp += (x - b->lp) * klp;
        b->duck += (b->duck_to - b->duck) * kda; b->duck_to *= kdr;
        float y = b->lp * b->env * b->level * (1.0f - BS_DUCK * b->duck);
        L[i] += y; R[i] += y;
    }
}
