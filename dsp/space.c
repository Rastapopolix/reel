/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: reverb, chorus, tape. */
#include "space.h"

/* ---- reverb ---- */

static const int AP_LEN[RV_AP] = {223, 167, 557, 379};
static const int LN_LEN[RV_LINES] = {1201, 1433, 1699, 1951};

static void reverb_config(Reverb *r)
{
    float s = 0.45f + 1.15f * clampf(r->p.size, 0.0f, 1.0f);
    if (r->p.type == RV_ROOM) s *= 0.55f;
    for (int i = 0; i < RV_LINES; i++) { r->ll[i] = clampf((float)LN_LEN[i] * s, 64.0f, RV_MAX - 2); }
    float as = r->p.type == RV_PLATE ? 1.0f : r->p.type == RV_ROOM ? 0.6f : 1.4f;
    for (int i = 0; i < RV_AP; i++) { r->apn[i] = clampf((float)AP_LEN[i] * as, 16.0f, RV_APMAX - 2); r->apw[i] %= r->apn[i]; }
    r->cfg_size = (int)(r->p.size * 100.0f); r->cfg_type = r->p.type;
}

SW_INLINE int16_t rv_put(float x) { return (int16_t)clampf(x * RV_ONE, -32767.0f, 32767.0f); }

void reverb_init(Reverb *r)
{
    memset(r, 0, sizeof *r);
    r->p = (ReverbParams){ .size = 0.6f, .decay = 3.0f, .damp = 4500.0f, .type = RV_PLATE };
    reverb_config(r);
}

SW_HOT void reverb_block(Reverb *r, const float *in, float *outL, float *outR, int n)
{
    if (r->cfg_size != (int)(r->p.size * 100.0f) || r->cfg_type != r->p.type) reverb_config(r);
    float g[RV_LINES];
    for (int i = 0; i < RV_LINES; i++) g[i] = fm_powf(10.0f, -3.0f * (float)r->ll[i] / (SR * fm_maxf(r->p.decay, 0.1f)));
    float da = onepole(r->p.damp, SR);
    float apg = r->p.type == RV_PLATE ? 0.7f : 0.6f;
    phasor_set(&r->mod, 0.7f, SR);
    int pre = r->p.type == RV_HALL ? 1100 : r->p.type == RV_PLATE ? 350 : 120;
    for (int s = 0; s < n; s++) {
        r->pre[r->prew] = rv_put(in[s]);
        int pi = r->prew - pre; if (pi < 0) pi += 2048;
        float x = (float)r->pre[pi] * (1.0f / RV_ONE);
        if (++r->prew >= 2048) r->prew = 0;
        for (int a = 0; a < RV_AP; a++) {                   /* diffusers: Schroeder all-passes */
            int16_t *b = r->ap[a];
            float d = (float)b[r->apw[a]] * (1.0f / RV_ONE);
            float v = x + apg * d;
            b[r->apw[a]] = rv_put(v);
            x = d - apg * v;
            if (++r->apw[a] >= r->apn[a]) r->apw[a] = 0;
        }
        /* the network: four lines, a Hadamard mix, damping in each */
        float mod = phasor_tick(&r->mod);
        float y[RV_LINES];
        for (int i = 0; i < RV_LINES; i++) {
            float off = (float)r->ll[i];
            if (i == 1) off -= 6.0f + 5.0f * mod;     /* one line moves: no metallic ring */
            float pos = (float)r->lw[i] - off; if (pos < 0) pos += (float)RV_MAX;
            int k = (int)pos; float t = pos - (float)k; int k1 = k + 1 >= RV_MAX ? 0 : k + 1;
            float v = lerpf((float)r->ln[i][k], (float)r->ln[i][k1], t) * (1.0f / RV_ONE);
            r->lp[i] += (v - r->lp[i]) * da;
            y[i] = r->lp[i] * g[i];
        }
        float h0 = 0.5f * (y[0] + y[1] + y[2] + y[3]), h1 = 0.5f * (y[0] - y[1] + y[2] - y[3]);
        float h2 = 0.5f * (y[0] + y[1] - y[2] - y[3]), h3 = 0.5f * (y[0] - y[1] - y[2] + y[3]);
        float h[RV_LINES] = {h0, h1, h2, h3};
        for (int i = 0; i < RV_LINES; i++) {
            r->ln[i][r->lw[i]] = rv_put(x + h[i]);
            if (++r->lw[i] >= RV_MAX) r->lw[i] = 0;
        }
        outL[s] += 0.6f * (y[0] + y[2]);
        outR[s] += 0.6f * (y[1] + y[3]);
    }
    for (int i = 0; i < RV_LINES; i++)                    /* (the damping's states, quiet lines: never left to denormals) */
        if (r->lp[i] < 1e-12f && r->lp[i] > -1e-12f) r->lp[i] = 0.0f;
}

