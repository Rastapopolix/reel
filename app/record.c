/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the main screen, a record (tools/screen.py's sketch, in C for the FM-1; the PC preview,
 * tools/record_preview.c, draws with this same file).
 *
 * The record turns once a bar under a fixed needle at the top. The 16 steps sit on its rim: a stab leaves a mark
 * on its step. The four delay lines are four grooves (A outermost): wherever a line's echo sounds, it cuts a mark
 * into its groove at that point of the bar, as bright as the echo is loud, and the mark wears away over about a
 * bar. HOLD stops the wear; PURGE wipes the record. The label turns with the record, the chord and tempo printed
 * on it. 1-bit, one ink: drawn in grey, then dithered, with dust that turns with the record.
 *
 * No framebuffer: rec_strip draws rows y0 .. y0 + h - 1 into a 240-wide strip of panel pixels. A table of one
 * eighth of the screen (radius and angle of each pixel) gives every pixel's place on the record without trig.
 * Needs: <stdint.h>, fastmath.h (fm_*), mo_font.h (MO_FONT). REC_POOL places the tables (the FM-1: .pool). */

#ifndef REC_POOL
#define REC_POOL
#endif
#ifndef REC_AUDIO
#define REC_AUDIO static                /* how the audio's two calls are declared (the FM-1: inlined) */
#endif

#define REC_C 120                       /* the centre */
#define REC_RIM 109                     /* the steps' circle */
#define REC_DISC 113                    /* the record's edge */
#define REC_LABEL 40
#define REC_HOLE 3
#define REC_HELP 108                    /* grown over the whole record: help */
#define HELP_LINES 7
#include "about_qr.h"
#include "mark.h"                       /* the maker's mark: ABOUT's card (and the power-on label, boot.c) */
#include "rec_dust.h"                   /* where the dust is (tools/gen_dust.py): drawn from it, a pass of its own */
#define REC_BIG 74                      /* the label grown, for a setup page's list */
#define REC_LT (2 * REC_LABEL + 2)      /* the label's texture: REC_LT x REC_LT */
static const uint8_t REC_GROOVE_R[4] = {96, 85, 74, 63};    /* A .. D, each 7 px wide */

typedef struct {
    volatile uint8_t groove[4][256];    /* the cuts round each groove (audio: rec_cut; screen: rec_wear) */
    volatile uint8_t steps[16];         /* a stab's mark on its step */
    volatile uint16_t pos;              /* where the needle is: 65536 = a bar (audio) */
    uint16_t pos_drawn;                 /* pos as the frame began (sw_draw): both strips drawn from the one turn */
    uint8_t hold, rev, purge, burn;                          /* (hold, rev: a bit a line, A the lowest) */
    uint8_t muted;
    uint8_t hit[16]; char hroot[16][4];  /* LOOP: the shown bar's places (cut into the rim), a root where it changes */
    int32_t view;                       /* STEPS: the turn shown (the record stopped there); -1: pos */
    uint8_t cur_len;                    /* STEPS: the place's length in 16ths (0: empty) */
    uint8_t bar_mark;                   /* STEPS, BSTEP: the bar's start marked across the edge */
    uint8_t corner_inv;                 /* the bottom right word inverted (REC) */                      /* LINES: bit s, line s muted (its letter faded) */
    char label[8], tempo[12];           /* printed on the label */
    uint8_t mark;                       /* the label: the maker's mark instead (mark.h; SAVE + OCT+, app.c) */
    char corner[4][24];                 /* the corners' words: top left, top right, bottom left, bottom right */
    char corner2[24];                   /* small words under the top left */
    char corner_tr2[16], corner_br2[16];  /* small words under the top right, over the bottom right */
    uint8_t panel_on;
    /* a knob page while a knob turns, in Tessera MIDI's words: each knob in its corner, off the disc (1 top left ..
     * 4 bottom right): its label (inverted: the one turned), a dial (k_f: 0 .. 255, a brush stroke that far round) and, for a
     * list value, the value boxed; at the foot the button's pages as tabs, this one inverted */
    uint8_t knobs_on, k_mark;           /* k_mark: the knob turned + 1 */
    uint8_t tabs_on;                    /* no knobs, the tabs alone at the foot (a page button held on ABOUT) */
    char k_label[4][8], k_val[4][10];
    uint8_t k_list[4];
    uint8_t k_f[4];
    char k_tabs[7][14]; uint8_t k_tab_n, k_tab_on;
    /* a setup page (PERFORM, FADERS, PRESETS): the label grows over the inner grooves, upright, with a title, four lines
     * (b_sel: this one inverted) and a small foot. big: its radius now (0: the usual label) */
    uint8_t big, b_sel;
    uint8_t b_inv;                      /* the page menu (a page button held): the label dark, a rim, the words light, so it never
                                         * looks like PERFORM's or FADERS' own lists */
    char b_title[8], b_line[5][12], b_foot[16];   /* (the page menu: five lines, no title) */
    /* help (help.c): the label grown over the whole record, a title and up to seven lines in large type; no corners */
    uint8_t help;                       /* 2: ABOUT's QR code instead of the lines */
    char h_foot[26];                    /* small, under them */
    uint8_t h_name;                     /* help 3: the foot is a picture's name (REC_RIM_SEMI), not KNOB 1: BACK */
    const uint8_t *h_pic;               /* help 3: the picture (176 x 176, one bit a pixel; 0: the mark, MARK_ABOUT) */
    uint8_t h_day;                      /* DAY: the disc is black, so the code gets its own light ground */
    char h_title[14], h_line[HELP_LINES][18];
    uint8_t k_outline;                  /* 1: no patch behind a corner, its ink ringed in black (the grooves show) */
    uint8_t map_on;                     /* the page's knobs, small, beside the corners' words while no dial shows (Theo: B) */
    char k_map[4][16];
    uint8_t drums_on, dhit[16];         /* the drum pages: each 16th's hits (KICK SNARE HATS PERC bits, accents << 4), as
                                         * spokes in a cleared band inside the grooves A and B */
    uint8_t bass_on, bdeg[16], blen[16];/* the BASS page: the bar's notes (blen 0: none), arcs in the same band, a note's
                                         * scale degree its radius, its length the arc's */
    /* Reel: the deck (layout D, the design's "The screen") in place of the record on the main screen: six spools in a
     * ring round a capstan, each reel's loop a belt of leader tape from its spool round the capstan; a longer loop a
     * bigger spool, turning once a pass; its notes white ticks round the spool, passing the top as they play */
    uint8_t deck_on;
    uint8_t dk_r[6];                    /* each spool's radius in px (0: an empty reel) */
    uint16_t dk_turn[6];                /* where each is in its pass: 65536 a pass */
    uint8_t dk_nt[6], dk_t[6][16];      /* its notes (16 shown at most): where in the pass, 256 a pass */
    uint16_t dk_ring;                   /* the ring turned: 65536 a turn (reel s at s sixths round from the top) */
    uint8_t dk_sel, dk_dim;             /* the reel at the top (its roller lit); dim: the others faded (the ring turning) */
    uint8_t dk_rec;                     /* REC armed onto a reel (its number + 1): the lamp on the capstan */
    uint8_t lw_on;                      /* LOOP and STEPS: the loop wheel over the deck (hit, hroot, view, bar_mark, cur_len as the record had them) */
    uint8_t dk_age[6], dk_frz;          /* each reel's age (255: worn out; its belt frays into gaps), FROZEN (a bit a reel: a brake on its spool) */
    char dk_count[6];                   /* the counter, in the capstan */
    uint16_t vin;                       /* the vinyl's own ink (as drawn: byte-swapped): grooves, dust, pressing, the rim's
                                         * steps and notches; 0: the ink. Label, needle, letters and corners keep the ink */
} Record;

/* the octant table: pixels (ax, ay), 0 <= ay <= ax < 120 (pixel centres at + 0.5 from the centre):
 * radius x 2 (255: off the record), the angle from the x axis in 1/2048 turn (0 .. 256 = 45 degrees) */
static uint8_t rec_r2[120 * 121 / 2] REC_POOL, rec_a[120 * 121 / 2] REC_POOL;
static uint8_t rec_ring[256];           /* by radius x 2: 0x80 a groove (low bits A..D), 0x40 its centre line,
                                         * 0x20 the dust's ground, 0x10 the label, 0x08 the hole */
static uint8_t rec_tex[REC_LT * REC_LT] REC_POOL;   /* the label: 0 paper, 1 print as made; then (rec_strip) 0 print, else
                                         * the paper's own grain there, worked out once instead of every frame */
static char rec_tex_for[24];
static const uint8_t REC_BAYER[16] = {8, 136, 40, 168, 200, 72, 232, 104, 56, 184, 24, 152, 248, 120, 216, 88};
static uint8_t rec_dial_r[27 * 27] REC_POOL, rec_dial_s[27 * 27] REC_POOL;   /* a dial: radius x 16, place round it (0 ..
                                         * 250 over 270 degrees from the lower left; 255: the gap at the foot) */
