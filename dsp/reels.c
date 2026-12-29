/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the voices (reels.h). */
#include "reels.h"

#define RL_GAIN 0.034f
/* each sound's level, so a change of SOUND keeps the loudness (measured by tests/level_test.c) */
static const float RS_GAIN[RS_COUNT] = {1.0f, 0.52f, 0.51f, 1.19f, 0.77f, 0.53f, 0.98f};
static const float RS_OPEN[RS_SOUNDS] = {1.0f, 4.0f, 4.0f, 1.0f, 3.0f, 5.0f, 1.5f, 10.0f};   /* how much further open TONE is */

void reels_init(Reels *r)
{
    int k;
    memset(r, 0, sizeof *r);
    r->cap = 28; r->run = 1.0f; r->sway.hz = 0.05f;
    for (k = 0; k < RL_BUSES; k++)
        r->b[k] = (RlBus){ .level = 0.8f, .pan = 0.0f, .cut = 870.0f, .att = 0.6f, .rel = 2.5f, .echo = 0.3f, .rev = 0.5f, .sound = RS_PAD, .rate = 1.0f };
    r->drums = (DrumSet){ .kk = KK_DUB, .sn = SN_RIM, .pc = PC_WOOD, .level = {0.9f, 0.6f, 0.35f, 0.45f}, .send = {0.0f, 1.0f, 1.0f, 1.0f} };
    r->drng[0].s = 0x6C078965u; r->drng[1].s = 0x1B873593u;
}

static int rl_start(Reels *r, int bus, float note, float vel, int hold, float bright, int key)
{
    int k, on = 0, free_k = -1, quiet = -1, tail = -1;
    for (k = 0; k < RL_V; k++) {                          /* (a note taken quickly counts no more: it is going) */
        RlVoice *v = &r->v[k];
        if (v->gate > 0.0f) { on++; if (quiet < 0 || v->env * v->vel < r->v[quiet].env * r->v[quiet].vel) quiet = k; }
        else if (v->env <= 0.0f) { if (free_k < 0) free_k = k; }
        else if (!v->quick) { on++; if (tail < 0 || v->env * v->vel < r->v[tail].env * r->v[tail].vel) tail = k; }
    }
    if (on >= r->cap) {                                   /* over the cap (tails count: they cost the same): the quietest tail
                                                           * goes, quickly, else the quietest held note */
        int t = tail >= 0 ? tail : quiet;
        if (t >= 0) { r->v[t].gate = 0.0f; r->v[t].hold = 0; r->v[t].quick = 1; }
    }
    if (free_k < 0) free_k = tail >= 0 ? tail : quiet;    /* (no room left at all: the quietest tail's place) */
    if (free_k < 0) return -1;
    RlVoice *v = &r->v[free_k];
    v->bus = (uint8_t)(bus >= 0 && bus < RL_BUSES ? bus : 0);
    v->snd = (uint8_t)(r->b[v->bus].sound >= 0 && r->b[v->bus].sound < RS_COUNT ? r->b[v->bus].sound : RS_PAD);
    v->note = note; v->vel = vel * RS_GAIN[v->snd]; v->gate = 1.0f; v->quick = 0; v->idx = 1.0f;
    v->br = bright < 0.0f ? 0.0f : bright > 1.0f ? 1.0f : bright;
    v->dk = 0.0f; v->d[0] = v->d[1] = 0.0f;               /* (nor its own low-pass) */
    v->wd = 0.0f; v->wph = 0.37f * (float)free_k;         /* (no wow unless its reel is worn: the caller sets wd) */
    v->hold = hold; v->key = (uint8_t)key;
    v->ph[0] = 0.13f * (float)free_k; v->ph[0] -= (float)(int)v->ph[0]; v->ph[1] = 1.0f - v->ph[0];   /* (apart: no phasing at the start) */
    if (v->env <= 0.0f) { v->env = 0.0f; v->f[0] = v->f[1] = 0.0f; }
    return free_k;
}
int reels_note(Reels *r, int bus, float note, float vel, float hold_s, float bright)
{
    return rl_start(r, bus, note, vel, (int)(hold_s * DR), bright, 0);
}
int reels_key(Reels *r, int bus, float note, float vel, int key) { return rl_start(r, bus, note, vel, RL_HELD, 1.0f, key); }
void reels_drum(Reels *r, int bus, int voice, float vel, float semis)
{
    if (bus < 0 || bus >= RL_REELS_N) return;
    drums_hit(&r->kit[bus], &r->drums, voice, vel, r->drt[bus] * (semis == 0.0f ? 1.0f : fm_exp2f(semis * (1.0f / 12.0f))));
}
void reels_key_off(Reels *r, int key)
{
    for (int k = 0; k < RL_V; k++) if (r->v[k].key && (!key || r->v[k].key == key)) { r->v[k].gate = 0.0f; r->v[k].hold = 0; r->v[k].key = 0; }
}
void reels_off(Reels *r, uint32_t buses)
{
    for (int k = 0; k < RL_V; k++) if ((buses >> r->v[k].bus) & 1u) { r->v[k].gate = 0.0f; r->v[k].hold = 0; r->v[k].key = 0; }
}

