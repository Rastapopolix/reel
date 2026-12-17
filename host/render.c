/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: render the demo scenes to WAV files (host only).
 *   render OUT_DIR [scene]     every scene, or the one named; prints each file's peak, RMS and the time taken */
#include "../dsp/engine.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define BPM 110.0f
#define STEP (60.0f / BPM / 4.0f)           /* a 16th, seconds */
#define T(steps) ((float)(steps) * STEP)    /* a delay time in 16ths */

static Engine E;
static int16_t POOL[POOL_SAMPLES];        /* the delay's pool (on the FM-1, its audio arena) */

/* ---- the groove: offbeat stabs, a bar of 16 steps ---- */
static const int ROOTS[8] = {48, 48, 48, 48, 53, 53, 48, 48};          /* C minor: Cm9 x4, Fm9 x2, Cm9 x2 */
static int gate_left;

static void stab_hook(int root);
static void stab(int root, float vel, int gate) { engine_stab(&E, root, vel); gate_left = gate; stab_hook(root); }

static void offbeats(int bar, int st)              /* the classic: every offbeat eighth */
{
    if (st == 2 || st == 6 || st == 10 || st == 14) stab(ROOTS[bar % 8], st == 10 ? 0.9f : 0.75f, 1);
}

static void sparse(int bar, int st)                /* one stab a bar, on the 2's offbeat: room for the echoes */
{
    if (st == 6) stab(ROOTS[bar % 8], 0.85f, 1);
}

/* ---- the scenes ---- */
typedef struct {
    const char *name, *about;
    int bars;
    void (*setup)(void);
    void (*step)(int bar, int st);                 /* each 16th: stabs and changes */
} Scene;

static void lines(float t0, float t1, float t2, float t3)
{
    float t[4] = {t0, t1, t2, t3};
    for (int i = 0; i < 4; i++) E.delay.p.l[i].time = t[i];
    float mx[4];
    for (int i = 0; i < 4; i++) mx[i] = fmaxf(t[i] * 1.3f, 0.3f);
    if (!delay_alloc(&E.delay, mx)) { fprintf(stderr, "delay times do not fit the pool\n"); exit(1); }
}

/* 00: the chord voice alone, through its engines, four bars each: VA saw, VA square with PWM, VA triangle,
 * FM (an electric piano), FM (a stab: ratio 2, a quick index, some drive), ORGAN */
static void s_dry_setup(void)
{
    E.chord.p.d = 0.25f; E.chord.p.fenv = 1.0f;
    E.m.send = 0.0f; E.m.rv_dry = 0.12f; E.m.rv_wet = 0.0f;
}
static void s_dry_step(int bar, int st)
{
    ChordParams *c = &E.chord.p;
    if (st == 0 && bar % 4 == 0) {
        int k = bar / 4;
        c->engine = k < 3 ? ENG_VA : k < 5 ? ENG_FM : ENG_ORGAN;
        c->wave = k == 1 ? W_SQUARE : k == 2 ? W_TRI : W_SAW;
        c->lfo_dest = k == 1 ? LD_PW : LD_CUTOFF; c->lfo_rate = k == 1 ? 0.6f : 0.1f; c->lfo_depth = k == 1 ? 0.8f : 0.0f;
        c->cutoff = k == 2 ? 3000.0f : k >= 3 ? 4000.0f : 1400.0f;
        if (k == 3) { c->ratio = 1.0f; c->index = 2.5f; c->idecay = 0.3f; c->isus = 0.2f; c->fmfb = 0.0f; c->detune = 4.0f; }
        if (k == 4) { c->ratio = 2.0f; c->index = 4.0f; c->idecay = 0.12f; c->isus = 0.15f; c->fmfb = 0.15f;
                      c->drive = 0.4f; c->cutoff = 1600.0f; c->detune = 6.0f; }
        if (k == 5) { c->drive = 0.0f; }
        if (k == 5) { c->d = 0.3f; c->detune = 3.0f; }
    }
    offbeats(bar, st);
}