static uint8_t rec_press[256];          /* by radius x 2: 1 a groove's line (and one outside A, one inside D); a finer line:
                                         * 2 + the groove whose echoes hide it, 6 none */
static uint8_t rec_gamma[256];          /* a cut's brightness: v^0.8 */
static uint16_t rec_tri[120];           /* n (n + 1) / 2: REC_OCT without the multiply */

#define REC_OCT(ax, ay) ((ax) * ((ax) + 1) / 2 + (ay))

static void rec_init(void)
{
    int ax, ay, i;
    for (ax = 0; ax < 120; ax++)
        for (ay = 0; ay <= ax; ay++) {
            float x = (float)ax + 0.5f, y = (float)ay + 0.5f, r = fm_sqrtf(x * x + y * y);
            /* atan(y/x), 0 .. 45 degrees: t = y/x <= 1, a series good to well under a 1/2048 turn */
            float t = y / x, t2 = t * t;
            float at = t * (0.99997726f + t2 * (-0.33262347f + t2 * (0.19354346f + t2 * (-0.11643287f
                       + t2 * (0.05265332f - t2 * 0.01172120f)))));
            int a = (int)(at * (2048.0f / 6.2831853f) + 0.5f);
            rec_r2[REC_OCT(ax, ay)] = (uint8_t)(r * 2.0f + 0.5f > 254.0f ? 255 : (int)(r * 2.0f + 0.5f));
            rec_a[REC_OCT(ax, ay)] = (uint8_t)(a > 255 ? 255 : a);
        }
    for (i = 0; i < 256; i++) {
        int g, v = 0;
        for (g = 0; g < 4; g++) {
            int d = i - 2 * REC_GROOVE_R[g];
            if (d >= -7 && d <= 7) v = 0x80 | g | (d >= -1 && d <= 1 ? 0x40 : 0);
        }
        if (i >= 2 * (REC_LABEL + 2) && i < 2 * REC_RIM) v |= 0x20;
        if (i <= 2 * REC_LABEL) v = 0x10;
        if (i <= 2 * REC_HOLE) v = 0x08;
        rec_ring[i] = (uint8_t)v;
        if (v & 0x20) {                 /* 22 (11 px) from groove to groove; r2 = 192, 170, 148, 126: A .. D */
            int o = (236 - i) % 22;
            rec_press[i] = (uint8_t)(o < 2 ? 1 : (o == 7 || o == 8 || o == 14 || o == 15) ? (i > 203 || i < 116 ? 6 : 2 + (203 - i) / 22) : 0);
        }
        rec_gamma[i] = i ? (uint8_t)(255.0f * fm_powf((float)i / 255.0f, 0.8f) + 0.5f) : 0u;
    }
    for (ay = 0; ay < 27; ay++)
        for (ax = 0; ax < 27; ax++) {
            int dx = ax - 13, dy = ay - 13, u = dx < 0 ? -dx : dx, w = dy < 0 ? -dy : dy, o, b, th;
            /* (the octant table's angle, 2048 a turn clockwise from the top, at four times the size) */
            float r = fm_sqrtf((float)(dx * dx + dy * dy));
            if (w <= u) { o = REC_OCT(u * 8, w * 8); b = rec_a[o]; }
            else { o = REC_OCT(w * 8, u * 8); b = 512 - rec_a[o]; }
            th = dx >= 0 ? (dy < 0 ? 512 - b : 512 + b) : (dy >= 0 ? 1536 - b : 1536 + b);
            th = (th + 768) & 2047;     /* 0 at the lower left */
            rec_dial_r[ay * 27 + ax] = (uint8_t)(r * 16.0f > 255.0f ? 255 : (int)(r * 16.0f));
            rec_dial_s[ay * 27 + ax] = (uint8_t)(th > 1536 ? 255 : th * 250 / 1536);
        }
    for (i = 0; i < 120; i++) rec_tri[i] = (uint16_t)REC_OCT(i, 0);
    rec_tex_for[0] = 1;                 /* (no label made yet) */
}

/* the audio, each block: the needle's place, and each line's echo energy since the last call (summed squares over
 * n samples, wet: the delay's return level) cut into its groove there. -55 .. -28 dB: nothing .. full */
REC_AUDIO void rec_cut(Record *r, uint32_t pos16, const float *energy, int n, float wet)
{
    uint32_t b = (pos16 >> 8) & 255u;
    int i;
    r->pos = (uint16_t)pos16;
    if (n <= 0) return;
    for (i = 0; i < 4; i++) {
        float e = energy[i] / (float)n * wet * wet;
        float db = e > 1e-12f ? 3.0103f * fm_log2f(e) : -120.0f;
        float l = (db + 55.0f) * (255.0f / 27.0f);
        uint32_t v = l <= 0.0f ? 0u : l >= 255.0f ? 255u : (uint32_t)l;
        if (v > r->groove[i][b]) r->groove[i][b] = (uint8_t)v;
    }
}
REC_AUDIO void rec_stab(Record *r, uint32_t pos16) { r->steps[(pos16 >> 12) & 15u] = 255u; }

/* the screen, each frame: ms since the last. Cuts wear to about 40 % in a bar at 110 (0.986 a 33 ms frame);
 * HOLD keeps a held line's, PURGE wipes them fast. A step's mark fades over some seconds. */
static void rec_wear(Record *r, uint32_t ms)
{
    int i, b;
    float f = r->purge ? fm_exp2f(-0.0223f * (float)ms) : fm_exp2f(-0.000616f * (float)ms);
    float fs = fm_exp2f(-0.000219f * (float)ms);
    uint32_t k = (uint32_t)(f * 65536.0f), ks = (uint32_t)(fs * 65536.0f);
    if (k < 65536u)
        for (i = 0; i < 4; i++)
            for (b = 0; b < 256 && (r->purge || !((r->hold >> i) & 1u)); b++) r->groove[i][b] = (uint8_t)((r->groove[i][b] * k) >> 16);
    for (i = 0; i < 16; i++) r->steps[i] = (uint8_t)((r->steps[i] * ks) >> 16);
}

/* 5 x 7 text at scale sc: into the texture (rec_tex, centred on x) or a strip (rows y0 .. y0 + h) */
static int rec_text_w(const char *s, int sc) { int n = 0; while (s[n]) n++; return n ? (6 * n - 1) * sc : 0; }
static void rec_tex_text(const char *s, int xc, int y, int sc)
{
    int x = xc - rec_text_w(s, sc) / 2, r, c, i, j;
    for (; *s; s++, x += 6 * sc) {
        uint32_t ch = (uint8_t)*s;
        if (ch < 32u || ch > 122u) ch = '?';
        for (r = 0; r < 7; r++)
            for (c = 0; c < 5; c++)
                if (MO_FONT[ch - 32u][r] & (16u >> c))
                    for (i = 0; i < sc; i++)
                        for (j = 0; j < sc; j++) {
                            int tx = x + c * sc + j, ty = y + r * sc + i;
                            if (tx >= 0 && tx < REC_LT && ty >= 0 && ty < REC_LT) rec_tex[ty * REC_LT + tx] = 1;
                        }
    }
}
static void rec_make_label(const Record *r)
{
    int i;
    for (i = 0; i < REC_LT * REC_LT; i++) rec_tex[i] = 0;
    if (r->mark) {                                      /* the herdboy as printed: on DAY's dark label, light lines on dark, as the chord's
                                                         * label is (Theo 2026-12-20; it was dark on light there, and the label disappeared) */
        _Static_assert(REC_LT == MARK_LABEL_N, "the mark is the label's size");
        for (i = 0; i < REC_LT * REC_LT; i++) {
            int x = i % REC_LT, y = i / REC_LT;
            rec_tex[i] = (uint8_t)((MARK_LABEL[y * ((REC_LT + 7) / 8) + (x >> 3)] >> (x & 7)) & 1u);
        }
        return;
    }
    rec_tex_text(r->label, REC_LT / 2, REC_LT / 2 - 20, 2);
    rec_tex_text(r->tempo, REC_LT / 2, REC_LT / 2 + 7, 2);     /* the tempo as large as the chord, BPM under it */
    rec_tex_text("BPM", REC_LT / 2, REC_LT / 2 + 24, 1);
}
static uint32_t rec_slen(const char *s) { uint32_t n = 0; while (s[n]) n++; return n; }
static void rec_strip_text2(uint16_t *px, int y0, int h, int x, int y, const char *s, uint16_t c)   /* scale 2 */
{
    int r, b;
    for (; *s; s++, x += 12) {
        uint32_t ch = (uint8_t)*s;
        if (ch < 32u || ch > 122u) ch = '?';
        for (r = 0; r < 14; r++) {
            int yy = y + r - y0;
            if (yy < 0 || yy >= h) continue;
            for (b = 0; b < 10; b++)
                if (MO_FONT[ch - 32u][r >> 1] & (16u >> (b >> 1)) && x + b >= 0 && x + b < 240)
                    px[yy * 240 + x + b] = c;
        }
    }
}
static void rec_strip_text(uint16_t *px, int y0, int h, int x, int y, const char *s, uint16_t c);
static void rec_strip_halo(uint16_t *px, int y0, int h, int x, int y, const char *s, int sc, uint16_t c)
{   /* the text's ink grown by a pixel each way, in c (black): what goes under outlined text */
    int dx, dy;
    for (dy = -1; dy <= 1; dy++)
        for (dx = -1; dx <= 1; dx++)
            if (sc == 2) rec_strip_text2(px, y0, h, x + dx, y + dy, s, c);
            else rec_strip_text(px, y0, h, x + dx, y + dy, s, c);
}
static void rec_strip_text(uint16_t *px, int y0, int h, int x, int y, const char *s, uint16_t c)
{
    int r, b;
    for (; *s; s++, x += 6) {
        uint32_t ch = (uint8_t)*s;
        if (ch < 32u || ch > 122u) ch = '?';
        for (r = 0; r < 7; r++) {
            int yy = y + r - y0;
            if (yy < 0 || yy >= h) continue;
            for (b = 0; b < 5; b++)
                if (MO_FONT[ch - 32u][r] & (16u >> b) && x + b >= 0 && x + b < 240)
                    px[yy * 240 + x + b] = c;
        }
    }
}
/* a small word under a card's or the label's lines (Theo: the cards' "1/2 >" hard to read): at twice the size where it
 * fits the circle of radius rad at that height, else bold (strokes two pixels wide, a letter each 7 px), else as it
 * was; centred on the screen, its top at y */