SW_INLINE float rl_saw(float ph, float dt)               /* a saw, its jump smoothed (polyBLEP) */
{
    float s = 2.0f * ph - 1.0f;
    if (ph < dt) { float t = ph / dt; s -= t + t - t * t - 1.0f; }
    else if (ph > 1.0f - dt) { float t = (ph - 1.0f) / dt; s -= t * t + t + t + 1.0f; }
    return s;
}
SW_INLINE float rl_sin(float ph)                          /* a sine from a phase 0..1 (a parabola, smoothed: -40 dB) */
{
    float x = ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph;      /* triangle -1..1 */
    return x * (1.5f - 0.5f * x * x);                     /* (cubic: close to a sine) */
}
SW_INLINE float rl_wrap(float p) { return p >= 1.0f ? p - 1.0f : p; }

SW_HOT void reels_prep(Reels *r)
{
    int k, on = 0;
    float deck;
    r->n_act = 0; r->done[0] = r->done[1] = 0;
    {   /* the deck's pitch: there in about a third of a second */
        float d = r->bend - r->bend_now;
        r->bend_now = fm_fabsf(d) < 0.001f ? r->bend : r->bend_now + d * (float)BLOCK / (0.12f * SR);
    }
    deck = r->run * (r->bend_now == 0.0f ? 1.0f : fm_exp2f(r->bend_now * (1.0f / 12.0f)));
    r->sway.ph += r->sway.hz * (float)BLOCK / SR;
    if (r->sway.ph >= 1.0f) r->sway.ph -= 1.0f;
    {   /* over the cap (it came down while full): the quietest go quickly, tails first, till no more than it are left */
        int over = 0;
        for (k = 0; k < RL_V; k++) { RlVoice *v = &r->v[k]; if (v->gate > 0.0f || (v->env > 0.0f && !v->quick)) over++; }
        over -= r->cap;
        while (over-- > 0) {
            int t = -1, t_held = 1;
            for (k = 0; k < RL_V; k++) {
                RlVoice *v = &r->v[k];
                int held = v->gate > 0.0f;
                if (!held && (v->env <= 0.0f || v->quick)) continue;
                if (t < 0 || held < t_held || (held == t_held && v->env * v->vel < r->v[t].env * r->v[t].vel)) { t = k; t_held = held; }
            }
            if (t < 0) break;
            r->v[t].gate = 0.0f; r->v[t].hold = 0; r->v[t].quick = 1;
        }
    }
    float sv[RL_BUSES];                                   /* SWAY on each bus, -depth .. depth (the pulse keeps still) */
    for (k = 0; k < RL_BUSES; k++) {
        float p = r->sway.ph + (k < 6 ? r->sway.spread * (float)k * (1.0f / 6.0f) : 0.0f);
        sv[k] = r->sway.depth > 0.0f && k != RB_PULSE ? r->sway.depth * fm_sinf(TWO_PI * (p - (float)(int)p)) : 0.0f;
    }
    for (k = 0; k < RL_V; k++) {
        RlVoice *v = &r->v[k];
        if (v->gate <= 0.0f && v->env <= 0.0f) continue;
        r->act[r->n_act++] = k; on++;
        float f = mtof(v->note + (r->sway.dest == SW_PITCH ? 0.5f * sv[v->bus] : 0.0f)) * (v->bus < 6 ? deck : r->run);
        if (v->wd > 0.0f) {                               /* WOW: a worn tape's pitch wavering as the note holds, a slow sway and a
                                                           * faster flutter on it (a block at a time: inaudible steps) */
            v->wph += 6.2831853f * 0.45f * (float)(2 * RL_HALF) / SR;
            if (v->wph > 6.2831853f) v->wph -= 6.2831853f;
            f *= 1.0f + 0.0578f * v->wd * (fm_sinf(v->wph) + 0.25f * fm_sinf(9.3f * v->wph));
        }
        const int snd = v->snd;
        f *= 1.0f / DR;
        if (snd == RS_PAD || snd == RS_FILTER) { v->inc[0] = f * 1.0035f; v->inc[1] = f * 0.9965f; }
        else { v->inc[0] = f; v->inc[1] = f * (snd == RS_FM ? 2.0f : snd == RS_BELL ? 3.51f : snd == RS_REED ? 1.002f : 1.0f); }
        if (v->inc[1] > 0.45f || v->inc[0] > 0.45f) v->inc[0] = v->inc[1] = 0.0f;
    }
    r->sounding = on;
    for (k = 0, r->dr_any = 0; k < RL_REELS_N; k++) {
        r->drt[k] = r->b[k].rate * deck;
        r->dr_on[k] = (uint8_t)(drums_on(&r->kit[k]) != 0); r->dr_any |= r->dr_on[k]; r->dr_dx[k] = 0;
    }
    if (!on && !r->dr_any) return;
    r->kidx = tc(1.2f, DR); r->kq = tc(0.08f, DR);
    for (k = 0; k < RL_BUSES; k++) {
        const RlBus *b = &r->b[k];
        float lev = b->level, pan = b->pan, cut = b->cut * RS_OPEN[b->sound < RS_SOUNDS ? b->sound : 0], echo = b->echo, s = sv[k];
        if (r->sway.dest == SW_TONE) cut *= fm_exp2f(2.0f * s);
        else if (r->sway.dest == SW_LEVEL) lev *= 1.0f - 0.45f * (r->sway.depth - s) * (k == RB_PULSE ? 0.0f : 1.0f);
        else if (r->sway.dest == SW_PAN) pan += s;
        else if (r->sway.dest == SW_ECHO) echo = clampf(echo + 0.6f * s, 0.0f, 1.0f);
        pan = clampf(pan, -1.0f, 1.0f);
        r->ka[k] = tc(b->att, DR); r->kr[k] = tc(b->rel, DR);
        r->kf[k] = onepole(clampf(cut, 40.0f, 9000.0f), DR);
        r->tl[k] = RL_GAIN * lev * (pan > 0.0f ? 1.0f - pan : 1.0f);   /* (the middle: both full) */
        r->tr[k] = RL_GAIN * lev * (pan < 0.0f ? 1.0f + pan : 1.0f);
        r->se[k] = echo; r->sr[k] = b->rev;
    }
}

