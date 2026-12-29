/* SPDX-License-Identifier: GPL-3.0-only
 * LIGHTS (app_host.py; make test): SAVE + LFO, the buttons' faint glow and the keys' with it; the page stays; kept at power-off, by the log and by a save */
#include <stdio.h>
#include <sys/mman.h>
static uint8_t nor[0x100000];
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { memset(nor + o, 0xFF, 4096); return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { while (n--) nor[o++] &= *p++; return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = nor[o + i]; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }
static void frames(int n) { while (n--) { fm1_ms += 17; app_frame(fm1_ms); } }
static void press(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; frames(2); }
static void let(uint32_t b) { fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; frames(2); }
static int glow(int from, int to) { int n = 0; for (uint32_t c = 0; c < sizeof fm1_led; c++) for (uint32_t r = 1; r < 5u; r++) if (FM1_KEYMAP[r][c] >= from && FM1_KEYMAP[r][c] < to) n += fm1_led_dim[0][c] >> r & 1; return n; }
static void next(void) { press(SW_BTN_SAVE); press(SW_BTN_LIGHTS); let(SW_BTN_LIGHTS); let(SW_BTN_SAVE); }
static void again(void) { sw_lights = 2u; app_boot_settings(); app_boot_storage(); frames(5); }

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    static const uint8_t WANT[7] = {255, 63, 15, 3, 63, 15, 3}; uint32_t page, i;
    for (i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    memset(nor, 0xFF, sizeof nor);
    fm1_ms = 1000; app_boot_settings(); app_boot_storage(); app_boot_state(); frames(200);
    ok(sw_lights == 2u && fm1_led_dim_mask[0] == 15u && glow(0, 14) == 14 && !glow(14, 41), "power-on: MID, the fourteen buttons, no key");
    page = sw_page;
    for (i = 1; i <= 7u; i++) {
        const uint32_t l = (2u + i) % 7u; next();
        ok(sw_lights == l && fm1_led_dim_mask[0] == WANT[l] && glow(0, 14) == 14 && glow(14, 41) == (l > 3u ? 27 : 0), "SAVE + LFO: the next");
        ok(!strcmp(REC.corner[3], LIGHT_NAME[l]) && !strcmp(REC.corner_br2, l > 3u ? "LIGHTS+KEYS" : "LIGHTS"), "  and it says so");
        ok(sw_page == page, "  the page stays");
        frames(60); again(); ok(sw_lights == l, "  back at power-on");
    }
    next(); next(); next(); frames(100);
    { uint8_t *im = cv_work(); if (pr_read(PR_MAIN, im)) { pr_seal(im); pr_write(im); again(); ok(sw_lights == 5u && nor[PR_MAIN + PR_LOG] == 0xFFu, "kept by a save too, its log empty"); } else ok(0, "the presets' sector is there"); }
    press(SW_BTN_LIGHTS); let(SW_BTN_LIGHTS); ok(sw_page != page && sw_lights == 5u, "LFO alone: its page, as ever");
    printf("lights: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
