/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the main screen, drawn a strip at a time (rec_strip): the deck (six spools round the capstan), and on LOOP and
 * STEPS the loop wheel over it; a card (help), a setup page's label (big) or the knobs' corners and dials over those.
 * (The name and much of the code are Soft Wax's record's: the record itself is gone, 2026-12-22.)
 *
 * No framebuffer: rec_strip draws rows y0 .. y0 + h - 1 into a 240-wide strip of panel pixels.
 * Needs: <stdint.h>, fastmath.h (fm_*), mo_font.h (MO_FONT). REC_POOL places the tables (the FM-1: .pool). */

#ifndef REC_POOL
#define REC_POOL
#endif

#define REC_C 120                       /* the centre */
#define REC_RIM 109                     /* the steps' circle */
#define REC_HELP 108                    /* grown over the whole record: help */
#define HELP_LINES 7
#include "about_qr.h"
#include "mark.h"                       /* the maker's mark: ABOUT's card (and the power-on label, boot.c) */
#define REC_BIG 74                      /* the label grown, for a setup page's list */

typedef struct {
    volatile uint16_t pos;              /* where the bar is: 65536 = a bar (the audio, each block) */
    char tempo[12];                     /* in the capstan */
    uint16_t pos_drawn;                 /* pos as the frame began (sw_draw): both strips drawn from the one turn */
    uint8_t hit[16]; char hroot[16][4];  /* LOOP: the shown bar's places (cut into the rim), a root where it changes */
    int32_t view;                       /* STEPS: the turn shown (the record stopped there); -1: pos */
    uint8_t cur_len;                    /* STEPS: the place's length in 16ths (0: empty) */
    uint8_t bar_mark;                   /* STEPS, BSTEP: the bar's start marked across the edge */
    uint8_t corner_inv;                 /* the bottom right word inverted (REC) */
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
    char k_tabs[9][14]; uint8_t k_tab_n, k_tab_on;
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
    /* Reel: the deck (layout D, the design's "The screen") in place of the record on the main screen: six spools in a
     * ring round a capstan, each reel's loop a belt of leader tape from its spool round the capstan; a longer loop a
     * bigger spool, the tape once round a pass; its notes white bands on the tape, carried round
     * with it: each plays as it passes the roller at the capstan, the reel's playhead (Theo 2026-12-25; once: ticks
     * round the spool, playing at its top) */
    uint8_t dk_r[6];                    /* each spool's radius in px (0: an empty reel) */
    uint16_t dk_turn[6];                /* where each is in its pass: 65536 a pass */
    uint8_t dk_nt[6], dk_t[6][16];      /* its notes (16 shown at most): where in the pass, 256 a pass */
    uint16_t dk_ring;                   /* the ring turned: 65536 a turn (reel s at s sixths round from the top) */
    uint8_t dk_lit;                     /* a bit a reel: its roller lit, a note of it just played */
    uint8_t dk_sel, dk_dim;             /* the reel at the top (its spoke lit); dim: the others faded (the ring turning) */
    uint8_t dk_rec;                     /* REC armed onto a reel (its number + 1): the lamp on the capstan */
    uint8_t lw_on;                      /* LOOP and STEPS: the loop wheel over the deck (hit, hroot, view, bar_mark, cur_len as the record had them) */
    uint8_t dk_age[6], dk_frz;          /* each reel's age (255: worn out; its belt frays into gaps), FROZEN (a bit a reel: a brake on its spool) */
    char dk_count[6];                   /* the counter, in the capstan */
    uint8_t rg_run, k_page, k_name;     /* MOSAIC (rings.c): PLAY runs; the knob page's place under ARP (0: REEL; 3: the deck with its corners); the foot is one name, not pages */
    uint16_t rg_ph[6], rg_open;         /* .. each reel's place in its loop, an open loop's length so far: ticks */
    uint8_t pal, day;                   /* the deck's palette (DK_PAL), and DAY: its colours for a paper ground */
} Record;

static uint8_t rec_dial_r[27 * 27] REC_POOL, rec_dial_s[27 * 27] REC_POOL;   /* a dial: radius x 16, place round it (0 .. 250
                                                                                 * from the lower left, clockwise; 255 the gap) */
