/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the MOSAIC look (app/rings.c): the deck's rings, the pages' tape, with six full, worn reels too; and how long a
 * frame takes beside the old deck's, on the PC. */
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
extern int fork(void); extern void _exit(int);
extern void *memcpy(void *, const void *, unsigned);
static uint8_t *nor;
static uint16_t fb[240 * 240];
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t off) { memset(nor + off, 0xFF, 4096); return 0; }
int sim_prog(uint32_t off, const uint8_t *p, uint32_t n) { while (n--) nor[off++] &= *p++; return 0; }
int sim_read(uint32_t off, uint8_t *p, uint32_t n) { memcpy(p, nor + off, n); return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
    for (uint32_t r = 0; r < h; r++) for (uint32_t c = 0; c < w; c++) fb[(y + r) * 240u + x + c] = p[r * w + c];
}
static void run(uint32_t ms)                            /* the main loop and the audio, side by side */
{
    static int32_t out[2 * BLOCK];
    static float owed;
    uint32_t end = fm1_ms + ms;
    while ((int32_t)(end - fm1_ms) > 0) {
        uint32_t t = fm1_ms;
        sw_cores = 2; sw_cpu_q8 = sw_cpu_peak_q8 = 182u;
        app_frame(fm1_ms);
        for (owed += (float)(fm1_ms - t) * 44.1f; owed >= (float)BLOCK; owed -= (float)BLOCK) app_audio_block(out, BLOCK, 0);
    }
}
static void press(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; run(40); fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; run(16); }
static void turn(uint32_t kn, int by) { fm1_in.enc_steps[kn + 1u] += by; run(16); }
static void key(uint32_t k, uint32_t ms) { fm1_in.notes |= 1u << k; fm1_in.notes_pressed |= 1u << k; run(ms); fm1_in.notes &= ~(1u << k); run(16); }
static void to(uint32_t step) { while (sw_step_now() != step) run(16); }

