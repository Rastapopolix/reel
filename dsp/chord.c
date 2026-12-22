/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the chord voice. */
#include "chord.h"

static const int8_t INTERVALS[CH_TYPES][CHORD_MAX + 1] = {     /* first: the count */
    [CH_M7]      = {4, 0, 3, 7, 10},
    [CH_M9]      = {5, 0, 3, 7, 10, 14},
    [CH_M11]     = {6, 0, 3, 7, 10, 14, 17},
    [CH_SUS2]    = {3, 0, 2, 7},
    [CH_SUS4]    = {4, 0, 5, 7, 10},
    [CH_QUARTAL] = {4, 0, 5, 10, 15},
    [CH_MAJ7]    = {4, 0, 4, 7, 11},
    [CH_ADD9]    = {4, 0, 4, 7, 14},
    [CH_SCALE]   = {0},                                          /* (built: chord_notes) */
};

/* a sine table, phase in cycles: FM and ORGAN read it (no sinf per sample, as on the FM-1) */
#define SIN_N 4096
#ifndef DSP_POOL
#define DSP_POOL                                        /* (the FM-1: app.c puts big tables in the pool) */
#endif
static float SIN_T[SIN_N + 1] DSP_POOL;
SW_INLINE float sin_t(float ph)
{
    /* the nearest of 4096 entries, no interpolation (its error, under -60 dB, goes on into the voice's low-pass).
     * The phase as an integer in 1/2^20 turns, so the wrap is a mask, not a floor (cheap on the FM-1); a 32-bit
     * integer keeps the bits of a negative phase too. |ph| < 2048 turns */
    uint32_t u = (uint32_t)(int32_t)(ph * 1048576.0f);
    return SIN_T[((u + 128u) >> 8) & (SIN_N - 1u)];
}

/* PHASE: phase distortion. A cosine read through a bent phase: straight, a sine; bent, a saw, square or pulse of as many
 * harmonics as the bend, with no filter. RESO: a cosine up to ten times faster, started again each cycle under a
 * falling (RESO 2: triangular) window, so its peak sweeps with the bend. The waves after Tessera's PHASE
 * (eng_phase.c: Leo Kuroshita's CrispyZebra, GPL-3.0). x: the break; k0, k1: the slopes on its two sides */
typedef struct { float x, k0, k1; } Bend;
SW_INLINE Bend bend_of(int w, float d, float dt)
{
    Bend b = {0.0f, 0.0f, 0.0f};
    float lo = fm_minf(2.0f * dt, 0.25f);                        /* the steep side lasts two samples or more */
    switch (w) {
    case PD_SAW:    b.x = fm_maxf(0.5f - 0.475f * d, lo); b.k0 = 0.5f / b.x; b.k1 = 0.5f / (1.0f - b.x); break;
    case PD_SQUARE: b.x = fm_maxf(0.5f - 0.475f * d, lo); b.k0 = 0.5f / b.x; break;
    case PD_PULSE:  b.x = fm_maxf(1.0f - 0.96f * d, 2.0f * lo); b.k0 = 1.0f / b.x; break;
    case PD_DOUBLE: b.x = 1.0f - 0.75f * d; b.k0 = 1.0f / b.x; b.k1 = b.x < 0.999f ? 1.0f / (1.0f - b.x) : 1.0f; break;
    default:        b.x = d; b.k0 = fm_minf(1.0f + 9.0f * d, 0.35f / dt); break;
    }
    return b;
}
SW_INLINE float bent(int w, float ph, const Bend *b)
{
    float p;
    switch (w) {
    case PD_SAW:    p = ph < b->x ? ph * b->k0 : 0.5f + (ph - b->x) * b->k1; break;
    case PD_SQUARE: {
        float h = ph < 0.5f ? ph : ph - 0.5f;
        p = (h < b->x ? h * b->k0 : 0.5f) + (ph < 0.5f ? 0.0f : 0.5f);
        break;
    }
    case PD_PULSE:  p = ph < b->x ? ph * b->k0 : 1.0f; break;
    case PD_DOUBLE: p = ph < b->x ? ph * b->k0 : (ph - b->x) * b->k1; break;
    default: {
        float win = w == PD_RESO ? 1.0f - ph : ph < 0.5f ? 2.0f * ph : 2.0f - 2.0f * ph;
        float plain = -sin_t(ph + 0.25f), core = -sin_t(ph * b->k0 + 0.25f);
        return plain + ((core + 1.0f) * win - 1.0f - plain) * fm_minf(1.0f, 4.0f * b->x);   /* (no bend: the cosine) */
    }
    }
    return -sin_t(p + 0.25f);
}

/* RESON: a struck resonator by its modes. Each partial is a point going round a circle (the "magic circle": exact at low
 * notes, stable at any), drawn in a little every sample. The blow sets where each starts; nothing feeds them after.
 * MATERIAL goes between four sets of partials (ratios to the note): a string, a stiff wire, a bar, a minor-third bell */
static const float MODE_T[4][MODES] = {
    {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f},
    {1.0f, 2.018f, 3.071f, 4.177f, 5.353f, 6.612f, 7.966f, 9.424f},
    {1.0f, 2.756f, 3.93f, 5.404f, 7.07f, 8.933f, 10.9f, 13.34f},
    {1.0f, 1.2f, 1.5f, 2.0f, 2.51f, 2.66f, 3.01f, 4.1f}};