static float rec_atan(float z);
static void rec_init(void)
{
    int ax, ay;
    for (ay = 0; ay < 27; ay++)
        for (ax = 0; ax < 27; ax++) {
            int dx = ax - 13, dy = ay - 13, th;
            float r = fm_sqrtf((float)(dx * dx + dy * dy)), ux = (float)(dx < 0 ? -dx : dx), uy = (float)(dy < 0 ? -dy : dy), b;
            /* b: the angle off the vertical, 0 .. 512 (2048 a turn) */
            b = !dx && !dy ? 0.0f : ux <= uy ? rec_atan(ux / uy) * (2048.0f / 6.2831853f) : 512.0f - rec_atan(uy / ux) * (2048.0f / 6.2831853f);
            th = (int)(b + 0.5f);
            th = dx >= 0 ? (dy < 0 ? th : 1024 - th) : (dy >= 0 ? 1024 + th : 2048 - th);   /* clockwise from the top */
            th = (th + 768) & 2047;     /* 0 at the lower left */
            rec_dial_r[ay * 27 + ax] = (uint8_t)(r * 16.0f > 255.0f ? 255 : (int)(r * 16.0f));
            rec_dial_s[ay * 27 + ax] = (uint8_t)(th > 1536 ? 255 : th * 250 / 1536);
        }
}

/* 5 x 7 text at scale sc, into a strip (rows y0 .. y0 + h) */
static int rec_text_w(const char *s, int sc) { int n = 0; while (s[n]) n++; return n ? (6 * n - 1) * sc : 0; }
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
static void rec_strip_tabs(const Record *r, uint16_t *px, int y0, int h, uint16_t ink, uint16_t bg)   /* the foot: the tabs */
{
    int w = 0, x, s, a = 0, n = r->k_tab_n;
    int gap = 6;
    for (s = 0; s < n; s++) w += rec_text_w(r->k_tabs[s], 1) + (s ? 6 : 0);
    if (w > 236 && n > 1) { w -= 2 * (n - 1); gap = 4; }   /* (GLO's: closer together) */
    while (w > 236 && n - a > 1) {                      /* (still too long: the end further from the page shown goes) */
        if (r->k_tab_on - a > n - 1 - r->k_tab_on) w -= rec_text_w(r->k_tabs[a++], 1) + gap;
        else w -= rec_text_w(r->k_tabs[--n], 1) + gap;
    }
    x = 120 - w / 2;
    rec_strip_box(px, y0, h, 0, 228, 240, 12, bg);
    for (s = a; s < n; s++) {
        int tw = rec_text_w(r->k_tabs[s], 1);
        if (s == r->k_tab_on) {
            rec_strip_box(px, y0, h, x - 1, 229, tw + 2, 9, ink);
            rec_strip_text(px, y0, h, x, 230, r->k_tabs[s], bg);
        } else rec_strip_text(px, y0, h, x, 230, r->k_tabs[s], ink);
        x += tw + gap;
    }
}
/* ---- the deck (Reel) ---- */

static uint16_t dk_rgb(uint32_t rgb, int dim)           /* 0xRRGGBB as the panel takes it (RGB565, bytes swapped); dim: a third */
{
    uint32_t rr = rgb >> 16 & 255u, g = rgb >> 8 & 255u, b = rgb & 255u, v;
    if (dim) { rr /= 3u; g /= 3u; b /= 3u; }
    v = (rr >> 3) << 11 | (g >> 2) << 5 | b >> 3;
    return (uint16_t)(v >> 8 | (v & 255u) << 8);
}
/* the palettes: each reel's leader tape (its colour is the reel's: the same reel in every palette is the same hue's
 * place), for NIGHT and for DAY (darker, and no white on paper) */