/* 5 x 7 text round the bottom of a circle, reading left to right, the letters upright (their tops towards the middle),
 * its bottom row at radius rb, 11 px tall (the font's rows 0, 2, 4, 6 twice). Each screen pixel on the ring looks up
 * the one font pixel it shows (its angle, its radius), so the curve leaves no holes. Two weights (Theo 2026-12-20: one
 * style for the small words on every page, the original's thin letters but larger; the ox-herding pictures' names a
 * little stronger, halfway between the thin ones and the 14 px bold that was too much):
 *   REC_RIM_THIN: strokes one pixel, a letter each 7 px: the small words (rec_strip_foot draws them straight)
 *   REC_RIM_SEMI: strokes two pixels, a letter each 8 px: the pictures' names, round the rim */
#define REC_ARC_RB 104                                  /* (the pictures reach 88, the screen's edge 120: the names 93 .. 104) */
#define REC_ARC_H 11
enum { REC_RIM_THIN, REC_RIM_SEMI };
static const uint8_t REC_ARC_ROW[REC_ARC_H] = {0, 0, 1, 2, 2, 3, 4, 4, 5, 6, 6};
static float rec_atan(float z)                          /* atan, |error| < 0.0016 (0.16 px at the rim) */
{
    float a = z < 0.0f ? -z : z, t = a > 1.0f ? 1.0f / a : a, r = (0.97239411f - 0.19194795f * t * t) * t;
    if (a > 1.0f) r = 1.57079633f - r;
    return z < 0.0f ? -r : r;
}
static int rec_arc_px(const char *s, int n, int col, int row)   /* the text's font pixel at (col, row): 0 off the text */
{
    if (col < 0 || row < 0 || row > 6 || col / 6 >= n || col % 6 > 4) return 0;
    uint32_t ch = (uint8_t)s[col / 6];
    if (ch < 32u || ch > 122u) ch = '?';
    return (MO_FONT[ch - 32u][row] & (16u >> (col % 6))) != 0;
}
static int rec_arc_on(const char *s, int n, int x, int y, int semi)   /* the text's pixel at x along it, y down from its top */
{
    int p = semi ? 8 : 7, k, c, row;
    if (x < 0 || y < 0 || y >= REC_ARC_H) return 0;
    k = x / p; c = x % p; row = REC_ARC_ROW[y];
    if (k >= n) return 0;
    return (c < 5 && rec_arc_px(s, n, 6 * k + c, row)) || (semi && c >= 1 && c <= 5 && rec_arc_px(s, n, 6 * k + c - 1, row));
}
static void rec_strip_arc(uint16_t *px, int y0, int h, const char *s, int rb, uint16_t c, int grow, int semi)
{   /* grow: the letters a pixel larger each way (the halo laid under them, so the card's dots don't run through) */
    int n = (int)rec_slen(s), w = n ? (semi ? 8 * n - 2 : 7 * n - 2) : 0, x, y, ri = rb - REC_ARC_H - grow, ro = rb + grow;
    float half = 0.5f * (float)w;
    if (!n) return;
    for (y = y0 > REC_C ? y0 : REC_C; y < y0 + h && y <= REC_C + ro; y++) {
        float dy = (float)y + 0.5f - (float)REC_C;
        for (x = REC_C - ro; x <= REC_C + ro; x++) {
            float dx = (float)x + 0.5f - (float)REC_C, d2 = dx * dx + dy * dy;
            if (d2 < (float)(ri * ri) || d2 >= (float)(ro * ro)) continue;
            float t = rec_atan(dx / dy) * (float)rb + half;   /* along the text, at the bottom row's radius */
            int row = (int)(fm_sqrtf(d2) - (float)(rb - REC_ARC_H) + 8.0f) - 8, col = (int)(t + 8.0f) - 8, on = 0, i, j;
            if (t < -2.0f || t > (float)w + 2.0f) continue;
            for (i = -grow; i <= grow && !on; i++)
                for (j = -grow; j <= grow && !on; j++) on = rec_arc_on(s, n, col + j, row + i, semi);
            if (on) px[(y - y0) * 240 + x] = c;
        }
    }
}
/* the small words under a card, a label or a picture (KNOB 1: BACK, 1/2 >, DEV BUILD, KNOBS: PAGE): one style on every
 * page (Theo 2026-12-20: the three side by side were three styles; the original thin letters, only larger), straight,
 * centred, the top at y: REC_RIM_THIN's letters, 11 px tall, a letter each 7 px, on a halo of hc a pixel wider all
 * round (the card's dotted edge, a picture's ground kept off them) */
static void rec_strip_foot(uint16_t *px, int y0, int h, int y, const char *s, uint16_t c, uint16_t hc)
{
    int n = (int)rec_slen(s), w = n ? 7 * n - 2 : 0, x0 = REC_C - w / 2, x, yy, pass, i, j;
    for (pass = 0; pass < 2; pass++)
        for (yy = y - 1; yy <= y + REC_ARC_H; yy++) {
            if (yy - y0 < 0 || yy - y0 >= h) continue;
            for (x = x0 - 1; x <= x0 + w; x++) {
                int on = 0;
                if (pass) on = rec_arc_on(s, n, x - x0, yy - y, REC_RIM_THIN);
                else for (i = -1; i <= 1 && !on; i++) for (j = -1; j <= 1 && !on; j++) on = rec_arc_on(s, n, x - x0 + j, yy - y + i, REC_RIM_THIN);
                if (on && x >= 0 && x < 240) px[(yy - y0) * 240 + x] = pass ? c : hc;
            }
        }
}
static void rec_strip_box(uint16_t *px, int y0, int h, int x, int y, int w, int hh, uint16_t c)
{
    int i, j;
    for (i = y; i < y + hh; i++) {
        if (i - y0 < 0 || i - y0 >= h) continue;
        for (j = x; j < x + w; j++)
            if (j >= 0 && j < 240) px[(i - y0) * 240 + j] = c;
    }
}

static uint32_t rec_hash(uint32_t a, uint32_t b)
{
    uint32_t h = a * 0x9E3779B1u ^ b * 0x85EBCA77u;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12;
    return h;
}
/* the dust, fixed to the record: by its angle (1/1024 turn) and radius. Specks, and three short scratches */
static const uint16_t REC_SCRATCH[3][3] = {{52, 130, 60}, {77, 610, 85}, {101, 900, 30}};   /* radius, from, length */
static int rec_dust(uint32_t a1024, uint32_t r)
{
    int i;
    uint32_t h = rec_hash(a1024, r);
    if ((h & 0xFFFFu) < 0x60u) return (int)(128u + (h >> 25));
    for (i = 0; i < 3; i++)
        if (r == REC_SCRATCH[i][0] && ((a1024 - REC_SCRATCH[i][1]) & 1023u) < REC_SCRATCH[i][2]) return 90;
    return 0;
}

