/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the notes a key plays: a chord on a root (its type, spread and inversion, or built along a scale), or a scale's
 * own notes one to a key. */
#ifndef REEL_NOTES_H
#define REEL_NOTES_H
#include "dsp.h"

#define CHORD_MAX 8
enum { CH_M7, CH_M9, CH_M11, CH_SUS2, CH_SUS4, CH_QUARTAL, CH_MAJ7, CH_ADD9, CH_SCALE, CH_TYPES };
/* CH_SCALE (after 4ms's Ensemble Oscillator): the note played, moved down to the scale, then every STACK-th degree
 * above it (2: thirds), NOTES of them */
enum { SC_MINOR, SC_DORIAN, SC_PHRYGIAN, SC_MAJOR, SC_MIXOLYDIAN, SC_LYDIAN, SC_HARMONIC, SC_PENT_MIN, SC_PENT_MAJ, SC_TYPES };
enum { SP_CLOSE, SP_DROP2, SP_OPEN, SP_WIDE };          /* WIDE: across three octaves */

typedef struct {
    int type, spread, inversion;
    int scale, key, notes, stack;                       /* CH_SCALE: the scale, its key (0 C .. 11 B), 1 .. 8 notes, 2 .. 4 */
    int transpose;                                      /* semitones on every note */
} NoteParams;

int chord_notes(const NoteParams *p, int root, float *out);   /* MIDI notes of the chord on root, low to high as built */
int scale_note(int scale, int key, int j);              /* the scale's j-th note up from KEY's tonic (F2 .. E3) */
#endif