static SW_HOT void reson_prep(const ChordParams *p, ChordBlock *b, float mat)
{
    if (mat == b->mmat && p->bright == b->mbright && p->ring == b->mring) return;       /* as last block */
    b->mmat = mat; b->mbright = p->bright; b->mring = p->ring;
    float m = clampf(mat, 0.0f, 1.0f) * 3.0f;
    int s = m >= 2.999f ? 2 : (int)m;
    float f = m - (float)s, dull = 1.6f - 1.5f * clampf(p->bright, 0.0f, 1.0f);
    for (int i = 0; i < MODES; i++) {
        b->mr[i] = lerpf(MODE_T[s][i], MODE_T[s + 1][i], f);
        /* the higher partials die sooner, the more so the duller (metal less than string) */
        b->mq[i] = fm_expf(-6.91f * (1.0f + (b->mr[i] - 1.0f) * dull * (1.0f - 0.2f * m)) / (fm_maxf(p->ring, 0.05f) * SR));
    }
}
static void reson_strike(Voice *v, const ChordParams *p, float idx)
{
    float at[MODES], sum = 0.0f, f0 = v->freq, b = 0.45f + 0.5f * clampf(p->bright, 0.0f, 1.0f), g = 1.0f, pos, m = clampf(p->mat, 0.0f, 1.0f) * 3.0f;
    int s = m >= 2.999f ? 2 : (int)m;
    pos = 0.04f + 0.46f * clampf(p->strike, 0.0f, 1.0f) + 0.012f * rng_f(&v->rng);      /* no two blows land the same */
    for (int i = 0; i < MODES; i++) {
        float shape = fm_fabsf(fm_sinf(PI * pos * (float)(i + 1))), r = lerpf(MODE_T[s][i], MODE_T[s + 1][i], m - (float)s);
        at[i] = f0 * r < 15000.0f ? g * (0.12f + 0.88f * shape) * (1.0f + 0.1f * rng_f(&v->rng)) : 0.0f;
        sum += at[i];
        g *= b;
    }
    for (int i = 0; i < MODES; i++) { v->ms[i] = 0.0f; v->mc[i] = idx * at[i] / fm_maxf(sum, 1e-3f); }
}

void chord_init(Chord *c)
{
    *c = (Chord){0};
    if (SIN_T[SIN_N / 4] == 0.0f) for (int i = 0; i <= SIN_N; i++) SIN_T[i] = fm_sinf(TWO_PI * (float)i / (float)SIN_N);
    c->room = VOICES;
    c->rng.s = 0x2545F491u;
    c->lfo2_rng.s = 0x1B873593u;
    for (int k = 0; k < VOICES; k++) c->v[k].rng.s = 0x2545F491u + 0x9E3779B9u * (uint32_t)k;
    ChordParams *p = &c->p;
    p->type = CH_M9; p->spread = SP_CLOSE; p->inversion = 0;
    p->scale = SC_MINOR; p->key = 0; p->notes = 4; p->stack = 2;
    p->engine = ENG_VA;
    p->wave = W_SAW; p->pw = 0.5f; p->detune = 7.0f; p->noise = 0.0f; p->sub = 0.0f;
    p->ratio = 1.0f; p->index = 2.5f; p->idecay = 0.25f; p->isus = 0.3f; p->fmfb = 0.0f;
    p->bar[0] = 1.0f; p->bar[1] = 0.6f; p->bar[2] = 0.4f; p->perc = 0.5f; p->click = 0.3f;
    p->pwave = PD_SAW; p->bend = 0.7f;
    p->mat = 0.0f; p->bright = 0.5f; p->ring = 2.0f; p->strike = 0.25f;
    p->wtable = 0; p->wpos = 0.3f; p->wmotion = 0.4f; p->wt = 0;
    p->drive = 0.0f; p->grit = 0.0f;
    p->a = 0.002f; p->d = 0.18f; p->s = 0.0f; p->r = 0.12f;
    p->cutoff = 900.0f; p->reso = 0.25f; p->fenv = 2.0f; p->keytrack = 0.3f; p->poles = 2;
    p->fa = 0.001f; p->fd = 0.12f; p->fs = 0.0f; p->fr = 0.1f;
    p->lfo_rate = 0.1f; p->lfo_shape = LFO_SINE; p->lfo_depth = 0.0f; p->lfo_dest = LD_CUTOFF; p->lfo_lock = -1.0f;
    p->transpose = 0; p->glide = 0.01f; p->choke = 1;
    p->lfo2_rate = 0.2f; p->lfo2_shape = LFO_SINE; p->lfo2_depth = 0.0f; p->lfo2_dest = LD_PAN; p->lfo2_lock = -1.0f;
    p->level = 0.5f; p->width = 0.6f;
}

/* each scale's notes above its key, as bits (bit i: i semitones) */
static const uint16_t SCALE_BITS[SC_TYPES] = {
    [SC_MINOR] = 0x5AD, [SC_DORIAN] = 0x6AD, [SC_PHRYGIAN] = 0x5AB, [SC_MAJOR] = 0xAB5, [SC_MIXOLYDIAN] = 0x6B5,
    [SC_LYDIAN] = 0xAD5, [SC_HARMONIC] = 0x9AD, [SC_PENT_MIN] = 0x4A9, [SC_PENT_MAJ] = 0x295};

