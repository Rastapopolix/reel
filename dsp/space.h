/* SPDX-License-Identifier: GPL-3.0-only
 * Reel (from Soft Wax): the space after the delay: reverb (four all-pass diffusers into a four-line feedback network), a
 * stereo chorus, and the tape stage (wow, flutter, saturation, hiss) with a limiter at the end. */
#ifndef REEL_SPACE_H
#define REEL_SPACE_H
#include "dsp.h"

enum { RV_ROOM, RV_PLATE, RV_HALL, RV_TYPES };

typedef struct { float size, decay, damp; int type; } ReverbParams;   /* size 0..1, decay seconds, damp Hz */
typedef struct { float rate, depth, mix; } ChorusParams;              /* Hz, 0..1, 0..1 */
typedef struct {
    float drive, wow, flutter, hiss;                    /* 0..1 each */
    float rev_hz;           /* the deck's turns a second: WARP sways once a turn (-1: its own 0.55 Hz) */
    uint32_t tick;          /* counted on: the head ticks once (a place passed under it, STEPS) */
} TapeParams;

#define RV_AP 4
#define RV_LINES 4
#define RV_MAX 3400
#define RV_APMAX 800
#define RV_ONE 8192.0f          /* 1.0 in the reverb's memory: room for 4 */
#define CH_MAX 1024
#define TP_MAX 512

typedef struct {
    ReverbParams p;
    /* 16-bit memory, as the delay's (half the RAM: the FM-1's .bss): 1.0 is RV_ONE, cut toward zero, so a tail
     * decays to silence and never hangs on at the last step */
    int16_t ap[RV_AP][RV_APMAX]; int apw[RV_AP], apn[RV_AP];
    int16_t ln[RV_LINES][RV_MAX]; int lw[RV_LINES], ll[RV_LINES];
    float lp[RV_LINES];
    int16_t pre[2048]; int prew;
    Phasor mod;
    int cfg_size, cfg_type;
} Reverb;

typedef struct {
    ChorusParams p;
    float b[2][CH_MAX]; int w; Phasor ph;
} Chorus;

typedef struct {
    TapeParams p;
    float b[2][TP_MAX]; int w; Phasor wow, flut;
    float hp[2], lp[2], hx[2];
    float env;
    uint32_t tick_seen; float tk;   /* the needle's tick: the last counted, its burst's level now */
    Rng rng;
    /* HISS: a recording (surface_samples.h), each channel two grains crossfading, each from a random place */
    uint32_t sf_t[2][2];    /* [channel][grain]: a grain's place in its window (output samples) */
    uint32_t sf_at[2][2];   /* where in the recording it started */
} Tape;

void reverb_init(Reverb *r);
void reverb_ready(Reverb *r);
void reverb_block(Reverb *r, const float *in, float *outL, float *outR, int n);   /* mono in, adds to out */

void chorus_init(Chorus *c);
void chorus_block(Chorus *c, float *L, float *R, int n);                          /* in place */
void tape_init(Tape *t);
void tape_block(Tape *t, float *L, float *R, int n);                              /* in place, limited */

#endif