/* 01: MULTI, TAPE: four taps (3/16 left, 1/4 right, 1/2 centre, 3/8 wide), the filter breathing slowly */
static void s_multi_setup(void)
{
    E.delay.p.mode = DM_MULTI; E.delay.p.character = DC_TAPE;
    lines(T(3), T(4), T(8), T(6));
    LineParams l[4] = { {T(3), 0.45f, 0.55f, -0.8f}, {T(4), 0.40f, 0.5f, 0.8f}, {T(8), 0.35f, 0.35f, 0.0f}, {T(6), 0.25f, 0.3f, 0.4f} };
    for (int i = 0; i < 4; i++) E.delay.p.l[i] = l[i];
    E.chord.p.lfo_rate = 0.06f; E.chord.p.lfo_depth = 1.3f; E.chord.p.lfo_dest = LD_CUTOFF;
    E.m.send = 0.55f;
}

/* 02: DUAL: two ping-pongs, a quick bright one (3/16) and a slow dark one (1/4 triplet x2) */
static void s_dual_setup(void)
{
    E.delay.p.mode = DM_DUAL; E.delay.p.character = DC_TAPE;
    lines(T(3), T(3), T(16.0f / 3.0f * 1.5f), T(16.0f / 3.0f * 1.5f));
    LineParams l[4] = { {T(3), 0.55f, 0.5f, -1.0f}, {T(3), 0.55f, 0.5f, 1.0f}, {T(8), 0.5f, 0.35f, -0.5f}, {T(8), 0.5f, 0.35f, 0.5f} };
    for (int i = 0; i < 4; i++) E.delay.p.l[i] = l[i];
    E.m.send = 0.5f;
}

/* 03: CASCADE: one stab a bar; A (1/8) into B (3/16) into C (1/4) into D (1/2) */
static void s_cascade_setup(void)
{
    E.delay.p.mode = DM_CASCADE; E.delay.p.character = DC_TAPE;
    lines(T(2), T(3), T(4), T(8));
    LineParams l[4] = { {T(2), 0.2f, 0.45f, -0.6f}, {T(3), 0.3f, 0.45f, 0.6f}, {T(4), 0.35f, 0.45f, -0.3f}, {T(8), 0.45f, 0.5f, 0.3f} };
    for (int i = 0; i < 4; i++) E.delay.p.l[i] = l[i];
    E.m.send = 0.8f;
}

/* 04: CROSS: the four lines feed each other: the echoes smear into a wash */
static void s_cross_setup(void)
{
    E.delay.p.mode = DM_CROSS; E.delay.p.character = DC_TAPE;
    lines(T(3), T(4), T(5), T(7));
    LineParams l[4] = { {T(3), 0.8f, 0.4f, -0.7f}, {T(4), 0.8f, 0.4f, 0.7f}, {T(5), 0.8f, 0.4f, -0.3f}, {T(7), 0.8f, 0.4f, 0.3f} };
    for (int i = 0; i < 4; i++) E.delay.p.l[i] = l[i];
    E.delay.p.cutoff = 2600.0f;
    E.m.send = 0.6f;
}

/* 05: THROWS: a dry groove, the last stab of every other bar thrown into the delay; then A's time
 * glides from 3/16 to 1/4 (RESAMPLE: the echoes bend), feedback past 100 % swells, and PURGE clears it */
static void s_throw_setup(void)
{
    E.delay.p.mode = DM_MULTI; E.delay.p.character = DC_RESAMPLE; E.delay.p.glide = 0.6f;
    lines(T(3), T(4), T(8), T(6));
    LineParams l[4] = { {T(3), 0.55f, 0.6f, -0.6f}, {T(4), 0.5f, 0.5f, 0.6f}, {T(8), 0.3f, 0.3f, 0.0f}, {T(6), 0.0f, 0.0f, 0.0f} };
    for (int i = 0; i < 4; i++) E.delay.p.l[i] = l[i];
    E.m.send = 0.06f;
}
static void s_throw_step(int bar, int st)
{
    if (bar < 14 && bar % 2 == 1 && st == 13) engine_throw(&E);
    if (bar == 6 && st == 0) E.delay.p.l[0].time = T(4);           /* the glide */
    if (bar == 8 && st == 0) E.delay.p.l[0].time = T(3);
    if (bar >= 10 && bar < 13) { for (int i = 0; i < 3; i++) E.delay.p.l[i].fb = 1.12f; E.delay.p.cutoff = 2200.0f; }
    if (bar == 13 && st == 8) { delay_purge(&E.delay); for (int i = 0; i < 3; i++) E.delay.p.l[i].fb = 0.5f; }
    if (bar < 10 || bar >= 14) offbeats(bar, st);
    else if (bar == 10 && st == 14) { engine_throw(&E); stab(ROOTS[bar % 8], 0.9f, 1); }
}

