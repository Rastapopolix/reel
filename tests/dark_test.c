/* SPDX-License-Identifier: GPL-3.0-only
 * SCREEN OFF and the battery (app_host.py; make test): SAVE + EDIT picks the time, kept by the log and by a save; the screen goes dark when nothing is touched,
 * the sound goes on, a touch only wakes it; never while a take records; ABOUT has the battery, and BATTERY LOW is said once */
#include <stdio.h>
#include <sys/mman.h>
static uint8_t nor[0x100000];
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { memset(nor + o, 0xFF, 4096); return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { while (n--) nor[o++] &= *p++; return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = nor[o + i]; return 0; }
static uint32_t drawn;
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) { drawn++; }
static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }
static void frames(int n) { while (n--) { fm1_ms += 17; app_frame(fm1_ms); } }
static void press(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; frames(2); }
static void let(uint32_t b) { fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; frames(2); }
static void next(void) { press(SW_BTN_SAVE); press(SW_BTN_DARK); let(SW_BTN_DARK); let(SW_BTN_SAVE); }
static void again(void) { sw_dark = 0; app_boot_settings(); app_boot_storage(); frames(5); }
static void idle(uint32_t min) { uint32_t i; for (i = 0; i < min * 60u; i++) { fm1_ms += 983u; frames(1); } }

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    uint32_t k, page, i; static uint32_t was[K_COUNT];
    for (i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    memset(nor, 0xFF, sizeof nor);
    fm1_ms = 1000; app_boot_settings(); app_boot_storage(); app_boot_state(); frames(200);
    ok(sw_dark == 0, "power-on: NEVER"); idle(70); ok(!ui_shut, "NEVER: lit after 70 minutes");
    page = sw_page;
    for (i = 1; i <= 5u; i++) {
        next(); ok(sw_dark == i % 5u && !strcmp(REC.corner[3], DARK_NAME[i % 5u]) && !strcmp(REC.corner_br2, "SCREEN OFF") && sw_page == page, "SAVE + EDIT: the next, said, the page stays");
        frames(60); again(); ok(sw_dark == i % 5u, "  back at power-on");
    }
    next(); next(); frames(100);
    { uint8_t *im = cv_work(); if (pr_read(PR_MAIN, im)) { pr_seal(im); pr_write(im); again(); ok(sw_dark == 2u, "kept by a save too"); } else ok(0, "the presets' sector"); }
    next(); frames(60); again(); ok(sw_dark == 3u, "changed after that save, kept");
    sw_dark = 1; frames(5);
    idle(4); ok(!ui_shut, "four minutes: lit"); idle(2); ok(ui_shut, "five: dark");
    i = drawn; frames(100); ok(drawn == i, "dark: nothing is drawn");
    for (k = 0; k < K_COUNT; k++) was[k] = knob[k];
    page = sw_page;
    fm1_in.enc_steps[1] += 1; frames(40); for (k = 0; k < K_COUNT && was[k] == knob[k]; k++) {}
    ok(k == K_COUNT, "the turn that wakes it turns nothing"); frames(60); ok(!ui_shut && drawn > i, "awake, drawn");
    idle(6); ok(ui_shut, "dark again"); press(SW_BTN_LIGHTS); frames(40); let(SW_BTN_LIGHTS); frames(5); ok(!ui_shut && sw_page == page, "a button wakes it, and does nothing else");
    press(SW_BTN_LIGHTS); let(SW_BTN_LIGHTS); ok(sw_page != page, "the next press counts");
    lp_arm = 1; for (i = 0; i < 6u * 60u; i++) { fm1_ms += 983u; lp_arm = 1; frames(1); } ok(!ui_shut, "a take recording: lit"); lp_arm = 0; frames(3);
    ok(ui_shut, "the take over, nothing touched since: dark");
    dev_batt = 570; frames(70); ok(sw_batt == 2 && !sw_low_ms, "two bars: nothing said"); dev_batt = 520; frames(200); ok(sw_batt == 2 && !sw_low_ms, "low while dark: not said yet");
    press(SW_BTN_LIGHTS); let(SW_BTN_LIGHTS);
    frames(20);
    for (i = 0; i < 70u && !sw_low_ms; i++) frames(1);
    frames(2);     frames(2); ok(sw_batt == 0 && !strcmp(REC.corner[3], "BATTERY") && !strcmp(REC.corner_br2, "LOW"), "the last bar gone: BATTERY LOW");
    k = sw_low_ms; frames(300); ok(sw_batt == 0 && (!sw_low_ms || sw_low_ms == k), "said once");
    /* ABOUT: the battery among the rest, on one card, the licence last */
    for (k = 0; k < 6u; k++) {
        uint32_t j, bat = 0, gpl = 0; sw_batt = (int8_t)((int)k - 1); hp_card = 0; sw_about();
        for (j = 0; j < HELP_LINES; j++) { bat += !strncmp(REC.h_line[j], "BATTERY ", 8) || !strcmp(REC.h_line[j], "ON USB POWER"); gpl += !strcmp(REC.h_line[j], "GPL-3.0"); }
        ok(bat == (k != 0) && gpl == 1u && hp_cards == 1u, "ABOUT: the battery, once known, and all on one card");
    }
    printf("dark: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
