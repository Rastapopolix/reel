/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: a DRUMS reel's groove (SOUND's DRUMS). Not notes on the tape: worked out as it plays, a 16th at a time, from
 * a map of patterns, as Tessera's ATLAS does (its idea is Mutable Instruments Grids'): X and Y pick a place among 25
 * patterns and blend between them, DENSITY how many of the hits are let through. The reel is still a tape: its loop, SPEED,
 * DRIFT, DIRECTION and wear move the groove as they would notes. The settings are the deck's: every DRUMS reel
 * plays the same map, so a TWIN with DRIFT slides against its reel.
 *
 * The banks: AMBIENT, DUB, AFRO, DOWNTEMPO and HALFTIME are ATLAS's (tessera/tools/gen_atlas_banks.py, the same letters:
 * tests/drums_test.c compares); MINIMAL, GAMELAN and MOTORIK are Reel's. A bank is five feels (Y), each a bar of kick,
 * snare and hats: 1 .. 9 how much a hit matters ('.' none); X keeps the hits of GR_KEEP and up, so a hit comes in as X passes */
static const uint8_t GR_KEEP[5] = {8, 6, 4, 2, 1};
static const char GR_MAP[GR_BANKS][5][3][17] = {
    {{"9...............", "................", "........5......."}, {"9..6............", "................", "......4.......4."},      /* AMBIENT */
     {"7...............", "........6.......", "..4.......4..2.."}, {"6.........3.....", "...3.....5.....2", "3.2..3..2..3.2.."},
     {"8.......6.......", "....5.......5..2", "4242424242424242"}},
    {{"........9.......", "........9.......", "..5...3...5...3."}, {"........9.......", "....5...9...5.2.", "..6...3...6...3."},      /* DUB */
     {"9.......9.......", "....7.......7...", "..6...6...6...6."}, {"9...9...9...9...", "........8.......", "..7...4...7...4."},
     {"9...9...9...9..3", "........9....2..", "..72..52..72..53"}},
    {{"9...9...9...9...", "...6..6....6..6.", "7353735373537353"}, {"9.....6..5....7.", "....8.......8...", "6.5.6.5.6.5.6.5."},      /* AFRO */
     {"9..5....9....5..", "..6...5...6....6", "7353735373537353"}, {"9.....7...6.....", "...5......5.5...", "7.6.7.6.7.6.7.6."},
     {"9..6..7.9..5..6.", "..6..5....6..5.5", "7575757575757575"}},
    {{"9.........7.....", "....9.......9...", "6.4.6.4.6.4.6.4."}, {"9..5....8.......", "....9.......9...", "6.3.6.3.6.3.6.3."},      /* DOWNTEMPO */
     {"9.....5...7.....", "....9.......9..2", "5.4.5.435.4.5.43"}, {"9.............5.", "....8.......8...", "......4.......4."},
     {"9..5..5...7..4..", "....9..2....9.3.", "5353535353535353"}},
    {{"9...............", "........9.......", "7.5.7.5.7.5.7.5."}, {"9.............6.", "........9.......", "7.5.7.5.7.5.7.5."},      /* HALFTIME */
     {"9.....6......5..", "........9......3", "6353635363536353"}, {"9........6......", "........9.....3.", "..6...6...6...6."},
     {"9..5..6......5.4", "......2.9....3..", "7575757575757575"}},
    {{"9.......5.......", "......6.......6.", "9.7.9.7.9.7.9.7."}, {"9..7..8.........", "........9..7..7.", "7.5.7.5.7.5.7.5."},      /* MINIMAL: short figures, made to slide */
     {"9....7....7....7", "..5....5.....5..", "8.8..8.8.8.88.8."}, {"9..6..9..6..9...", "..7.7..7..7..7..", "5.7.5.7.5.7.5.7."},
     {"9.6..8.6..8.6.7.", ".6.7.6..7.6..7.6", "7575757575757575"}},
    {{"9...............", "........7.......", "....6.......6..."}, {"9.......6.......", "....7.......7...", "6.5.6.5.6.5.6.5."},      /* GAMELAN: the gong, the time-keeper, the interlocking parts */
     {"9.......5.......", "..7...7...7...7.", "7.67.67.7.67.67."}, {"9.......7.....4.", "..6.7.....6.7...", "76.76.76.76.76.7"},
     {"9.....5.7.....5.", ".5.7..5..5.7..5.", "7676767676767676"}},
    {{"9.9...9.9.9.....", "....9.......9...", "8.8.8.8.8.8.8.8."}, {"9.7...8.9.7...6.", "....9.......9...", "9.6.9.6.9.6.9.6."},      /* MOTORIK */
     {"9.....8.9.....8.", "....7.......7...", "7...7...7...7..."}, {"9.9...9...9...6.", "....9.......9..3", "8474847484748474"},
     {"9.8...9.9.8..5..", "...29......29.3.", "8575857585758575"}}};

