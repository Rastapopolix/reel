/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the foot's tabs while a page button is held (app_host.py; make test). Each button held, SELECT turned
 * through its pages: the foot lists that button's pages, the page shown lit, on every page (STEPS too, whose dials stay
 * marked; ABOUT too, which has no knobs). No knob is marked as turned when none was (Theo: KIT showed KIT PERC, the
 * knob 99 being "none"). Let go: STEPS' foot is its STEP again. */
#include <stdio.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }
static void frames(int n) { while (n--) { fm1_ms += 17; app_frame(fm1_ms); } }

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms);
    frames(200);                                        /* (the power-on over) */
    for (uint32_t b = 0; b < PB_COUNT; b++) {
        uint32_t n = 0;
        while (n < 7u && PB_LIST[b][n] != 0xFF) n++;
        fm1_in.buttons |= 1u << PB_ID[b]; fm1_in.pressed |= 1u << PB_ID[b]; frames(30);   /* held: its list */
        fm1_in.enc_steps[0] -= 8; frames(4);            /* (to its first page) */
        for (uint32_t k = 0; k < n; k++) {
            char what[96];
            if (k) { fm1_in.enc_steps[0] += 1; frames(4); }
            int same = REC.k_tab_n == n && REC.k_tab_on == k && sw_page == PB_LIST[b][k];
            for (uint32_t t = 0; t < n && same; t++) same = !strcmp(REC.k_tabs[t], PAGE_NAME[PB_LIST[b][t]]);
            snprintf(what, sizeof what, "%s held: the foot its pages, %s lit", PAGE_NAME[PB_LIST[b][0]], PAGE_NAME[PB_LIST[b][k]]);
            ok(same, what);
            if (!same) printf("  foot: %u tabs, %u lit: %s %s\n", REC.k_tab_n, REC.k_tab_on, REC.k_tabs[0], REC.k_tab_n > 1 ? REC.k_tabs[1] : "");
            if (PB_LIST[b][k] != PG_STEPS && PB_LIST[b][k] != PG_BSTEPS && PB_LIST[b][k] != PG_PERFORM) {   /* (STEPS, BSTEP: the record stopped at STEP, its dial up) */
                snprintf(what, sizeof what, "%s: no knob marked, none turned", PAGE_NAME[PB_LIST[b][k]]);
                ok(!REC.k_mark, what);
            }
        }
        fm1_in.buttons &= ~(1u << PB_ID[b]); fm1_in.released |= 1u << PB_ID[b]; frames(4);
        if (PB_LIST[b][n - 1u] == PG_STEPS) ok(REC.k_tab_n == 2u && !strcmp(REC.k_tabs[1], "PLACE"), "let go on STEPS: its PLACE at the foot, as ever");
        sw_turned = 0; frames(2);
    }
    {   /* KIT, alone (the page whose fourth knob is number 99): not marked */
        sw_page = PG_KIT; sw_turned = 0; sw_turned_ms = fm1_ms; frames(3);
        ok(!REC.k_mark && REC.k_tab_n == 5u && !strcmp(REC.k_tabs[REC.k_tab_on], "KIT"), "KIT: its tabs (ARP's five), no knob marked");
    }
    printf("tabs_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
