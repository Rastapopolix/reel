/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the voices. One pool of notes shared by the six reels, the keys and the pulse. Each of those is a bus: its
 * SOUND's notes summed, then its own TONE (a low-pass), level, pan, and its sends into the echoes and the reverb; its
 * ATTACK and RELEASE are its notes'. The tape's voices (the reels') follow the deck's pitch as a tape would; the keys
 * don't. The cap: one note more than that takes the quietest (let go quickly, so an overload never clicks). Made at
 * half the rate (dark, long sounds at half the cost), then interpolated.
 * The two cores share the voices: reels_prep on CPU0 before CPU1 starts, then reels_voices(r, 0, 2) on CPU0 and
 * (r, 1, 2) on CPU1 at once (a voice is only ever one core's: k % 2), then reels_mix on CPU0 once both are done.
 * reels_block does all three, on one core (the PC, the tests). */
#ifndef REEL_REELS_H
#define REEL_REELS_H
#include "dsp.h"
#include "drums.h"

#define RL_V 48                                           /* notes sounding at most, tails included */
#define RL_HALF (BLOCK / 2)                               /* a block at half rate */
#define RL_BUSES 8                                        /* the reels A .. F, the keys, the pulse */
#define RL_REELS_N 6                                      /* the first of them: the reels */
#define RB_KEYS 6
#define RB_PULSE 7
/* kept by number (presets): new ones at the end */
enum { RS_PAD, RS_SINE, RS_FM, RS_FILTER, RS_ORGAN, RS_BELL, RS_REED, RS_COUNT, RS_DRUMS = RS_COUNT, RS_SOUNDS };   /* (DRUMS: a reel's alone, not a voice: drums.h) */
enum { SW_TONE, SW_LEVEL, SW_PAN, SW_ECHO, SW_PITCH, SW_DESTS };   /* SWAY's DEST, kept by number too */

typedef struct {
    float note, vel;
    float ph[2], inc[2];                                  /* PAD, FILTER, REED: two saws; the others: carrier and modulator */
    float env, gate, idx;                                 /* idx: FM's and BELL's brightness, falling */
    float f[2];                                           /* FILTER: its own low-pass */
    int hold;                                             /* half-rate samples until it lets go (a held key: RL_HELD) */
    float br;                                             /* its brightness, 0 .. 1 (a worn reel's tone falls) */
    float dk, d[2];                                       /* a faded note's own low-pass (LAYERS): how open, 0: none; its state */
    float wd, wph;                                        /* its wow: depth in semitones (a worn reel's), its phase */
    uint8_t snd, bus, quick;                              /* quick: taken for another, going in 0.08 s */
    uint8_t key;                                          /* the key that holds it (0: none; it lets go by itself) */
} RlVoice;
#define RL_HELD 0x7FFFFFFF

typedef struct {                                          /* a bus, as the app sets it */
    float level;                                          /* 0 .. */
    float pan;                                            /* -1 .. 1 */
    float cut;                                            /* TONE's low-pass, Hz (as PAD has it; the bells and sines open two octaves more) */
    float att, rel;                                       /* seconds */
    float echo, rev;                                      /* its sends, 0 .. 1 */
    int sound;                                            /* RS_* */
    float rate;                                           /* a reel's SPEED, for its drums (the notes come at their own pitch) */
} RlBus;

typedef struct {
    RlBus b[RL_BUSES];
    int cap;                                              /* notes held at once */
    int sounding;                                         /* the notes sounding now, tails too (the app shows it) */
    float bend;                                           /* the deck's pitch, semitones: glides there (bend_now), as a motor does */
    float bend_now;
    float run;                                            /* the motor, 1 .. 0 (BRAKE: every pitch falls with it) */
    struct { float hz, depth, spread, ph; int dest; } sway;   /* SWAY: one slow sine, each reel SPREAD further round it */
    RlVoice v[RL_V];
    /* the buses' state */
    float lp[RL_BUSES][4], g[RL_BUSES][2], y[5];
    /* a block's: reels_prep's, for the two cores */
    float ka[RL_BUSES], kr[RL_BUSES], kf[RL_BUSES], kidx, kq;
    float tl[RL_BUSES], tr[RL_BUSES], se[RL_BUSES], sr[RL_BUSES];
    int act[RL_V], n_act;                                 /* the voices sounding this block */
    float l[2][RL_BUSES][RL_HALF], r[2][RL_BUSES][RL_HALF];   /* each core's sum of each bus */
    uint8_t on[2][RL_BUSES];                              /* a bus that core put a note in this block */
    /* DRUMS: a kit a reel, one set of sounds; a block's sum of what goes into the sends; TONE on that */
    DrumSet drums;
    DrumKit kit[RL_REELS_N];
    Rng drng[2];
    uint8_t dr_on[RL_REELS_N], dr_any, dr_dx[RL_REELS_N];                                 /* (dr_dx: made this block) */
    float drt[RL_REELS_N], dx[RL_REELS_N][RL_HALF], dlp[RL_REELS_N][2];
    int done[2];                                          /* a core's sum made this block (a stalled CPU1: not) */
} Reels;

void reels_init(Reels *r);
int reels_note(Reels *r, int bus, float note, float vel, float hold_s, float bright);   /* held hold_s, then let go. Its voice (-1: none) */
int reels_key(Reels *r, int bus, float note, float vel, int key);   /* held until reels_key_off(key) */
void reels_key_off(Reels *r, int key);                    /* 0: every key's */
void reels_drum(Reels *r, int bus, int voice, float vel, float semis);   /* a hit of reel bus's kit (DR_*), a little off its pitch */
void reels_off(Reels *r, uint32_t buses);                 /* those buses' notes let go (bits) */
void reels_prep(Reels *r);                                /* CPU0, before CPU1 starts */
void reels_voices(Reels *r, int part, int parts);         /* the voices k % parts == part */
void reels_mix(Reels *r, float *L, float *R, float *eL, float *eR, float *rv, int n);   /* CPU0, both done: added into the mix, the echoes' and the reverb's sends */
void reels_block(Reels *r, float *L, float *R, float *eL, float *eR, float *rv, int n); /* all three on one core */
#endif
