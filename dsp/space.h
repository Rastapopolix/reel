/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the space after the delay: reverb (four all-pass diffusers into a four-line feedback network), a
 * stereo chorus, and the tape stage (wow, flutter, saturation, hiss) with a limiter at the end. */
#ifndef SOFTWAX_SPACE_H
#define SOFTWAX_SPACE_H
#include "dsp.h"

enum { RV_ROOM, RV_PLATE, RV_HALL, RV_TYPES };

typedef struct { float size, decay, damp; int type; } ReverbParams;   /* size 0..1, decay seconds, damp Hz */
typedef struct { float rate, depth, mix; } ChorusParams;              /* Hz, 0..1, 0..1 */
typedef struct {
    float drive, wow, flutter, hiss, crackle;           /* 0..1 each */
    float rev_hz;           /* the record's turns a second: WARP sways once a turn (-1: its own 0.55 Hz) */
    float turn;             /* the record's speed, 0 still .. 1 as PLAY turns it: the needle's crackle follows it */
    uint32_t tick;          /* counted on: the needle ticks once (a place passed under it) */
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
    float env, ck, ckf[2];
    uint32_t tick_seen; float tk;   /* the needle's tick: the last counted, its burst's level now */
    Rng rng;
    /* SURFACE's crackle and hiss: recordings (surface_samples.h), each channel two grains crossfading, each from a
     * random place (and, the crackle, one of three records) */
    uint32_t sf_t[2][2];    /* a grain's place in its window (output samples) */
    uint32_t sf_at[2][2][2];   /* [crackle, hiss][channel][grain]: where in the recording it started */
    uint8_t sf_src[2][2];   /* the crackle's record a grain plays */
} Tape;

void reverb_init(Reverb *r);
void reverb_ready(Reverb *r);
void reverb_block(Reverb *r, const float *in, float *outL, float *outR, int n);   /* mono in, adds to out */
/* SPRING: a small spring tank for a thrown snare (Theo 2026-12-20). The hit goes round a short loop (about 35 ms, a
 * spring's length) through a chain of stretched all-passes, which smear each pass into the chirp and drip of a spring;
 * damped, it dies away over decay seconds. Only a throw feeds it, and it costs nothing once it has rung out. Its memory
 * is the pool's (one spring: space.c's), its state here. */
typedef struct {
    float amt, decay;       /* 0..1 (SPRING), seconds */
    float hp, lp, pk;       /* the input's low cut, the loop's damping, the loudest this block */
    int w, apw, on, quiet;  /* the loop's and the all-passes' places; ringing; blocks under the floor */
} Spring;
void spring_init(Spring *s);
/* in: the thrown hit (mono); adds the spring to L, R and a little to rv (the reverb's send) */
void spring_block(Spring *s, const float *in, float *L, float *R, float *rv, int n);

void chorus_init(Chorus *c);
void chorus_block(Chorus *c, float *L, float *R, int n);                          /* in place */
void tape_init(Tape *t);
void tape_block(Tape *t, float *L, float *R, int n);                              /* in place, limited */

#endif
