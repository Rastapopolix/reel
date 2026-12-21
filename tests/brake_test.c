/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the BRAKE, SAVE + PLAY (app_host.py; make test). PLAY stops; over one beat the echoes are caught and slow
 * to a standstill (TAPE, RESAMPLE: their speed, and so their pitch, falls with the record; DIGITAL: they fade), the
 * dry parts fade, the record stops within the beat where it leaves it, then the lines are emptied. PLAY during it:
 * the motor back on. A stab, key or PLAY brings the dry parts back. Plain STOP still rests the record on the bar line,
 * and SAVE + PLAY stopped just starts. */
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

static double pw;
static void frame(void)
{
    app_frame(fm1_ms);                              /* (the audio moves fm1_ms on, as the FM-1's does)*/
    static int32_t o[2 * BLOCK];
    for (int i = 0; i < 23; i++) { app_audio_block(o, BLOCK, 0); for (int j = 0; j < 2 * BLOCK; j++) { double v = o[j] / 32768.0; pw += v * v; } }
}
static void frames(int n) { while (n--) frame(); }
static void press(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; frame(); }
static void let(uint32_t b) { fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; frame(); }
static void brake(void) { press(SW_BTN_SAVE); press(SW_BTN_PLAY); let(SW_BTN_PLAY); let(SW_BTN_SAVE); }
static float echo_y(void) { float m = 0.0f; for (int i = 0; i < 4; i++) m = fmaxf(m, fabsf(E.delay.ln[i].y)); return m; }
static float rate(void) { float m = 0.0f; for (int i = 0; i < 4; i++) m = fmaxf(m, E.delay.ln[i].rate); return m; }
static uint32_t level_ok(float want) { for (int i = 0; i < 4; i++) if (E.delay.p.l[i].level > want + 1e-3f) return 0; return 1; }

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
    for (int i = 0; i < (int)LP_MAX; i++) { lp_root[i] = (uint8_t)(i % 4 == 2 ? 60 : 0); lp_len[i] = 1; lp_vel[i] = 100; }
    knob[K_PATTERN] = PAT_LOOP; knob[K_LP_BARS] = 0;    /* (stabs: Soft Wax's SKANK, now from a one-bar loop) */
    uint32_t page0 = sw_page;

    /* plain STOP as before: the record rests on the bar line */
    press(SW_BTN_PLAY); let(SW_BTN_PLAY); frames(200);
    ok(sw_groove && echo_y() > 0.001f, "the groove: echoes sounding");
    press(SW_BTN_PLAY); let(SW_BTN_PLAY); frames(300);
    ok(!sw_groove && rv_run == 0u && sw_vpos16() == 0u, "STOP: the record at rest on the bar line");
    ok(E.m.brake == 1.0f, "STOP: no brake");

    /* the BRAKE */
    press(SW_BTN_PLAY); let(SW_BTN_PLAY); frames(240);
    float y0 = echo_y();
    brake();
    ok(!sw_groove && br_on, "SAVE + PLAY: stopped, braking");
    ok(sw_page == page0, "SAVE + PLAY: not a SAVE tap (PRESETS not opened)");
    uint32_t len = br_len, t0 = br_ms;
    ok(len >= 250u && len <= 1000u && fabsf((float)len - 4000.0f * sw_step_s) < 20.0f, "the brake: one beat");
    while (fm1_ms - t0 < len / 2u) frame();
    for (int i = 0; i < 4; i++) ok(E.delay.p.l[i].hold == 1, "half way: every line caught");
    ok(rate() > 0.3f && rate() < 0.7f, "half way: the echoes at about half speed");
    ok(E.brake_now > 0.3f && E.brake_now < 0.7f, "half way: the dry parts half faded");
    ok(rv_run == 2u && rv_v > 0.0f, "half way: the record still slowing");
    while (fm1_ms - t0 < len - 60u) frame();
    ok(rate() < 0.15f, "near the end: the echoes nearly still");
    ok(level_ok(0.6f), "near the end: the echoes fading");
    while (br_on) frame();
    ok(fm1_ms - t0 <= len + 40u, "over in a beat");
    frames(3);
    ok(rv_run == 0u, "the record stopped within the beat");
    ok(sw_vpos16() != 0u, "where the brake left it, not the bar line");
    frames(10);
    ok(echo_y() < 1e-4f && y0 > 2e-4f, "the lines emptied");   /* (2e-4: sounding, with the loop's stabs; 1e-4: emptied) */
    ok(E.brake_now < 0.01f, "the dry parts silent");
    for (int i = 0; i < 4; i++) ok(E.delay.p.l[i].hold == 0 && E.delay.p.l[i].speed == 1.0f, "the lines let go, back to speed");
    frames(30);
    ok(E.brake_now < 0.01f, "the dry parts stay silent (no release tail back)");

    /* a stab brings the dry parts back */
    ev_put(EV_STAB, 48); frames(3); ev_put(EV_RELEASE, 0);
    ok(E.m.brake == 1.0f && E.brake_now > 0.9f, "a stab: the dry parts back");

    /* PLAY during the brake: the motor back on */
    press(SW_BTN_PLAY); let(SW_BTN_PLAY); frames(240);
    brake();
    while (fm1_ms - br_ms < br_len / 2u) frame();
    press(SW_BTN_PLAY); let(SW_BTN_PLAY);
    ok(sw_groove && !br_on && E.m.brake == 1.0f, "PLAY while braking: running again");
    frames(6);
    for (int i = 0; i < 4; i++) ok(E.delay.p.l[i].hold == 0 && E.delay.p.l[i].speed == 1.0f, "PLAY while braking: the lines let go");
    frames(60);
    ok(echo_y() > 2e-4f, "PLAY while braking: echoes again");

    /* DIGITAL: no speed, the echoes fade over the beat */
    knob[K_CHARACTER] = DC_DIGITAL; frames(120);
    float lv[4]; for (int i = 0; i < 4; i++) lv[i] = E.delay.p.l[i].level;
    brake();
    while (fm1_ms - br_ms < br_len / 2u) frame();
    for (int i = 0; i < 4; i++) ok(fabsf(E.delay.p.l[i].level - lv[i] * br_b) < 0.02f, "DIGITAL: the echoes fade with the brake");
    while (br_on) frame();
    knob[K_CHARACTER] = DC_TAPE;

    /* SAVE + PLAY stopped: just starts */
    E.m.brake = 1.0f;
    brake();
    ok(sw_groove && !br_on, "SAVE + PLAY stopped: PLAY");
    press(SW_BTN_PLAY); let(SW_BTN_PLAY); frames(300);
    ok(rv_run == 0u && sw_vpos16() == 0u, "after a brake, plain STOP: the bar line again");

    printf("brake_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
