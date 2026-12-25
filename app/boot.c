/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the power-on, PHASE (Theo 2026-12-25: "I like phase"; no corner dials). The deck's six rings, where the main
 * screen has them (rings.c's grid), start together under the head as short dots, one a beat of each reel's loop (13, 17,
 * 19, 23, 29, 31), grow into dashes and drift apart, each at its own speed: Reel's six loops that never line up the same
 * way twice. Then REEL in the middle and the build under it; then the main deck takes over. About two and a quarter
 * seconds; it plays in the main loop, with the sound and the keys already live, and touching anything ends it. NIGHT
 * on the deck's black, DAY on its paper, in the reels' inks (rg_ink). The install page plays the same (docs/install).
 * (Before 2026-12-25 a reel-to-reel deck with VU meters; Soft Wax's is a brush stroke and its dithered mark.) */
#define BOOT_HEAD 250u                                  /* the head drops in */
#define BOOT_DOTS 250u                                  /* the rings appear, as dots */
#define BOOT_GROW 900u                                  /* .. and grow into dashes over this */
#define BOOT_TURN 500u                                  /* the rings start turning */
#define BOOT_NAME 1250u                                 /* REEL */
#define BOOT_BUILD 1550u                                /* the build under it */
#define BOOT_END 2260u
#define BOOT_FLOOD BOOT_END                             /* (DAY ends at the same time now) */

static const uint8_t BOOT_BEATS[6] = {13, 17, 19, 23, 29, 31};

static float boot_spin(int s, uint32_t ms)              /* how far ring s has turned (turns): A the fastest, F the slowest */
{
    return ms <= BOOT_TURN ? 0.0f : (float)(ms - BOOT_TURN) * (0.35f * 13.0f / 1000.0f) / (float)BOOT_BEATS[s];
}
static float boot_dash(uint32_t ms)                     /* a dash's length, a share of its beat */
{
    float u = ms <= BOOT_DOTS ? 0.0f : (float)(ms - BOOT_DOTS) / (float)BOOT_GROW;
    return 0.06f + 0.56f * (u > 1.0f ? 1.0f : u);
}
static void boot_big(uint16_t *px, int y0, int h, int y, const char *s, uint16_t c)   /* the 5x7 face three times, centred */
{
    int x = 120 - (18 * (int)rec_slen(s) - 3) / 2, r, b;
    for (; *s; s++, x += 18)
        for (r = 0; r < 7; r++) for (b = 0; b < 5; b++)
            if (MO_FONT[(uint8_t)*s - 32u][r] & (16u >> b)) rec_strip_box(px, y0, h, x + 3 * b, y + 3 * r, 3, 3, c);
}
static void boot_strip(uint16_t *px, int y0, int h, uint16_t ink, uint16_t paper, uint32_t ms)
{
    static uint8_t have;
    const uint16_t bg = dk_tone(&REC, DT_GROUND), acc = rg_ink(&REC, 6, 0);
    uint16_t c[6];
    const float dash = boot_dash(ms);
    float spin[6];
    int s, x, y;
    (void)ink; (void)paper;
    if (!have) { have = 1; rg_init(); }
    for (y = 0; y < h; y++) { uint16_t *row = px + y * 240; for (x = 0; x < 240; x++) row[x] = bg; }
    for (s = 0; s < 6; s++) { c[s] = rg_ink(&REC, s, 0); spin[s] = boot_spin(s, ms); }
    if (ms >= BOOT_DOTS) for (y = y0 / 2; y < (y0 + h) / 2; y++) {   /* the rings, cell by cell, as rg_deck finds them */
        const int dy = y - RG_CY, ay = dy < 0 ? -dy : dy;
        if (ay > 56) continue;
        for (x = RG_CX - 56; x <= RG_CX + 56; x++) {
            const int dx = x - RG_CX, ax = dx < 0 ? -dx : dx, hi = ax > ay ? ax : ay, lo = ax > ay ? ay : ax;
            const uint32_t w = rg_at[hi * (hi + 1) / 2 + lo];
            const int t = (int)(w >> 11);
            int a = (int)(w & 255u);
            float f;
            s = (int)(w >> 8 & 7u);
            if (t > (s == 0 ? 1 : 0)) continue;         /* (A a cell wider, as the chosen reel is on the deck) */
            if (ax > ay) a = 256 - a;                   /* clockwise from the head, 1024 a turn */
            if (dy > 0) a = 512 - a;
            if (dx < 0) a = (1024 - a) & 1023;
            f = ((float)a * (1.0f / 1024.0f) - spin[s]) * (float)BOOT_BEATS[s];
            f -= (float)(int)f; if (f < 0.0f) f += 1.0f;
            if (f < dash) rg_cell(px, y0, h, x, y, c[s]);
        }
    }
    {   /* the head: dropping in from the top, the deck's own (a line, a wider cap) */
        int n = ms >= BOOT_HEAD ? 20 : (int)(20.0f * (1.0f - (1.0f - (float)ms / (float)BOOT_HEAD) * (1.0f - (float)ms / (float)BOOT_HEAD) * (1.0f - (float)ms / (float)BOOT_HEAD)));
        if (n > 0) {
            rg_box(px, y0, h, RG_CX, 1, 1, n, acc);
            rg_box(px, y0, h, RG_CX - 2, 1, 5, 1, acc);
            rg_box(px, y0, h, RG_CX - 1, 2, 3, 1, acc);
        }
    }
    if (ms >= BOOT_NAME) {
        rec_strip_box(px, y0, h, 120 - 40, 100, 80, 44, bg);   /* (a clear middle, the rings' dashes under it) */
        boot_big(px, y0, h, 106, "REEL", c[0]);
    }
    if (ms >= BOOT_BUILD) rec_strip_text(px, y0, h, 120 - (6 * (int)rec_slen(SW_BUILD) - 1) / 2, 134, SW_BUILD, acc);
}
