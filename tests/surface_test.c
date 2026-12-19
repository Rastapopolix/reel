/* SURFACE a block at a time (sf_block, from RAM code on the FM-1) against the sample-by-sample reading it replaced
 * (sf_sample): the same grains, the same sound, the window's curve made straight lines through each block */
#include <stdio.h>
#include <math.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int checks, fails;
static void ok(int c, const char *w) { checks++; if (!c) { fails++; printf("FAIL %s\n", w); } }
int main(void)
{
    static Tape A, B;
    tape_init(&A); B = A;
    const float cg = 0.0715f / 32767.0f, hg = 0.05f / 32767.0f;
    double se = 0, ss = 0, worst = 0;
    int grains = 0;
    for (int blk = 0; blk < 3 * 44100 / BLOCK; blk++) {     /* 3 s: several grains each */
        float y[2][BLOCK];
        if (A.sf_t[0][0] == 0u) grains++;
        sf_block(&A, 0, cg, hg, y[0], BLOCK); sf_block(&A, 1, cg, hg, y[1], BLOCK);
        for (int s = 0; s < BLOCK; s++)
            for (int ch = 0; ch < 2; ch++) {
                float x = sf_sample(&B, ch, cg, hg), d = x - y[ch][s];
                se += (double)d * d; ss += (double)x * x; if (fabs(d) > worst) worst = fabs(d);
            }
    }
    double snr = 10.0 * log10(ss / (se > 0 ? se : 1e-30));
    printf("surface: block against sample by sample: %.1f dB under it (worst %.2g, rms %.2g), %d new grains\n", snr, worst, sqrt(ss / (3.0 * 44100 * 2)), grains);
    ok(snr > 60.0, "the same sound (the straight-line window: 60 dB under it at least)");
    ok(grains >= 2, "new grains on the way (their places in step with the old reading)");
    ok(A.sf_t[0][0] == B.sf_t[0][0] && A.sf_at[1][1][1] == B.sf_at[1][1][1] && A.rng.s == B.rng.s, "the grains' places and the noise in step");
    {   /* only one of them on: the other's recordings unread (crackle alone, hiss alone) */
        static Tape C, D; float y[BLOCK];
        tape_init(&C); D = C; double e = 0;
        for (int blk = 0; blk < 200; blk++) { sf_block(&C, 0, 0.0f, hg, y, BLOCK); for (int s = 0; s < BLOCK; s++) { float x = sf_sample(&D, 0, 0.0f, hg); e = fmax(e, fabs(x - y[s])); } sf_block(&C, 1, 0, hg, y, BLOCK); for (int s = 0; s < BLOCK; s++) (void)sf_sample(&D, 1, 0.0f, hg); }
        ok(e < 1e-4, "HISS alone: the same");
    }
    {   /* in tape_block: a block of silence comes out as the surface, the block path taken */
        static Tape T; static float L[BLOCK], R[BLOCK];
        tape_init(&T); T.p.crackle = 1.0f; T.p.hiss = 1.0f; T.p.drive = 0; T.p.wow = 0; T.p.flutter = 0;
        double e = 0; for (int b = 0; b < 400; b++) { for (int s = 0; s < BLOCK; s++) L[s] = R[s] = 0; tape_block(&T, L, R, BLOCK); for (int s = 0; s < BLOCK; s++) e += L[s] * L[s] + R[s] * R[s]; }
        ok(e > 0 && isfinite(e) && T.sf_t[0][0] % BLOCK == 0u, "tape_block: the surface there, the grains on the block's grid");
    }
    printf("surface: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
