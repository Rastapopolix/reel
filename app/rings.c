/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the MOSAIC look (Theo 2026-12-25: more abstract and functional, nearer Tessera's). The deck is six rings under
 * one head, A outside; a knob page is Tessera's: a row of four dials over the tape, a strip a reel running past the head.
 * Each reel in its own ink, the page in the chosen reel's, the value turned in ACCENT (Tessera's MOSAIC, two inks more).
 *
 * Everything sits on Tessera's 120 x 120 grid, a cell 2 x 2 px. What is to come is on the right of the head (a ring of a
 * reel in REVERSE turns the other way). PULSE and STEPS, the cards and the setup pages are record.c's still.
 * Drawn from the tape itself (tape.c), so it needs that and record.c; r->rg_ph is each reel's place, one for both strips. */

#define RG_N 120
#define RG_CX 60
#define RG_CY 61
#define RG_HX 42                                        /* the pages' head */
#define RG_TOP 52                                       /* .. and their tape: rows 52 .. 107 */
enum { RG_NONE, RG_LINE, RG_DIM, RG_SPLICE, RG_NOTE, RG_LIVE, RG_OLD, RG_OLDER };   /* (LAYERS: a note a third, two thirds gone) */

static uint16_t rg_ink(const Record *r, int s, int dim)   /* reel s's ink (6: ACCENT); dim: five sixths of it (Tessera's DIM) */
{
    const int mono = r->pal == 1u;                      /* (MONO: the chosen reel in ACCENT, the others grey) */
    uint32_t c = s >= 6 || (mono && s == r->dk_sel) ? (r->day ? 0x222222u : 0xF0F0F0u) : DK_PAL[r->pal % DK_PALS].lead[r->day & 1u][s], g = DK_TONE[r->day & 1u][DT_GROUND], o = 0;
    int k;
    if (!dim) return dk_rgb(c, 0);
    for (k = 0; k < 24; k += 8) o |= (((c >> k & 255u) * 5u + (g >> k & 255u)) / 6u) << k;
    return dk_rgb(o, 0);
}
static void rg_cell(uint16_t *px, int y0, int h, int x, int y, uint16_t c)
{
    uint16_t *p;
    y = 2 * y - y0;
    if (x < 0 || x >= RG_N || y < 0 || y >= h) return;    /* (the strips begin on an even row) */
    p = px + y * 240 + 2 * x;
    p[0] = p[1] = p[240] = p[241] = c;
}
static void rg_box(uint16_t *px, int y0, int h, int x, int y, int w, int hh, uint16_t c) { rec_strip_box(px, y0, h, 2 * x, 2 * y, 2 * w, 2 * hh, c); }
static void rg_text(uint16_t *px, int y0, int h, int x, int y, const char *s, uint16_t c) { rec_strip_text2(px, y0, h, 2 * x, 2 * y, s, c); }
static void rg_tag(uint16_t *px, int y0, int h, int x, int y, const char *s, uint16_t c, uint16_t bg)   /* inverted, a cell round it */
{
    rg_box(px, y0, h, x - 1, y - 1, 6 * (int)rec_slen(s) + 1, 9, c);
    rg_text(px, y0, h, x, y, s, bg);
}
/* a value short enough for its place, in the one face there is (Theo 2026-12-25: nothing squeezed; Tessera abbreviates):
 * four letters, five where nothing beside it is as long. 1: a word was cut (the foot has it whole while its knob turns) */
static int rg_short(const char *v, char *o)
{
    static const char *const W[][2] = {
        {"NORMAL", "NORM"}, {"DOUBLE", "DBL"}, {"AS SET", "SET"}, {"FORWARD", "FWD"}, {"REVERSE", "REV"}, {"FILTER", "FILT"}, {"ORGAN", "ORGN"},
        {"FROZEN", "FRZN"}, {"IN STEP", "STEP"}, {"RANDOM", "RAND"}, {"PLAYED", "PLYD"}, {"UP DOWN", "U+D"}, {"REPLY", "RPLY"}, {"DRUMS", "DRUM"}, {"AMBIENT", "AMBI"}, {"DOWNTEMPO", "DOWN"}, {"HALFTIME", "HALF"}, {"MINIMAL", "MINI"}, {"GAMELAN", "GAML"}, {"MOTORIK", "MOTR"},
        {"THUMP", "THMP"}, {"PUNCH", "PNCH"}, {"DRIVEN", "DRVN"}, {"BLOCK", "BLCK"}, {"CLAVE", "CLAV"}, {"STICK", "STCK"}, {"SNARE", "SNAR"}, {"SHAKER", "SHKR"}, {"CHORDS", "CHRD"}, {"NOTES", "NOTE"}, {"SCALE", "SCL"},
        {"MINOR", "MIN"}, {"DORIAN", "DOR"}, {"PHRYG", "PHRY"}, {"MAJOR", "MAJ"}, {"MIXOLYD", "MIXO"}, {"LYDIAN", "LYD"},
        {"HARMMIN", "HMIN"}, {"PENTMIN", "PMIN"}, {"PENTMAJ", "PMAJ"}, {"QUARTAL", "QUAR"}, {"CLOSE", "CLOS"}, {"DROP 2", "DRP2"},
        {"LEVEL", "LEVL"}, {"PITCH", "PTCH"}, {"CLOCK", "CLK"}, {"START", "STRT"}, {"ROUND", "RND"}, {"REELS", "ALL"}, {"PLUCK", "PLCK"},
        {"FREEZE", "FRZE"}, {"ERASE", "ERAS"}, {"BEATS", "BEAT"}, {"CLEAR", "CLR"}, {"SURE?", "SURE"}, {"REPLACE?", "RPL?"}, {"TURN >", "TURN"}, {"EMPTY", "NONE"}};
    static const char *const R[][2] = {{"PITCH ", "PT "}, {"GATE ", "GT "}, {"TRIG ", "TR "}, {"ROUND ", "RN "}, {"REEL ", ""}};   /* (and the reel's letter) */
    uint32_t i, n = 0, k, d = 0, dot = 0;
    if (v[0] == 'K' && v[1] == 'E' && v[2] == 'Y' && v[3]) { str_cpy(o, v + 3, 6); return 1; }   /* (KICK TUNE: KEY+5: +5) */
    if (v[0] && v[1] == ' ' && v[2] == 'L' && v[3] == 'O') { o[0] = v[0]; o[1] = 0; return 1; }   /* (PRESET: "1 LOADED": the list below says LOADED) */
    for (i = 0; i < sizeof W / sizeof W[0]; i++) { for (k = 0; v[k] && v[k] == W[i][0][k]; k++) {} if (!v[k] && !W[i][0][k]) { str_cpy(o, W[i][1], 6); return 1; } }
    for (i = 0; i < sizeof R / sizeof R[0]; i++) {
        for (k = 0; R[i][0][k] && v[k] == R[i][0][k]; k++) {}
        if (!R[i][0][k] && v[k] && !v[k + 1u]) { str_cpy(o, R[i][1], 6); n = str_len(o); o[n] = v[k]; o[n + 1u] = 0; return 1; }
    }
    if (v[0] == 'A' && v[1] == '-' && v[2] == 'F' && v[3] == ' ') v += 4;   /* (REELS OUT: the channels) */
    if (v[0] == 'C' && v[1] == 'C' && v[2] == ' ') v += 3;
    for (i = 0; v[i] && n < 11u; i++) if (v[i] != ' ') o[n++] = v[i];   /* (a unit close to its number: 7BARS) */
    o[n] = 0;
    for (k = 0; k < n && ((o[k] >= '0' && o[k] <= '9') || o[k] == '.'); k++) { if (o[k] == '.') dot = k + 1u; d++; }
    if (!d) { if (n > 5u) o[4] = 0; return n > 5u; }    /* (a word with no short form: mosaic_test.c looks for one) */
    if (n > 3u && o[k] == 'B' && o[k + 1u] == 'P') o[k] = 0;                                        /* 120BPM: 120 */
    else if (o[k] == 'H' && o[k + 1u] == 'I') o[k + 3u] = 0;                                 /* 32HITS: 32HIT */
    else if (o[k] == 'N' && o[k + 1u] == 'O') o[k] = 0;                                             /* 2NOTES: 2 */
    else if (o[k] == 'B' && o[k + 1u] == 'A') o[k + 3u] = 0;                                 /* 16BARS: 16BAR */
    else if (o[k] == 'O' && o[k + 1u] == 'C') o[k + 3u] = 0;                                        /* 2OCTS: 2OCT */
    else if (o[k] == 'M' && o[k + 1u] == 'S' && k == 3u) { uint32_t c = ((uint32_t)(o[0] - '0') * 100u + (uint32_t)(o[1] - '0') * 10u + (uint32_t)(o[2] - '0') + 5u) / 10u;   /* 609MS: .61S */
        if (c > 99u) c = 99u;
        o[0] = '.'; o[1] = (char)('0' + c / 10u); o[2] = (char)('0' + c % 10u); o[3] = 'S'; o[4] = 0; }
    else if (o[k] == 'H' && o[k + 1u] == 'Z' && k == 4u) { o[3] = 'K'; o[2] = o[1]; o[1] = '.'; o[4] = 0; }   /* 1600HZ: 1.6K */
    else if (n > 4u && dot && o[0] == '0') { for (i = 0; o[i]; i++) o[i] = o[i + 1u]; }             /* 0.20%: .20% */
    else if (n > 4u && dot == 3u) {                     /* 12.8S: 13S */
        uint32_t c = (uint32_t)(o[0] - '0') * 10u + (uint32_t)(o[1] - '0') + (o[3] >= '5');
        o[0] = (char)('0' + c / 10u % 10u); o[1] = (char)('0' + c % 10u); o[2] = o[4]; o[3] = 0;
    } else if (n > 4u && dot == 2u) { for (i = 3; o[i]; i++) o[i] = o[i + 1u]; }                     /* 1.00%: 1.0% */
    return 0;
}
/* the head: a line in the chosen reel's ink, dark where a sounding note is under it; three cells wide in REC */
static void rg_head(const Record *r, uint16_t *px, int y0, int h, int x, int y, int n, uint16_t c, uint16_t bg)
{
    int w = r->dk_rec ? 1 : 0, i, j;
    for (j = y; j < y + n; j++) {
        int yy = 2 * j - y0;
        if (yy < 0 || yy >= h) continue;
        for (i = -w; i <= w; i++) rg_cell(px, y0, h, x + i, j, px[yy * 240 + 2 * (x + i)] == bg ? c : bg);
    }
    rg_box(px, y0, h, x - 2 - w, y, 5 + 2 * w, 1, c);
    rg_box(px, y0, h, x - 1 - w, y + 1, 3 + 2 * w, 1, c);
}

