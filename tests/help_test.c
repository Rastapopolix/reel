/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: help and the page buttons held (app_host.py; make test): every knob has a text and all of it fits. */
#include <stdio.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static void frames(int n) { while (n--) { fm1_ms += 16; app_frame(fm1_ms); } }
static void down(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; frames(1); }
static void up(uint32_t b) { fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; frames(3); }
static void turn(uint32_t kn, int by) { fm1_in.enc_steps[kn + 1u] += by; frames(3); }
static void select_by(int by) { fm1_in.enc_steps[0] += by; frames(3); }
int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    uint32_t i, was;
    for (i = 0; i < 3u; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_storage(); app_boot_state(); frames(200);
    for (i = 0; i <= PG_PERFORM; i++) for (uint32_t j = 0; j < 4u; j++) {
        uint32_t k = i * 4u + j;
        if (k < K_COUNT && sw_spare(k)) continue;       /* (an empty place: no card) */
        CHECK(help_knob(k), "%s KNOB %u (%s) has a text that fits", PAGE_NAME[i], j + 1u, REC.h_title);
        CHECK(str_len(REC.h_title) <= 12u, "%s fits the top", REC.h_title);
    }
    CHECK(help_wrap(HELP_SAVE), "SAVE's card fits");
    { static const char LONG[] = "one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen nineteen twenty twenty-one twenty-two twenty-three twenty-four twenty-five twenty-six twenty-seven twenty-eight";
      uint32_t n; hp_card = 0; n = help_wrap(LONG);
      CHECK(n >= 3u && !strcmp(REC.h_line[0], "one two three four") && !strcmp(REC.h_foot, "1/3 >"), "a long text: %u cards, the first (%s, %s)", n, REC.h_line[0], REC.h_foot);
      { char all[600] = ""; uint32_t c, j; for (c = 0; c < n; c++) { hp_card = c; help_wrap(LONG); for (j = 0; j < 7u; j++) if (REC.h_line[j][0]) { if (all[0]) strcat(all, " "); strcat(all, REC.h_line[j]); } }
        CHECK(!strcmp(all, LONG), "every word once, in order, over the cards"); }
      hp_card = 99; help_wrap(LONG); CHECK(REC.h_foot[0] == (char)('0' + n), "past the last: the last"); hp_card = 0; REC.h_foot[0] = 0; }
    frames(2);
    sw_page = PG_DECK; frames(1);
    sw_page = PG_ECHO; frames(1); down(2); CHECK(sw_page == PG_ECHO, "FX down on ECHO: not yet"); up(2); CHECK(sw_page == PG_SPACE, "let go: the next page");
    down(6); CHECK(sw_page == PG_VOICE, "another button: its page at once"); up(6); CHECK(sw_page == PG_VOICE, "and it stays");
    sw_page = PG_DECK; frames(1); was = knob[K_REVERB];
    { int ov = sw_octv; down(1); turn(4, 3);
      CHECK(REC.help && !strcmp(REC.h_title, "REVERB") && knob[K_REVERB] == was, "OCT+ held, KNOB 4: its help, its value alone");
      turn(4, 1); turn(4, -1); CHECK(REC.help && !strcmp(REC.h_title, "REVERB") && !REC.h_foot[0] && knob[K_REVERB] == was, "turned on, a one-card text: the same card, no foot");
      up(1); CHECK(!REC.help && sw_page == PG_DECK && sw_octv == ov, "let go: gone, the same page, no octave");
      down(1); up(1); CHECK(sw_octv == ov + 1, "OCT+ tapped: an octave up, as it comes up"); down(0); up(0); }
    sw_page = PG_ECHO; frames(1); down(2); frames(30); turn(1, 2); CHECK(sw_page == PG_TAPE && !REC.help && knob[K_REVERB] == was, "FX held, KNOB 1: among its pages (%u)", sw_page);
    turn(4, -1); CHECK(sw_page == PG_SPACE, "any knob, either way"); up(2); CHECK(sw_page == PG_SPACE, "let go: there");
    sw_page = PG_DECK; frames(1);
    sw_page = PG_REEL; frames(1); down(PB_ID[PB_ARP]); frames(30); CHECK(REC.big && !REC.help && REC.b_inv && !REC.b_title[0] && !strcmp(REC.b_line[0], "REEL") && !strcmp(REC.b_line[2], "REEL 3"), "ARP held: its pages, no title");
    select_by(1); CHECK(sw_page == PG_REEL2 && !strcmp(REC.b_line[REC.b_sel], "REEL 2"), "SELECT: among them"); select_by(9); CHECK(sw_page == PG_REELARP, "and no further");
    select_by(-1); up(PB_ID[PB_ARP]); CHECK(sw_page == PG_REEL3, "let go: there");
    down(7); frames(30); select_by(-5); CHECK(sw_page == PG_PERFORM, "GLO's first"); up(7); down(1); turn(4, 1); CHECK(!strcmp(REC.h_title, "DEPTH"), "PERFORM's help"); up(1);
    down(9); frames(40); CHECK(REC.help && !strcmp(REC.h_title, "SAVE HELD"), "SAVE held: what it does");
    CHECK(!strcmp(REC.h_line[0], "REC: TAP TEMPO") && !strcmp(REC.h_line[1], "ERASE: INIT") && !strcmp(REC.h_line[2], "GLO, OCT+: LOOK") && !strcmp(REC.h_line[4], "SEL: PAGE TIME") && !strcmp(REC.h_line[5], "LFO: LIGHTS") && !strcmp(REC.h_line[6], "EDIT: SCREEN OFF") && !strcmp(REC.h_foot, "1/2 >"), "SAVE's card: the first of two (%s, %s)", REC.h_line[6], REC.h_foot);
    { uint32_t pg0 = sw_page;
      select_by(1); CHECK(REC.help && !strcmp(REC.h_title, "SAVE HELD") && sw_page == pg0, "SELECT: the card turns, the page stays");
      CHECK(!strcmp(REC.h_line[0], "ARP: AUTO") && !strcmp(REC.h_line[1], "PLAY: BRAKE") && !strcmp(REC.h_line[2], "OCT-: UNDO") && !strcmp(REC.h_line[3], "MIDI CC: LEARN") && !strcmp(REC.h_line[4], "SEQ: USB HOST") && !strcmp(REC.h_line[5], "LOOP: TRIM") && !REC.h_line[6][0] && !strcmp(REC.h_foot, "2/2"), "the second (%s / %s, %s)", REC.h_line[0], REC.h_line[1], REC.h_foot);
      select_by(3); CHECK(!strcmp(REC.h_line[0], "ARP: AUTO"), "no further than the last");
      select_by(-1); CHECK(!strcmp(REC.h_line[0], "REC: TAP TEMPO"), "back to the first"); select_by(-2); CHECK(!strcmp(REC.h_line[0], "REC: TAP TEMPO") && sw_page == pg0, "and no further back");
      select_by(1); up(9); down(9); frames(40); CHECK(!strcmp(REC.h_line[0], "REC: TAP TEMPO"), "held again: from the first card"); up(9); sw_page = pg0; frames(3); }
    down(9); frames(40);
    sw_page = PG_DECK; was = knob_f[K_DK_TONE]; { uint32_t w0 = knob[K_DK_TONE]; turn(2, 1); CHECK(!REC.help && knob_f[K_DK_TONE] == was && knob[K_DK_TONE] == w0 + 1u, "a knob: a whole step (FINE is OCT-'s now), the card gone"); } up(9);
    { int ov = sw_octv; uint32_t w0 = knob[K_DK_TONE]; was = knob_f[K_DK_TONE]; frames(3);
      down(0); turn(2, 1); CHECK(knob_f[K_DK_TONE] == (was + 1u) % 8u && knob[K_DK_TONE] == w0 + (was == 7u), "OCT- held, KNOB 2: FINE, an eighth");
      up(0); CHECK(sw_octv == ov, "let go: no octave down");
      down(0); up(0); CHECK(sw_octv == ov - 1, "OCT- tapped: an octave down, as it comes up");
      down(0); frames(40); up(0); CHECK(sw_octv == ov - 1, "OCT- held 0.7 s, nothing turned: no octave (only a tap moves it)"); down(1); up(1); frames(3); }
    down(9); frames(3); turn(2, -1); up(9);   /* (DECK TONE back a step, SAVE held: the tests after as before) */
    CHECK(!strcmp(REC.k_tabs[REC.k_tab_on], "DECK TONE"), "the whole name at the foot");
    CHECK(sw_page == PG_DECK, "not a tap");
    down(9); up(9); CHECK(sw_page == PG_PRESETS && !REC.help, "SAVE tapped: PRESETS");
    /* ABOUT: GLO's last page. No settings: its knobs, held or not, touch nothing (they are past K_COUNT) */
    down(7); up(7); down(7); frames(30); select_by(9); up(7); frames(200); CHECK(sw_page == PG_ABOUT && REC.help == 1, "ABOUT, and it stays");
    CHECK(!strcmp(REC.h_title, "REEL") && !strcmp(REC.h_line[2], "BY THEO DAINIS") && !strcmp(REC.h_line[5], "GPL-3.0"), "its words fit (%s, %s)", REC.h_line[2], REC.h_line[5]);
    { uint8_t k0[K_COUNT]; uint32_t j; for (j = 0; j < K_COUNT; j++) k0[j] = knob[j];
      for (j = 1; j < 5u; j++) { turn(j, 1); turn(j, -1); down(1); turn(j, 1); up(1); down(0); up(0); sw_page = PG_ABOUT; }
      turn(1, 1); CHECK(REC.help == 1, "KNOB 1: MONITOR"); turn(1, 1); CHECK(REC.help == 2, "KNOB 1 on: the manual's code");
      for (j = 0; j < K_COUNT; j++) CHECK(k0[j] == knob[j], "ABOUT left knob %u alone", j); }
    sw_page = PG_AGEING; frames(200); CHECK(!strcmp(REC.corner[0], "AGEING") && !REC.help, "the page in the corner");
    sw_cpu_peak_q8 = 240u; frames(3); CHECK(!strcmp(REC.corner[0], "93%"), "the load while it is high (%s)", REC.corner[0]);
    printf("help_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
