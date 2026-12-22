/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the notes a key plays (notes.h). The chord builder is Soft Wax's. */
#include "notes.h"

static const int8_t INTERVALS[CH_TYPES][CHORD_MAX + 1] = {     /* first: the count */
    [CH_M7]      = {4, 0, 3, 7, 10},
    [CH_M9]      = {5, 0, 3, 7, 10, 14},
    [CH_M11]     = {6, 0, 3, 7, 10, 14, 17},
    [CH_SUS2]    = {3, 0, 2, 7},
    [CH_SUS4]    = {4, 0, 5, 7, 10},
    [CH_QUARTAL] = {4, 0, 5, 10, 15},
    [CH_MAJ7]    = {4, 0, 4, 7, 11},
    [CH_ADD9]    = {4, 0, 4, 7, 14},
    [CH_SCALE]   = {0},                                          /* (built: chord_notes) */
};

/* each scale's notes above its key, as bits (bit i: i semitones) */
static const uint16_t SCALE_BITS[SC_TYPES] = {
    [SC_MINOR] = 0x5AD, [SC_DORIAN] = 0x6AD, [SC_PHRYGIAN] = 0x5AB, [SC_MAJOR] = 0xAB5, [SC_MIXOLYDIAN] = 0x6B5,
    [SC_LYDIAN] = 0xAD5, [SC_HARMONIC] = 0x9AD, [SC_PENT_MIN] = 0x4A9, [SC_PENT_MAJ] = 0x295};

int scale_note(int scale, int key, int j)
{
    uint32_t bits = SCALE_BITS[scale >= 0 && scale < SC_TYPES ? scale : 0];
    int deg[12], nd = 0, base = 41 + (((key % 12) + 12 - 5) % 12);   /* place 0: KEY's tonic, F2 .. E3 */
    for (int i = 0; i < 12; i++) if ((bits >> i) & 1u) deg[nd++] = i;
    return base + 12 * (j / nd) + deg[j % nd];
}

int chord_notes(const NoteParams *p, int root, float *out)
{
    int notes[CHORD_MAX], n;
    if (p->type == CH_SCALE) {
        uint32_t bits = SCALE_BITS[p->scale >= 0 && p->scale < SC_TYPES ? p->scale : 0];
        int deg[12], nd = 0, key = ((p->key % 12) + 12) % 12, st = p->stack < 1 ? 1 : p->stack > 6 ? 6 : p->stack;
        for (int i = 0; i < 12; i++) if ((bits >> i) & 1u) deg[nd++] = i;
        int rel = ((root - key) % 12 + 12) % 12, base = root - rel, d = 0;   /* the note played, down to the scale */
        for (int i = 0; i < nd; i++) if (deg[i] <= rel) d = i;
        n = p->notes < 1 ? 1 : p->notes > CHORD_MAX ? CHORD_MAX : p->notes;
        for (int i = 0; i < n; i++) {
            int k = d + i * st;
            notes[i] = base + 12 * (k / nd) + deg[k % nd];
        }
    } else {
        const int8_t *iv = INTERVALS[p->type >= 0 && p->type < CH_TYPES ? p->type : 0];
        n = iv[0];
        for (int i = 0; i < n; i++) notes[i] = root + iv[1 + i];
    }
    for (int k = 0; k < p->inversion % n; k++) {               /* inversion: the lowest goes up an octave */
        int lo = 0;
        for (int i = 1; i < n; i++) if (notes[i] < notes[lo]) lo = i;
        notes[lo] += 12;
    }
    /* sort, low to high */
    for (int i = 1; i < n; i++) for (int j = i; j > 0 && notes[j] < notes[j - 1]; j--) {
        int t = notes[j]; notes[j] = notes[j - 1]; notes[j - 1] = t;
    }
    if (p->spread == SP_DROP2 && n >= 3) notes[n - 2] -= 12;      /* the second from the top drops an octave */
    if (p->spread == SP_OPEN) for (int i = 1; i < n; i += 2) notes[i] += 12;   /* every other note up */
    if (p->spread == SP_WIDE) for (int i = 1; i < n; i++) notes[i] += 12 * (i % 3);   /* over three octaves */
    for (int i = 0; i < n; i++) out[i] = (float)(notes[i] + p->transpose);   /* TRANSPOSE: the whole chord, as built */
    return n;
}