/* 06: DIGITAL then TAPE: A's time jumps between 3/16 and a triplet 1/8 every two bars. DIGITAL crossfades;
 * TAPE glides, so the echoes bend in pitch and wobble */
static void s_char_setup(void)
{
    E.delay.p.mode = DM_MULTI; E.delay.p.character = DC_DIGITAL; E.delay.p.glide = 0.25f;
    lines(T(3), T(4), T(8), T(6));
    LineParams l[4] = { {T(3), 0.6f, 0.7f, 0.0f}, {T(4), 0.0f, 0.0f, 0.0f}, {T(8), 0.0f, 0.0f, 0.0f}, {T(6), 0.0f, 0.0f, 0.0f} };
    for (int i = 0; i < 4; i++) E.delay.p.l[i] = l[i];
    E.m.send = 0.6f;
}
static void s_char_step(int bar, int st)
{
    if (st == 0 && bar % 2 == 0) E.delay.p.l[0].time = (bar / 2) % 2 ? T(4.0f / 3.0f * 2.0f) : T(3);
    if (bar == 8 && st == 0) { E.delay.p.character = DC_TAPE; E.delay.p.tape = 0.8f; }
    offbeats(bar, st);
}

/* 07: HOLD and REVERSE: four bars build the echoes, A holds its loop while the stabs stop, then B plays
 * backwards under new stabs */
static void s_hold_setup(void)
{
    E.delay.p.mode = DM_MULTI; E.delay.p.character = DC_TAPE;
    lines(T(8), T(6), T(4), T(3));
    LineParams l[4] = { {T(8), 0.5f, 0.6f, -0.5f}, {T(6), 0.5f, 0.5f, 0.5f}, {T(4), 0.3f, 0.3f, 0.0f}, {T(3), 0.3f, 0.3f, 0.0f} };
    for (int i = 0; i < 4; i++) E.delay.p.l[i] = l[i];
    E.m.send = 0.6f;
}
static void s_hold_step(int bar, int st)
{
    if (bar == 4 && st == 0) { E.delay.p.l[0].hold = 1; E.delay.p.l[1].level = E.delay.p.l[2].level = E.delay.p.l[3].level = 0.0f; }
    if (bar == 8 && st == 0) { E.delay.p.l[0].hold = 0; E.delay.p.l[1].level = 0.5f; E.delay.p.l[1].rev = 1; E.delay.p.l[1].fb = 0.6f; }
    if (bar == 12 && st == 0) E.delay.p.l[1].rev = 0;
    if (bar < 4 || bar >= 8) offbeats(bar, st);
}

/* 08: RESO: resonant sweeps on the echoes, by hand as a dub engineer would. Bars 1-8 low-pass: a slow sweep down
 * and up with RESO rising; bars 9-12 band-pass, swept quickly; bars 13-16 one stab a bar into a ringing loop, the cutoff falling */
static void s_reso_setup(void)
{
    E.delay.p.mode = DM_MULTI; E.delay.p.character = DC_TAPE;
    lines(T(3), T(4), T(8), T(6));
    LineParams l[4] = { {T(3), 0.7f, 0.6f, -0.7f}, {T(4), 0.65f, 0.55f, 0.7f}, {T(8), 0.4f, 0.3f, 0.0f}, {T(6), 0.0f, 0.0f, 0.0f} };
    for (int i = 0; i < 4; i++) E.delay.p.l[i] = l[i];
    E.delay.p.reso = 0.5f; E.delay.p.cutoff = 2500.0f;
    E.m.send = 0.45f;
}
static void s_reso_step(int bar, int st)
{
    float pos = (float)bar + (float)st / 16.0f;
    if (bar < 8) {                                   /* LP: 2.5 kHz down to 300 Hz and back, RESO 0.5 -> 0.85 */
        float u = pos / 8.0f, sweep = 0.5f - 0.5f * cosf(TWO_PI * u);
        E.delay.p.fmode = DF_LP; E.delay.p.reso = 0.5f + 0.35f * u;
        E.delay.p.cutoff = 2500.0f * exp2f(-3.0f * sweep);
    } else if (bar < 12) {                            /* BP: one sweep a bar, 400 Hz to 3.2 kHz */
        float u = pos - (float)bar;
        E.delay.p.fmode = DF_BP; E.delay.p.reso = 0.8f;
        E.delay.p.cutoff = 400.0f * exp2f(3.0f * (0.5f - 0.5f * cosf(TWO_PI * u)));
    } else {                                          /* one stab a bar into a ringing loop: LP, RESO high, 78 % */
        E.delay.p.fmode = DF_LP; E.delay.p.reso = 0.88f;
        E.delay.p.cutoff = 1400.0f * exp2f(-1.5f * (pos - 12.0f) / 4.0f);
        E.delay.p.l[0].fb = E.delay.p.l[1].fb = 0.78f;
        E.m.send = 0.9f;
    }
    if (bar < 12) offbeats(bar, st); else sparse(bar, st);
}