/* reel s's note k as it sounds: from .. to in ticks. (Stopped: as written, where HEAD and PITCH find it) */
static void rg_note(const Record *r, uint32_t s, uint32_t k, float *at, float *len)
{
    const RlReel *e = &rl_reel[s];
    const RlNote *n = &rl_note[rl_first(s) + k];
    int rev = (e->flags & RLF_REV) && r->rg_run;
    float tail = rev ? rl_tail[s] : 0.0f;
    *at = rev ? rl_rev_at(e, n, (float)e->len, tail) : (float)(r->rg_run ? rl_q_at(e, n->at) : n->at);
    *len = (float)n->len + tail;
    if (*len > (float)e->len) *len = (float)e->len;
}

/* the cell a note draws: LAYERS thins it as it fades; where two meet, the newer */
static uint8_t rg_lay(const RlReel *e, uint32_t n) { const uint32_t a = rl_layers(e) ? rl_note[n].age : 0u; return a < RL_SPENT / 3u ? RG_NOTE : a < RL_SPENT * 2u / 3u ? RG_OLD : RG_OLDER; }
static void rg_put(uint8_t *q, uint8_t v) { if (*q != RG_LIVE && !(v > RG_NOTE && (*q == RG_NOTE || (*q == RG_OLD && v == RG_OLDER)))) *q = v; }

/* DRUMS: a 16th's hits as the map has them now (no FILL), the bar's worked out once a drawing */
static uint8_t rg_gr[16];
static void rg_groove(void) { GrSet s; uint32_t i; gr_now(&s); for (i = 0; i < 16u; i++) rg_gr[i] = (uint8_t)gr_hits(&s, i); }
static uint32_t rg_hits(uint32_t st) { return rg_gr[st & 15u] & 15u; }

static void rg_dial(uint16_t *px, int y0, int h, int cx, int cy, int f, uint16_t c)   /* Tessera's: f 0 .. 250 */
{
    const float a = ((float)f * (1.0f / 250.0f) - 0.5f) * 4.712389f, sa = fm_sinf(a), ca = fm_cosf(a);
    int x, y;
    for (y = -7; y <= 7; y++) for (x = -7; x <= 7; x++) { int q = 4 * (x * x + y * y); if (q > 169 && q < 225) rg_cell(px, y0, h, cx + x, cy + y, c); }
    for (y = 0; y <= 7; y++) { const float q = y == 7 ? 6.6f : (float)y; rg_cell(px, y0, h, (int)((float)cx + 0.5f + q * sa), (int)((float)cy + 0.5f - q * ca), c); }   /* (to the ring, at every angle) */
}

/* the row of four, as Tessera's: an amount a dial with its value under it; a choice (k_list) its word in a box, no dial.
 * The one turning in ACCENT: its value inverted (a box filled), never its name */
static void rg_knobs(const Record *r, uint16_t *px, int y0, int h, uint16_t c, uint16_t d, uint16_t acc, uint16_t bg)
{
    char v[4][12];
    int x[4], w[4], tw[4], k, p, n;
    for (k = 0; k < 4; k++) {
        v[k][0] = 0; (void)rg_short(r->k_val[k], v[k]);
        tw[k] = v[k][0] ? 6 * (int)rec_slen(v[k]) - 1 : 0;
        w[k] = r->k_list[k] && v[k][0] ? (tw[k] + 4 < 27 ? 27 : tw[k] + 4) : tw[k];
        x[k] = 15 + 30 * k - w[k] / 2;
        if (x[k] < 0) x[k] = 0;
        if (x[k] + w[k] > RG_N) x[k] = RG_N - w[k];
    }
    for (p = 0; p < 3; p++) for (k = 0; k < 3; k++) {   /* a clear cell between two: a box narrows toward its word, else one moves a cell */
        if (!v[k][0] || !v[k + 1][0]) continue;
        while ((n = x[k + 1] - x[k] - w[k]) < 2) {
            if (r->k_list[k] && w[k] - tw[k] >= 6) { x[k]++; w[k] -= 2; }
            else if (r->k_list[k + 1] && w[k + 1] - tw[k + 1] >= 6) { x[k + 1]++; w[k + 1] -= 2; }
            else if (n < 1 && x[k] > 0 && (!k || x[k] - x[k - 1] - w[k - 1] > 1)) x[k]--;
            else if (n < 1 && x[k + 1] + w[k + 1] < RG_N) x[k + 1]++;
            else break;
        }
    }
    for (k = 0; k < 4; k++) {
        const int cx = 15 + 30 * k, on = r->k_mark == k + 1, tx = cx - 3 * (int)rec_slen(r->k_label[k]) + 1;
        const uint16_t kc = on ? acc : c;
        if (!r->k_label[k][0] && !r->k_val[k][0]) continue;   /* (an empty place) */
        rg_text(px, y0, h, tx, 12, r->k_label[k], on ? acc : d);
        if (r->k_list[k] && v[k][0]) {
            rg_box(px, y0, h, x[k], 21, w[k], 15, kc);
            if (!on) rg_box(px, y0, h, x[k] + 1, 22, w[k] - 2, 13, bg);
            rg_text(px, y0, h, x[k] + (w[k] - tw[k]) / 2, 25, v[k], on ? bg : c);
            continue;
        }
        rg_dial(px, y0, h, cx, 28, r->k_f[k], kc);
        if (on) rg_tag(px, y0, h, x[k], 39, v[k], acc, bg); else rg_text(px, y0, h, x[k], 39, v[k], c);
    }
}

/* ---- the deck ---- */
/* where each cell of an eighth of the rings is, worked out once (3.3 KB): its angle off the axis (bits 0-7: 256 a quarter
 * turn), its ring (8-10), how far it is from the ring's line (11-13: 0 on it, 1 under a cell, 2 one and a half, 3 2.6; 4 off) */
