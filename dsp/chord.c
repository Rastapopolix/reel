/* SPDX-License-Identifier: GPL-3.0-only
 * Chordant: the chord voice. */
#include "chord.h"

static const int8_t INTERVALS[CH_TYPES][CHORD_MAX + 1] = {     /* first: the count */
    [CH_M7]      = {4, 0, 3, 7, 10},
    [CH_M9]      = {5, 0, 3, 7, 10, 14},
    [CH_M11]     = {6, 0, 3, 7, 10, 14, 17},
    [CH_SUS2]    = {3, 0, 2, 7},
    [CH_SUS4]    = {4, 0, 5, 7, 10},
    [CH_QUARTAL] = {4, 0, 5, 10, 15},
    [CH_MAJ7]    = {4, 0, 4, 7, 11},
    [CH_ADD9]    = {4, 0, 4, 7, 14},
};

void chord_init(Chord *c)
{
    *c = (Chord){0};
    c->rng.s = 0x2545F491u;
    ChordParams *p = &c->p;
    p->type = CH_M9; p->spread = SP_CLOSE; p->inversion = 0;
    p->timbre = TB_SAW; p->detune = 7.0f; p->noise = 0.0f; p->sub = 0.0f;
    p->drive = 0.0f; p->grit = 0.0f;
    p->a = 0.002f; p->d = 0.18f; p->s = 0.0f; p->r = 0.12f;
    p->cutoff = 900.0f; p->reso = 0.25f; p->fenv = 2.0f; p->keytrack = 0.3f; p->poles = 2;
    p->fa = 0.001f; p->fd = 0.12f; p->fs = 0.0f; p->fr = 0.1f;
    p->lfo_rate = 0.1f; p->lfo_shape = LFO_SINE; p->lfo_depth = 0.0f; p->lfo_dest = LD_CUTOFF;
    p->level = 0.5f; p->width = 0.6f;
}

int chord_notes(const ChordParams *p, int root, float *out)
{
    const int8_t *iv = INTERVALS[p->type >= 0 && p->type < CH_TYPES ? p->type : 0];
    int n = iv[0];
    int notes[CHORD_MAX];
    for (int i = 0; i < n; i++) notes[i] = root + iv[1 + i];
    for (int k = 0; k < p->inversion % n; k++) {               /* inversion: the lowest goes up an octave */
        int lo = 0;
        for (int i = 1; i < n; i++) if (notes[i] < notes[lo]) lo = i;
        notes[lo] += 12;
    }
    /* sort, low to high */
    for (int i = 1; i < n; i++) for (int j = i; j > 0 && notes[j] < notes[j - 1]; j--) {
        int t = notes[j]; notes[j] = notes[j - 1]; notes[j - 1] = t;
    }
    if (p->spread == SP_DROP2 && n >= 3) notes[n - 2] -= 12;      /* the second from the top drops an octave */
    if (p->spread == SP_OPEN) for (int i = 1; i < n; i += 2) notes[i] += 12;   /* every other note up */
    for (int i = 0; i < n; i++) out[i] = (float)notes[i];
    return n;
}

static void env_gate(Env *e, int on) { e->stage = on ? 1 : (e->stage ? 3 : 0); }

/* per sample; a: attack time, d: decay time constant, s: sustain, r: release time constant */
static inline float env_tick(Env *e, float ai, float dc, float s, float rc)
{
    switch (e->stage) {
    case 1: e->v += ai; if (e->v >= 1.0f) { e->v = 1.0f; e->stage = 2; } break;
    case 2: e->v += (s - e->v) * dc; break;
    case 3: e->v -= e->v * rc; if (e->v < 1e-4f) { e->v = 0.0f; e->stage = 0; } break;
    }
    return e->v;
}

