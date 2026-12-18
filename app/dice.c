/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: DICE. Hold SAVE and press a black key:
 *   THROW:   the four lines' times. All in time with the tempo: line A a straight, dotted or triplet beat-ish value,
 *            B .. D any of the musical divisions, or now and then a ratio of A. No two lines alike if it can help it.
 *   REVERSE: the synth: an engine, its four VOICE knobs and its DRIVE, FILTER, F.ENV and SHAPE.
 * Each roll stays where the sound still plays: no filter shut, no howling resonance, no note too slow to hear in a
 * stab. Chord, scale, key, the delay's own settings, the loop and presets are left alone. UNDO (SAVE + OCT-) takes a
 * roll back, as it does INIT (the same buffer: the sound as a slot). Included by app.c, after UNDO.
 * Level: a rolled synth comes out about as loud as the power-on sound. A model of a stab's loudness from the rolled
 * settings (dice_level.h, fitted by tools/fit_dice_level.py to stabs played by the firmware on a PC) sets sw_trim,
 * the synth's level, which presets keep. */
#include "dice_level.h"

static uint32_t dc_rng = 0x5EED5A3Bu;
static uint32_t dc_rnd(uint32_t n) { dc_rng ^= dc_rng << 13; dc_rng ^= dc_rng >> 17; dc_rng ^= dc_rng << 5; return n ? dc_rng % n : 0u; }
static uint8_t dc_in(uint32_t lo, uint32_t hi) { return (uint8_t)(lo + dc_rnd(hi - lo + 1u)); }
static void dc_seed(void) { dc_rng ^= fm1_ms * 2654435761u + 0x9E3779B9u; if (!dc_rng) dc_rng = 1u; (void)dc_rnd(1u); }