/* 09: DARK: Basic Channel / Rhythm & Sound territory. A minor 7th through a 24 dB low-pass at a few hundred hertz
 * with a short filter thwack, DRIVE before it and GRIT after; a dark, slightly resonant echo; hiss and crackle.
 * Bars 9-16 the cutoff opens a little and closes again, by hand */
static void s_dark_setup(void)
{
    ChordParams *c = &E.chord.p;
    c->type = CH_M7; c->spread = SP_CLOSE; c->engine = ENG_VA; c->wave = W_SAW; c->detune = 9.0f; c->sub = 0.25f;
    c->drive = 0.6f; c->grit = 0.35f; c->level = 0.85f;
    c->a = 0.001f; c->d = 0.22f; c->s = 0.0f; c->r = 0.1f;
    c->poles = 4; c->cutoff = 420.0f; c->reso = 0.3f; c->fenv = 1.6f; c->keytrack = 0.2f;
    c->fa = 0.001f; c->fd = 0.09f; c->fs = 0.0f; c->fr = 0.08f;
    c->lfo_rate = 0.05f; c->lfo_depth = 0.3f; c->lfo_dest = LD_CUTOFF; c->width = 0.4f;
    E.chorus.p.mix = 0.35f; E.chorus.p.rate = 0.25f;
    E.delay.p.mode = DM_MULTI; E.delay.p.character = DC_TAPE; E.delay.p.tape = 0.6f;
    lines(T(3), T(4), T(8), T(6));
    LineParams l[4] = { {T(3), 0.6f, 0.6f, -0.7f}, {T(4), 0.55f, 0.5f, 0.7f}, {T(8), 0.35f, 0.3f, 0.0f}, {T(6), 0.0f, 0.0f, 0.0f} };
    for (int i = 0; i < 4; i++) E.delay.p.l[i] = l[i];
    E.delay.p.hp = 220.0f; E.delay.p.cutoff = 1300.0f; E.delay.p.reso = 0.4f; E.delay.p.drive = 0.5f;
    E.reverb.p.type = RV_HALL; E.reverb.p.size = 0.7f; E.reverb.p.decay = 3.5f; E.reverb.p.damp = 2500.0f;
    E.m.send = 0.5f; E.m.rv_dry = 0.2f; E.m.rv_wet = 0.4f;
    E.tape.p.drive = 0.5f; E.tape.p.wow = 0.4f; E.tape.p.flutter = 0.3f; E.tape.p.hiss = 0.22f; E.tape.p.crackle = 0.4f;
}
static void s_dark_step(int bar, int st)
{
    if (bar >= 8) {
        float u = ((float)(bar - 8) + (float)st / 16.0f) / 8.0f;
        E.chord.p.cutoff = 420.0f * exp2f(1.3f * sinf(PI * u));       /* up about an octave and a third, then back */
    }
    offbeats(bar, st);
}

/* 10: the drums under the dark scene: a one drop (KICK and SNARE on the 3), HATS on the offbeat eighths, PERC answering;
 * bars 9-16 a steppers kick on every beat. No hiss */
