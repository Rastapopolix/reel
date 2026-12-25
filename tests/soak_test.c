/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: anything at once (app_host.py; make test). Minutes of random keys, buttons, combinations, knobs and MIDI, from
 * several seeds: every setting stays in its range, the tape stays whole (notes in order, in their loops, the room kept),
 * the sound finite and unclipped; and when all is let go and stopped, it falls silent: no note hangs. */
#include <stdio.h>
#include <math.h>
extern int atoi(const char *);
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
static void frame(void) { app_frame(fm1_ms); }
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
#define MIN(st, a, b) do { uint32_t w_ = mi_w % (uint32_t)(sizeof midi_in_q / sizeof midi_in_q[0]); midi_in_q[w_] = ((uint32_t)(st) >> 4) | (uint32_t)(st) << 8 | (uint32_t)(a) << 16 | (uint32_t)(b) << 24; midi_in_time[w_] = midi_render_time; midi_in_source[w_] = 1; mi_w++; } while (0)
static uint32_t sr;
static uint32_t rnd(void) { sr ^= sr << 13; sr ^= sr >> 17; sr ^= sr << 5; return sr; }
static const char *whole(void)
{
    uint32_t r, k;
    for (k = 0; k < K_COUNT; k++) if (knob[k] > K_MAX[k] && k != K_FD_CC) return K_NAME[k];
    if (rl_count() > RL_NOTES) return "the store over its room";
    for (r = 0; r < RL_REELS; r++) {
        const RlReel *e = &rl_reel[r]; uint32_t f = rl_first(r);
        if (e->len > RL_TICKS || (e->n && !e->len)) return "a reel's length";
        if (e->level > 20 || e->pan > 20 || e->speed >= RL_SPEEDS || e->drift > 20 || e->wear > 20 || e->sound >= RS_SOUNDS || (e->sound == RS_DRUMS && !e->len) || e->tone > 20 || e->att > 20 || e->rel > 20 || e->echo > 20 || e->rev > 20) return "a reel's setting";
        for (k = 0; k < e->n; k++) { const RlNote *n = &rl_note[f + k]; if (n->at >= e->len || !n->len || n->note > 127u || (k && n->at < rl_note[f + k - 1u].at)) return "a note"; }
        if (!(rl_ph[r] >= -1.0f && rl_ph[r] <= (float)RL_TICKS + 1.0f)) return "a head";
    }
    for (k = 0; k < LP_MAX; k++) if (lp_root[k] && (lp_root[k] < 24u || lp_root[k] > 96u || !lp_len[k] || lp_len[k] > 16u || lp_vel[k] > 127u)) return "the pulse";
    for (k = 0; k < RL_V; k++) if (!(E.reels->v[k].env >= 0.0f && E.reels->v[k].env < 1.1f)) return "a voice";
    if (sw_page > PG_ABOUT && sw_page != PG_PRESETS) return "the page";
    return 0;
}
int main(int argc, char **argv)
{
    static const uint8_t B[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};
    uint32_t seeds = 6, s0 = argc > 2 ? (uint32_t)atoi(argv[2]) : 1u, s, i; if (argc > 1) seeds = (uint32_t)atoi(argv[1]);
    boot();
    for (s = s0; s < s0 + seeds; s++) {
        const char *bad = 0; char w[96]; uint32_t t;
        sr = s * 2654435761u;
        for (t = 0; t < 6000u && !bad; t++) {           /* (about 100 s each) */
            uint32_t q = rnd() % 100u, b = B[rnd() % sizeof B];
            if (q < 18u) { uint32_t k = rnd() % 27u; fm1_in.notes ^= 1u << k; if (fm1_in.notes >> k & 1u) fm1_in.notes_pressed |= 1u << k; }
            else if (q < 30u) { if (fm1_in.buttons >> b & 1u) { fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; } else { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; } }
            else if (q < 40u) { fm1_in.released |= fm1_in.buttons; fm1_in.buttons = 0; }
            else if (q < 60u) fm1_in.enc_steps[rnd() % 7u] += (int)(rnd() % 9u) - 4;
            else if (q < 64u) MIN(0x90, rnd() % 128u, rnd() % 128u);
            else if (q < 67u) MIN(0x80, rnd() % 128u, 0);
            else if (q < 71u) MIN(0xB0, rnd() % 128u, rnd() % 128u);
            else if (q < 72u) MIN("\xFA\xFB\xFC"[rnd() % 3u] & 0xFF, 0, 0);
            else if (q < 73u) MIN(0xF2, rnd() % 128u, 0);
            else if (q < 76u) MIN(0xF8, 0, 0);
            for (i = 0; i < 23u; i++) block();
            frame();
            bad = whole();
        }
        snprintf(w, sizeof w, "seed %u: %s, at frame %u", s, bad ? bad : "whole", t); ok(!bad, w);
        ok(isfinite(peak) && peak <= 1.0f, "the sound finite, unclipped");
        fm1_in.released |= fm1_in.buttons; fm1_in.buttons = 0; fm1_in.notes = 0; for (i = 0; i < 128u; i += 1u) { MIN(0x80, i, 0); if (i % 8u == 7u) { for (int j = 0; j < 23; j++) block(); frame(); } }
        MIN(0xB0, 64, 0); MIN(0xFC, 0, 0); for (i = 0; i < 40u; i++) { for (int j = 0; j < 23; j++) block(); frame(); }
        if (sw_groove) tap(SW_BTN_PLAY);
        if (rl_arm || lp_arm) tap(SW_BTN_TAP);
        if (sw_groove) tap(SW_BTN_PLAY);
        run(1.0f);
        { int h = 0; for (int k = 0; k < RL_V; k++) h += E.reels->v[k].gate > 0.0f && E.reels->v[k].hold > 44100 * 30; ok(!h, "no key's note hangs"); }
        run(60.0f); snprintf(w, sizeof w, "seed %u: silent once stopped (%d sounding)", s, E.reels->sounding); ok(!E.reels->sounding, w);
        { uint32_t n = 0; for (i = 0; i < RL_MO_N; i++) n += rl_mo[i].blocks != 0; ok(!n, "no MIDI note left on"); }
        peak = 0;
    }
    printf("soak_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
