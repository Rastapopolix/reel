/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the echoes: one tape echo in stereo, two lines that feed each other, so each repeat crosses to the other side.
 * Made at 22.05 kHz in one pool of 16-bit memory. The way back is a tape's: a low cut, TONE's low-pass, a little
 * saturation; the read heads sway (WOBBLE). (Cut down from Soft Wax's four-line delay.) */
#ifndef REEL_DELAY_H
#define REEL_DELAY_H
#include "dsp.h"

#define LINES 2
#define POOL_SAMPLES 153600         /* the PC's pool: 300 KiB, 3.4 s a line. The FM-1's is what its audio arena holds */

typedef struct {
    float time;                     /* seconds: glides there, the echoes bending in pitch, as a tape echo's */
    float fb;                       /* 0 .. 1 */
    float cutoff;                   /* TONE, Hz: each repeat darker */
    float wobble;                   /* 0 .. 1 */
    float run;                      /* the motor, 1 .. 0: the echoes slow down with it (BRAKE) */
} DelayParams;

typedef struct { int16_t *buf; int len, w; float d, hpx, hpy, l1, l2; } Line;

typedef struct {
    DelayParams p;
    Line ln[LINES];
    int16_t *pool; int pool_n;
    float dec_l, dec_r, o_l, o_r;   /* the decimator's and the interpolator's last samples */
    Phasor wow, flut;
    float k_gl, k_hpa, k_lp, k_wow, k_flut;
    float purge_g; int purge, purge_at;   /* purge 1: fading out; 2: emptying the pool, a piece a block, muted */
    float hiss; Rng rng;            /* a little tape hiss under the echoes, gone with them */
    float sum;
} Delay;

void delay_init(Delay *d, int16_t *pool, int samples);
void delay_purge(Delay *d);         /* the echoes fade out and the lines are emptied */
void delay_block(Delay *d, const float *inL, const float *inR, float *outL, float *outR, int n);   /* 44.1 kHz in and out */
#endif