static void s_drums_setup(void)
{
    s_dark_setup();
    E.tape.p.hiss = 0.0f; E.tape.p.crackle = 0.0f;
}
static void s_drums_step(int bar, int st)
{
    s_dark_step(bar, st);
    if (st == 8 || (bar >= 8 && st % 4 == 0)) drums_hit(&E.drums, DR_KICK, 0.9f);
    if (st == 8) drums_hit(&E.drums, DR_SNARE, 0.8f);
    if (st % 4 == 2) drums_hit(&E.drums, DR_HATS, st == 10 ? 0.8f : 0.6f);
    if (st == 7 || (bar % 2 && st == 15)) drums_hit(&E.drums, DR_PERC, 0.6f);
}

/* 11: SHIMMER: one stab a bar into MULTI, DIGITAL, each repeat shifted: +12, +7, -12, -7 ST, four bars each */
static void s_shim_setup(void)
{
    E.delay.p.mode = DM_MULTI; E.delay.p.character = DC_DIGITAL;
    lines(T(3), T(4), T(6), T(8));
    LineParams l[4] = { {T(3), 0.45f, 0.5f, -0.6f}, {T(4), 0.4f, 0.45f, 0.6f}, {T(6), 0.4f, 0.4f, -0.3f}, {T(8), 0.5f, 0.45f, 0.3f} };
    for (int i = 0; i < 4; i++) E.delay.p.l[i] = l[i];
    E.m.send = 0.8f;
}
static void s_shim_step(int bar, int st)
{
    static const float R[4] = {2.0f, 1.4983071f, 0.5f, 0.6674199f};
    if (st == 0 && bar % 4 == 0) E.delay.p.shimmer = R[bar / 4 % 4];
    if (st == 6 && bar % 2 == 0) stab(ROOTS[bar % 8], 0.85f, 1);
}

static const Scene SCENES[] = {
    {"00_voice_engines", "the voice alone: VA saw, square (PWM), triangle; FM piano, FM stab; ORGAN", 24, s_dry_setup, s_dry_step},
    {"01_multi_tape", "MULTI, TAPE: four taps, the filter breathing", 16, s_multi_setup, offbeats},
    {"02_dual_pingpong", "DUAL: two ping-pong pairs", 12, s_dual_setup, offbeats},
    {"03_cascade", "CASCADE: one stab a bar, each echo echoed again", 12, s_cascade_setup, sparse},
    {"04_cross_wash", "CROSS: the lines feed each other", 12, s_cross_setup, sparse},
    {"05_throws_swell_purge", "THROWS, a RESAMPLE glide, a swell past 100 %, PURGE", 16, s_throw_setup, s_throw_step},
    {"06_digital_vs_tape", "time jumps: DIGITAL (bars 1-8), then TAPE (9-16)", 16, s_char_setup, s_char_step},
    {"07_hold_reverse", "HOLD (bars 5-8), then REVERSE (9-12)", 16, s_hold_setup, s_hold_step},
    {"09_dark_basic", "dark and gritty: minor 7th, 24 dB at 420 Hz, DRIVE, GRIT, hiss and crackle", 16, s_dark_setup, s_dark_step},
    {"10_drums", "the drums under the dark scene: one drop, then steppers (bars 9-16)", 16, s_drums_setup, s_drums_step},
    {"11_shimmer", "SHIMMER: +12, +7, -12, -7 ST, four bars each", 16, s_shim_setup, s_shim_step},
    {"08_reso_sweeps", "the resonant filter in the loop: LP sweep, BP sweeps, a ringing loop", 16, s_reso_setup, s_reso_step},
};