static uint16_t rg_at[1653] REC_POOL;
static void rg_init(void)
{
    int lo, hi;
    for (hi = 0; hi <= 56; hi++) for (lo = 0; lo <= hi; lo++) {
        float d = fm_sqrtf((float)(hi * hi + lo * lo)), t;
        int s = d < 21.0f || d >= 57.0f ? 0 : 5 - (int)((d - 21.0f) * (1.0f / 6.0f));
        t = d - (float)(54 - 6 * s); if (t < 0.0f) t = -t;
        rg_at[hi * (hi + 1) / 2 + lo] = (uint16_t)((hi ? (int)(rec_atan((float)lo / (float)hi) * (256.0f / 1.5707963f) + 0.5f) : 0) | s << 8 |
            (t < 0.5f ? 0 : t < 1.0f ? 1 : t < 1.5f ? 2 : t < 2.6f ? 3 : 4) << 11);
    }
}
static void rg_deck(const Record *r, uint16_t *px, int y0, int h, uint16_t bg)
{
    static uint8_t map[6][344] REC_POOL;                /* round each ring, a byte a cell of its tape: what is there */
    static const uint16_t LEN[6] = {339, 302, 264, 226, 188, 151};
    static uint16_t ink[6], dim[6];
    static int16_t at[6];
    static uint8_t wide[6], have;                       /* how far from each ring's line anything of it is (rg_at's steps) */
    int s, x, y, i, sel = r->dk_sel;
    if (!have) { have = 1; rg_init(); }
    if (y0 == 0) rg_groove();
    for (s = 0; s < 6 && y0 == 0; s++) {                /* (the top strip is drawn first: the lower one has what it found) */
        const RlReel *e = &rl_reel[s];
        const int n = LEN[s];
        uint8_t *m = map[s];
        uint32_t k;
        ink[s] = rg_ink(r, s, 0); dim[s] = rg_ink(r, s, 1); at[s] = 0;
        wide[s] = !e->len ? 0 : s == sel || sel > 5 || (r->dk_met >> s & 1u) ? 2 : 1;
        if (!e->len) {                                  /* empty: twelve faint dots; an open loop: the tape so far, back from the head */
            for (i = 0; i < n; i++) m[i] = RG_NONE;
            for (i = 0; i < 12; i++) m[(2 * i * n + 12) / 24 % n] = RG_DIM;
            if (r->rg_open && r->dk_rec == s + 1) {
                int w = (int)((uint32_t)r->rg_open * (uint32_t)n / (32u * RL_TPB));
                for (i = 0; i < n && i <= w; i++) m[(n - i) % n] = RG_LINE;
            }
            continue;
        }
        at[s] = (int16_t)((uint32_t)r->rg_ph[s] * (uint32_t)n / e->len % (uint32_t)n);
        for (i = 0; i < n; i++) m[i] = s == sel || (e->n <= 8u && e->sound != RS_DRUMS && i % 3 == 0) ? RG_LINE : RG_NONE;   /* (the others dotted; full ones, their notes alone) */
        m[0] = RG_SPLICE;
        if (e->sound == RS_DRUMS) {                     /* a groove: its hits, the kick the longest */
            const int st = (int)e->len / 6;
            for (i = 0; i < st; i++) {
                const uint32_t ht = rg_hits((uint32_t)i);
                const int i0 = i * n / st, w = ht & 1u ? 4 : ht & 2u ? 3 : 1;
                int j, hd = at[s] - i0;
                if (hd < 0) hd += n;
                for (j = 0; ht && j < w; j++) m[(i0 + j) % n] = r->rg_run && (ht & 3u) && hd < w ? RG_LIVE : ht & 3u ? RG_NOTE : RG_LINE;
                if (r->rg_run && (ht & 3u) && hd < w && !(r->dk_dim && s != sel)) wide[s] = 3;
            }
        } else for (k = 0; k < e->n && rl_first(s) + k < RL_NOTES; k++) {
            float a, l;
            int i0, w, hd;
            rg_note(r, (uint32_t)s, k, &a, &l);
            i0 = (int)(a * (float)n / (float)e->len); w = (int)(l * (float)n / (float)e->len) - 1;   /* (a cell short: two notes in a row stay two) */
            if (w < 1) w = 1;
            hd = at[s] - i0; if (hd < 0) hd += n;
            if (r->rg_run && hd < w && !(r->dk_dim && s != sel)) wide[s] = 3;
            for (i = 0; i < w; i++) { uint8_t *q = &m[(i0 + i) % n]; if (r->rg_run && hd < w) *q = RG_LIVE; else rg_put(q, rg_lay(e, rl_first((uint32_t)s) + k)); }
        }
        if (e->age) for (i = 0; i < n; i++)             /* worn: the tape's oxide gone in places, which travel with it */
            if (m[i] != RG_LIVE && (rec_hash((uint32_t)i / 3u, (uint32_t)s) >> 24) * 3u < (uint32_t)r->dk_age[s] * 2u) m[i] = RG_NONE;
    }
    for (y = y0 / 2; y < (y0 + h) / 2; y++) {
        const int dy = y - RG_CY, ay = dy < 0 ? -dy : dy;
        if (ay > 56) continue;
        for (x = RG_CX - 56; x <= RG_CX + 56; x++) {
            const int dx = x - RG_CX, ax = dx < 0 ? -dx : dx, hi = ax > ay ? ax : ay, lo = ax > ay ? ay : ax;
            const uint32_t w = rg_at[hi * (hi + 1) / 2 + lo];
            const int t = (int)(w >> 11), clamp = ax <= 1 && dy > 0 && t < 4;
            int a = (int)(w & 255u), v, on = 0;
            s = (int)(w >> 8 & 7u);
            if (t > wide[s] && !(clamp && r->dk_frz)) continue;
            if (ax > ay) a = 256 - a;                   /* clockwise from the head, 1024 a turn */
            if (dy > 0) a = 512 - a;
            if (dx < 0) a = (1024 - a) & 1023;
            i = (a * LEN[s] + 512) >> 10;
            if (i >= LEN[s]) i -= LEN[s];
            if ((rl_reel[s].flags & RLF_REV) && r->rg_run && i) i = LEN[s] - i;   /* (REVERSE: this ring turns the other way) */
            i += at[s]; if (i >= LEN[s]) i -= LEN[s];
            v = map[s][i];
            if (r->dk_dim && s != sel && v >= RG_NOTE) v = RG_LINE;   /* (choosing: the other reels thin) */
            if (v == RG_LIVE) on = t < (r->pal == 1u && s != sel ? 3 : 4);              /* (sounding: thickest, MONO's others a gap thinner; the chosen reel's notes thicker than the others') */
            else if (v == RG_NOTE || v == RG_SPLICE) on = t <= (s == sel || sel > 5 ? 2 : 1);
            else if (v == RG_OLD) on = s == sel || sel > 5 ? t <= 1 : t <= (i & 1);   /* (fading: thinner, then broken) */
            else if (v == RG_OLDER) on = t <= (s == sel || sel > 5 ? i & 1 : 0);
            else if (v != RG_NONE) on = t == 0;
            if (!on && t <= 2 && (r->dk_met >> s & 1u) && rl_reel[s].len) on = 1;   /* (just met: the whole ring) */
            if (!on && clamp && (r->dk_frz >> s & 1u) && rl_reel[s].len) on = 1;   /* FROZEN: a clamp at the foot */
            if (on) rg_cell(px, y0, h, x, y, v == RG_DIM ? dim[s] : ink[s]);
        }
    }
    if (sel > 5) return;                                /* (under a card or the wheel: the rings alone) */
    rg_head(r, px, y0, h, RG_CX, 2, 40, ink[sel], bg);
    rg_box(px, y0, h, 2, RG_CY - 5, 38, 11, bg);        /* the letters, each on its ring; the chosen one inverted, a frozen one barred */
    for (s = 0; s < 6; s++) {
        char c[2] = {(char)('A' + s), 0};
        x = RG_CX - 56 + 6 * s;
        if (s != sel) rg_text(px, y0, h, x, RG_CY - 3, c, rl_reel[s].len ? ink[s] : dim[s]);
        if ((r->dk_frz >> s) & 1u) { rg_box(px, y0, h, x, RG_CY - 5, 5, 1, ink[s]); rg_box(px, y0, h, x, RG_CY + 5, 5, 1, ink[s]); }
    }
    {
        char c[2] = {(char)('A' + sel), 0};
        rg_tag(px, y0, h, RG_CX - 56 + 6 * sel, RG_CY - 3, c, ink[sel], bg);
    }
    if (r->dk_rec) dk_disc(px, y0, h, 121.0f, 123.0f, 35.0f, 0.0f, ink[sel]);   /* REC: the middle filled */
    {   /* the middle: the chosen reel large, its sound under it (REC: the same on the disc) */
        const uint8_t *g = MO_FONT['A' + sel - 32];
        const char *t = r->dk_rec ? "REC" : r->corner2[0] ? r->corner[0] : r->corner[1];   /* (the load, while it is high) */
        const uint16_t q = r->dk_rec ? bg : ink[sel];
        for (y = 0; y < 7; y++) for (x = 0; x < 5; x++)
            if (g[y] & (16u >> x)) rg_box(px, y0, h, RG_CX - 5 + 2 * x, (r->dk_rec ? 49 : 44) + 2 * y, 2, 2, q);
        rg_text(px, y0, h, RG_CX + 1 - 3 * (int)rec_slen(t), r->dk_rec ? 66 : 61, t, q);
    }
}
/* the deck's corners (Theo 2026-12-25: as Soft Wax's, with Tessera's dials): the page's four knobs, a dial and its name,
 * always. On DECK and MIX (every reel at once) a turn is seen here, the rings still there: its value beside it, inverted.
 * Any other page's knob opens the page. What the corners used to say is in the middle: the sound or a word, the bars played */
