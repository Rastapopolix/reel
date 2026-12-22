/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the keys (app_host.py; make test). SCALE: the white keys are the scale's notes from KEY, NOTES: the notes they
 * are, CHORDS: a chord each. Held as long as the key; in the top reel's sound; on PULSE and STEPS in the pulse's. STEPS:
 * a key writes its place. The pulse records, plays and clears. MIDI: notes as hard as played, the pedal, all notes off */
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
static uint32_t smp;
#define MIN(st, a, b) do { uint32_t w_ = mi_w % (uint32_t)(sizeof midi_in_q / sizeof midi_in_q[0]); midi_in_q[w_] = ((uint32_t)(st) >> 4) | (uint32_t)(st) << 8 | (uint32_t)(a) << 16 | (uint32_t)(b) << 24; midi_in_time[w_] = midi_render_time; midi_in_source[w_] = 1; mi_w++; } while (0)
int main(void)
{
    float lo; char v[16]; uint32_t i;
    boot(); (void)smp;
    ok(knob[K_KMODE] == KM_SCALE, "power-on: SCALE");
    knob[K_SCALE] = SC_MAJOR; knob[K_KEY] = 0; frame();
    down(key_at(0, 0)); run(0.3f);
    ok(held(RB_KEYS, &lo) == 1 && (int)lo % 12 == 0, "SCALE: the leftmost white key is KEY's note");
    printf("  leftmost key: %.0f\n", lo); float l0 = lo;
    down(key_at(0, 7)); run(0.1f); { int n = 0; for (int k = 0; k < RL_V; k++) if (E.reels->v[k].gate > 0.0f && E.reels->v[k].note == l0 + 12.0f) n++; ok(n == 1, "seven keys on: the octave, both held"); }
    up(key_at(0, 0)); run(0.1f); ok(held(RB_KEYS, &lo) == 1 && lo == l0 + 12.0f, "one let go, the other held on"); up(key_at(0, 7)); run(0.1f);
    ok(held(RB_KEYS, &lo) == 0, "both let go");
    knob[K_KMODE] = KM_NOTES; frame(); down(key_at(0, 0)); run(0.1f); ok(held(RB_KEYS, &lo) == 1 && lo == 41.0f, "NOTES: the first key is F"); up(key_at(0, 0)); run(0.1f);
    knob[K_KMODE] = KM_CHORDS; frame(); down(key_at(0, 4)); run(0.1f); ok(held(RB_KEYS, &lo) == 3, "CHORDS: three notes (SCALE's chord)"); up(key_at(0, 4)); run(0.1f);
    knob[K_CHORD] = CH_M9; frame(); down(key_at(0, 4)); run(0.1f); ok(held(RB_KEYS, &lo) == 5, "M9: five"); up(key_at(0, 4)); run(0.1f);
    knob[K_TRANSPOSE] = 14; knob[K_KMODE] = KM_NOTES; frame(); down(key_at(0, 0)); run(0.1f); held(RB_KEYS, &lo); ok(lo == 43.0f, "TRANSPOSE +2"); up(key_at(0, 0)); knob[K_TRANSPOSE] = 12; frame();
    tap(SW_BTN_OCTUP); ok(sw_octv == 1, "OCT+: an octave up"); down(key_at(0, 0)); run(0.1f); held(RB_KEYS, &lo); ok(lo == 53.0f, "and the keys with it"); tap(SW_BTN_OCTDN); up(key_at(0, 0)); run(0.1f);
    ok(held(RB_KEYS, &lo) == 0, "the octave changed while held: the note still lets go");
    rl_reel[2].sound = RS_BELL; knob[K_RL_RING] = 2; frame(); frame(); down(key_at(0, 0)); run(0.05f); { int b = 0; for (int k = 0; k < RL_V; k++) b |= E.reels->v[k].gate > 0.0f && E.reels->v[k].snd == RS_BELL; ok(b, "in the top reel's sound"); } up(key_at(0, 0)); run(0.1f);
    fm1_in.notes_pressed |= 1u << key_at(0, 0); frame(); run(0.1f); ok(!held(RB_KEYS, &lo), "a tap shorter than a frame: it lets go");
    knob[K_KMODE] = KM_SCALE; sw_page = PG_DECK; frame(); fm1_in.enc_steps[1] += 1; frame(); frame(); ok(knob[K_KMODE] == KM_CHORDS && said("CHORDS"), "ALGORITHM (CHORD) turned: the keys play chords"); knob[K_KMODE] = KM_NOTES; frame();
    /* the pulse */
    sw_page = PG_PULSE; frame(); down(key_at(0, 0)); run(0.05f); ok(held(RB_PULSE, &lo) == 1 && !held(RB_KEYS, &lo), "on PULSE: the pulse's sound"); up(key_at(0, 0)); run(0.1f);
    sw_page = PG_STEPS; knob[K_ST_STEP] = 4; frame(); frame(); down(key_at(0, 2)); run(0.3f); up(key_at(0, 2)); run(0.1f);
    ok(lp_root[4] == 45u && !lp_chord[4] && knob[K_ST_ROOT] == 10u, "STEPS: a key writes the place's note"); sw_val_text(K_ST_ROOT, v); printf("  the place reads %s\n", v);
    knob[K_ST_ROOT] = 0; frame(); frame(); ok(!lp_root[4], "NOTE to NONE: gone"); knob[K_ST_ROOT] = 1; frame(); frame(); ok(lp_root[4] == 45u && lp_len[4] == 2u, "from NONE: the last note, an eighth");
    knob[K_ST_LEN] = 5; frame(); frame(); ok(lp_len[4] == 6u, "LENGTH");
    sw_groove = 1; sw_restart = 1; run(0.02f); { int n = 0, was = 0; for (i = 0; i < 64; i++) { beats(0.125f); int h = held(RB_PULSE, &lo) > 0; n += h && !was; was = h; } printf("  the pulse: %d times in 8 beats of %u\n", n, lp_places() / 4u); ok(n >= 1, "PLAY: the pulse plays"); }
    sw_groove = 0; run(0.2f); for (i = 0; i < LP_MAX; i++) lp_root[i] = 0; sw_page = PG_PULSE; knob[K_LP_QUANT] = 0; frame();
    tap(SW_BTN_TAP); ok(lp_arm && !rl_arm && sw_groove, "REC on PULSE: the pulse, PLAY on"); beats(1.05f); play(3, 0.5f); beats(0.4f); play(5, 0.25f);
    ok(lp_count() == 2u, "two notes in"); { uint32_t a = 99; for (i = 0; i < LP_MAX; i++) if (lp_root[i]) { a = i; break; } printf("  at %u, %u long\n", a, a < LP_MAX ? lp_len[a] : 0u); ok(a == 4u && lp_len[a] == 2u, "where it was played, as long as held"); }
    sw_page = PG_DECK; frame(); play(6, 0.2f); ok(lp_count() == 3u, "on another page, the pulse still records"); tap(SW_BTN_TAP); ok(!lp_arm, "REC again: off");
    play(7, 0.2f); ok(lp_count() == 3u, "then nothing more goes in");
    tap(SW_BTN_PLAY); knob[K_LP_CLEAR] = 1; frame(); ok(lp_count() == 3u, "CLEAR once: asks"); run(0.4f); knob[K_LP_CLEAR] = 1; frame(); ok(!lp_count(), "again: cleared"); undo(); ok(lp_count() == 3u, "UNDO: back");
    /* MIDI */
    MIN(0x90, 60, 127); run(0.05f); { float a = 0; for (int k = 0; k < RL_V; k++) if (E.reels->v[k].gate > 0.0f) a = E.reels->v[k].vel; MIN(0x80, 60, 0); run(0.05f); ok(a > 0.0f && !held(RB_KEYS, &lo), "a MIDI note on and off");
      MIN(0x90, 60, 20); run(0.05f); float b = 0; for (int k = 0; k < RL_V; k++) if (E.reels->v[k].gate > 0.0f) b = E.reels->v[k].vel; ok(b < 0.5f * a, "velocity"); MIN(0x90, 60, 0); run(0.05f); ok(!held(RB_KEYS, &lo), "velocity 0: off"); }
    MIN(0xB0, 64, 127); MIN(0x90, 62, 90); run(0.05f); MIN(0x80, 62, 0); run(0.05f); ok(held(RB_KEYS, &lo) == 1, "the pedal holds"); MIN(0xB0, 64, 0); run(0.05f); ok(!held(RB_KEYS, &lo), "and lets go");
    MIN(0x90, 62, 90); MIN(0x90, 65, 90); run(0.05f); MIN(0xB0, 123, 0); run(0.05f); ok(!held(RB_KEYS, &lo), "CC 123: all off");
    run(1.0f); knob[K_RL_RING] = 0; frame(); rl_clear(); for (i = 0; i < RL_HEARD; i++) rl_heard[i].note = 0; MIN(0x90, 60, 90); run(0.3f); MIN(0x80, 60, 0); run(0.1f); MIN(0xB0, 20, 127); run(0.1f); ok(rl_reel[0].n == 1u && rl_note[0].note == 60u, "CC 20: ADD, the MIDI note a loop");
    MIN(0xB0, 21, 127); run(0.1f); ok(rl_reel[0].flags & RLF_FROZEN, "CC 21: FREEZE"); MIN(0xB0, 22, 127); run(0.1f); ok(rl_reel[1].len, "CC 22: TWIN"); MIN(0xB0, 23, 127); run(0.1f); ok(!rl_reel[0].len, "CC 23: ERASE");
    MIN(0xB0, 12, 127); run(0.1f); ok(knob[K_FEEDBACK] == K_MAX[K_FEEDBACK], "CC 12: FEEDBACK");
    printf("keys_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
