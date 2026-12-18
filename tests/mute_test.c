/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the DRUMS and BASS mute keys, the last two black keys (app_host.py; make test). While PLAY runs a tap waits
 * for the bar line (the other part plays on), a second tap before it changes nothing; SAVE held or stopped: at once;
 * DRUM BANK and BASS LEVEL untouched; CC 28 / 29 at once; INIT clears them; the five macro keys still play. */
#include <stdio.h>
#include <math.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }

/* the hits heard: each new drum hit and bass note, with the bar and 16th it came on */
static uint32_t dr_n, bs_n, dr_bar, dr_st, bs_bar, bs_st;
static float dr_amp[4]; static uint32_t bs_was;
static void block(void)
{
    static int32_t o[2 * BLOCK];
    app_audio_block(o, BLOCK, 0);
    for (int k = 0; k < 4; k++) {
        if (E.drums.v[k].on && E.drums.v[k].amp > dr_amp[k] + 0.01f) { dr_n++; dr_bar = sw_bars; dr_st = sw_step; }
        dr_amp[k] = E.drums.v[k].on ? E.drums.v[k].amp : 0.0f;
    }
    if (bs_left > bs_was) { bs_n++; bs_bar = sw_bars; bs_st = sw_step; }
    bs_was = bs_left;
}
static uint32_t blocks;
static void frame(void) { fm1_ms += 17; app_frame(fm1_ms); }
static void run(float sec) { int b = (int)(sec * 44100 / BLOCK); for (int i = 0; i < b; i++) { if (blocks++ % 23u == 0u) frame(); block(); } }
static void to_step(uint32_t st) { int guard = 400000; while (sw_step != st && guard--) { if (blocks++ % 23u == 0u) frame(); block(); } }
static uint32_t black(uint32_t n) { uint32_t k, p = 0; for (k = 0; k < 27u; k++) if (sw_key_black(k) && p++ == n) return 1u << k; return 0; }
static void tap(uint32_t n)
{
    fm1_in.notes |= black(n); fm1_in.notes_pressed |= black(n); frame();
    fm1_in.notes &= ~black(n); frame();
}
static const uint32_t DRUMS_KEY = MV_COUNT + MACROS, BASS_KEY = MV_COUNT + MACROS + 1u;

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024; knob[K_PATTERN] = PAT_SKANK;   /* SKANK: the groove's stabs (power-on: HAND) */

    ok(MACROS == 5u && black(BASS_KEY) && !black(BASS_KEY + 1u), "eleven black keys: four moves, five macros, two mutes");
    knob[K_DR_BANK] = 1; knob[K_DR_DENS] = 20; knob[K_BS_LEVEL] = 12; knob[K_BS_DENS] = 20;
    sw_groove = 1; sw_restart = 1; run(3);
    ok(dr_n > 8 && bs_n > 2, "the groove: drums and bass play");

    /* DRUMS tapped mid-bar: they play to the bar line, then stop; the bass plays on */
    to_step(6); uint32_t bar = sw_bars; tap(DRUMS_KEY);
    ok(mu_pend && !(mu_on & MU_DRUMS), "tapped mid-bar: waits for the bar line");
    dr_n = 0; to_step(15); run(0.02f); ok(dr_n > 0 && dr_bar == bar && dr_st >= 12u, "the drums play to the end of the bar");
    to_step(0); dr_n = bs_n = 0; run(2);
    ok(mu_on & MU_DRUMS && !mu_pend, "muted on the bar line");
    ok(dr_n == 0, "muted: no drum hits");
    ok(bs_n > 0, "the bass plays on");
    ok(knob[K_DR_BANK] == 1 && knob[K_BS_LEVEL] == 12, "DRUM BANK and BASS LEVEL untouched");

    /* back on the next bar line, not before */
    to_step(9); bar = sw_bars; tap(DRUMS_KEY); dr_n = 0;
    to_step(15); ok(dr_n == 0, "brought back: silent until the bar line");
    run(2); ok(dr_n > 0 && !(mu_on & MU_DRUMS), "back on the next bar");
    ok(mu_on == 0, "nothing muted");

    /* BASS the same; two taps before the bar line: nothing changes */
    to_step(4); tap(BASS_KEY); to_step(0); bs_n = dr_n = 0; run(2);
    ok((mu_on & MU_BASS) && bs_n == 0 && dr_n > 0, "BASS muted on the bar line, the drums play on");
    to_step(3); tap(BASS_KEY); tap(BASS_KEY); ok(!mu_pend, "tapped twice: no change waiting");
    to_step(0); run(1); ok(mu_on & MU_BASS, "still muted");
    tap(BASS_KEY); to_step(0); bs_n = 0; run(2); ok(bs_n > 0 && !mu_on, "BASS back");

    /* SAVE held: at once */
    to_step(5); fm1_in.buttons |= 1u << SW_BTN_SAVE; tap(DRUMS_KEY); fm1_in.buttons &= ~(1u << SW_BTN_SAVE);
    ok((mu_on & MU_DRUMS) && !mu_pend, "SAVE held: muted at once");
    fm1_in.buttons |= 1u << SW_BTN_SAVE; tap(DRUMS_KEY); fm1_in.buttons &= ~(1u << SW_BTN_SAVE);
    ok(!mu_on && !mu_pend, "SAVE held: back at once");

    /* MIDI: CC 28 and 29 at once, each on its own */
    mf_cc(29, 127); frame(); ok(mu_on == MU_BASS, "CC 29 127: the bass muted at once");
    mf_cc(28, 100); mf_cc(29, 0); frame(); ok(mu_on == MU_DRUMS, "CC 28 and 29 in one frame: both taken");
    mf_cc(28, 0); frame(); ok(!mu_on && !mu_pend, "CC 28 0: back");

    /* stopped: at once; a wait left when PLAY stops is done then */
    to_step(7); tap(BASS_KEY); ok(mu_pend, "waiting");
    sw_groove = 0; frame(); ok(mu_on == MU_BASS && !mu_pend, "PLAY stopped: the wait done at once");
    tap(BASS_KEY); ok(!mu_on, "stopped: a tap acts at once");

    /* INIT clears them */
    tap(DRUMS_KEY); ok(mu_on == MU_DRUMS, "muted"); sw_init(); ok(!mu_on && !mu_pend, "INIT: nothing muted");

    /* the five macro keys still play; the old SWAY and SWELL keys move no knobs */
    fm1_in.notes |= black(MV_COUNT + 4u); fm1_in.notes_pressed |= black(MV_COUNT + 4u); frame();
    ok(mc_held == 1u << 4, "DARK, the fifth macro key, held");
    fm1_in.notes &= ~black(MV_COUNT + 4u); frame(); ok(!mc_held, "DARK let go");
    fm1_in.notes |= black(DRUMS_KEY); fm1_in.notes_pressed |= black(DRUMS_KEY); frame();
    ok(!mc_held, "the DRUMS key is no macro"); fm1_in.notes &= ~black(DRUMS_KEY); frame();

    printf("mute_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