static void rec_strip_tabs(const Record *r, uint16_t *px, int y0, int h, uint16_t ink, uint16_t bg)   /* the foot: the tabs */
{
    int w = 0, x, s;
    int gap = 6;
    for (s = 0; s < r->k_tab_n; s++) w += rec_text_w(r->k_tabs[s], 1) + (s ? 6 : 0);
    if (w > 236 && r->k_tab_n > 1) { w -= 2 * (r->k_tab_n - 1); gap = 4; }   /* (seven, FX's: closer together) */
    x = 120 - w / 2;
    rec_strip_box(px, y0, h, 0, 228, 240, 12, bg);
    for (s = 0; s < r->k_tab_n; s++) {
        int tw = rec_text_w(r->k_tabs[s], 1);
        if (s == r->k_tab_on) {
            rec_strip_box(px, y0, h, x - 1, 229, tw + 2, 9, ink);
            rec_strip_text(px, y0, h, x, 230, r->k_tabs[s], bg);
        } else rec_strip_text(px, y0, h, x, 230, r->k_tabs[s], ink);
        x += tw + gap;
    }
}
/* one pixel of the disc, as rec_strip draws it: x, y on the screen, o its place in the octant table, th its angle
 * (clockwise from the top, 2048 a turn). 0: left as the ground, 1: the ink (the label, a grown label), 2: the vinyl's
 * ink. dust: also the dust there (the main pass leaves it out; rec_strip's dust pass draws those few pixels again with
 * it). Inlined into both: the same sums for both */
typedef struct {
    const Record *r;
    uint32_t pos, rot, rot4, big2, band;
    int cs, sn;
    uint32_t grain;
    uint8_t cls[256];                   /* by r2, made each strip: 0 nothing (off the disc, the hole, the drums' band), 1 a grown
                                         * label's paper, 2 the label, 3 the record's own pixel */
} RecPx;
static inline __attribute__((always_inline)) uint32_t rec_px(RecPx *c, int x, int y, int o, int th, int dust)
{
    const Record *r = c->r;
    const uint8_t *bay = REC_BAYER + ((y & 3) << 2);
    uint32_t r2 = rec_r2[o], ring, v = 0, k = c->cls[r2];
    if (k != 3u) {
        if (!k) return 0;
        if (k == 1u) {                                      /* grown: plain paper (its words below) */
            v = r2 < c->big2 - 14u ? 255u : 252u - (rec_hash((uint32_t)x, (uint32_t)y) >> 27);   /* (its rim worn) */
            return v > bay[x & 3] ? 1u : 0u;
        }
        {   /* 2: the label, turned with the record */
            int fx = 2 * (x - REC_C) + 1, fy = 2 * (y - REC_C) + 1;   /* (half pixels) */
            int tx = ((fx * c->cs + fy * c->sn) >> 9) + REC_LT / 2, ty = ((-fx * c->sn + fy * c->cs) >> 9) + REC_LT / 2;
            if (tx < 0 || ty < 0 || tx >= REC_LT || ty >= REC_LT || !rec_tex[ty * REC_LT + tx]) return 0;
            v = rec_tex[ty * REC_LT + tx];                  /* paper, its own grain (made with the label) */
            return v > bay[x & 3] ? 1u : 0u;
        }
    }
    ring = rec_ring[r2];
    if (ring & 0x80) {
        uint32_t g = r->groove[ring & 3u][(c->rot - ((uint32_t)th >> 3)) & 255u];
        v = rec_gamma[g];
    }
    if (dust && (ring & 0x20)) {                            /* the dust (the dust pass only) */
        uint32_t d = (uint32_t)rec_dust((c->rot4 - ((uint32_t)th >> 1)) & 1023u, r2 >> 1);
        if (d > v) v = d;
    }
    if (rec_press[r2]) {                                    /* the pressing: a dotted line down each groove, finer */
        /* ones between them where no echo is cut, closer dotted in the light's two wedges. The dots stand still
         * (turning, they would strobe); the worn gaps in the lines turn with the record */
        uint32_t pr = rec_press[r2], k = ((uint32_t)th * r2 * 201u) >> 17, on;      /* px along the line */
        if (pr == 1u) on = k % 3u != 0u;
        else {
            uint32_t w = (uint32_t)(th + 1792) & 1023u;
            on = w < 130u || w > 894u ? !(k & 1u) : k % 5u == 0u;
            if (on && pr < 6u && rec_gamma[r->groove[pr - 2u][(c->rot - ((uint32_t)th >> 3)) & 255u]] >= 40u) on = 0;
        }
        if (on && rec_hash((c->pos - ((uint32_t)th << 5)) >> 10 & 63u, pr == 1u ? r2 / 22u + 50u : r2 + 9u) >> 24 >= 40u) v = 255u + 8u;
    }
    if (v > 5u) {                                           /* grain: new every frame */
        c->grain = c->grain * 1664525u + 1013904223u;
        v += (c->grain >> 28) - 8u;
        if ((int32_t)v < 0) v = 0;
    }
    return v > bay[x & 3] ? 2u : 0u;
}
/* a pixel's place in the octant table and its angle, the long way (the dust pass's few pixels) */
static void rec_geo(int x, int y, int *o, int *th)
{
    int ix = x - REC_C, iy = y - REC_C, ax = ix >= 0 ? ix : -ix - 1, ay = iy >= 0 ? iy : -iy - 1, beta;
    if (ay <= ax) { *o = REC_OCT(ax, ay); beta = rec_a[*o]; }
    else { *o = REC_OCT(ay, ax); beta = 512 - rec_a[*o]; }
    *th = ix >= 0 ? (iy < 0 ? 512 - beta : 512 + beta) : (iy >= 0 ? 1536 - beta : 1536 + beta);
}

/* rows y0 .. y0 + h - 1 of the record into px (240 x h panel pixels: ink and bg as the panel takes them). px comes
 * filled with bg (cv_begin(240, h, T_BG): sw_draw), so only the ink is written */
/* ---- the deck (Reel) ---- */

static uint16_t dk_rgb(uint32_t rgb, int dim)           /* 0xRRGGBB as the panel takes it (RGB565, bytes swapped); dim: a third */
{
    uint32_t rr = rgb >> 16 & 255u, g = rgb >> 8 & 255u, b = rgb & 255u, v;
    if (dim) { rr /= 3u; g /= 3u; b /= 3u; }
    v = (rr >> 3) << 11 | (g >> 2) << 5 | b >> 3;
    return (uint16_t)(v >> 8 | (v & 255u) << 8);
}
static const uint32_t DK_LEADER[6] = {0xF2C14Eu, 0xE8603Cu, 0x5FBF8Fu, 0x4FA3D9u, 0xE9E4D4u, 0xC77DD9u};   /* the leader tapes */
static void dk_disc(uint16_t *px, int y0, int h, float cx, float cy, float rad, float hole, uint16_t c)   /* a disc, or a ring (hole > 0) */
{
    int y = (int)(cy - rad), ye = (int)(cy + rad) + 1, x;
    if (y < y0) y = y0;
    if (ye > y0 + h) ye = y0 + h;
    for (; y < ye; y++) {
        float dy = (float)y + 0.5f - cy, o = rad * rad - dy * dy, i = hole * hole - dy * dy, w, wi;
        uint16_t *row;
        if (o <= 0.0f) continue;
        w = fm_sqrtf(o); wi = i > 0.0f ? fm_sqrtf(i) : -1.0f;
        row = px + (y - y0) * 240;
        for (x = (int)(cx - w + 0.5f); x < (int)(cx + w + 0.5f); x++) {
            float dx = (float)x + 0.5f - cx;
            if (x < 0 || x >= 240 || (wi >= 0.0f && dx > -wi && dx < wi)) continue;
            row[x] = c;
        }
    }
}
static void dk_line(uint16_t *px, int y0, int h, float xa, float ya, float xb, float yb, int w, uint16_t c)   /* w px thick */
{
    float dx = xb - xa, dy = yb - ya, len = fm_sqrtf(dx * dx + dy * dy), t;
    int n, k;
    if ((ya < (float)y0 - 4.0f && yb < (float)y0 - 4.0f) || (ya > (float)(y0 + h) + 4.0f && yb > (float)(y0 + h) + 4.0f)) return;
    n = (int)(len * 2.0f) + 1;
    for (k = 0; k <= n; k++) {
        t = (float)k / (float)n;
        rec_strip_box(px, y0, h, (int)(xa + dx * t - 0.5f * (float)w + 0.5f), (int)(ya + dy * t - 0.5f * (float)w + 0.5f), w, w, c);
    }
}
static void dk_fray(uint16_t *px, int y0, int h, float xa, float ya, float xb, float yb, uint32_t age, uint32_t seed, uint16_t bg)
{   /* a worn belt: gaps cut across it, more as it ages (the oxide flaking off) */
    float dx = xb - xa, dy = yb - ya, len = fm_sqrtf(dx * dx + dy * dy);
    int n = (int)(len / 3.0f), k;
    for (k = 1; k < n; k++)
        if ((rec_hash((uint32_t)k, seed) >> 24) < age * 3u / 5u) {
            float t = (float)k / (float)n;
            rec_strip_box(px, y0, h, (int)(xa + dx * t) - 2, (int)(ya + dy * t) - 2, 4, 4, bg);
        }
}
/* the loop wheel (LOOP, STEPS): the LOOP's bar on a dark disc over the dimmed deck, turning once a bar under the head as
 * Soft Wax's record did (stopped on STEPS: at STEP). Its 16 places round the rim, a notch in amber where it stabs, the
 * root's letter where it changes; the bar's start a mark across the edge; the place under the head boxed, its
 * length dots along the edge */