void chord_on(Chord *c, int root, float vel)
{
    float notes[CHORD_MAX];
    int n = chord_notes(&c->p, root, notes);
    chord_off(c);
    c->chord_id++;
    for (int i = 0; i < n; i++) {
        int best = -1, best_age = -1;
        for (int k = 0; k < VOICES; k++) {                     /* a free voice, else the oldest releasing, else the oldest */
            Voice *v = &c->v[k];
            int score = !v->on ? 1 << 30 : v->amp.stage == 3 ? (1 << 20) + (c->age - v->age) : c->age - v->age;
            if (score > best_age) { best_age = score; best = k; }
        }
        Voice *v = &c->v[best];
        int fresh = !v->on;
        v->on = 1; v->chord = c->chord_id; v->age = ++c->age;
        v->note = notes[i]; v->freq = mtof(notes[i]); v->vel = vel;
        float spread = n > 1 ? (float)i / (float)(n - 1) * 2.0f - 1.0f : 0.0f;
        v->pan = spread * c->p.width * ((i & 1) ? -1.0f : 1.0f);
        if (fresh) {
            v->p1 = 0.25f * (float)i; v->p2 = 0.5f + 0.13f * (float)i; v->psub = 0.0f;
            v->ic1[0] = v->ic1[1] = v->ic2[0] = v->ic2[1] = 0.0f; v->dcx = v->dcy = 0.0f;
            v->amp.v = 0.0f;
        }
        env_gate(&v->amp, 1); env_gate(&v->fe, 1);
        v->fe.v = 0.0f;
    }
}

void chord_off(Chord *c)
{
    for (int k = 0; k < VOICES; k++) {
        Voice *v = &c->v[k];
        if (v->on && v->chord == c->chord_id) { env_gate(&v->amp, 0); env_gate(&v->fe, 0); }
    }
}