#define DK_PALS 4u
#define DK_RINGS 2u                                    /* the first two are rings and tape (rings.c): MOSAIC, MONO; the rest the spools */
static const struct { const char *name; uint32_t lead[2][6]; } DK_PAL[DK_PALS] = {
    /* Tessera's MOSAIC (yellow, blue, hot pink, green) and two more of its inks (lilac, teal); on paper sepia, navy,
     * crimson, forest, plum, teal. With it the deck is rings and the pages are tape (rings.c) */
    {"MOSAIC", {{0xFFD020u, 0x88C0FFu, 0xFF58B0u, 0x60FF80u, 0xC096FFu, 0x40E0D0u},
                {0x643C08u, 0x1E328Cu, 0x8C102Eu, 0x105422u, 0x642882u, 0x005054u}}},
    /* one ink: the chosen reel in full (ACCENT), the others this grey (Theo 2026-12-25). In FADED's old place (kept by number) */
    {"MONO",   {{0x9C9C9Cu, 0x9C9C9Cu, 0x9C9C9Cu, 0x9C9C9Cu, 0x9C9C9Cu, 0x9C9C9Cu},
                {0x504C44u, 0x504C44u, 0x504C44u, 0x504C44u, 0x504C44u, 0x504C44u}}},
    {"OXIDE",  {{0xE0A04Au, 0xC0583Eu, 0xA4A84Eu, 0x62A69Cu, 0xE6D3A8u, 0xB07084u},
                {0xB0741Eu, 0x92361Cu, 0x6A7024u, 0x33706Au, 0x7A6440u, 0x7C4458u}}},
    {"SIGNAL", {{0xFFD400u, 0xFF4436u, 0x2FD35Au, 0x2A8CFFu, 0xFFFFFFu, 0xFF3DB4u},
                {0xB89400u, 0xD8231Au, 0x0E8F36u, 0x0058CCu, 0x161616u, 0xC20E78u}}},
};
/* the deck's own tones, NIGHT and DAY: the ground (as sw_theme's), spools, hubs, the unlit, the lit (head, notes, roller),
 * the counter's box and words, the tempo, REC's lamp. The spools, capstan and wheel stay dark in both */
enum { DT_GROUND, DT_SPOOL, DT_HUB, DT_DARK, DT_TICK, DT_BOX, DT_WORD, DT_TEMPO, DT_LAMP, DT_N };
static const uint32_t DK_TONE[2][DT_N] = {
    {0x080808u, 0x262626u, 0xB8B8B0u, 0x555555u, 0xFFFFFFu, 0x101010u, 0xE8E4D8u, 0x9A9A9Au, 0xE8603Cu},
    {0xE8E0CCu, 0x2B2926u, 0xB8B8B0u, 0x9A958Au, 0x161616u, 0x101010u, 0xE8E4D8u, 0x9A9A9Au, 0xD8231Au},
};
static uint16_t dk_tone(const Record *r, int t) { return dk_rgb(DK_TONE[r->day & 1u][t], 0); }
static uint16_t dk_lead(const Record *r, int s, int dim)   /* a reel's leader; dim: two thirds of the way to the ground */
{
    uint32_t c = DK_PAL[r->pal % DK_PALS].lead[r->day & 1u][s], g = DK_TONE[r->day & 1u][DT_GROUND], o = 0;
    int k;
    if (!dim) return dk_rgb(c, 0);
    for (k = 0; k < 24; k += 8) o |= (((c >> k & 255u) + 2u * (g >> k & 255u)) / 3u) << k;
    return dk_rgb(o, 0);
}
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
/* a reel's belt: from its roller's side facing the capstan (the playhead), anticlockwise: round the roller, out along one
 * side, round the spool, back along the other. In the reel's own axes: e from the capstan out, f across */
typedef struct { float ca, sa, qx, qy, d, rb, b, sp, cp, t, len; } dk_belt_t;
static void dk_belt(dk_belt_t *b, float c, float ca, float sa, float ring, float ro, float rs)
{
    float x, x2;
    b->ca = ca; b->sa = sa; b->qx = c + ro * ca; b->qy = c + ro * sa; b->d = ring - ro; b->rb = rs + 3.0f;
    x = (b->rb - 5.0f) / b->d; x2 = x * x;              /* (the sides touch both: towards the roller by this sine) */
    b->sp = -x; b->cp = fm_sqrtf(1.0f - x2);
    b->b = 1.5707963f + x * (1.0f + x2 * (0.1666667f + x2 * (0.075f + x2 * 0.0446429f)));   /* (their angle from e: pi/2 + asin x) */
    b->t = b->d * b->cp;
    b->len = 2.0f * (5.0f * (3.1415927f - b->b) + b->t + b->b * b->rb);
}
static void dk_at(const dk_belt_t *b, float u, float *x, float *y, float *tx, float *ty)   /* u px along it: the place, the way on */
{
    float r1 = 5.0f * (3.1415927f - b->b), w = 2.0f * b->b * b->rb, a, r, e, f, te, tf;
    int side = 0;
    if (u < r1) { a = 3.1415927f - u * 0.2f; r = 5.0f; e = 0.0f; }
    else if (u < r1 + b->t) { a = b->b; r = 5.0f; e = u - r1; side = 1; }
    else if (u < r1 + b->t + w) { a = b->b - (u - r1 - b->t) / b->rb; r = b->rb; e = b->d; }
    else if (u < r1 + 2.0f * b->t + w) { a = -b->b; r = b->rb; e = u - r1 - b->t - w; side = 2; }
    else { a = -b->b - (u - r1 - 2.0f * b->t - w) * 0.2f; r = 5.0f; e = 0.0f; }
    te = fm_sinf(a); tf = -fm_cosf(a);
    f = r * fm_sinf(a);
    if (side) { f += tf * e; e = r * fm_cosf(a) + te * e + (side == 2 ? b->d : 0.0f); }
    else e += r * fm_cosf(a);
    *x = b->qx + e * b->ca - f * b->sa; *y = b->qy + e * b->sa + f * b->ca;
    *tx = te * b->ca - tf * b->sa; *ty = te * b->sa + tf * b->ca;
}
/* the loop wheel (LOOP, STEPS): the LOOP's bar on a dark disc over the dimmed deck, turning once a bar under the head as
 * Soft Wax's record did (stopped on STEPS: at STEP). Its 16 places round the rim, a notch in amber where it stabs, the
 * root's letter where it changes; the bar's start a mark across the edge; the place under the head boxed, its
 * length dots along the edge */
