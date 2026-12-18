/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the power-on animation. Black on paper: a brush goes round once and leaves a worn record
 * (boot_picture.h), the label comes up, SOFT WAX, and turns into the maker's mark (mark.h: the herdboy riding the ox
 * home, playing his flute), then the ink runs out over the paper and the main screen's own dark record
 * stands there (the DAY theme has no flood: the screen stays paper). It plays in the main loop, with the sound and the keys already live; touching anything ends it. */
#include "boot_picture.h"
#define BOOT_DRAW 1150u                                 /* the stroke's time round (ms) */
#define BOOT_LABEL 1220u
#define BOOT_MARK 1480u                                 /* the label turns into the mark, a grain at a time (200 ms) */
#define BOOT_FLOOD 2000u
#define BOOT_END 2260u
_Static_assert(MARK_LABEL_N == 82, "the mark fits the label (r2 81: a radius of 40.5)");
#define BOOT_LAND 1137                                  /* where the brush lands, 2048 a turn, clockwise from the top */

static void boot_strip(uint16_t *px, int y0, int h, uint16_t ink, uint16_t paper, uint32_t ms)
{
    float u = ms < BOOT_DRAW ? (float)ms / (float)BOOT_DRAW : 1.0f;
    int head = (int)(2048.0f * (0.30f * u + 0.70f * (1.0f - fm_powf(1.0f - u + 0.0001f, 1.7f)))) + (ms >= BOOT_DRAW ? 64 : 0);
    uint32_t lab = ms <= BOOT_LABEL ? 0u : ms >= BOOT_LABEL + 130u ? 256u : (ms - BOOT_LABEL) * 256u / 130u;
    uint32_t mk = ms <= BOOT_MARK ? 0u : ms >= BOOT_MARK + 200u ? 256u : (ms - BOOT_MARK) * 256u / 200u;
    float fl = ms <= BOOT_FLOOD ? 0.0f : (float)(ms - BOOT_FLOOD) / (float)(BOOT_END - BOOT_FLOOD);
    uint32_t soak = (uint32_t)(fl * 205.0f);
    int x, y, j;
    float front[65];                                    /* the flood's edge, uneven round the turn */
    for (j = 0; j < 64; j++) front[j] = 110.0f + 68.0f * fl + 14.0f * ((float)(rec_hash((uint32_t)j, 71u) >> 24) * (1.0f / 255.0f) - 0.5f);
    front[64] = front[0];
    for (y = y0; y < y0 + h; y++) {
        int iy = y - REC_C, ay = iy >= 0 ? iy : -iy - 1;
        uint16_t *row = px + (y - y0) * 240;
        const uint8_t *pic = BOOT_PICTURE + 30 * y;
        for (x = 0; x < 240; x++) {
            int ix = x - REC_C, ax = ix >= 0 ? ix : -ix - 1, o, beta, th;
            uint32_t on = (pic[x >> 3] >> (x & 7)) & 1u, r2, g;
            if (ay <= ax) { o = REC_OCT(ax, ay); beta = rec_a[o]; }
            else { o = REC_OCT(ay, ax); beta = 512 - rec_a[o]; }
            r2 = rec_r2[o];
            if (r2 <= 81u) {                            /* the label: its print, a grain at a time; then the mark's */
                uint32_t gr = rec_hash((uint32_t)x, (uint32_t)y) >> 24;
                if (on && lab < 256u) on = gr < lab;
                if (gr < mk) {
                    int tx = x - REC_C + 41, ty = y - REC_C + 41;   /* (the mark's centre: between its pixels 40 and 41) */
                    on = (MARK_LABEL[ty * 11 + (tx >> 3)] >> (tx & 7)) & 1u;
                }
                row[x] = on ? ink : paper;
                continue;
            }
            if (r2 > 226u && fl <= 0.0f) { row[x] = on ? ink : paper; continue; }   /* dirt on the paper */
            th = ix >= 0 ? (iy < 0 ? 512 - beta : 512 + beta) : (iy >= 0 ? 1536 - beta : 1536 + beta);
            if (on && r2 <= 226u && ms < BOOT_DRAW)     /* the stroke, up to the brush, its bristles uneven */
                on = ((th - BOOT_LAND) & 2047) < head - (int)(rec_hash(r2 >> 2, 61u) >> 27);
            if (!on && fl > 0.0f) {
                g = rec_hash((uint32_t)x, (uint32_t)y) >> 24;
                if (r2 < 208u) on = g < soak;           /* the gaps in the grooves fill up */
                else {
                    float r = fm_sqrtf((float)(ix * ix + iy * iy)), f, t = (float)(th & 2047) * (1.0f / 32.0f);
                    j = (int)t;
                    f = front[j] + (front[j + 1] - front[j]) * (t - (float)j) - r;
                    on = f > 0.0f || (f > -9.0f && g < 102u);
                }
            }
            row[x] = on ? ink : paper;
        }
    }
}
