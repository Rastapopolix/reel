/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the drums. Four small synthesized voices, a glorified metronome under the chords: KICK (one of KK_TYPES: a sine
 * falling in pitch, from a low-passed thump through the first kick to driven, hard dub techno), SNARE (one of SN_TYPES short sounds: wood blocks, clave, cross-stick, rim, a snappy snare), HATS (high-passed noise; a long DECAY opens them), PERC (one of PC_TYPES:
 * a struck pair of partials from a tick to a tom, or a shaker). Mono voices, placed a little apart; idle
 * voices cost nothing. Each has TUNE (semitones), DECAY (s) and LEVEL; the hit's velocity scales it.
 * SENDS: each voice can also feed the echoes (send[], 0..1, off at power-on; the kick has none in the app). A THROW on the
 * snare: the next snare hit goes in at full send, that hit alone. */
#ifndef SOFTWAX_DRUMS_H
#define SOFTWAX_DRUMS_H
#include "dsp.h"

enum { DR_KICK, DR_SNARE, DR_HATS, DR_PERC, DR_N };
enum { SN_BLOCK, SN_WOOD, SN_CLAVE, SN_STICK, SN_RIM, SN_SNARE, SN_TYPES };   /* SNARE's sounds, wood to skin */
enum { KK_THUMP, KK_SOFT, KK_DUB, KK_PUNCH, KK_DRIVEN, KK_HARD, KK_TYPES };     /* KICK's, soft to hard (DUB: the first kick) */
enum { PC_TICK, PC_WOOD, PC_LOW, PC_TOM, PC_SHAKER, PC_TYPES };                 /* PERC's (WOOD: the first perc) */

typedef struct {
    float tune, decay, level;                             /* semitones from the voice's own pitch; seconds; 0..1 */
} DrumParams;

typedef struct {
    int on;
    float vel, amp, ka;                                   /* level now, its fall a sample */
    float ph, ph2, dp, dp2;                               /* phases (0..1) and their steps */
    float pe, kp;                                         /* KICK, SNARE: the pitch envelope; PERC: the upper partial's level */
    float t2;                                             /* SNARE: the upper partial's level */
    float ne, kn;                                         /* the noise's level and fall */
    float hp1, hp2, lp, lp2;                              /* filter states */
    float drv, dn, kl;                                    /* KICK: drive in, its level back; the low-pass's coefficient (0: none) */
    float sg;                                             /* this hit's send: < 0 follows send[] (a throw: 1) */
    int spr;                                              /* this hit thrown into the spring (THROW TO SPRING) */
} DrumVoice;

typedef struct {
    DrumParams p[DR_N];
    DrumVoice v[DR_N];
    float level;                                          /* the kit, 0..1 */
    int sn, kk, pc;                                       /* SNARE's, KICK's and PERC's sounds (SN_*, KK_*, PC_*) */
    float send[DR_N];                                     /* into the echoes, 0..1 */
    int throw_armed;                                      /* THROW on the snare: its next hit at full send */
    int spring_armed;                                     /* THROW TO SPRING: its next hit into the spring (not the echoes) */
    int kick_hit;                                         /* a kick since the last block (the bass ducks: engine_post) */
    float *thrown;                                        /* when set: a sprung hit's sound, mono, added in (SPRING's input) */
    Rng rng;
} Drums;

void drums_init(Drums *d);
void drums_hit(Drums *d, int voice, float vel);           /* between blocks */
void drums_throw(Drums *d);                               /* the next snare hit: at full send */
void drums_spring(Drums *d);                              /* the next snare hit: into the spring */
/* adds into L, R (dry) and, when XL is given, the sends into XL, XR (the echoes' input) */
void drums_block(Drums *d, float *L, float *R, float *XL, float *XR, int n);
#endif
