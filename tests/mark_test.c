/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the maker's mark (app_host.py; make test). At power-on the label prints SOFT WAX, then turns into the mark
 * (MARK_LABEL) before the flood; ABOUT's KNOB 1: left the mark (MARK_ABOUT, dark on light in NIGHT and DAY), the
 * words in the middle, right the manual's code; it stops at either end. SAVE + OCT+ (not on SAVE's card): the mark on the
 * record's label in place of the chord and tempo, again for the chord; OCT+ alone still moves the octave, with SAVE it
 * doesn't, and SAVE doesn't open PRESETS. Not kept: power-on shows the chord. */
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
static int tex_is_mark(int day)                         /* the label's print, pixel for pixel the mark (DAY: inverted in the ring) */
{
    for (int i = 0; i < MARK_LABEL_N * MARK_LABEL_N; i++) {
        int x = i % MARK_LABEL_N, y = i / MARK_LABEL_N, dx = 2 * x - MARK_LABEL_N + 1, dy = 2 * y - MARK_LABEL_N + 1, d2 = dx * dx + dy * dy;
        int b = (MARK_LABEL[y * ((MARK_LABEL_N + 7) / 8) + (x >> 3)] >> (x & 7)) & 1;
        if (day && d2 <= 4 * 40 * 40 && d2 > 4 * 5 * 5) b = !b;
        if ((rec_tex[i] == 0) != b) return 0;          /* (made, then: print 0, paper its grain) */
    }
    return 1;
}

static uint16_t boot[240 * 240];
static void boot_at(uint32_t ms)                        /* the power-on picture at ms, both strips */
{
    for (int y = 0; y < 240; y += 120) boot_strip(boot + y * 240, y, 120, 1, 0, ms);
}
static int in_label(int x, int y) { float dx = x - 119.5f, dy = y - 119.5f; return (int)(2.0f * sqrtf(dx * dx + dy * dy) + 0.5f) <= 81; }   /* (as rec_r2) */
static int mark_bit(int x, int y) { int tx = x - 120 + 41, ty = y - 120 + 41; return (MARK_LABEL[ty * 11 + (tx >> 3)] >> (tx & 7)) & 1; }
static int pic_bit(int x, int y) { return (BOOT_PICTURE[30 * y + (x >> 3)] >> (x & 7)) & 1; }

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms);

    /* power-on: SOFT WAX on the label, then the mark */
    int n = 0, same_pic = 0, same_mark = 0, ink_mark = 0;
    boot_at(BOOT_LABEL + 200u);
    for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) if (in_label(x, y)) { n++; same_pic += boot[y * 240 + x] == (uint16_t)pic_bit(x, y); }
    ok(n > 4800 && same_pic == n, "power-on: the label printed (SOFT WAX)");
    boot_at(BOOT_MARK + 100u);
    { int m = 0, p = 0; for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) if (in_label(x, y) && mark_bit(x, y) != pic_bit(x, y)) { m += boot[y * 240 + x] == (uint16_t)mark_bit(x, y); p++; }
      ok(m > p / 4 && m < 3 * p / 4, "halfway: the label turning into the mark, a grain at a time"); }
    boot_at(BOOT_MARK + 200u);
    for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) if (in_label(x, y)) { same_mark += boot[y * 240 + x] == (uint16_t)mark_bit(x, y); ink_mark += mark_bit(x, y); }
    ok(same_mark == n && ink_mark > 800, "then the mark, whole");
    boot_at(BOOT_FLOOD + 200u);
    { int s = 0; for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) if (in_label(x, y)) s += boot[y * 240 + x] == (uint16_t)mark_bit(x, y);
      ok(s == n, "it stays through the flood"); }
    ok(BOOT_END <= 2300u && BOOT_MARK > BOOT_LABEL + 130u && BOOT_FLOOD >= BOOT_MARK + 400u, "power-on: about two seconds, the mark seen for half a second before the flood");

    /* ABOUT: KNOB 1 left the mark, right the code */
    frames(200);                                        /* (the power-on over) */
    sw_page = PG_ABOUT; sw_turned = 0; frames(4);
    ok(REC.help == 1u && !strcmp(REC.h_foot, "KNOB 1: < MARK  MANUAL >"), "ABOUT: the words, the knob's way to the mark and the manual");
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
        turn1(1); ok(REC.help == 2u, "further right: stays");
        turn1(-1);
    }

    /* SAVE + OCT+: the mark on the label, and back */
    uint32_t pg0 = PG_GROOVE;                         /* (a page of the record, not a card) */
    sw_day = 0; sw_theme(); sw_page = pg0; sw_turned = 0; frames(4);
    ok(!REC.mark && !tex_is_mark(0), "power-on: the chord on the label, not the mark");
    { int oct = sw_octv;
      save_oct_up();
      ok(REC.mark && tex_is_mark(0), "SAVE + OCT+: the mark on the label");
      ok(sw_octv == oct, "with SAVE, OCT+ leaves the octave");
      ok(sw_page == pg0 && sw_page != PG_PRESETS, "and SAVE doesn't open PRESETS");
      sw_day = 1; sw_theme(); frames(3);
      ok(tex_is_mark(1), "DAY: the mark printed again for the dark label");
      sw_day = 0; sw_theme(); frames(3);
      save_oct_up();
      ok(!REC.mark && !tex_is_mark(0), "again: the chord back");
      ok(sw_octv == oct, "the octave still left");
      press(SW_BTN_OCTUP); let(SW_BTN_OCTUP); frames(2);
      ok(sw_octv == oct + 1 && !REC.mark, "OCT+ alone: an octave up, as before"); }
    printf("mark_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