static void rg_corners(const Record *r, uint16_t *px, int y0, int h, uint16_t bg)
{
    const uint16_t c = rg_ink(r, r->dk_sel, 0), acc = rg_ink(r, 6, 0);
    const char *w = r->corner[3];
    const int now = sw_word(fm1_ms), word = w[0] && !(w[0] == 'P' && w[1] == 'L') && (now || !r->dk_rec), n = (int)rec_slen(w);
    int k;
    if (r->map_on || r->knobs_on) for (k = 0; k < 4; k++) {
        const int right = k & 1, low = k > 1, on = r->knobs_on && r->k_mark == k + 1, cx = right ? 112 : 7, cy = low ? 104 : 17;
        const int tx = right ? 121 - 6 * (int)rec_slen(r->k_label[k]) : 0, ty = low ? 113 : 1;
        if (!r->k_label[k][0]) continue;
        if (on) {
            char t[12];
            int vw, vx;
            (void)rg_short(r->k_val[k], t);
            vw = 6 * (int)rec_slen(t); vx = right ? cx - 9 - vw : cx + 11;
            rg_box(px, y0, h, vx - 2, cy - 5, vw + 3, 11, bg);
            rg_tag(px, y0, h, vx, cy - 3, t, acc, bg);
        }
        rg_text(px, y0, h, tx, ty, r->k_label[k], on ? acc : c);
        rg_dial(px, y0, h, cx, cy, r->k_f[k], on ? acc : c);
    }
    if (word) {                                         /* what just happened, or MUTED: over the sound */
        rg_box(px, y0, h, RG_CX - 3 * n - 2, 59, 6 * n + 5, 11, bg);
        rg_tag(px, y0, h, RG_CX + 1 - 3 * n, 61, w, c, bg);
    }
    if (now && r->corner_br2[0]) {                      /* .. and its second line (a palette, PAGE TIME) */
        const int m = (int)rec_slen(r->corner_br2);
        rg_box(px, y0, h, RG_CX - 3 * m - 1, 70, 6 * m + 3, 10, bg);
        rg_text(px, y0, h, RG_CX + 1 - 3 * m, 71, r->corner_br2, c);
    } else if (!r->dk_rec) {                            /* the bars played, inverted while a MIDI clock is followed; stopped: the tempo */
        const char *t = r->rg_run ? r->dk_count : r->tempo;
        const int x = RG_CX + 1 - 3 * (int)rec_slen(t);
        if (sw_sync) rg_tag(px, y0, h, x, 71, t, c, bg); else rg_text(px, y0, h, x, 71, t, rg_ink(r, r->dk_sel, 1));
    }
}

#if RL_STRIPS
/* ---- the deck as strips (RL_STRIPS: Andamento's two 128 x 64 screens, Theo's design A 2026-12-29; off on the FM-1) ----
 * A knob page's frame (the page, the reel and its sound; the four dials; the button's pages at the foot) round six
 * strips, one a reel, each its WHOLE loop across the tape (RS_X .. RG_N), so a longer loop runs past the head slower, as
 * its ring turns slower. Under the head what sounds; to the right what is to come (REVERSE: from the left). The chosen
 * reel's notes thicker, its tape a line; the others dotted, what has played dithered; worn tape has gaps that travel with
 * it; a frozen reel's letter boxed, a clamp at the strip's end. The counter (or the tempo, stopped) in the middle of the top */
#define RS_X 9                                          /* the tape, from here to the right edge */
#define RS_N (RG_N - RS_X)                              /* cells a loop */
static void rg_foot(const Record *r, uint16_t *px, int y0, int h, int sel, uint16_t bg);
static void rg_sdeck(const Record *r, uint16_t *px, int y0, int h, uint16_t bg)
{
    static uint8_t map[6][RS_N];
    static int16_t at[6];
    const int sel = r->dk_sel > 5 ? 0 : r->dk_sel;
    const uint16_t c = rg_ink(r, sel, 0), d = rg_ink(r, sel, 1), acc = rg_ink(r, 6, 0);
    int s, x, i, k;
    if (y0 == 0) rg_groove();
    for (s = 0; s < 6 && y0 == 0; s++) {                /* (worked out with the top strip: the lower one has it) */
        const RlReel *e = &rl_reel[s];
        uint8_t *m = map[s];
        uint32_t q;
        at[s] = 0;
        for (i = 0; i < RS_N; i++) m[i] = RG_NONE;
        if (!e->len) {                                  /* empty: faint dots; an open loop: the tape so far, back from the head */
            for (i = 4; i < RS_N; i += 8) m[i] = RG_DIM;
            if (r->rg_open && r->dk_rec == s + 1) {
                int w = (int)((uint32_t)r->rg_open * (uint32_t)RS_N / (32u * RL_TPB));
                for (i = 0; i < RS_N && i <= w; i++) m[(RS_N - i) % RS_N] = RG_LINE;
            }
            continue;
        }
        at[s] = (int16_t)((uint32_t)r->rg_ph[s] * (uint32_t)RS_N / e->len % (uint32_t)RS_N);
        for (i = 0; i < RS_N; i++) m[i] = s == sel || i % 3 == 0 ? RG_LINE : RG_NONE;
        m[0] = RG_SPLICE;
        if (e->sound == RS_DRUMS) {                     /* a groove: its hits, the kick the longest */
            const int st = (int)e->len / 6;
            for (i = 0; i < st; i++) {
                const uint32_t ht = rg_hits((uint32_t)i);
                const int i0 = i * RS_N / st, w = ht & 1u ? 2 : 1;
                int j, hd = at[s] - i0;
                if (hd < 0) hd += RS_N;
                for (j = 0; ht && j < w; j++) m[(i0 + j) % RS_N] = r->rg_run && (ht & 3u) && hd < w ? RG_LIVE : ht & 3u ? RG_NOTE : RG_LINE;
            }
        } else for (q = 0; q < e->n && rl_first(s) + q < RL_NOTES; q++) {
            float a, l;
            int i0, w, hd;
            rg_note(r, (uint32_t)s, q, &a, &l);
            i0 = (int)(a * (float)RS_N / (float)e->len); w = (int)(l * (float)RS_N / (float)e->len) - 1;   /* (a cell short: two notes in a row stay two) */
            if (w < 1) w = 1;
            hd = at[s] - i0; if (hd < 0) hd += RS_N;
            for (i = 0; i < w; i++) { uint8_t *p = &m[(i0 + i) % RS_N]; if (r->rg_run && hd < w) *p = RG_LIVE; else rg_put(p, rg_lay(e, rl_first((uint32_t)s) + q)); }
        }
        if (e->age) for (i = 0; i < RS_N; i++)          /* worn: the oxide gone in places */
            if (m[i] != RG_LIVE && (rec_hash((uint32_t)i, (uint32_t)s) >> 24) * 3u < (uint32_t)r->dk_age[s] * 2u) m[i] = RG_NONE;
    }
    if (y0 < 104) {                                     /* the top: the page, the bars played (a word over them), the reel and its sound */
        char rl[2] = {(char)('A' + sel), 0};
        const char *w = r->corner[3];
        const int word = w[0] && !(w[0] == 'P' && w[1] == 'L') && !(w[0] == 'R' && w[1] == 'E' && w[2] == 'C');
        const char *t = word ? w : r->rg_run ? r->dk_count : r->tempo;
        const int sw = r->dk_rec ? 18 : 6 * (int)rec_slen(r->corner[1]), tx = 60 - 3 * (int)rec_slen(t);
        rg_text(px, y0, h, 1, 1, r->knobs_on && !r->k_name ? r->k_tabs[r->k_tab_on] : r->corner[0], c);
        if (word || sw_sync) rg_tag(px, y0, h, tx, 1, t, c, bg); else rg_text(px, y0, h, tx, 1, t, d);
        if (r->dk_rec) { rg_text(px, y0, h, 92, 1, rl, c); rg_tag(px, y0, h, 102, 1, "REC", c, bg); }
        else { rg_tag(px, y0, h, 112 - sw, 1, rl, c, bg); rg_text(px, y0, h, 120 - sw, 1, r->corner[1], c); }
        rg_box(px, y0, h, 0, 9, RG_N, 1, c);
        if (r->knobs_on || r->map_on) rg_knobs(r, px, y0, h, c, d, acc, bg);
        for (x = 0; x < RG_N; x += 2) rg_cell(px, y0, h, x, 50, d);
    }
    if (y0 + h > 104) for (s = 0; s < 6; s++) {         /* the strips, rows 52 .. 107: nine rows each */
        const RlReel *e = &rl_reel[s];
        const int y = RG_TOP + 9 * s + 4, hi = s == sel, half = hi ? 2 : 1, rev = (e->flags & RLF_REV) && r->rg_run, frz = (r->dk_frz >> s) & 1u;
        const uint16_t ic = rg_ink(r, s, 0), id = rg_ink(r, s, 1);
        char rl[2] = {(char)('A' + s), 0};
        if (hi) rg_tag(px, y0, h, 1, y - 3, rl, ic, bg); else rg_text(px, y0, h, 1, y - 3, rl, e->len ? ic : id);
        if (frz) {                                      /* FROZEN: its letter boxed, a clamp at the end */
            rg_box(px, y0, h, 0, y - 5, 8, 1, ic); rg_box(px, y0, h, 0, y + 5, 8, 1, ic); rg_box(px, y0, h, 7, y - 5, 1, 11, ic);
            rg_box(px, y0, h, RG_N - 2, y - 3, 2, 7, ic);
        }
        for (x = RS_X; x < RG_N - (frz ? 3 : 0); x++) {
            int v;
            i = rev ? at[s] - (x - RG_HX) : at[s] + x - RG_HX;
            i %= RS_N; if (i < 0) i += RS_N;
            v = map[s][i];
            if (r->dk_dim && !hi && v >= RG_NOTE) v = RG_LINE;   /* (choosing: the others thin) */
            if (i == 0 && e->len) for (k = -half - 1; k <= half + 1; k++) rg_cell(px, y0, h, x, y + k, ic);   /* the splice */
            if (v == RG_LIVE) for (k = -half - 1; k <= half + 1; k++) rg_cell(px, y0, h, x, y + k, ic);
            else if (v == RG_OLDER) { for (k = 0; k <= (x & 1); k++) rg_cell(px, y0, h, x, y + k, ic); }
            else if (v == RG_OLD) { for (k = 0; k <= half; k++) rg_cell(px, y0, h, x, y + k, ic); }
            else if (v == RG_NOTE) {
                const int past = r->rg_run && (rev ? x > RG_HX : x < RG_HX);
                for (k = -half; k <= half; k++) if (hi || !past || ((x + k) & 1)) rg_cell(px, y0, h, x, y + k, past && !hi ? id : ic);
            } else if (v == RG_LINE) rg_cell(px, y0, h, x, y, hi ? id : ic);
            else if (v == RG_DIM) rg_cell(px, y0, h, x, y, id);
        }
    }
    rg_head(r, px, y0, h, RG_HX, RG_TOP, 56, c, bg);
    rg_foot(r, px, y0, h, sel, bg);
}
#endif

