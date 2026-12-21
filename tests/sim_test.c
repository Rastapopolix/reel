/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: PANEL and SIM CONTROL (the platform's panel_link.c; app.c sw_sim) (app_host.py; make test). A simulator's
 * PANEL 1 is answered and the panel streamed on channel 16 while the FM-1 plays as usual; PANEL 3 turns SIM CONTROL on:
 * the groove stops, the FM-1 takes none of its own panel (the turns and presses still go to the simulator), the card
 * shows; FX + GLO held 1 s and let go, or the simulator gone, gives the panel back. */
#include <stdio.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }

static void frame(void) { fm1_ms += 17; app_frame(fm1_ms); }
static void frames(uint32_t ms) { for (uint32_t t = 0; t < ms; t += 17) frame(); }
static void panel(uint32_t k)                           /* a simulator's PANEL k, as usb.c takes it */
{
    const uint8_t m[7] = {0xF0, 0x7D, 0x46, 0x4C, 75, (uint8_t)k, 0xF7};
    pn_hello_in(m, 7);
}
static uint32_t out[64], out_n;
static void drain(void)                                 /* the SysEx queue's packets, status | d1 << 8 | d2 << 16 */
{
    out_n = 0;
    while (so_r != so_w) { uint32_t p = sx_out_q[so_r++ % (sizeof sx_out_q / sizeof sx_out_q[0])]; if (out_n < 64u) out[out_n++] = p >> 8 & 0xFFFFFFu; }
}
static int sent(uint32_t st, uint32_t d1, uint32_t d2)
{
    for (uint32_t i = 0; i < out_n; i++) if (out[i] == (st | d1 << 8 | d2 << 16)) return 1;
    return 0;
}
static int same(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static void press(uint32_t id) { fm1_in.buttons |= 1u << id; fm1_in.pressed |= 1u << id; }
static void let_go(uint32_t id) { fm1_in.buttons &= ~(1u << id); fm1_in.released |= 1u << id; }

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
    usb.config = 1;
    const uint32_t PLAY = PN_BTN_DEF[PN_PLAY], FX = PN_BTN_DEF[PN_FX], GLO = PN_BTN_DEF[PN_GLO];

    /* PANEL 1: answered, then the panel streamed; the FM-1 plays itself as usual */
    frames(3000); drain();
    panel(1); frame(); drain();
    ok(pn.on && out_n == 3u, "PANEL 1: listening, answered (three packets)");
    ok(out[1] == (0x4Cu | 75u << 8 | 1u << 16), "  the answer: F0 7D 46 4C 4B 01 F7");
    uint32_t page = sw_page;
    fm1_in.enc_steps[0] = 1; frame(); frame(); drain();   /* (read in one frame, sent at the next's start) */
    ok(sent(0xBF, 20 + PN_SELECT, 1), "SELECT turned: CC 20 on channel 16");
    ok(sw_page != page, "  and the FM-1 turns its page too (no SIM CONTROL)");
    fm1_in.notes = 1u << 5; frame(); drain();
    ok(sent(0x9F, 5, 127), "a key: note 5 on channel 16");
    fm1_in.notes = 0; frame(); drain();
    ok(sent(0x8F, 5, 0), "  let go: its note off");

    /* PANEL 3: SIM CONTROL; the groove stops, the panel is the simulator's alone */
    sw_groove = 1; frames(500);
    panel(3); frame(); frame(); drain();
    ok(pn.sim.on == 1u && !sw_groove, "PANEL 3: SIM CONTROL on, the groove stopped");
    frame();
    ok(REC.help && same(REC.h_title, "SIM CONTROL"), "  the card shows");
    page = sw_page;
    press(PLAY); frame(); drain();
    ok(!sw_groove && sent(0xBF, 80 + PN_PLAY, 127), "  PLAY: the FM-1 doesn't start, the simulator is sent it");
    let_go(PLAY); frame(); drain();
    fm1_in.enc_steps[0] = 2; frame(); frame(); drain();
    ok(sw_page == page && sent(0xBF, 20 + PN_SELECT, 2), "  SELECT: the page stays, the turn is sent");
    panel(3); frames(100); drain();
    ok(pn.sim.on == 1u, "  PANEL 3 again: still on, once");

    /* FX + GLO held 1 s and let go: the panel back */
    press(FX); press(GLO); frames(600); panel(3);
    ok(pn.sim.on == 1u, "FX + GLO held 0.6 s: still on");
    frames(500); drain();
    ok(pn.sim.on == 2u, "  1 s: ended, waiting for both to be let go");
    ok(!sent(0xBF, 80 + PN_FX, 127) && !sent(0xBF, 80 + PN_GLO, 127), "  the pair never reaches the simulator");
    let_go(FX); frame();
    ok(pn.sim.on == 2u, "  one let go: still waiting");
    let_go(GLO); frame(); frame();
    ok(!pn.sim.on && !REC.help, "  both let go: the panel back, the card gone");
    press(PLAY); frame(); let_go(PLAY); frame();
    ok(sw_groove, "  PLAY plays the FM-1 again");
    sw_groove = 0; frame();

    /* the simulator gone (3 s without PANEL): SIM CONTROL ends, and PANEL stops */
    panel(3); frame(); frame();
    ok(pn.sim.on == 1u, "PANEL 3 again: SIM CONTROL on again");
    frames(3200);
    ok(!pn.on && !pn.sim.on, "  3 s without PANEL: the simulator gone, the panel back");

    printf("sim_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
