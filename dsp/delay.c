/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the echoes (delay.h). */
#include "delay.h"

#define SCALE   16384.0f            /* 1.0 in the buffer: room for the soft limit's 1.8 */
#define LIMIT   1.8f

void delay_init(Delay *d, int16_t *pool, int samples)
{
    memset(d, 0, sizeof *d);
    d->pool = pool; d->pool_n = samples / LINES * LINES;
    d->rng.s = 0x1234567u; d->purge_g = 1.0f;
    d->p = (DelayParams){ .time = 0.5f, .fb = 0.5f, .cutoff = 2400.0f, .wobble = 0.5f, .run = 1.0f };
    memset(pool, 0, (unsigned)d->pool_n * sizeof *pool);
    for (int i = 0; i < LINES; i++) { d->ln[i].buf = pool + i * (samples / LINES); d->ln[i].len = samples / LINES; d->ln[i].d = d->p.time * DR; }
}

void delay_purge(Delay *d) { if (!d->purge) d->purge = 1; }

/* cubic (Hermite) read at w - off, wrapping */
SW_INLINE float rd(const Line *l, float off)
{
    float pos = (float)l->w - off;
    if (pos < 0.0f) pos += (float)l->len;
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

/* one sample at 22.05 kHz */
SW_INLINE void tick(Delay *d, float inl, float inr, float *ol, float *or_)
{
    const float drv = 1.6f, idrv = 1.0f / 1.6f, slow = 1.0f - d->p.run;
    float y[LINES];
    phasor_tick(&d->wow); phasor_tick(&d->flut);
    for (int i = 0; i < LINES; i++) {
        Line *l = &d->ln[i];
        const float top = (float)(l->len - 8), tgt = clampf(d->p.time * DR, 64.0f, top - 1100.0f);
        if (slow > 0.0f) l->d = fm_minf(l->d + slow, top);    /* BRAKE: the heads fall behind, so the echoes slow and sink */
        else l->d += clampf((tgt - l->d) * d->k_gl, -0.5f, 0.5f);   /* (at most an octave up or down while it glides) */
        const float wob = i ? d->k_wow * d->wow.c + d->k_flut * d->flut.c : d->k_wow * d->wow.s + d->k_flut * d->flut.s;
        float x = rd(l, clampf(l->d + clampf(wob, -0.45f * l->d, 0.45f * l->d), 2.0f, top));
        float h = d->k_hpa * (l->hpy + x - l->hpx); l->hpx = x; l->hpy = h;
        l->l1 += (h - l->l1) * d->k_lp; l->l2 += (l->l1 - l->l2) * d->k_lp;
        y[i] = tanh_a(l->l2 * drv) * idrv;
        d->sum += y[i] * y[i];
    }
    /* each line's way back is the other's: a repeat crosses to the other side */
    const float in[LINES] = {inl, inr};
    for (int i = 0; i < LINES; i++) {
        Line *l = &d->ln[i];
        float wv = LIMIT * soft((in[i] + y[1 - i] * d->p.fb) * (1.0f / LIMIT));
        wv = (wv + d->hiss * rng_f(&d->rng)) * d->purge_g;
        l->buf[l->w] = (int16_t)clampf(wv * SCALE, -32767.0f, 32767.0f);
        if (++l->w >= l->len) l->w = 0;
    }
    *ol = y[0] * d->purge_g; *or_ = y[1] * d->purge_g;
    if (d->purge == 1) {                                /* fade out over ~40 ms, then empty the pool (delay_block) */
        d->purge_g -= 1.0f / (0.04f * DR);
        if (d->purge_g <= 0.0f) { d->purge_g = 0.0f; d->purge = 2; d->purge_at = 0; }
    }
}

SW_HOT void delay_block(Delay *d, const float *inL, const float *inR, float *outL, float *outR, int n)
{
    float w = clampf(d->p.wobble, 0.0f, 1.0f), wx = fm_maxf(w - 0.6f, 0.0f);
    d->k_gl = tc(0.35f, DR);
    d->k_hpa = 1.0f / (1.0f + TWO_PI * 120.0f / DR);
    d->k_lp = onepole(clampf(d->p.cutoff, 100.0f, 9000.0f), DR);
    d->k_wow = 40.0f * w + 1000.0f * wx * wx; d->k_flut = 2.0f * w;
    phasor_set(&d->wow, 0.43f, DR); phasor_set(&d->flut, 6.7f, DR);
    if (d->purge == 2) {                                /* emptied 8192 samples a block: no gap in the audio */
        int k = d->pool_n - d->purge_at < 8192 ? d->pool_n - d->purge_at : 8192;
        memset(d->pool + d->purge_at, 0, (unsigned)k * sizeof(int16_t));
        d->purge_at += k;
        if (d->purge_at >= d->pool_n) {
            for (int i = 0; i < LINES; i++) d->ln[i].hpx = d->ln[i].hpy = d->ln[i].l1 = d->ln[i].l2 = 0.0f;
            d->purge_g = 1.0f; d->purge = 0;
        }
    }
    d->hiss = 0.0004f * fm_minf(1.0f, 250.0f * fm_sqrtf(d->sum * (1.0f / (float)n))); d->sum = 0.0f;
    for (int i = 0; i < LINES; i++) {                   /* a state fading to nothing: 0 before it goes denormal (slow) */
        Line *l = &d->ln[i];
        if (fm_fabsf(l->hpy) < 1e-15f) l->hpy = 0.0f;
        if (fm_fabsf(l->l1) < 1e-15f) l->l1 = 0.0f;
        if (fm_fabsf(l->l2) < 1e-15f) l->l2 = 0.0f;
    }
    for (int i = 0; i + 1 < n; i += 2) {
        /* down to 22.05 kHz: a [1 2 1] / 4 low-pass and every other sample; back up: linear */
        float xl = 0.25f * (d->dec_l + 2.0f * inL[i] + inL[i + 1]), xr = 0.25f * (d->dec_r + 2.0f * inR[i] + inR[i + 1]), ol, or_;
        d->dec_l = inL[i + 1]; d->dec_r = inR[i + 1];
        tick(d, xl, xr, &ol, &or_);
        outL[i] = 0.5f * (d->o_l + ol); outR[i] = 0.5f * (d->o_r + or_);
        outL[i + 1] = ol; outR[i + 1] = or_;
        d->o_l = ol; d->o_r = or_;
    }
}
