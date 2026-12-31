/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: SHED and MEET (app/shed.c, app/meet.c; app_host.py; make test). A worn note leaves its reel for another's and is heard there as it was; OFF, frozen or with
 * nowhere to go it stays. Loops coming round together light, ring, and the countdown to all of them is right, against a count by hand. */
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
static float loud(float sec) { float m = 0; int b = (int)(sec * 44100 / BLOCK); for (int i = 0; i < b; i++) { if (blocks++ % 23u == 0u) frame(); block(); for (int j = 0; j < BLOCK; j++) if (fabsf(sw_L[j]) > m) m = fabsf(sw_L[j]); } return m; }
__attribute__((unused)) static void play_from_top(float beats) { nstart = 0; tnow = 0; sw_groove = 1; sw_restart = 1; run(beats * beat_s()); sw_groove = 0; run(0.3f); }
static int seq(int from, int n, const int *want) { int i; for (i = 0; i < n; i++) if (from + i >= nstart || (int)(started[from + i] + 0.5f) != want[i]) return 0; return 1; }
static void show(void) { for (int i = 0; i < nstart; i++) printf("  %.0f@%.2f", started[i], started_at[i] / beat_s()); printf("\n"); }
#define SEQ(f, ...) seq(f, (int)(sizeof((int[]){__VA_ARGS__}) / sizeof(int)), (int[]){__VA_ARGS__})
static void set(uint32_t rate, uint32_t order) { knob[K_RL_ARP] = (uint8_t)rate; frame(); knob[K_RL_ORDER] = (uint8_t)order; frame(); }

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
    char v[24]; int i, n; uint32_t k;
#define SET(K, V) do { knob[K] = (uint8_t)(V); frame(); frame(); } while (0)
#define EMPTY() do { sw_groove = 0; run(0.3f); rl_clear(); for (int z = 0; z < 6; z++) rl_ph[z] = 0; knob[K_RL_RING] = 0; frame(); frame(); } while (0)
    ok(pb_at(PB_ENV, PG_SHED) == 4u && K_SHED == PG_SHED * 4u && pb_at(PB_LFO, PG_MEET) == 2u && K_MEET == PG_MEET * 4u, "ENV a fourth time, LFO again");
    sw_val_text(K_SHED, v); ok(!strcmp(v, "OFF"), "SHED: OFF at first"); sw_val_text(K_MEET, v); ok(!strcmp(v, "OFF"), "no bell at first");
    /* A worn, B with a loop, C empty, D frozen, E empty, F drums */
