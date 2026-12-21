/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: OCT+ held and a black key pressed: that key's card, the key doing nothing (no THROW, no mute, no macro
 * held), and OCT+ let go: no octave. Every key's card fits the disc; a macro's names its four settings as PERFORM has
 * them. A macro's kept moves: SAVE + OCT- (UNDO) puts its four settings back, again (REDO) keeps them once more
 * (app_host.py; make test). */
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
static uint32_t black(uint32_t n) { uint32_t k, p = 0; for (k = 0; k < 27u; k++) if (sw_key_black(k) && p++ == n) return 1u << k; return 0; }
static void key_down(uint32_t n) { fm1_in.notes |= black(n); fm1_in.notes_pressed |= black(n); frames(2); }
static void key_up(uint32_t n) { fm1_in.notes &= ~black(n); frames(2); }
static int same(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static int card_has(const char *w)
{
    for (uint32_t j = 0; j < HELP_LINES; j++)
        for (const char *t = REC.h_line[j]; *t; t++) { const char *a = t, *b = w; while (*b && *a == *b) { a++; b++; } if (!*b) return 1; }
    return 0;
}
int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    uint32_t i, j;
    for (i = 0; i < 3u; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_storage(); app_boot_state(); frames(200);

    for (j = 0; j < 11u; j++) {                         /* every card: it fits, under the key's printed label */
        hp_card = 0;
        CHECK(help_key(j), "black key %u: its card fits the disc", j);
    }
    help_key(MV_COUNT + 1u);
    CHECK(same(REC.h_title, "OP6: FILTER") && card_has("CUTOFF") && card_has("RESO"), "FILTER's card: its settings (%s)", REC.h_title);

    {   int ov = sw_octv; uint32_t mu = mu_wants();
        down(SW_BTN_OCTUP); key_down(MV_COUNT + MACROS);    /* the key that was DRUMS, OCT+ held */
        CHECK(REC.help && same(REC.h_title, "POLY: FREE"), "OCT+ held, POLY: its card, free in Reel (%s)", REC.h_title);
        CHECK(mu_wants() == mu, "and the drums not muted");
        key_up(MV_COUNT + MACROS);
        key_down(MV_COUNT + 1u);
        CHECK(same(REC.h_title, "OP6: FILTER") && !mc_held, "OP6: FILTER's card, the macro not held");
        up(SW_BTN_OCTUP);
        CHECK(!REC.help, "OCT+ let go: the card gone");
        CHECK(!mc_held, "the key still down from before: still no macro");
        key_up(MV_COUNT + 1u);
        CHECK(sw_octv == ov, "OCT+ let go after a card: no octave (%d)", sw_octv);
        key_down(MV_COUNT + 1u); CHECK(mc_held == 2u, "then pressed alone: FILTER held as ever"); key_up(MV_COUNT + 1u);
        frames(40);
    }

    {   uint32_t k[4], v0[4], v1[4];                    /* a kept macro, UNDO and REDO */
        for (j = 0; j < 4u; j++) { k[j] = mc_dest[1][j]; v0[j] = knob[k[j]]; }
        key_down(MV_COUNT + 1u);
        for (j = 0; j < 4u; j++) turn(j, 8);
        key_down(MV_HOLD); key_up(MV_HOLD);
        key_up(MV_COUNT + 1u); frames(40);
        int moved = 0;
        for (j = 0; j < 4u; j++) { v1[j] = knob[k[j]]; moved |= v1[j] != v0[j]; }
        CHECK(moved, "FILTER kept: its settings moved");
        down(SW_BTN_SAVE); down(SW_BTN_OCTDN); up(SW_BTN_OCTDN); up(SW_BTN_SAVE); frames(10);
        for (j = 0; j < 4u; j++) CHECK(knob[k[j]] == v0[j], "UNDO: setting %u back (%u, was %u)", j, knob[k[j]], v0[j]);
        down(SW_BTN_SAVE); down(SW_BTN_OCTDN); up(SW_BTN_OCTDN); up(SW_BTN_SAVE); frames(10);
        for (j = 0; j < 4u; j++) CHECK(knob[k[j]] == v1[j], "REDO: setting %u kept again (%u, was %u)", j, knob[k[j]], v1[j]);
    }
    printf("keyhelp: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
