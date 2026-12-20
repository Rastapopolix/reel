/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the record player's feel (app_host.py; make test).
 * WARP sways once a turn of the record: with PLAY, once a bar; slowing as the record slows; still when it stands.
 * CRACKLE follows the needle: full while PLAY turns the record, fading as it slows, none while it stands (HISS stays).
 * NEEDLE DROP: stopped on STEPS or BSTEP, the needle ticks over each place STEP passes; where it comes to rest the
 * place's stab or bass note plays, briefly; a quick turn plays only where it stops; an empty place, nothing. */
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

static void frame(void)
{
    app_frame(fm1_ms);                                  /* (the audio moves fm1_ms on, as the FM-1's does) */
    static int32_t o[2 * BLOCK];
    for (int i = 0; i < 23; i++) app_audio_block(o, BLOCK, 0);
}
static void frames(int n) { while (n--) frame(); }
static void press(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; frame(); }
static void let(uint32_t b) { fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; frame(); }
static void play(void) { press(SW_BTN_PLAY); let(SW_BTN_PLAY); }
static float wow_hz(void) { return asinf(E.tape.wow.ks) * 44100.0f / 6.2831853f; }
static double tape_energy(float crackle, float hiss, float turn, uint32_t ticks)   /* the tape stage alone, on silence */
{
    static Tape t; static float L[32], R[32]; double e = 0.0;
    tape_init(&t);
    t.p.crackle = crackle; t.p.hiss = hiss; t.p.turn = turn; t.p.wow = 0.0f; t.p.flutter = 0.0f;
    for (int b = 0; b < 2000; b++) {
        if (b == 1000) t.p.tick += ticks;
        for (int i = 0; i < 32; i++) L[i] = R[i] = 0.0f;
        tape_block(&t, L, R, 32);
        if (b >= 1000) for (int i = 0; i < 32; i++) e += (double)L[i] * L[i];
    }
    return e;
}
static int bass_on(void) { return E.bass.gate > 0.0f; }

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;

    /* the tape stage alone: CRACKLE follows the needle, HISS doesn't, a tick is a soft burst */
    ok(tape_energy(1.0f, 0.0f, 1.0f, 0) > 1e-4, "CRACKLE, the record turning: heard");
    ok(tape_energy(1.0f, 0.0f, 0.0f, 0) == 0.0, "CRACKLE, the record still: none");
    { double h = tape_energy(1.0f, 0.0f, 0.5f, 0), f = tape_energy(1.0f, 0.0f, 1.0f, 0);
      ok(h > 0.1 * f && h < 0.5 * f, "CRACKLE, half speed: quieter"); }
    ok(tape_energy(0.0f, 1.0f, 0.0f, 0) > 1e-4, "HISS, the record still: still there");
    ok(tape_energy(0.0f, 0.0f, 1.0f, 0) == 0.0, "nothing on: silence");
    { double e = tape_energy(0.0f, 0.0f, 0.0f, 1);
      ok(e > 1e-6 && e < 2e-3, "a tick: a soft burst (about -45 dB, 2 ms)"); }

    /* WARP once a turn: a bar with PLAY */
    play(); frames(120);
    float bar_hz = 1.0f / (16.0f * sw_step_s);
    ok(fabsf(E.tape.p.rev_hz - bar_hz) < 0.02f * bar_hz, "PLAY: the record turns once a bar");
    ok(fabsf(wow_hz() - bar_hz) < 0.02f, "PLAY: WARP sways once a turn");
    ok(E.tape.p.turn > 0.99f, "PLAY: the needle at full speed");
    play(); frames(2);
    ok(E.tape.p.turn < 1.0f && E.tape.p.turn > 0.0f && wow_hz() < bar_hz, "STOP: slowing, WARP and crackle with it");
    frames(300);
    ok(rv_run == 0u && E.tape.p.rev_hz == 0.0f && E.tape.p.turn == 0.0f, "at rest: no WARP, no crackle");
    ok(fabsf(wow_hz()) < 1e-3f, "at rest: the sway stands still");
    /* the BRAKE too */
    play(); frames(120);
    press(SW_BTN_SAVE); press(SW_BTN_PLAY); let(SW_BTN_PLAY); let(SW_BTN_SAVE);
    while (fm1_ms - br_ms < br_len / 2u) frame();
    ok(E.tape.p.turn > 0.25f && E.tape.p.turn < 0.75f, "BRAKE: the crackle slows with the record");
    while (br_on) frame();
    frames(4);
    ok(E.tape.p.turn == 0.0f && E.tape.p.rev_hz == 0.0f, "BRAKE: still");
    E.m.brake = 1.0f;

    /* NEEDLE DROP on STEPS */
    knob[K_LP_BARS] = 0;
    for (int i = 0; i < LP_MAX; i++) { lp_root[i] = 0; lp_vox[i] = 0; }
    lp_root[3] = 48; lp_len[3] = 1; lp_vel[3] = 100;
    sw_page = PG_STEPS; knob[K_ST_STEP] = 0; frames(10);
    uint32_t tk = E.tape.p.tick, id = (uint32_t)E.chord.chord_id;
    knob[K_ST_STEP] = 1; frame(); knob[K_ST_STEP] = 2; frame(); knob[K_ST_STEP] = 3; frame();
    ok(E.tape.p.tick == tk + 3u, "STEPS: a tick for each place passed");
    ok((uint32_t)E.chord.chord_id == id, "a quick turn: nothing played yet");
    frames(10);
    ok((uint32_t)E.chord.chord_id == id + 1u, "come to rest on a stab: it plays, once");
    { int held = 0; for (int j = 0; j < 10; j++) if (E.chord.v[j].on && (E.chord.v[j].amp.stage == 1 || E.chord.v[j].amp.stage == 2)) held = 1;
      ok(held, "the drop's chord held a moment (not let go as it starts)"); }
    frames(20);
    { int rel = 1; for (int j = 0; j < 10; j++) if (E.chord.v[j].on && E.chord.v[j].amp.stage && E.chord.v[j].amp.stage != 3) rel = 0;
      ok(rel, "briefly: let go"); }
    id = (uint32_t)E.chord.chord_id;
    knob[K_ST_STEP] = 4; frames(15);
    ok((uint32_t)E.chord.chord_id == id, "an empty place: nothing");
    knob[K_ST_STEP] = 1; frame(); knob[K_ST_STEP] = 3; frames(15);
    ok((uint32_t)E.chord.chord_id == id + 1u, "back on the stab: again");
    sw_page = PG_DUB; frames(3); knob[K_ST_STEP] = 0; sw_page = PG_STEPS; frames(15);
    ok((uint32_t)E.chord.chord_id == id + 1u, "coming to the page: no drop");

    /* PLAY: no drop, no tick */
    play(); frames(5); tk = E.tape.p.tick; id = (uint32_t)E.chord.chord_id;
    knob[K_ST_STEP] = 3; frames(15);
    ok(E.tape.p.tick == tk, "PLAY: no tick");
    play(); frames(300);

    /* NEEDLE DROP on BSTEP */
    sw_page = PG_BSTEPS; knob[K_BS_LEVEL] = 12; knob[K_BS_MODE] = BM_STEPS;
    for (int i = 0; i < BS_MAX; i++) bt_note[i] = 0;
    knob[K_BT_STEP] = 0; frames(30);
    bt_note[5] = 13; bt_len[5] = 2; frames(30);
    ok(!bass_on(), "BSTEP: quiet");
    tk = E.tape.p.tick;
    knob[K_BT_STEP] = 2; frame(); knob[K_BT_STEP] = 5; frames(10);
    ok(E.tape.p.tick == tk + 2u, "BSTEP: a tick for each place passed");
    ok(bass_on(), "come to rest on a bass note: it plays");
    frames(40);
    ok(!bass_on(), "briefly");
    knob[K_BT_STEP] = 6; frames(15);
    ok(!bass_on(), "an empty place: nothing");

    /* STEPS as Theo uses it: chords placed with ROOT and keys, then PLAY plays them; ROOT turned stopped: heard */
    sw_groove = 0; frames(300);
    for (int i = 0; i < LP_MAX; i++) lp_root[i] = 0;
    knob[K_PATTERN] = PAT_SKANK; knob[K_LP_BARS] = 0;
    sw_page = PG_STEPS; knob[K_ST_STEP] = 0; frames(20);
    uint32_t id0 = (uint32_t)E.chord.chord_id;
    fm1_in.enc_steps[3] += 13; frames(3);               /* KNOB 2, ROOT: a stab on 1:1 */
    ok(lp_root[0] != 0, "ROOT turned on an empty place: a stab placed");
    ok(knob[K_PATTERN] == PAT_LOOP, "a stab placed: PATTERN to LOOP, so PLAY plays it");
    frames(12);
    ok((uint32_t)E.chord.chord_id == id0 + 1u, "ROOT turned, stopped: the chord heard once it rests");
    id0 = (uint32_t)E.chord.chord_id;
    for (int t = 0; t < 3; t++) { fm1_in.enc_steps[3] += 1; frames(1); }
    ok((uint32_t)E.chord.chord_id == id0, "turning on: not yet");
    frames(12);
    ok((uint32_t)E.chord.chord_id == id0 + 1u, "re-pitched: the new chord heard, once");
    knob[K_ST_STEP] = 8; frames(20); id0 = (uint32_t)E.chord.chord_id;
    fm1_in.notes |= 1u << 4; fm1_in.notes_pressed |= 1u << 4; frames(2); fm1_in.notes &= ~(1u << 4); frames(20);
    ok(lp_root[8] != 0, "a key on 1:9: a stab placed");
    ok((uint32_t)E.chord.chord_id == id0 + 1u, "a key: heard once (as pressed), not again");
    frames(30); id0 = (uint32_t)E.chord.chord_id;
    sw_groove = 1; sw_restart = 1;
    { int got0 = 0, got8 = 0; uint32_t last = id0;
      for (int f = 0; f < 200; f++) { frame(); if ((uint32_t)E.chord.chord_id != last) { last = (uint32_t)E.chord.chord_id; if ((uint32_t)E.chord.root == lp_root[0]) got0 = 1; if ((uint32_t)E.chord.root == lp_root[8]) got8 = 1; } }
      ok(got0 && got8, "PLAY: the placed stabs play"); }
    sw_groove = 0; frames(300);
    printf("vinyl_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