#define FIVE() do { EMPTY(); for (int s = 0; s < 6; s++) if (s != 2 && s != 4) rl_reel[s].len = (uint16_t)((4 + s) * RL_TPB); rl_reel[3].flags = RLF_FROZEN; rl_reel[5].sound = RS_DRUMS; \
        for (int e = 0; e < 8; e++) (void)rl_add(0, 12 * e, 12, 48 + e, 24); (void)rl_add(1, 0, 24, 72, 20); rl_reel[0].age = 60000; rl_reel[0].wear = 0; } while (0)
    FIVE(); SET(K_SHED, 0); sw_groove = 1; sw_restart = 1; run(60.0f); ok(rl_reel[0].n == 8 && rl_reel[1].n == 1, "OFF: notes drop out, and all stay");
    { uint32_t was = rl_count(); FIVE(); SET(K_SHED, 20); sw_groove = 1; sw_restart = 1; run(8.0f); n = rl_reel[0].n; ok(n < 8 && rl_reel[1].n == 9 - n && rl_count() == was, "NEXT: off A, onto B; none lost, none twice");
      ok(!rl_reel[2].len && !rl_reel[4].len && !rl_reel[3].n && !rl_reel[5].n, "  not onto an empty, a frozen or a drums reel");
      for (i = 0, k = 0; k < rl_reel[1].n; k++) i += rl_note[rl_first(1) + k].note != 72 && rl_note[rl_first(1) + k].vel != 19; ok(!i, "  fainter by a fifth");
      for (i = 0; i < 40 && rl_reel[0].len; i++) run(8.0f); ok(!rl_reel[0].len && !rl_reel[0].n && rl_reel[1].n == 9, "  the last one gone: A is free"); }
    /* where, how high, how long: B at half speed backwards */
    for (int rev = 0; rev < 2; rev++) { EMPTY(); rl_reel[0].len = 96; rl_reel[1].len = 480; rl_reel[1].speed = 0; rl_reel[1].flags = rev ? RLF_REV : 0; rl_reel[1].rel = 0; (void)rl_add(0, 48, 24, 60, 24); rl_reel[0].age = 65000; knob[K_AG_DROP] = 20; knob[K_AG_WAVER] = 0; knob[K_AG_GHOST] = 0; frame();
      sw_groove = 1; sw_restart = 1; float left = -1; for (i = 0; i < 400000 && !rl_reel[1].n; i++) { if (blocks++ % 23u == 0u) frame(); block(); if (sh_w != sh_r && left < 0) left = rl_ph[1]; }
      ok(rl_reel[1].n == 1 && rl_note[rl_first(1)].note == 72 && rl_note[rl_first(1)].len == 12, "a slower reel: written higher and shorter"); nstart = 0; tnow = 0; run(480.0f * 0.98f / 24.0f * 2.0f * beat_s() - 0.3f); ok(nstart == 0, "  not again on this pass"); run(1.5f); ok(nstart == 1 && fabsf(started[0] - 60.0f) < 0.3f, "  a pass later, at the pitch it had"); if (nstart != 1) show(); }
    /* the ones that keep their notes */
    knob[K_AG_DROP] = 10; FIVE(); rl_reel[0].flags = RLF_FROZEN; sw_groove = 1; sw_restart = 1; run(40.0f); ok(rl_reel[0].n == 8, "a frozen reel keeps its notes"); FIVE(); rl_reel[1].len = 0; rl_del(1, 0); sw_groove = 1; sw_restart = 1; run(40.0f); ok(rl_reel[0].n == 8, "nowhere to go: they stay");
    { int got[6] = {0}; SET(K_SHED_TO, 1); for (int t = 0; t < 12; t++) { FIVE(); rl_reel[2].len = 240; rl_reel[4].len = 264; sw_groove = 1; sw_restart = 1; run(25.0f); for (i = 0; i < 6; i++) got[i] += rl_reel[i].n; }
      printf("  ANY: %d %d %d %d %d %d\n", got[0], got[1] - 12, got[2], got[3], got[4], got[5]); ok(got[1] > 24 && got[2] > 12 && got[4] > 12 && !got[3] && !got[5], "ANY: all that can take one, about as often"); } SET(K_SHED_TO, 0);
    { FIVE(); rl_reel[2].len = 240; for (k = 0; rl_count() < RL_NOTES; k++) (void)rl_add(2, k % 240u, 6, 30 + k % 60u, 10); sw_groove = 1; sw_restart = 1; run(20.0f); ok(rl_count() == RL_NOTES && rl_reel[1].n > 1, "the tape full: they still move"); }
    /* kept in a preset; one from before it */
    { static uint8_t sl[PR_SLOT_LEN]; SET(K_SHED, 13); SET(K_SHED_TO, 1); SET(K_MEET, 7); pr_pack(sl); sw_init(); ok(!knob[K_SHED] && !knob[K_SHED_TO] && !knob[K_MEET], "INIT: OFF"); pr_unpack(sl, 0); ok(knob[K_SHED] == 13 && knob[K_SHED_TO] == 1 && knob[K_MEET] == 7, "kept in a preset"); sl[PS_SHED] = sl[PS_MEET] = 0; pr_unpack(sl, 0); ok(!knob[K_SHED] && !knob[K_SHED_TO] && !knob[K_MEET], "one from before them: OFF"); sl[PS_SHED] = sl[PS_MEET] = 255; pr_unpack(sl, 0); ok(knob[K_SHED] <= 20 && knob[K_SHED_TO] <= 1 && knob[K_MEET] <= 20, "  nonsense: in range"); SET(K_SHED, 0); SET(K_SHED_TO, 0); SET(K_MEET, 0); }
    /* MEET: 4 and 6 beats, every 12; two of a length, never; a bell for each, and only with BELL up */
