/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: SOUND's DRUMS, on the whole firmware (make test): the banks (ATLAS's five the same as Tessera's), the hits against
 * the settings, the timing over loops, SPEED, REVERSE, SWING and FILL, what it does to the tape, the keys, the pages,
 * crow's triggers, a preset, the loudness. */
#include <stdio.h>
#include <sys/mman.h>
extern int strcmp(const char *, const char *);
extern double sqrt(double), log10(double), fabs(double);
#define GEN_AB_N 14
#define GEN_ATLAS_UNPACKED 0
#include "../tessera/firmware/src/gen_atlas_banks.h"
static uint8_t *nor;
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t off) { memset(nor + off, 0xFF, 4096); return 0; }
int sim_prog(uint32_t off, const uint8_t *p, uint32_t n) { while (n--) nor[off++] &= *p++; return 0; }
int sim_read(uint32_t off, uint8_t *p, uint32_t n) { while (n--) *p++ = nor[off++]; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) { (void)x; (void)y; (void)w; (void)h; (void)p; }
static int fails, checks;
static void ok(int c, const char *w) { checks++; if (!c) { fails++; printf("FAIL %s\n", w); } }
static int32_t buf[2 * BLOCK];
static double sq, pk;
static void audio(float sec)
{
    uint32_t n = (uint32_t)(sec * 44100.0f / BLOCK), i, j;
    sq = pk = 0;
    for (i = 0; i < n; i++) {
        app_audio_block(buf, BLOCK, 0);
        for (j = 0; j < 2 * BLOCK; j++) { double v = buf[j] / 32768.0; sq += v * v; if (fabs(v) > pk) pk = fabs(v); }
    }
    sq = sqrt(sq / (n ? n * 2.0 * BLOCK : 1.0));
}
static void frame(void) { app_frame(fm1_ms); }
static void drums(uint32_t r) { knob[K_RL_RING] = (uint8_t)r; frame(); knob[K_RL_SOUND] = RS_DRUMS; frame(); }
/* the hits of reel r over ticks from..to, counted by running gr_block as the audio does */
static uint32_t cnt[4], first_at[4];
static void walk(uint32_t r, float ticks, float d)
{
    float p = -0.001f, fl = rl_reel[r].len, t = 0; uint32_t k;
    memset(cnt, 0, sizeof cnt); memset(first_at, 0xFF, sizeof first_at); gr_pass[r] = 0;
    for (; t < ticks; t += d) {
        float q = p + d;
        cw.drum = 0; gr_block(r, p, q, fl);
        for (k = 0; k < 4; k++) if (cw.drum >> k & 1u) { if (!cnt[k]) first_at[k] = (uint32_t)(t + d); cnt[k]++; }
        while (q >= fl) q -= fl;
        p = q;
    }
}
int main(void)
{
    uint32_t b, y, x, p, s, i;
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (i = 0; i < 3u; i++) if (mmap((void *)(uintptr_t)IO[i][0], IO[i][1], PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) return 2;
    nor = mmap(0, 0x100000, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    memset(nor, 0xFF, 0x100000);
    fm1_ms = 1000u; app_boot_settings(); app_boot_storage(); app_boot_state();
    for (i = 0; i < 20; i++) frame();
    for (b = 0; b < GR_BANKS; b++) for (y = 0; y < 5; y++) for (p = 0; p < 3; p++) {
        const char *m = GR_MAP[b][y][p]; int good = !m[16];
        for (s = 0; s < 16; s++) good &= m[s] == '.' || (m[s] >= '1' && m[s] <= '9');
        if (!good) printf("  %s feel %u part %u: %.16s\n", GR_NAME[b], y, p, m);
        (void)GEN_AB_SNARE;
        ok(good, "a bank's row: 16 places, . or 1 .. 9");
    }
    {   static const uint8_t AT[5] = {7, 1, 13, 12, 11};   /* GEN_AB_AMBIENT, DUB, AFRO, DOWNTEMPO, HALFTIME */
        int same = 1;
        for (b = 0; b < 5; b++) for (x = 0; x < 5; x++) for (y = 0; y < 5; y++) for (p = 0; p < 3; p++) for (s = 0; s < 16; s++)
            if (gr_node(b, x, y, p, s) != GEN_ATLAS_BANK[AT[b] - 1][x * 5 + y][p * 32 + s * 2]) { if (same) printf("  %s x %u y %u part %u 16th %u: %u, ATLAS %u\n", GR_NAME[b], x, y, p, s, gr_node(b, x, y, p, s), GEN_ATLAS_BANK[AT[b] - 1][x * 5 + y][p * 32 + s * 2]); same = 0; }
        ok(same, "AMBIENT, DUB, AFRO, DOWNTEMPO, HALFTIME: ATLAS's own"); }
    {   GrSet g = {0}; uint32_t was = 0, up = 1, any;
        for (b = 0; b < GR_BANKS; b++) for (y = 0; y <= 20; y += 5) { g.bank = b; g.y = y; g.x = 20; g.dens = 14; any = 0; for (s = 0; s < 16; s++) any |= gr_hits(&g, s); ok(any, "every feel plays something"); }
        g.bank = 1; g.x = 20; g.y = 20;
        for (i = 0; i <= 20; i++) { uint32_t n = 0; g.dens = i; for (s = 0; s < 16; s++) n += (uint32_t)__builtin_popcount(gr_hits(&g, s) & 7u); if (n < was) up = 0; was = n; if (!i) ok(!n, "DENSITY 0: nothing"); }
        ok(up && was > 12, "DENSITY: more hits as it turns up");
        g.hats = 5; for (s = 0, i = 0; s < 16; s++) i += gr_hits(&g, s) >> DR_HATS & 1u; ok(i == 5, "EUCLID HATS 5: five in the bar");
        g.fill = 10; for (s = 0, i = 0; s < 16; s++) i |= gr_fill(&g, gr_hits(&g, s), 2, s) != gr_hits(&g, s); ok(!i, "DRUM FILL: not in the third bar");
        for (b = 3, i = 0; b < 64; b += 4) for (s = 0; s < 16; s++) i |= (gr_fill(&g, gr_hits(&g, s), b, s) != gr_hits(&g, s)) << (s < 12); ok(i == 1, "only on a fourth bar's last beat"); }

    /* a reel to DRUMS and back */
    ok(!pb_at(PB_EDIT, PG_KIT) && pb_n(PB_EDIT) == 1, "EDIT: VOICE alone while no drums");
    drums(0);
    ok(rl_reel[0].sound == RS_DRUMS && rl_reel[0].len == 384, "an empty reel: four bars of groove");
    ok(pb_n(PB_EDIT) == 7 && pb_at(PB_EDIT, PG_KIT) == 3, "EDIT: the drum pages too");
    sw_page = PG_KIT; frame(); knob[K_RL_RING] = 1; frame(); ok(sw_page == PG_VOICE, "another reel up: VOICE"); knob[K_RL_RING] = 0; frame();
    knob[K_RL_SOUND] = RS_REED; frame(); ok(!rl_reel[0].len && rl_reel[0].sound == RS_REED, "and back: empty again");
    rl_reel[0].len = 13 * 24; (void)rl_add(0, 300, 24, 60, 20); frame();
    knob[K_RL_SOUND] = RS_DRUMS; frame(); ok(rl_reel[0].len == 384 && rl_reel[0].n == 1, "a 13-beat loop: 16, its note kept");
    knob[K_RL_SOUND] = RS_PAD; frame(); ok(rl_reel[0].len == 312 && rl_reel[0].n == 1 && rl_note[0].at == 300, "and back: as it was");
    knob[K_RL_SOUND] = RS_DRUMS; frame(); rl_erase(0); ok(!rl_reel[0].len && rl_reel[0].sound == RS_PAD, "ERASE: the groove gone");
    drums(0);
    rl_said[0] = 0; rl_move(MV_ADD, 0); ok(!strcmp(rl_said, "DRUMS"), "ADD: says why not"); rl_said[0] = 0; rec_press(); ok(!strcmp(rl_said, "DRUMS") && !rl_arm, "REC: the same");
    for (i = 1; i < 6; i++) rl_reel[i].len = 24;
    rl_reel[0].age = 60000; ok(rl_free_reel(RL_REELS) != 0, "no new loop takes its place"); rl_reel[0].age = 0;
    for (i = 1; i < 6; i++) rl_reel[i].len = 0;
    knob[K_RL_PITCH] = 30; frame(); frame(); ok(!rl_reel[0].n, "PITCH writes nothing on it");

    /* the timing: DUB, steppers: a kick a beat */
    knob[K_DR_BANK] = 1; knob[K_DR_X] = 5; knob[K_DR_Y] = 15; knob[K_DR_DENS] = 10; frame();
    walk(0, 383.9f, 0.031f); if (cnt[0] != 16 || cnt[1] != 4) printf("  %u kicks, %u snares\n", cnt[0], cnt[1]); ok(cnt[0] == 16 && cnt[1] == 4, "four bars: 16 kicks, 4 snares");
    walk(0, 3840.0f, 0.047f); ok(cnt[0] == 160, "forty bars: none lost or twice at the splice");
    walk(0, 383.9f, 1.0f); ok(cnt[0] == 16, "a MIDI clock's whole ticks");
    walk(0, 48.0f, 0.031f); { uint32_t a = first_at[1]; rl_reel[0].flags |= RLF_REV; walk(0, 96.0f, 0.031f); ok(first_at[1] != a && cnt[0] == 4, "REVERSE: the bar backwards"); rl_reel[0].flags = 0; }
    knob[K_EU_HATS] = 16; knob[K_DR_SWING] = 20; frame(); walk(0, 11.9f, 0.031f); ok(cnt[2] == 2, "SWING: the second hat on its way"); walk(0, 9.0f, 0.031f); ok(cnt[2] == 1, "late"); knob[K_EU_HATS] = 0; knob[K_DR_SWING] = 0; frame();
    rl_reel[0].age = 65000; knob[K_AG_DROP] = 10; frame(); walk(0, 3840.0f, 0.05f); ok(cnt[0] < 100 && cnt[0] > 0, "worn: hits go missing"); rl_reel[0].age = 0; frame();

    /* the sound */
    knob[K_REVERB] = 0; knob[K_ECHO] = 0; knob[K_DR_BANK] = 1; for (i = 0; i < 30; i++) frame();
    sw_groove = 1; audio(4.0f); { double d = sq, dp = pk;
        ok(d > 0.002, "it sounds"); rl_mute = 1; audio(1.0f); audio(1.0f); ok(sq < 0.0005, "MUTE: silence"); rl_mute = 0;
        knob[K_RL_LEVEL] = 0; for (i = 0; i < 5; i++) frame(); audio(0.5f); audio(1.0f); ok(sq < 0.0005, "REEL LEVEL 0: silence"); knob[K_RL_LEVEL] = 16; for (i = 0; i < 5; i++) frame();
        for (i = 0; i < KK_TYPES; i++) { knob[K_KICK] = i; frame(); audio(0.5f); audio(4.0f); printf("  kick %-6s rms %.4f peak %.3f\n", KK_NAME[i], sq, pk); ok(pk < 0.52, "no louder than the ceiling"); }
        knob[K_KICK] = KK_SOFT; sw_groove = 0; audio(1.0f);
        knob[K_RL_RING] = 1; frame(); rl_reel[1].len = 384; (void)rl_add(1, 0, 380, 48, 22); (void)rl_add(1, 0, 380, 55, 22); (void)rl_add(1, 0, 380, 63, 22); rl_reel[0].flags |= RLF_MUTE; { uint32_t l = rl_reel[0].len; rl_reel[0].len = 0; sw_groove = 1; audio(2.0f); audio(4.0f); rl_reel[0].len = l; }
        printf("  a PAD chord: rms %.4f peak %.3f; the drums: rms %.4f peak %.3f (%+.1f dB)\n", sq, pk, d, dp, 20 * log10(d / sq));
        ok(fabs(20 * log10(d / sq)) < 5.0, "the groove within 5 dB of a PAD chord"); }
    {   /* the sends: the kick dry */
        float e0; rl_erase(1); drums(0); sw_groove = 0; audio(20.0f);
        knob[K_RL_ECHO] = 20; frame(); reels_drum(E.reels, 0, DR_KICK, 1.0f, 0); { float L[BLOCK] = {0}, R[BLOCK] = {0}, a[BLOCK] = {0}, c[BLOCK] = {0}, v[BLOCK] = {0}; for (e0 = 0, i = 0; i < 40; i++) { reels_block(E.reels, L, R, a, c, v, BLOCK); } for (i = 0; i < BLOCK; i++) e0 += fm_fabsf(a[i]) + fm_fabsf(v[i]); if (e0 > 1e-6f) printf("  %g\n", e0); ok(e0 < 1e-6f, "the kick: none into the sends");
        reels_drum(E.reels, 0, DR_SNARE, 1.0f, 0); for (e0 = 0, i = 0; i < 4; i++) reels_block(E.reels, L, R, a, c, v, BLOCK); for (i = 0; i < BLOCK; i++) e0 += fm_fabsf(a[i]); ok(e0 > 0.001f, "the snare: into them"); } }
    {   /* the keys play it */
        cw.drum = 0; key_on(1, 41, 100, 0); ok(cw.drum == 1, "the first white key: the kick"); cw.drum = 0; key_on(3, 43, 100, 0); ok(cw.drum == 2, "the next: the snare");
        cw.drum = 0; key_on(KB_MIDI + 42, 42, 100, 0); ok(cw.drum == 4, "MIDI 42: the hats"); key_take(); ok(!rl_heard_any(0), "ADD hears none of it"); key_off(0); }
    {   char v[16]; knob[K_CR_1] = CO_DRUM1; frame(); sw_val_text(K_CR_1, v); ok(!strcmp(v, "KICK"), "crow: KICK"); knob[K_CR_1] = CO_MAX; frame(); sw_val_text(K_CR_1, v); ok(!strcmp(v, "PERC") && cw_kind(CO_MAX) == CO_DRUM, "to PERC"); knob[K_CR_1] = 0; }
    {   /* a preset keeps it */
        static uint8_t t[PR_SLOT_LEN]; knob[K_DR_BANK] = 6; knob[K_DR_SWING] = 7; knob[K_KK_TUNE] = 20; knob[K_SN_SEND] = 3; frame(); drums(2);
        pr_pack(t); pr_pack_tape(t); rl_clear(); sw_init(); frame(); pr_unpack(t, 1); pr_unpack_tape(t);
        ok(rl_reel[2].sound == RS_DRUMS && rl_reel[2].len == 384 && knob[K_DR_BANK] == 6 && knob[K_DR_SWING] == 7 && knob[K_KK_TUNE] == 20 && knob[K_SN_SEND] == 3, "a preset keeps the groove"); }
    {   /* TWIN: two grooves */
        knob[K_RL_RING] = 2; frame(); rl_move(MV_TWIN, 0); for (i = 0, s = 0; i < 6; i++) s += rl_reel[i].sound == RS_DRUMS && rl_reel[i].len; ok(s == 3 - (rl_reel[0].sound != RS_DRUMS), "TWIN: another groove, a little fast"); }
    printf("drums_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