/* ---- the pages ---- */
typedef struct { float at[16], len[16]; int n; } rg_row_t;
static void rg_row(const Record *r, uint32_t s, rg_row_t *w)
{
    uint32_t k;
    w->n = 0;
    if (rl_reel[s].sound == RS_DRUMS) return;           /* (rg_tape draws its hits) */
    for (k = 0, w->n = 0; k < rl_reel[s].n && k < 16u && rl_first(s) + k < RL_NOTES; k++, w->n++) rg_note(r, s, k, &w->at[k], &w->len[k]);
}
static int rg_hit(const rg_row_t *w, float u, float st, float len)   /* the note in the cell from u, st ticks wide; -1: none */
{
    int k;
    for (k = 0; k < w->n; k++) {
        float d = u - w->at[k];
        if (d < -st) d += len;                          /* (round the splice) */
        if (d > -st && d < w->len[k]) return k;
    }
    return -1;
}
/* one strip: reel s along row y, kc cells a beat of its own time (its SPEED counted: what meets under the head sounds
 * together). big: 2 the chosen reel's (its notes five cells high, at their pitch), 1 of six, 0 a thin one */
static void rg_tape(const Record *r, uint16_t *px, int y0, int h, uint32_t s, int y, int kc, int big, uint16_t c, uint16_t d)
{
    const RlReel *e = &rl_reel[s];
    const float len = (float)e->len, st = rl_rate(e) * (float)RL_TPB / (float)kc;
    const int half = big, chosen = s == r->dk_sel;
    rg_row_t w;
    int x, k, live = -1, k0, lo = 127, hi = 0;
    if (!e->len) { for (x = 13; x < RG_N; x += 8) rg_cell(px, y0, h, x, y, d); return; }
    rg_row(r, s, &w);
    for (k = 0; k < w.n; k++) { int p = rl_note[rl_first(s) + (uint32_t)k].note; if (p < lo) lo = p; if (p > hi) hi = p; }
    while (hi - lo < 12) { hi++; if (hi - lo < 12) lo--; }   /* (an octave at the least) */
    k0 = (int)((float)r->rg_ph[s] / st);
    if (r->rg_run) live = rg_hit(&w, (float)r->rg_ph[s], 0.01f, len);
    for (x = 13; x < RG_N; x++) {
        int q = k0 + x - RG_HX, n, dx = x < RG_HX ? RG_HX - x : x - RG_HX;
        float u = (float)q * st;
        while (u < 0.0f) u += len;
        while (u >= len) u -= len;
        n = rg_hit(&w, u, st, len);
        if (big == 2) {                                 /* the ruler: beats, and 16ths when stopped (HEAD's steps) */
            float bt = u - (float)RL_TPB * (float)(int)(u * (1.0f / (float)RL_TPB)), sx = bt - 6.0f * (float)(int)(bt * (1.0f / 6.0f));
            rg_cell(px, y0, h, x, y + 13, c);
            if (bt < st) { rg_cell(px, y0, h, x, y + 11, c); rg_cell(px, y0, h, x, y + 12, c); }
            else if (!r->rg_run && sx < st) rg_cell(px, y0, h, x, y + 12, d);
            if (u < st) for (k = y - 15; k < y + 13; k += 2) rg_cell(px, y0, h, x, k, c);
        } else if (big && u < st) {                     /* the splice; REVERSE: an arrow back */
            for (k = -2; k <= 2; k++) rg_cell(px, y0, h, e->flags & RLF_REV ? x + (k < 0 ? -k : k) : x, y + k, c);
        }
        if (e->age && !(n >= 0 && n == live) && (rec_hash((uint32_t)(u * (1.0f / 12.0f)), s) >> 24) * 5u < (uint32_t)r->dk_age[s] * 4u) continue;
        if (e->sound == RS_DRUMS) {                     /* a lane a drum: hats, percussion, snare, kick from the top; big: a hit a block */
            const uint32_t g = (uint32_t)(u + 5.99f) / 6u, ht = (float)(g * 6u) < u + st ? rg_hits(e->flags & RLF_REV && r->rg_run ? e->len / 6u - 1u - g % (e->len / 6u) : g) : 0u;
            static const int8_t LANE[4] = {5, -2, -12, -7}, SMALL[4] = {2, 0, -2, -1};
            for (k = 0; k < 4; k++) {
                int j, hh = big == 2 ? (k < 2 ? 5 : 3) : 1;
                if (!(ht >> k & 1u) || (!big && k > 1)) continue;
                if (big == 2) for (j = 0; j < hh; j++) rg_cell(px, y0, h, x, y + LANE[k] + j, c);
                else if (big) rg_cell(px, y0, h, x, y + SMALL[k], c);
                else for (j = 0; j < 2 - k; j++) rg_cell(px, y0, h, x, y + j, c);
            }
            if (!ht && big == 1 && chosen) rg_cell(px, y0, h, x, y, d);
        } else if (n >= 0) {
            const int now = n == live && (float)dx * st <= w.len[n] + st, p = rl_note[rl_first(s) + (uint32_t)n].note;
            float a = u - w.at[n];
            int end, yy = y;
            if (a < -st) a += len;
            end = a < 0.5f * st || a + st >= w.len[n];
            if (big == 2) yy = y - 11 + 18 - (18 * (p - lo) + (hi - lo) / 2) / (hi - lo);
            else if (big) yy = y + 1 - (2 * (p - lo) + (hi - lo) / 2) / (hi - lo);
            {   /* LAYERS: a fading note is thinner, then broken */
                const int o = now ? 0 : rg_lay(e, rl_first(s) + (uint32_t)n) - RG_LIVE, past = x <= RG_HX && r->rg_run;   /* (0 or less: whole) */
                const int hh = o > 0 && big == 2 && o == 1 ? 1 : half;
                if (o > 0 && !(big == 2 && o == 1)) {
                    for (k = 0; k <= (big ? 1 : 0); k++) if (o == 1 && !past ? 1 : (q + k) & 1) rg_cell(px, y0, h, x, yy + k, c);
                } else for (k = big ? -hh : now ? -1 : 0; k <= (big ? hh : 1); k++)   /* to come: an outline; sounding: solid; played: dither */
                    if (now || (!past ? !big || end || k == -hh || k == hh : ((q + k) & 1))) rg_cell(px, y0, h, x, yy + k, c);
            }
        } else if (big < 2 && ((big && chosen) || (q & 0xFFFF) % (big ? 3 : 4) == 0)) rg_cell(px, y0, h, x, y, c);
    }
}
static void rg_top(const Record *r, uint16_t *px, int y0, int h, int sel, int rec, uint16_t bg)   /* the page, the reel (6: the pulse) and its sound */
{
    const uint16_t c = rg_ink(r, sel, 0), d = rg_ink(r, sel, 1), acc = rg_ink(r, 6, 0);
    int k, x;
    if (y0 < 104) {
        char rl[2] = {(char)('A' + sel), 0}, nm[8];
        const char *t = !r->knobs_on ? r->corner[0] : r->k_name ? r->k_tabs[0] : r->k_tabs[r->k_tab_on];   /* (the pulse at rest: no dials) */
        int tw = 6 * (int)rec_slen(t), sw = rec ? 18 : 6 * (int)rec_slen(r->corner[1]);
        rg_text(px, y0, h, 1, 1, t, c);
        if (rec) { if (sel < 6) rg_text(px, y0, h, 92, 1, rl, c); rg_tag(px, y0, h, 102, 1, "REC", c, bg); }
        else { if (sel < 6) rg_tag(px, y0, h, 112 - sw, 1, rl, c, bg); rg_text(px, y0, h, 120 - sw, 1, r->corner[1], c); }
        if (r->knobs_on && r->k_of > 1 && tw + 24 < 112 - sw) {
            nm[0] = (char)('1' + r->k_at); nm[1] = '/'; nm[2] = (char)('0' + r->k_of); nm[3] = 0;
            x = 54; if (x < tw + 4) x = tw + 4; if (x > 112 - sw - 20) x = 112 - sw - 20;
            rg_text(px, y0, h, x, 1, nm, d);
        }
        rg_box(px, y0, h, 0, 9, RG_N, 1, c);
        if (r->knobs_on) rg_knobs(r, px, y0, h, c, d, acc, bg);
        for (x = 0; x < RG_N && r->knobs_on; x += 2) rg_cell(px, y0, h, x, 50, d);
    }
}
static void rg_foot(const Record *r, uint16_t *px, int y0, int h, int sel, uint16_t bg);
static void rg_cent(uint16_t *px, int y0, int h, int y, const char *t, uint16_t c);
/* MEET: when all the reels come round together, counting down, and the next two that do */
static void rg_meet(uint16_t *px, int y0, int h, uint16_t c, uint16_t d, uint16_t acc)
{
    static MtSays s;
    static char t[4][28];
    const float beat = 4.0f * sw_step_s / rl_deck();
    if (y0 == 0) {
        memset(t, 0, sizeof t);
        mt_ask(&s);
        if (s.what == MT_FEW) { str_cpy(t[0], "TWO LOOPS OR MORE", 24); str_cpy(t[1], "TO MEET", 24); }
        else if (s.what == MT_WHEN) {
            static const char *const N[7] = {"", "", "BOTH", "ALL THREE", "ALL FOUR", "ALL FIVE", "ALL SIX"};
            str_cpy(t[0], N[s.n % 7u], 12); str_cpy(t[0] + str_len(t[0]), " MEET IN", 12);
            mt_num(t[1], s.beats); str_cpy(t[1] + str_len(t[1]), " BT", 4);
            mt_time(t[2], (mt_float(s.beats) + s.part) * beat);
        } else {
            str_cpy(t[0], "THEY NEVER ALL MEET", 24);
            if (s.what != MT_NEVER) { str_cpy(t[1], "  RUNS OFF THE BEAT", 24); t[1][0] = (char)('A' + s.reel); if (s.what == MT_SPEED) str_cpy(t[1] + 2, "HAS A SPEED", 20); if (s.what == MT_DRIFT) str_cpy(t[1] + 2, "DRIFTS", 20); }
        }
        if ((s.what == MT_WHEN || s.what == MT_NEVER) && s.n > 2u && s.pair < 0xFFFFFFFFu) {
            str_cpy(t[3], "NEXT A+B ", 12); t[3][5] = (char)('A' + s.a); t[3][7] = (char)('A' + s.b);
            mt_time(t[3] + 9, ((float)s.pair + s.part) * beat);
        }
    }
    rg_cent(px, y0, h, 57, t[0], d); rg_cent(px, y0, h, 68, t[1], s.what == MT_WHEN ? acc : c); rg_cent(px, y0, h, 79, t[2], c); rg_cent(px, y0, h, 96, t[3], d);
}
static void rg_page(const Record *r, uint16_t *px, int y0, int h, uint16_t bg)
{
    const int sel = r->dk_sel > 5 ? 0 : r->dk_sel;
    const uint16_t c = rg_ink(r, sel, 0), d = rg_ink(r, sel, 1), acc = rg_ink(r, 6, 0);
    int k, y;
    if (y0 == 0) rg_groove();
    rg_top(r, px, y0, h, sel, r->dk_rec, bg);
    if (y0 + h <= 104) return;
    if (sw_page == PG_MEET && !mc_held) { rg_meet(px, y0, h, c, d, acc); rg_foot(r, px, y0, h, sel, bg); return; }
    if (r->k_page == 0 || r->k_page == 2) {             /* REEL, and the drum pages: the chosen reel large, the other five thin under it */
        char rl[2] = {(char)('A' + sel), 0};
        int row = 0;
        rg_tag(px, y0, h, 3, 64, rl, c, bg);
        rg_tape(r, px, y0, h, (uint32_t)sel, 70, 8, 2, c, d);
        for (k = 0; k < 6; k++) if (k != sel) rg_tape(r, px, y0, h, (uint32_t)k, 88 + 4 * row++, 8, 0, rg_ink(r, k, 0), rg_ink(r, k, 1));
        if (r->pal == 1u) for (k = 0, row = 0; k < 6; k++) if (k != sel) {   /* (no colour to tell them by: their letters, small) */
            rl[0] = (char)('A' + k);
            rec_strip_text(px, y0, h, 10, 2 * (88 + 4 * row++) - 3, rl, rg_ink(r, k, 0));
        }
    } else for (k = 0; k < 6; k++) {                    /* any other: all six */
        char rl[2] = {(char)('A' + k), 0};
        const uint16_t ic = rg_ink(r, k, 0), id = rg_ink(r, k, 1);
        y = RG_TOP + (28 * k + 1) / 3 + 4;
        if (k == sel) rg_tag(px, y0, h, 3, y - 3, rl, ic, bg); else rg_text(px, y0, h, 3, y - 3, rl, rl_reel[k].len ? ic : id);
        if ((r->dk_frz >> k) & 1u) { rg_box(px, y0, h, 1, y - 3, 1, 7, ic); rg_box(px, y0, h, 9, y - 3, 1, 7, ic); }
        rg_tape(r, px, y0, h, (uint32_t)k, y, 3, 1, ic, id);
    }
    rg_head(r, px, y0, h, RG_HX, RG_TOP, 56, c, bg);
    if (r->k_page == 0 && !r->rg_run) {                 /* stopped: where PITCH and NOTE LENGTH write */
        rg_box(px, y0, h, RG_HX - 3, 55, 7, 1, acc); rg_box(px, y0, h, RG_HX - 3, 81, 7, 1, acc);
        rg_box(px, y0, h, RG_HX - 3, 55, 1, 27, acc); rg_box(px, y0, h, RG_HX + 3, 55, 1, 27, acc);
    }
    rg_foot(r, px, y0, h, sel, bg);
}
static void rg_foot(const Record *r, uint16_t *px, int y0, int h, int sel, uint16_t bg)
{
    const uint16_t c = rg_ink(r, sel, 0), d = rg_ink(r, sel, 1), acc = rg_ink(r, 6, 0);
    int k, x;
    rg_box(px, y0, h, 0, 109, RG_N, 1, c);              /* the foot: the knob turned, in full; else the button's pages */
    if (r->k_name) {
        const char *nm = r->k_tabs[1], *v = r->k_mark ? r->k_val[r->k_mark - 1] : "";
        char t[12];
        int nw = (int)rec_slen(nm), vw = r->k_mark && rg_short(v, t) ? (int)rec_slen(v) : 0;
        if (nw + vw + 1 > 20) vw = 0;
        x = 60 - 3 * (nw + (vw ? vw + 1 : 0)); if (x < 0) x = 0;
        rg_text(px, y0, h, x, 112, nm, r->k_mark ? acc : c);
        if (vw) rg_text(px, y0, h, x + 6 * nw + 6, 112, v, c);   /* (a value cut short: whole here) */
        return;
    }
    {
        int w = 0, n = r->k_tab_n, a = 0, cut;
        for (k = 0; k < n; k++) w += 6 * (int)rec_slen(r->k_tabs[k]) + 4;
        cut = w > 121;                                  /* (too long: four at a time, four letters each) */
        if (cut) { a = r->k_tab_on - 2; if (a > n - 4) a = n - 4; if (a < 0) a = 0; }
        x = cut ? 6 : 2;                                /* (from the left, five cells apart: Tessera's) */
        for (k = a; k < n && (!cut || k < a + 4); k++) {
            char t[14];
            int j;
            for (j = 0; r->k_tabs[k][j] && j < (cut ? 4 : 13); j++) t[j] = r->k_tabs[k][j];
            t[j] = 0;
            if (cut && t[0] == 'L' && t[1] == 'E') { t[1] = 'V'; t[2] = 'L'; t[3] = 'S'; }   /* (LEVELS: LVLS) */
            if (cut && rec_slen(r->k_tabs[k]) == 6u && r->k_tabs[k][4] == ' ') t[3] = r->k_tabs[k][5];   /* (AUTO 2: AUT2) */
            if (cut && rec_slen(r->k_tabs[k]) == 7u && r->k_tabs[k][4] == ' ') { t[2] = r->k_tabs[k][5]; t[3] = r->k_tabs[k][6]; }   /* (CROW IN: CRIN) */
            if (cut && rec_slen(r->k_tabs[k]) == 8u && r->k_tabs[k][5] == 'A') { str_cpy(t, "ARP", 4); j = 3; }   /* (REEL ARP: not a second REEL) */
            if (cut && t[3] == ' ') t[3] = r->k_tabs[k][4];     /* (USB IN: USBI) */
            if (k == r->k_tab_on) rg_tag(px, y0, h, x, 112, t, c, bg); else rg_text(px, y0, h, x, 112, t, d);
            x += 6 * j + 4;
        }
        for (k = 0; k < 3; k++) {
            if (cut && a > 0) rg_box(px, y0, h, 2 - k, 113 + k, 1, 5 - 2 * k, d);
            if (cut && a + 4 < n) rg_box(px, y0, h, 117 + k, 113 + k, 1, 5 - 2 * k, d);
        }
    }
}

