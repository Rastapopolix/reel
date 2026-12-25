/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the maker's mark (app_host.py; make test). At power-on the label prints SOFT WAX, then turns into the mark
 * (MARK_LABEL) before the flood; ABOUT's KNOB 1: left the mark (MARK_ABOUT, dark on light in NIGHT and DAY), the
 * words in the middle, right the manual's code; it stops at either end. OCT+ alone moves the octave; with SAVE it
 * doesn't, and SAVE doesn't open PRESETS. */
#include <stdio.h>
#include <math.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
static uint16_t fb[240 * 240];
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
    for (uint32_t r = 0; r < h; r++) for (uint32_t c = 0; c < w; c++) fb[(y + r) * 240u + x + c] = p[r * w + c];
}
static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }
static void frames(int n) { while (n--) { fm1_ms += 17; app_frame(fm1_ms); } }
static void turn1(int by) { fm1_in.enc_steps[2] += by; frames(3); }
static void press(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; frames(1); }
static void let(uint32_t b) { fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; frames(1); }
static void save_oct_up(void) { press(SW_BTN_SAVE); press(SW_BTN_OCTUP); let(SW_BTN_OCTUP); let(SW_BTN_SAVE); frames(2); }

static uint16_t boot[240 * 240];
static void boot_at(uint32_t ms)                        /* the power-on picture at ms, both strips */
{
    for (int y = 0; y < 240; y += 120) boot_strip(boot + y * 240, y, 120, 1, 0, ms);
}

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms);

    /* power-on (Reel): PHASE: the deck's six rings as dots under the head, growing into dashes, drifting apart; REEL */
    for (int day = 0; day < 2; day++) {
        sw_day = (uint8_t)day; sw_theme(); frames(1);
        const uint16_t A = rg_ink(&REC, 0, 0), F = rg_ink(&REC, 5, 0), acc = rg_ink(&REC, 6, 0), bg = dk_tone(&REC, DT_GROUND);
        int a0 = 0, a1 = 0, f1 = 0, other = 0, moved = 0, head0, head1, name0, name1;
        boot_at(100u);
        for (int i = 0; i < 240 * 240; i++) a0 += boot[i] == A;
        head0 = boot[10 * 240 + 120] == acc;
        boot_at(BOOT_DOTS + 50u);
        int dots = 0; for (int i = 0; i < 240 * 240; i++) dots += boot[i] == A;
        boot_at(BOOT_DOTS + BOOT_GROW);
        for (int i = 0; i < 240 * 240; i++) { a1 += boot[i] == A; f1 += boot[i] == F; }
        head1 = boot[20 * 240 + 120] == acc; name0 = 0;
        for (int i = 0; i < 240 * 240; i++) name0 += boot[i] == A && i / 240 >= 106 && i / 240 < 127 && i % 240 > 80 && i % 240 < 160;
        static uint16_t was[240 * 240]; memcpy(was, boot, sizeof was);
        boot_at(BOOT_END - 10u);
        name1 = 0;
        for (int i = 0; i < 240 * 240; i++) {
            moved += boot[i] != was[i];
            name1 += boot[i] == A && i / 240 >= 106 && i / 240 < 127 && i % 240 > 80 && i % 240 < 160;
            other += boot[i] != bg && boot[i] != A && boot[i] != F && boot[i] != acc && boot[i] != rg_ink(&REC, 1, 0) && boot[i] != rg_ink(&REC, 2, 0) && boot[i] != rg_ink(&REC, 3, 0) && boot[i] != rg_ink(&REC, 4, 0);
        }
        ok(a0 == 0 && head0, day ? "DAY power-on: first the head, alone" : "power-on: first the head, alone");
        ok(dots > 50 && a1 > dots * 5, "the rings as dots, then as dashes");
        ok(f1 > 100 && !name0 && head1, "all six rings; the middle empty until REEL");
        ok(moved > 500 && name1 > 150, "they drift apart; REEL in the middle");
        ok(!other, "nothing but the ground, the six inks and the accent");
    }
    sw_day = 0; sw_theme();
    ok(BOOT_END <= 2300u && BOOT_FLOOD == BOOT_END && BOOT_NAME < BOOT_BUILD && BOOT_BUILD < BOOT_END, "power-on: about two seconds");

    /* ABOUT: KNOB 1 left the mark, right the code */
    frames(200);                                        /* (the power-on over) */
    sw_page = PG_ABOUT; sw_turned = 0; frames(4);
    ok(REC.help == 1u && !strcmp(REC.h_foot, "< MARK  MANUAL >"), "ABOUT: the words, the knob's way to the mark and the manual");
    ok(rec_text_w(REC.h_foot, 1) <= 144, "the foot fits the card");
    for (int day = 0; day < 2; day++) {
        sw_day = (uint8_t)day; sw_theme(); frames(2);
        turn1(-1);
        ok(REC.help == 3u && !REC.h_title[0], "KNOB 1 left: the mark");
        frames(6);
        uint16_t paper = swap16(SW_PAPER), black = swap16(SW_BLACK);
        int o = 120 - MARK_ABOUT_N / 2, st = (MARK_ABOUT_N + 7) / 8, ink = 0, hit = 0, light = 0, lit = 0;
        for (int y = 0; y < MARK_ABOUT_N; y++) for (int x = 0; x < MARK_ABOUT_N; x++) {
            int b = (MARK_ABOUT[y * st + (x >> 3)] >> (x & 7)) & 1; uint16_t c = fb[(o + y) * 240 + o + x];
            if (b) { ink++; hit += c == black; } else { int dx = 2 * x - MARK_ABOUT_N + 1, dy = 2 * y - MARK_ABOUT_N + 1; if (dx * dx + dy * dy < (MARK_ABOUT_N - 12) * (MARK_ABOUT_N - 12)) { light++; lit += c == paper; } }
        }
        ok(ink > 2000 && hit == ink, day ? "DAY: the mark in ink" : "NIGHT: the mark in ink");
        ok(lit > light * 95 / 100, day ? "DAY: on paper (a disc on the dark card)" : "NIGHT: on the card's paper");
        turn1(-1); ok(REC.help == 3u, "further left: stays");
        turn1(1); ok(REC.help == 1u, "right: the words");
        turn1(1); ok(REC.help == 2u && !strcmp(REC.h_title, "MANUAL"), "right again: the manual's code");
        turn1(1); ok(REC.help == 3u && REC.h_pic && !strcmp(REC.h_foot, "1 SEEKING THE OX"), "further right: the first ox-herding picture");
        turn1(1); ok(REC.help == 3u && !strcmp(REC.h_foot, "2 FINDING THE TRACKS"), "and on: the second (all ten, always)");
        turn1(-1);
        turn1(-1); ok(REC.help == 2u, "left: the code again");
        turn1(-1);
    }

    /* the ten ox-herding pictures: past the code, all ten; the sixth the mark itself; the names round the rim */
    {
        static const char *const NAME[10] = {"1 SEEKING THE OX", "2 FINDING THE TRACKS", "3 SEEING THE OX", "4 CATCHING THE OX", "5 TAMING THE OX",
                                             "6 RIDING HOME", "7 THE OX FORGOTTEN", "8 BOTH FORGOTTEN", "9 BACK TO THE SOURCE", "10 INTO THE MARKET"};
        uint32_t k;
        sw_day = 0; sw_theme(); sw_page = PG_ABOUT; ab_view = 0; frames(2);
        for (int t = 0; t < 14; t++) turn1(1);
        ok(ab_view == 11 && REC.help == 3u && !strcmp(REC.h_foot, NAME[9]), "all ten, the tenth last; no further");
        for (k = 0; k < 10u; k++) {
            ab_view = 2 + (int32_t)k; frames(3);
            ok(!strcmp(REC.h_foot, NAME[k]), "each picture: its number and name");
            {   /* round the rim: every pixel of the name between the picture (88) and the screen's edge (120), none lost */
                static uint16_t ring[240 * 240];
                int in = 0, out = 0, lo = 999, hi = 0;
                memset(ring, 0, sizeof ring);
                rec_strip_arc(ring, 0, 240, NAME[k], REC_ARC_RB, 1, 1, REC_RIM_SEMI);   /* (with its halo: the widest it draws) */
                for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) if (ring[y * 240 + x]) {
                    int d2 = (2 * x - 239) * (2 * x - 239) + (2 * y - 239) * (2 * y - 239), d = (int)fm_sqrtf((float)d2) / 2;
                    if (d > 88 && d < 108) in++; else out++;
                    if (y < lo) lo = y;
                    if (y > hi) hi = y;
                }
                ok(in > 60 && !out && lo > 120, "the name round the bottom of the rim, inside the screen, clear of the picture");
            }
            if (k == 5u) ok(!REC.h_pic, "the sixth: the herdboy, the mark itself");
            else {
                ok(REC.h_pic == ox_buf && ox_unpack(k) == sizeof ox_buf, "unpacked whole, its bytes all used");
                uint32_t ink = 0; for (uint32_t i = 0; i < sizeof ox_buf; i++) ink += (uint32_t)__builtin_popcount(ox_buf[i]);
                ok(ink > 1500u && ink < 20000u, "ink on paper, not a blank");
            }
        }
        { int o = 120 - MARK_ABOUT_N / 2, st = (MARK_ABOUT_N + 7) / 8, ink = 0, hit = 0;   /* drawn as the mark is */
          ab_view = 2; frames(6); uint16_t black = swap16(SW_BLACK);
          for (int y = 0; y < MARK_ABOUT_N; y++) for (int x = 0; x < MARK_ABOUT_N; x++)
              if ((ox_buf[y * st + (x >> 3)] >> (x & 7)) & 1) { ink++; hit += fb[(o + y) * 240 + o + x] == black; }
          ok(ink > 1500 && hit == ink, "the first picture drawn on the card, in ink"); }
        for (int t = 0; t < 14; t++) turn1(-1);
        ok(ab_view == -1 && REC.help == 3u && !REC.h_pic, "all the way left: the herdboy, as ever");
        ab_view = 0; frames(2);
    }

    /* SAVE + OCT+: nothing (it put the mark on Soft Wax's record): no octave, no PRESETS */
    uint32_t pg0 = PG_RCREC;
    sw_day = 0; sw_theme(); sw_page = pg0; sw_turned = 0; frames(4);
    { int oct = sw_octv;
      save_oct_up();
      ok(sw_octv == oct, "with SAVE, OCT+ leaves the octave");
      ok(sw_page == pg0 && sw_page != PG_PRESETS, "and SAVE doesn't open PRESETS");
      press(SW_BTN_OCTUP); let(SW_BTN_OCTUP); frames(2);
      ok(sw_octv == oct + 1, "OCT+ alone: an octave up, as before"); }
    printf("mark_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
