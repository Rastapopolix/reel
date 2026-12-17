/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the four-line delay. */
#include "delay.h"

#define SCALE   16384.0f            /* 1.0 in the buffer: room for the soft limit's 1.8 */
#define LIMIT   1.8f
#define EASE_AT 0.02f               /* the safety net: a line this loud for long (rms, over about a second) has its feedback
                                     * eased, so a tail that has begun to howl rings on near the groove's level. Played
                                     * echoes stay under it: they come and go */
#define SHIM_W  1536.0f             /* SHIMMER: the heads' window, samples; the search either way; the match, samples */
#define SHIM_S  200
#define SHIM_C  160
#define XFADE   (0.03f * DR)        /* DIGITAL's crossfade, samples */
#define HOLD_K  (1.0f / (0.01f * DR))   /* HOLD's fade in and out, a sample */
#define HOLD_LO 24                  /* the held reader's nearest to the writer: room for the wow */

int delay_ram_bytes(void) { return (int)sizeof(Delay); }

void delay_init(Delay *d, int16_t *pool, int samples)
{
    memset(d, 0, sizeof *d);
    d->pool = pool; d->pool_n = samples;
    d->rng.s = 0x1234567u;
    d->purge_g = 1.0f;
    for (int i = 0; i < LINES; i++) { d->ease[i] = 1.0f; d->ln[i].dg = d->ln[i].dgt = 1.0f; }
    DelayParams *p = &d->p;
    p->mode = DM_MULTI; p->character = DC_TAPE;
    p->hp = 120.0f; p->cutoff = 3200.0f; p->reso = 0.0f; p->fmode = DF_LP; p->drive = 0.3f; p->glide = 0.35f; p->tape = 0.5f; p->flutter = 0.5f; p->shimmer = 1.0f;
    for (int i = 0; i < LINES; i++)
        p->l[i] = (LineParams){ .time = 0.25f * (float)(i + 1), .fb = 0.4f, .level = 0.5f, .pan = 0.0f, .speed = 1.0f };
    float q = (float)(samples / LINES - 8) / DR, eq[LINES] = {q, q, q, q};
    delay_alloc(d, eq);
}

int delay_alloc(Delay *d, const float max_sec[LINES])
{
    int need[LINES], total = 0;
    for (int i = 0; i < LINES; i++) { need[i] = (int)(max_sec[i] * DR) + 8; total += need[i]; }
    if (total > d->pool_n) return 0;
    int off = 0;
    for (int i = 0; i < LINES; i++) {
        Line *l = &d->ln[i];
        l->buf = d->pool + off; l->len = need[i]; l->w = 0;
        memset(l->buf, 0, (unsigned)need[i] * sizeof(int16_t));
        off += need[i];
        float t = clampf(d->p.l[i].time * DR, 2.0f, (float)(l->len - 4));
        l->d = l->dold = t; l->xf = 1.0f; l->g = -1.0f;
        l->sh = (float)i * (0.125f * SHIM_W); l->sj[0] = l->sj[1] = 0.0f;   /* SHIMMER: the lines' heads start again at different times */
    }
    return 1;
}

void delay_purge(Delay *d) { if (!d->purge) d->purge = 1; }

/* cubic (Hermite) read at w - off, wrapping */
SW_INLINE float rd(const Line *l, float off)
{
    float pos = (float)l->w - off;
    while (pos < 0.0f) pos += (float)l->len;
    int i = (int)pos;
    float t = pos - (float)i;
    if (i >= l->len) i -= l->len;   /* (a place a hair behind 0 wraps to len - 1e-6, which rounds to len itself) */
    int im = i - 1 < 0 ? i - 1 + l->len : i - 1;
    int i1 = i + 1 >= l->len ? i + 1 - l->len : i + 1;
    int i2 = i1 + 1 >= l->len ? i1 + 1 - l->len : i1 + 1;
    float y0 = l->buf[im], y1 = l->buf[i], y2 = l->buf[i1], y3 = l->buf[i2];
    float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return (((c3 * t + c2) * t + c1) * t + y1) * (1.0f / SCALE);
}

/* the feedback path, one sample: a low cut, the resonant filter (TPT state-variable), drive, then AGE's low-pass.
 * Its states are passed in: a line's echoes have one set, its BURN another */
