/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the reels' voices (reels.h). */
#include "reels.h"

#define RL_GAIN 0.011f

void reels_init(Reels *r)
{
    int k;
    r->level = 0.8f; r->tone = 0.45f; r->send = 0.5f; r->att = 0.6f; r->rel = 2.5f;
    r->sound = RS_PAD; r->cap = 16; r->sounding = 0;
    for (k = 0; k < RL_V; k++) { RlVoice *v = &r->v[k]; v->env = v->gate = 0.0f; v->hold = 0; }
    r->lp[0][0] = r->lp[0][1] = r->lp[1][0] = r->lp[1][1] = 0.0f; r->y[0] = r->y[1] = 0.0f;
}

void reels_note(Reels *r, float note, float vel, float hold_s)
{
    int k, on = 0, free_k = -1, quiet = -1, tail = -1;
    for (k = 0; k < RL_V; k++) {                          /* (a note taken quickly counts no more: it is going) */
        RlVoice *v = &r->v[k];
        if (v->gate > 0.0f) { on++; if (quiet < 0 || v->env * v->vel < r->v[quiet].env * r->v[quiet].vel) quiet = k; }
        else if (v->env <= 0.0f) { if (free_k < 0) free_k = k; }
        else if (v->rel >= 0.5f) { on++; if (tail < 0 || v->env * v->vel < r->v[tail].env * r->v[tail].vel) tail = k; }
    }
    if (on >= r->cap) {                                   /* over VOICES (tails count: they cost the same): the quietest tail
                                                           * goes, quickly, else the quietest held note */
        int t = tail >= 0 ? tail : quiet;
        if (t >= 0) { r->v[t].gate = 0.0f; r->v[t].hold = 0; r->v[t].rel = 0.08f; }
    }
    if (free_k < 0) free_k = tail >= 0 ? tail : quiet;    /* (no room left at all: the quietest tail's place) */
    if (free_k < 0) return;
    RlVoice *v = &r->v[free_k];
    v->note = note; v->vel = vel; v->gate = 1.0f; v->rel = r->rel; v->idx = 1.0f;
    v->hold = (int)(hold_s * DR);
    v->ph[0] = 0.13f * (float)free_k; v->ph[0] -= (float)(int)v->ph[0]; v->ph[1] = 1.0f - v->ph[0];   /* (apart: no phasing at the start) */
    if (v->env <= 0.0f) { v->env = 0.0f; v->f[0] = v->f[1] = 0.0f; }
}

void reels_off(Reels *r) { for (int k = 0; k < RL_V; k++) { r->v[k].gate = 0.0f; r->v[k].hold = 0; } }

SW_INLINE float rl_saw(float ph, float dt)               /* a saw, its jump smoothed (polyBLEP) */
{
    float s = 2.0f * ph - 1.0f;
    if (ph < dt) { float t = ph / dt; s -= t + t - t * t - 1.0f; }
    else if (ph > 1.0f - dt) { float t = (ph - 1.0f) / dt; s -= t * t + t + t + 1.0f; }
    return s;
}
SW_INLINE float rl_sin(float ph)                          /* a sine from a phase 0..1 (a parabola, smoothed: -40 dB) */
{
    float x = ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph;      /* triangle -1..1 */
    float y = x * (1.5f - 0.5f * x * x);                  /* (cubic: close to a sine) */
    return y;
}

