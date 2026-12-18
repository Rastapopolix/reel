/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the held menus answer quickly (app_host.py; make test). A page button held: its pages on the label after
 * PB_LIST_MS (0.2 s), not before; a tap still its next page. A page moved (SELECT turned, a knob turned with the button
 * held, a button pressed): drawn on the next UI frame, not up to 33 ms later. Nothing moved: 30 frames a second. */
#include <stdio.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }
static void step(uint32_t ms) { fm1_ms += ms > 16u ? ms - 16u : 0u; app_frame(fm1_ms); }   /* (app_host: a frame adds 16 ms) */
static void frames(int n) { while (n--) step(17); }

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms);
    frames(200);
    {   /* GLO held: no list at 0.15 s, the list by 0.2 s */
        uint32_t b = 7u, id = PB_ID[b];             /* (GLO: PERFORM .. ABOUT) */
        sw_page = PG_PERFORM; frames(3);
        fm1_in.buttons |= 1u << id; fm1_in.pressed |= 1u << id; step(1);
        step(150);
        ok(!pb_list, "GLO held 0.15 s: no list yet (a tap still a tap)");
        step(55);
        ok(pb_list && REC.big, "GLO held 0.2 s: its pages on the label");
        ok(REC.b_inv, "the page menu: the label dark (unlike PERFORM's own list)");
        {   /* SELECT one detent: drawn on the next UI frame */
            uint32_t f;
            step(17); step(17);                     /* (a frame just drawn) */
            f = sw_frames;
            fm1_in.enc_steps[0] += 1; step(9);
            ok(sw_page == PG_FADERS, "SELECT with GLO held: FADERS");
            ok(sw_frames == f + 1u, "the move drawn at once, not at the next 33 ms");
            ok(REC.b_sel == 1u && !strcmp(REC.b_line[1], "FADERS"), "the label lights FADERS");
            f = sw_frames; step(9);
            ok(sw_frames == f, "nothing moved: no frame 9 ms on");
            fm1_in.enc_steps[2] += 1; step(9);
            ok(sw_page == PG_USBIN && sw_frames == f + 1u, "KNOB 1 with GLO held: USB IN, drawn at once");
        }
        fm1_in.buttons &= ~(1u << id); fm1_in.released |= 1u << id; frames(3);
        ok(sw_page == PG_USBIN && !pb_list && !REC.b_inv, "let go: USB IN stays, the label as ever");
        fm1_in.buttons |= 1u << id; fm1_in.pressed |= 1u << id; step(1); step(250);
        fm1_in.enc_steps[0] -= 8; step(17);
        fm1_in.buttons &= ~(1u << id); fm1_in.released |= 1u << id; frames(3);
        ok(sw_page == PG_PERFORM && REC.big && !REC.b_inv, "let go on PERFORM: its own list, paper as ever");
        sw_page = PG_USBIN; frames(3);
        fm1_in.buttons |= 1u << id; fm1_in.pressed |= 1u << id; step(1); step(100);
        fm1_in.buttons &= ~(1u << id); fm1_in.released |= 1u << id; frames(2);
        ok(sw_page == PG_MIDIOUT, "a tap (0.1 s): the next page, MIDI OUT");
    }
    {   /* idle: 30 frames a second */
        uint32_t f = sw_frames;
        frames(60);                                 /* (1.02 s) */
        if (!(sw_frames - f >= 25u && sw_frames - f <= 31u)) printf("  idle frames in 1.02 s: %u\n", sw_frames - f);
        ok(sw_frames - f >= 25u && sw_frames - f <= 31u, "idle: about 30 frames a second");
    }
    printf("menus_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
