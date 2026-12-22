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

int reels_note_at(Reels *r, float note, float vel, float hold_s, int sound, float pan, float bright)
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
    if (free_k < 0) return -1;
    RlVoice *v = &r->v[free_k];
    v->note = note; v->vel = vel; v->gate = 1.0f; v->rel = r->rel; v->idx = 1.0f;
    v->snd = sound >= 0 && sound < RS_COUNT ? sound : RS_PAD;
    v->br = bright < 0.0f ? 0.0f : bright > 1.0f ? 1.0f : bright;
    v->wd = 0.0f; v->wph = 0.37f * (float)free_k;      /* (no wow unless its reel is worn: the caller sets wd) */
    pan = pan < -1.0f ? -1.0f : pan > 1.0f ? 1.0f : pan;
    v->gl = pan > 0.0f ? 1.0f - pan : 1.0f; v->gr = pan < 0.0f ? 1.0f + pan : 1.0f;   /* (the middle: both full, as before) */
    v->hold = (int)(hold_s * DR);
    v->ph[0] = 0.13f * (float)free_k; v->ph[0] -= (float)(int)v->ph[0]; v->ph[1] = 1.0f - v->ph[0];   /* (apart: no phasing at the start) */
    if (v->env <= 0.0f) { v->env = 0.0f; v->f[0] = v->f[1] = 0.0f; }
    return free_k;
}

void reels_note(Reels *r, float note, float vel, float hold_s) { (void)reels_note_at(r, note, vel, hold_s, r->sound, 0.0f, 1.0f); }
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

SW_HOT void reels_prep(Reels *r)
{
    int k, on = 0;
    r->n_act = 0; r->done[0] = r->done[1] = 0;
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
    for (k = 0; k < RL_V; k++) {
        RlVoice *v = &r->v[k];
        if (v->gate <= 0.0f && v->env <= 0.0f) continue;
        r->act[r->n_act++] = k; on++;
        float f = mtof(v->note);
        if (v->wd > 0.0f) {                               /* WOW: a worn tape's pitch wavering as the note holds, a slow sway and a
                                                           * faster flutter on it (a block at a time: inaudible steps) */
            v->wph += 6.2831853f * 0.45f * (float)(2 * RL_HALF) / SR;
            if (v->wph > 6.2831853f) v->wph -= 6.2831853f;
            f *= 1.0f + 0.0578f * v->wd * (fm_sinf(v->wph) + 0.25f * fm_sinf(9.3f * v->wph));
        }
        const int snd = v->snd;
        if (snd == RS_PAD || snd == RS_FILTER) {
            v->inc[0] = f * 1.0035f * (1.0f / DR); v->inc[1] = f * 0.9965f * (1.0f / DR);
        } else {
            v->inc[0] = f * (1.0f / DR); v->inc[1] = f * (snd == RS_FM ? 2.0f : 1.0f) * (1.0f / DR);
        }
        if (v->inc[1] > 0.45f || v->inc[0] > 0.45f) v->inc[0] = v->inc[1] = 0.0f;
    }
    r->sounding = on;
    if (!on) return;
    r->ka = tc(r->att, DR); r->kidx = tc(1.2f, DR);
    r->kl = onepole(250.0f * fm_exp2f(4.0f * clampf(r->tone, 0.0f, 1.0f)), DR);
    r->kr_slow = tc(r->rel, DR); r->kr_fast = tc(0.08f, DR);   /* (two releases: a note's own, a taken note's quick one) */
}

/* one voice's block, its state in registers: the envelope, then the sound (one loop a sound: no choosing each sample) */
#define RL_ENV()                                                                                            \
    if (gate > 0.0f && --hold <= 0) gate = 0.0f;                                                            \
    if (gate > env) env += (gate - env) * ka; else env += (gate - 0.02f - env) * kr;                       \
    if (env <= 0.0f) { env = 0.0f; break; }                                                                 \
    const float e = env * vel;

