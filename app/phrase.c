/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Theo Dainis */
/* The travelling phrase: a loop out of Reel into another of the family's firmwares, or one of theirs in, by way of a page in the browser (SysEx,
 * F0 7D 'T' 'P' cmd .. F7, 7 bits a byte; the same in Achuma and Strofa):
 *   01                 your phrase, please  -> 11 part, for each part; 10 00: there is none
 *   02 part            a part of one to take  -> 12 i; after the last of them 13 r (0 taken; 1 not sound; 5 busy; 6 no room)
 *   part: i, of how many (1, 2), 1 (the format), flags (1: its rhythm matters, not its notes), length in 16ths (1 .. 124), root (0 .. 11), the scale's semitones
 *         over it (0 .. 6 a bit each, then 7 .. 11), n (0 .. 16), then n notes of four: step (16ths), pitch (MIDI), how long (16ths), velocity (1 .. 127)
 * Out goes the reel at the top as one pass of it would sound now: SPEED and REVERSE in it, what age takes away gone or fainter. In: onto an empty reel. */
#define TP_NOTES 16u                                    /* a part's */
#define TP_STEPS 124u
static uint8_t tp_in[2][9u + 4u * TP_NOTES] REC_POOL; static uint8_t tp_got;
static void tp_send(uint32_t cmd, const uint8_t *d, uint32_t n)
{
    uint8_t m[84];
    uint32_t i, k = 5;
    m[0] = 0xF0; m[1] = 0x7D; m[2] = 'T'; m[3] = 'P'; m[4] = (uint8_t)cmd;
    for (i = 0; i < n && k < sizeof m - 1u; i++) m[k++] = d[i] & 0x7Fu;
    m[k++] = 0xF7;
    (void)ota_wire_send(m, k);
}
static void tp_out(void)
{
    static uint8_t e[32][4];
    const uint32_t r = knob[K_RL_RING] % RL_REELS, f = rl_first(r);
    const RlReel *l = &rl_reel[r];
    const float x = 1.0f / (rl_rate(l) / (1.0f + 0.0005f * (float)l->drift) * (float)(RL_TPB / 4u)), a = sw_reel_age(l);   /* (its ticks into 16ths as heard; DRIFT is only against the others) */
    uint32_t k, n = 0, i, j, len = (uint32_t)((float)l->len * x + 0.5f), key = sw_kv[K_KEY] % 12u, sc = 0;
    if (!l->len || l->sound == RS_DRUMS) { const uint8_t no = 0; tp_send(0x10u, &no, 1); return; }
    len = len < 1u ? 1u : len > TP_STEPS ? TP_STEPS : len;
    for (k = 0; k < l->n && f + k < RL_NOTES; k++) {
        const RlNote *t = &rl_note[f + k];
        const float old = rl_layers(l) ? (float)t->age * (1.0f / (float)RL_SPENT) : 0.0f, v = (0.15f + 0.85f * (float)t->vel / (float)RL_VEL) * (1.0f - 0.7f * a) * fm_exp2f(-6.0f * old);
        const int p = (int)t->note + rl_semis(l->speed);
        uint32_t s = (uint32_t)(rl_rev_at(l, t, (float)l->len, 0.0f) * x + 0.5f), h = (uint32_t)((float)t->len * x + 0.5f), w = (uint32_t)(v * 127.0f + 0.5f);
        if (s >= (uint32_t)((float)l->len * x + 0.5f)) s = 0;      /* (nearer the splice: the first) */
        if (p < 0 || p > 127 || s >= len || rl_rndf() < 0.06f * sw_kf[K_AG_DROP] * a) continue;    /* (a dropout) */
        for (i = 0; i < n && e[i][0] <= s; i++) {}
        if (i >= 32u) continue;                         /* (the first 32 of them) */
        for (j = n < 32u ? n++ : 31u; j > i; j--) memcpy(e[j], e[j - 1u], 4);
        e[i][0] = (uint8_t)s; e[i][1] = (uint8_t)p; e[i][2] = (uint8_t)(h < 1u ? 1u : h > 127u ? 127u : h); e[i][3] = (uint8_t)(w < 1u ? 1u : w > 127u ? 127u : w);
    }
    if (!n) { const uint8_t no = 0; tp_send(0x10u, &no, 1); return; }
    for (k = 0; k < 12u; k++) { const int d = scale_note(sw_kv[K_SCALE], (int)key, (int)k) - scale_note(sw_kv[K_SCALE], (int)key, 0); if (d < 12) sc |= 1u << d; }
    for (i = 0; i * TP_NOTES < n; i++) {
        uint8_t m[9u + 4u * TP_NOTES];
        const uint32_t c = n - i * TP_NOTES < TP_NOTES ? n - i * TP_NOTES : TP_NOTES;
        m[0] = (uint8_t)i; m[1] = (uint8_t)((n + TP_NOTES - 1u) / TP_NOTES); m[2] = 1; m[3] = 0; m[4] = (uint8_t)len; m[5] = (uint8_t)key; m[6] = (uint8_t)(sc & 0x7Fu); m[7] = (uint8_t)(sc >> 7); m[8] = (uint8_t)c;
        memcpy(m + 9, e[i * TP_NOTES], 4u * c);
        tp_send(0x11u, m, 9u + 4u * c);
    }
}
static uint32_t tp_take(uint32_t parts)                 /* what came, onto an empty reel: r */
{
    const uint8_t *h = tp_in[0];
    uint32_t i, k, n = 0, d = knob[K_RL_RING] % RL_REELS;
    char w[8];
    for (i = 0; i < parts; i++) {
        const uint8_t *p = tp_in[i];
        if (p[4] != h[4] || !p[4] || p[4] > TP_STEPS || p[5] > 11u || p[8] > TP_NOTES) return 1;
        for (k = 0; k < p[8]; k++) { const uint8_t *e = p + 9u + 4u * k; if (e[0] >= p[4] || !e[2] || !e[3]) return 1; }
        n += p[8];
    }
    if (!n) return 1;
    if (rl_arm) return 5;
    for (i = 0; i < RL_REELS && rl_reel[d].len; i++) d = (d + 1u) % RL_REELS;    /* (the top one if it is empty, else the next that is) */
    if (rl_reel[d].len || rl_count() + n > RL_NOTES) return 6;
    un_tape();
    rl_erase(d);
    rl_reel[d].len = (uint16_t)(h[4] * (RL_TPB / 4u));
    for (i = 0; i < parts; i++) for (k = 0; k < tp_in[i][8]; k++) {
        const uint8_t *e = tp_in[i] + 9u + 4u * k;
        const uint32_t at = e[0] * (RL_TPB / 4u), hold = e[2] * (RL_TPB / 4u), v = (e[3] * RL_VEL + 63u) / 127u;
        const uint32_t to = rl_reel[d].flags & RLF_REV ? (2u * rl_reel[d].len - at - (hold > rl_reel[d].len ? rl_reel[d].len : hold)) % rl_reel[d].len : at;   /* (a reel set to REVERSE: written at the mirror, so it is heard as it came) */
        (void)rl_add(d, to, hold, e[1], v ? v : 1u);
    }
    rl_ph[d] = -0.001f;                                 /* (playing: from its start, now) */
    knob[K_RL_RING] = (uint8_t)d;
    str_cpy(w, "GOT A", 8); w[4] = (char)('A' + d); rl_say(w);
    return 0;
}
static void tp_message(const uint8_t *m, uint32_t n)    /* main loop: after 7D 'T' 'P' */
{
    if (n == 1u && m[0] == 0x01u) { tp_out(); return; }
    if (n < 10u || m[0] != 0x02u) return;
    {
        const uint32_t i = m[1], of = m[2];
        uint8_t a = (uint8_t)i;
        if (of < 1u || of > 2u || i >= of || m[3] != 1u || m[9] > TP_NOTES || n != 10u + 4u * m[9]) { a = 1; tp_got = 0; tp_send(0x13u, &a, 1); return; }
        if (!i) tp_got = 0;
        memcpy(tp_in[i], m + 1, n - 1u); tp_got |= (uint8_t)(1u << i);
        tp_send(0x12u, &a, 1);
        if (i + 1u < of) return;
        a = tp_got == (1u << of) - 1u ? (uint8_t)tp_take(of) : 1u;
        tp_got = 0; tp_send(0x13u, &a, 1);
    }
}
