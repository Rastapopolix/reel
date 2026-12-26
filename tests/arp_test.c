/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: REEL ARP (app_host.py; make test). A chord on a reel plays a note at a time, at ARP's rate and in ORDER, for as long as its
 * notes are held on the tape and no longer; the tape itself isn't changed. */
#include <stdio.h>
#include <math.h>
#include <time.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }
#define HALF_FRAMES 128
static uint32_t blocks;
static void frame(void) { fm1_ms += 17; app_frame(fm1_ms); }
static float started[64]; static float started_at[64]; static int nstart; static float tnow;
static float gate_was[RL_V];
static void block(void)
{
    static int32_t o[2 * BLOCK];
    app_audio_block(o, BLOCK, 0);
    tnow += (float)BLOCK / 44100.0f;
    for (int k = 0; k < RL_V; k++) {
        RlVoice *v = &E.reels->v[k];
        if (v->gate > 0.0f && gate_was[k] <= 0.0f && v->bus < (int)RL_REELS && nstart < 64) { started[nstart] = v->note; started_at[nstart++] = tnow; }
        gate_was[k] = v->gate;
    }
}
static void run(float sec) { int b = (int)(sec * 44100 / BLOCK); for (int i = 0; i < b; i++) { if (blocks++ % 23u == 0u) frame(); block(); } }
static float beat_s(void) { return 4.0f * sw_step_s; }
static void press(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; frame(); }
static void let(uint32_t b) { fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; frame(); }
static uint32_t key_at(int black, uint32_t n) { uint32_t k, p = 0; for (k = 0; k < 27u; k++) if (!!sw_key_black(k) == black && p++ == n) return k; return 0; }
static void down(uint32_t k) { fm1_in.notes |= 1u << k; fm1_in.notes_pressed |= 1u << k; frame(); fm1_in.notes_pressed = 0; }
static void up(uint32_t k) { fm1_in.notes &= ~(1u << k); frame(); }
static int near_(float a, float beats) { return fabsf(a - beats * beat_s()) < 0.012f; }
static void play_from_top(float beats) { nstart = 0; tnow = 0; sw_groove = 1; sw_restart = 1; run(beats * beat_s()); sw_groove = 0; run(0.3f); }
static int seq(int from, int n, const int *want) { int i; for (i = 0; i < n; i++) if (from + i >= nstart || (int)(started[from + i] + 0.5f) != want[i]) return 0; return 1; }
static void show(void) { for (int i = 0; i < nstart; i++) printf("  %.0f@%.2f", started[i], started_at[i] / beat_s()); printf("\n"); }
static void chord(void) { rl_clear(); rl_reel[0].len = 8u * RL_TPB; rl_reel[0].rel = 0; rl_reel[0].att = 0; (void)rl_add(0, 24, 48, 64, 20); (void)rl_add(0, 24, 48, 60, 20); (void)rl_add(0, 24, 48, 67, 20); knob[K_RL_RING] = 0; frame(); frame(); }
#define SEQ(f, ...) seq(f, (int)(sizeof((int[]){__VA_ARGS__}) / sizeof(int)), (int[]){__VA_ARGS__})
static void set(uint32_t rate, uint32_t order) { knob[K_RL_ARP] = (uint8_t)rate; frame(); knob[K_RL_ORDER] = (uint8_t)order; frame(); }

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
    char v[16]; int i; uint32_t k;
    ok(pb_at(PB_ARP, PG_REELARP) == 4u && K_RL_ARP == PG_REELARP * 4u, "ARP a fourth time");
    chord(); sw_val_text(K_RL_ARP, v); ok(!strcmp(v, "OFF"), "OFF at first"); play_from_top(7.9f); ok(nstart == 3 && near_(started_at[2], 1.f), "OFF: the chord");
    set(2, AO_UP); sw_val_text(K_RL_ARP, v); ok(!strcmp(v, "1/8") && rl_reel[0].arp == 2, "1/8, UP");
    play_from_top(7.9f); ok(nstart == 4 && SEQ(0, 60, 64, 67, 60), "UP: a note a step, for the chord's two beats and no more"); if (nstart != 4) show();
    for (i = 0; i < nstart; i++) ok(near_(started_at[i], 1.f + 0.5f * (float)i), "on its step");
    ok(rl_reel[0].n == 3 && rl_note[rl_first(0)].at == 24 && rl_note[rl_first(0)].len == 48, "the tape as it was");
    set(4, AO_DOWN); play_from_top(7.9f); ok(nstart == 8 && SEQ(0, 67, 64, 60, 67, 64, 60, 67, 64), "1/16, DOWN");
    set(4, AO_UPDOWN); play_from_top(7.9f); ok(SEQ(0, 60, 64, 67, 64, 60, 64, 67, 64), "UP DOWN: the ends once");
    set(4, AO_PLAYED); play_from_top(7.9f); ok(SEQ(0, 64, 60, 67, 64, 60, 67), "PLAYED: as they went on the tape");
    set(4, AO_RANDOM); play_from_top(7.9f); for (k = 0, i = 1; i < nstart; i++) k += started[i] == started[i - 1]; ok(nstart == 8 && !k, "RANDOM: never one twice running");
    set(3, AO_UP); play_from_top(7.9f); ok(nstart == 6 && near_(started_at[1], 1.333f), "1/8T");
    set(0, AO_UP); play_from_top(7.9f); ok(nstart == 3, "OFF again: the chord");
    /* one note: repeated; a short one: once; two of a pitch: one; a note let go leaves the rest */
    chord(); rl_erase(0); rl_reel[0].len = 192; (void)rl_add(0, 0, 24, 60, 20); (void)rl_add(0, 100, 2, 62, 20); set(2, AO_UP); play_from_top(7.9f); ok(nstart == 3 && SEQ(0, 60, 60, 62) && near_(started_at[2], 4.f), "one note again and again; a very short one, once, on the nearest step"); if (nstart != 3) show();
    rl_erase(0); rl_reel[0].len = 192; (void)rl_add(0, 0, 24, 60, 20); (void)rl_add(0, 0, 48, 67, 20); (void)rl_add(0, 0, 48, 67, 20); play_from_top(7.9f); ok(nstart == 4 && SEQ(0, 60, 67, 67, 67), "a note let go: the other alone; one pitch twice: once"); if (nstart != 4) show();
    /* held over the splice, and longer than the loop */
    rl_erase(0); rl_reel[0].len = 96; (void)rl_add(0, 72, 48, 60, 20); (void)rl_add(0, 72, 48, 64, 20); play_from_top(7.9f); ok(nstart == 8 && near_(started_at[0], 0.f) && near_(started_at[1], 0.5f) && near_(started_at[2], 3.f), "held over the splice: on past it"); if (nstart != 8) show();
    rl_erase(0); rl_reel[0].len = 48; (void)rl_add(0, 0, 200, 60, 20); (void)rl_add(0, 0, 200, 64, 20); play_from_top(3.9f); ok(nstart == 8, "longer than the loop: all the way round"); if (nstart != 8) show();
    /* a loop of no whole steps (FREE), at another speed: only true steps */
    rl_erase(0); rl_reel[0].len = 101; rl_reel[0].speed = 26; (void)rl_add(0, 0, 101, 60, 20); (void)rl_add(0, 0, 101, 62, 20); frame(); play_from_top(7.9f); ok(nstart >= 33 && nstart <= 35, "an odd loop at double speed: every step, none twice"); if (nstart < 33 || nstart > 35) show(); rl_reel[0].speed = RL_SPEED0;
    /* a slow ATTACK opened up; REVERSE; the drums */
    chord(); rl_reel[0].att = 20; set(4, AO_UP); frame(); ok(E.reels->b[0].att < 0.5f * sw_step_s, "ATTACK: under half a step"); set(0, AO_UP); frame(); ok(E.reels->b[0].att > 1.0f, "OFF: as set");
    chord(); rl_reel[0].flags = RLF_REV; set(2, AO_UP); play_from_top(7.9f); ok(nstart == 4 && SEQ(0, 60, 64, 67, 60) && started_at[0] > 4.f * beat_s() && started_at[0] < 5.01f * beat_s(), "REVERSE: at the loop's mirror"); if (nstart != 4) show();
    knob[K_RL_SOUND] = RS_DRUMS; frame(); frame(); sw_val_text(K_RL_ARP, v); ok(!strcmp(v, "-"), "DRUMS: nothing to arpeggiate"); knob[K_RL_SOUND] = RS_BELL; frame(); frame();
    /* QUANTISE with it: the start moves, then the steps */
    chord(); rl_reel[0].flags = 48; rl_note[0].at = rl_note[1].at = rl_note[2].at = 40; set(4, AO_UP); play_from_top(7.9f); ok(nstart == 8 && near_(started_at[0], 2.f), "QUANTISE 1/4: from the beat");
    /* recorded with it on: not heard from the tape as the keys are let go */
    sw_groove = 0; run(0.2f); rl_clear(); frame(); set(2, AO_UP); sw_page = PG_REEL; sw_groove = 1; sw_restart = 1; run(0.5f); press(SW_BTN_TAP); let(SW_BTN_TAP);
    run(0.9f * beat_s()); down(key_at(0, 0)); down(key_at(0, 2)); run(0.8f * beat_s()); nstart = 0; up(key_at(0, 0)); up(key_at(0, 2)); run(2.0f * beat_s()); ok(rl_reel[0].n == 2 && !nstart, "REC: not again on this pass"); if (nstart) show();
    /* kept: ERASE, TWIN, a preset, ADD's reel */
    sw_groove = 0; run(0.2f); chord(); set(5, AO_RANDOM); rl_twin(0, 1, 2); ok(rl_reel[1].arp == (5 | AO_RANDOM << 4), "TWIN: with it"); rl_erase(0); ok(rl_reel[0].arp == (5 | AO_RANDOM << 4), "ERASE: it stays");
    { static uint8_t s[PR_SLOT_LEN]; pr_pack(s); pr_pack_tape(s); rl_clear(); pr_unpack_tape(s); ok(rl_reel[0].arp == (5 | AO_RANDOM << 4) && !rl_reel[2].arp, "a preset: saved and back"); s[PS_ARP] = 0xFF; pr_unpack_tape(s); ok(!rl_reel[0].arp, "a damaged one: OFF"); }
    printf("arp_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
