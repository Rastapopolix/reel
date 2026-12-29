/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: LAYERS (app_host.py; make test). With PASSES on, each note on a reel fades by itself: a pass quieter and darker, gone after
 * PASSES of them, while newer ones stay; REC closes a loop and goes on over it; the store full, a layered reel gives up its own
 * oldest; saved with a preset, and an older slot reads as before. OFF: as it was. */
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
static float started[256]; static float started_at[256]; static int nstart; static float tnow;
static float gate_was[RL_V], vel_at[256], dk_at[256], br_at[256];
static void block(void)
{
    static int32_t o[2 * BLOCK];
    app_audio_block(o, BLOCK, 0);
    tnow += (float)BLOCK / 44100.0f;
    for (int k = 0; k < RL_V; k++) {
        RlVoice *v = &E.reels->v[k];
        if (v->gate > 0.0f && gate_was[k] <= 0.0f && v->bus < (int)RL_REELS && nstart < 256) { vel_at[nstart] = v->vel; dk_at[nstart] = v->dk; br_at[nstart] = v->br; started[nstart] = v->note; started_at[nstart++] = tnow; }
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
#define SEQ(f, ...) seq(f, (int)(sizeof((int[]){__VA_ARGS__}) / sizeof(int)), (int[]){__VA_ARGS__})
static void set(uint32_t rate, uint32_t order) { knob[K_RL_ARP] = (uint8_t)rate; frame(); knob[K_RL_ORDER] = (uint8_t)order; frame(); }

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
    char v[16]; int i, n; uint32_t k, a0;
#define ONE(L) do { sw_groove = 0; run(0.3f); rl_clear(); rl_reel[0].len = (L) * RL_TPB; rl_reel[0].rel = 0; rl_reel[0].att = 0; knob[K_RL_RING] = 0; frame(); frame(); } while (0)
#define SET(K, V) do { knob[K] = (uint8_t)(V); frame(); frame(); } while (0)
    ok(pb_at(PB_ENV, PG_LAYERS) == 3u && K_RL_PASS == PG_LAYERS * 4u, "ENV a third time");
    for (k = 1; k < RL_PASSES; k++) ok(RL_SPENT % RL_PASS[k] == 0u, "PASSES: whole steps");
    ONE(2u); (void)rl_add(0, 12, 12, 60, 20);
    sw_val_text(K_RL_PASS, v); ok(!strcmp(v, "OFF"), "OFF at first"); sw_val_text(K_RL_STAY, v); ok(!strcmp(v, "-") && knob[K_RL_STAY] == 1u, "REC STAYS waiting, on");
    play_from_top(11.9f); ok(nstart == 6 && vel_at[0] == vel_at[5] && dk_at[5] == 0.0f && !rl_note[0].age, "OFF: every pass the same");
    for (k = 1; k <= 6u; k++) {                         /* exactly PASSES times */
        ONE(2u); (void)rl_add(0, 12, 12, 60, 20); SET(K_RL_PASS, k);
        play_from_top(2.0f * (float)RL_PASS[k] + 5.9f);
        ok(nstart == (int)RL_PASS[k], "gone after PASSES passes"); if (nstart != (int)RL_PASS[k]) printf("  %u: %d\n", (unsigned)RL_PASS[k], nstart);
        for (i = 1; i < nstart; i++) { float d = 20.0f * log10f(vel_at[i] / vel_at[i - 1]); ok(fabsf(d + 36.1f / (float)RL_PASS[k]) < 0.1f && (i < 2 || dk_at[i] < dk_at[i - 1]) && br_at[i] < br_at[i - 1], "each quieter, darker"); }
        ok(!rl_reel[0].len && !rl_reel[0].n && rl_layers(&rl_reel[0]) == RL_PASS[k], "all gone: the reel empty, its PASSES kept");
    }
    ONE(2u); (void)rl_add(0, 12, 12, 60, 20); SET(K_RL_PASS, 3); sw_val_text(K_RL_PASS, v); ok(!strcmp(v, "4"), "PASSES 4");
    play_from_top(4.5f); a0 = rl_note[0].age; ok(a0 == RL_SPENT / 2u, "half way after two"); (void)rl_add(0, 30, 12, 67, 20);
    sw_val_text(K_RL_AGE, v); ok(!strcmp(v, "25%"), "AGE: the notes' together");
    play_from_top(3.9f); ok(rl_reel[0].n == 1 && rl_note[0].note == 67 && rl_note[0].age == RL_SPENT / 2u, "the older gone, the newer left");
    SET(K_RL_FRZ, 1); play_from_top(11.9f); ok(nstart == 6 && rl_note[0].age == RL_SPENT / 2u && vel_at[0] == vel_at[5], "FREEZE: no older"); SET(K_RL_FRZ, 0);
    SET(K_RL_AGE, 0); ok(!rl_note[0].age, "AGE back to NEW: every note new"); SET(K_RL_AGE, 10); ok(rl_note[0].age == RL_SPENT / 2u && knob[K_RL_AGE] == 10u, "AGE half way");
    SET(K_RL_AGE, 0); SET(K_RL_WEAR, 20); play_from_top(3.9f); ok(!rl_reel[0].age && rl_note[0].age == RL_SPENT / 2u, "WEAR does nothing"); sw_val_text(K_RL_WEAR, v); ok(!strcmp(v, "-"), "WEAR shown as -"); SET(K_RL_WEAR, 0);
    SET(K_RL_PASS, 0); play_from_top(3.9f); ok(nstart == 2 && vel_at[0] == vel_at[1] && dk_at[0] == 0.0f && rl_note[0].age == RL_SPENT / 2u, "OFF again: full level");
    /* a worn reel's notes start as old as it was */
    ONE(2u); (void)rl_add(0, 12, 12, 60, 20); rl_reel[0].age = 32768u; frame(); SET(K_RL_PASS, 6); ok(!rl_reel[0].age && rl_note[0].age > RL_SPENT * 2u / 5u && rl_note[0].age <= RL_SPENT / 2u + 20u, "a worn reel: its age the notes'");
    /* UNDO, TWIN */
    un_tape(); rl_note[0].age = 0; un_tape_swap(); ok(rl_note[0].age > 0, "UNDO: the ages too");
    n = (int)rl_note[0].age; { rl_twin(0, 1, 2u); for (k = 1; k < RL_REELS && !rl_reel[k].n; k++) {} ok(k < RL_REELS && rl_note[rl_first(k)].age == n && rl_reel[k].lay == rl_reel[0].lay, "TWIN: as old, LAYERS with it"); }
    /* the ways a reel plays */
    for (k = 0; k < 6u; k++) {
        ONE(4u); (void)rl_add(0, k == 4u ? 90 : 26, k == 5u ? 96 : 24, 60, 20); SET(K_RL_PASS, 2);
        if (k == 0u) SET(K_RL_DIR, 1); if (k == 1u) SET(K_RL_QUANT, 3); if (k == 2u || k >= 4u) SET(K_RL_ARP, 1); if (k == 3u) { SET(K_RL_ARP, 4); SET(K_RL_DIR, 1); }
        play_from_top(k == 0u || k == 3u ? 23.9f : 21.9f);
        ok(k < 2u ? nstart == 3 : k == 3u ? nstart >= 11 && nstart <= 13 : k == 5u ? nstart == 10 : nstart == 3, "REVERSE, QUANTISE, REEL ARP: three passes"); if (k < 2u && nstart != 3) { printf("  %u:", k); show(); }
        ok(!rl_reel[0].len, "and gone");
    }
    /* full: a layered reel gives up its own oldest, never another's; any other says FULL */
    ONE(4u); rl_reel[1].len = 4u * RL_TPB; for (i = 0; i < 80; i++) (void)rl_add(1, (uint32_t)i, 6, 50, 20); for (i = 0; i < 8; i++) (void)rl_add(0, (uint32_t)i * 6u, 6, 60u + (uint32_t)i, 20);
    ok(rl_count() == RL_NOTES && !rl_add(0, 50, 6, 72, 20), "OFF: full"); SET(K_RL_PASS, 6); rl_note[3].age = 900; ok(rl_add(0, 50, 6, 72, 20) && rl_reel[0].n == 8 && rl_reel[1].n == 80 && rl_count() == RL_NOTES, "on: a place found");
    for (i = 0, n = 0; i < 8; i++) n += rl_note[i].note == 63; ok(!n && rl_note[7].note == 72 && !rl_note[7].age, "the oldest gone, the new one new"); ok(!rl_add(1, 90, 6, 40, 20), "the other: still full");
    /* saved */
    {   static uint8_t s[PR_SLOT_LEN]; RlNote was[RL_NOTES]; memcpy(was, rl_note, sizeof was); rl_note[0].age = RL_SPENT - 1u; rl_note[1].age = RL_SPENT / 2u; rl_reel[0].lay = 6u | RL_LAY_ENDS;
        pr_pack_slot(s); rl_clear(); pr_unpack_tape(s);
        ok(rl_reel[0].lay == (6u | RL_LAY_ENDS) && !rl_reel[1].lay && rl_note[0].age == RL_SPENT * 15u / 16u && rl_note[1].age == RL_SPENT / 2u && !rl_note[2].age && rl_note[0].vel == was[0].vel && rl_note[0].note == was[0].note, "a preset keeps PASSES, REC STAYS and the ages");
        for (i = 0; i < 6; i++) s[PS_LAY + i] = 0; rl_clear(); pr_unpack_tape(s); ok(!rl_reel[0].lay && rl_reel[0].n == 8, "no LAYERS byte: OFF"); s[PS_LAY] = 0xFF; rl_clear(); pr_unpack_tape(s); ok(!rl_reel[0].lay, "a bad one: OFF"); }
    /* DRUMS have none */
    ONE(4u); SET(K_RL_PASS, 6); SET(K_RL_SOUND, RS_DRUMS); sw_val_text(K_RL_PASS, v); ok(!strcmp(v, "-") && !rl_layers(&rl_reel[0]), "DRUMS: none"); run(0.2f);
    /* REC: an open loop closed goes on; REC STAYS off, or LAYERS off, ends it */
    for (k = 0; k < 3u; k++) {
        uint32_t key = key_at(0, 3), key2 = key_at(0, 5);
        ONE(4u); rl_erase(0); knob[K_RC_LEN] = 2; sw_page = PG_REEL; frame(); if (k < 2u) SET(K_RL_PASS, 6); if (k == 1u) SET(K_RL_STAY, 0);
        rec_press(); frame(); ok(rl_arm == 1u, "REC"); down(key); run(0.5f); up(key); run(1.2f); ok(rl_open_on == 1u, "open");
        rec_press(); frame(); ok(rl_reel[0].len > 0u && rl_reel[0].n == 1u && !rl_open_on, "closed");
        ok(k ? !rl_arm : rl_arm == 1u, k ? "the take ended" : "REC STAYS: on over it"); nstart = 0; for (i = 0; i < 40; i++) block(); ok(nstart == 1, "its first note at once, as the loop comes round"); if (k) { sw_groove = 0; run(0.2f); continue; }
        ok(rl_layers(&rl_reel[0]) == 12u, "PASSES kept"); run(0.4f); down(key2); run(0.3f); up(key2); run(0.1f); ok(rl_reel[0].n == 2u, "a second layer"); run(4.0f); ok(rl_reel[0].n == 2u && rl_note[0].age != rl_note[1].age, "the first the older");
        rec_press(); frame(); ok(!rl_arm && rl_reel[0].n == 2u, "REC again: done"); }
    /* the last note gone under a take: the loop stays till REC ends */
    ONE(2u); (void)rl_add(0, 12, 12, 60, 20); SET(K_RL_PASS, 1); sw_page = PG_REEL; rec_press(); frame(); run(6.0f); ok(rl_arm && !rl_reel[0].n && rl_reel[0].len, "a take: the loop kept, empty"); rec_press(); frame(); frame(); ok(!rl_arm && !rl_reel[0].len, "over: the reel free");
    for (k = 0; k < K_COUNT; k++) ok(k == K_RL_SPARE3 || k == K_RL_SPARE4 || HELP[k] != 0, "help");
    printf("layers_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
