/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: reverb, chorus, tape. */
#include "space.h"

/* ---- reverb ---- */

static const int AP_LEN[RV_AP] = {223, 167, 557, 379};
static const int LN_LEN[RV_LINES] = {1201, 1433, 1699, 1951};

/* ---- SPRING ---- */

#define SP_MAX 2048                                     /* the loop's memory (a power of two) */
#define SP_LEN 1543                                     /* the loop: 35 ms */
#define SP_TAP 611                                      /* the right channel's tap, earlier in the loop */
#define SP_AP 12                                        /* the chain's all-passes ... */
#define SP_K 3                                          /* ... each stretched over 3 samples: the chirp */
#define SP_ONE 8192.0f
static int16_t sp_line[SP_MAX] SW_POOL;
static float sp_ap[SP_AP][SP_K] SW_POOL;

static void spring_clear(Spring *s)
{
    for (int i = 0; i < SP_MAX; i++) sp_line[i] = 0;
    for (int k = 0; k < SP_AP; k++) for (int j = 0; j < SP_K; j++) sp_ap[k][j] = 0.0f;
    s->hp = s->lp = s->pk = 0.0f; s->w = s->apw = s->on = s->quiet = 0;
}
void spring_init(Spring *s) { spring_clear(s); s->amt = 0.0f; s->decay = 3.0f; }

SW_HOT void spring_block(Spring *s, const float *in, float *L, float *R, float *rv, int n)
{
    int fed = 0;
    for (int i = 0; i < n; i++) if (in[i] != 0.0f) { fed = 1; break; }
    if (!s->on) { if (!fed || s->amt <= 0.0f) return; s->on = 1; s->quiet = 0; }
    const float fb = fm_powf(10.0f, -3.0f * (float)SP_LEN / (SR * fm_maxf(s->decay, 0.5f)));
    const float hk = onepole(300.0f, SR), lk = onepole(3800.0f, SR), a = 0.6f, amt = s->amt;
    float pk = 0.0f;
    for (int i = 0; i < n; i++) {
        float x = in[i] * amt;
        s->hp += hk * (x - s->hp); x -= s->hp;
        int r = (s->w - SP_LEN) & (SP_MAX - 1), t = (s->w - SP_TAP) & (SP_MAX - 1);
        s->lp += lk * ((float)sp_line[r] * (1.0f / SP_ONE) - s->lp);
        float u = x + fb * s->lp;
        for (int k = 0; k < SP_AP; k++) {               /* the dispersion: each pass smeared a little more */
            float d = sp_ap[k][s->apw], v = u + a * d;
            sp_ap[k][s->apw] = v; u = d - a * v;
        }
        if (++s->apw >= SP_K) s->apw = 0;
        sp_line[s->w] = (int16_t)clampf(u * SP_ONE, -32767.0f, 32767.0f);
        s->w = (s->w + 1) & (SP_MAX - 1);
        float yl = u, yr = (float)sp_line[t] * (1.0f / SP_ONE);
        L[i] += 1.5f * yl; R[i] += 1.5f * yr; rv[i] += 0.2f * (yl + yr);
        float m = fm_fabsf(yl); if (m > pk) pk = m;
    }
    s->pk = pk;
    if (fed || pk > 2e-4f) s->quiet = 0;
    else if (++s->quiet > 40) spring_clear(s);           /* (rung out: -74 dB for 40 blocks) idle, cleared for the next */
}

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

