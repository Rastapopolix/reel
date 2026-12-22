/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the BRAKE, SAVE + PLAY (app_host.py; make test). PLAY stops; over one beat the reels, the keys and the echoes slow
 * and sink in pitch, fading, then the echoes are emptied and it is silent. PLAY during it: the motor back on. A key brings
 * the level back, and so does the quiet after it. Plain STOP still rests the deck on the bar line. */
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

static float peak;
static uint32_t blocks;
static void block(void) { static int32_t o[2 * BLOCK]; app_audio_block(o, BLOCK, 0); for (int i = 0; i < 2 * BLOCK; i++) { float s = fabsf((float)o[i]) / 32767.0f; if (s > peak) peak = s; } }
static void frame(void) { app_frame(fm1_ms); }                /* (16 ms) */
static void run(float sec) { int b = (int)(sec * 44100 / BLOCK); for (int i = 0; i < b; i++) { if (blocks++ % 23u == 0u) frame(); block(); } }
static void beats(float n) { run(4.0f * sw_step_s * n); }
static void press(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; frame(); }
static void let(uint32_t b) { fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; frame(); }
static void tap(uint32_t b) { press(b); let(b); }
static uint32_t key_at(int black, uint32_t n) { uint32_t k, p = 0; for (k = 0; k < 27u; k++) if (!!sw_key_black(k) == black && p++ == n) return k; return 0; }
static void down(uint32_t k) { fm1_in.notes |= 1u << k; fm1_in.notes_pressed |= 1u << k; frame(); fm1_in.notes_pressed = 0; }
static void up(uint32_t k) { fm1_in.notes &= ~(1u << k); frame(); }
static void black(uint32_t mv) { down(key_at(1, mv)); up(key_at(1, mv)); }
static void saveblack(uint32_t mv) { press(SW_BTN_SAVE); black(mv); let(SW_BTN_SAVE); }
static void undo(void) { press(SW_BTN_SAVE); press(SW_BTN_OCTDN); let(SW_BTN_OCTDN); let(SW_BTN_SAVE); }
static void play(uint32_t w, float hold) { down(key_at(0, w)); beats(hold); up(key_at(0, w)); block(); frame(); }
static int said(const char *w) { return !strcmp(rl_said, w); }
static int held(int bus, float *lo) { int n = 0; *lo = 999.0f; for (int k = 0; k < RL_V; k++) { const RlVoice *v = &E.reels->v[k]; if (v->gate > 0.0f && v->bus == bus) { n++; if (v->note < *lo) *lo = v->note; } } return n; }
static void boot(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_storage(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
}
int main(void)
{
    boot();
    for (uint32_t r = 0; r < 3u; r++) { rl_reel[r].len = 4u * RL_TPB; rl_reel[r].echo = 16; for (uint32_t k = 0; k < 4u; k++) (void)rl_add(r, k * RL_TPB, RL_TPB, 50 + 4 * r + k, 25); }
    uint32_t page0 = sw_page; knob[K_REVERB] = 0; frame();   /* (the reverb rings on after a brake, as a room does) */
    tap(SW_BTN_PLAY); run(5.0f); peak = 0; run(1.0f); ok(peak > 0.02f, "playing"); float p0 = peak;
    tap(SW_BTN_PLAY); run(6.0f); ok(!sw_groove && rv_run == 0u && sw_vpos16() == 0u && E.m.brake == 1.0f, "STOP: the deck at rest on the bar line, no brake");
    tap(SW_BTN_PLAY); run(5.0f);
    press(SW_BTN_SAVE); press(SW_BTN_PLAY); let(SW_BTN_PLAY); let(SW_BTN_SAVE);
    ok(!sw_groove && br_on && sw_page == page0, "SAVE + PLAY: stopped, braking, the page stays");
    uint32_t len = br_len, t0 = br_ms; ok(len >= 250u && len <= 1000u && fabsf((float)len - 4000.0f * sw_step_s) < 20.0f, "over one beat");
    while (fm1_ms - t0 < len / 2u) run(0.01f);
    ok(E.reels->run > 0.2f && E.reels->run < 0.8f && E.delay.p.run > 0.2f && E.delay.p.run < 0.8f, "half way: the voices and the echoes at about half speed");
    while (br_on) run(0.01f); run(0.3f);
    ok(fm1_ms - t0 < len + 900u && rv_run == 0u, "over in a beat, the deck still"); peak = 0; run(0.5f); printf("  playing %.3f, after the brake %.6f\n", p0, peak); ok(peak < 0.002f, "silent");
    run(0.5f); ok(!E.reels->sounding && E.m.brake == 1.0f, "nothing left, the level back"); peak = 0; run(1.0f); ok(peak < 0.002f, "and still silent");
    down(key_at(0, 3)); run(1.5f); ok(peak > 0.005f, "a key: heard"); up(key_at(0, 3)); run(1.0f);
    tap(SW_BTN_PLAY); run(3.0f); press(SW_BTN_SAVE); press(SW_BTN_PLAY); let(SW_BTN_PLAY); let(SW_BTN_SAVE); run(0.3f); tap(SW_BTN_PLAY); ok(sw_groove && !br_on && E.m.brake == 1.0f, "PLAY while braking: running again"); run(3.0f); peak = 0; run(1.0f); ok(peak > 0.02f && E.reels->run > 0.99f, "at speed");
    tap(SW_BTN_PLAY); run(5.0f); press(SW_BTN_SAVE); press(SW_BTN_PLAY); let(SW_BTN_PLAY); let(SW_BTN_SAVE); ok(sw_groove && !br_on, "SAVE + PLAY stopped: PLAY");
    printf("brake_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
