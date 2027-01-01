/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Theo Dainis */
/* Reel: MEET's countdown (LFO again; shed.c has the meetings themselves), before rings.c, which draws it. */
static volatile uint8_t mt_lit;                         /* (shed.c) */
/* the countdown: when do these reels all come round together? Each has b beats and w of them to go; the first number of beats that is w[i], w[i] + b[i], ..
 * for every one of them. Only reels at the tempo's own speed, whole beats long, and as far into a beat as each other, ever do. No 64-bit division */
enum { MT_FEW, MT_SPEED, MT_DRIFT, MT_BEATS, MT_NEVER, MT_WHEN };
typedef struct { uint8_t what, reel, a, b, n; uint32_t pair; float part; uint64_t beats; } MtSays;   /* MT_*; the reel in the way; the two that meet next, in so many beats; how many reels; the part of a beat over; all of them, in beats */
static uint32_t mt_gcd(uint32_t a, uint32_t b) { while (b) { const uint32_t t = a % b; a = b; b = t; } return a; }
static void mt_ask(MtSays *s)
{
    uint32_t len[RL_REELS], go[RL_REELS], at[RL_REELS], step[RL_REELS], who[RL_REELS], n = 0, i, j, k;
    float part = -1.0f;
    uint64_t m = 1;
    memset(s, 0, sizeof *s);
    for (i = 0; i < RL_REELS; i++) {
        const RlReel *r = &rl_reel[i];
        float left, f;
        if (!r->len) continue;
        s->reel = (uint8_t)i;
        if (r->speed != RL_SPEED0) { s->what = MT_SPEED; return; }
        if (r->drift) { s->what = MT_DRIFT; return; }
        if (r->len % RL_TPB) { s->what = MT_BEATS; return; }
        left = ((float)r->len - (rl_ph[i] < 0.0f ? 0.0f : rl_ph[i])) * (1.0f / (float)RL_TPB);
        if (part < 0.0f) { part = left - (float)(uint32_t)left; if (part > 0.97f) part = 0.0f; }
        left -= part; f = left - (float)(uint32_t)(left + 0.5f);
        if (f > 0.06f || f < -0.06f) { s->what = MT_NEVER; return; }   /* (a tick and a half) */
        len[n] = r->len / RL_TPB; go[n] = (uint32_t)(left + 0.5f) % len[n]; who[n++] = i;
    }
    s->n = (uint8_t)n; s->part = part < 0.0f ? 0.0f : part;
    if (n < 2u) { s->what = MT_FEW; return; }
    s->pair = 0xFFFFFFFFu;
    for (i = 0; i < n; i++) for (j = i + 1u; j < n; j++) {
        uint32_t t = go[i];
        for (k = 0; k < len[j] && (t % len[j] != go[j] || (!t && part < 0.03f)); k++) t += len[i];
        if (k < len[j] || t % len[j] == go[j]) if (t < s->pair) { s->pair = t; s->a = (uint8_t)who[i]; s->b = (uint8_t)who[j]; }
    }
    s->beats = go[0]; m = len[0];
    for (j = 0; j < n; j++) { at[j] = go[0] % len[j]; step[j] = len[0] % len[j]; }     /* (beats and m, as each reel counts them) */
    for (i = 1; i < n; i++) {
        uint64_t by = m; uint32_t t;
        for (k = 0; k < len[i] && at[i] != go[i]; k++) { s->beats += m; for (j = 0; j < n; j++) at[j] = (at[j] + step[j]) % len[j]; }
        if (at[i] != go[i]) { s->what = MT_NEVER; return; }
        t = len[i] / mt_gcd(step[i] ? step[i] : len[i], len[i]);       /* (the least common multiple: m so many times) */
        for (k = 1, m = by; k < t; k++) m += by;
        for (j = 0; j < n; j++) step[j] = step[j] * t % len[j];
    }
    if (!s->beats && part < 0.03f) s->beats = m;        /* (now: the next time) */
    s->what = MT_WHEN;
}
static void mt_num(char *v, uint64_t n)                 /* 86 822 723 */
{
    static const uint64_t TEN[15] = {100000000000000u, 10000000000000u, 1000000000000u, 100000000000u, 10000000000u, 1000000000u, 100000000u, 10000000u, 1000000u, 100000u, 10000u, 1000u, 100u, 10u, 1u};
    uint32_t i, on = 0;
    for (i = 0; i < 15u; i++) { char d = '0'; while (n >= TEN[i]) { n -= TEN[i]; d++; } if (d != '0' || on || i == 14u) { if (on && i % 3u == 0u) *v++ = ' '; *v++ = d; on = 1; } }
    *v = 0;
}
static void mt_time(char *v, float s)                   /* 2.4 YEARS, 3 DAYS, 14 HOURS, 5 MIN, 40 SEC */
{
    static const struct { float s; char name[8]; } U[5] = {{31557600.0f, " YEAR"}, {86400.0f, " DAY"}, {3600.0f, " HOUR"}, {60.0f, " MIN"}, {1.0f, " SEC"}};
    uint32_t i = 0, t;
    while (i < 4u && s < U[i].s) i++;
    if (s > 3.0e13f) { str_cpy(v, "A MILLION YEARS", 16); return; }
    t = (uint32_t)(s / U[i].s * 10.0f + 0.5f);
    fmt_int(v, (int32_t)(t / 10u));
    if (t < 100u && t % 10u && i < 3u) { str_cpy(v + str_len(v), ".", 2); fmt_int(v + str_len(v), (int32_t)(t % 10u)); }
    str_cpy(v + str_len(v), U[i].name, 8);
    if (t != 10u && i < 3u) str_cpy(v + str_len(v), "S", 2);
}
static float mt_float(uint64_t n) { return (float)(uint32_t)(n >> 32) * 4294967296.0f + (float)(uint32_t)n; }