/* ---- PULSE and STEPS: the whole pulse, a row a bar, sixteen places in each ----
 * A note is a post: as high as it is hard, its foot as long as it lasts, its letter over it where the note changes. PULSE
 * shows it as QUANTISE plays it, STEPS as it was played. A pointer over the place that plays; STEPS boxes PLACE. In ACCENT:
 * it is no reel's. At rest (PULSE) the rows take the dials' room */
#define RG_PX 4                                         /* the first place; each 7 cells */
static void rg_pulse(const Record *r, uint16_t *px, int y0, int h, uint16_t bg)
{
    const uint16_t c = rg_ink(r, 6, 0), d = rg_ink(r, 6, 1);
    static uint32_t at;                                 /* (one place for both strips) */
    const int steps = sw_page == PG_STEPS, bars = (int)lp_places() / 16, top = r->knobs_on ? 53 : 13, rh = (107 - top) / bars;
    int b, j, k, x;
    if (y0 == 0) at = sw_step_now();
    rg_top(r, px, y0, h, 6, (int)lp_arm, bg);
    for (b = 0; b < bars; b++) {
        const int foot = top + (b + 1) * rh - 4, lt = bars < 4, high = lt ? (rh - 21 > 30 ? 30 : rh - 21) : rh - 7;   /* (lt: room for letters: not with 4 bars) */
        uint32_t was = 0;
        for (k = 16 * bars - 1; k >= 0 && !was; k--) { uint32_t i = (uint32_t)(b * 16 + k) % (16u * (uint32_t)bars); was = steps ? lp_root[i] : lp_root_at(i); }   /* (the last note before this bar) */
        for (j = 0; j < 16; j++) {
            const uint32_t i = (uint32_t)(b * 16 + j), src = steps ? i : lp_src(i), n = src < LP_MAX ? lp_root[src] : 0u;
            x = RG_PX + 7 * j;
            if (!n) { rg_box(px, y0, h, x + 2, foot, j & 3 ? 1 : 3, 1, d); }   /* empty: a dot, a dash on the beat */
            else {
                int hh = 3 + (int)lp_vel[src] * (high - 3) / 127, len = lp_len[src] ? lp_len[src] : 1;
                rg_box(px, y0, h, x + 1, foot - hh + 1, 3, hh, c);
                for (k = 0; k < len; k++) {             /* its foot: over the end of the row, on along the next */
                    const uint32_t e = (i + (uint32_t)k) % (16u * (uint32_t)bars);
                    rg_box(px, y0, h, RG_PX + 7 * (int)(e & 15u) + 1, top + ((int)(e >> 4) + 1) * rh - 3, k == len - 1 ? 4 : 7, 1, c);
                }
                if (lt && (n % 12u != was % 12u || !was)) {   /* its letter, the accidental under it */
                    const char *nm = NOTE_NAME[n % 12u];
                    const int two = nm[1] != 0, ty = foot - hh - (two ? 14 : 7);
                    char q[2] = {nm[0], 0};
                    rg_text(px, y0, h, x, ty, q, c);
                    if (two) { q[0] = nm[1]; rg_text(px, y0, h, x, ty + 7, q, c); }
                }
                was = n;
            }
            if (sw_groove && i == at) {                 /* what plays: a pointer under it (REC: a bar right across) */
                rg_box(px, y0, h, x + 2, foot + 2, 1, 1, c); rg_box(px, y0, h, x + 1, foot + 3, 3, 1, c);
                if (lp_arm) for (k = top + b * rh + 1; k < foot; k += 2) rg_cell(px, y0, h, x + 2, k, c);
            }
            if (steps && i == knob[K_ST_STEP] % LP_MAX) {
                const int t = top + b * rh;
                rg_box(px, y0, h, x - 1, t, 7, 1, c); rg_box(px, y0, h, x - 1, foot + 2, 7, 1, c);
                rg_box(px, y0, h, x - 1, t, 1, foot + 3 - t, c); rg_box(px, y0, h, x + 5, t, 1, foot + 3 - t, c);
            }
        }
    }
    if (r->knobs_on && !sw_word(fm1_ms)) { rg_foot(r, px, y0, h, 6, bg); return; }
    rg_box(px, y0, h, 0, 109, RG_N, 1, c);              /* at rest: the bar, the tempo, what happens */
    rg_text(px, y0, h, 1, 112, r->dk_count, c);
    rg_text(px, y0, h, 60 - 3 * (int)rec_slen(r->tempo), 112, r->tempo, d);
    if (r->corner_inv) rg_tag(px, y0, h, 120 - 6 * (int)rec_slen(r->corner[3]), 112, r->corner[3], c, bg);
    else rg_text(px, y0, h, 120 - 6 * (int)rec_slen(r->corner[3]), 112, r->corner[3], c);
}
/* ---- the setup pages and the cards: whole pages, no disc (Theo 2026-12-25) ---- */
static void rg_cent(uint16_t *px, int y0, int h, int y, const char *t, uint16_t c) { rg_text(px, y0, h, 60 - (6 * (int)rec_slen(t) - 1) / 2, y, t, c); }   /* whole, in the middle */
static void rg_right(uint16_t *px, int y0, int h, int x, int y, const char *t, uint16_t c) { rg_text(px, y0, h, x - 6 * (int)rec_slen(t) + 1, y, t, c); }   /* .. ending at x */
/* PRESETS and FADERS: two columns of five under the dials, down one and on down the next, the chosen one inverted, what is
 * empty or off dim. PERFORM: the key's four moves, each with how far it pushes, left or right of the middle */
