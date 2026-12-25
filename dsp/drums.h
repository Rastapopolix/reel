/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the drums, SOUND's DRUMS. Soft Wax's kit (four small synthesized voices: KICK, SNARE, HATS, PERC, their sounds
 * and shapes its own), made at half the rate like Reel's other voices, so a reel's TONE, LEVEL, PAN, sends and wear
 * apply to it as to any sound. One set of sounds (DrumSet) for the deck; a kit each reel, so two reels can play against
 * each other. The hits' rt follows the tape's speed: pitch and length together. A silent kit costs nothing. */
#ifndef REEL_DRUMS_H
#define REEL_DRUMS_H
#include "dsp.h"

enum { DR_KICK, DR_SNARE, DR_HATS, DR_PERC, DR_N };
/* kept by number (presets): new ones at the end */
enum { SN_BLOCK, SN_WOOD, SN_CLAVE, SN_STICK, SN_RIM, SN_SNARE, SN_TYPES };
enum { KK_THUMP, KK_SOFT, KK_DUB, KK_PUNCH, KK_DRIVEN, KK_HARD, KK_TYPES };
enum { PC_TICK, PC_WOOD, PC_LOW, PC_TOM, PC_SHAKER, PC_TYPES };

typedef struct {
    int kk, sn, pc;                                       /* KICK's, SNARE's, PERC's sounds */
    float hats;                                           /* HATS: -10 tight .. 0 as made .. 10 deep */
    float kick_hz;                                        /* KICK TUNE; 0: as each kick was made */
    float level[DR_N], send[DR_N];                        /* 0 .. 1; send: how much of the reel's sends each takes (the kick: none) */
} DrumSet;

typedef struct {
    int on, noise;                                        /* noise: PERC's shaker */
    float amp, ka, ph, ph2, dp, dp2, pe, kp, t2, ne, kn;  /* level and its fall; phases, steps; the drop or the upper partial; noise */
    float hp1, hp2, lp, lp2, drv, dn, kl;                 /* filters; the kick's drive and low-pass */
    float l, r, x;                                        /* this hit's level on each side, and into the sends */
} DrumVoice;
typedef struct { DrumVoice v[DR_N]; } DrumKit;

void drums_hit(DrumKit *d, const DrumSet *s, int voice, float vel, float rt);   /* between blocks */
SW_INLINE int drums_on(const DrumKit *d) { return d->v[0].on | d->v[1].on | d->v[2].on | d->v[3].on; }
void drums_block(DrumKit *d, Rng *g, float rt, float *L, float *R, float *X, int n);   /* added into L, R; X: the sends' */
#endif