/* one voice's block, its state in registers: the envelope, then the sound (one loop a sound: no choosing each sample) */
#define RL_ENV()                                                                                            \
    if (gate > 0.0f && --hold <= 0) gate = 0.0f;                                                            \
    if (gate > env) env += (gate - env) * ka; else env += (gate - 0.02f - env) * kr;                       \
    if (env <= 0.0f) { env = 0.0f; break; }                                                                 \
    const float e = env * vel;

SW_HOT void reels_voices(Reels *r, int part, int parts)
{
    const float kidx = r->kidx;
    int j, q;
    for (q = 0; q < RL_BUSES; q++) r->on[part][q] = 0;
    for (q = 0; q < r->n_act; q++) {
        int k = r->act[q];
        if (k % parts != part) continue;
        RlVoice *v = &r->v[k];
        const int snd = v->snd, bus = v->bus;
        float *A = r->l[part][bus], *B = r->r[part][bus], own[2][RL_HALF];
        if (!r->on[part][bus]) { r->on[part][bus] = 1; for (j = 0; j < RL_HALF; j++) A[j] = B[j] = 0.0f; }
        if (v->dk > 0.0f) { A = own[0]; B = own[1]; for (j = 0; j < RL_HALF; j++) A[j] = B[j] = 0.0f; }   /* (made apart, darkened, then added) */
        float env = v->env, gate = v->gate, vel = v->vel, p0 = v->ph[0], p1 = v->ph[1];
        const float i0 = v->inc[0], i1 = v->inc[1], ka = r->ka[bus], kr = v->quick ? r->kq : r->kr[bus];
        int hold = v->hold;
        if (snd == RS_SINE) {
            for (j = 0; j < RL_HALF; j++) {
                RL_ENV();
                float s0 = e * rl_sin(p0); p0 = rl_wrap(p0 + i0);
                A[j] += s0; B[j] += s0;
            }
        } else if (snd == RS_FM || snd == RS_BELL) {      /* two sines; BELL's modulator off the harmonics, its ring falling to a tone */
            float idx = v->idx;
            const float mi = (snd == RS_BELL ? 0.6f : 0.35f) * v->br, lo = snd == RS_BELL ? 0.05f : 0.15f;   /* (worn: duller) */
            for (j = 0; j < RL_HALF; j++) {
                RL_ENV();
                float p = p0 + mi * idx * rl_sin(p1); p -= (float)(int)(p + 1.0f) - 1.0f;
                float s0 = e * rl_sin(p);
                p0 = rl_wrap(p0 + i0); p1 += i1; p1 -= (float)(int)p1;
                idx += (lo - idx) * kidx;
                A[j] += s0; B[j] += s0;
            }
            v->idx = idx;
        } else if (snd == RS_ORGAN) {                     /* three pipes: the note, its octave, the fifth above that */
            for (j = 0; j < RL_HALF; j++) {
                RL_ENV();
                float a = p0 + p0, b = a + p0; a = rl_wrap(a); b -= (float)(int)b;
                float s0 = 0.6f * rl_sin(p0), s1 = 0.3f * rl_sin(a), s2 = 0.2f * rl_sin(b);
                p0 = rl_wrap(p0 + i0);
                A[j] += e * (s0 + s1 + 0.4f * s2); B[j] += e * (s0 + 0.5f * s1 + s2);
            }
        } else if (snd == RS_REED) {                      /* a hollow pulse, its width breathing (two saws a hair apart in pitch) */
            for (j = 0; j < RL_HALF; j++) {
                RL_ENV();
                float s0 = 0.5f * e * (rl_saw(p0, i0) - rl_saw(p1, i1));
                p0 = rl_wrap(p0 + i0); p1 = rl_wrap(p1 + i1);
                A[j] += s0; B[j] += s0;
            }
        } else if (snd == RS_FILTER) {                    /* each note its own low-pass, opening with the note's level */
            float f0 = v->f[0], f1 = v->f[1];
            const float kw = r->kf[bus] * (0.25f + 0.75f * v->br); /* (worn: the filter lower) */
            for (j = 0; j < RL_HALF; j++) {
                RL_ENV();
                float s0 = rl_saw(p0, i0), s1 = rl_saw(p1, i1);
                p0 = rl_wrap(p0 + i0); p1 = rl_wrap(p1 + i1);
                float kf = kw * (0.4f + 0.6f * env), x = 0.5f * (s0 + s1);
                f0 += (x - f0) * kf; f1 += (f0 - f1) * kf;
                x = e * f1;
                A[j] += x; B[j] += x;
            }
            v->f[0] = f0; v->f[1] = f1;
        } else {                                          /* PAD: two detuned saws, one to each side more */
            for (j = 0; j < RL_HALF; j++) {
                RL_ENV();
                float s0 = e * rl_saw(p0, i0), s1 = e * rl_saw(p1, i1);
                p0 = rl_wrap(p0 + i0); p1 = rl_wrap(p1 + i1);
                A[j] += 0.7f * s0 + 0.3f * s1; B[j] += 0.3f * s0 + 0.7f * s1;
            }
        }
        if (v->dk > 0.0f) {
            float *a = r->l[part][bus], *b = r->r[part][bus], d0 = v->d[0], d1 = v->d[1];
            const float kd = v->dk;
            for (j = 0; j < RL_HALF; j++) { d0 += (A[j] - d0) * kd; d1 += (B[j] - d1) * kd; a[j] += d0; b[j] += d1; }
            v->d[0] = d0; v->d[1] = d1;
        }
        v->env = env; v->gate = gate; v->hold = hold; v->ph[0] = p0; v->ph[1] = p1;
        if (gate <= 0.0f) v->key = 0;
    }
    for (q = 0; q < RL_REELS_N; q++) {                    /* the drums: a reel's kit is one core's */
        float *A = r->l[part][q], *B = r->r[part][q], *X = r->dx[q];
        if (!r->dr_on[q] || q % parts != part) continue;
        if (!r->on[part][q]) { r->on[part][q] = 1; for (j = 0; j < RL_HALF; j++) A[j] = B[j] = 0.0f; }
        for (j = 0; j < RL_HALF; j++) X[j] = 0.0f;
        drums_block(&r->kit[q], &r->drng[part], r->drt[q], A, B, X, RL_HALF);
        r->dr_dx[q] = 1;
    }
    r->done[part] = 1;
}
#undef RL_ENV

