/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the chord voice. One stab is a chord of up to six notes, each a voice from one of six engines (VA, FM,
 * ORGAN, PHASE, RESON, WAVE), then DRIVE, a 12 or 24 dB filter with its own envelope, and an amp envelope; GRIT on the sum; one LFO. */
#ifndef SOFTWAX_CHORD_H
#define SOFTWAX_CHORD_H
#include "dsp.h"

#ifndef SW_VOICES
#define SW_VOICES 16
#endif
#define VOICES SW_VOICES
#define CHORD_MAX 8

enum { CH_M7, CH_M9, CH_M11, CH_SUS2, CH_SUS4, CH_QUARTAL, CH_MAJ7, CH_ADD9, CH_SCALE, CH_TYPES };
/* CH_SCALE (after 4ms's Ensemble Oscillator): the chord is built in a scale: the note played, moved down to the scale,
 * then every STACK-th degree above it (2 thirds, 3 fourths, 4 fifths), NOTES of them */
enum { SC_MINOR, SC_DORIAN, SC_PHRYGIAN, SC_MAJOR, SC_MIXOLYDIAN, SC_LYDIAN, SC_HARMONIC, SC_PENT_MIN, SC_PENT_MAJ, SC_TYPES };
enum { ENG_VA, ENG_FM, ENG_ORGAN, ENG_PHASE, ENG_RESON, ENG_WAVE, ENG_TYPES };
#define WT_TABLES 8                                     /* WAVE: the tables, each WT_FRAMES cycles to move through */
#define WT_FRAMES 8
#define WT_FRAME 484                                    /* a cycle in four sizes, each with its first sample again after it:
                                                           256 (64 harmonics), 128 (32), 64 (16), 32 (8) */
#define WT_LEN (WT_FRAMES * WT_FRAME)
#define MODES 8                                         /* RESON: the partials a struck note rings with */
enum { PD_SAW, PD_SQUARE, PD_PULSE, PD_DOUBLE, PD_RESO, PD_RESO2, PD_TYPES };   /* PHASE's waves */
enum { W_SAW, W_SQUARE, W_TRI, W_TYPES };
enum { LFO_SINE, LFO_TRI, LFO_SH };
enum { LD_CUTOFF, LD_PITCH, LD_PAN, LD_AMP, LD_PW, LD_INDEX,
       LD_SEND, LD_FB, LD_ECUT, LD_ERESO, LD_REVERB, LD_RESO, LD_ATTACK, LD_RELEASE, LD_ENVAMT, LD_COUNT };   /* (then the echoes', the reverb's and the filter's RESO: engine_post; the amp envelope's ATTACK and RELEASE) */
enum { SP_CLOSE, SP_DROP2, SP_OPEN, SP_WIDE };          /* WIDE: across three octaves */
enum { FT_LP, FT_BP, FT_HP };                             /* the filter: low pass (12 or 24 dB), band pass, high pass (12 dB) */

typedef struct {
    /* CHORD */ int type, spread, inversion;
    int transpose; float glide; int choke;                /* KEYS: semitones on every note; chord_retune's glide (s, a third
                                                             of the way); a stab fades the last chord's tails (else they ring) */
    /* SCALE */ int scale, key, notes, stack;               /* CH_SCALE: the scale, its key (0 C .. 11 B), 2..8 notes, 2..4 */
    /* KEYS NOTES */ uint32_t own;                        /* white keys held (bit j: the j-th from the left): the SCALE's notes
                                                             from KEY's tonic up, played as they are (0: the chord as built) */
    int own_shift;                                        /* semitones on an own voicing (the LOOP's SHIFT and a key's move) */
    /* ENGINE*/ int engine;
    /* VA    */ int wave; float pw, detune, noise, sub;    /* SAW, SQUARE, TRI; pw 0.05..0.95 (SQUARE); detune in cents;
                                                             noise, sub 0..1. detune also spreads FM's two carriers */
    /* FM    */ float ratio, index, idecay, isus, fmfb;   /* the modulator's ratio to the note; index (0..8); its envelope:
                                                             decay (s) to isus (0..1) of index; the modulator's feedback 0..1 */
    /* ORGAN */ float bar[3], perc, click;                /* drawbars 8', 4', 2 2/3' (0..1); percussion (2nd harmonic,
                                                             decaying) and key click, 0..1 */
    /* PHASE */ int pwave; float bend;                      /* a cosine whose phase is bent: how far (0..1); the bend falls
                                                             as FM's index does (idecay, isus); detune its second line */
    /* RESON */ float mat, bright, ring, strike;            /* what is struck (0 string, 1/3 stiff wire, 2/3 bar, 1 bell); how
                                                             bright the blow and the body; the fundamental's time to -60 dB
                                                             (s); where it is struck (0 the end .. 1 the middle) */
    /* WAVE  */ int wtable; float wpos, wmotion;            /* the table; where in it (0..1); how far each stab's filter envelope
                                                             moves it on (0..1); detune its second line */
    const int16_t *wt;                                    /* the table's cycles (wt_build); 0: silent */
    /* GRIT  */ float drive, grit;                        /* drive: before the filter, asymmetric (0..1);
                                                             grit: a sampler's lower rate and fewer bits (0..1) */
    /* AMP   */ float a, d, s, r;                         /* seconds, sustain 0..1 */
    /* FILTER*/ float cutoff, reso, fenv, keytrack; int poles, ftype;  /* cutoff Hz, reso 0..1, fenv octaves, keytrack 0..1, 2 or 4 */
    /* FENV  */ float fa, fd, fs, fr;
    /* LFO   */ float lfo_rate; int lfo_shape; float lfo_depth; int lfo_dest;   /* Hz; depth: octaves / semitones / 0..1 */
    float lfo_lock;                                       /* < 0: free at lfo_rate; else the LFO's phase (0..1), synced */
    /* LFO 2 */ float lfo2_rate; int lfo2_shape; float lfo2_depth; int lfo2_dest; float lfo2_lock;   /* as LFO's; both
                                                             on one destination add */
    float level, width;                                   /* width: the notes spread across the stereo field */
} ChordParams;