#define TWO(a, b) do { EMPTY(); rl_reel[0].len = (a) * RL_TPB; rl_reel[1].len = (b) * RL_TPB; mt_count = 0; sw_groove = 1; sw_restart = 1; } while (0)
    TWO(4, 6); run(60.5f * beat_s()); ok(mt_count == 5, "4 and 6 beats: every 12"); TWO(5, 5); run(60.5f * beat_s()); ok(!mt_count, "two of a length: never news"); TWO(4, 8); run(60.5f * beat_s()); ok(!mt_count, "  nor one twice the other");
    TWO(4, 6); run(12.2f * beat_s()); ok(REC.dk_met == 3u, "both rings light"); run(1.0f); ok(!REC.dk_met, "  for a moment"); EMPTY();
    knob[K_REVERB] = 0; knob[K_ECHO] = 0; TWO(4, 6); ok(loud(13.0f * beat_s()) < 1e-3f, "BELL at 0: silent"); SET(K_MEET, 20); TWO(4, 6); ok(loud(11.8f * beat_s()) < 1e-3f, "BELL up: not before they meet"); { const float a = loud(0.5f * beat_s()); ok(a > 0.05f && a < 0.5f, "  then a bell"); printf("  bell %.3f\n", a); } SET(K_MEET, 0); EMPTY();
    /* the countdown, against a count */
    { static const uint8_t L[6][6] = {{13, 17, 19, 23, 29, 31}, {13, 17, 0, 0, 0, 0}, {4, 6, 9, 0, 0, 0}, {7, 7, 5, 0, 0, 0}, {12, 18, 0, 8, 0, 30}, {1, 2, 3, 5, 7, 11}}; static const uint64_t LCM[6] = {86822723u, 221, 36, 35, 360, 2310}; MtSays s;
      for (int q = 0; q < 6; q++) { EMPTY(); for (i = 0; i < 6; i++) rl_reel[i].len = (uint16_t)(L[q][i] * RL_TPB); mt_ask(&s); ok(s.what == MT_WHEN && s.beats == LCM[q], "from the top: their least common multiple"); if (s.beats != LCM[q]) printf("  %d: %llu\n", q, (unsigned long long)s.beats);
        for (uint32_t t = 1, r = 7; t < 60; t++) { r = r * 1664525u + 1013904223u; const uint64_t past = (r >> 4) % LCM[q]; if (!past) continue; for (i = 0; i < 6; i++) if (L[q][i]) rl_ph[i] = (float)(past % L[q][i] * RL_TPB) + 6.0f; mt_ask(&s); if (s.what != MT_WHEN || s.beats != LCM[q] - past - 1u || fabsf(s.part - 0.75f) > 0.01f) { printf("  %d past %llu: %llu\n", q, (unsigned long long)past, (unsigned long long)s.beats); ok(0, "anywhere in it: what is left"); break; } } }
      EMPTY(); for (i = 0; i < 6; i++) rl_reel[i].len = (uint16_t)(L[0][i] * RL_TPB); mt_num(v, 86822723u); ok(!strcmp(v, "86 822 723"), "in threes"); mt_time(v, 86822723.0f * 60.0f / 70.0f); ok(!strcmp(v, "2.4 YEARS"), "2.4 YEARS at 70 BPM"); mt_ask(&s); ok(s.pair == 221 && s.a == 0 && s.b == 1, "A and B next, in 221 beats"); mt_time(v, 221.0f * 60.0f / 70.0f); ok(!strcmp(v, "3 MIN"), "  3 MIN");
      mt_num(v, 0); ok(!strcmp(v, "0"), "nought"); mt_num(v, 24137569000000u); ok(!strcmp(v, "24 137 569 000 000"), "the longest there can be");
      rl_ph[1] = 11.0f; mt_ask(&s); ok(s.what == MT_NEVER, "half a beat out: never"); rl_ph[1] = 0; rl_reel[2].speed = 14; mt_ask(&s); ok(s.what == MT_SPEED && s.reel == 2, "a SPEED of its own: says which"); rl_reel[2].speed = RL_SPEED0; rl_reel[4].drift = 1; mt_ask(&s); ok(s.what == MT_DRIFT && s.reel == 4, "DRIFT too"); rl_reel[4].drift = 0; rl_reel[5].len = 700; mt_ask(&s); ok(s.what == MT_BEATS && s.reel == 5, "a part of a beat too"); EMPTY(); rl_reel[0].len = 96; mt_ask(&s); ok(s.what == MT_FEW, "one: nobody to meet"); }
    /* and by playing: the count is right when it comes to nought */
    { MtSays s; EMPTY(); rl_reel[0].len = 3 * RL_TPB; rl_reel[1].len = 4 * RL_TPB; rl_reel[2].len = 5 * RL_TPB; mt_count = 0; sw_groove = 1; sw_restart = 1; run(7.3f * beat_s()); mt_ask(&s); ok(s.what == MT_WHEN && s.beats == 52, "playing: 60 beats less what has gone"); mt_lit = 0; run(((float)s.beats + s.part) * beat_s() - 0.05f); k = mt_count; run(0.1f); ok(mt_count > k && REC.dk_met == 7u, "  and there they all are"); }
    printf("shed_test: %d checks, %d failed\n", checks, fails); return fails != 0;
}
