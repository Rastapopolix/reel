/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the sub-bass. One mono voice under the chords: a sine with a little of its octave and a soft fold for weight
 * on small speakers, a gentle low-pass, a short attack and a release; notes glide a few ms (legato). Dry, beside the
 * drums: not into the delay or the reverb. The line itself (which notes, when) is the app's (bass in app.c). */
#ifndef SOFTWAX_BASS_H
#define SOFTWAX_BASS_H
#include "dsp.h"

typedef struct {
    float level;                                          /* 0..1 */
    float hz, hz_to, ph, env, gate, lp, kg;               /* pitch now, its target, phase, envelope, gate, filter, glide */
    float tone;                                           /* 0 dark (the low-pass at 200 Hz) .. 1 bright (1.2 kHz, more octave) */
    int hold;                                             /* samples until the note lets go (0: held until bass_off) */
    float duck, duck_to;                                  /* the kick's dip: now, and where it heads (bass_duck) */
} Bass;

void bass_init(Bass *b);
void bass_note(Bass *b, int note, float vel, int hold);   /* between blocks; legato if sounding; hold: samples (0: on) */
void bass_off(Bass *b);
void bass_duck(Bass *b);                                  /* a kick now: the line dips under it, back in ~0.1 s */
void bass_block(Bass *b, float *L, float *R, int n);      /* adds into L, R */
#endif