typedef struct { int stage; float v; } Env;               /* 0 off, 1 attack, 2 decay/sustain, 3 release */

typedef struct {
    int on, chord, age;
    int choke;                                            /* a new stab came: fade out in ~5 ms */
    Rng rng;                                              /* its own noise (ORGAN's click, VA's noise): either core */
    float note, freq, vel, pan;
    float to; int idx;                                    /* the note it glides to (chord_retune); its place in the chord */
    float p1, p2, psub;                                   /* phases 0..1 */
    float ic1[2], ic2[2];                                 /* two SVF stages */
    Env amp, fe;
    float g, k;                                           /* the filter's coefficients this block */
    float dcx, dcy;                                       /* DRIVE's DC blocker */
    float pm[2], fbz[2], fmi;                             /* FM: each carrier's modulator (phase, last output); the index envelope */
    float tri[2];                                         /* VA: the triangles' integrators */
    float ms[MODES], mc[MODES];                           /* RESON: each partial, as a point going round and in */
    float perc, clk;                                      /* ORGAN: percussion and click envelopes */
} Voice;

typedef struct {                                          /* a block's control-rate values (chord_prep) */
    float cut_lfo, pitch_lfo, pan_lfo, amp_lfo, fenv;           /* fenv: ENV AMT this block (an LFO on it: +-2.5 octaves) */
    float send_lfo, fb_lfo, ecut_lfo, ereso_lfo, rev_lfo;     /* -depth .. +depth each: engine_post's */
    float ai, dc, rc, rck, fai, fkd, fkr, detune, pw, index, bend, fbk, kidc, pdc, cdc, k, gain, dg, tb, dn;
    float mr[MODES], mq[MODES];                           /* RESON: each partial's ratio to the note, its decay a sample */
    float mmat, mbright, mring;                           /* .. made for these (ring 0: not yet) */
    float wpos;                                           /* WAVE: POSITION with the LFOs' INDEX */
} ChordBlock;

typedef struct {
    ChordParams p;
    ChordBlock blk;
    Voice v[VOICES];
    int chord_id, age, root;
    int room;                                             /* the notes there is time for (VOICES, or what an overload taught) */
    float lfo_ph, lfo_v, lfo_sh;
    float lfo2_ph, lfo2_v, lfo2_sh; Rng lfo2_rng;         /* (its own noise: LFO's sequence stays as it was) */
    float hold[2], hold_ph;                               /* GRIT's sample-and-hold */
    Rng rng;
} Chord;

void chord_init(Chord *c);
int  chord_notes(const ChordParams *p, int root, float *out);      /* MIDI notes of the chord on root */
void chord_on(Chord *c, int root, float vel);                     /* a stab: the chord's notes start */
void chord_off(Chord *c);                                         /* the stab's notes release */
int  chord_count(const Chord *c);                                 /* the notes sounding, not fading from CHOKE */
int  chord_shed(Chord *c, int max);                                /* fading notes let go, the oldest first, until max sound */
void chord_retune(Chord *c);                                      /* the sounding chord glides to the params' notes */
void chord_block(Chord *c, float *L, float *R, int n);            /* adds into L, R: the three below */
void chord_prep(Chord *c, int n);                                  /* the block's control-rate values */
void chord_voices(Chord *c, float *L, float *R, int n, int first, int step);   /* those voices, adds into L, R */
void chord_grit(Chord *c, float *L, float *R, int n);              /* GRIT on the sum, in place */
void wt_build(int16_t *out, float *tmp, int table);                /* WAVE: a table's cycles into out (WT_LEN), tmp 256 floats */

#endif