static void rec_wheel(const Record *r, uint16_t *px, int y0, int h, uint16_t ink, uint16_t bg)
{
    const float C = (float)REC_C, TAU = 6.2831853f;
    const uint16_t disc = dk_rgb(0x141414u, 0), rim = dk_rgb(0xB8B8B0u, 0), dot = dk_rgb(0x555555u, 0), hit = dk_rgb(DK_LEADER[0], 0), word = dk_rgb(0xE8E4D8u, 0);
    uint32_t pos = r->view >= 0 ? (uint32_t)r->view & 0xFFFFu : r->pos_drawn;
    float ang = (float)pos * (TAU / 65536.0f);
    int s, k;
    (void)ink; (void)bg;
    dk_disc(px, y0, h, C, C, 106.0f, 104.0f, rim);
    dk_disc(px, y0, h, C, C, 104.0f, 0.0f, disc);
    for (s = 0; s < 16; s++) {
        float a = ang - (float)s * (TAU / 16.0f), sa = fm_sinf(a), ca = fm_cosf(a);
        if (r->hit[s]) dk_line(px, y0, h, C + 88.0f * sa, C - 88.0f * ca, C + 100.0f * sa, C - 100.0f * ca, 4, hit);
        else rec_strip_box(px, y0, h, (int)(C + 96.0f * sa) - 1, (int)(C - 96.0f * ca) - 1, 3, 3, dot);
        if (r->hroot[s][0] && !(r->view >= 0 && s == (int)((r->view >> 12) & 15))) {
            int lw = 6 * (int)rec_slen(r->hroot[s]) - 1, lx = (int)(C + 76.0f * sa), ly = (int)(C - 76.0f * ca);
            rec_strip_text(px, y0, h, lx - lw / 2, ly - 3, r->hroot[s], word);
        }
    }
    if (r->bar_mark) dk_line(px, y0, h, C + 82.0f * fm_sinf(ang), C - 82.0f * fm_cosf(ang), C + 104.0f * fm_sinf(ang), C - 104.0f * fm_cosf(ang), 2, word);
    if (r->view >= 0) {                                 /* STEPS: the place under the head, boxed; its length along the edge */
        rec_strip_box(px, y0, h, REC_C - 7, 16, 15, 1, word); rec_strip_box(px, y0, h, REC_C - 7, 30, 15, 1, word);
        rec_strip_box(px, y0, h, REC_C - 7, 16, 1, 15, word); rec_strip_box(px, y0, h, REC_C + 7, 16, 1, 15, word);
        for (k = 0; k < 8 * (int)r->cur_len; k += 2) {
            float a = ((float)k + 0.5f) * (TAU / 128.0f);
            rec_strip_box(px, y0, h, (int)(C + 109.0f * fm_sinf(a)), (int)(C - 109.0f * fm_cosf(a)), 2, 2, hit);
        }
    }
    rec_strip_text(px, y0, h, REC_C - 11, REC_C - 3, "LOOP", word);
}
static void rec_deck(Record *r, uint16_t *px, int y0, int h, uint16_t ink, uint16_t bg)
{
    const float C = (float)REC_C, RING = 70.0f, CAP = 25.0f, RO = 31.0f, TAU = 6.2831853f, ring = (float)r->dk_ring * (TAU / 65536.0f);
    const uint16_t spool = dk_rgb(0x262626u, 0), hub = dk_rgb(0xB8B8B0u, 0), dark = dk_rgb(0x555555u, 0), tick = dk_rgb(0xFFFFFFu, 0);
    float sx[6], sy[6], ca[6], sa[6];
    int s, k;
    (void)ink;
    for (s = 0; s < 6; s++) {
        float a = -0.25f * TAU + (float)s * (TAU / 6.0f) - ring;
        ca[s] = fm_cosf(a); sa[s] = fm_sinf(a);
        sx[s] = C + RING * ca[s]; sy[s] = C + RING * sa[s];
    }
    for (s = 0; s < 6; s++) {                           /* the belts: round the spool and its own roller by the capstan, so */
        float rb = (float)r->dk_r[s] + 3.0f, sp, cp, qx = C + RO * ca[s], qy = C + RO * sa[s];   /* none cross (petals) */
        uint16_t col = dk_rgb(DK_LEADER[s], r->dk_dim && s != r->dk_sel);
        if (!r->dk_r[s]) continue;
        sp = (rb - 5.0f) / (RING - RO); cp = fm_sqrtf(1.0f - sp * sp);
        for (k = -1; k <= 1; k += 2) {
            float mx = ca[s] * sp - (float)k * sa[s] * cp, my = sa[s] * sp + (float)k * ca[s] * cp;
            dk_line(px, y0, h, sx[s] + rb * mx, sy[s] + rb * my, qx + 5.0f * mx, qy + 5.0f * my, 4, col);
            if (r->dk_age[s]) dk_fray(px, y0, h, sx[s] + rb * mx, sy[s] + rb * my, qx + 5.0f * mx, qy + 5.0f * my, r->dk_age[s], (uint32_t)(s * 2 + (k > 0)), bg);
        }
        dk_disc(px, y0, h, sx[s], sy[s], rb + 2.0f, rb - 2.0f, col);
        for (k = 0; k < 24 && r->dk_age[s]; k++)           /* (its wound tape frays too) */
            if ((rec_hash((uint32_t)k, (uint32_t)s + 20u) >> 24) < r->dk_age[s] * 3u / 5u) {
                float a = (float)k * (TAU / 24.0f);
                rec_strip_box(px, y0, h, (int)(sx[s] + rb * fm_cosf(a)) - 2, (int)(sy[s] + rb * fm_sinf(a)) - 2, 4, 4, bg);
            }
        dk_disc(px, y0, h, qx, qy, 7.0f, 3.0f, col);
    }
    dk_disc(px, y0, h, C, C, CAP + 0.8f, CAP - 0.8f, hub);   /* the capstan, its rollers: the top one lit */
    dk_disc(px, y0, h, C, C, CAP - 0.8f, 0.0f, spool);
    for (s = 0; s < 6; s++) {                           /* the rollers, the top one's lit as its notes pass the head */
        dk_disc(px, y0, h, C + RO * ca[s], C + RO * sa[s], 3.0f, 0.0f, s == r->dk_sel ? tick : r->dk_r[s] ? hub : dark);
        dk_line(px, y0, h, C + 19.0f * ca[s], C + 19.0f * sa[s], C + 24.0f * ca[s], C + 24.0f * sa[s], 3, s == r->dk_sel ? tick : dark);
    }
    if (r->dk_rec) dk_disc(px, y0, h, C, C - 16.0f, 3.0f, 0.0f, dk_rgb(0xE8603Cu, 0));   /* REC: its lamp, under the head's roller */
    rec_strip_box(px, y0, h, 103, 111, 34, 12, dark);       /* the counter */
    rec_strip_box(px, y0, h, 104, 112, 32, 10, dk_rgb(0x101010u, 0));
    rec_strip_text(px, y0, h, REC_C - (6 * (int)rec_slen(r->dk_count) - 1) / 2, 114, r->dk_count, dk_rgb(0xE8E4D8u, 0));
    rec_strip_text(px, y0, h, REC_C - (6 * (int)rec_slen(r->tempo) - 1) / 2, 126, r->tempo, dk_rgb(0x9A9A9Au, 0));
    for (k = 0; k < 6; k++)                             /* the head: a pointer fixed at the top, over the reel there */
        rec_strip_box(px, y0, h, REC_C - 6 + k, 3 + k, 13 - 2 * k, 1, tick);
    for (s = 0; s < 6; s++) {                           /* the spools: a hub, three spokes turning once a pass, the notes */
        float rs = r->dk_r[s] ? (float)r->dk_r[s] : 9.0f, turn = (float)r->dk_turn[s] * (TAU / 65536.0f);
        int dim = r->dk_dim && s != r->dk_sel;
        dk_disc(px, y0, h, sx[s], sy[s], rs, 0.0f, spool);
        if ((r->dk_frz >> s) & 1u)                      /* FROZEN: a brake against the spool, outside */
            dk_line(px, y0, h, sx[s] + (rs + 8.0f) * ca[s] - 5.0f * sa[s], sy[s] + (rs + 8.0f) * sa[s] + 5.0f * ca[s],
                    sx[s] + (rs + 8.0f) * ca[s] + 5.0f * sa[s], sy[s] + (rs + 8.0f) * sa[s] - 5.0f * ca[s], 4, hub);
        if (!r->dk_r[s]) dk_disc(px, y0, h, sx[s], sy[s], rs + 0.6f, rs - 0.6f, dark);   /* (empty: an outline) */
        for (k = 0; k < 3; k++) {
            float a = (float)k * (TAU / 3.0f) - turn;   /* (with its tape) */
            dk_line(px, y0, h, sx[s], sy[s], sx[s] + 0.85f * rs * fm_cosf(a), sy[s] + 0.85f * rs * fm_sinf(a), 2, dim ? dark : hub);
        }
        dk_disc(px, y0, h, sx[s], sy[s], 0.38f * rs, 0.0f, dim ? dark : hub);
        dk_disc(px, y0, h, sx[s], sy[s], 2.0f, 0.0f, bg);
        for (k = 0; k < r->dk_nt[s] && k < 16; k++) {
            float a = -0.25f * TAU + ((float)r->dk_t[s][k] * (TAU / 256.0f) - turn), c = fm_cosf(a), n = fm_sinf(a);
            dk_line(px, y0, h, sx[s] + (rs + 1.0f) * c, sy[s] + (rs + 1.0f) * n, sx[s] + (rs + 8.0f) * c, sy[s] + (rs + 8.0f) * n, 2, dim ? dark : tick);
        }
    }
}