/* polyBLEP residual */
static inline float blep(float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

static inline float saw(float ph, float dt) { return 2.0f * ph - 1.0f - blep(ph, dt); }

static inline float osc(int timbre, float ph, float dt)
{
    switch (timbre) {
    case TB_PULSE: {
        float ph2 = ph + 0.5f; if (ph2 >= 1.0f) ph2 -= 1.0f;
        return 0.9f * (saw(ph, dt) - saw(ph2, dt));
    }
    case TB_ORGAN:                                              /* three drawbars: 8', 4', 2 2/3' */
        return 0.7f * sinf(TWO_PI * ph) + 0.35f * sinf(2.0f * TWO_PI * ph) + 0.25f * sinf(3.0f * TWO_PI * ph);
    case TB_FM:                                                 /* two operators 1:1, a soft electric-piano bell */
        return sinf(TWO_PI * ph + 1.3f * sinf(TWO_PI * ph));
    default:
        return saw(ph, dt);
    }
}

void chord_block(Chord *c, float *L, float *R, int n)
{
    ChordParams *p = &c->p;
    /* the LFO, at control rate */
    c->lfo_ph += p->lfo_rate * (float)n / SR;
    if (c->lfo_ph >= 1.0f) { c->lfo_ph -= 1.0f; c->lfo_sh = rng_f(&c->rng); }
    switch (p->lfo_shape) {
    case LFO_TRI: c->lfo_v = 4.0f * fabsf(c->lfo_ph - 0.5f) - 1.0f; break;
    case LFO_SH:  c->lfo_v += (c->lfo_sh - c->lfo_v) * 0.3f; break;     /* stepped, slightly smoothed */
    default:      c->lfo_v = sinf(TWO_PI * c->lfo_ph); break;
    }
    float lfo = c->lfo_v * p->lfo_depth;
    float cut_lfo = p->lfo_dest == LD_CUTOFF ? lfo : 0.0f;           /* octaves */
    float pitch_lfo = p->lfo_dest == LD_PITCH ? exp2f(lfo / 12.0f) : 1.0f;
    float pan_lfo = p->lfo_dest == LD_PAN ? lfo : 0.0f;
    float amp_lfo = p->lfo_dest == LD_AMP ? 1.0f - 0.5f * (1.0f + c->lfo_v) * p->lfo_depth : 1.0f;

    float ai = 1.0f / (fmaxf(p->a, 0.0005f) * SR), dc = tc(p->d * 0.4f, SR), rc = tc(p->r * 0.4f, SR);
    float fai = 1.0f / (fmaxf(p->fa, 0.0005f) * SR), fdc = tc(p->fd * 0.4f, SR), frc = tc(p->fr * 0.4f, SR);
    float detune = exp2f(p->detune / 1200.0f);
    float k = 2.0f - 1.95f * clampf(p->reso, 0.0f, 1.0f);         /* SVF damping: 2 (flat) .. 0.05 */
    float gain = p->level * 0.35f;
    float dg = 1.0f + 6.0f * clampf(p->drive, 0.0f, 1.0f), tb = tanh_a(0.35f), dn = 1.0f / (dg * (1.0f - tb * tb));
    /* dn: quiet signals stay at unity, loud ones fold over */

    for (int vi = 0; vi < VOICES; vi++) {
        Voice *v = &c->v[vi];
        if (!v->on) continue;
        /* the filter's cutoff this block, from the filter envelope's value now */
        float oct = p->fenv * v->fe.v + cut_lfo + p->keytrack * (v->note - 60.0f) / 12.0f;
        float fc = clampf(p->cutoff * exp2f(oct), 20.0f, 16000.0f);
        float g = tanf(PI * fc / SR);
        float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        float f = v->freq * pitch_lfo, dt1 = f / SR, dt2 = f * detune / SR, dts = 0.5f * f / SR;
        float pan = clampf(v->pan + pan_lfo, -1.0f, 1.0f);
        float gl = sqrtf(0.5f * (1.0f - pan)) * gain * v->vel * amp_lfo, gr = sqrtf(0.5f * (1.0f + pan)) * gain * v->vel * amp_lfo;
        for (int i = 0; i < n; i++) {
            float e = env_tick(&v->amp, ai, dc, p->s, rc);
            env_tick(&v->fe, fai, fdc, p->fs, frc);
            float x = 0.5f * (osc(p->timbre, v->p1, dt1) + osc(p->timbre, v->p2, dt2));
            if (p->sub > 0.0f) x += p->sub * 0.6f * (v->psub < 0.5f ? 1.0f : -1.0f) * 0.7f;
            if (p->noise > 0.0f) x += p->noise * 0.5f * rng_f(&c->rng);
            if (dg > 1.0f) {                                       /* asymmetric: even harmonics, weight */
                x = (tanh_a(x * dg + 0.35f) - tb) * dn;
                float y = x - v->dcx + 0.9986f * v->dcy;             /* the DC it makes, blocked (10 Hz) */
                v->dcx = x; v->dcy = y; x = y;
            }
            v->p1 += dt1; if (v->p1 >= 1.0f) v->p1 -= 1.0f;
            v->p2 += dt2; if (v->p2 >= 1.0f) v->p2 -= 1.0f;
            v->psub += dts; if (v->psub >= 1.0f) v->psub -= 1.0f;
            /* TPT state-variable filter, low pass; twice for 24 dB */
            for (int s = 0; s < (p->poles == 4 ? 2 : 1); s++) {
                float *ic = s ? v->ic2 : v->ic1;
                float v3 = x - ic[1];
                float v1 = a1 * ic[0] + a2 * v3;
                float v2 = ic[1] + a2 * ic[0] + a3 * v3;
                ic[0] = 2.0f * v1 - ic[0];
                ic[1] = 2.0f * v2 - ic[1];
                x = v2;
            }
            x *= e;
            L[i] += x * gl; R[i] += x * gr;
        }
        if (v->amp.stage == 0) v->on = 0;
    }
    if (p->grit > 0.0f) {
        /* GRIT: an old sampler's rate (44.1 kHz down to ~5 kHz) and bits (16 down to 6), held, unfiltered */
        float g = clampf(p->grit, 0.0f, 1.0f);
        float step = exp2f(-3.1f * g);                       /* the held rate, as a fraction of 44.1 kHz */
        float q = exp2f(15.0f - 9.0f * g), iq = 1.0f / q;
        for (int i = 0; i < n; i++) {
            c->hold_ph += step;
            if (c->hold_ph >= 1.0f) {
                c->hold_ph -= 1.0f;
                c->hold[0] = floorf(L[i] * q + 0.5f) * iq;
                c->hold[1] = floorf(R[i] * q + 0.5f) * iq;
            }
            L[i] = c->hold[0]; R[i] = c->hold[1];
        }
    }
}