/* DIV_NAME's places: 1/16 2, 1/8T 3, 1/8 5, 1/4T 6, 1/8D 7, 1/4 8, 5/16 9, 1/2T 10, 1/4D 11, 7/16 12, 1/2 13, 1/2D 14, 1 BAR 15 */
static const uint8_t DC_DIV_A[] = {5, 6, 7, 8, 11, 13};
static const uint8_t DC_DIV[] = {2, 3, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
static const uint8_t DC_RATIO[] = {5, 6, 8, 9, 10};    /* RATIO's places: A 1:2, 2:3, 3:2, 2:1, 3:1 */
#define DC_N(a) (sizeof (a) / sizeof (a)[0])

static void dc_times(void)
{
    uint32_t i, j, tries;
    for (i = 0; i < 4u; i++) {
        for (tries = 0; tries < 8u; tries++) {
            if (!i) { ln_sync[0] = LS_TEMPO; ln_div[0] = DC_DIV_A[dc_rnd(DC_N(DC_DIV_A))]; }
            else if (dc_rnd(4u) == 0u) { ln_sync[i] = LS_A; ln_ratio[i] = DC_RATIO[dc_rnd(DC_N(DC_RATIO))]; }
            else { ln_sync[i] = LS_TEMPO; ln_div[i] = DC_DIV[dc_rnd(DC_N(DC_DIV))]; }
            for (j = 0; j < i; j++)                     /* (the same as a line before: again) */
                if (ln_sync[j] == ln_sync[i] && (ln_sync[i] == LS_A ? ln_ratio[j] == ln_ratio[i] : ln_div[j] == ln_div[i])) break;
            if (j == i) break;
        }
    }
    ln_shown = 99u; ln_mode = 99u;                      /* (TIME's knobs: the line LINE picks, as rolled) */
}

static void dc_sound(void)
{
    uint32_t e = dc_rnd(ENG_TYPES), j;
    uint8_t *v = vknob[e];
    knob[K_ENGINE] = (uint8_t)e;
    switch (e) {
    case ENG_VA:    v[0] = dc_in(0, V_MAX[e][0]); v[1] = dc_in(0, 22); v[2] = dc_in(0, 14); v[3] = dc_in(0, 16); break;
    case ENG_FM:    v[0] = dc_in(0, V_MAX[e][0]); v[1] = dc_in(4, 24); v[2] = dc_in(8, 36); v[3] = dc_in(0, 10); break;
    case ENG_ORGAN: for (j = 0; j < 4u; j++) v[j] = dc_in(0, 8); if (v[0] < 4u && v[1] < 4u) v[dc_rnd(2u)] = dc_in(5, 8); break;
    case ENG_PHASE: v[0] = dc_in(0, V_MAX[e][0]); v[1] = dc_in(4, 20); v[2] = dc_in(8, 36); v[3] = dc_in(0, 20); break;
    case ENG_RESON: v[0] = dc_in(0, V_MAX[e][0]); v[1] = dc_in(6, 18); v[2] = dc_in(10, 34); v[3] = dc_in(4, 18); break;
    default:        v[0] = dc_in(0, V_MAX[e][0]); v[1] = dc_in(0, 20); v[2] = dc_in(0, 16); v[3] = dc_in(0, 20); break;
    }
    edrive[e] = dc_in(0, 10);
    sw_engine_shown = 99u;                              /* (VOICE's four and DRIVE: the engine's, as rolled) */
    knob[K_CUTOFF] = dc_in(14, 40); knob[K_RESO] = dc_in(0, 12); knob[K_ENV_AMT] = dc_in(4, 28);
    knob[K_FTYPE] = (uint8_t)dc_rnd(2u);               /* LP 24 or LP 12 (BP's level depends on where the notes fall, so the level
                                                         * can't be matched; HP leaves a stab thin) */
    knob[K_FATTACK] = dc_in(0, 10); knob[K_FDECAY] = dc_in(12, 40); knob[K_FSUSTAIN] = dc_in(0, 14); knob[K_FRELEASE] = dc_in(12, 36);
    knob[K_ATTACK] = dc_in(0, 12); knob[K_DECAY] = dc_in(18, 44); knob[K_SUSTAIN] = dc_in(0, 16); knob[K_RELEASE] = dc_in(16, 40);
}

/* the loudness model's inputs, from the settings as they stand (the same for the fit: tests/dice_level_data.c) */
static float dc_energy(float a, float d, float s, float r)     /* an envelope's energy over a 0.34 s stab, its release after */
{
    const float sr = 2000.0f, gate = 0.34f;
    float ta = sw_time(a), td = sw_time(d), tr = sw_time(r), sus = 0.05f * s, v = 0.0f, e = 0.0f;
    float kd = fm_expf(-6.91f / (td * sr)), kr = fm_expf(-6.91f / (tr * sr));
    uint32_t i, n = (uint32_t)((gate + 1.5f * tr + 0.05f) * sr), ng = (uint32_t)(gate * sr), na = (uint32_t)(ta * sr);
    for (i = 0; i < n; i++) {
        if (i < ng) v = i < na ? (float)i / (ta * sr) : sus + (v - sus) * kd;
        else v *= kr;
        e += v * v;
    }
    return e / sr;
}
static void dc_features(float *f)
{
    uint32_t e = knob[K_ENGINE] % ENG_TYPES, k, j, n = 0;
    float drv = edrive[e], cut = knob[K_CUTOFF], res = knob[K_RESO], env = knob[K_ENV_AMT];
    float fa = knob[K_FATTACK], fd = knob[K_FDECAY], fs = knob[K_FSUSTAIN], fr = knob[K_FRELEASE];
    float aa = knob[K_ATTACK], ad = knob[K_DECAY], as = knob[K_SUSTAIN], ar = knob[K_RELEASE];
    float ea = 10.0f * fm_log2f(dc_energy(aa, ad, as, ar) + 1e-6f) * 0.30103f;
    float ef = 10.0f * fm_log2f(dc_energy(fa, fd, fs, fr) + 1e-6f) * 0.30103f;
    for (k = 0; k < ENG_TYPES; k++) f[n++] = k == e ? 1.0f : 0.0f;
    for (k = 0; k < ENG_TYPES; k++) for (j = 0; j < 4u; j++) f[n++] = k == e ? 0.1f * (float)vknob[e][j] : 0.0f;   /* (the engine's own: VOICE's knobs follow at the next sw_apply) */
    f[n++] = 0.1f * drv; f[n++] = 0.1f * cut; f[n++] = 0.1f * res; f[n++] = 0.1f * env;
    f[n++] = 0.1f * fa; f[n++] = 0.1f * fd; f[n++] = 0.1f * fs; f[n++] = 0.1f * fr;
    f[n++] = 0.1f * aa; f[n++] = 0.1f * ad; f[n++] = 0.1f * as; f[n++] = 0.1f * ar;
    f[n++] = knob[K_FTYPE] == 1u ? 1.0f : 0.0f;
    f[n++] = 0.01f * as * ad; f[n++] = 0.01f * cut * cut; f[n++] = 0.01f * as * as; f[n++] = 0.01f * ad * ad;
    f[n++] = ea; f[n++] = ef * env * (1.0f / 40.0f); f[n++] = 0.01f * ea * ea;
}
_Static_assert(DC_NF == 6 + 6 * 4 + 12 + 1 + 4 + 3, "the model's inputs");
static int8_t dc_trim(void)                             /* the level that brings the settings to the power-on sound's */
{
    float f[DC_NF], y = 0.0f, t;
    uint32_t i;
    dc_features(f);
    for (i = 0; i < DC_NF; i++) y += DC_W[i] * f[i];
    t = 2.0f * (DC_TARGET - y);                         /* (half dB steps) */
    return (int8_t)(t < -24.0f ? -24 : t > 24.0f ? 24 : (int)(t + (t < 0.0f ? -0.5f : 0.5f)));
}

static void dc_roll(uint32_t what)                      /* 0: the times, 1: the synth. Undoable */
{
    pr_pack(un_buf); un_kind = UN_INIT; un_redo = 0;
    dc_seed();
    if (what) { dc_sound(); sw_trim = dc_trim(); } else dc_times();
    dc_ms = fm1_ms; sw_init_ms = 0; un_shown = 0; sw_turned = 0;
}
