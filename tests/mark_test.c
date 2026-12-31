/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the power-on, then the maker's mark (app_host.py; make test). ABOUT's KNOB 1: left the mark (mark.h, each cell in
 * its ink, by night and day and in every palette), the words in the middle, right the manual's code; it stops at either
 * end. OCT+ alone moves the octave; with SAVE it doesn't, and SAVE doesn't open PRESETS. */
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
    ok(REC.help == 1u && !strcmp(REC.h_foot, "< MARK  MONITOR >"), "ABOUT: the words, the knob's way to the mark and on");
    ok(rec_text_w(REC.h_foot, 1) <= 144, "the foot fits the card");
    for (int day = 0; day < 2; day++) {
        sw_day = (uint8_t)day; sw_theme(); frames(2);
        turn1(-1);
        ok(REC.help == 3u && !REC.h_title[0], "KNOB 1 left: the mark");
        for (int pal = 0; pal < (int)DK_PALS; pal++) {
            int wrong = 0, reels = 0, ground = 0;
            sw_pal = (uint8_t)pal; sw_theme(); frames(6);
            for (int y = 0; y < 110; y++) for (int x = 0; x < MARK_N; x++) {   /* (the words are under it) */
                int v = MARK[(y * MARK_N + x) >> 1] >> (x & 1 ? 4 : 0) & 15; uint16_t c = swap16(fb[2 * y * 240 + 2 * x]);
                wrong += fb[2 * y * 240 + 2 * x] != fb[(2 * y + 1) * 240 + 2 * x + 1];
                if (!v) { ground++; wrong += c != swap16(dk_tone(&REC, DT_GROUND)); }
                else if (v < 8) { reels += v < 7; wrong += c != swap16(rg_ink(&REC, v - 1, 0)); }
                else wrong += c == swap16(rg_ink(&REC, v - 8, 0));
            }
            ok(!wrong && reels > 1500 && ground > 5000, day ? "DAY: the mark, each cell in its ink on paper" : "NIGHT: the mark, each cell in its ink");
        }
        sw_pal = 0; sw_theme(); frames(2);
        turn1(-1); ok(REC.help == 3u, "further left: stays");
        turn1(1); ok(REC.help == 1u, "right: the words");
        turn1(1); ok(REC.help == 1u && !strcmp(REC.h_title, "MONITOR"), "right again: MONITOR"); turn1(1); ok(REC.help == 2u && !strcmp(REC.h_title, "MANUAL"), "on: the manual's code");
        turn1(1); ok(REC.help == 2u && ab_view == 1, "further right: stays");
        turn1(-1); turn1(-1);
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
