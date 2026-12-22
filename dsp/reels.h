/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the reels' voices. A pool of notes shared by all the reels: each note held for its length, then let go over
 * the release, so a reel's long notes overlap into the next. VOICES caps the notes held at once: one more takes the
 * quietest held note (let go quickly, its tail kept), so an overload never clicks. Made at half the rate (the pad's
 * way: dark sounds, half the cost), then interpolated. Four sounds to measure the load with (the voice-load test,
 * 2026-12-21): PAD (two detuned saws, one low-pass on the sum), SINE, FM (a bell or electric piano: two sines, the
 * brightness falling) and FILTER (PAD's saws, each note through its own low-pass: the dearest).
 * The cost (2026-12-21, the FM-1's LOAD readings): each sounding voice is made a whole block at a time with its state
 * in registers (walking all 48 places each sample was most of the cost), and the voices are shared between the two
 * cores: reels_prep on CPU0 before CPU1 starts, then reels_voices(r, 0, 2) on CPU0 and (r, 1, 2) on CPU1 at once (a
 * voice is only ever one core's: k % 2), then reels_mix on CPU0 once both are done. reels_block does all three, on one
 * core (the PC, the tests). */
#ifndef REEL_REELS_H
#define REEL_REELS_H
#include "dsp.h"

#define RL_V 48                                           /* notes sounding at most, tails included */
#define RL_HALF (BLOCK / 2)                               /* a block at half rate */
enum { RS_PAD, RS_SINE, RS_FM, RS_FILTER, RS_COUNT };

typedef struct {
    float note, vel;
    float ph[2], inc[2];                                  /* PAD, FILTER: the saws; SINE, FM: carrier and modulator */
    float env, gate, rel, idx;                            /* idx: FM's brightness, falling */
    float f[2];                                           /* FILTER: its own low-pass */
    int hold;                                             /* half-rate samples until it lets go */
    int snd;                                              /* RS_*: its reel's SOUND */
    float gl, gr;                                         /* its reel's PAN, as two gains */
    float br;                                             /* its brightness, 0 .. 1 (a worn reel's tone falls: WEAR) */
    float wd, wph;                                        /* its wow: depth in semitones (a worn reel's), its phase */
} RlVoice;

typedef struct {
    float level;                                          /* 0..1 */
    float tone;                                           /* 0 dark .. 1 open */
    float send;                                           /* into the reverb */
    float att, rel;                                       /* seconds */
    int sound;                                            /* RS_*: reels_note's (the LOAD test's); reels_note_at gives each its own */
    int cap;                                              /* VOICES: notes held at once */
    int sounding;                                         /* the notes sounding now, tails too (the app shows it) */
    RlVoice v[RL_V];
    float lp[2][2], y[2];
    /* a block's: reels_prep's, for the two cores */
    float ka, kidx, kl, kr_slow, kr_fast;
    int act[RL_V], n_act;                                 /* the voices sounding this block */
    float a[2][RL_HALF], b[2][RL_HALF];                   /* each core's sum, half rate, left and right */
    float c[2][RL_HALF], d[2][RL_HALF];                   /* .. PAD's (its low-pass is on their sum) */
    int done[2];                                          /* a core's sum made this block (a stalled CPU1: not) */
} Reels;

void reels_init(Reels *r);
void reels_note(Reels *r, float note, float vel, float hold_s);   /* a note in the reels' SOUND, centred: held hold_s, then let go */
int reels_note_at(Reels *r, float note, float vel, float hold_s, int sound, float pan, float bright);   /* in its reel's SOUND, at its PAN (-1 .. 1),
                                                          * as bright as its tape (1: new; less: worn). Its voice's number (-1: none) */
void reels_off(Reels *r);                                 /* every note let go (STOP) */
void reels_prep(Reels *r);                                /* CPU0, before CPU1 starts: who sounds, VOICES, the block's constants */
void reels_voices(Reels *r, int part, int parts);         /* the voices k % parts == part, into r->a[part], r->b[part] */
void reels_mix(Reels *r, float *L, float *R, float *rv, int n);   /* CPU0, both done: the tone, into L, R and the reverb's send */
void reels_block(Reels *r, float *L, float *R, float *rv, int n); /* all three on one core */
#endif