static void wav_header(FILE *f, int frames)
{
    int data = frames * 4;
    fwrite("RIFF", 1, 4, f); int v = 36 + data; fwrite(&v, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v = 16; fwrite(&v, 4, 1, f); short s = 1; fwrite(&s, 2, 1, f); s = 2; fwrite(&s, 2, 1, f);
    v = 44100; fwrite(&v, 4, 1, f); v = 44100 * 4; fwrite(&v, 4, 1, f); s = 4; fwrite(&s, 2, 1, f); s = 16; fwrite(&s, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
}

/* SW_VIS=1: OUT_DIR/NAME.vis beside each WAV, 30 frames a second for the screen sketches (tools/screen.py):
 * per frame 16 floats: time, step position, the 4 lines' RMS, stab (0/1), root, purge, 4 holds, 4 reverses... */
static int stab_flag, stab_root;
static void stab_hook(int root) { stab_flag = 1; stab_root = root; }

static int render(const Scene *sc, const char *dir)
{
    engine_init(&E, POOL, POOL_SAMPLES);
    sc->setup();
    float tail = 3.0f;
    int frames = (int)((float)sc->bars * 16.0f * STEP * SR + tail * SR);
    frames -= frames % BLOCK;
    char path[512]; snprintf(path, sizeof path, "%s/%s.wav", dir, sc->name);
    FILE *f = fopen(path, "wb"); if (!f) { perror(path); return 1; }
    wav_header(f, frames);
    FILE *vf = NULL; double next_frame = 0.0;
    if (getenv("SW_VIS")) {
        char vp[512]; snprintf(vp, sizeof vp, "%s/%s.vis", dir, sc->name);
        vf = fopen(vp, "wb");
    }
    stab_flag = 0;
    double next_step = 0.0; int step = 0, nan = 0, clip = 0; double sum2 = 0.0; float peak = 0.0f;
    float L[BLOCK], R[BLOCK]; short pcm[BLOCK * 2];
    clock_t t0 = clock();
    for (int at = 0; at < frames; at += BLOCK) {
        double now = (double)at / SR;
        while (now >= next_step) {
            int bar = step / 16, st = step % 16;
            if (gate_left > 0 && --gate_left == 0) engine_release(&E);
            if (bar < sc->bars) sc->step(bar, st);
            step++; next_step = step * (double)STEP;
        }
        engine_block(&E, L, R);
        if (vf && now >= next_frame) {
            float fr[16] = {0};
            fr[0] = (float)now; fr[1] = (float)(now / STEP);
            for (int i = 0; i < 4; i++) {
                fr[2 + i] = sqrtf(E.delay.vis[i] / (float)(E.delay.vis_n > 0 ? E.delay.vis_n : 1)) * E.m.wet;
                E.delay.vis[i] = 0.0f;
                fr[8 + i] = (float)E.delay.p.l[i].hold;
                fr[12 + i] = (float)E.delay.p.l[i].rev;
            }
            E.delay.vis_n = 0;
            fr[6] = (float)stab_flag; fr[7] = (float)stab_root + 0.001f * (float)E.delay.purge;
            stab_flag = 0;
            fwrite(fr, sizeof fr, 1, vf);
            next_frame += 1.0 / 30.0;
        }
        for (int i = 0; i < BLOCK; i++) {
            float l = L[i], r = R[i];
            if (l != l || r != r) { nan++; l = r = 0.0f; }
            float a = fmaxf(fabsf(l), fabsf(r)); if (a > peak) peak = a; if (a >= 0.999f) clip++;
            sum2 += 0.5 * ((double)l * l + (double)r * r);
            pcm[2 * i] = (short)(clampf(l, -1.0f, 1.0f) * 32767.0f);
            pcm[2 * i + 1] = (short)(clampf(r, -1.0f, 1.0f) * 32767.0f);
        }
        fwrite(pcm, sizeof pcm, 1, f);
    }
    fclose(f);
    if (vf) fclose(vf);
    double secs = (double)frames / SR, cpu = (double)(clock() - t0) / CLOCKS_PER_SEC;
    printf("%-24s %5.1f s  peak %6.1f dBFS  rms %6.1f dBFS  nan %d  clip %d  render %.2f s (%.0fx real time)  %s\n",
           sc->name, secs, 20.0 * log10(fmax(peak, 1e-9)), 10.0 * log10(fmax(sum2 / frames, 1e-12)), nan, clip, cpu,
           secs / fmax(cpu, 1e-6), sc->about);
    return nan ? 1 : 0;
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : "out";
    int bad = 0;
    printf("delay RAM: %d B (pool %d B), reverb %d B, chorus %d B, tape %d B, voices %d B\n",
           delay_ram_bytes(), (int)(POOL_SAMPLES * 2), (int)sizeof(Reverb), (int)sizeof(Chorus), (int)sizeof(Tape),
           (int)sizeof(Chord));
    for (size_t i = 0; i < sizeof SCENES / sizeof SCENES[0]; i++)
        if (argc < 3 || !strcmp(argv[2], SCENES[i].name)) bad |= render(&SCENES[i], dir);
    return bad;
}
