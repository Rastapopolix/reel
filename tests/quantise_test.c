/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: QUANTISE (REEL 3, KNOB 4), each reel's own (app_host.py; make test). Its notes play on the nearest 16th, 8th or beat
 * of its loop; the tape keeps them as played, so OFF brings them back. Set before recording, REC and ADD start the loop on
 * the tempo's own grid and a note just played isn't heard twice. ERASE keeps it, TWIN copies it, a preset saves it. */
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
static float started[8]; static float started_at[8]; static int nstart; static float tnow;
static float gate_was[RL_V];
static void block(void)
{
    static int32_t o[2 * BLOCK];
    app_audio_block(o, BLOCK, 0);
    tnow += (float)BLOCK / 44100.0f;
    for (int k = 0; k < RL_V; k++) {
        RlVoice *v = &E.reels->v[k];
        if (v->gate > 0.0f && gate_was[k] <= 0.0f && v->bus < (int)RL_REELS && nstart < 8) { started[nstart] = v->note; started_at[nstart++] = tnow; }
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
static void until(float beat16) { while (fabsf(lp_pos() - (float)(int)(lp_pos() / 16.0f) * 16.0f - beat16) > 0.02f) block(); }   /* to a 16th of the bar */

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
    char v[16]; RlReel q; uint32_t i, k, bad;

    /* the rounding: half up, as the pulse's; near the loop's end, its splice */
    rl_blank(&q); q.len = 96; ok(rl_q_at(&q, 41) == 41u, "OFF: as played");
    q.flags = 1u << 4; ok(rl_q_at(&q, 2) == 0u && rl_q_at(&q, 3) == 6u && rl_q_at(&q, 8) == 6u && rl_q_at(&q, 94) == 0u, "1/16: the nearest, the end's on the splice");
    q.flags = 3u << 4; ok(rl_q_at(&q, 11) == 0u && rl_q_at(&q, 12) == 24u && rl_q_at(&q, 83) == 72u, "1/4: beats");
    for (bad = 0, i = 1; i < 4u; i++) for (q.flags = (uint8_t)(i << 4), q.len = 25; q.len < 200u; q.len++) for (k = 0; k < q.len; k++) {
        uint32_t g = rl_q_at(&q, k), d = g > k ? g - k : k - g; if (d > q.len / 2u) d = q.len - d;
        if (g >= q.len || g % RL_Q[i] || d > RL_Q[i] / 2u) bad++; }
    ok(!bad, "every place in every loop: on the grid, inside the loop, never moved more than half a step");

    /* the knob, after recording; and back */
    rl_clear(); knob[K_RL_RING] = 0; frame();
    sw_val_text(K_RL_QUANT, v); ok(!strcmp(v, "OFF"), "QUANTISE: OFF at first");
    ok(PG_REEL3 * 4u + 3u == K_RL_QUANT && pb_at(PB_ARP, PG_REEL3), "REEL 3's KNOB 4");
    for (i = 0; i < PB_COUNT; i++) ok(!pb_at(i, PG_RING), "RING: on no button"); ok(sw_no_macro(K_RL_RING) && K_RL_RING < K_FD_SLOT && !sw_spare(K_RL_RING), "but FADERS has it still");
    rl_reel[0].len = 8u * RL_TPB; rl_reel[0].rel = rl_reel[0].att = 0;
    (void)rl_add(0, 28, 20, 60, 20); (void)rl_add(0, 68, 20, 64, 20); (void)rl_add(0, 188, 20, 67, 20);
    play_from_top(7.95f); ok(nstart == 3 && near_(started_at[0], 28 / 24.f) && near_(started_at[1], 68 / 24.f), "OFF: where they were played");
    knob[K_RL_QUANT] = 1; frame(); frame(); sw_val_text(K_RL_QUANT, v); ok(!strcmp(v, "1/16") && rl_qu(&rl_reel[0]) == 1u, "turned: 1/16");
    knob[K_RL_QUANT] = 3; frame(); frame(); sw_val_text(K_RL_QUANT, v); ok(!strcmp(v, "1/4"), "1/4");
    play_from_top(7.95f); ok(nstart == 3 && started[0] == 67.f && near_(started_at[0], 0.f) && near_(started_at[1], 1.f) && near_(started_at[2], 3.f), "1/4: on the beats, the last on the splice");
    ok(rl_note[0].at == 28u && rl_note[1].at == 68u && rl_note[2].at == 188u, "the tape as it was");
    knob[K_RL_QUANT] = 0; frame(); play_from_top(7.95f); ok(nstart == 3 && near_(started_at[0], 28 / 24.f), "OFF again: as played");
    /* another reel's own; two of one pitch on one place: one */
    knob[K_RL_QUANT] = 3; frame(); knob[K_RL_RING] = 1; frame(); ok(!knob[K_RL_QUANT] && rl_qu(&rl_reel[0]) == 3u, "each reel its own"); knob[K_RL_RING] = 0; frame();
    (void)rl_add(0, 30, 20, 60, 20); play_from_top(1.5f); ok(nstart == 2, "the same note twice on one place: heard once");
    /* REVERSE: what was its start, its loudest, on the beat */
    rl_clear(); frame(); rl_reel[0].len = 8u * RL_TPB; rl_reel[0].flags = RLF_REV | 48u; rl_reel[0].rel = 0; (void)rl_add(0, 28, 24, 60, 20); frame();
    play_from_top(7.95f); ok(nstart == 1 && fabsf(started_at[0] - 6.f * beat_s()) < 0.08f, "REVERSE: its end on a beat (less the swell)");

    /* REC with it on: early, late and short notes: each heard once on this pass (as a key), on the beat the next */
    for (k = 0; k < 3u; k++) {
        static const float AT[3] = {7.4f, 8.6f, 9.7f};   /* 16ths into the bar */
        sw_groove = 0; run(0.2f); rl_clear(); knob[K_RC_LEN] = 0; knob[K_RL_RING] = 0; frame(); knob[K_RL_QUANT] = 3; sw_page = PG_REEL; frame(); frame();
        sw_groove = 1; sw_restart = 1; run(1.7f * beat_s()); press(SW_BTN_TAP); let(SW_BTN_TAP);
        { float g = (rl_ph[0] - lp_pos() * 6.0f) / 24.0f; g -= (float)(int)(g - 0.5f); ok(fabsf(g) < 0.05f || fabsf(g - 1.0f) < 0.05f, "REC while playing: the loop on the beat"); }
        until(AT[k]); nstart = 0; down(key_at(0, 2)); run(0.03f); up(key_at(0, 2)); run(1.5f * beat_s());
        ok(rl_reel[0].n == 1u && nstart == 0, "a short note: not heard again from the tape at once");
        press(SW_BTN_TAP); let(SW_BTN_TAP); nstart = 0; for (i = 0; i < 40000u && !nstart; i++) { if (i % 23u == 0u) frame(); block(); }
        { float p = lp_pos() / 4.0f; p -= (float)(int)p; ok(nstart == 1 && (p < 0.05f || p > 0.95f), "and on a beat the next pass"); if (!nstart || (p > 0.05f && p < 0.95f)) printf("  %u: %d at %.3f\n", k, nstart, p); }
    }
    /* ADD: the first note late; the loop starts on the beat, the notes on beats */
    for (k = 0; k < 2u; k++) {
        sw_groove = 0; run(0.2f); rl_clear(); memset(rl_heard, 0, sizeof rl_heard); frame(); knob[K_RL_QUANT] = 3; frame(); if (k) { rl_reel[0].len = 96; frame(); }
        sw_groove = 1; sw_restart = 1; run(2.0f * beat_s());
        until(k ? 15.2f : 0.9f); down(key_at(0, 0)); run(0.1f); up(key_at(0, 0)); until(k ? 3.3f : 4.7f); down(key_at(0, 3)); run(0.1f); up(key_at(0, 3)); run(0.7f * beat_s());
        nstart = 0; down(key_at(1, MV_ADD)); up(key_at(1, MV_ADD)); run(0.8f * beat_s());
        ok(rl_reel[k].n == 2u && rl_qu(&rl_reel[k]) == 3u && nstart == 0, k ? "ADD on the next reel: QUANTISE goes with it" : "ADD: two notes, nothing doubled");
        for (i = 0; i < 60000u && !nstart; i++) { if (i % 23u == 0u) frame(); block(); }
        { float p = lp_pos() / 4.0f; p -= (float)(int)p; ok(nstart == 1 && (p < 0.05f || p > 0.95f), "  on the pulse's beat"); if (p > 0.05f && p < 0.95f) printf("  ADD %u at %.3f\n", k, p); }
    }
    knob[K_RL_RING] = 0; frame();
    /* OFF: ADD as ever, the loop from the first note */
    sw_groove = 0; run(0.2f); rl_clear(); memset(rl_heard, 0, sizeof rl_heard); frame(); sw_groove = 1; sw_restart = 1; run(beat_s()); until(1.3f); down(key_at(0, 0)); run(0.1f); up(key_at(0, 0)); run(beat_s());
    down(key_at(1, MV_ADD)); up(key_at(1, MV_ADD)); ok(rl_reel[0].n == 1u && rl_note[0].at == 0u, "OFF: ADD from the first note");
    /* BEATS and FREE, the first note early and late */
    for (k = 0; k < 4u; k++) {
        sw_groove = 0; run(0.2f); rl_clear(); knob[K_RC_LEN] = (uint8_t)(1u + k / 2u); frame(); knob[K_RL_QUANT] = 3; frame(); sw_page = PG_REEL;
        press(SW_BTN_TAP); let(SW_BTN_TAP); run(1.2f * beat_s()); until(k & 1u ? 7.2f : 8.9f); down(key_at(0, 0)); run(0.05f); frame(); ok(rl_open_run() < 24u, "open: its length sane"); up(key_at(0, 0)); run(3.4f * beat_s());
        press(SW_BTN_TAP); let(SW_BTN_TAP); ok(rl_reel[0].n == 1u && rl_q_at(&rl_reel[0], rl_note[0].at) == 0u && rl_reel[0].len < 130u, "an open loop: its first note on its start");
        if (k < 2u) { nstart = 0; for (i = 0; i < 60000u && !nstart; i++) { if (i % 23u == 0u) frame(); block(); } float p = lp_pos() / 4.0f; p -= (float)(int)p; ok(p < 0.05f || p > 0.95f, "  BEATS: on the pulse's beat"); }
    }
    knob[K_RC_LEN] = 0;
    /* ERASE keeps it, TWIN copies it, UNDO brings it back, a preset saves it */
    sw_groove = 0; run(0.2f); rl_clear(); frame(); knob[K_RL_QUANT] = 2; frame(); rl_reel[0].len = 96; (void)rl_add(0, 5, 5, 60, 20); rl_twin(0, 1, 2); ok(rl_qu(&rl_reel[1]) == 2u, "TWIN: with it");
    rl_erase(0); ok(rl_qu(&rl_reel[0]) == 2u, "ERASE: it stays");
    { static uint8_t s[PR_SLOT_LEN]; pr_pack(s); pr_pack_tape(s); rl_clear(); pr_unpack_tape(s); ok(rl_qu(&rl_reel[0]) == 2u && rl_qu(&rl_reel[1]) == 2u && !(rl_reel[2].flags & RLF_QU), "a preset: saved and back"); }
    printf("%s: QUANTISE, %d checks, %d wrong\n", fails ? "FAILED" : "ok", checks, fails);
    return fails != 0;
}
