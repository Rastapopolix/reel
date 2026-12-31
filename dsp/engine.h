/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the whole signal path, a block at a time.
 *   the voices (reels.h: the six reels, the keys, the pulse) -> chorus -> dry
 *                                       their echo sends (and USB IN's) -> the tape echo (delay.h)
 *                            their reverb sends, the echoes and USB IN's -> the reverb
 *   dry + echoes + reverb -> the deck's tape (warp, jitter, saturation, hiss) -> limiter -> out */
#ifndef REEL_ENGINE_H
#define REEL_ENGINE_H
#include "notes.h"
#include "delay.h"
#include "space.h"
#include "reels.h"

typedef struct {
    float echo;             /* HOME's ECHO: every send into the echoes, 0 .. */
    float wet;              /* the echoes' return */
    float rv_wet;           /* the echoes into the reverb */
    float rv_level;         /* HOME's REVERB: its return */
    float master;           /* into the tape stage: how hard it saturates */
    float brake;            /* BRAKE: the level, 1 .. 0 as the deck stops */
} MixParams;

typedef struct {
    Chorus chorus;
    Delay delay;
    Reverb reverb;
    Tape tape;
    Reels *reels;           /* (in the pool: engine.c's) */
    MixParams m;
    float brake_now;        /* MixParams.brake, smoothed (no zipper) */
    float echo_now;
    /* an outside input (the FM-1: the computer's audio over USB), BLOCK samples, into the echoes and the reverb (USB IN).
     * Filled before each block; zeros when nothing plays. in_hp: the low cut's coefficient (0: none) */
    float bell[BLOCK]; int bell_on;     /* MEET's bell (app/shed.c): dry, and into both sends */
    float in_l[BLOCK], in_r[BLOCK], in_send, in_rev, in_hp, in_hy[2];
} Engine;

void engine_init(Engine *e, int16_t *pool, int pool_samples);   /* pool: the delay's memory */
void engine_block(Engine *e, float *L, float *R);        /* BLOCK samples, on one core. The FM-1 splits it: reels_prep;
                                                          * the odd voices and engine_side on CPU1, the even here; engine_main */
void engine_side(Engine *e);                             /* the last block's reverb and tape: CPU1's */
void engine_side_lost(void);
void engine_main(Engine *e, float *L, float *R);         /* the voices summed, chorus, echoes, the mix: CPU0's */
#endif