static void rec_strip(Record *r, uint16_t *px, int y0, int h, uint16_t ink, uint16_t bg, uint32_t frame)
{
    const uint16_t vin = r->vin ? r->vin : ink;
    uint32_t pos = r->view >= 0 ? (uint32_t)r->view & 0xFFFFu : r->pos_drawn, rot = pos >> 8, rot4 = pos >> 6;
    float ang = (float)pos * (6.2831853f / 65536.0f);
    int cs = (int)(fm_cosf(ang) * 256.0f), sn = (int)(fm_sinf(ang) * 256.0f);
    int y, x, s, i;
    RecPx c;
    char want[24];
    {   /* the label's print: made again when its words change */
        int n = 0, i;
        if (r->mark) { want[n++] = '\x01'; want[n++] = r->h_day ? 'D' : 'N'; }   /* (the mark: made again for the look) */
        for (i = 0; r->label[i] && n < 11; i++) want[n++] = r->label[i];
        want[n++] = '|';
        for (i = 0; r->tempo[i] && n < 23; i++) want[n++] = r->tempo[i];
        want[n] = 0;
        for (i = 0; want[i] == rec_tex_for[i] && want[i]; i++) {}
        if (want[i] != rec_tex_for[i]) {
            rec_make_label(r);
            for (i = 0; i < REC_LT * REC_LT; i++)       /* print: 0; paper: its grain, as the frame would hash it */
                rec_tex[i] = rec_tex[i] ? 0u : (uint8_t)(252u - (rec_hash((uint32_t)(i % REC_LT), (uint32_t)(i / REC_LT)) >> 27));
            for (i = 0; i <= n; i++) rec_tex_for[i] = want[i];
        }
    }
    c.r = r; c.pos = pos; c.rot = rot; c.rot4 = rot4; c.cs = cs; c.sn = sn;
    c.big2 = 2u * r->big; c.band = r->drums_on || r->bass_on;   /* (read once: the pixels' stores could alias them) */
    c.grain = 0x1234567u + frame * 0x9E3779B9u;
    for (i = 0; i < 256; i++) {                             /* what each radius is, as the pixels test it in this order */
        uint32_t ring = rec_ring[i];
        c.cls[i] = (uint8_t)((uint32_t)i > 2u * REC_DISC ? 0u : c.big2 && (uint32_t)i <= c.big2 ? (r->b_inv && i + 6 <= c.big2 ? 0u : 1u) : ring & 0x08 ? 0u
                   : c.band && i >= 2 * 44 && i <= 2 * 84 ? 0u : ring & 0x10 ? 2u : 3u);
    }
    if (r->deck_on) {                                   /* Reel: the deck; a card or a setup page's label over it, dimmed */
        rec_deck(r, px, y0, h, ink, bg);
        if (r->lw_on && !r->help && !r->big) rec_wheel(r, px, y0, h, ink, bg);
        if (r->help || r->big) {
            float R = (float)r->big + 0.5f;
            if (r->b_inv && !r->help) { dk_disc(px, y0, h, (float)REC_C, (float)REC_C, R, R - 3.0f, ink); dk_disc(px, y0, h, (float)REC_C, (float)REC_C, R - 3.0f, 0.0f, bg); }
            else dk_disc(px, y0, h, (float)REC_C, (float)REC_C, R, 0.0f, ink);
        }
        goto words;
    }
    for (y = y0; y < y0 + h; y++) {
        int iy = y - REC_C, ay = iy >= 0 ? iy : -iy - 1;
        uint16_t *row = px + (y - y0) * 240;
        int span = ay < REC_DISC ? (int)fm_sqrtf((float)(REC_DISC * REC_DISC - (ay + 1) * ay)) + 1 : 0;
        int xa = REC_C - span < 0 ? 0 : REC_C - span, xb = REC_C + span > 240 ? 240 : REC_C + span, seg;
        /* the row in four runs: left of the centre then right, each where the octant table is read one way or the other
         * (ay <= ax: (ax, ay); else (ay, ax)). In a run the angle is th0 + dir x the table's: the choices made once a run,
         * not once a pixel */
        for (seg = 0; seg < 4; seg++) {
            int s0, s1, th0, dir, flip = seg == 1 || seg == 2;   /* (runs 1, 2: ay > ax, the table read (ay, ax)) */
            int base = seg < 2 ? 1536 : 512, sg = seg < 2 ? (iy >= 0 ? -1 : 1) : (iy < 0 ? -1 : 1);
            if (seg == 0) { s0 = xa; s1 = REC_C - ay; }         /* ix < 0, ax = -ix - 1 >= ay */
            else if (seg == 1) { s0 = REC_C - ay; s1 = REC_C; }
            else if (seg == 2) { s0 = REC_C; s1 = REC_C + ay; }
            else { s0 = REC_C + ay; s1 = xb; }
            if (s0 < xa) s0 = xa;
            if (s1 > xb) s1 = xb;
            th0 = base + (flip ? sg * 512 : 0); dir = flip ? -sg : sg;   /* th = base + sg x beta, beta = a or 512 - a */
            if (flip)
                for (x = s0; x < s1; x++) {
                    int ax = x >= REC_C ? x - REC_C : REC_C - 1 - x, o = rec_tri[ay] + ax;
                    uint32_t k = rec_px(&c, x, y, o, th0 + dir * (int)rec_a[o], 0);
                    if (k) row[x] = k == 2u ? vin : ink;
                }
            else
                for (x = s0; x < s1; x++) {
                    int ax = x >= REC_C ? x - REC_C : REC_C - 1 - x, o = rec_tri[ax] + ay;
                    uint32_t k = rec_px(&c, x, y, o, th0 + dir * (int)rec_a[o], 0);
                    if (k) row[x] = k == 2u ? vin : ink;
                }
        }
    }
    /* the dust: each speck's few pixels drawn again, with it. A speck (radius rr, angle a) sits where a pixel's
     * r2 / 2 = rr and th / 2 = rot4 - a: near (rr + 0.5) at that angle; the 3 x 3 around it are tried the long way */
    for (i = 0; i < REC_DUSTN; i++) {
        uint32_t rr = REC_DUSTL[i][0], a = REC_DUSTL[i][1], t = (rot4 - a) & 1023u;
        float ph = (float)(2u * t + 1u) * (6.2831853f / 2048.0f), rad = (float)rr + 0.5f;
        int cx = REC_C + (int)fm_floorf(rad * fm_sinf(ph)), cy = REC_C + (int)fm_floorf(-rad * fm_cosf(ph)), dx, dy;
        if (cy + 1 < y0 || cy - 1 >= y0 + h) continue;
        for (dy = -1; dy <= 1; dy++)
            for (dx = -1; dx <= 1; dx++) {
                int xx = cx + dx, yy = cy + dy, o, th;
                uint32_t k;
                if (yy < y0 || yy >= y0 + h || xx < 0 || xx >= 240) continue;
                rec_geo(xx, yy, &o, &th);
                if (rec_r2[o] >> 1 != rr || ((uint32_t)th >> 1) != t) continue;   /* (not this speck's) */
                k = rec_px(&c, xx, yy, o, th, 1);
                px[(yy - y0) * 240 + xx] = k == 2u ? vin : k ? ink : bg;
            }
    }
    /* the steps on the rim: a dot each, a square where a stab was */
    for (s = 0; s < 16; s++) {
        float a = ang - (float)s * (6.2831853f / 16.0f);
        int sx = REC_C + (int)(REC_RIM * fm_sinf(a)), sy = REC_C - (int)(REC_RIM * fm_cosf(a));
        int big = r->steps[s] > 76u, k = big ? 2 : 1;
        rec_strip_box(px, y0, h, sx - k, sy - k, 2 * k + 1, 2 * k + 1, vin);
    }
    if (r->drums_on) {                                              /* the drums: a spoke a hit, turning with the record */
        static const uint8_t R0[4] = {54, 70, 78, 46}, R1[4] = {68, 76, 83, 52};   /* KICK, SNARE, HATS, PERC */
        for (s = 0; s < 16; s++) {
            float a = ang - (float)s * (6.2831853f / 16.0f), sa = fm_sinf(a), ca = fm_cosf(a);
            int k, q;
            for (q = 0; q < 4; q++) {
                if (!((r->dhit[s] >> q) & 1u)) continue;
                for (k = R0[q]; k <= R1[q]; k++)            /* an accent solid, a hit faded (every other pixel) */
                    if (k > r->big && ((r->dhit[s] >> (4 + q)) & 1u || !((k - R0[q]) & 1)))   /* (none under a grown label) */
                        rec_strip_box(px, y0, h, REC_C + (int)((float)k * sa), REC_C - (int)((float)k * ca), 1, 1, vin);
            }
        }
    }
    if (r->bass_on) {                                               /* the bass: an arc a note, higher degrees further out */
        for (s = 0; s < 16; s++) {
            float a0, rr, da, a;
            int k;
            if (!r->blen[s]) continue;
            rr = 48.0f + 4.0f * (float)r->bdeg[s];
            if (rr <= (float)r->big + 2.0f) continue;                /* (under a grown label: none) */
            a0 = ang - (float)s * (6.2831853f / 16.0f);
            da = 0.8f / rr;
            for (a = a0; a > a0 - ((float)r->blen[s] - 0.15f) * (6.2831853f / 16.0f); a -= da) {
                float sa = fm_sinf(a), ca = fm_cosf(a);
                for (k = 0; k < 2; k++)                             /* two pixels thick */
                    rec_strip_box(px, y0, h, REC_C + (int)((rr + (float)k) * sa), REC_C - (int)((rr + (float)k) * ca), 1, 1, vin);
            }
            {   /* its start: a short tick across */
                float sa = fm_sinf(a0), ca = fm_cosf(a0);
                for (k = -2; k <= 3; k++)
                    rec_strip_box(px, y0, h, REC_C + (int)((rr + (float)k) * sa), REC_C - (int)((rr + (float)k) * ca), 1, 1, vin);
            }
        }
    }
    /* LOOP: a notch cut at each place it stabs, and the root's letter where it changes */
    for (s = 0; s < 16; s++) {
        float a = ang - (float)s * (6.2831853f / 16.0f), sa = fm_sinf(a), ca = fm_cosf(a);
        int k;
        if (!r->hit[s] || r->big + 2 > 99) continue;              /* (a label grown over them: none, nor their letters) */
        for (k = 99; k <= 106; k++)
            rec_strip_box(px, y0, h, REC_C + (int)((float)k * sa) - 1, REC_C - (int)((float)k * ca) - 1, 3, 3, vin);
        if (r->hroot[s][0] && r->big + 6 <= 90 && !(r->view >= 0 && s == (int)((r->view >> 12) & 15))) {
            int lx = REC_C + (int)(90.0f * sa), ly = REC_C - (int)(90.0f * ca), lw = 6 * (int)rec_slen(r->hroot[s]) - 1;
            rec_strip_box(px, y0, h, lx - lw / 2 - 2, ly - 5, lw + 4, 11, bg);
            rec_strip_text(px, y0, h, lx - lw / 2, ly - 3, r->hroot[s], ink);
        }
    }
    if (r->bar_mark) {   /* STEPS, BSTEP: the bar's start (1:1's start), a bar across the edge, turning with the record: in
                          * the ink on coloured vinyl, dark on plain (so it is never a groove's colour) */
        float sa = fm_sinf(ang), ca = fm_cosf(ang);
        uint16_t mk = r->vin ? ink : bg, edge = r->vin ? bg : ink;
        int k;
        for (k = 95; k <= 118; k++)
            rec_strip_box(px, y0, h, REC_C + (int)((float)k * sa) - 2, REC_C - (int)((float)k * ca) - 2, 4, 4, edge);
        for (k = 96; k <= 117; k++)
            rec_strip_box(px, y0, h, REC_C + (int)((float)k * sa) - 1, REC_C - (int)((float)k * ca) - 1, 2, 2, mk);
    }
    if (r->view >= 0) {                                             /* STEPS: the place under the needle, boxed */
        int k;
        rec_strip_box(px, y0, h, REC_C - 6, 10, 13, 1, ink); rec_strip_box(px, y0, h, REC_C - 6, 22, 13, 1, ink);
        rec_strip_box(px, y0, h, REC_C - 6, 10, 1, 13, ink); rec_strip_box(px, y0, h, REC_C + 6, 10, 1, 13, ink);
        for (k = 0; k < 8 * (int)r->cur_len; k++) {                 /* its length: dots along the edge */
            float a = -((float)k + 0.5f) * (6.2831853f / 128.0f);
            if (k & 1) continue;
            rec_strip_box(px, y0, h, REC_C + (int)(112.0f * fm_sinf(a)), REC_C - (int)(112.0f * fm_cosf(a)), 1, 1, vin);
        }
    }
    /* the needle, fixed at the top */
    rec_strip_box(px, y0, h, REC_C, 2, 1, REC_C - (r->big > REC_LABEL ? r->big : REC_LABEL) - 4, ink);
    rec_strip_box(px, y0, h, REC_C - 2, 2, 5, 4, ink);
    for (s = 0; s < 4; s++) {                                       /* the lines' letters, with HOLD / REVERSE */
        if (r->big + 6 > REC_GROOVE_R[s] || ((r->drums_on || r->bass_on) && REC_GROOVE_R[s] < 84)) continue;   /* (under the grown label, the drums) */
        int hd = (r->hold >> s) & 1, rv = (r->rev >> s) & 1;
        char t[4] = {(char)('A' + s), hd ? ((r->burn >> s) & 1 ? 'B' : 'H') : rv ? 'R' : 0, hd && rv ? 'R' : 0, 0};
        rec_strip_box(px, y0, h, REC_C + 3, REC_C - REC_GROOVE_R[s] - 4, 6 * (1 + (hd || rv) + (hd && rv)) + 1, 9, bg);
        rec_strip_text(px, y0, h, REC_C + 4, REC_C - REC_GROOVE_R[s] - 3, t, ink);
        if ((r->muted >> s) & 1u) {                                 /* muted: the letter faded to every other pixel */
            int x, y, ty = REC_C - REC_GROOVE_R[s] - 3;
            for (y = 0; y < 7; y++)
                for (x = (y & 1); x < 5; x += 2) rec_strip_box(px, y0, h, REC_C + 4 + x, ty + y, 1, 1, bg);
        }
    }
words:
    if (r->help) {                                                  /* help: the title over a rule, the lines */
        rec_strip_text2(px, y0, h, REC_C + 1 - 6 * (int)rec_slen(r->h_title), REC_C - (r->help == 2u ? 92 : 82), r->h_title, bg);
        if (r->help == 3u) {                                        /* the mark: the herdboy, dark on light in every look */
            int y, x, o = REC_C - MARK_ABOUT_N / 2, st = (MARK_ABOUT_N + 7) / 8, rr = MARK_ABOUT_N / 2 + 3;
            uint16_t dark = r->h_day ? ink : bg;
            for (y = y0 > REC_C - rr ? y0 : REC_C - rr; y < y0 + h && y < REC_C + rr; y++) {   /* (straight into the strip's rows) */
                uint16_t *row = px + (y - y0) * 240;
                if (r->h_day) {                                         /* DAY: the dark card, a paper disc under the mark */
                    int dy = 2 * (y - REC_C) + 1, sp = (int)fm_sqrtf((float)(4 * rr * rr - dy * dy)) / 2;
                    for (x = REC_C - sp; x < REC_C + sp; x++) row[x] = bg;
                }
                if (y >= o && y < o + MARK_ABOUT_N) {
                    const uint8_t *m = (r->h_pic ? r->h_pic : MARK_ABOUT) + (y - o) * st;
                    for (x = 0; x < MARK_ABOUT_N; x++) if ((m[x >> 3] >> (x & 7)) & 1u) row[o + x] = dark;
                }
            }
            if (r->h_name) {                                    /* a picture's name: round the rim (a straight line ran off the edge), */
                rec_strip_arc(px, y0, h, r->h_foot, REC_ARC_RB, ink, 1, REC_RIM_SEMI);   /* on a clear halo */
                rec_strip_arc(px, y0, h, r->h_foot, REC_ARC_RB, bg, 0, REC_RIM_SEMI);
            } else rec_strip_foot(px, y0, h, REC_C + 90, r->h_foot, bg, ink);   /* (under the picture, over its ground's edge) */
            return;
        }
        if (r->help == 2u) {                                        /* the code: 4 px a module, dark on light in every look */
            int qx, qy, o = REC_C - 2 * ABOUT_QR_N;
            uint16_t dark = r->h_day ? ink : bg;
            if (r->h_day) rec_strip_box(px, y0, h, o - 12, o - 12, 4 * ABOUT_QR_N + 24, 4 * ABOUT_QR_N + 24, bg);
            for (qy = 0; qy < ABOUT_QR_N; qy++)
                for (qx = 0; qx < ABOUT_QR_N; qx++)
                    if ((ABOUT_QR[qy] >> (ABOUT_QR_N - 1 - qx)) & 1u) rec_strip_box(px, y0, h, o + 4 * qx, o + 4 * qy, 4, 4, dark);
            rec_strip_foot(px, y0, h, REC_C + 74, r->h_foot, bg, ink);
            return;
        }
        rec_strip_box(px, y0, h, REC_C - 60, REC_C - 63, 120, 2, bg);
        rec_strip_foot(px, y0, h, REC_C + 74, r->h_foot, bg, ink);
        for (s = 0; s < HELP_LINES; s++)
            rec_strip_text2(px, y0, h, REC_C + 1 - 6 * (int)rec_slen(r->h_line[s]), REC_C - 54 + 18 * s, r->h_line[s], bg);
        return;
    }
    if (r->big >= REC_BIG) {                                        /* the grown label's words */
        const uint16_t wd = r->b_inv ? ink : bg, pa = r->b_inv ? bg : ink;   /* the words, the paper under them */
        if (!r->b_inv) rec_strip_text2(px, y0, h, REC_C + 1 - 6 * (int)rec_slen(r->b_title), REC_C - 60, r->b_title, wd);
        int nl = 0, dy;
        while (nl < 5 && r->b_line[nl][0]) nl++;
        dy = (5 - nl) * 9;                                          /* (fewer pages: the lines centred) */
        for (s = 0; s < (r->b_inv ? 5 : 4); s++) {          /* (the page menu: five lines where the title was) */
            int w = 12 * (int)rec_slen(r->b_line[s]) - 2, x = REC_C - w / 2, y = r->b_inv ? REC_C - 47 + dy + 18 * s : REC_C - 37 + 19 * s;
            if (!r->b_line[s][0]) continue;
            if (s == r->b_sel) rec_strip_box(px, y0, h, x - 3, y - 2, w + 6, 18, wd);
            rec_strip_text2(px, y0, h, x, y, r->b_line[s], s == r->b_sel ? pa : wd);
        }
        rec_strip_foot(px, y0, h, REC_C + 45, r->b_foot, wd, pa);
    }
    /* the corners: a word of six letters at most at scale 2, off the disc (rows 1-14 and 225-238 leave 80 px each
     * side), and the small words beside the big ones, on their line (Theo: the knob map under them ran over the
     * record; with the small words beside, it moves up into their row, and down under the record at the bottom) */
    if (!r->knobs_on) {
        rec_strip_text2(px, y0, h, 3, 2, r->corner[0], ink);
        rec_strip_text(px, y0, h, 3 + 12 * (int)rec_slen(r->corner[0]) + 3, 9, r->corner2, ink);
        rec_strip_text2(px, y0, h, 239 - 12 * (int)rec_slen(r->corner[1]), 2, r->corner[1], ink);
        rec_strip_text(px, y0, h, 239 - 12 * (int)rec_slen(r->corner[1]) - 5 - rec_text_w(r->corner_tr2, 1), 9, r->corner_tr2, ink);
        if (r->map_on) {                                            /* the knob map: 1 2 under the top words, 3 4 over the bottom ones,
                                                                     * in the screen's corners, off the record */
            for (s = 0; s < 4; s++) {
                int x = s & 1 ? 237 - rec_text_w(r->k_map[s], 1) : 3, y = s < 2 ? 19 : 213;
                rec_strip_halo(px, y0, h, x, y, r->k_map[s], 1, bg);
                rec_strip_text(px, y0, h, x, y, r->k_map[s], ink);
            }
        }
    }
    if (r->knobs_on) {                                              /* the knob page: dials in the corners */
        for (s = 0; s < 4; s++) {
            /* a corner: the dial on the screen's edge (radius 11), label over value beside it, both at scale 2
             * (values are seven letters at most) */
            int right = s & 1, by = (s & 2) ? 194 : 0, dc = right ? 226 : 13, yc = by + 16, tx, tw, lw;
            if (!r->k_outline) rec_strip_box(px, y0, h, right ? 152 : 0, by, 88, 33, bg);
            if (!r->k_label[s][0] && !r->k_val[s][0]) continue;   /* an empty place on the page: no dial */
            lw = 12 * (int)rec_slen(r->k_label[s]) - 2;
            tx = right ? 211 - lw : 28;
            if (r->k_mark == s + 1) {                               /* inverted, 1 clear pixel round it */
                rec_strip_box(px, y0, h, tx - 1, by, lw + 2, 16, ink);
                {   /* .. its edge torn a little (never into the letters) */
                    int i;
                    for (i = 0; i < 16; i++) if (rec_hash((uint32_t)i >> 1, (uint32_t)s + 90u) >> 31) rec_strip_box(px, y0, h, tx + lw + 1, by + i, 1, 1, ink);
                    for (i = -1; i <= lw; i++) {
                        if (rec_hash((uint32_t)(i + 1) / 2u, (uint32_t)s + 92u) >> 30 == 0u) rec_strip_box(px, y0, h, tx + i, by + 15, 1, 1, bg);
                    }
                }
                rec_strip_text2(px, y0, h, tx, by + 1, r->k_label[s], bg);
            } else {
                if (r->k_outline) rec_strip_halo(px, y0, h, tx, by + 1, r->k_label[s], 2, bg);
                rec_strip_text2(px, y0, h, tx, by + 1, r->k_label[s], ink);
            }
            r->k_val[s][7] = 0;
            tw = 12 * (int)rec_slen(r->k_val[s]) - 2;
            tx = right ? 211 - tw : 28;
            if (r->k_outline && !r->k_list[s]) rec_strip_halo(px, y0, h, tx, by + 18, r->k_val[s], 2, bg);
            if (r->k_list[s]) {                                     /* a list value: boxed, a clear pixel inside */
                if (r->k_outline) rec_strip_box(px, y0, h, tx - 3, by + 15, tw + 6, 20, bg);
                rec_strip_box(px, y0, h, tx - 2, by + 16, tw + 4, 18, ink);
                rec_strip_box(px, y0, h, tx - 1, by + 17, tw + 2, 16, bg);
            }
            rec_strip_text2(px, y0, h, tx, by + 18, r->k_val[s], ink);
            {
                /* the dial: a brush stroke round to the value, thick to thin, its bristles drying towards the end;
                 * the rest of the way round a dotted groove */
                int dx, dy, f = r->k_f[s] < 8 ? 8 : r->k_f[s];
                for (dy = -13; dy <= 13; dy++) {
                    if (yc + dy < y0 || yc + dy >= y0 + h) continue;
                    for (dx = -13; dx <= 13; dx++) {
                        int at = (dy + 13) * 27 + dx + 13, q = rec_dial_r[at], p = rec_dial_s[at], on = 0;
                        if (q > 211) continue;                      /* (13.2 px) */
                        if (p <= f) {
                            int t = p * 256 / (f < 14 ? 14 : f), b = q * 7 / 80;      /* along the stroke; the bristle */
                            int ro = 196 + (int)(rec_hash((uint32_t)p >> 5, (uint32_t)s + 40u) >> 29) , ri = ro - 83 + t * 42 / 256;
                            on = q >= ri && q <= ro;
                            if (on && t > 140 && (int)(rec_hash((uint32_t)b, (uint32_t)s + 5u) >> 24) < (t - 128) * 5 / 4 &&
                                rec_hash((uint32_t)p / 9u, (uint32_t)b + 70u) >> 31) on = 0;
                        } else on = p != 255 && q >= 163 && q < 179 && (p / 12) & 1;
                        if (on || r->k_outline) rec_strip_box(px, y0, h, dc + dx, yc + dy, 1, 1, on ? ink : bg);
                    }
                }
            }
        }
        rec_strip_tabs(r, px, y0, h, ink, bg);
        return;
    }
    if (r->tabs_on) { rec_strip_tabs(r, px, y0, h, ink, bg); return; }   /* (a page with no knobs, its button held: the tabs, not the bottom corners) */
    rec_strip_text2(px, y0, h, 3, 224, r->corner[2], ink);
    if (r->corner_inv && r->corner[3][0]) {                          /* REC: inverted, a clear pixel round it */
        int w = 12 * (int)rec_slen(r->corner[3]) - 2;
        rec_strip_box(px, y0, h, 238 - w, 222, w + 2, 17, ink);
        rec_strip_text2(px, y0, h, 239 - w, 224, r->corner[3], bg);
    } else rec_strip_text2(px, y0, h, 239 - 12 * (int)rec_slen(r->corner[3]), 224, r->corner[3], ink);
    rec_strip_text(px, y0, h, 239 - 12 * (int)rec_slen(r->corner[3]) - 5 - rec_text_w(r->corner_br2, 1), 229, r->corner_br2, ink);   /* (beside the bottom right word, as the top's) */
}
