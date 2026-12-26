/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: SAVE held and LOOP LENGTH turned cuts the loop, where LOOP LENGTH alone stretches it (app_host.py; make test). */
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


static void turn(int32_t n) { fm1_in.enc_steps[4] += n; frame(); frame(); }
static uint32_t beat(void) { return rl_reel[0].len / RL_TPB; }
static int same(void) { return rl_note[0].at == 10u && rl_note[1].at == 40u && rl_note[2].at == 80u && rl_note[0].len == 12u; }
static void fresh(void) { rl_clear(); rl_reel[0].len = 17u * RL_TPB; (void)rl_add(0, 10, 12, 60, 20); (void)rl_add(0, 40, 12, 62, 20); (void)rl_add(0, 80, 12, 64, 20); knob[K_RL_RING] = 0; frame(); frame(); sw_page = PG_REEL2; }
int main(void)
{
    boot();
    ok(K_RL_LOOP == PG_REEL2 * 4u + 2u, "REEL 2's KNOB 3");
    fresh(); turn(-1); ok(beat() == 16u && rl_note[2].at < 80u, "alone: stretched, as ever");
    fresh(); press(SW_BTN_SAVE); turn(-1); ok(beat() == 4u && rl_reel[0].n == 3u && same(), "SAVE held, a click left: to the beat its last note ends in, the notes where they were");
    ok(knob[K_RL_LOOP] == 3u && sw_page == PG_REEL2, "and the dial says so");
    turn(-3); ok(beat() == 4u, "a quick turn stops there"); run(0.6f);
    turn(-1); ok(beat() == 3u && rl_reel[0].n == 2u, "on: a beat a click, what is past it off"); turn(-2); ok(beat() == 1u && rl_reel[0].n == 1u, "down to one"); turn(-5); ok(beat() == 1u, "no less");
    turn(2); ok(beat() == 3u && rl_reel[0].n == 2u, "up again: they come back"); turn(4); ok(beat() == 7u && rl_reel[0].n == 3u && same(), "all of them, as played"); turn(20); ok(beat() == 27u && rl_reel[0].n == 3u && same(), "and longer than it was: silence");
    let(SW_BTN_SAVE); ok(sw_page == PG_REEL2, "SAVE let go: no PRESETS"); undo(); ok(beat() == 17u && rl_reel[0].n == 3u && same(), "UNDO: the whole turn"); undo(); ok(beat() == 27u, "REDO");
    fresh(); press(SW_BTN_SAVE); turn(-1); run(0.6f); turn(-2); let(SW_BTN_SAVE); press(SW_BTN_SAVE); turn(1); ok(beat() == 3u && rl_reel[0].n == 2u, "let go in between: what was cut is gone (UNDO has the last turn)"); let(SW_BTN_SAVE);
    fresh(); press(SW_BTN_SAVE); turn(3); ok(beat() == 20u && same(), "right first: longer, not stretched"); let(SW_BTN_SAVE);
    /* a loop full to its end: a beat shorter; another reel's notes untouched; none, a groove, a take: nothing odd */
    fresh(); (void)rl_add(0, 16u * RL_TPB + 5u, 40, 67, 20); rl_reel[1].len = 96; (void)rl_add(1, 50, 5, 70, 20); rl_reel[2].len = 240; (void)rl_add(2, 200, 5, 71, 20); press(SW_BTN_SAVE); turn(-1); ok(beat() == 16u && rl_reel[0].n == 3u, "notes to the end: a beat shorter");
    turn(1); ok(rl_reel[0].n == 4u && rl_reel[1].n == 1u && rl_note[rl_first(1)].note == 70u && rl_note[rl_first(2)].at == 200u, "the other reels' as they were"); let(SW_BTN_SAVE);
    knob[K_RL_RING] = 2; frame(); frame(); press(SW_BTN_SAVE); turn(-1); ok(rl_reel[2].len == 9u * RL_TPB && beat() == 17u, "the reel at the top, and only it"); run(0.6f); turn(-1); turn(1); ok(rl_reel[2].n == 1u && rl_note[rl_first(2)].note == 71u, "back from the copy, past the others'"); let(SW_BTN_SAVE);
    rl_clear(); frame(); knob[K_RL_RING] = 0; frame(); press(SW_BTN_SAVE); turn(-1); ok(!rl_reel[0].len, "an empty reel: nothing"); let(SW_BTN_SAVE);
    fresh(); knob[K_RL_SOUND] = RS_DRUMS; frame(); frame(); { uint32_t l = beat(); press(SW_BTN_SAVE); turn(-1); ok(beat() == l, "a groove keeps its bars"); let(SW_BTN_SAVE); }
    /* playing: the head inside the loop, the sound goes on */
    fresh(); sw_groove = 1; sw_restart = 1; run(6.0f); press(SW_BTN_SAVE); turn(-1); ok(rl_ph[0] >= -0.01f && rl_ph[0] < 96.0f, "playing: the head inside the loop"); let(SW_BTN_SAVE); peak = 0; run(3.0f); ok(peak > 0.01f, "and it plays on");
    printf("trim_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
