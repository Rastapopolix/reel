/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the drums. Four small synthesized voices, a glorified metronome under the chords: KICK (a sine falling in
 * pitch, a click), SNARE (one of SN_TYPES short sounds: wood blocks, clave, cross-stick, rim, a snappy snare), HATS (high-passed noise; a long DECAY opens them), PERC (a
 * struck pair of partials: rim to wood block to tom as TUNE goes down). Mono voices, placed a little apart; idle
 * voices cost nothing. Each has TUNE (semitones), DECAY (s) and LEVEL; the hit's velocity scales it. */
#ifndef SOFTWAX_DRUMS_H
#define SOFTWAX_DRUMS_H
#include "dsp.h"

enum { DR_KICK, DR_SNARE, DR_HATS, DR_PERC, DR_N };
enum { SN_BLOCK, SN_WOOD, SN_CLAVE, SN_STICK, SN_RIM, SN_SNARE, SN_TYPES };   /* SNARE's sounds, wood to skin */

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
    float hp1, hp2, lp;                                   /* filter states */
} DrumVoice;

typedef struct {
    DrumParams p[DR_N];
    DrumVoice v[DR_N];
    float level;                                          /* the kit, 0..1 */
    int sn;                                               /* SNARE's sound (SN_*) */
    Rng rng;
} Drums;

void drums_init(Drums *d);
void drums_hit(Drums *d, int voice, float vel);           /* between blocks */
void drums_block(Drums *d, float *L, float *R, int n);    /* adds into L, R */
#endif
