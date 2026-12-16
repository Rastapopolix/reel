/* SPDX-License-Identifier: GPL-3.0-only
 * Chordant: the whole signal path, a block at a time.
 *   chord voice -> chorus -> dry
 *                         -> delay send (+ THROW: the next stab at full send) -> four-line delay
 *   dry + delay -> reverb send -> reverb
 *   dry + delay + reverb -> tape (wow, flutter, saturation, hiss) -> limiter -> out */
#ifndef CHORDANT_ENGINE_H
#define CHORDANT_ENGINE_H
#include "chord.h"
#include "delay.h"
#include "space.h"

typedef struct {
    float dry;              /* 0..1 */
    float send;             /* the delay's send, 0..1 */
    float wet;              /* the delay's return */
    float rv_dry, rv_wet;   /* reverb sends from the dry chord and from the delay */
    float rv_level;
    float master;           /* into the tape stage: how hard it saturates */
} MixParams;

typedef struct {
    Chord chord;
    Chorus chorus;
    Delay delay;
    Reverb reverb;
    Tape tape;
    MixParams m;
    int throw_armed;        /* THROW pressed: the next stab goes in at full send */
    float throw_g;          /* the throw's send now (held until the next stab) */
    float send_now;
} Engine;

void engine_init(Engine *e);
void engine_stab(Engine *e, int root, float vel);      /* a chord on root */
void engine_release(Engine *e);
void engine_throw(Engine *e);
void engine_block(Engine *e, float *L, float *R);      /* BLOCK samples */

#endif
