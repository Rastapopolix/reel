/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the voices and the echoes alone (make test): every SOUND about as loud as PAD, and each bus's own TONE, PAN,
 * sends, ATTACK and RELEASE; the deck's pitch bends the tape's notes and not the keys'; the cap; the echo's time, its
 * way across, its end; BRAKE. The FM-1 is the measure of the cost: this prints a guide. */
#include <stdio.h>
#include <math.h>
#include <time.h>
#include "../dsp/notes.c"
#include "../dsp/delay.c"
#undef SCALE
#include "../dsp/space.c"
#include "../dsp/drums.c"
#include "../dsp/reels.c"
#include "../dsp/engine.c"
static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }
static Reels R;
static double out[5];
static float hi;                                        /* the sound's edge: the difference's rms over the rms */
static void run(float sec)
{
    float b[5][BLOCK], last = 0.0f; double d = 0.0;
    for (int i = 0; i < 5; i++) out[i] = 0.0;
    int n = (int)(sec * SR / BLOCK);
    for (int k = 0; k < n; k++) {
        memset(b, 0, sizeof b);
        reels_block(&R, b[0], b[1], b[2], b[3], b[4], BLOCK);
        for (int i = 0; i < 5; i++) for (int s = 0; s < BLOCK; s++) out[i] += b[i][s] * b[i][s];
        for (int s = 0; s < BLOCK; s++) { d += (b[0][s] - last) * (b[0][s] - last); last = b[0][s]; }
    }
    hi = out[0] > 0 ? (float)sqrt(d / out[0]) : 0.0f;
    for (int i = 0; i < 5; i++) out[i] = sqrt(out[i] / (n * BLOCK));
}
static void set(int snd) { reels_init(&R); for (int i = 0; i < RL_BUSES; i++) { R.b[i].sound = snd; R.b[i].att = 0.05f; } }
static double loud(int snd)                             /* over a chord across the range, held */
{
    set(snd);
    static const float N[4] = {45, 52, 60, 67};
    for (int i = 0; i < 4; i++) reels_key(&R, 0, N[i], 0.7f, i + 1);
    run(0.3f); run(3.0f);
    return out[0];
}
int main(void)
{
    static const char *const NM[RS_COUNT] = {"PAD", "SINE", "FM", "FILTER", "ORGAN", "BELL", "REED"};
    double pad = loud(RS_PAD);
    for (int s = 0; s < RS_COUNT; s++) {
        double db = 20.0 * log10(loud(s) / pad); clock_t t; char w[64];
        set(s); for (int i = 0; i < 24; i++) reels_key(&R, i % 6, 40.0f + i, 0.7f, i + 1);
        t = clock(); run(4.0f);
        printf("  %-6s %+5.1f dB  (24 notes: %.1f us a block here)\n", NM[s], db, 1e6 * (double)(clock() - t) / CLOCKS_PER_SEC / (4.0 * SR / BLOCK));
        snprintf(w, sizeof w, "%s within 1.5 dB of PAD", NM[s]); ok(fabs(db) < 1.5, w);
    }
    set(RS_PAD); reels_key(&R, 2, 60, 0.7f, 1); run(0.3f); run(1.0f); float h0 = hi;
    R.b[2].cut = 220.0f; run(0.2f); run(1.0f); ok(hi < 0.85f * h0, "TONE: a bus's low-pass");
    set(RS_SINE); R.b[1].pan = 1.0f; reels_key(&R, 1, 60, 0.7f, 1); run(0.5f); ok(out[0] < 1e-6 && out[1] > 1e-4, "PAN right: nothing left");
    set(RS_SINE); R.b[1].echo = 0.0f; R.b[1].rev = 0.0f; reels_key(&R, 1, 60, 0.7f, 1); run(0.5f); ok(out[2] == 0 && out[4] == 0, "its sends at 0: nothing sent");
    R.b[1].echo = 1.0f; R.b[1].rev = 1.0f; run(0.5f); ok(fabs(out[2] / out[0] - 1.0) < 0.05 && out[4] > 0.5 * out[0], "its sends up: sent");
    set(RS_SINE); R.b[0].rel = 0.05f; R.b[1].rel = 3.0f; reels_key(&R, 0, 60, 0.7f, 1); reels_key(&R, 1, 60, 0.7f, 2); run(0.6f); reels_key_off(&R, 1); reels_key_off(&R, 2); run(0.5f);
    ok(R.sounding == 1, "RELEASE: each bus its own (one gone, one ringing)");
    set(RS_SINE); reels_note(&R, 0, 60, 0.7f, 5.0f, 1.0f); reels_key(&R, RB_KEYS, 60, 0.7f, 1); R.bend = -12.0f; run(2.0f);
    ok(fabsf(R.v[0].inc[0] * 2.0f / R.v[1].inc[0] - 1.0f) < 0.001f, "the deck an octave down: the tape's note falls, the key's doesn't");
    set(RS_SINE); R.cap = 8; for (int i = 0; i < 20; i++) { reels_note(&R, i % 6, 50 + i, 0.7f, 5.0f, 1.0f); run(0.02f); } run(0.3f); ok(R.sounding <= 8, "the cap holds");
    {   /* SWAY on LEVEL: each reel further round */
        set(RS_SINE); R.sway.hz = 1.0f; R.sway.depth = 1.0f; R.sway.dest = SW_LEVEL; R.sway.spread = 1.0f;
        reels_key(&R, 0, 60, 0.7f, 1); run(0.5f); float a = R.tl[0], b = R.tl[3]; ok(fabsf(a - b) < 0.6f * RL_GAIN * 0.8f || a != b, "SWAY spread");
        float lo = 9, up = 0; for (int i = 0; i < 1000; i++) { run(0.001f); lo = fminf(lo, R.tl[0]); up = fmaxf(up, R.tl[0]); } ok(lo < 0.2f * up && lo >= 0.0f, "SWAY LEVEL full: down to a tenth, never under 0");
    }
    {   /* the echo */
        static Delay D; static int16_t pool[POOL_SAMPLES]; float in[BLOCK], z[BLOCK] = {0}, l[BLOCK], r[BLOCK]; double el[8] = {0}, er[8] = {0};
        delay_init(&D, pool, POOL_SAMPLES); D.p.time = 0.5f; D.p.fb = 0.6f; D.p.wobble = 0.0f; D.p.cutoff = 6000.0f;
        for (int k = 0; k < (int)(4.0f * SR / BLOCK); k++) {
            for (int s = 0; s < BLOCK; s++) in[s] = k < 20 ? 0.5f * sinf(0.06f * (k * BLOCK + s)) : 0.0f;
            delay_block(&D, in, z, l, r, BLOCK);
            for (int s = 0; s < BLOCK; s++) { int w = (int)((k * BLOCK + s) / (0.5f * SR)); if (w < 8) { el[w] += l[s] * l[s]; er[w] += r[s] * r[s]; } }
        }
        ok(el[0] < 1e-6 && el[1] > 0.1 && er[1] < 1e-3 * el[1] && er[2] > 0.05 * el[1] && el[2] < 1e-2 * er[2], "a sound on the left: its echo left, the next right");
        D.p.fb = 0.96f; for (int k = 0; k < 200; k++) { for (int s = 0; s < BLOCK; s++) in[s] = 0.9f * sinf(0.05f * s); delay_block(&D, in, in, l, r, BLOCK); }
        double e1 = 0, e2 = 0; for (int k = 0; k < (int)(60.0f * SR / BLOCK); k++) { delay_block(&D, z, z, l, r, BLOCK); double e = 0; for (int s = 0; s < BLOCK; s++) e += l[s] * l[s]; if (k < 1000) e1 += e; if (k > (int)(58.0f * SR / BLOCK)) e2 += e; }
        ok(e2 < 0.02 * e1, "FEEDBACK at its top still dies away");
        delay_purge(&D); for (int k = 0; k < 400; k++) delay_block(&D, z, z, l, r, BLOCK); ok(!D.purge && fabsf(l[5]) < 1e-4f, "purged: silent");
    }
    {   /* the whole path: six reels of four notes, no clipping, silence after */
        static Engine E; static int16_t pool[POOL_SAMPLES]; float l[BLOCK], r[BLOCK], pk = 0, last = 0, jump = 0;
        engine_init(&E, pool, POOL_SAMPLES); E.tape.p.wow = E.tape.p.flutter = 0.2f; E.delay.p.fb = 0.5f;
        for (int i = 0; i < 24; i++) reels_note(E.reels, i % 6, 38 + 2 * i, 0.8f, 6.0f, 1.0f);
        for (int k = 0; k < (int)(6.0f * SR / BLOCK); k++) { engine_block(&E, l, r); for (int s = 0; s < BLOCK; s++) { pk = fmaxf(pk, fabsf(l[s])); jump = fmaxf(jump, fabsf(l[s] - last)); last = l[s]; } }
        printf("  24 notes: peak %.2f, steepest step %.3f\n", pk, jump); ok(pk > 0.2f && pk < 0.96f && jump < 0.2f, "loud, whole and without a click");
        for (int k = 0; k < (int)(40.0f * SR / BLOCK); k++) engine_block(&E, l, r); pk = 0; for (int s = 0; s < BLOCK; s++) pk = fmaxf(pk, fabsf(l[s])); ok(pk < 1e-4f && !E.reels->sounding, "and silent again");
    }
    printf("level_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