static void rg_setup(const Record *r, uint16_t *px, int y0, int h, uint16_t bg)
{
    const int sel = r->dk_sel > 5 ? 0 : r->dk_sel;
    const uint16_t c = rg_ink(r, sel, 0), d = rg_ink(r, sel, 1);
    uint32_t i;
    char t[24];
    rg_top(r, px, y0, h, sel, r->dk_rec, bg);
    if (r->knobs_on) rg_foot(r, px, y0, h, sel, bg);
    if (sw_page == PG_PERFORM) {
        for (i = 0; i < 4u; i++) {
            const int y = 55 + 13 * (int)i, v = mc_depth[mc_edit_key][i], w = (v < 0 ? -v : v) * 28 / 100;   /* (a depth: -100 .. 100) */
            const uint16_t q = v ? c : d;
            str_cpy(t, sw_knob_short(mc_dest[mc_edit_key][i]), 8);
            if (i == mc_edit_slot) rg_tag(px, y0, h, 2, y, t, c, bg); else rg_text(px, y0, h, 2, y, t, q);
            rg_box(px, y0, h, 60, y - 1, 1, 9, d);
            for (int x = 32; x <= 88; x += 4) rg_cell(px, y0, h, x, y + 3, d);
            rg_box(px, y0, h, v < 0 ? 60 - w : 61, y + 1, w, 5, c);
            sw_pct(t, v);
            rg_right(px, y0, h, 118, y, t, q);
        }
        return;
    }
    {
        const int fd = sw_page == PG_FADERS;
        const uint32_t at = fd ? knob[K_FD_SLOT] : knob[K_PR_SLOT], all = fd ? FD_SLOTS : (uint32_t)K_MAX[K_PR_SLOT] + 1u;
        const uint32_t cols = (all + 4u) / 5u, col = at / 5u, c0 = col + 1u >= cols && cols > 1u ? cols - 2u : col;   /* (the chosen one's column, and the next) */
        for (i = 0; i < 10u && c0 * 5u + i < all; i++) {
            const uint32_t k = c0 * 5u + i;
            const int x = i < 5u ? 2 : 62, y = 54 + 9 * (int)(i % 5u);
            int off = 0;
            if (fd) {
                off = fd_cc[k] > 127u;
                if (off) str_cpy(t, "OFF", 4);
                else { fmt_int(t, fd_cc[k]); str_cpy(t + str_len(t), " ", 2); str_cpy(t + str_len(t), sw_knob_short(fd_tgt[k] < K_FD_SLOT ? fd_tgt[k] : 0u), 6); }
            } else if (k >= PR_SLOTS) { t[0] = (char)('A' + k - PR_SLOTS); t[1] = ' '; str_cpy(t + 2, SOUNDS[(k - PR_SLOTS) % SOUNDS_N].name, 8); }
            else { off = !(pr_used >> k & 1u); fmt_int(t, (int32_t)k + 1); str_cpy(t + 1, off ? " EMPTY" : k == pr_cur ? " LOADED" : " USED", 8); }
            if (k == at) rg_tag(px, y0, h, x, y, t, c, bg); else rg_text(px, y0, h, x, y, t, off ? d : c);
        }
        if (!fd && pr_cur >= PR_SLOTS && pr_cur < all) {   /* (a built-in one loaded: no room beside its name) */
            t[0] = (char)('A' + pr_cur - PR_SLOTS); t[1] = ' '; str_cpy(t + 2, SOUNDS[(pr_cur - PR_SLOTS) % SOUNDS_N].name, 9); str_cpy(t + str_len(t), " LOADED", 8);
            rg_cent(px, y0, h, 100, t, d);
        } else rg_cent(px, y0, h, 100, r->b_foot, d);   /* (which build this is; CC > SETTING) */
    }
}
/* a page button held: all its pages, the one chosen inverted, and beside them that page's four knobs as they are */
static void rg_menu(const Record *r, uint16_t *px, int y0, int h, uint16_t bg)
{
    const int sel = r->dk_sel > 5 ? 0 : r->dk_sel;
    const uint16_t c = rg_ink(r, sel, 0), d = rg_ink(r, sel, 1);
    const uint32_t b = pb_down ? pb_down - 1u : 0u, n = pb_n(b);
    uint32_t i;
    rg_text(px, y0, h, 1, 1, "PAGES", c);
    rg_right(px, y0, h, 119, 1, "SELECT", d);
    rg_box(px, y0, h, 0, 10, RG_N, 1, c);
    for (i = 0; i < n; i++) {
        const int y = 15 + (n > 6u ? 10 : 14) * (int)i;
        if (PB_LIST[b][i] == sw_page) rg_tag(px, y0, h, 2, y, PAGE_NAME[PB_LIST[b][i]], c, bg);
        else rg_text(px, y0, h, 2, y, PAGE_NAME[PB_LIST[b][i]], c);
    }
    for (i = 13; i < 107u; i += 2u) rg_cell(px, y0, h, 55, (int)i, d);
    if (sw_page <= PG_PRESETS) for (i = 0; i < 4u; i++) {
        const uint32_t k = sw_page * 4u + i;
        char v[16], t[12];
        if (!sw_knob_short(k)[0]) continue;
        sw_val_text(k, v); v[9] = 0; (void)rg_short(v, t);
        rg_text(px, y0, h, 60, 15 + 23 * (int)i, sw_knob_short(k), d);
        rg_right(px, y0, h, 119, 24 + 23 * (int)i, t, c);
    }
    rg_box(px, y0, h, 0, 109, RG_N, 1, c);
    rg_cent(px, y0, h, 112, "LET GO: OPEN", c);
}
/* a card: help, SAVE held, ABOUT's words, the manual's code */
static void rg_card(const Record *r, uint16_t *px, int y0, int h, uint16_t bg)
{
    const int sel = r->dk_sel > 5 ? 0 : r->dk_sel;
    const uint16_t c = rg_ink(r, sel, 0);
    int i, x, y;
    rg_text(px, y0, h, 1, 1, r->h_title, c);
    rg_box(px, y0, h, 0, 10, RG_N, 1, c);
    if (r->help == 2u) {                                /* the code: dark on light in both looks, two cells a module */
        const uint16_t acc = rg_ink(r, 6, 0), light = r->h_day ? bg : acc, dark = r->h_day ? acc : bg;
        const int o = 60 - ABOUT_QR_N;
        rg_box(px, y0, h, o - 6, o - 6, 2 * ABOUT_QR_N + 12, 2 * ABOUT_QR_N + 12, light);
        for (y = 0; y < ABOUT_QR_N; y++) for (x = 0; x < ABOUT_QR_N; x++)
            if ((ABOUT_QR[y] >> (ABOUT_QR_N - 1 - x)) & 1u) rg_box(px, y0, h, o + 2 * x, o + 2 * y, 2, 2, dark);
    } else for (i = 0; i < HELP_LINES; i++) rg_text(px, y0, h, 1, 16 + 13 * i, r->h_line[i], c);
    if (r->h_foot[0]) { rg_box(px, y0, h, 0, 109, RG_N, 1, c); rg_cent(px, y0, h, 112, r->h_foot, c); }
}
/* the maker's mark (ABOUT, KNOB 1 left): the herdboy riding the ox home, the ox in rings of tape from his flute, each in
 * its reel's ink (mark.h); in DAY on paper, in MONO in one ink. The way back under it */
