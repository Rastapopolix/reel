/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: DIRECTION (REEL 2, KNOB 4) and the reversed twin (app_host.py; make test). REVERSE plays a reel's loop as its
 * mirror, each note's end where its start was and its swell (its RELEASE, up to 4 s) before it; the envelope turned round
 * (a slow rise, a quick stop), the keys still forwards; the spool turns the other way. REC onto a reversed reel writes the
 * mirror, so a note comes back when it was played. ERASE keeps DIRECTION; SAVE + TWIN makes a twin running the other way;
 * UNDO takes it back; a preset keeps it. */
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
        if (v->gate > 0.0f && gate_was[k] <= 0.0f && v->bus == 0 && nstart < 8) { started[nstart] = v->note; started_at[nstart++] = tnow; }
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
static void saveblack(uint32_t mv) { press(SW_BTN_SAVE); down(key_at(1, mv)); up(key_at(1, mv)); let(SW_BTN_SAVE); }
static void undo(void) { press(SW_BTN_SAVE); press(SW_BTN_OCTDN); let(SW_BTN_OCTDN); let(SW_BTN_SAVE); }

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
    char v[16];

    /* the knob: REEL 2's fourth, the top reel's own */
    rl_clear(); knob[K_RL_RING] = 0; frame();
    sw_val_text(K_RL_DIR, v); ok(!strcmp(v, "FORWARD"), "DIRECTION: FORWARD at first");
    rl_reel[0].len = 8u * RL_TPB; rl_reel[0].rel = 0; rl_reel[0].att = 0;
    (void)rl_add(0, 1u * RL_TPB, RL_TPB, 60, 20); (void)rl_add(0, 4u * RL_TPB, RL_TPB, 64, 20);
    knob[K_RL_DIR] = 1; frame(); frame();
    ok(rl_reel[0].flags & RLF_REV, "turned: the top reel REVERSE"); sw_val_text(K_RL_DIR, v); ok(!strcmp(v, "REVERSE"), "shown REVERSE");

    /* the order: forwards 60 then 64; reversed, the mirror: 64 (at 8 - 4 - 1 = 3 beats) then 60 (at 6) */
    {
        rl_reel[0].flags &= ~RLF_REV; knob[K_RL_DIR] = 0; frame(); frame();
        nstart = 0; tnow = 0; sw_groove = 1; sw_restart = 1; run(8.0f * beat_s() - 0.05f); sw_groove = 0; run(0.3f);
        ok(nstart == 2 && started[0] == 60.0f && started[1] == 64.0f, "FORWARD: 60, then 64");
        rl_reel[0].flags |= RLF_REV; knob[K_RL_DIR] = 1; frame(); frame();
        nstart = 0; tnow = 0; sw_groove = 1; sw_restart = 1; run(8.0f * beat_s() - 0.05f); sw_groove = 0; run(0.3f);
        ok(nstart == 2 && started[0] == 64.0f && started[1] == 60.0f, "REVERSE: 64 first, then 60");
        printf("  REVERSE: %.0f at %.2f s, %.0f at %.2f s (a beat %.2f s)\n", started[0], started_at[0], started[1], started_at[1], beat_s());
        ok(nstart == 2 && fabsf(started_at[0] - 3.0f * beat_s()) < 0.2f && fabsf(started_at[1] - 6.0f * beat_s()) < 0.2f, "at the mirror: 3 and 6 beats in (less the swell, 50 ms)");
    }
    /* the envelope turned round: a slow rise over the RELEASE, a quick stop; the keys forwards */
    rl_reel[0].att = 2; rl_reel[0].rel = 14; frame(); frame();
    ok(E.reels->b[0].att > 0.5f && E.reels->b[0].rel < 0.02f, "REVERSE: a slow swell in, a quick stop");
    ok(E.reels->b[RB_KEYS].att < 0.01f && E.reels->b[RB_KEYS].rel > 1.0f, "the keys, as the top reel, still forwards");
    printf("  bus 0: att %.3f s, rel %.3f s; keys: att %.3f, rel %.3f\n", E.reels->b[0].att, E.reels->b[0].rel, E.reels->b[RB_KEYS].att, E.reels->b[RB_KEYS].rel);
    rl_reel[0].att = 0; rl_reel[0].rel = 0; frame();

    /* the spool the other way */
    {
        uint16_t t0, t1;
        sw_groove = 1; run(0.5f); frame(); t0 = REC.dk_turn[0]; run(0.5f); frame(); t1 = REC.dk_turn[0];
        ok((int16_t)(t1 - t0) < 0, "REVERSE: the spool turns the other way");
        rl_reel[0].flags &= ~RLF_REV; knob[K_RL_DIR] = 0; frame(); run(0.5f); frame(); t0 = REC.dk_turn[0]; run(0.5f); frame(); t1 = REC.dk_turn[0];
        ok((int16_t)(t1 - t0) > 0, "FORWARD: as before");
        sw_groove = 0; run(0.2f); frame();
    }
    /* REC onto a reversed reel: the mirror written, so a note comes back when it was played */
    {
        uint32_t n0, j; float when = -1.0f;
        rl_reel[0].flags |= RLF_REV; knob[K_RL_DIR] = 1; frame();
        sw_groove = 1; sw_restart = 1; run(0.02f);
        press(SW_BTN_TAP); let(SW_BTN_TAP);
        n0 = rl_reel[0].n;
        run(2.0f * beat_s()); down(key_at(0, 4)); run(0.5f * beat_s()); up(key_at(0, 4));
        press(SW_BTN_TAP); let(SW_BTN_TAP);
        ok(rl_reel[0].n == n0 + 1u, "REC onto it: the note on the tape");
        for (j = 0; j < rl_reel[0].n; j++) if (!((rl_note[rl_first(0) + j].at == RL_TPB && rl_note[rl_first(0) + j].note == 60u) || (rl_note[rl_first(0) + j].at == 4u * RL_TPB && rl_note[rl_first(0) + j].note == 64u))) {
            float at = rl_rev_at(&rl_reel[0], &rl_note[rl_first(0) + j], (float)rl_reel[0].len, rl_tail[0]);
            when = at / (float)RL_TPB;
        }
        printf("  REC on REVERSE: played about 2 beats in, sounds at %.2f beats\n", when);
        ok(when > 1.6f && when < 2.6f, "and it sounds where it was played (about 2 beats in)");
        sw_groove = 0; run(0.2f); frame();
    }
    /* ERASE keeps DIRECTION (as the reel's sound); a preset keeps it */
    rl_erase(0); ok((rl_reel[0].flags & RLF_REV) && !rl_reel[0].len, "ERASE: the tape off, DIRECTION kept");
    /* SAVE + TWIN: the twin the other way */
    {
        rl_clear(); knob[K_RL_RING] = 1; frame();
        rl_reel[1].len = 8u * RL_TPB; (void)rl_add(1, 0, RL_TPB, 62, 20); frame();
        saveblack(MV_TWIN);
        ok(!strcmp(REC.corner[3], "RTWIN A") && (rl_reel[0].flags & RLF_TWIN) && (rl_reel[0].flags & RLF_REV) && !(rl_reel[1].flags & RLF_REV), "SAVE + TWIN: RTWIN, a twin running the other way");
        printf("  corner: %s\n", REC.corner[3]);
        undo(); ok(!rl_reel[0].len, "UNDO: the twin gone");
    }
    printf("reverse_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