static int checks, fails;
static void ok(int c, const char *w) { checks++; if (!c) { fails++; printf("FAIL %s\n", w); } }
static void fill(uint32_t each, uint32_t len, int worn)   /* every reel its own length, each notes apiece (88 in all at most) */
{
    for (uint32_t r = 0; r < 6; r++) {
        rl_erase(r); rl_reel[r].len = (uint16_t)(RL_LEN[r] * RL_TPB); rl_reel[r].age = (uint16_t)(worn ? 9000u * r + 6000u : 0u);
        for (uint32_t k = 0; k < each; k++) (void)rl_add(r, k * rl_reel[r].len / each, len, 48u + (k * 7u + r) % 30u, 20u);
    }
}
static uint32_t count(uint16_t c, int x0, int y0, int x1, int y1) { uint32_t n = 0; for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) n += fb[y * 240 + x] == c; return n; }
static uint16_t ink(int s) { return rg_ink(&REC, s, 0); }
extern long clock(void);
static double frame_us(uint32_t pal) { static uint16_t b[240 * 120]; long t; REC.pal = (uint8_t)pal; t = clock(); for (int i = 0; i < 400; i++) { memset(b, 0, sizeof b); rec_strip(&REC, b, 0, 120, 1, 0, 0); memset(b, 0, sizeof b); rec_strip(&REC, b, 120, 120, 1, 0, 0); } t = clock() - t; REC.pal = sw_pal; return (double)t / 400.0; }
int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    uint32_t i, n;
    for (i = 0; i < 3u; i++) if (mmap((void *)(uintptr_t)IO[i][0], IO[i][1], PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) return 2;
    nor = mmap(0, 0x100000, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    memset(nor, 0xFF, 0x100000);
    fm1_ms = 1000u; app_boot_settings(); app_boot_storage(); app_boot_state(); run(5000);
    ok(!sw_pal && !strcmp(DK_PAL[0].name, "MOSAIC"), "MOSAIC at power-on");
    {   /* every palette is rings: the same picture cell for cell, only its inks its own; and no two reels, nor ACCENT, alike */
        static uint16_t was[240][240]; int same = 1, twins = 0;
        for (int day = 0; day < 2; day++) { sw_day = (uint8_t)day;
            for (int p = 0; p < (int)DK_PALS; p++) { sw_pal = (uint8_t)p; sw_theme(); if (p != 1) for (int a = 0; a < 7; a++) for (int b = 0; b < a; b++) twins += rg_ink(&REC, a, 0) == rg_ink(&REC, b, 0); }
            for (int p = 0; p < (int)DK_PALS; p++) { sw_pal = (uint8_t)p; sw_theme(); run(100); const uint16_t bg = dk_tone(&REC, DT_GROUND); if (!p) memcpy(was, fb, sizeof was); else for (int i = 0; i < 57600; i++) same &= (((uint16_t *)was)[i] == bg) == (((uint16_t *)fb)[i] == bg); } }
        sw_day = 0; sw_pal = 0; sw_theme(); ok(same, "SUNSET, OCEAN, MONO: the same rings"); ok(!twins, "  no two reels in one ink"); }
    {   /* only Tessera's colours (tools/gen_ui_palettes.py: MONO_INK, the MOSAICs, LIGHT_INKS), or a grey: WHITE's or CHARCOAL's shade */
        static const uint32_t T[] = {0xFFD020u, 0xF0F0F0u, 0x60FF80u, 0x88C0FFu, 0xFF7064u, 0xFF9028u, 0xFFB0D8u, 0xFF58B0u, 0xC096FFu, 0x40E0D0u, 0x00E6FFu, 0xFF5AE6u, 0xB4FF00u, 0xFF8C00u,
            0x222222u, 0x643C08u, 0x105422u, 0x1E328Cu, 0x8C102Eu, 0x642882u, 0x005054u, 0x000000u, 0xECE8DCu};
        int odd = 0, same = 0;
        for (uint32_t k = 0; k < DK_PALS * 12u + 2u * DT_N; k++) {
            const uint32_t c = k < DK_PALS * 12u ? DK_PAL[k / 12u].lead[k / 6u % 2u][k % 6u] : DK_TONE[(k - DK_PALS * 12u) / DT_N][(k - DK_PALS * 12u) % DT_N], hi = c >> 16 & 255u, g = c >> 8 & 255u, lo = c & 255u;
            uint32_t j; for (j = 0; j < sizeof T / sizeof *T && T[j] != c; j++) {}
            if (j == sizeof T / sizeof *T && !(hi >= g && g >= lo && hi - lo <= 12u)) { odd++; printf("  %06X\n", c); }
        }
        for (uint32_t k = 0; k < DK_PALS; k++) for (uint32_t d = 0; k != 1u && d < 2u; d++) for (uint32_t i = 0; i < 6u; i++) for (uint32_t j = 0; j < i; j++) same += DK_PAL[k].lead[d][i] == DK_PAL[k].lead[d][j];
        ok(!odd && !same, "every colour is one of Tessera's; six different reels in each palette");
    }
    {   /* every value of every setting in Tessera's one face: five letters at most, never two such side by side, no word cut anyhow */
        static uint8_t most[K_COUNT];
        int cut = 0;
        for (uint32_t k = 0; k < K_COUNT; k++) for (uint32_t c = 0; c < 2u && !sw_spare(k); c++) for (uint32_t x = 0; x <= K_MAX[k]; x++) {
            uint8_t was = knob[k], ch = knob[K_CHORD]; char v[20], t[12];
            knob[K_CHORD] = sw_kv[K_CHORD] = c ? 0 : CH_SCALE; knob[k] = sw_kv[k] = (uint8_t)x; sw_kf[k] = (float)x;
            sw_val_text(k, v); v[9] = 0; n = (uint32_t)rg_short(v, t); if (n && strlen(v) > 5u && !strncmp(v, t, 4)) { for (i = 0; i < 8u && strcmp(t, ((const char *[]){"NORM", "AMBI", "DOWN", "HALF", "MINI", "FILT", "RAND", "MIXO"})[i]); i++) {} if (i == 8u && strcmp(t, "QUAR") && strcmp(t, "TURN")) { cut++; printf("  %s: %s\n", sw_knob_name(k), v); } }
            if (strlen(t) > most[k]) most[k] = (uint8_t)strlen(t);
            knob[k] = sw_kv[k] = was; sw_kf[k] = was; knob[K_CHORD] = sw_kv[K_CHORD] = ch;
        }
        for (n = 0, i = 0; i < K_COUNT; i++) { if (most[i] > 5u) n++; if ((i & 3u) != 3u && most[i] > 4u && most[i + 1u] > 4u) { n++; printf("  %s, %s\n", sw_knob_name(i), sw_knob_name(i + 1u)); } }
        ok(!n && !cut, "every value fits its place, with air beside it");
        {   static const char *const T[][2] = {{"609 MS", ".61S"}, {"12.8 S", "13S"}, {"1.00%", "1.0%"}, {"0.20%", ".20%"}, {"1600HZ", "1.6K"}, {"PITCH F", "PT F"}, {"A-F 11-16", "11-16"}, {"120 BPM", "120"}, {"32 HITS", "32HIT"}};
            for (n = 0, i = 0; i < 9u; i++) { char t[12]; (void)rg_short(T[i][0], t); if (strcmp(t, T[i][1])) { n++; printf("  %s: %s\n", T[i][0], t); } }
            ok(!n, "and says the same"); }
    }
    fill(2, 48, 0); press(SW_BTN_PLAY); run(300);        /* each reel's note at 0 sounds */
    for (i = 0; i < 6u; i++) ok(count(ink((int)i), 124, 14 + 12 * (int)i - 4, 134, 14 + 12 * (int)i + 6) > 60u, "a sounding note: its ring thick just past the head");
    ok(count(ink(0), 100, 100, 140, 150) > 100u && !count(ink(1), 90, 90, 150, 150), "the middle: the chosen reel, in its ink");
    knob[K_RL_RING] = 3; run(200);
    ok(count(ink(3), 100, 100, 140, 150) > 100u && count(ink(3), 0, 222, 60, 240) > 40u, "D chosen: the middle and the words in D's ink");
    sw_page = PG_REEL; turn(1, 1); run(300);
    ok(REC.knobs_on && !REC.k_page && count(rg_ink(&REC, 6, 0), 0, 22, 60, 94) > 150u, "REEL: the knob turned in ACCENT");
    ok(count(ink(3), 26, 104, 240, 170) > 200u, "REEL: the chosen reel large"); 
    for (n = 0, i = 0; i < 6u; i++) if (i != 3u) n += count(ink((int)i), 26, 174, 240, 216) > 30u;
    ok(n == 5u, "REEL: the other five under it");
    sw_page = PG_REEL2; turn(1, 1); run(300);
    for (n = 0, i = 0; i < 6u; i++) n += count(ink((int)i), 26, 104 + (int)i * 56 / 3, 240, 118 + (int)i * 56 / 3) > 60u;
    ok(n == 6u && REC.k_page, "REEL 2: all six strips, each on its row");
    /* ATTACK and RELEASE stay what the screen says they are (Theo 2026-12-25: it went to another setting) */
    sw_page = PG_DECK; sw_turned = 0; run(9000); press(4); run(100);
    ok(sw_page == PG_WEAR && REC.knobs_on && REC.k_tab_n == 4 && !REC.k_tab_on, "ENV: WEAR, AGEING, LAYERS, SHED (VOICE is EDIT's alone)");
    press(6); run(100); ok(sw_page == PG_VOICE, "EDIT: VOICE"); turn(3, 2); run(60); ok(REC.k_mark == 3 && !strcmp(REC.k_tabs[1], "ATTACK") && !strcmp(REC.k_label[2], "ATK"), "KNOB 3: ATTACK");
    n = knob[K_RL_RING]; fm1_in.enc_steps[1] += 1; run(60); ok(knob[K_RL_RING] == (n + 1u) % 6u, "ALGORITHM right: the next letter"); fm1_in.enc_steps[1] -= 1; run(60); ok(knob[K_RL_RING] == n, "left: the one before");
    rl_ring_turn(1); run(60); ok(!strncmp(REC.k_tabs[0], "REEL ", 5), "ALGORITHM turned: the reel named");
    turn(4, 1); run(60); ok(REC.k_mark == 4 && !strcmp(REC.k_tabs[1], "RELEASE"), "KNOB 4 straight after: RELEASE, not the reel's sound");
    n = knob[K_FEEDBACK]; sw_cc_knob[K_FEEDBACK] = 100; run(60); ok(knob[K_FEEDBACK] != n && REC.k_mark == 4 && !strcmp(REC.k_tabs[1], "RELEASE"), "a CC meanwhile: its setting moves, the screen stays");
    run(3000); sw_cc_knob[K_FEEDBACK] = 60; run(60); ok(!strcmp(REC.k_tabs[1], "FEEDBACK"), "a CC with no hand on a knob: shown as before");
    press(4); run(60); ok(sw_page == PG_WEAR, "ENV: WEAR at once"); press(4); run(60); ok(sw_page == PG_AGEING, "again: AGEING"); press(6); run(60); ok(sw_page == PG_VOICE && REC.k_tab_n == 1, "EDIT: VOICE"); press(4); run(60); ok(sw_page == PG_AGEING, "ENV from there: where it was");
    fm1_in.enc_steps[0] -= 1; run(60); ok(sw_page == PG_WEAR, "SELECT: among ENV's");
    /* SOUND's own knob shows VOICE's dials on any page: KNOB 1-4 then turn those (Theo 2026-12-26: ATTACK turned DECK's ECHO) */
    for (i = 0; i < 4u; i++) {
        static const uint32_t PG[] = {PG_DECK, PG_SPACE, PG_FADERS, PG_ABOUT};
        uint32_t kn;
        for (kn = 2; kn <= 4u; kn++) {
            uint8_t was[K_COUNT];
            sw_page = PG[i]; sw_turned = 0; run(12000);
            fm1_in.enc_steps[6] += 1; run(60); ok(sw_page == PG[i] && REC.knobs_on && !strcmp(REC.k_label[2], "ATK"), "SOUND: VOICE's dials, the page the same");
            memcpy(was, knob, K_COUNT); turn(kn, knob[K_RL_SOUND + kn - 1u] ? -1 : 1); run(60);
            for (n = 0; n < K_COUNT && (n == K_RL_SOUND + kn - 1u ? knob[n] != was[n] : knob[n] == was[n]); n++) {}
            ok(n == K_COUNT, "then a knob: the setting shown, and no other");
            ok(sw_page == PG_VOICE && REC.k_mark == kn && pb_cur == PB_EDIT, "and VOICE stays");
        }
    }
    sw_page = PG_DECK; sw_turned = 0; run(9000); fm1_in.enc_steps[6] += 1; run(3000); n = knob[K_ECHO]; turn(3, n ? -1 : 1);
    ok(sw_page == PG_DECK && knob[K_ECHO] != n, "SOUND's dials gone again: DECK's own ECHO");
    knob[K_RL_RING] = 0; sw_page = PG_DECK; run(9000);
    fill(14, 30, 1); rl_reel[2].flags |= RLF_REV; rl_reel[4].speed = 26; rl_reel[5].flags |= RLF_FROZEN;
    for (i = 0; i < 40u; i++) { sw_page = i & 1u ? PG_REEL : i & 2u ? PG_WEAR : PG_DECK; if (sw_page != PG_DECK) turn(1 + (i >> 2) % 4u, i & 8u ? 3 : -3); run(700); }   /* (anything out of bounds: the sanitizers') */
    for (i = 0; i < 6u; i++) { rl_erase(i); rl_reel[i].len = i & 1u ? 1u : RL_TICKS; rl_reel[i].speed = 25u + (i & 1u); (void)rl_add(i, 0, i & 1u ? 1u : RL_TICKS, 127, 31); }
    sw_page = PG_REEL; turn(1, 1); run(500); sw_page = PG_WEAR; turn(1, 1); run(500);
    ok(1, "a loop of one tick, one of 170 beats, at DOUBLE and HALF: drawn");
    sw_page = PG_DECK; fill(14, 30, 1); run(9000);
    ok(!REC.knobs_on, "the deck again");
    {   double a = frame_us(0), b = frame_us(1), c; REC.knobs_on = 1; REC.k_page = 0; c = frame_us(0); REC.k_page = 1; { double d = frame_us(0); REC.knobs_on = 0;
        printf("  a frame on this PC, six full reels: rings %.0f us, REEL %.0f, six strips %.0f; the old deck %.0f\n", a, c, d, b); } }
    {   /* the corners: a dial each at rest; on DECK a turn is seen there, the rings still drawn; another page's opens it */
        const uint16_t w = ink(6);
        fill(4, 24, 0); knob[K_RL_RING] = 0; sw_page = PG_DECK; run(12000);
        #define DIAL(x, y) count(ink(0), 2 * (x) - 15, 2 * (y) - 15, 2 * (x) + 16, 2 * (y) + 16)
        ok(!REC.knobs_on && DIAL(7, 17) > 120u && DIAL(112, 17) > 120u && DIAL(7, 104) > 120u && DIAL(112, 104) > 120u && !count(w, 0, 0, 240, 240), "a dial in every corner");
        turn(2, 3); run(60); ok(REC.knobs_on && REC.k_mark == 2 && count(w, 170, 0, 240, 52) > 200u && !count(w, 0, 60, 240, 240) && count(ink(5), 60, 60, 180, 190) > 40u, "DECK: the turn in its corner, the rings there");
        sw_page = PG_VOICE; run(12000); turn(2, 1); run(60); ok(REC.k_page == 1 && !count(ink(0), 0, 190, 4, 216), "VOICE: its page opens"); }
    {   /* MONO: the same screens, the chosen reel white, the others grey, nothing else */
        uint32_t w, g, all;
        fill(4, 60, 0); knob[K_RL_RING] = 2; sw_pal = 1; sw_theme(); sw_page = PG_DECK; run(12000);
        ok(!strcmp(DK_PAL[1].name, "MONO") && ink(2) == ink(6) && ink(0) != ink(6) && ink(0) == ink(5), "MONO: two shades");
        w = count(ink(2), 0, 0, 240, 240) + count(rg_ink(&REC, 2, 1), 0, 0, 240, 240); g = count(ink(0), 0, 0, 240, 240); all = count(fb[0], 0, 0, 1, 1);
        (void)all; ok(w > 1500u && g > 1500u && w + g + count(swap16(SW_BLACK), 0, 0, 240, 240) == 57600u, "its deck: no colour");
        knob[K_RL_RING] = 0; rl_ring_turn(1); ok(knob[K_RL_RING] == 1u, "ALGORITHM right: A, B, C, as in MOSAIC");
        sw_page = PG_REEL; turn(1, 1); run(60); ok(count(ink(0), 8, 170, 22, 214) > 40u, "REEL: letters by the thin strips");
        sw_pal = 0; sw_theme(); run(40); }
    {   /* the setup pages, the page menu, a card: whole pages, no disc and no deck behind them; their dials in the corners at rest */
        const uint16_t c = ink(0);
        fill(4, 24, 0); knob[K_RL_RING] = 0; run(40);
        for (i = 0; i < 2u; i++) {
            sw_page = i ? PG_FADERS : PG_PRESETS; turn(1, 1); run(60);
            ok(REC.big && REC.knobs_on && !count(ink(1), 0, 0, 240, 240) && !count(ink(5), 0, 0, 240, 240) && count(c, 0, 106, 240, 200) > 300u, i ? "FADERS: a page" : "PRESETS: a page"); }
        sw_page = PG_PERFORM; turn(2, 1); run(60); ok(!count(ink(1), 0, 0, 240, 240) && count(c, 0, 106, 240, 214) > 300u, "PERFORM: its moves");
        for (i = 0; i <= K_MAX[K_PR_SLOT]; i++) { knob[K_PR_SLOT] = (uint8_t)i; sw_page = PG_PRESETS; sw_turned_ms = fm1_ms; run(60); ok(count(c, 0, 106, 240, 124) + count(c, 0, 124, 240, 200) > 200u, "every slot in sight"); }
        {   /* the four boxes the same whichever preset is loaded (it read "1LOADED" in the first, which cut SAVE's TURN); the list says LOADED */
            static uint16_t was[30][240]; const uint8_t cur = pr_cur; const uint32_t used = pr_used; uint32_t j, y;
            pr_used = 1u;
            for (j = 0; j < 2u; j++) {
                knob[K_PR_SLOT] = j ? K_MAX[K_PR_SLOT] : 0u; sw_page = PG_PRESETS; sw_turned = 0;
                pr_cur = 0xFF; sw_turned_ms = fm1_ms; run(60); for (y = 0; y < 30u; y++) memcpy(was[y], fb + (42u + y) * 240u, 480); n = count(c, 0, 106, 240, 214) + count(rg_ink(&REC, 0, 1), 0, 106, 240, 214);
                pr_cur = knob[K_PR_SLOT]; sw_turned_ms = fm1_ms; run(60); ok(!memcmp(was, fb + 42u * 240u, sizeof was), "PRESETS: a loaded preset leaves the boxes as they are");
                ok(count(c, 0, 106, 240, 214) + count(rg_ink(&REC, 0, 1), 0, 106, 240, 214) != n, "  and the list says which");
            }
            pr_cur = cur; pr_used = used; }
        knob[K_PR_SLOT] = 0; sw_page = PG_CROW; run(12000); ok(!REC.knobs_on && REC.map_on && count(c, 0, 0, 30, 50) > 100u, "CROW at rest: its dials on the deck");
        sw_page = PG_DECK; fm1_in.buttons |= 1u << PB_ID[PB_GLO]; fm1_in.pressed |= 1u << PB_ID[PB_GLO]; run(600);
        ok(REC.b_inv && !count(ink(1), 0, 0, 240, 240) && count(c, 0, 26, 108, 214) > 900u, "GLO held: all its pages");
        fm1_in.buttons &= ~(1u << PB_ID[PB_GLO]); fm1_in.released |= 1u << PB_ID[PB_GLO]; run(60); sw_page = PG_DECK; }
    {   /* PULSE and STEPS: the pulse's own, white; every place where it is; the rows take the dials' room at rest */
        const uint16_t w = ink(6);
        fill(0, 24, 0); for (i = 0; i < LP_MAX; i++) lp_root[i] = 0;
        knob[K_LP_BARS] = 0; knob[K_LP_QUANT] = 0; lp_root[4] = 60; lp_vel[4] = 127; lp_len[4] = 2; lp_root[8] = 60; lp_vel[8] = 40; lp_len[8] = 1;
        if (sw_groove) press(SW_BTN_PLAY);
        sw_page = PG_PULSE; sw_ptime = 1; run(12000);
        ok(!REC.knobs_on && REC.lw_on, "PULSE at rest: no dials");
        #define POST(j) count(w, 2 * (4 + 7 * (j) + 1), 28, 2 * (4 + 7 * (j) + 4), 204)
        ok(POST(4) > POST(8) && POST(8) > 40u && POST(5) < 20u && !POST(12), "a post a note, as high as it is hard");
        ok(!count(ink(0), 0, 0, 240, 240), "no reel's ink");
        knob[K_LP_BARS] = 2; lp_root[63] = 62; lp_vel[63] = 127; lp_len[63] = 3; run(100);
        ok(count(w, 2 * (4 + 7 * 15 + 1), 170, 2 * (4 + 7 * 15 + 4), 212) > 40u, "4 bars: the last place, on the last row");
        sw_page = PG_STEPS; run(100); ok(REC.knobs_on, "STEPS: its dials stay");
        for (i = 0; i < 64u; i++) { knob[K_ST_STEP] = (uint8_t)i; run(40); }
        ok(count(w, 2 * (4 + 105 - 1), 180, 2 * (4 + 105), 212) > 20u, "PLACE boxed, on any row"); }
    printf("mosaic_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
