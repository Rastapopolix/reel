/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the pad (pad.h). */
#include "pad.h"

void pad_init(Pad *p)
{
    *p = (Pad){0};
    p->tone = 0.4f; p->swell = 1.2f; p->send = 0.45f;
    p->room = PAD_NOTES;
    p->keep_len = (int)(4.0f * SR);
    p->rng.s = 0x9AD5u;
}

SW_INLINE int pad_n(const Pad *p)                       /* (inlined into the audio's RAM code: no call out to flash) */
{
    int n = 0;
    for (int k = 0; k < PAD_V; k++) n += p->v[k].gate > 0.0f;
    return n;
}
SW_INLINE void pad_go(Pad *p) { p->keep = 0; for (int k = 0; k < PAD_V; k++) p->v[k].gate = 0.0f; }
int pad_count(const Pad *p) { return pad_n(p); }

static void pad_want(Pad *p, const float *notes, int n)  /* the chord's notes, kept: the lowest PAD_NOTES */
{
    {                               /* (kept: the lowest PAD_NOTES of them, for pad_room) */
        int w = 0;
        for (int i = 0; i < n; i++) {
            float x = notes[i];
            int j, dup = 0;
            for (j = 0; j < w; j++) dup |= fm_fabsf(p->want[j] - x) < 0.01f;
            if (dup) continue;
            if (w < PAD_NOTES) p->want[w++] = x;
            else { int hi = 0; for (j = 1; j < w; j++) if (p->want[j] > p->want[hi]) hi = j; if (x < p->want[hi]) p->want[hi] = x; }
        }
        p->nwant = w;
    }
}
static void pad_move(Pad *p, const float *notes, int n)  /* the voices to the chord's lowest notes */
{
    float s[PAD_NOTES];
    int m = 0, room = p->room < PAD_NOTES ? p->room : PAD_NOTES;
    if (notes != p->want) pad_want(p, notes, n);
    for (int i = 0; i < n; i++) {                         /* the lowest, each once, low to high */
        float x = notes[i];
        int j, dup = 0;
        for (j = 0; j < m; j++) dup |= fm_fabsf(s[j] - x) < 0.01f;
        if (dup) continue;
        if (m < room) s[m++] = x;
        else if (m && x < s[m - 1]) s[m - 1] = x;
        else continue;
        for (j = m - 1; j > 0 && s[j] < s[j - 1]; j--) { float t = s[j]; s[j] = s[j - 1]; s[j - 1] = t; }
    }
    for (int k = 0; k < PAD_V; k++) {                     /* a note the chord no longer has: it fades */
        PadVoice *v = &p->v[k];
        int keep = 0;
        for (int j = 0; j < m; j++) keep |= fm_fabsf(v->note - s[j]) < 0.01f;
        if (!keep) v->gate = 0.0f;
    }
    for (int j = 0; j < m; j++) {
        int k, at = -1;
        for (k = 0; k < PAD_V; k++)                       /* still sounding (or fading): it goes on */
            if ((p->v[k].gate > 0.0f || p->v[k].env > 1e-3f) && fm_fabsf(p->v[k].note - s[j]) < 0.01f) { at = k; break; }
        if (at < 0)                                       /* else a silent voice, else the quietest fading one */
            for (k = 0; k < PAD_V; k++)
                if (p->v[k].gate <= 0.0f && (at < 0 || p->v[k].env < p->v[at].env)) at = k;
        if (at < 0) continue;
        PadVoice *v = &p->v[at];
        if (fm_fabsf(v->note - s[j]) >= 0.01f) {          /* a new note: from a random point, so the saws don't line up */
            v->note = s[j];
            v->ph[0] = 0.5f + 0.5f * rng_f(&p->rng);
            v->ph[1] = 0.5f + 0.5f * rng_f(&p->rng);
        }
        v->gate = 1.0f;
    }
}

void pad_chord(Pad *p, const float *notes, int n)
{
    if (p->level <= 0.0f && !p->track) return;
    p->keep = p->keep_len;
    if (p->level > 0.0f) pad_move(p, notes, n);
    else pad_want(p, notes, n);                         /* (LEVEL OFF, +PAD: the chord followed, nothing sounding) */
}

void pad_retune(Pad *p, const float *notes, int n) { if (pad_n(p)) pad_move(p, notes, n); else if (p->keep > 0 && p->track) pad_want(p, notes, n); }
SW_HOT void pad_hold(Pad *p) { if (p->keep > 0) p->keep = p->keep_len; }   /* (engine_post's: RAM code) */
void pad_off(Pad *p) { pad_go(p); }

void pad_room(Pad *p, int room)                         /* (Theo: the pad stayed gone, or one quiet note, after an overload) */
{
    p->room = room < 0 ? 0 : room > PAD_NOTES ? PAD_NOTES : room;
    if (p->keep > 0 && p->level > 0.0f && p->nwant) pad_move(p, p->want, p->nwant);
}

