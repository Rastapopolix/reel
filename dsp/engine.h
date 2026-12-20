/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the whole signal path, a block at a time.
 *   chord voice -> chorus -> dry
 *                         -> delay send (+ THROW: the next stab at full send) -> four-line delay
 *   dry + delay -> reverb send -> reverb
 *   drums, bass -> dry (not into the reverb); the drums' SENDS (snare, hats, perc; a THROW on the snare) -> the delay
 *   pad (the stab's chord, held) -> dry, and its own send into the reverb (not the delay)
 *   dry + delay + reverb + drums -> tape (wow, flutter, saturation, hiss) -> limiter -> out */
#ifndef SOFTWAX_ENGINE_H
#define SOFTWAX_ENGINE_H
#include "chord.h"
#include "delay.h"
#include "space.h"
#include "drums.h"
#include "bass.h"
#include "pad.h"
#include "reels.h"

typedef struct {
    float dry;              /* 0..1 */
    float send;             /* the delay's send, 0..1 */
    float wet;              /* the delay's return */
    float rv_dry, rv_wet;   /* reverb sends from the dry chord and from the delay */
    float rv_level;
    float master;           /* into the tape stage: how hard it saturates */
    float brake;            /* the BRAKE: the dry parts' level, 1 .. 0 as the record winds down (the echoes slow down) */
} MixParams;

typedef struct {
    Chord chord;
    Chorus chorus;
    Delay delay;
    Reverb reverb;
    Spring spring;          /* SPRING: a thrown snare splash, dry, and a little into the reverb */
    Tape tape;
    Drums drums;            /* dry, beside the chord: into the tape stage; their sends into the delay, not the reverb */
    Bass bass;              /* dry too: the sub under the chords */
    Pad pad;                /* dry, and into the reverb: the chord held under the stabs */
    Reels *reels;           /* Reel: the reels' voices (in the pool: engine.c's) */
    MixParams m;
    int throw_armed;        /* THROW pressed: the next stab goes in at full send */
    float throw_g;          /* the throw's send now (held until the next stab) */
    float send_now;
    float brake_now;        /* MixParams.brake, smoothed (no zipper) */
    float fb_top;                                         /* FEEDBACK's top: an LFO on it goes no further */
    /* an outside input (the FM-1: the computer's audio over USB), BLOCK samples, into the echoes and the reverb (USB IN).
     * Filled before each block; zeros when nothing plays. in_hp: the low cut's coefficient (0: none) */
    float in_l[BLOCK], in_r[BLOCK], in_send, in_rev, in_hp, in_hy[2];
} Engine;

void engine_init(Engine *e, int16_t *pool, int pool_samples);   /* pool: the delay's memory */
void engine_stab(Engine *e, int root, float vel);      /* a chord on root */
void engine_release(Engine *e);
void engine_throw(Engine *e);
void engine_block(Engine *e, float *L, float *R);      /* BLOCK samples */
/* after the chord (cl, cr: the voices' sum, GRIT done): chorus, delay, reverb, tape into L, R.
 * engine_block = chord_block + engine_post; the FM-1 splits the voices over its two cores between them. */
void engine_post(Engine *e, float *cl, float *cr, float *L, float *R);
int engine_held(const Engine *e);                        /* (the pad's hold: read before CPU1 takes the voices) */
void engine_side(Engine *e, int held);                   /* drums, bass, pad, the last block's reverb and tape: CPU1's */
void engine_side_lost(void);
void engine_main(Engine *e, float *cl, float *cr, float *L, float *R);   /* chorus, echoes, the mix: CPU0's */

#endif
