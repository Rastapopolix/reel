/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the four-line delay, after Samarkanda's idea of four independent delays that can be routed into one
 * another. The lines run at 22.05 kHz from one pool of 16-bit memory (as on the FM-1), each with its own time,
 * feedback, level and pan, HOLD and REVERSE. Unlike a eurorack module, the FM-1 has no patch points, so the
 * feedback path's processing is built in: a high-pass and a 12 dB low-pass, drive, and a soft limit that lets
 * feedback past 100 % swell without running away. */
#ifndef SOFTWAX_DELAY_H
#define SOFTWAX_DELAY_H
#include "dsp.h"

#define LINES 4
#define POOL_SAMPLES 153600         /* the PC's pool: 300 KiB of 16-bit samples at 22.05 kHz, 6.97 s for the four lines.
                                     * The FM-1's is what its audio arena holds (about 6 s): delay_init takes it */

/* (ADRIFT after the count: app's ROUTE numbers MULTI..CROSS, PING, ADRIFT, kept in presets by number) */
enum { DM_MULTI, DM_DUAL, DM_CASCADE, DM_CROSS, DM_MODES, DM_ADRIFT = DM_MODES };
/* MULTI: four parallel taps of the input. DUAL: two ping-pong pairs (A-B, C-D), each echo crossing to the other
 * side. CASCADE: A into B into C into D, each echo echoed again. CROSS: every line feeds all four (a feedback delay
 * network): the echoes smear into a wash. */
enum { DC_RESAMPLE, DC_TAPE, DC_DIGITAL, DC_TYPES };
enum { DF_LP, DF_BP, DF_HP, DF_TYPES };
/* the feedback path's resonant filter: LP darkens each repeat, BP thins it to a band, HP strips its low end.
 * With RESO up, each pass rings more at the cutoff: sweep it while the echoes repeat; with high feedback it sings */
/* how a time change sounds. RESAMPLE: the read head glides, so the echoes bend in pitch, as a tape echo's.
 * TAPE: as RESAMPLE, with wow, flutter and more saturation. DIGITAL: a new time crossfades in, no pitch change. */

typedef struct {
    float time;             /* seconds */
    float fb;               /* 0 .. 1.25 */
    float level;            /* 0 .. 1 */
    float pan;              /* -1 .. 1 */
    int hold, rev;
    int burn;               /* held: the loop is written back through the feedback path each pass, at fb: it wears */
    float speed;            /* held (RESAMPLE, TAPE): how fast the loop plays, 1 as it was; its pitch goes with it */
} LineParams;

typedef struct {
    LineParams l[LINES];
    int mode, character;
    float hp;               /* the feedback path's fixed low cut, Hz */
    float cutoff, reso;     /* its resonant filter: Hz, 0..1 */
    int fmode;              /* DF_LP, DF_BP, DF_HP */
    float drive;            /* 0 .. 1 */
    float glide;            /* seconds: a time change's glide (RESAMPLE, TAPE) */
    float tape;             /* 0 .. 1: wow, the slow wobble (TAPE) */
    float flutter;          /* 0 .. 1: flutter, the quick one (TAPE) */
    float age;              /* 0 .. 1: each pass through the feedback path loses top and a little level */
    float dropout;          /* 0 .. 1: how often a pass drops out for a moment, as worn tape */
    float shimmer;          /* COLOUR: each repeat's pitch, as a ratio (1: none); held lines aren't shifted */
    float crush, fold, halo;     /* 0 .. 1 each, in the feedback path: fewer bits and a lower rate; a wavefolder; diffusion */
} DelayParams;

/* a feedback path's state: the low cut, the SVF, AGE's low-pass, CRUSH's held sample */
typedef struct { float hpx, hpy, ic1, ic2, fc1, fc2, ag, ch; int chn; } Path;   /* fc1, fc2: RESO's flat twin */
#define HALO_A 97                   /* HALO's two allpasses a line, samples (each line a few more: no shared ringing) */
#define HALO_B 233

typedef struct {
    int16_t *buf;
    int len, w;
    float d, dold, xf;      /* the read delay in samples now, the old one while DIGITAL crossfades */
    Path pa;                /* the feedback path's state */
    float y;                /* this sample's output, after the feedback path's filters */
    float rev_ph;
    float g;                /* the level heard: glides to the line's level in ~5 ms (no click); -1 before the first */
    /* HOLD: the loop keeps being written, sample for sample, L behind w, so it stays in step whatever the reader does;
     * the reader runs over it at its own rate (d = d0 + fr behind w) */
    int was_hold, L, d0, age;                           /* age: samples since it was caught, to a second */
    float fr, rate, hk;     /* hk: 0 the line as usual .. 1 held, in 10 ms: no click at the loop's join */
    /* BURN: the held loop's own feedback path (the reader's may be at another speed), faded in over 10 ms (bk) */
    Path pb; float bk;
    float sh, sj[2];        /* SHIMMER: the two heads' place in their window; each one's nudge, to match the other */
    int16_t ha[HALO_A + 3 * LINES], hb[HALO_B + 7 * LINES]; int hai, hbi;    /* HALO's allpasses */
    float dg, dgt; int dn;  /* DROPOUT: the gain now, where it goes, samples left in this one */
} Line;

typedef struct {
    DelayParams p;
    Line ln[LINES];
    int16_t *pool; int pool_n;     /* the pool: its samples, given to delay_init */
    float dec_l, dec_r;     /* the decimator's last odd sample */
    float o_l, o_r;         /* the last 22.05 kHz output, for the upsampler */
    Phasor wow, flut;
    float k_gl, k_hpa, k_drv, k_a1, k_a2, k_a3, k_k, k_pk;    /* this block's coefficients */
    float k_b1, k_b2, k_b3, k_eg;   /* RESO's flat twin (no resonance) and how much of the resonant filter's peak is kept */
    float k_age, k_agel, k_drop, k_wow, k_flut;
    int k_crn; float k_crq, k_fold, k_halo;                                /* AGE's low-pass and level, DROPOUT's chance a sample */
    float purge_g; int purge;      /* purge 1: fading out; 2: emptying the pool, a piece a block, muted */
    int purge_at;
    /* the safety net: each line's loudness over the last seconds (sum this block, mean square), its feedback's gain */
    float ease_sum[LINES], ease_ms[LINES], ease[LINES];
    float hiss[LINES];      /* TAPE's hiss now: it follows the echoes, so silence is silent */
    float vis[LINES]; int vis_n;    /* each line's output energy since the screen last read it */
    Rng rng;
} Delay;

void delay_init(Delay *d, int16_t *pool, int samples);       /* the lines share the pool evenly */
int  delay_alloc(Delay *d, const float max_sec[LINES]);       /* split the pool; 0 if it does not fit */
void delay_purge(Delay *d);                                   /* every line silenced and emptied */
/* n output samples (44.1 kHz, n even): in -> out (wet only) */
void delay_block(Delay *d, const float *inL, const float *inR, float *outL, float *outR, int n);
int  delay_ram_bytes(void);                                  /* without the pool */

#endif