void reverb_ready(Reverb *r)                             /* a new SIZE or TYPE set up now, on CPU0 (from flash), before CPU1 runs it */
{
    if (r->cfg_size != (int)(r->p.size * 100.0f) || r->cfg_type != r->p.type) reverb_config(r);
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

/* SURFACE: crackle and hiss from recordings, 22.05 kHz, read at half speed. A grain: a sine window SF_WIN output samples
 * long (0.74 s); two a channel, half a window apart, so their power adds to a constant; each starts at a random place */
#include "surface_samples.h"
#define SF_WIN 32768u
#define SF_HALF (SF_WIN / 2u)
#define SF_GRAIN (SF_WIN / 2u)                               /* (in the recording's samples) */
_Static_assert(SF_CR_LEN > SF_GRAIN + 2u && SF_HS_LEN > SF_GRAIN + 2u, "a grain fits the recordings");
static const float SF_SIN[65] = {                            /* sin(pi x), x 0 .. 1 in 64ths */
    0.0000f, 0.0491f, 0.0980f, 0.1467f, 0.1951f, 0.2430f, 0.2903f, 0.3369f, 0.3827f, 0.4276f, 0.4714f, 0.5141f, 0.5556f, 0.5957f, 0.6344f, 0.6716f,
    0.7071f, 0.7410f, 0.7730f, 0.8032f, 0.8315f, 0.8577f, 0.8819f, 0.9040f, 0.9239f, 0.9415f, 0.9569f, 0.9700f, 0.9808f, 0.9892f, 0.9952f, 0.9988f,
    1.0000f, 0.9988f, 0.9952f, 0.9892f, 0.9808f, 0.9700f, 0.9569f, 0.9415f, 0.9239f, 0.9040f, 0.8819f, 0.8577f, 0.8315f, 0.8032f, 0.7730f, 0.7410f,
    0.7071f, 0.6716f, 0.6344f, 0.5957f, 0.5556f, 0.5141f, 0.4714f, 0.4276f, 0.3827f, 0.3369f, 0.2903f, 0.2430f, 0.1951f, 0.1467f, 0.0980f, 0.0491f, 0.0000f};
SW_INLINE float sf_read(const uint8_t *d, uint32_t t)        /* t: output samples into the grain (half speed: lerp) */
{
    uint32_t i = t >> 1;
    float a = (float)SF_LUT[d[i]];
    return t & 1u ? 0.5f * (a + (float)SF_LUT[d[i + 1u]]) : a;
}
SW_INLINE float sf_win(uint32_t t)
{
    uint32_t i = t >> 9; float f = (float)(t & 511u) * (1.0f / 512.0f);
    return SF_SIN[i] + f * (SF_SIN[i + 1] - SF_SIN[i]);
}
static float sf_sample(Tape *t, int ch, float cg, float hg)  /* one channel's crackle and hiss now */
{
    float y = 0.0f;
    for (int g = 0; g < 2; g++) {
        uint32_t u = t->sf_t[ch][g];
        if (u == 0u) {                                       /* a new grain: a new place (the crackle: a record too) */
            t->sf_src[ch][g] = (uint8_t)((rng_u(&t->rng) >> 8) % SF_CRACKLES);
            t->sf_at[0][ch][g] = (rng_u(&t->rng) >> 8) % (SF_CR_LEN - SF_GRAIN - 2u);
            t->sf_at[1][ch][g] = (rng_u(&t->rng) >> 8) % (SF_HS_LEN - SF_GRAIN - 2u);
        }
        float w = sf_win(u);
        if (cg > 0.0f) y += cg * w * sf_read(SF_CRACKLE[t->sf_src[ch][g]] + t->sf_at[0][ch][g], u);
        if (hg > 0.0f) y += hg * w * sf_read(SF_HISS + t->sf_at[1][ch][g], u);
        t->sf_t[ch][g] = u + 1u >= SF_WIN ? 0u : u + 1u;
    }
    return y;
}

/* SURFACE a block at a time, from RAM code (sf_sample's per-sample calls out to flash cost the FM-1 about 11 % of each
 * block, Theo's probe): the window's gain as a straight line through the block (it spans 32768 samples), the half-speed
 * reading in pairs (each byte read once), the mu-law table in RAM. Grains begin only at a block's start, so this needs
 * a grain's place on a multiple of the block: tape_block falls back to sf_sample otherwise */
static int16_t sf_lut[256] SW_POOL;                      /* (SF_LUT, copied into RAM by tape_init) */
SW_INLINE void sf_block(Tape *t, int ch, float cg, float hg, float *y, int n)
{
    for (int s = 0; s < n; s++) y[s] = 0.0f;
    for (int g = 0; g < 2; g++) {
        uint32_t u = t->sf_t[ch][g];
        if (u == 0u) {                                       /* a new grain: a new place (the crackle: a record too) */
            t->sf_src[ch][g] = (uint8_t)((rng_u(&t->rng) >> 8) % SF_CRACKLES);
            t->sf_at[0][ch][g] = (rng_u(&t->rng) >> 8) % (SF_CR_LEN - SF_GRAIN - 2u);
            t->sf_at[1][ch][g] = (rng_u(&t->rng) >> 8) % (SF_HS_LEN - SF_GRAIN - 2u);
        }
        float w0 = sf_win(u), dw = (sf_win(u + (uint32_t)n < SF_WIN ? u + (uint32_t)n : SF_WIN) - w0) / (float)n;
        const uint8_t *pc = SF_CRACKLE[t->sf_src[ch][g]] + t->sf_at[0][ch][g] + (u >> 1);
        const uint8_t *ph = SF_HISS + t->sf_at[1][ch][g] + (u >> 1);
        float c0 = cg > 0.0f ? (float)sf_lut[pc[0]] : 0.0f, h0 = hg > 0.0f ? (float)sf_lut[ph[0]] : 0.0f;
        for (int s = 0; s < n; s += 2) {                     /* (a recording's sample, then halfway to the next) */
            float c1 = 0.0f, h1 = 0.0f, w = w0 + dw * (float)s;
            if (cg > 0.0f) c1 = (float)sf_lut[pc[(s >> 1) + 1]];
            if (hg > 0.0f) h1 = (float)sf_lut[ph[(s >> 1) + 1]];
            float a = cg * c0 + hg * h0, b = cg * c1 + hg * h1;
            y[s] += w * a;
            y[s + 1] += (w + dw) * 0.5f * (a + b);
            c0 = c1; h0 = h1;
        }
        t->sf_t[ch][g] = u + (uint32_t)n >= SF_WIN ? 0u : u + (uint32_t)n;
    }
}

void tape_init(Tape *t)
{
    for (int i = 0; i < 256; i++) sf_lut[i] = SF_LUT[i];
    memset(t, 0, sizeof *t);
    t->p = (TapeParams){ .drive = 0.2f, .wow = 0.2f, .flutter = 0.2f, .hiss = 0.0f, .rev_hz = -1.0f, .turn = 1.0f };
    t->rng.s = 0xC0FFEEu;
    for (int ch = 0; ch < 2; ch++) { t->sf_t[ch][0] = 0; t->sf_t[ch][1] = SF_HALF; }   /* (the two grains half a window apart) */
}

SW_HOT void tape_block(Tape *t, float *L, float *R, int n)
{
    float base = 0.004f * SR;
    float wd = 0.0016f * SR * t->p.wow, fd = 0.00012f * SR * t->p.flutter;
    float g = 1.0f + 3.0f * t->p.drive, norm = 1.0f / tanh_a(g * 0.7f) * 0.7f;
    /* SURFACE: the recordings are at -14 dBFS RMS: CRACKLE full about -40 dB, HISS full -41 dB (as the noise it replaces) */
    float cg = 0.0715f / 32767.0f * t->p.crackle * clampf(t->p.turn, 0.0f, 1.0f), hg = 0.05f / 32767.0f * t->p.hiss;
    /* WARP: once a turn of the record, so it slows with it and stands still with it (a warp is in the vinyl) */
    phasor_set(&t->wow, t->p.rev_hz >= 0.0f ? fm_minf(t->p.rev_hz, 4.0f) : 0.55f, SR); phasor_set(&t->flut, 7.3f, SR);
    if (t->p.tick != t->tick_seen) { t->tick_seen = t->p.tick; t->tk = 1.0f; }   /* the needle over a place */
    static float sfy[2][64] SW_POOL;                    /* (SURFACE this block, a channel each: written before read) */
    int sfb = (cg > 0.0f || hg > 0.0f) && n <= 64 && !(n & 1) && SF_WIN % (uint32_t)n == 0u
              && t->sf_t[0][0] % (uint32_t)n == 0u && t->sf_t[0][1] % (uint32_t)n == 0u && t->sf_t[1][0] % (uint32_t)n == 0u && t->sf_t[1][1] % (uint32_t)n == 0u;
    if (sfb) { sf_block(t, 0, cg, hg, sfy[0], n); sf_block(t, 1, cg, hg, sfy[1], n); }
    for (int s = 0; s < n; s++) {
        t->b[0][t->w] = L[s]; t->b[1][t->w] = R[s];
        float off = base + wd * phasor_tick(&t->wow) + fd * phasor_tick(&t->flut);
        float pos = (float)t->w - off; if (pos < 0) pos += TP_MAX;
        int k = (int)pos; float fr = pos - (float)k; int k1 = k + 1 >= TP_MAX ? 0 : k + 1;
        float out[2];
        for (int ch = 0; ch < 2; ch++) {
            float x = lerpf(t->b[ch][k], t->b[ch][k1], fr);
            x = tanh_a(x * g) * norm;                         /* saturation */
            if (sfb) x += sfy[ch][s];                         /* SURFACE: crackle and hiss (the block's) */
            else if (cg > 0.0f || hg > 0.0f) x += sf_sample(t, ch, cg, hg);   /* (an odd block: sample by sample) */
            out[ch] = x;
        }
        if (t->tk > 1e-4f) {                                  /* the tick: a 2 ms burst, about -45 dB */
            float c = 0.006f * t->tk * rng_f(&t->rng);
            out[0] += c; out[1] += c;
            t->tk *= 0.989f;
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