SW_INLINE float fb_path(const Delay *d, float x, Path *s)
{
    const DelayParams *p = &d->p;
    const float a1 = d->k_a1, a2 = d->k_a2, a3 = d->k_a3, kk = d->k_k, drv = d->k_drv;
    float y = d->k_hpa * (s->hpy + x - s->hpx); s->hpx = x; s->hpy = y;
    float v3 = y - s->ic2;
    float v1 = a1 * s->ic1 + a2 * v3, v2 = s->ic2 + a2 * s->ic1 + a3 * v3;
    s->ic1 = 2.0f * v1 - s->ic1; s->ic2 = 2.0f * v2 - s->ic2;
    if (p->fmode != DF_BP) {        /* LP, HP: the flat filter plus part of the resonant one's peak (all of it below about
                                     * RESO 60 %), so the echoes go on as without RESO and only the peak is kept in bounds.
                                     * (The twin always runs: no jump as RESO crosses into it) */
        float w3 = y - s->fc2;
        float u1 = d->k_b1 * s->fc1 + d->k_b2 * w3, u2 = s->fc2 + d->k_b2 * s->fc1 + d->k_b3 * w3;
        s->fc1 = 2.0f * u1 - s->fc1; s->fc2 = 2.0f * u2 - s->fc2;
        float f = p->fmode == DF_HP ? y - 2.0f * u1 - u2 : u2, r = p->fmode == DF_HP ? y - kk * v1 - v2 : v2;
        y = f + d->k_eg * (r - f);
    } else y = kk * v1 * d->k_pk;
    if (d->k_fold > 0.0f) {         /* FOLD: pushed past 1 and folded back (a triangle) at half level, mixed in as it turns */
        float t = y * (1.0f + 7.0f * d->k_fold) * 0.25f + 0.25f;
        t -= fm_floorf(t);
        y += (2.0f * fm_fabsf(t - 0.5f) - 0.5f - y) * d->k_fold;
    }
    y = tanh_a(y * drv) / drv;
    if (d->k_crq < 32768.0f) {      /* CRUSH: a sample held k_crn + 1 ticks, rounded to fewer bits */
        if (--s->chn < 0) { s->chn = d->k_crn; s->ch = fm_floorf(y * d->k_crq + 0.5f) / d->k_crq; }
        y = s->ch;
    }
    if (d->k_age < 1.0f) { s->ag += (y - s->ag) * d->k_age; y = s->ag * d->k_agel; }
    return y;
}

/* SHIMMER: two heads sliding through a window W at (ratio - 1) a sample, crossfaded: each repeat comes back that much
 * higher or lower. A head starting again (at weight 0) first looks, within +-SHIM_S, for the place where the line
 * matches what the other head is playing (correlation over SHIM_C samples, coarse then fine), so the two add up in
 * phase: without it the crossfade cancels much of the shifted pitch and leaves a warble. The window sits half before
 * and half after the line's delay, so the echo keeps its time (short echoes: as near as there's room) */