static void gr_now(GrSet *s)
{
    s->bank = (uint8_t)(sw_kv[K_DR_BANK] % GR_BANKS); s->x = sw_kv[K_DR_X]; s->y = sw_kv[K_DR_Y]; s->dens = sw_kv[K_DR_DENS];
    s->hats = sw_kv[K_EU_HATS]; s->perc = sw_kv[K_EU_PERC]; s->turn = sw_kv[K_EU_TURN]; s->fill = sw_kv[K_DR_FILL]; s->swing = sw_kv[K_DR_SWING];
}
static uint32_t gr_mix(uint32_t a, uint32_t b, uint32_t t) { return (a * (255u - t) + b * t) >> 8; }
static uint32_t gr_node(uint32_t bank, uint32_t x, uint32_t y, uint32_t part, uint32_t step)   /* ATLAS's: 95 + 17 a point */
{
    uint32_t c = (uint8_t)GR_MAP[bank][y][part][step & 15u];
    return c == '.' || c - '0' < GR_KEEP[x] ? 0u : 95u + 17u * (c - '0');
}
static uint32_t gr_level(const GrSet *s, uint32_t step, uint32_t part)
{
    uint32_t x = s->x * 255u / 20u, y = s->y * 255u / 20u, i = x >> 6, j = y >> 6, fx = (x << 2) & 0xFFu, fy = (y << 2) & 0xFFu;
    if (x == 255u) fx = 255u;
    if (y == 255u) fy = 255u;
    return gr_mix(gr_mix(gr_node(s->bank, i, j, part, step), gr_node(s->bank, i + 1u, j, part, step), fx),
                  gr_mix(gr_node(s->bank, i, j + 1u, part, step), gr_node(s->bank, i + 1u, j + 1u, part, step), fx), fy);
}
static uint32_t gr_euclid(uint32_t k, uint32_t step, uint32_t turn) { return (((step + 16u - (turn & 15u)) & 15u) * k) % 16u < k; }
static uint32_t gr_hits(const GrSet *s, uint32_t step)  /* a 16th's hits: a bit a voice, + its accent << 4 (Soft Wax's dr_hits) */
{
    uint32_t thr = 255u - s->dens * 255u / 20u, k, lv[3], hits = 0, win = 64u * s->dens / 20u;
    if (!s->dens) return 0;
    for (k = 0; k < 3u; k++) {
        lv[k] = gr_level(s, step, k);
        if (lv[k] && lv[k] > thr) hits |= (1u << k) | (lv[k] > 192u ? 0x10u << k : 0u);
    }
    if (!(hits & 3u)) for (k = 0; k < 2u; k++) if (lv[k] && lv[k] + win > thr) { hits |= 1u << DR_PERC; break; }   /* (PERC: where one of the two just misses) */
    if (s->hats) hits = (hits & ~(0x11u << DR_HATS)) | gr_euclid(s->hats, step, s->turn + 2u) << DR_HATS;
    if (s->perc) hits = (hits & ~(0x11u << DR_PERC)) | gr_euclid(s->perc, step, s->turn) << DR_PERC;
    return hits;
}
static uint32_t gr_fill(const GrSet *s, uint32_t hits, uint32_t bar, uint32_t step)   /* DRUM FILL: every fourth bar's last beat (Soft Wax's) */
{
    uint32_t h, kind;
    step &= 15u;
    if (!s->fill || (bar & 3u) != 3u || step < 12u) return hits;
    h = (bar >> 2) * 2654435761u; h ^= h >> 15;
    kind = h % (2u + s->fill * 5u / 10u);
    if (kind == 0 && step == 14u) hits |= 1u << DR_KICK;
    else if (kind == 1u && step == 15u) hits |= 0x11u << DR_SNARE;
    else if (kind == 2u) { if (step == 14u) hits |= 1u << DR_KICK; if (step == 15u) hits |= 0x11u << DR_SNARE; }
    else if (kind == 3u) { if (step == 13u) hits |= 1u << DR_SNARE; if (step == 15u) hits |= 0x11u << DR_SNARE; }
    else if (kind == 4u) hits |= (1u << DR_SNARE) | (step == 15u ? 0x10u << DR_SNARE : 0u);
    else if (kind == 5u) { hits &= ~((0x11u << DR_KICK) | (0x11u << DR_HATS)); if (step == 15u) hits |= 0x11u << DR_SNARE; }
    else if (kind == 6u && step >= 13u) hits = (hits & ~(0x11u << DR_HATS)) | (1u << DR_PERC) | (step == 13u ? 0x10u << DR_PERC : 0u);
    return hits;
}
/* one voice of reel i's kit, now: worn, some go missing and all are softer and a little off their pitch */
static void gr_hit(uint32_t i, uint32_t k, float vel)
{
    const RlReel *r = &rl_reel[i];
    const float a = sw_reel_age(r);
    if (a > 0.0f && rl_rndf() < 0.06f * sw_kf[K_AG_DROP] * a) return;
    vel *= 1.0f - 0.7f * a;
    reels_drum(E.reels, (int)i, (int)k, vel, 0.1f * sw_kf[K_AG_WAVER] * a * (rl_rndf() - 0.5f));
    rl_lit |= (uint8_t)(1u << i);
    cw_drum(i, k);
    rl_mo_on(i, GR_GM[k], vel, 0.05f);
}
static uint8_t gr_pass[RL_REELS];                       /* each reel's passes since PLAY: its bars go on counting for FILL */
/* a block of reel i's tape, p0 .. p1 ticks: the 16ths that go by. The odd ones late by SWING; REVERSE: the last first */
static void gr_block(uint32_t i, float p0, float p1, float fl)
{
    const RlReel *r = &rl_reel[i];
    const uint32_t q = RL_TPB / 4u, n = ((uint32_t)r->len + q - 1u) / q, bars = (n + 15u) / 16u;
    GrSet s;
    uint32_t pass, st, k;
    gr_now(&s);
    for (pass = 0; pass < 2u && (!pass || p1 >= fl); pass++) {
        float base = pass ? fl : 0.0f, from = p0 - base;
        for (st = from < 12.0f ? 0u : (uint32_t)from / q - 1u; st < n; st++) {
            float a = base + (float)(st * q) + (st & 1u ? 0.04f * (float)q * (float)s.swing : 0.0f);
            uint32_t w = r->flags & RLF_REV ? n - 1u - st : st, hits;
            if (a > p1) break;
            if (a <= p0) continue;
            hits = gr_fill(&s, gr_hits(&s, w), (gr_pass[i] + pass) * bars + w / 16u, w);
            for (k = 0; k < DR_N; k++) if (hits >> k & 1u) gr_hit(i, k, hits >> (4u + k) & 1u ? 1.0f : k == DR_PERC ? 0.6f : 0.75f);
        }
    }
    if (p1 >= fl) gr_pass[i]++;
}