void pad_shed(Pad *p, int max)
{
    while (pad_n(p) > max) {
        int hi = -1;
        for (int k = 0; k < PAD_V; k++) if (p->v[k].gate > 0.0f && (hi < 0 || p->v[k].note > p->v[hi].note)) hi = k;
        p->v[hi].gate = 0.0f;
    }
}

SW_INLINE float pad_saw(float ph, float dt)               /* a saw, its jump smoothed (polyBLEP) */
{
    float s = 2.0f * ph - 1.0f;
    if (ph < dt) { float t = ph / dt; s -= t + t - t * t - 1.0f; }
    else if (ph > 1.0f - dt) { float t = (ph - 1.0f) / dt; s -= t * t + t + t + 1.0f; }
    return s;
}

SW_HOT void pad_block(Pad *p, float *L, float *R, float *rv, int n)
{
    int k, i, on = 0;
    if (p->keep > 0 && (p->keep -= n) <= 0) pad_go(p);   /* two bars after the last stab: let go */
    for (k = 0; k < PAD_V; k++) {
        PadVoice *v = &p->v[k];
        if (v->gate <= 0.0f && v->env <= 0.0f) continue;
        on = 1;
    }
    p->lvl += (p->level - p->lvl) * 0.05f;                /* (no zipper on LEVEL) */
    if (p->level <= 0.0f && p->lvl < 1e-3f && pad_n(p)) {   /* LEVEL down to OFF: let go (it costs nothing then) */
        if (p->track) for (k = 0; k < PAD_V; k++) p->v[k].gate = 0.0f;   /* (+PAD: silent, but the chord still held) */
        else pad_go(p);
    }
    if (!on) { p->y[0] = p->y[1] = 0.0f; p->lp[0][0] = p->lp[0][1] = p->lp[1][0] = p->lp[1][1] = 0.0f; return; }
    p->sh += (p->shift - p->sh) * 0.015f;                 /* OCTAVE, PITCH: a glide of ~50 ms */
    if (fm_fabsf(p->shift - p->sh) < 0.001f) p->sh = p->shift;
    p->drift += (float)n * (0.11f / SR);
    if (p->drift >= 1.0f) p->drift -= 1.0f;
    float cents = 6.0f + 3.0f * fm_sinf(TWO_PI * p->drift), dc = cents * (1.0f / 100.0f);
    for (k = 0; k < PAD_V; k++) {                         /* each saw's step this block (half rate) */
        PadVoice *v = &p->v[k];
        if (v->gate <= 0.0f && v->env <= 0.0f) continue;
        float f = mtof(v->note + p->sh);
        v->inc[0] = f * fm_exp2f(dc * (1.0f / 12.0f)) * (1.0f / DR);
        v->inc[1] = f * fm_exp2f(-dc * (1.0f / 12.0f)) * (1.0f / DR);
        if (v->inc[0] > 0.45f) v->inc[0] = v->inc[1] = 0.0f;   /* (too high for half rate: silent) */
    }
    const float ka = tc(p->swell, DR), kr = tc(1.5f * p->swell, DR);
    const float kl = onepole(250.0f * fm_exp2f(4.0f * clampf(p->tone, 0.0f, 1.0f)), DR);
    const float g = 0.03f * p->lvl;
    for (i = 0; i + 1 < n; i += 2) {
        float a = 0.0f, b = 0.0f;
        for (k = 0; k < PAD_V; k++) {
            PadVoice *v = &p->v[k];
            if (v->gate <= 0.0f && v->env <= 0.0f) continue;
            if (v->gate > v->env) v->env += (v->gate - v->env) * ka;
            else v->env += (v->gate - 0.05f - v->env) * kr;   /* (aiming a little under: it ends, ~3 swells after) */
            if (v->env <= 0.0f) { v->env = 0.0f; continue; }
            float s0 = pad_saw(v->ph[0], v->inc[0]), s1 = pad_saw(v->ph[1], v->inc[1]);
            v->ph[0] += v->inc[0]; if (v->ph[0] >= 1.0f) v->ph[0] -= 1.0f;
            v->ph[1] += v->inc[1]; if (v->ph[1] >= 1.0f) v->ph[1] -= 1.0f;
            a += v->env * (0.7f * s0 + 0.3f * s1);        /* (each saw leans to its side: width) */
            b += v->env * (0.3f * s0 + 0.7f * s1);
        }
        p->lp[0][0] += (a - p->lp[0][0]) * kl; p->lp[0][1] += (p->lp[0][0] - p->lp[0][1]) * kl;
        p->lp[1][0] += (b - p->lp[1][0]) * kl; p->lp[1][1] += (p->lp[1][0] - p->lp[1][1]) * kl;
        float yl = p->lp[0][1] * g, yr = p->lp[1][1] * g;
        float ml = 0.5f * (p->y[0] + yl), mr = 0.5f * (p->y[1] + yr);   /* back to the full rate: halfway, then the sample */
        L[i] += ml; R[i] += mr; L[i + 1] += yl; R[i + 1] += yr;
        rv[i] += p->send * 0.5f * (ml + mr); rv[i + 1] += p->send * 0.5f * (yl + yr);
        p->y[0] = yl; p->y[1] = yr;
    }
}
