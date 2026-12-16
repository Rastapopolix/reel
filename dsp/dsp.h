/* SPDX-License-Identifier: GPL-3.0-only
 * Chordant: dub chords and a four-line delay for the M-VAVE FM-1.
 * dsp.h: shared constants and small helpers (float, no libc beyond math). */
#ifndef CHORDANT_DSP_H
#define CHORDANT_DSP_H
#include <stdint.h>
#include <math.h>

#define SR      44100.0f        /* output rate */
#define DR      22050.0f        /* the delay's rate: half, as on the FM-1 (RAM and time) */
#define BLOCK   32              /* control rate: modulation once a block */
#define PI      3.14159265f
#define TWO_PI  6.28318531f

static inline float clampf(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

/* a soft clip: linear near 0, 1.0 at +-1.5, never above */
static inline float soft(float x)
{
    if (x > 1.5f) return 1.0f;
    if (x < -1.5f) return -1.0f;
    return x - x * x * x * (4.0f / 27.0f);
}

/* tanh's shape, cheap (Pade), for drive */
static inline float tanh_a(float x)
{
    x = clampf(x, -3.0f, 3.0f);
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

/* one-pole coefficient for a cutoff in Hz at rate fs */
static inline float onepole(float hz, float fs) { return 1.0f - expf(-TWO_PI * hz / fs); }

/* a time constant (seconds) as a per-sample smoothing coefficient */
static inline float tc(float sec, float fs) { return sec <= 0.0f ? 1.0f : 1.0f - expf(-1.0f / (sec * fs)); }

static inline float mtof(float m) { return 440.0f * exp2f((m - 69.0f) / 12.0f); }

typedef struct { uint32_t s; } Rng;
static inline float rng_f(Rng *r)       /* -1..1 */
{
    r->s = r->s * 1664525u + 1013904223u;
    return (float)(int32_t)r->s * (1.0f / 2147483648.0f);
}

/* a sine LFO as a rotating phasor: no sinf per sample. s, c: sin and cos now */
typedef struct { float s, c, ks, kc; int n; } Phasor;
static inline void phasor_set(Phasor *o, float hz, float fs)
{
    o->ks = sinf(TWO_PI * hz / fs); o->kc = cosf(TWO_PI * hz / fs);
    if (o->s == 0.0f && o->c == 0.0f) o->c = 1.0f;
}
static inline float phasor_tick(Phasor *o)
{
    float s = o->s * o->kc + o->c * o->ks, c = o->c * o->kc - o->s * o->ks;
    if (++o->n >= 4096) { float g = 1.0f / sqrtf(s * s + c * c); s *= g; c *= g; o->n = 0; }   /* keep it on the circle */
    o->s = s; o->c = c;
    return s;
}

#endif