int chord_notes(const ChordParams *p, int root, float *out)
{
    int notes[CHORD_MAX], n;
    if (p->own) {                                               /* NOTES: the held keys' scale notes, your own voicing */
        uint32_t bits = SCALE_BITS[p->scale >= 0 && p->scale < SC_TYPES ? p->scale : 0];
        int deg[12], nd = 0, base = 41 + (((p->key % 12) + 12 - 5) % 12);   /* white key 0: KEY's tonic, F2 .. E3 */
        for (int i = 0; i < 12; i++) if ((bits >> i) & 1u) deg[nd++] = i;
        n = 0;
        for (int j = 0; j < 32 && n < CHORD_MAX; j++) if ((p->own >> j) & 1u) notes[n++] = base + 12 * (j / nd) + deg[j % nd];
        for (int i = 0; i < n; i++) out[i] = (float)(notes[i] + p->transpose + p->own_shift);   /* (low to high already) */
        (void)root;
        return n;
    }
    if (p->type == CH_SCALE) {
        uint32_t bits = SCALE_BITS[p->scale >= 0 && p->scale < SC_TYPES ? p->scale : 0];
        int deg[12], nd = 0, key = ((p->key % 12) + 12) % 12, st = p->stack < 1 ? 1 : p->stack > 6 ? 6 : p->stack;
        for (int i = 0; i < 12; i++) if ((bits >> i) & 1u) deg[nd++] = i;
        int rel = ((root - key) % 12 + 12) % 12, base = root - rel, d = 0;   /* the note played, down to the scale */
        for (int i = 0; i < nd; i++) if (deg[i] <= rel) d = i;
        n = p->notes < 1 ? 1 : p->notes > CHORD_MAX ? CHORD_MAX : p->notes;
        for (int i = 0; i < n; i++) {
            int k = d + i * st;
            notes[i] = base + 12 * (k / nd) + deg[k % nd];
        }
    } else {
        const int8_t *iv = INTERVALS[p->type >= 0 && p->type < CH_TYPES ? p->type : 0];
        n = iv[0];
        for (int i = 0; i < n; i++) notes[i] = root + iv[1 + i];
    }
    for (int k = 0; k < p->inversion % n; k++) {               /* inversion: the lowest goes up an octave */
        int lo = 0;
        for (int i = 1; i < n; i++) if (notes[i] < notes[lo]) lo = i;
        notes[lo] += 12;
    }
    /* sort, low to high */
    for (int i = 1; i < n; i++) for (int j = i; j > 0 && notes[j] < notes[j - 1]; j--) {
        int t = notes[j]; notes[j] = notes[j - 1]; notes[j - 1] = t;
    }
    if (p->spread == SP_DROP2 && n >= 3) notes[n - 2] -= 12;      /* the second from the top drops an octave */
    if (p->spread == SP_OPEN) for (int i = 1; i < n; i += 2) notes[i] += 12;   /* every other note up */
    if (p->spread == SP_WIDE) for (int i = 1; i < n; i++) notes[i] += 12 * (i % 3);   /* over three octaves */
    for (int i = 0; i < n; i++) out[i] = (float)(notes[i] + p->transpose);   /* TRANSPOSE: the whole chord, as built */
    return n;
}

/* n samples of env_tick at once: the filter envelope, read once a block anyway. kd, kr: (1 - dc)^n, (1 - rc)^n */
SW_INLINE void env_skip(Env *e, float ai, float kd, float s, float kr, int n)
{
    switch (e->stage) {
    case 1: e->v += ai * (float)n; if (e->v >= 1.0f) { e->v = 1.0f; e->stage = 2; } break;
    case 2: e->v = s + (e->v - s) * kd; break;
    case 3: e->v *= kr; if (e->v < 1e-4f) { e->v = 0.0f; e->stage = 0; } break;
    }
}

static void env_gate(Env *e, int on) { e->stage = on ? 1 : (e->stage ? 3 : 0); }

/* per sample; a: attack time, d: decay time constant, s: sustain, r: release time constant */
SW_INLINE float env_tick(Env *e, float ai, float dc, float s, float rc)
{
    switch (e->stage) {
    case 1: e->v += ai; if (e->v >= 1.0f) { e->v = 1.0f; e->stage = 2; } break;
    case 2: e->v += (s - e->v) * dc; break;
    /* released: off at -54 dB, under the next stab and its echoes. A voice ends about 0.25 s after its key, before
     * the next offbeat at 110 BPM, so the chords overlap less (the FM-1's peak load is where they overlap) */
    case 3: e->v -= e->v * rc; if (e->v < 2e-3f) { e->v = 0.0f; e->stage = 0; } break;
    }
    return e->v;
}

int chord_count(const Chord *c)
{
    int n = 0;
    for (int k = 0; k < VOICES; k++) n += c->v[k].on && !c->v[k].choke;
    return n;
}
/* too little time: let go of fading notes, the oldest first (as CHOKE does, in ~5 ms), until max sound. A note that is
 * held, or the last stab's, is never taken. How many went */