static void rg_mark(const Record *r, uint16_t *px, int y0, int h)
{
    const uint32_t g = DK_TONE[r->day & 1u][DT_GROUND];
    uint16_t ink[16];
    int x, y, k;
    for (k = 0; k < 16; k++) {
        uint32_t c = DK_PAL[r->pal == 1u].lead[r->day & 1u][k >= 8 && k < 14 ? k - 8 : 0], o = 0;
        int b;
        for (b = 0; b < 24; b += 8) o |= (((c >> b & 255u) + 2u * (g >> b & 255u)) / 3u) << b;
        ink[k] = !k || k > 13 ? dk_rgb(g, 0) : k < 8 ? rg_ink(r, k - 1, 0) : dk_rgb(o, 0);   /* (7: ACCENT) */
    }
    for (y = y0 / 2; y < (y0 + h) / 2; y++)
        for (x = 0; x < MARK_N; x++) rg_cell(px, y0, h, x, y, ink[MARK[(y * MARK_N + x) >> 1] >> (x & 1 ? 4 : 0) & 15]);
    k = 6 * (int)rec_slen(r->h_foot) - 1;
    rg_box(px, y0, h, 60 - k / 2 - 2, 111, k + 4, 9, ink[0]);
    rg_text(px, y0, h, 60 - k / 2, 112, r->h_foot, ink[7]);
}