SW_INLINE int16_t shim_at(const Line *l, int p) { return l->buf[p < 0 ? p + l->len : p >= l->len ? p - l->len : p]; }
SW_INLINE float match(const Line *l, int pn, int pr, int step)
{
    float c = 0.0f;
    for (int i = 0; i < SHIM_C; i += step) c += (float)shim_at(l, pn + i) * (float)shim_at(l, pr + i);
    return c;
}
SW_INLINE float shim_find(const Line *l, float on, float oref)
{
    int pn = l->w - (int)on, pr = l->w - (int)oref;
    if (pn < 0) pn += l->len;
    if (pr < 0) pr += l->len;
    const int top = (int)on - SHIM_C - 2;                /* (no nearer than the match's length: it reads ahead) */
    int best = 0;                                        /* every 16th place, then every 2nd near the best, then 1 */
    for (int k = 0; k < 3; k++) {
        const int span = k == 0 ? SHIM_S : k == 1 ? 14 : 1, step = k == 0 ? 16 : k == 1 ? 2 : 1, every = 8 >> k;
        int j0 = k ? best : 0; float bc = -3.4e38f;
        for (int j = j0 - span; j <= j0 + span && j <= top; j += step) { float c = match(l, pn - j, pr, every); if (c > bc) { bc = c; best = j; } }
    }
    return (float)best;
}
SW_INLINE float shim(Line *l, float off, float r)
{
    float w = fm_minf(SHIM_W, (float)(l->len - 8 - SHIM_S) - off);
    if (w < 64.0f) return rd(l, off);
    float lo = fm_minf(off, (float)(4 + SHIM_S)), base = fm_maxf(off - 0.5f * w, lo);
    float hi = (float)(l->len - 4);
    float was = l->sh;
    l->sh -= r - 1.0f;
    if (l->sh < 0.0f) l->sh += w; else if (l->sh >= w) l->sh -= w;
    float a = l->sh / w, b = a + 0.5f; if (b >= 1.0f) b -= 1.0f;
    float h = 0.5f * w;
    /* a head starts again when it crosses its window's edge: A at 0/w, B at w/2 */
    int up = r > 1.0f;
    int na = up ? l->sh > was : l->sh < was;
    int nb = up ? (was >= h && l->sh < h) : (was < h && l->sh >= h);
    int deep = off > (float)(2 * SHIM_C);                /* the match reads ahead of the heads: not for the shortest echoes */
    if (na) l->sj[0] = deep ? shim_find(l, fm_minf(base + w * a, hi - SHIM_S), base + w * b + l->sj[1]) : 0.0f;
    if (nb) l->sj[1] = deep ? shim_find(l, fm_minf(base + w * b, hi - SHIM_S), base + w * a + l->sj[0]) : 0.0f;
    float t = 1.0f - fm_fabsf(2.0f * a - 1.0f);           /* A's weight, smoothed (near a Hann window); B's is the rest */
    float ga = t * t * (3.0f - 2.0f * t);
    float oa = clampf(base + w * a + l->sj[0], 2.0f, hi), ob = clampf(base + w * b + l->sj[1], 2.0f, hi);
    return ga * rd(l, oa) + (1.0f - ga) * rd(l, ob);
}

/* HALO: two allpasses in series, mixed in by halo: the repeats smear into a wash. 16-bit, as the lines */
SW_INLINE float halo(Line *l, int i, float x, float g)
{
    int na = HALO_A + 3 * i, nb = HALO_B + 7 * i;
    float da = (float)l->ha[l->hai] * (1.0f / SCALE), va = x + 0.6f * da, ya = da - 0.6f * va;
    l->ha[l->hai] = (int16_t)clampf(va * SCALE, -32767.0f, 32767.0f); if (++l->hai >= na) l->hai = 0;
    float db = (float)l->hb[l->hbi] * (1.0f / SCALE), vb = ya + 0.5f * db, yb = db - 0.5f * vb;
    l->hb[l->hbi] = (int16_t)clampf(vb * SCALE, -32767.0f, 32767.0f); if (++l->hbi >= nb) l->hbi = 0;
    return x + (yb - x) * g;
}

/* HOLD (RESAMPLE, TAPE): the reader's place for this sample. Speed 1: it goes back to the loop's own time, as the line
 * had it, by the nearer way. Any other: it runs free over the loop, backwards with REVERSE. Its place is an integer and
 * a fraction: a float alone would put the pitch some cents out */
static SW_HOT void held(Line *l, const LineParams *lp, float tgt, float gl)
{
    float want;
    int k;
    if (!l->was_hold) {
        l->was_hold = 1; l->age = 0;
        l->L = (int)(tgt + 0.5f); if (l->L < 2 * HOLD_LO) l->L = 2 * HOLD_LO;
        l->d0 = (int)l->d; l->fr = l->d - (float)l->d0;
        l->rate = lp->rev ? -1.0f : 1.0f;
    }
    if (lp->speed == 1.0f && !lp->rev) {
        float e = (float)l->L - l->d;
        if (e > 0.5f * (float)l->L) e -= (float)l->L;
        want = 1.0f - clampf(e * gl, -0.5f, 0.5f);
    } else want = lp->rev ? -lp->speed : lp->speed;
    l->rate += (want - l->rate) * (1.0f / (0.015f * DR));
    if (fm_fabsf(want - l->rate) < 1e-5f) l->rate = want;
    l->fr += 1.0f - l->rate;
    k = (int)fm_floorf(l->fr);
    l->fr -= (float)k; l->d0 += k;
    if (l->age < (int)DR) l->age++;
    /* round the loop. A slow reader goes back only once its place there is clear of the join's fade (or the line is full) */
    if (l->d0 < HOLD_LO) l->d0 += l->L;
    else if (l->d0 >= HOLD_LO + l->L && (lp->rev || (lp->speed != 1.0f &&
             (l->age - (l->d0 - l->L) > (int)(0.012f * DR) || l->d0 >= l->len - 2 * HOLD_LO)))) l->d0 -= l->L;
    l->d = (float)l->d0 + l->fr;
}