int chord_shed(Chord *c, int max)
{
    int gone = 0;
    for (int n = chord_count(c); n > max; n--, gone++) {
        int best = -1;
        for (int k = 0; k < VOICES; k++) {
            const Voice *v = &c->v[k];
            if (v->on && !v->choke && v->amp.stage == 3 && (best < 0 || v->age < c->v[best].age)) best = k;
        }
        if (best < 0) break;
        c->v[best].choke = 1;
    }
    return gone;
}
void chord_on(Chord *c, int root, float vel)
{
    float notes[CHORD_MAX];
    int n = chord_notes(&c->p, root, notes);
    chord_off(c);
    c->root = root;
    /* CHOKE: the last chord's tails fade out in ~5 ms under the new stab, as one hand on a keyboard would; the delay
     * keeps the echoes, and the FM-1 never renders two chords at once */
    /* (CHOKE OFF: they release as set and ring under it, while voices last; the oldest are taken first) */
    if (c->p.choke) for (int k = 0; k < VOICES; k++) if (c->v[k].on) { c->v[k].choke = 1; env_gate(&c->v[k].amp, 0); }
    else if (c->room < VOICES) chord_shed(c, c->room - n);       /* (an overload was near: make room first) */
    c->chord_id++;
    for (int i = 0; i < n; i++) {
        int best = -1, best_age = -1, full = 0;
        if (c->room < VOICES) {                                /* short of time: past the room, a fading note's voice (not a free one) */
            for (int k = 0; k < VOICES; k++) full += c->v[k].on;
            full = full >= c->room;
        }
        for (int k = 0; k < VOICES; k++) {                     /* a free voice, else the oldest releasing, else the oldest */
            Voice *v = &c->v[k];
            int score = !v->on ? (full ? 1 << 10 : 1 << 30) : v->amp.stage == 3 ? (1 << 20) + (c->age - v->age) : c->age - v->age;
            if (score > best_age) { best_age = score; best = k; }
        }
        Voice *v = &c->v[best];
        int fresh = !v->on;
        v->on = 1; v->chord = c->chord_id; v->age = ++c->age; v->choke = 0;
        v->note = v->to = notes[i]; v->idx = i; v->freq = mtof(notes[i]); v->vel = vel;
        float spread = n > 1 ? (float)i / (float)(n - 1) * 2.0f - 1.0f : 0.0f;
        v->pan = spread * c->p.width * ((i & 1) ? -1.0f : 1.0f);
        v->fmi = 1.0f; v->perc = 1.0f; v->clk = 1.0f;                /* FM's index and ORGAN's percussion start again */
        if (fresh) {
            v->p1 = 0.25f * (float)i; v->p2 = 0.5f + 0.13f * (float)i; v->psub = 0.0f;
            if (c->p.detune < 0.5f) v->p2 = v->p1;                /* not detuned: together (half a turn apart, they cancel) */
            v->fbz[0] = v->fbz[1] = 0.0f; v->tri[0] = v->tri[1] = 0.0f;
            /* each modulator in phase with its carrier: at a ratio of 1, no DC */
            v->pm[0] = v->p1 * c->p.ratio; v->pm[0] -= fm_floorf(v->pm[0]);
            v->pm[1] = v->p2 * c->p.ratio; v->pm[1] -= fm_floorf(v->pm[1]);
            v->ic1[0] = v->ic1[1] = v->ic2[0] = v->ic2[1] = 0.0f; v->dcx = v->dcy = 0.0f;
            v->amp.v = 0.0f;
        }
        if (c->p.engine == ENG_RESON) reson_strike(v, &c->p, 0.45f);
        else for (int m = 0; m < MODES; m++) v->ms[m] = v->mc[m] = 0.0f;
        env_gate(&v->amp, 1); env_gate(&v->fe, 1);
        v->fe.v = 0.0f;
    }
}

/* SCALE, KEY, CHORD, STACK, SPREAD or INVERSION turned while a chord sounds (held or releasing): each of its voices
 * glides to its new note (~30 ms, chord_voices). NOTES turned down: the voices past the new count release; up: the
 * next stab has them. The delay's echoes keep the old notes */
void chord_retune(Chord *c)
{
    float notes[CHORD_MAX];
    int n = chord_notes(&c->p, c->root, notes);
    for (int k = 0; k < VOICES; k++) {
        Voice *v = &c->v[k];
        if (!v->on || v->choke || v->chord != c->chord_id) continue;
        if (v->idx < n) v->to = notes[v->idx];
        else { env_gate(&v->amp, 0); env_gate(&v->fe, 0); }
    }
}

void chord_off(Chord *c)
{
    for (int k = 0; k < VOICES; k++) {
        Voice *v = &c->v[k];
        if (v->on && v->chord == c->chord_id) { env_gate(&v->amp, 0); env_gate(&v->fe, 0); }
    }
}

