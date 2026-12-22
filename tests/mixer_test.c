/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: DECK and MIX, HOME's pages (app_host.py; make test). MIX: each part's level, the squares of nothing, 0 silent;
 * DECK's TONE, ECHO and REVERB over everything; the reels' own under them. */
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

static float loud(float s) { peak = 0; run(s); return peak; }
int main(void)
{
    float a, b;
    boot(); knob[K_ECHO] = 0; knob[K_REVERB] = 0; knob[K_CHORUS] = 0; knob[K_WARP] = knob[K_JITTER] = knob[K_HISS] = 0;
    ok(pb_at(PB_HOME, PG_DECK) == 1u && pb_at(PB_HOME, PG_MIX) == 2u, "HOME: DECK, MIX");
    rl_reel[0].len = RL_TPB; rl_reel[0].att = 0; rl_reel[0].rel = 3; (void)rl_add(0, 0, RL_TPB - 4, 60, 25); frame();
    sw_groove = 1; run(1.0f); a = loud(3.0f); ok(a > 0.01f, "the reel plays");
    knob[K_MX_REELS] = 0; run(3.0f); ok(loud(2.0f) < 1e-3f, "REELS 0: silent"); knob[K_MX_REELS] = 8; run(1.0f); b = loud(3.0f); printf("  REELS 16: %.3f, 8: %.3f\n", a, b); ok(b > 0.35f * a && b < 0.65f * a, "REELS 8: half");
    knob[K_MX_REELS] = 0; run(3.0f); down(key_at(0, 5)); ok(loud(2.0f) > 0.01f, "the keys, still heard"); knob[K_MX_KEYS] = 0; run(1.0f); ok(loud(1.0f) < 1e-3f, "KEYS 0: silent"); up(key_at(0, 5)); knob[K_MX_KEYS] = 16; run(3.0f);
    lp_root[0] = 60; lp_len[0] = 4; lp_vel[0] = 100; ok(loud(5.0f) > 0.01f, "the pulse"); knob[K_MX_PULSE] = 0; run(3.0f); ok(loud(4.0f) < 1e-3f, "PULSE 0: silent"); lp_root[0] = 0;
    knob[K_MX_REELS] = 16; sw_groove = 0; run(3.0f); sw_groove = 1; run(1.0f); knob[K_ECHO] = 20; rl_reel[0].echo = 20; frame(); run(2.0f); sw_groove = 0; run(0.8f); ok(loud(1.5f) > 0.003f, "ECHO: they ring on");
    run(60.0f); ok(loud(1.0f) < 1e-3f, "and die away");
    printf("mixer_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