/* ---- chorus ---- */

void chorus_init(Chorus *c)
{
    memset(c, 0, sizeof *c);
    c->p = (ChorusParams){ .rate = 0.35f, .depth = 0.5f, .mix = 0.0f };
}

SW_HOT void chorus_block(Chorus *c, float *L, float *R, int n)
{
    if (c->p.mix <= 0.0f) return;
    float base = 0.008f * SR, depth = 0.003f * SR * c->p.depth;
    phasor_set(&c->ph, c->p.rate, SR);
    for (int s = 0; s < n; s++) {
        c->b[0][c->w] = L[s]; c->b[1][c->w] = R[s];
        phasor_tick(&c->ph);
        const float lfo[2] = { c->ph.s, c->ph.c };   /* left and right a quarter turn apart */
        for (int ch = 0; ch < 2; ch++) {
            float off = base + depth * lfo[ch];
            float pos = (float)c->w - off; if (pos < 0) pos += CH_MAX;
            int k = (int)pos; float t = pos - (float)k; int k1 = k + 1 >= CH_MAX ? 0 : k + 1;
            float wet = lerpf(c->b[ch][k], c->b[ch][k1], t);
            float *x = ch ? R : L;
            x[s] = lerpf(x[s], wet, 0.5f * c->p.mix) * (1.0f + 0.2f * c->p.mix);
        }
        if (++c->w >= CH_MAX) c->w = 0;
    }
}

/* ---- tape and the limiter ---- */

void tape_init(Tape *t)
{
    memset(t, 0, sizeof *t);
    t->p = (TapeParams){ .drive = 0.2f, .wow = 0.2f, .flutter = 0.2f, .hiss = 0.0f };
    t->rng.s = 0xC0FFEEu;
}

SW_HOT void tape_block(Tape *t, float *L, float *R, int n)
{
    float base = 0.004f * SR;
    float wd = 0.0016f * SR * t->p.wow, fd = 0.00012f * SR * t->p.flutter;
    float g = 1.0f + 3.0f * t->p.drive, norm = 1.0f / tanh_a(g * 0.7f) * 0.7f;
    float hiss = 0.006f * t->p.hiss;
    float hpa = onepole(400.0f, SR), lpa = onepole(7000.0f, SR);
    phasor_set(&t->wow, 0.55f, SR); phasor_set(&t->flut, 7.3f, SR);
    for (int s = 0; s < n; s++) {
        t->b[0][t->w] = L[s]; t->b[1][t->w] = R[s];
        float off = base + wd * phasor_tick(&t->wow) + fd * phasor_tick(&t->flut);
        float pos = (float)t->w - off; if (pos < 0) pos += TP_MAX;
        int k = (int)pos; float fr = pos - (float)k; int k1 = k + 1 >= TP_MAX ? 0 : k + 1;
        float out[2];
        for (int ch = 0; ch < 2; ch++) {
            float x = lerpf(t->b[ch][k], t->b[ch][k1], fr);
            x = tanh_a(x * g) * norm;                         /* saturation */
            if (hiss > 0.0f) {                                /* hiss: white noise, band-limited */
                float nz = rng_f(&t->rng);
                t->lp[ch] += (nz - t->lp[ch]) * lpa;
                t->hp[ch] += (t->lp[ch] - t->hp[ch]) * hpa;
                x += (t->lp[ch] - t->hp[ch]) * hiss * 4.0f;
            }
            out[ch] = x;
        }
        if (t->p.crackle > 0.0f) {
            /* CRACKLE: sparse clicks of random size, a little dull, mostly in the middle */
            float r = 0.5f + 0.5f * rng_f(&t->rng);
            if (r < t->p.crackle * 0.0012f) t->ck = rng_f(&t->rng) * (0.02f + 0.1f * (0.5f + 0.5f * rng_f(&t->rng)));
            else t->ck *= 0.6f;
            for (int ch = 0; ch < 2; ch++) {
                t->ckf[ch] += (t->ck * (ch ? 0.8f : 1.0f) - t->ckf[ch]) * 0.5f;
                out[ch] += t->ckf[ch];
            }
        }
        if (++t->w >= TP_MAX) t->w = 0;
        /* the limiter: -1 dBFS, fast attack, slow release, then a soft clip for what slips through */
        float pk = fm_maxf(fm_fabsf(out[0]), fm_fabsf(out[1]));
        t->env = pk > t->env ? pk : t->env + (pk - t->env) * 0.0002f;
        float gl = t->env > 0.89f ? 0.89f / t->env : 1.0f;
        L[s] = 0.95f * soft(out[0] * gl / 0.95f);
        R[s] = 0.95f * soft(out[1] * gl / 0.95f);
    }
}