SW_HOT void reels_mix(Reels *r, float *L, float *R, float *eL, float *eR, float *rv, int n)
{
    int i, j, k;
    float m[5][RL_HALF];
    if (!r->sounding && !r->dr_any) {
        for (k = 0; k < RL_REELS_N; k++) r->dlp[k][0] = r->dlp[k][1] = 0.0f;
        for (k = 0; k < 5; k++) r->y[k] = 0.0f;
        for (k = 0; k < RL_BUSES; k++) { r->g[k][0] = r->g[k][1] = 0.0f; for (j = 0; j < 4; j++) r->lp[k][j] = 0.0f; }
        return;
    }
    for (j = 0; j < RL_HALF; j++) m[0][j] = m[1][j] = m[2][j] = m[3][j] = m[4][j] = 0.0f;
    for (k = 0; k < RL_BUSES; k++) {
        const int d0 = r->done[0] && r->on[0][k], d1 = r->done[1] && r->on[1][k];
        float *s = r->lp[k], gl = r->g[k][0], gr = r->g[k][1];
        if (!d0 && !d1) { s[0] = s[1] = s[2] = s[3] = 0.0f; r->g[k][0] = r->tl[k]; r->g[k][1] = r->tr[k]; continue; }
        const float *a0 = r->l[0][k], *b0 = r->r[0][k], *a1 = r->l[1][k], *b1 = r->r[1][k];
        const float kf = r->kf[k], dl = (r->tl[k] - gl) * (1.0f / (float)RL_HALF), dr = (r->tr[k] - gr) * (1.0f / (float)RL_HALF);
        const int drum = k < RL_REELS_N && r->b[k].sound == RS_DRUMS;   /* (its sends: each part's own share, dx; the kick stays dry) */
        const float se = drum ? 0.0f : r->se[k], sr = drum ? 0.0f : 0.5f * r->sr[k];
        if (drum && r->dr_dx[k]) {
            const float *X = r->dx[k], xl = r->tl[k], xr = r->tr[k], xe = r->se[k], xv = 0.5f * r->sr[k] * (xl + xr);
            float *z = r->dlp[k];
            for (j = 0; j < RL_HALF; j++) {
                z[0] += (X[j] - z[0]) * kf; z[1] += (z[0] - z[1]) * kf;
                m[2][j] += xe * xl * z[1]; m[3][j] += xe * xr * z[1]; m[4][j] += xv * z[1];
            }
            if (fm_fabsf(z[0]) < 1e-12f) z[0] = 0.0f;
            if (fm_fabsf(z[1]) < 1e-12f) z[1] = 0.0f;
        }
        for (j = 0; j < RL_HALF; j++) {                   /* TONE: two poles; the level a straight line through the block */
            float a = (d0 ? a0[j] : 0.0f) + (d1 ? a1[j] : 0.0f), b = (d0 ? b0[j] : 0.0f) + (d1 ? b1[j] : 0.0f);
            s[0] += (a - s[0]) * kf; s[1] += (s[0] - s[1]) * kf;
            s[2] += (b - s[2]) * kf; s[3] += (s[2] - s[3]) * kf;
            gl += dl; gr += dr;
            a = s[1] * gl; b = s[3] * gr;
            m[0][j] += a; m[1][j] += b; m[2][j] += se * a; m[3][j] += se * b; m[4][j] += sr * (a + b);
        }
        r->g[k][0] = r->tl[k]; r->g[k][1] = r->tr[k];
        for (j = 0; j < 4; j++) if (fm_fabsf(s[j]) < 1e-12f) s[j] = 0.0f;
    }
    float *out[5] = {L, R, eL, eR, rv};
    for (k = 0; k < 5; k++) {                             /* up to the full rate: linear */
        float y = r->y[k], *o = out[k];
        for (i = 0, j = 0; i + 1 < n && j < RL_HALF; i += 2, j++) { o[i] += 0.5f * (y + m[k][j]); o[i + 1] += m[k][j]; y = m[k][j]; }
        r->y[k] = y;
    }
}

SW_HOT void reels_block(Reels *r, float *L, float *R, float *eL, float *eR, float *rv, int n)
{
    reels_prep(r);
    if (r->sounding || r->dr_any) reels_voices(r, 0, 1);
    reels_mix(r, L, R, eL, eR, rv, n);
}