/* one sample at 22.05 kHz for every line; in: the input (mono and its stereo sides) */
static SW_HOT void tick(Delay *d, float inl, float inr, float *ol, float *or_)
{
    DelayParams *p = &d->p;
    const float mono = 0.5f * (inl + inr);
    const int tape = p->character == DC_TAPE;
    const float gl = d->k_gl;

    /* wow and flutter: a slow and a quick wobble of the read heads, each line a quarter turn apart */
    phasor_tick(&d->wow); phasor_tick(&d->flut);
    const float ws[LINES] = { d->wow.s, d->wow.c, -d->wow.s, -d->wow.c };
    const float fs[LINES] = { d->flut.s, d->flut.c, -d->flut.s, -d->flut.c };

    for (int i = 0; i < LINES; i++) {
        Line *l = &d->ln[i];
        LineParams *lp = &p->l[i];
        float tgt = clampf(lp->time * DR, 2.0f, (float)(l->len - 8));
        if (lp->rev) tgt = fm_minf(tgt, 0.5f * (float)(l->len - 8));
        if (lp->hold) { if (l->hk < 1.0f) l->hk = fm_minf(1.0f, l->hk + HOLD_K); }
        else if (l->hk > 0.0f) l->hk = fm_maxf(0.0f, l->hk - HOLD_K);
        const int loose = lp->hold && p->character != DC_DIGITAL;
        if (loose) held(l, lp, tgt, gl);
        else if (p->character == DC_DIGITAL) {
            l->was_hold = 0;
            if (fm_fabsf(tgt - l->d) > 1.0f && l->xf >= 1.0f) { l->dold = l->d; l->d = tgt; l->xf = 0.0f; }
        } else {
            l->was_hold = 0;
            float step = (tgt - l->d) * gl;
            l->d += clampf(step, -0.5f, 0.5f);               /* at most an octave up or down while it glides */
        }
        float off = l->d;
        /* WOBBLE, FLUTTER: every CHARACTER (Theo), TAPE's own sound otherwise; DIGITAL's jumps wobble on both heads */
        const float wob = d->k_wow * ws[i] + d->k_flut * fs[i], off0 = off;
        off = fm_maxf(off + (loose ? clampf(wob, -42.5f, 42.5f) : clampf(wob, -0.45f * off, 0.45f * off)), 2.0f);   /* (short echoes: less room; held: no deeper than before, HOLD_LO) */
        float x;
        if (loose) off = fm_minf(off, (float)(l->len - 4));
        if (lp->rev && !(loose && l->hk >= 1.0f)) {
            /* the last `d` samples played backwards: two heads half a window apart, crossfaded (triangles) */
            l->rev_ph += 1.0f; if (l->rev_ph >= l->d) l->rev_ph -= l->d;
            float a = l->rev_ph / l->d, b = a + 0.5f; if (b >= 1.0f) b -= 1.0f;
            float wa = 1.0f - fm_fabsf(2.0f * a - 1.0f);
            x = wa * rd(l, 2.0f + 2.0f * l->d * a) + (1.0f - wa) * rd(l, 2.0f + 2.0f * l->d * b);
            if (loose) x = lerpf(x, rd(l, off), l->hk);
        } else {
            x = p->shimmer != 1.0f && !loose ? shim(l, off, p->shimmer) : rd(l, off);
            if (l->xf < 1.0f) {
                x = lerpf(rd(l, fm_maxf(l->dold + (off - off0), 2.0f)), x, l->xf);
                l->xf += 1.0f / XFADE;
            }
        }
        /* DROPOUT: now and then a pass dips for 5-40 ms, as worn tape leaving the head (2 ms edges) */
        if (d->k_drop > 0.0f) {
            if (l->dn > 0) { if (--l->dn == 0) l->dgt = 1.0f; }
            else if (rng_f(&d->rng) * 0.5f + 0.5f < d->k_drop) {
                float r = rng_f(&d->rng) * 0.5f + 0.5f;
                l->dn = (int)((0.005f + 0.035f * r) * DR); l->dgt = 0.15f + 0.5f * (1.0f - r);
            }
        } else { l->dn = 0; l->dgt = 1.0f; }
        l->dg += (l->dgt - l->dg) * (1.0f / (0.002f * DR));
        /* the feedback path; a held line is heard through it too, the loop itself left as it is */
        float y = fb_path(d, x, &l->pa) * l->dg;
        if (d->k_halo > 0.0f) y = halo(l, i, y, d->k_halo);
        l->y = y;
        d->ease_sum[i] += y * y;
    }

    /* the routing: each line's input and what is fed back into it */
    static const float H[LINES][LINES] = { {1, 1, 1, 1}, {1, -1, 1, -1}, {1, 1, -1, -1}, {1, -1, -1, 1} };
    float acc_l = 0.0f, acc_r = 0.0f;
    for (int i = 0; i < LINES; i++) {
        Line *l = &d->ln[i];
        LineParams *lp = &p->l[i];
        float in, fb;
        switch (p->mode) {
        case DM_DUAL:                                   /* A-B and C-D ping-pong: the input into A and C */
            in = (i & 1) ? 0.0f : mono;
            fb = d->ln[i ^ 1].y * lp->fb;
            break;
        case DM_CASCADE:
            in = i == 0 ? mono : d->ln[i - 1].y;
            fb = l->y * lp->fb;
            break;
        case DM_ADRIFT:                                 /* a ring: the input into A, each line fed by the one before, D into A */
            in = i == 0 ? mono : 0.0f;
            fb = d->ln[(i + LINES - 1) & (LINES - 1)].y * lp->fb;
            break;
        case DM_CROSS: {
            float s = 0.0f;
            for (int j = 0; j < LINES; j++) s += H[i][j] * d->ln[j].y;
            in = mono;
            fb = 0.5f * s * lp->fb;
            break;
        }
        default:
            in = mono;
            fb = l->y * lp->fb;
            break;
        }
        float wv;
        float loop = 0.0f;
        if (l->hk > 0.0f) {
            /* HOLD: the loop as it is, sample for sample, no input (DIGITAL: TIME is the loop's length) */
            if (lp->hold && p->character == DC_DIGITAL) l->L = (int)(l->d + 0.5f);
            int ri = l->w - l->L; if (ri < 0) ri += l->len;
            loop = (float)l->buf[ri] * (1.0f / SCALE);
        }
        /* BURN: the held loop written back through its own feedback path at FEEDBACK, read through TAPE's wobbling
         * head, so each pass wears it: darker, driven, aged, its wobble building up */
        const int burn = lp->hold && lp->burn && l->hk >= 1.0f;
        if (burn) { if (l->bk < 1.0f) l->bk = fm_minf(1.0f, l->bk + HOLD_K); }
        else if (l->bk > 0.0f) l->bk = fm_maxf(0.0f, l->bk - HOLD_K);
        if (l->hk >= 1.0f) {
            wv = loop;
            if (l->bk > 0.0f) {
                float wb = clampf(d->k_wow * ws[i] + d->k_flut * fs[i], -0.45f * (float)l->L, 0.45f * (float)l->L);
                float o = tape ? clampf((float)l->L + wb, 2.0f, (float)(l->len - 4)) : 0.0f;
                float b = fb_path(d, tape ? rd(l, o) : loop, &l->pb) * l->dg;
                b = LIMIT * soft(b * fm_minf(lp->fb, 1.0f) * (1.0f / LIMIT));   /* (no safety net: at most 1, the limit holds it) */
                wv += (b - wv) * l->bk;
            } else memset(&l->pb, 0, sizeof l->pb);
        } else {
            wv = LIMIT * soft((in + fb * d->ease[i]) * (1.0f / LIMIT));
            if (tape) wv += d->hiss[i] * rng_f(&d->rng);    /* a little tape hiss under the echoes, gone with them */
            wv += (loop - wv) * l->hk;
        }
        wv *= d->purge_g;
        l->buf[l->w] = (int16_t)clampf(wv * SCALE, -32767.0f, 32767.0f);
        if (++l->w >= l->len) l->w = 0;

        float pan = clampf(lp->pan, -1.0f, 1.0f);
        if (l->g < 0.0f) l->g = lp->level;
        else l->g += (lp->level - l->g) * (1.0f / (0.005f * DR));
        float o = l->y * l->g * d->purge_g;
        d->vis[i] += o * o;
        acc_l += o * fm_sqrtf(0.5f * (1.0f - pan));
        acc_r += o * fm_sqrtf(0.5f * (1.0f + pan));
    }
    *ol = acc_l; *or_ = acc_r;
    d->vis_n++;

    if (d->purge == 1) {                                /* fade out over ~40 ms, then empty the pool (delay_block) */
        d->purge_g -= 1.0f / (0.04f * DR);
        if (d->purge_g <= 0.0f) { d->purge_g = 0.0f; d->purge = 2; d->purge_at = 0; }
    }
}

