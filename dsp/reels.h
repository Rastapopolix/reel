/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the reels' voices. A pool of notes shared by all the reels: each note held for its length, then let go over
 * the release, so a reel's long notes overlap into the next. VOICES caps the notes held at once: one more takes the
 * quietest held note (let go quickly, its tail kept), so an overload never clicks. Made at half the rate (the pad's
 * way: dark sounds, half the cost), then interpolated. Four sounds to measure the load with (the voice-load test,
 * 2026-12-21): PAD (two detuned saws, one low-pass on the sum), SINE, FM (a bell or electric piano: two sines, the
 * brightness falling) and FILTER (PAD's saws, each note through its own low-pass: the dearest). */
#ifndef REEL_REELS_H
#define REEL_REELS_H
#include "dsp.h"

#define RL_V 48                                           /* notes sounding at most, tails included */
enum { RS_PAD, RS_SINE, RS_FM, RS_FILTER, RS_COUNT };

typedef struct {
    float note, vel;
    float ph[2], inc[2];                                  /* PAD, FILTER: the saws; SINE, FM: carrier and modulator */
    float env, gate, rel, idx;                            /* idx: FM's brightness, falling */
    float f[2];                                           /* FILTER: its own low-pass */
    int hold;                                             /* half-rate samples until it lets go */
} RlVoice;

typedef struct {
    float level;                                          /* 0..1 */
    float tone;                                           /* 0 dark .. 1 open */
    float send;                                           /* into the reverb */
    float att, rel;                                       /* seconds */
    int sound;                                            /* RS_* */
    int cap;                                              /* VOICES: notes held at once */
    int sounding;                                         /* the notes sounding now, tails too (the app shows it) */
    RlVoice v[RL_V];
    float lp[2][2], y[2];
} Reels;

void reels_init(Reels *r);
void reels_note(Reels *r, float note, float vel, float hold_s);   /* a reel's note: held hold_s, then let go */
void reels_off(Reels *r);                                 /* every note let go (STOP) */
void reels_block(Reels *r, float *L, float *R, float *rv, int n);
#endif