/* polyBLEP residual */
SW_INLINE float blep(float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

SW_INLINE float saw(float ph, float dt) { return 2.0f * ph - 1.0f - blep(ph, dt); }

/* VA: one oscillator; tri: its triangle's integrator (a leaky integral of a band-limited square) */
SW_INLINE float va(int wave, float ph, float dt, float pw, float *tri)
{
    switch (wave) {
    case W_SQUARE: {
        float ph2 = ph + pw; if (ph2 >= 1.0f) ph2 -= 1.0f;
        return 0.8f * (saw(ph, dt) - saw(ph2, dt));
    }
    case W_TRI: {
        float ph2 = ph + 0.5f; if (ph2 >= 1.0f) ph2 -= 1.0f;
        float sq = 0.5f * (saw(ph, dt) - saw(ph2, dt));
        *tri = 0.9995f * *tri + 4.0f * dt * sq;
        return 1.7f * *tri;
    }
    default:
        return saw(ph, dt);
    }
}

/* an LFO's next block: its phase free at rate (Hz) or the bar's (lock >= 0); its value -1..1 */
SW_INLINE float lfo_step(float *ph, float *v, float *sh, Rng *r, float rate, float lock, int shape, int n)
{
    if (lock >= 0.0f) {                                         /* synced: the phase the bar gives */
        if (lock + 0.5f < *ph) *sh = rng_f(r);
        *ph = lock;
    } else {
        *ph += rate * (float)n / SR;
        if (*ph >= 1.0f) { *ph -= 1.0f; *sh = rng_f(r); }
    }
    switch (shape) {
    case LFO_TRI: *v = 4.0f * fm_fabsf(*ph - 0.5f) - 1.0f; break;
    case LFO_SH:  *v += (*sh - *v) * 0.3f; break;               /* stepped, slightly smoothed */
    default:      *v = fm_sinf(TWO_PI * *ph); break;
    }
    return *v;
}

/* the block's control-rate values, for every voice (chord_voices reads them on either core) */
SW_HOT void chord_prep(Chord *c, int n)
{
    ChordParams *p = &c->p;
    ChordBlock *b = &c->blk;
    /* the two LFOs, at control rate; both on one destination add */
    float lfo = lfo_step(&c->lfo_ph, &c->lfo_v, &c->lfo_sh, &c->rng, p->lfo_rate, p->lfo_lock, p->lfo_shape, n) * p->lfo_depth;
    float lfo2 = lfo_step(&c->lfo2_ph, &c->lfo2_v, &c->lfo2_sh, &c->lfo2_rng, p->lfo2_rate, p->lfo2_lock, p->lfo2_shape, n)
                 * p->lfo2_depth;
    float at[LD_COUNT];
    for (int d = 0; d < LD_COUNT; d++) at[d] = 0.0f;
    at[p->lfo_dest >= 0 && p->lfo_dest < LD_COUNT ? p->lfo_dest : LD_CUTOFF] += lfo;
    at[p->lfo2_dest >= 0 && p->lfo2_dest < LD_COUNT ? p->lfo2_dest : LD_PAN] += lfo2;
    b->send_lfo = at[LD_SEND]; b->fb_lfo = at[LD_FB]; b->ecut_lfo = at[LD_ECUT]; b->ereso_lfo = at[LD_ERESO]; b->rev_lfo = at[LD_REVERB];
    b->cut_lfo = at[LD_CUTOFF];                                     /* octaves */
    b->fenv = at[LD_ENVAMT] != 0.0f ? clampf(p->fenv + 2.5f * at[LD_ENVAMT], 0.0f, 6.0f) : p->fenv;   /* (ENV AMT +-2.5 octaves at full depth: the stabs' filter snap opening and closing with the bar) */
    b->pitch_lfo = p->lfo_dest == LD_PITCH || p->lfo2_dest == LD_PITCH ? fm_exp2f(at[LD_PITCH] / 12.0f) : 1.0f;
    b->pan_lfo = at[LD_PAN];
    b->amp_lfo = (p->lfo_dest == LD_AMP ? 1.0f - 0.5f * (1.0f + c->lfo_v) * p->lfo_depth : 1.0f) *
                 (p->lfo2_dest == LD_AMP ? 1.0f - 0.5f * (1.0f + c->lfo2_v) * p->lfo2_depth : 1.0f);

    {   /* an LFO on ATTACK or RELEASE: the time x 1/4 .. x 4 at full depth (two octaves of time either way), every block,
         * so a stab's rise and a held chord's fall follow it as they go */
        float am = at[LD_ATTACK] != 0.0f ? fm_exp2f(2.0f * at[LD_ATTACK]) : 1.0f, rm = at[LD_RELEASE] != 0.0f ? fm_exp2f(2.0f * at[LD_RELEASE]) : 1.0f;
        b->ai = 1.0f / (fm_maxf(p->a * am, 0.0005f) * SR); b->dc = tc(p->d * 0.4f, SR); b->rc = tc(p->r * 0.4f * rm, SR);
    }
    b->rck = fm_maxf(b->rc, tc(0.002f, SR));                         /* a choked voice's release */
    b->fai = 1.0f / (fm_maxf(p->fa, 0.0005f) * SR);
    float fdc = tc(p->fd * 0.4f, SR), frc = tc(p->fr * 0.4f, SR);
    b->fkd = 1.0f; b->fkr = 1.0f;
    for (int i = 0; i < n; i++) { b->fkd *= 1.0f - fdc; b->fkr *= 1.0f - frc; }
    b->detune = fm_exp2f(p->detune / 1200.0f);
    b->pw = clampf(p->pw + 0.45f * at[LD_PW], 0.05f, 0.95f);
    b->index = fm_maxf(p->index + 4.0f * at[LD_INDEX], 0.0f) * (1.0f / TWO_PI);
    b->bend = clampf(p->bend + 0.5f * (at[LD_INDEX] + at[LD_PW]), 0.0f, 1.0f);
    b->wpos = clampf(p->wpos + 0.5f * at[LD_INDEX], 0.0f, 1.0f);   /* WAVE: the LFOs' INDEX moves POSITION */
    if (p->engine == ENG_RESON)                                  /* (the LFO's INDEX and PW bend the material) */
        reson_prep(p, b, p->mat + 0.3f * (at[LD_INDEX] + at[LD_PW]));
    float idc = tc(fm_maxf(p->idecay, 0.005f) * 0.4f, SR);
    b->fbk = 0.25f * clampf(p->fmfb, 0.0f, 1.0f);
    b->kidc = 1.0f;
    for (int i = 0; i < n; i++) b->kidc *= 1.0f - idc;
    b->pdc = tc(0.12f, SR); b->cdc = tc(0.004f, SR);
    b->k = 2.0f - 1.95f * clampf(p->reso + 0.6f * at[LD_RESO], 0.0f, 1.0f);   /* SVF damping: 2 (flat) .. 0.05; an LFO on RESO: +-60 % */
    b->gain = p->level * 0.35f;
    b->dg = 1.0f + 6.0f * clampf(p->drive, 0.0f, 1.0f); b->tb = tanh_a(0.35f);
    b->dn = 1.0f / (b->dg * (1.0f - b->tb * b->tb));               /* dn: quiet signals stay at unity, loud ones fold over */
}

/* the voices first, first + step, .. into L, R (adds). On the FM-1 the odd ones run on CPU1 beside the even ones:
 * a voice touches only its own state (its own noise too) and the block's values, read-only */
SW_HOT void chord_voices(Chord *c, float *L, float *R, int n, int first, int step)
{
    const ChordParams *p = &c->p;
    const ChordBlock *b = &c->blk;
    const float fenv = b->fenv, cut_lfo = b->cut_lfo, pitch_lfo = b->pitch_lfo, pan_lfo = b->pan_lfo, amp_lfo = b->amp_lfo;
    const float ai = b->ai, dc = b->dc, rc = b->rc, rck = b->rck, detune = b->detune, pw = b->pw, index = b->index;
    const float fbk = b->fbk, kidc = b->kidc, pdc = b->pdc, cdc = b->cdc, k = b->k, gain = b->gain;
    const float dg = b->dg, tb = b->tb, dn = b->dn;
    const int ftype = p->ftype;
    for (int vi = first; vi < VOICES; vi += step) {
        Voice *v = &c->v[vi];
        if (!v->on) continue;
        if (v->note != v->to) {                                /* chord_retune: a glide, p->glide a third of the way */
            float d = v->to - v->note;
            if (fm_fabsf(d) < 0.01f) v->note = v->to;
            else v->note += d * fm_minf(1.0f, (float)n / (fm_maxf(p->glide, 0.001f) * SR));
            v->freq = mtof(v->note);
        }
        /* the filter's cutoff this block, from the filter envelope's value now */
        float oct = fenv * v->fe.v + cut_lfo + p->keytrack * (v->note - 60.0f) / 12.0f;
        float fc = clampf(p->cutoff * fm_exp2f(oct), 20.0f, 16000.0f);
        float g = fm_tanf(PI * fc / SR);
        float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        float f = v->freq * pitch_lfo, dt1 = f / SR, dt2 = f * detune / SR, dts = 0.5f * f / SR;
        float pan = clampf(v->pan + pan_lfo, -1.0f, 1.0f);
        /* FM's index envelope: its end of the block exactly, a straight line through the block */
        float fmi_step = (p->isus + (v->fmi - p->isus) * kidc - v->fmi) / (float)n;
        Bend b1 = {0}, b2 = {0}, s1 = {0}, s2 = {0};           /* PHASE: the bend, a straight line through the block too */
        if (p->engine == ENG_PHASE) {
            const float in = 1.0f / (float)n, d0 = b->bend * v->fmi, d1 = b->bend * (v->fmi + fmi_step * (float)n);
            Bend e1 = bend_of(p->pwave, d1, dt1), e2 = bend_of(p->pwave, d1, dt2);
            b1 = bend_of(p->pwave, d0, dt1); b2 = bend_of(p->pwave, d0, dt2);
            s1.x = (e1.x - b1.x) * in; s1.k0 = (e1.k0 - b1.k0) * in; s1.k1 = (e1.k1 - b1.k1) * in;
            s2.x = (e2.x - b2.x) * in; s2.k0 = (e2.k0 - b2.k0) * in; s2.k1 = (e2.k1 - b2.k1) * in;
            v->fmi += fmi_step * (float)n;
        }
        const int16_t *wa = 0, *wb = 0;                        /* WAVE: the two cycles either side of where it is */
        float wf = 0.0f, wn = 0.0f;
        if (p->engine == ENG_WAVE && p->wt) {
            const int lv = f * 64.0f <= 18000.0f ? 0 : f * 32.0f <= 18000.0f ? 1 : f * 16.0f <= 18000.0f ? 2 : 3;   /* none past 18 kHz */
            float pos = clampf(b->wpos + p->wmotion * v->fe.v, 0.0f, 1.0f) * (float)(WT_FRAMES - 1);
            int fi = (int)pos;
            if (fi > WT_FRAMES - 2) fi = WT_FRAMES - 2;
            wf = pos - (float)fi; wn = (float)(256 >> lv);
            wa = p->wt + fi * WT_FRAME + 512 - (512 >> lv) + lv; wb = wa + WT_FRAME;   /* (its size's place: 0, 257, 386, 451) */
        }
        float body[BLOCK];                                     /* RESON: the partials' sum */
        const int reson = p->engine == ENG_RESON;
        if (reson) {
            float left = 0.0f, S[MODES], O[MODES], Q[MODES], W[MODES];
            int at[MODES], live = 0;
            for (int m = 0; m < MODES; m++) {                  /* the partials still heard */
                float s = v->ms[m], o = v->mc[m], h, w = s * s + o * o;
                if (w < 1e-9f) { v->ms[m] = v->mc[m] = 0.0f; continue; }
                left += w;
                h = fm_minf(PI * f * b->mr[m] / SR, 1.3f);
                S[live] = s; O[live] = o; Q[live] = b->mq[m] * b->mq[m];         /* (both halves' decay on the one) */
                W[live] = 2.0f * h * (1.0f - h * h * (1.0f / 6.0f) * (1.0f - h * h * 0.05f));   /* 2 sin(h) */
                at[live++] = m;
            }
            for (int i = 0; i < n; i++) body[i] = 0.0f;
            if (live & 1) { S[live] = O[live] = Q[live] = W[live] = 0.0f; at[live] = -1; }      /* (MODES is even) */
            for (int m = 0; m < live; m += 2) {                /* two at a time */
                float s = S[m], o = O[m], s2 = S[m + 1], o2 = O[m + 1];
                const float w = W[m], q = Q[m], w2 = W[m + 1], q2 = Q[m + 1];
                for (int i = 0; i < n; i++) {
                    s += w * o; s2 += w2 * o2;
                    o = o * q - w * s; o2 = o2 * q2 - w2 * s2;
                    body[i] += s + s2;
                }
                v->ms[at[m]] = s; v->mc[at[m]] = o;
                if (at[m + 1] >= 0) { v->ms[at[m + 1]] = s2; v->mc[at[m + 1]] = o2; }
            }
            if (left < 1e-8f) v->on = 0;                        /* rung out */
        }
        float gl = fm_sqrtf(0.5f * (1.0f - pan)) * gain * v->vel * amp_lfo, gr = fm_sqrtf(0.5f * (1.0f + pan)) * gain * v->vel * amp_lfo;
        for (int i = 0; i < n; i++) {
            float e;
            if (reson && !v->choke) e = v->amp.v = fm_minf(1.0f, v->amp.v + ai);      /* it rings by itself: ATTACK only */
            else e = env_tick(&v->amp, ai, dc, p->s, v->choke ? rck : rc);
            float x;
            switch (p->engine) {
            case ENG_FM: {                                         /* two operator pairs, the second detuned */
                v->fmi += fmi_step;
                float ix = index * v->fmi;
                const float cp[2] = { v->p1, v->p2 }, cd[2] = { dt1, dt2 };
                x = 0.0f;
                for (int o = 0; o < 2; o++) {
                    float m = sin_t(v->pm[o] + fbk * v->fbz[o]);
                    v->fbz[o] = 0.5f * (v->fbz[o] + m);               /* feedback, averaged: steadier, still gritty */
                    x += 0.5f * sin_t(cp[o] + ix * m);
                    v->pm[o] += p->ratio * cd[o]; while (v->pm[o] >= 1.0f) v->pm[o] -= 1.0f;   /* (a step < 1 turn: once) */
                }
                break;
            }
            case ENG_ORGAN: {                                      /* drawbars, percussion, click */
                float ph = v->p1;
                x = 0.6f * (p->bar[0] * sin_t(ph) + p->bar[1] * sin_t(2.0f * ph) + p->bar[2] * sin_t(3.0f * ph));
                x += p->perc * v->perc * 0.6f * sin_t(2.0f * v->p2);   /* on the detuned phase: a little beating */
                v->perc -= v->perc * pdc;
                if (v->clk > 0.001f) { x += p->click * v->clk * 0.5f * rng_f(&v->rng); v->clk -= v->clk * cdc; }
                x *= 0.4f;      /* to VA's and FM's level: the drawbars have no DRIVE to tame them, and the sum
                                 * drove the tape stage into audible saturation at the envelope's peak */
                break;
            }
            case ENG_RESON:                                        /* and the hammer's tick */
                x = body[i];
                if (v->clk > 0.001f) { x += p->bright * v->clk * 0.12f * rng_f(&v->rng); v->clk -= v->clk * cdc; }
                break;
            case ENG_WAVE:                                         /* two lines through the table, the second detuned */
                if (wa) {
                    float u1 = v->p1 * wn, u2 = v->p2 * wn;
                    int i1 = (int)u1, i2 = (int)u2;
                    float f1 = u1 - (float)i1, f2 = u2 - (float)i2;
                    float a1x = (float)wa[i1] + f1 * (float)(wa[i1 + 1] - wa[i1]), b1x = (float)wb[i1] + f1 * (float)(wb[i1 + 1] - wb[i1]);
                    float a2x = (float)wa[i2] + f2 * (float)(wa[i2 + 1] - wa[i2]), b2x = (float)wb[i2] + f2 * (float)(wb[i2 + 1] - wb[i2]);
                    x = (0.5f / 18000.0f) * (a1x + wf * (b1x - a1x) + a2x + wf * (b2x - a2x));
                } else x = 0.0f;
                break;
            case ENG_PHASE:                                        /* two lines, the second detuned */
                x = 0.36f * (bent(p->pwave, v->p1, &b1) + bent(p->pwave, v->p2, &b2));
                b1.x += s1.x; b1.k0 += s1.k0; b1.k1 += s1.k1; b2.x += s2.x; b2.k0 += s2.k0; b2.k1 += s2.k1;
                break;
            default:
                x = 0.5f * (va(p->wave, v->p1, dt1, pw, &v->tri[0]) + va(p->wave, v->p2, dt2, pw, &v->tri[1]));
                break;
            }
            if (p->sub > 0.0f && !reson) x += p->sub * 0.6f * (v->psub < 0.5f ? 1.0f : -1.0f) * 0.7f;
            if (p->noise > 0.0f) x += p->noise * 0.5f * rng_f(&v->rng);
            if (dg > 1.0f) x = (tanh_a(x * dg + 0.35f) - tb) * dn;   /* asymmetric: even harmonics, weight */
            {   /* DC blocked (10 Hz): DRIVE's, FM's (carrier and modulator out of phase), the triangle's drift */
                float y = x - v->dcx + 0.9986f * v->dcy;
                v->dcx = x; v->dcy = y; x = y;
            }
            v->p1 += dt1; if (v->p1 >= 1.0f) v->p1 -= 1.0f;
            v->p2 += dt2; if (v->p2 >= 1.0f) v->p2 -= 1.0f;
            v->psub += dts; if (v->psub >= 1.0f) v->psub -= 1.0f;
            /* TPT state-variable filter: low pass (twice for 24 dB), band pass or high pass (12 dB) */
            for (int s = 0; s < (ftype == FT_LP && p->poles == 4 ? 2 : 1); s++) {
                float *ic = s ? v->ic2 : v->ic1;
                float v3 = x - ic[1];
                float v1 = a1 * ic[0] + a2 * v3;
                float v2 = ic[1] + a2 * ic[0] + a3 * v3;
                ic[0] = 2.0f * v1 - ic[0];
                ic[1] = 2.0f * v2 - ic[1];
                x = ftype == FT_LP ? v2 : ftype == FT_BP ? v1 * k : x - k * v1 - v2;   /* (BP: unity at its peak) */
            }
            x *= e;
            L[i] += x * gl; R[i] += x * gr;
        }
        env_skip(&v->fe, b->fai, b->fkd, p->fs, b->fkr, n);        /* the filter envelope, a block on */
        if (v->amp.stage == 0) v->on = 0;
    }
}

/* WAVE: a table's eight cycles, each in four sizes from its harmonics (dsp/wavetables.h): the larger ones for low notes,
 * the smaller with fewer harmonics for high ones, so none folds back. Made in the main loop when TABLE changes */
#include "wavetables.h"
void wt_build(int16_t *out, float *tmp, int table)
{
    static const int SIZE[4] = {256, 128, 64, 32}, AT[4] = {0, 257, 386, 451};
    if (table < 0 || table >= WT_TABLES) table = 0;
    for (int fr = 0; fr < WT_FRAMES; fr++) {
        const int16_t (*sp)[2] = WT_SPEC[table][fr];
        for (int lv = 0; lv < 4; lv++) {
            const int n = SIZE[lv], hm = n / 4;
            int16_t *o = out + fr * WT_FRAME + AT[lv];
            for (int i = 0; i < n; i++) tmp[i] = 0.0f;
            for (int h = 1; h <= hm; h++) {                    /* each harmonic, a point turned round, h turns a cycle */
                const float a = (float)sp[h - 1][0] * (1.0f / 16384.0f), s = (float)sp[h - 1][1] * (1.0f / 16384.0f);
                const float kc = fm_cosf(TWO_PI * (float)h / (float)n), ks = fm_sinf(TWO_PI * (float)h / (float)n);
                float c = 1.0f, si = 0.0f;
                for (int i = 0; i < n; i++) {
                    float t = c * kc - si * ks;
                    tmp[i] += a * c + s * si;
                    si = si * kc + c * ks; c = t;
                }
            }
            for (int i = 0; i < n; i++) o[i] = (int16_t)clampf(tmp[i] * 18000.0f, -32767.0f, 32767.0f);
            o[n] = o[0];
        }
    }
}

/* GRIT on the voices' sum */
SW_HOT void chord_grit(Chord *c, float *L, float *R, int n)
{
    const ChordParams *p = &c->p;
    if (p->grit > 0.0f) {
        /* GRIT: an old sampler's rate (44.1 kHz down to ~5 kHz) and bits (16 down to 6), held, unfiltered */
        float g = clampf(p->grit, 0.0f, 1.0f);
        float step = fm_exp2f(-3.1f * g);                       /* the held rate, as a fraction of 44.1 kHz */
        float q = fm_exp2f(15.0f - 9.0f * g), iq = 1.0f / q;
        for (int i = 0; i < n; i++) {
            c->hold_ph += step;
            if (c->hold_ph >= 1.0f) {
                c->hold_ph -= 1.0f;
                c->hold[0] = fm_floorf(L[i] * q + 0.5f) * iq;
                c->hold[1] = fm_floorf(R[i] * q + 0.5f) * iq;
            }
            L[i] = c->hold[0]; R[i] = c->hold[1];
        }
    }
}

SW_HOT void chord_block(Chord *c, float *L, float *R, int n)
{
    chord_prep(c, n);
    chord_voices(c, L, R, n, 0, 1);
    chord_grit(c, L, R, n);
}