static void path_flush(Path *s)                         /* a state fading to nothing: 0 before it goes denormal (slow) */
{
    float *f[8] = {&s->hpx, &s->hpy, &s->ic1, &s->ic2, &s->fc1, &s->fc2, &s->ag, &s->ch};
    for (int i = 0; i < 8; i++) if (fm_fabsf(*f[i]) < 1e-15f) *f[i] = 0.0f;
}

SW_HOT void delay_block(Delay *d, const float *inL, const float *inR, float *outL, float *outR, int n)
{
    const DelayParams *p = &d->p;
    const int tape = p->character == DC_TAPE;
    d->k_gl = tc(fm_maxf(p->glide, 0.005f), DR);
    d->k_hpa = 1.0f / (1.0f + TWO_PI * p->hp / DR);
    {   /* the resonant filter: TAPE darkens it a little; RESO 1 is a Q of about 12 */
        float fc = clampf(tape ? p->cutoff * 0.85f : p->cutoff, 40.0f, 0.45f * DR);
        float g = fm_tanf(PI * fc / DR), k = 2.0f - 1.92f * clampf(p->reso, 0.0f, 1.0f);
        /* BP: the centre's level lifted a little with RESO. LP, HP: the passband stays at 1 (the echoes don't die away,
         * Theo: FEEDBACK, ECHO RESO and DRIVE at 100 % cut them off), the peak at the cutoff (1/k unchecked: 12 at the top)
         * held to at most 0.5 + 0.85 RESO^0.7: a twin without resonance (k 2) and that much of the difference. Below about
         * RESO 60 % the filter is as it is. BP: the safety net sits lower with high RESO to hold a ring near the groove */
        d->k_pk = 1.25f * fm_powf(2.0f / k, 0.05f);          /* (BP's) */
        d->k_k = k; d->k_a1 = 1.0f / (1.0f + g * (g + k)); d->k_a2 = g * d->k_a1; d->k_a3 = g * d->k_a2;
        float top = 0.5f + 0.85f * fm_powf(clampf(p->reso, 0.0f, 1.0f), 0.7f), pk = 1.0f / k;
        d->k_eg = p->fmode != DF_BP && pk > top ? (top - 0.5f) / (pk - 0.5f) : 1.0f;
        d->k_b1 = 1.0f / (1.0f + g * (g + 2.0f)); d->k_b2 = g * d->k_b1; d->k_b3 = g * d->k_b2;
    }
    d->k_drv = 1.0f + 5.0f * clampf(p->drive + (tape ? 0.25f : 0.0f), 0.0f, 1.0f);
    {   /* AGE: a low-pass from 9 kHz (none) down to 600 Hz, and a little level, a pass. DROPOUT: up to ~3 a second */
        float a = clampf(p->age, 0.0f, 1.0f), dp = clampf(p->dropout, 0.0f, 1.0f);
        d->k_age = a > 0.0f ? 1.0f - fm_expf(-TWO_PI * 9000.0f * fm_exp2f(-3.9f * a) / DR) : 1.0f;   /* (to ~600 Hz) */
        d->k_agel = 1.0f - 0.12f * a;
        d->k_drop = dp * dp * (3.0f / DR);
    }
    {   /* WOBBLE, FLUTTER: as before up to 60 % (the power-on sound), then steeper: at the top about 40 and 25 cents */
        float w = clampf(p->tape, 0.0f, 1.0f), f = clampf(p->flutter, 0.0f, 1.0f);
        float wx = fm_maxf(w - 0.6f, 0.0f), fx = fm_maxf(f - 0.6f, 0.0f);
        d->k_wow = 40.0f * w + 1000.0f * wx * wx;
        d->k_flut = 2.5f * f + 31.25f * fx * fx;
    }
    {   /* COLOUR. CRUSH: 16 bits at 22 kHz down to 4 bits at 1.4 kHz. FOLD, HALO: as they are */
        float c = clampf(p->crush, 0.0f, 1.0f);
        d->k_crn = (int)(15.0f * c * c + 0.5f);
        d->k_crq = c > 0.0f ? fm_exp2f(15.0f - 11.0f * c) : 32768.0f;
        d->k_fold = clampf(p->fold, 0.0f, 1.0f); d->k_halo = 0.7f * clampf(p->halo, 0.0f, 1.0f);
    }
    phasor_set(&d->wow, 0.43f, DR); phasor_set(&d->flut, 6.7f, DR);
    if (d->purge == 2) {
        /* the pool emptied 8192 samples a block (16 KiB: no gap in the audio, about 25 ms for the FM-1's pool),
         * the lines muted meanwhile */
        int k = d->pool_n - d->purge_at < 8192 ? d->pool_n - d->purge_at : 8192;
        memset(d->pool + d->purge_at, 0, (unsigned)k * sizeof(int16_t));
        d->purge_at += k;
        if (d->purge_at >= d->pool_n) {
            for (int i = 0; i < LINES; i++) {
                Line *l = &d->ln[i];
                memset(&l->pa, 0, sizeof l->pa); memset(&l->pb, 0, sizeof l->pb); l->y = 0.0f;
                memset(l->ha, 0, sizeof l->ha); memset(l->hb, 0, sizeof l->hb);
            }
            d->purge_g = 1.0f; d->purge = 0;
        }
    }
    for (int i = 0; i < LINES; i++) {
        Line *l = &d->ln[i];
        const float at = EASE_AT * (p->fmode == DF_BP ? 1.0f - 0.3f * clampf(p->reso, 0.0f, 1.0f) : 1.0f);   /* (BP's high RESO sings louder: a lower net) */
        path_flush(&l->pa); path_flush(&l->pb);
        if (fm_fabsf(l->y) < 1e-15f) l->y = 0.0f;
        if (fm_fabsf(l->dg - 1.0f) < 1e-6f) l->dg = 1.0f;
        float ms = d->ease_sum[i] * (2.0f / (float)n), e = d->ease_ms[i];
        d->ease_sum[i] = 0.0f;
        e += (ms - e) * (ms > e ? (float)n / (0.8f * SR) : (float)n / (1.5f * SR));
        d->ease_ms[i] = e;
        d->hiss[i] = 0.0004f * fm_minf(1.0f, 250.0f * fm_sqrtf(ms));
        d->ease[i] = e > at * at ? at / fm_sqrtf(e) : 1.0f;
    }
    for (int i = 0; i + 1 < n; i += 2) {
        /* down to 22.05 kHz: a [1 2 1] / 4 low-pass and every other sample */
        float xl = 0.25f * (d->dec_l + 2.0f * inL[i] + inL[i + 1]);
        float xr = 0.25f * (d->dec_r + 2.0f * inR[i] + inR[i + 1]);
        d->dec_l = inL[i + 1]; d->dec_r = inR[i + 1];
        float ol, or_;
        tick(d, xl, xr, &ol, &or_);
        /* back up to 44.1 kHz: linear */
        outL[i] = 0.5f * (d->o_l + ol); outR[i] = 0.5f * (d->o_r + or_);
        outL[i + 1] = ol; outR[i + 1] = or_;
        d->o_l = ol; d->o_r = or_;
    }
}