SW_HOT void reels_voices(Reels *r, int part, int parts)
{
    float *A0 = r->a[part], *B0 = r->b[part], *C = r->c[part], *D = r->d[part];
    const float ka = r->ka, kidx = r->kidx, kl = r->kl;
    int j, q;
    for (j = 0; j < RL_HALF; j++) { A0[j] = 0.0f; B0[j] = 0.0f; C[j] = 0.0f; D[j] = 0.0f; }
    for (q = 0; q < r->n_act; q++) {
        int k = r->act[q];
        if (k % parts != part) continue;
        RlVoice *v = &r->v[k];
        float env = v->env, gate = v->gate, vel = v->vel, p0 = v->ph[0], p1 = v->ph[1];
        const float i0 = v->inc[0], i1 = v->inc[1], kr = v->rel < 0.5f ? r->kr_fast : r->kr_slow;
        int hold = v->hold;
        const int snd = v->snd;
        const float gl = v->gl, gr = v->gr;
        float *A = snd == RS_PAD ? C : A0, *B = snd == RS_PAD ? D : B0;   /* (PAD: its bus, low-passed in the mix) */
        if (snd == RS_SINE) {
            for (j = 0; j < RL_HALF; j++) {
                RL_ENV();
                float s0 = rl_sin(p0); p0 += i0; if (p0 >= 1.0f) p0 -= 1.0f;
                A[j] += gl * e * s0; B[j] += gr * e * s0;
            }
        } else if (snd == RS_FM) {
            float idx = v->idx;
            const float mi = 0.35f * v->br;               /* (worn: the bell duller) */
            for (j = 0; j < RL_HALF; j++) {
                RL_ENV();
                float m = rl_sin(p1);
                float p = p0 + mi * idx * m; p -= (float)(int)(p + 1.0f) - 1.0f;
                float s0 = rl_sin(p);
                p0 += i0; if (p0 >= 1.0f) p0 -= 1.0f;
                p1 += i1; if (p1 >= 1.0f) p1 -= 1.0f;
                idx += (0.15f - idx) * kidx;
                A[j] += gl * e * s0; B[j] += gr * e * s0;
            }
            v->idx = idx;
        } else if (snd == RS_FILTER) {                    /* each note its own low-pass, opening with the note's level */
            float f0 = v->f[0], f1 = v->f[1];
            const float kw = kl * (0.25f + 0.75f * v->br); /* (worn: the filter lower) */
            for (j = 0; j < RL_HALF; j++) {
                RL_ENV();
                float s0 = rl_saw(p0, i0), s1 = rl_saw(p1, i1);
                p0 += i0; if (p0 >= 1.0f) p0 -= 1.0f;
                p1 += i1; if (p1 >= 1.0f) p1 -= 1.0f;
                float kf = kw * (0.4f + 0.6f * env), x = 0.5f * (s0 + s1);
                f0 += (x - f0) * kf; f1 += (f0 - f1) * kf;
                A[j] += gl * e * f1 * 2.0f; B[j] += gr * e * f1 * 2.0f;
            }
            v->f[0] = f0; v->f[1] = f1;
        } else if (v->br < 0.99f) {                       /* PAD worn: its saws fading towards a sine */
            const float b = v->br, d = 1.0f - v->br;
            for (j = 0; j < RL_HALF; j++) {
                RL_ENV();
                float s0 = rl_saw(p0, i0), s1 = rl_saw(p1, i1), w = d * rl_sin(p0);
                p0 += i0; if (p0 >= 1.0f) p0 -= 1.0f;
                p1 += i1; if (p1 >= 1.0f) p1 -= 1.0f;
                A[j] += gl * e * (b * (0.7f * s0 + 0.3f * s1) + w); B[j] += gr * e * (b * (0.3f * s0 + 0.7f * s1) + w);
            }
        } else {                                          /* PAD: the low-pass is on the sum (reels_mix) */
            for (j = 0; j < RL_HALF; j++) {
                RL_ENV();
                float s0 = rl_saw(p0, i0), s1 = rl_saw(p1, i1);
                p0 += i0; if (p0 >= 1.0f) p0 -= 1.0f;
                p1 += i1; if (p1 >= 1.0f) p1 -= 1.0f;
                A[j] += gl * e * (0.7f * s0 + 0.3f * s1); B[j] += gr * e * (0.3f * s0 + 0.7f * s1);
            }
        }
        v->env = env; v->gate = gate; v->hold = hold; v->ph[0] = p0; v->ph[1] = p1;
    }
    r->done[part] = 1;
}
#undef RL_ENV

SW_HOT void reels_mix(Reels *r, float *L, float *R, float *rv, int n)
{
    int i, j;
    if (!r->sounding) { r->y[0] = r->y[1] = 0.0f; r->lp[0][0] = r->lp[0][1] = r->lp[1][0] = r->lp[1][1] = 0.0f; return; }
    const float kl = r->kl, g = RL_GAIN * r->level, send = r->send;
    const int d0 = r->done[0], d1 = r->done[1];
    for (i = 0, j = 0; i + 1 < n && j < RL_HALF; i += 2, j++) {
        float a = (d0 ? r->a[0][j] : 0.0f) + (d1 ? r->a[1][j] : 0.0f);
        float b = (d0 ? r->b[0][j] : 0.0f) + (d1 ? r->b[1][j] : 0.0f);
        {   /* PAD's voices: one low-pass on their sum */
            float c = (d0 ? r->c[0][j] : 0.0f) + (d1 ? r->c[1][j] : 0.0f), d = (d0 ? r->d[0][j] : 0.0f) + (d1 ? r->d[1][j] : 0.0f);
            r->lp[0][0] += (c - r->lp[0][0]) * kl; r->lp[0][1] += (r->lp[0][0] - r->lp[0][1]) * kl;
            r->lp[1][0] += (d - r->lp[1][0]) * kl; r->lp[1][1] += (r->lp[1][0] - r->lp[1][1]) * kl;
            a += r->lp[0][1]; b += r->lp[1][1];
        }
        float yl = a * g, yr = b * g;
        float ml = 0.5f * (r->y[0] + yl), mr = 0.5f * (r->y[1] + yr);
        L[i] += ml; R[i] += mr; L[i + 1] += yl; R[i + 1] += yr;
        rv[i] += send * 0.5f * (ml + mr); rv[i + 1] += send * 0.5f * (yl + yr);
        r->y[0] = yl; r->y[1] = yr;
    }
}

SW_HOT void reels_block(Reels *r, float *L, float *R, float *rv, int n)
{
    reels_prep(r);
    if (!r->sounding) { reels_mix(r, L, R, rv, n); return; }
    reels_voices(r, 0, 1);
    reels_mix(r, L, R, rv, n);
}