static void rec_wheel(const Record *r, uint16_t *px, int y0, int h, uint16_t ink, uint16_t bg)
{
    const float C = (float)REC_C, TAU = 6.2831853f;
    const uint16_t disc = dk_rgb(0x141414u, 0), rim = dk_tone(r, DT_HUB), dot = dk_rgb(0x555555u, 0), word = dk_rgb(0xE8E4D8u, 0);
    const uint16_t hit = dk_rgb(DK_PAL[r->pal % DK_PALS].lead[0][0], 0);   /* (the first reel's NIGHT colour: the disc is dark in DAY too) */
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
    rec_strip_text(px, y0, h, REC_C - 14, REC_C - 3, "PULSE", word);
}
static void rec_deck(Record *r, uint16_t *px, int y0, int h, uint16_t ink, uint16_t bg)
{
    const float C = (float)REC_C, RING = 70.0f, CAP = 25.0f, RO = 31.0f, TAU = 6.2831853f, ring = (float)r->dk_ring * (TAU / 65536.0f);
    const uint16_t spool = dk_tone(r, DT_SPOOL), hub = dk_tone(r, DT_HUB), dark = dk_tone(r, DT_DARK), tick = dk_tone(r, DT_TICK);
    const uint16_t inner = dk_rgb(DK_TONE[0][DT_DARK], 0), lit = dk_rgb(DK_TONE[0][DT_TICK], 0), edge = dk_rgb(DK_TONE[0][DT_BOX], 0);   /* (on the dark capstan: NIGHT's) */
    float sx[6], sy[6], ca[6], sa[6];
    dk_belt_t b[6];
    int s, k;
    (void)ink;
    for (s = 0; s < 6; s++) {
        float a = -0.25f * TAU + (float)s * (TAU / 6.0f) - ring;
        ca[s] = fm_cosf(a); sa[s] = fm_sinf(a);
        sx[s] = C + RING * ca[s]; sy[s] = C + RING * sa[s];
        dk_belt(&b[s], C, ca[s], sa[s], RING, RO, (float)r->dk_r[s]);
    }
    for (s = 0; s < 6; s++) {                           /* the belts: round the spool and its own roller by the capstan, so */
        float rb = b[s].rb, sp = b[s].sp, cp = b[s].cp, qx = b[s].qx, qy = b[s].qy;   /* none cross (petals) */
        uint16_t col = dk_lead(r, s, r->dk_dim && s != r->dk_sel);
        if (!r->dk_r[s]) continue;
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
    for (s = 0; s < 6; s++) {                           /* the rollers, each lit as its reel plays a note; the top one's spoke lit */
        int on = (r->dk_lit >> s) & 1u && !(r->dk_dim && s != r->dk_sel);
        dk_disc(px, y0, h, C + RO * ca[s], C + RO * sa[s], on ? 5.0f : 3.0f, 0.0f, on ? lit : r->dk_r[s] ? hub : inner);   /* (lit: bigger, into its belt) */
        dk_line(px, y0, h, C + 19.0f * ca[s], C + 19.0f * sa[s], C + 24.0f * ca[s], C + 24.0f * sa[s], 3, s == r->dk_sel ? lit : inner);
    }
    if (r->dk_rec) dk_disc(px, y0, h, C, C - 16.0f, 3.0f, 0.0f, dk_tone(r, DT_LAMP));   /* REC: its lamp, under the head's roller */
    rec_strip_box(px, y0, h, 103, 111, 34, 12, inner);      /* the counter */
    rec_strip_box(px, y0, h, 104, 112, 32, 10, dk_tone(r, DT_BOX));
    rec_strip_text(px, y0, h, REC_C - (6 * (int)rec_slen(r->dk_count) - 1) / 2, 114, r->dk_count, dk_tone(r, DT_WORD));
    rec_strip_text(px, y0, h, REC_C - (6 * (int)rec_slen(r->tempo) - 1) / 2, 126, r->tempo, dk_tone(r, DT_TEMPO));
    for (k = 0; k < 6; k++)                             /* a pointer fixed at the top: the reel there is the one chosen */
        rec_strip_box(px, y0, h, REC_C - 6 + k, 3 + k, 13 - 2 * k, 1, tick);
    for (s = 0; s < 6; s++) {                           /* the spools: a hub, three spokes turning as the tape does; the notes */
        float rs = r->dk_r[s] ? (float)r->dk_r[s] : 9.0f, turn = (float)r->dk_turn[s] * (TAU / 65536.0f);
        float in = (0.25f + (float)s / 6.0f) * TAU - ring;   /* the way to the capstan */
        turn *= (float)(int)(b[s].len * 3.0f / (TAU * b[s].rb) + 0.5f) * (1.0f / 3.0f);   /* (to a third of a turn: no jump as a pass begins) */
        int dim = r->dk_dim && s != r->dk_sel;
        dk_disc(px, y0, h, sx[s], sy[s], rs, 0.0f, spool);
        if ((r->dk_frz >> s) & 1u)                      /* FROZEN: a brake against the spool, outside */
            dk_line(px, y0, h, sx[s] + (rs + 8.0f) * ca[s] - 5.0f * sa[s], sy[s] + (rs + 8.0f) * sa[s] + 5.0f * ca[s],
                    sx[s] + (rs + 8.0f) * ca[s] + 5.0f * sa[s], sy[s] + (rs + 8.0f) * sa[s] - 5.0f * ca[s], 4, hub);
        if (!r->dk_r[s]) dk_disc(px, y0, h, sx[s], sy[s], rs + 0.6f, rs - 0.6f, dark);   /* (empty: an outline) */
        for (k = 0; k < 3; k++) {
            float a = in + (float)k * (TAU / 3.0f) - turn;   /* (with its tape) */
            dk_line(px, y0, h, sx[s], sy[s], sx[s] + 0.85f * rs * fm_cosf(a), sy[s] + 0.85f * rs * fm_sinf(a), 2, dim ? dark : hub);
        }
        dk_disc(px, y0, h, sx[s], sy[s], 0.38f * rs, 0.0f, dim ? dark : hub);
        dk_disc(px, y0, h, sx[s], sy[s], 2.0f, 0.0f, bg);
        for (k = 0; k < r->dk_nt[s] && k < 16; k++) {   /* the notes: white bands across the tape, an edge each side (it shows on cream) */
            float u = (float)(uint16_t)(r->dk_turn[s] - ((uint32_t)r->dk_t[s][k] << 8)) * (1.0f / 65536.0f) * b[s].len, x, y, tx, ty;
            dk_at(&b[s], u, &x, &y, &tx, &ty);
            dk_line(px, y0, h, x - 2.0f * tx, y - 2.0f * ty, x + 2.0f * tx, y + 2.0f * ty, 4, edge);
            dk_line(px, y0, h, x - 0.5f * tx, y - 0.5f * ty, x + 0.5f * tx, y + 0.5f * ty, 4, dim ? dark : lit);
        }
    }
}

static void rg_deck(const Record *r, uint16_t *px, int y0, int h, uint16_t bg);      /* rings.c: the MOSAIC look */
static void rg_corners(const Record *r, uint16_t *px, int y0, int h, uint16_t bg);
static void rg_page(const Record *r, uint16_t *px, int y0, int h, uint16_t bg);
static void rg_pulse(const Record *r, uint16_t *px, int y0, int h, uint16_t bg);

static void rec_strip(Record *r, uint16_t *px, int y0, int h, uint16_t ink, uint16_t bg, uint32_t frame)
{
    int s, i;
    (void)frame;
    if (r->pal < DK_RINGS) {
        const int bare = !r->lw_on && !r->help && !r->big;
        if (r->lw_on && !r->help && !r->big && !r->tabs_on) { rg_pulse(r, px, y0, h, bg); return; }
        if (bare && r->knobs_on && r->k_page != 3u) { rg_page(r, px, y0, h, bg); return; }
        if (!r->help && !r->lw_on) rg_deck(r, px, y0, h, bg);   /* (a card covers it) */
        if (bare && !r->tabs_on) { rg_corners(r, px, y0, h, bg); return; }
    } else rec_deck(r, px, y0, h, ink, bg);                    /* the deck; the loop wheel; a card or a setup page's label over them */
    if (r->lw_on && !r->help && !r->big) rec_wheel(r, px, y0, h, ink, bg);
    if (r->help || r->big) {
        float R = (float)r->big + 0.5f;
        if (r->b_inv && !r->help) { dk_disc(px, y0, h, (float)REC_C, (float)REC_C, R, R - 3.0f, ink); dk_disc(px, y0, h, (float)REC_C, (float)REC_C, R - 3.0f, 0.0f, bg); }
        else dk_disc(px, y0, h, (float)REC_C, (float)REC_C, R, 0.0f, ink);
    }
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
            r->k_val[s][9] = 0;
            {   /* longer than seven letters (a USB device's name, A-F 11-16): the small type, whole, never cut */
                int small = rec_slen(r->k_val[s]) > 7u;
                tw = small ? rec_text_w(r->k_val[s], 1) : 12 * (int)rec_slen(r->k_val[s]) - 2;
                tx = right ? 211 - tw : 28;
                if (small) {
                    if (r->k_list[s]) {
                        if (r->k_outline) rec_strip_box(px, y0, h, tx - 3, by + 15, tw + 6, 20, bg);
                        rec_strip_box(px, y0, h, tx - 2, by + 16, tw + 4, 18, ink);
                        rec_strip_box(px, y0, h, tx - 1, by + 17, tw + 2, 16, bg);
                    } else if (r->k_outline) rec_strip_box(px, y0, h, tx - 2, by + 19, tw + 4, 11, bg);
                    rec_strip_text(px, y0, h, tx, by + 21, r->k_val[s], ink);
                    goto dial;
                }
            }
            if (r->k_outline && !r->k_list[s]) rec_strip_halo(px, y0, h, tx, by + 18, r->k_val[s], 2, bg);
            if (r->k_list[s]) {                                     /* a list value: boxed, a clear pixel inside */
                if (r->k_outline) rec_strip_box(px, y0, h, tx - 3, by + 15, tw + 6, 20, bg);
                rec_strip_box(px, y0, h, tx - 2, by + 16, tw + 4, 18, ink);
                rec_strip_box(px, y0, h, tx - 1, by + 17, tw + 2, 16, bg);
            }
            rec_strip_text2(px, y0, h, tx, by + 18, r->k_val[s], ink);
dial:
            {
                /* the dial: a VU meter's (Theo 2026-12-25: Reel's own, not Soft Wax's ensō): a thin scale round from
                 * the lower left over the top to the lower right, ticks at each eighth, its last quarter in the lamp's
                 * red; a red needle from the pivot to the value */
                int dx, dy, f = r->k_f[s] * 250 / 255;
                const uint16_t red = r->pal == 1u ? ink : dk_tone(r, DT_LAMP);   /* (MONO: no red) */
                for (dy = -13; dy <= 13; dy++) {
                    if (yc + dy < y0 || yc + dy >= y0 + h) continue;
                    for (dx = -13; dx <= 13; dx++) {
                        int at = (dy + 13) * 27 + dx + 13, q = rec_dial_r[at], p = rec_dial_s[at], c = 0, d;   /* c: 1 ink, 2 red */
                        if (q > 211) continue;                      /* (13.2 px) */
                        if (p != 255) {
                            int tk = p * 8 % 250;                   /* (how far past an eighth's tick) */
                            if (q >= 184 && q < 200) c = p > 187 ? 2 : 1;                          /* the scale */
                            if (q >= 152 && q < 200 && (tk < 8 || tk > 242)) c = p > 187 ? 2 : 1;   /* its ticks */
                            d = p > f ? p - f : f - p;
                            if (q < 176 && d * q <= 420) c = 2;     /* the needle, a pixel wide at any radius */
                        }
                        if (q < 24) c = 1;                          /* the pivot */
                        if (c || r->k_outline) rec_strip_box(px, y0, h, dc + dx, yc + dy, 1, 1, c == 2 ? red : c ? ink : bg);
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