SW_HOT void reels_block(Reels *r, float *L, float *R, float *rv, int n)
{
    int k, i, on = 0;
    const int snd = r->sound;
    for (k = 0; k < RL_V; k++) {
        RlVoice *v = &r->v[k];
        if (v->gate <= 0.0f && v->env <= 0.0f) continue;
        on++;
        float f = mtof(v->note);
        if (snd == RS_PAD || snd == RS_FILTER) {
            v->inc[0] = f * 1.0035f * (1.0f / DR); v->inc[1] = f * 0.9965f * (1.0f / DR);
        } else {
            v->inc[0] = f * (1.0f / DR); v->inc[1] = f * (snd == RS_FM ? 2.0f : 1.0f) * (1.0f / DR);
        }
        if (v->inc[1] > 0.45f || v->inc[0] > 0.45f) v->inc[0] = v->inc[1] = 0.0f;
    }
    r->sounding = on;
    {   /* over VOICES (turned down while full): the quietest go quickly, tails first, till no more than VOICES are left */
        int over = 0;
        for (k = 0; k < RL_V; k++) { RlVoice *v = &r->v[k]; if ((v->gate > 0.0f || v->env > 0.0f) && (v->gate > 0.0f || v->rel >= 0.5f)) over++; }
        over -= r->cap;
        while (over-- > 0) {
            int t = -1, t_held = 1;
            for (k = 0; k < RL_V; k++) {
                RlVoice *v = &r->v[k];
                int held = v->gate > 0.0f;
                if (!held && (v->env <= 0.0f || v->rel < 0.5f)) continue;
                if (t < 0 || held < t_held || (held == t_held && v->env * v->vel < r->v[t].env * r->v[t].vel)) { t = k; t_held = held; }
            }
            if (t < 0) break;
            r->v[t].gate = 0.0f; r->v[t].hold = 0; r->v[t].rel = 0.08f;
        }
    }
    if (!on) { r->y[0] = r->y[1] = 0.0f; r->lp[0][0] = r->lp[0][1] = r->lp[1][0] = r->lp[1][1] = 0.0f; return; }
    const float ka = tc(r->att, DR), kidx = tc(1.2f, DR);
    const float kl = onepole(250.0f * fm_exp2f(4.0f * clampf(r->tone, 0.0f, 1.0f)), DR);
    const float g = RL_GAIN * r->level;
    const float kr_slow = tc(r->rel, DR), kr_fast = tc(0.08f, DR);   /* (two releases: a note's own, a taken note's quick one) */
    for (i = 0; i + 1 < n; i += 2) {
        float a = 0.0f, b = 0.0f;
        for (k = 0; k < RL_V; k++) {
            RlVoice *v = &r->v[k];
            if (v->gate <= 0.0f && v->env <= 0.0f) continue;
            if (v->gate > 0.0f && --v->hold <= 0) v->gate = 0.0f;
            if (v->gate > v->env) v->env += (v->gate - v->env) * ka;
            else v->env += (v->gate - 0.02f - v->env) * (v->rel < 0.5f ? kr_fast : kr_slow);
            if (v->env <= 0.0f) { v->env = 0.0f; continue; }
            float e = v->env * v->vel, s0, s1;
            switch (snd) {
            case RS_SINE:
                s0 = rl_sin(v->ph[0]); v->ph[0] += v->inc[0]; if (v->ph[0] >= 1.0f) v->ph[0] -= 1.0f;
                a += e * s0; b += e * s0; break;
            case RS_FM: {
                float m = rl_sin(v->ph[1]);
                float p = v->ph[0] + 0.35f * v->idx * m; p -= (float)(int)(p + 1.0f) - 1.0f;
                s0 = rl_sin(p);
                v->ph[0] += v->inc[0]; if (v->ph[0] >= 1.0f) v->ph[0] -= 1.0f;
                v->ph[1] += v->inc[1]; if (v->ph[1] >= 1.0f) v->ph[1] -= 1.0f;
                v->idx += (0.15f - v->idx) * kidx;
                a += e * s0; b += e * s0; break; }
            default:
                s0 = rl_saw(v->ph[0], v->inc[0]); s1 = rl_saw(v->ph[1], v->inc[1]);
                v->ph[0] += v->inc[0]; if (v->ph[0] >= 1.0f) v->ph[0] -= 1.0f;
                v->ph[1] += v->inc[1]; if (v->ph[1] >= 1.0f) v->ph[1] -= 1.0f;
                if (snd == RS_FILTER) {                   /* each note its own low-pass, opening with the note's level */
                    float kf = kl * (0.4f + 0.6f * v->env), x = 0.5f * (s0 + s1);
                    v->f[0] += (x - v->f[0]) * kf; v->f[1] += (v->f[0] - v->f[1]) * kf;
                    a += e * v->f[1] * 2.0f; b += e * v->f[1] * 2.0f;
                } else { a += e * (0.7f * s0 + 0.3f * s1); b += e * (0.3f * s0 + 0.7f * s1); }
            }
        }
        if (snd == RS_PAD) {
            r->lp[0][0] += (a - r->lp[0][0]) * kl; r->lp[0][1] += (r->lp[0][0] - r->lp[0][1]) * kl;
            r->lp[1][0] += (b - r->lp[1][0]) * kl; r->lp[1][1] += (r->lp[1][0] - r->lp[1][1]) * kl;
            a = r->lp[0][1]; b = r->lp[1][1];
        }
        float yl = a * g, yr = b * g;
        float ml = 0.5f * (r->y[0] + yl), mr = 0.5f * (r->y[1] + yr);
        L[i] += ml; R[i] += mr; L[i + 1] += yl; R[i + 1] += yr;
        rv[i] += r->send * 0.5f * (ml + mr); rv[i + 1] += r->send * 0.5f * (yl + yr);
        r->y[0] = yl; r->y[1] = yr;
    }
}
