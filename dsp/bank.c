/* SPDX-License-Identifier: GPL-3.0-only
 * A TIMING TEST for Unari (the drone firmware): NOT for Reel's main. A bank of harmonics: up to six strings, 32 harmonics
 * each, every one a pair a hair apart (one a side). A sound is only how loud each harmonic is, and how that moves.
 * As it would be in the real thing: each harmonic's loudness and pitch are worked out again every 16 blocks (bank_prep,
 * CPU0), the oscillators run every sample, the odd strings on CPU1 (bank_voices). Nothing is skipped when silent, so the
 * load is the worst case. */
#define BK_S 6
#define BK_H 32
typedef struct { float c, s, cw, sw, a, da; } BkOsc;
static BkOsc bk_o[BK_S][2][BK_H] SW_POOL;
static float bk_out[2][2][BLOCK] SW_POOL, bk_lv[BK_H][4] SW_POOL, bk_ph[BK_H] SW_POOL;
static float bk_t[BK_S], bk_now, bk_gain[BK_S], bk_to;
static uint32_t bk_tick, bk_ready;
static int bk_n, bk_kind;                                /* how many strings sound; 0 tanpura, 1 reed, 2 bow, 3 sine */
static const float BK_F[BK_S] = {65.406f, 98.11f, 130.813f, 130.93f, 196.72f, 163.516f};   /* C: Sa, Pa, Sa', its twin, Pa' beating, Ga */
static const float BK_P[BK_S] = {0.5f, 0.3f, 0.4f, 0.6f, 0.7f, 0.25f};
static void bank_init(void)                              /* (from flash, once) */
{
    int s, e, h;
    for (h = 0; h < BK_H; h++) {
        const float n = (float)(h + 1);
        bk_lv[h][0] = 0.55f / n; bk_lv[h][1] = 0.34f * fm_powf(n, -0.85f); bk_lv[h][2] = 0.5f * fm_powf(n, -0.8f);
        bk_lv[h][3] = h == 0 ? 0.55f : h == 1 ? 0.12f : h == 2 ? 0.06f : 0.0f;
        bk_ph[h] = (float)((h * 37) % 63) * 0.1f;
    }
    for (s = 0; s < BK_S; s++) {
        bk_t[s] = 1.2f * (float)s; bk_gain[s] = 0.0f;
        for (e = 0; e < 2; e++) for (h = 0; h < BK_H; h++) bk_o[s][e][h] = (BkOsc){ .c = 1.0f, .cw = 1.0f };
    }
    memset(bk_out, 0, sizeof bk_out);
    bk_ready = 1u;
}
static SW_HOT void bank_prep(void)                       /* CPU0, before CPU1 starts: two harmonics of each string a block */
{
    const uint32_t g = bk_tick++ & 15u;
    uint32_t j;
    int s, e;
    bk_now += (float)BLOCK / SR; if (bk_now > 3600.0f) bk_now = 0.0f;
    for (s = 0; s < BK_S; s++) {
        bk_gain[s] += ((s < bk_n ? 0.16f : 0.0f) - bk_gain[s]) * 0.002f;
        bk_t[s] += (float)BLOCK / SR; if (bk_t[s] > 5.0f + 0.13f * (float)s) bk_t[s] = 0.0f;   /* (the tanpura's plucks) */
        if (s >= bk_n && bk_gain[s] < 0.0005f) continue;
        for (j = g; j < BK_H; j += 16u) {
            const float n = (float)(j + 1u), f = BK_F[s] * n, m = 0.62f + 0.38f * fm_sinf(bk_now * (0.13f + 0.017f * n) + bk_ph[j]), t = bk_t[s];
            float a = bk_lv[j][bk_kind];
            if (bk_kind == 0) {                          /* the string dying, and the buzz: a band of overtones coming down */
                const float c = 5.0f + 23.0f * fm_expf(t * -0.5f), d = (n - c) / (2.2f + 0.12f * c);
                a = a * fm_expf(t * (-0.17f - 0.002f * n * n)) + 0.26f * fm_expf(-0.5f * d * d - 0.22f * t) * (0.75f + 0.25f * m);
                if (t < 0.012f) a *= t * 83.0f;
            } else if (bk_kind < 3) a *= fm_expf(f * (bk_kind == 1 ? -0.00038f : -0.00066f)) * (bk_kind == 1 ? 0.85f + 0.15f * m : m * m * 1.4f);
            if (f > 9000.0f) a = 0.0f;
            for (e = 0; e < 2; e++) {
                BkOsc *o = &bk_o[s][e][j];
                const float w = TWO_PI * f * (e ? 1.00016f : 0.99984f) / SR, k = 1.5f - 0.5f * (o->c * o->c + o->s * o->s);
                o->c *= k; o->s *= k; o->cw = fm_cosf(w); o->sw = fm_sinf(w); o->da = (a - o->a) * (1.0f / (16.0f * (float)BLOCK));
            }
        }
    }
}
static SW_HOT void bank_voices(int core)                 /* the strings core, core + 2, core + 4: into this core's sum */
{
    float *restrict L = bk_out[core][0], *restrict R = bk_out[core][1];
    float p[2][BLOCK];
    int s, e, h, i;
    for (i = 0; i < BLOCK; i++) L[i] = R[i] = 0.0f;
    for (s = core; s < BK_S; s += 2) {
        if (s >= bk_n && bk_gain[s] < 0.0005f) continue;
        for (e = 0; e < 2; e++) {
            float *restrict q = p[e];
            for (i = 0; i < BLOCK; i++) q[i] = 0.0f;
            for (h = 0; h < BK_H; h++) {
                BkOsc *o = &bk_o[s][e][h];
                float c = o->c, sn = o->s, a = o->a, x;
                const float cw = o->cw, sw = o->sw, da = o->da;
#define BK_1(I) q[I] += sn * a; a += da; x = c * cw - sn * sw; sn = c * sw + sn * cw; c = x;
                for (i = 0; i < BLOCK; i += 4) { BK_1(i) BK_1(i + 1) BK_1(i + 2) BK_1(i + 3) }
#undef BK_1
                o->c = c; o->s = sn; o->a = a;
            }
        }
        {
            const float g = bk_gain[s], l = g * (1.2f - BK_P[s]), r = g * (0.2f + BK_P[s]);
            for (i = 0; i < BLOCK; i++) { L[i] += l * (p[0][i] + 0.3f * p[1][i]); R[i] += r * (p[1][i] + 0.3f * p[0][i]); }
        }
    }
}
