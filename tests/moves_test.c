/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the black keys, recording and UNDO (app_host.py; make test). ADD, FREEZE, TWIN, ERASE on the reel at the top,
 * with SAVE: every reel frozen, INIT; SAVE + ADD forgets what was heard. The macros move and go back, or stay (FREEZE while held). POLY and the last mute.
 * What is heard is what the tape gets: at another SPEED or DECK SPEED it plays back at the pitch and time it was played.
 * A FROZEN reel is never taken. UNDO (SAVE + OCT-) takes back each, and again brings it back. */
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
static int pitch_of(int bus) { for (int k = 0; k < RL_V; k++) if (E.reels->v[k].gate > 0.0f && E.reels->v[k].bus == bus) return (int)(E.reels->v[k].note + 0.5f); return 0; }
int main(void)
{
    uint32_t i, r;
    boot(); knob[K_KMODE] = KM_NOTES; frame();
    undo(); ok(!strcmp(REC.corner[3], "NO UNDO") && sw_octv == 0, "nothing to undo: NO UNDO, the octave left");
    black(MV_ADD); ok(said("NOTHING"), "ADD with nothing played");
    play(0, 1.0f); beats(1.0f); play(2, 0.5f);
    black(MV_ADD); ok(said("ADD A") && rl_reel[0].n == 2u && rl_reel[0].len == 13u * RL_TPB && knob[K_RL_RING] == 0u, "ADD: what was just played, a loop on the empty top reel");
    ok(rl_note[0].at == 0u && fabsf((float)rl_note[1].at - 2.0f * RL_TPB) < 4.0f && fabsf((float)rl_note[0].len - RL_TPB) < 4.0f && rl_note[0].note == 41u + key_at(0, 0), "placed as played");
    printf("  ADD: %u at %u (%u), %u at %u (%u)\n", rl_note[0].note, rl_note[0].at, rl_note[0].len, rl_note[1].note, rl_note[1].at, rl_note[1].len);
    undo(); ok(!rl_reel[0].len && !rl_count(), "UNDO: gone"); undo(); ok(rl_reel[0].n == 2u, "REDO: back");
    play(4, 0.5f); black(MV_ADD); ok(said("ADD B") && knob[K_RL_RING] == 1u && rl_reel[1].len, "the top reel taken: onto the next free one, which comes to the top");
    ok(rl_reel[1].n == 1u, "with only what was played since the last ADD"); black(MV_ADD); ok(said("NOTHING"), "the same notes aren't added twice");
    {   /* SAVE + ADD: what was heard forgotten, so a new take starts clean (Theo 2026-12-25) */
        uint32_t r0 = knob[K_RL_RING];
        saveblack(MV_ADD); ok(said("NOTHING"), "SAVE + ADD with nothing heard: NOTHING");
        play(6, 0.5f); play(7, 0.5f); saveblack(MV_ADD); ok(said("FORGOT") && !rl_heard_any(2), "SAVE + ADD: FORGOT, and ADD has nothing to take");
        ok(rl_reel[2].len == 0u && knob[K_RL_RING] == r0, "nothing put on a reel by it");
        black(MV_ADD); ok(said("NOTHING"), "ADD after it: NOTHING");
        play(3, 0.5f); black(MV_ADD); ok(said("ADD C") && rl_reel[2].n == 1u, "the next take alone, without the forgotten one");
        undo(); ok(!rl_reel[2].len, "(UNDO: that take off again)"); knob[K_RL_RING] = (uint8_t)r0; frame();
    }
    knob[K_RL_RING] = 0; frame(); rl_reel[0].sound = RS_BELL; rl_reel[0].tone = 13; frame(); play(5, 0.5f); black(MV_ADD); ok(said("ADD C") && rl_reel[2].sound == RS_BELL && rl_reel[2].tone == 13u, "it sounds as it was played"); undo(); ok(!rl_reel[2].len && rl_reel[2].sound == RS_PAD, "UNDO: that reel's own sound back"); knob[K_RL_RING] = 1; frame();
    rl_reel[1].drift = 0; black(MV_TWIN); ok(said("TWIN C") && rl_reel[2].n == rl_reel[1].n && rl_reel[2].drift == 2u && (rl_reel[2].flags & RLF_TWIN) && knob[K_RL_RING] == 1u, "TWIN: a copy, a little fast");
    knob[K_RL_RING] = 2; frame(); black(MV_TWIN); ok(said("TWIN D") && rl_reel[3].drift == 4u, "a twin's twin: faster again, so they slide too");
    undo(); ok(!rl_reel[3].len, "UNDO: that twin gone");
    knob[K_RL_RING] = 1; frame(); black(MV_FREEZE); ok(said("FROZEN") && (rl_reel[1].flags & RLF_FROZEN), "FREEZE"); black(MV_FREEZE); ok(said("THAWED") && !(rl_reel[1].flags & RLF_FROZEN), "again: thawed");
    saveblack(MV_FREEZE); ok(said("FRZ ALL") && (rl_reel[0].flags & rl_reel[1].flags & rl_reel[2].flags & RLF_FROZEN) && !(rl_reel[4].flags & RLF_FROZEN), "SAVE + FREEZE: every reel with a tape");
    rl_reel[1].sound = RS_REED; rl_reel[1].wear = 7; frame(); black(MV_ERASE); ok(said("ERASED") && !rl_reel[1].len && rl_reel[1].sound == RS_REED && rl_reel[1].wear == 7u, "ERASE: the tape off, its sound stays");
    undo(); ok(rl_reel[1].len && rl_reel[1].n, "UNDO: the tape back"); black(MV_ERASE); black(MV_ERASE); ok(said("EMPTY"), "ERASE an empty one: says so");
    /* FROZEN reels are never taken */
    for (r = 0; r < 6u; r++) { rl_erase(r); rl_reel[r].len = RL_TPB * 4u; (void)rl_add(r, 0, 12, 50 + r, 20); rl_reel[r].flags = RLF_FROZEN; }
    knob[K_RL_RING] = 0; frame(); play(1, 0.5f); black(MV_ADD); ok(said("NO REEL"), "ADD, every reel frozen: NO REEL"); black(MV_TWIN); ok(said("NO REEL"), "TWIN too");
    knob[K_AU_ON] = 1; knob[K_AU_RATE] = 20; sw_groove = 1; run(8.0f); knob[K_AU_ON] = 0; sw_groove = 0; { int same = 1; for (r = 0; r < 6u; r++) same &= rl_reel[r].len == RL_TPB * 4u && rl_note[r].note == 50u + r; ok(same, "AUTO too: all six as they were"); }
    /* what is heard is what plays back, at any speed */
    for (i = 0; i < 4u; i++) {
        static const uint8_t DK[4] = {12, 5, 12, 0}, SP[4] = {12, 12, 5, 19};
        float b0, d0; int p;
        rl_clear(); run(2.0f); knob[K_RC_LEN] = 2; knob[K_DK_SPEED] = DK[i]; knob[K_RL_RING] = 0; rl_reel[0].speed = SP[i]; sw_page = PG_REEL; frame(); frame(); run(3.0f);
        tap(SW_BTN_TAP); beats(0.5f); down(key_at(0, 3)); beats(1.0f); p = pitch_of(RB_KEYS); up(key_at(0, 3)); beats(1.0f); tap(SW_BTN_TAP);
        d0 = (float)rl_reel[0].len / (rl_rate(&rl_reel[0]) * rl_deck());
        ok(rl_reel[0].n == 1u && fabsf(d0 - 2.0f * RL_TPB) < 4.0f, "FREE: the loop as long as it was played");
        b0 = 0; for (int k = 0; k < 400 && !b0; k++) { run(0.02f); b0 = (float)pitch_of(0); }
        printf("  deck %d, reel %d: played %d, back at %d + %.0f; the loop %.1f ticks as heard\n", DK[i] - 12, SP[i] - 12, p, (int)b0, E.reels->bend_now, d0);
        ok(fabsf(b0 + E.reels->bend_now - (float)p) < 0.6f, "and it comes back at the pitch it was played"); tap(SW_BTN_PLAY); run(0.1f);
    }
    knob[K_RC_LEN] = 0; knob[K_DK_SPEED] = 12; rl_clear(); frame(); run(2.0f);
    /* REC: from any page; a note still held at the end is kept; UNDO takes the take back; a chord whole */
    sw_page = PG_DECK; knob[K_RL_RING] = 3; frame(); tap(SW_BTN_TAP); ok(rl_arm == 4u, "REC from DECK: onto the top reel"); beats(1.0f); down(key_at(0, 2)); beats(1.0f); tap(SW_BTN_TAP); ok(!rl_arm && rl_reel[3].n == 1u && fabsf((float)rl_note[0].len - RL_TPB) < 4.0f, "REC again with the key still held: the note kept"); up(key_at(0, 2)); ok(rl_reel[3].n == 1u, "(once)"); black(MV_ADD); ok(said("NOTHING"), "what REC took isn't ADD's too");
    undo(); ok(!rl_reel[3].len, "UNDO: the take gone"); tap(SW_BTN_PLAY);
    knob[K_KMODE] = KM_CHORDS; frame(); tap(SW_BTN_TAP); beats(0.5f); play(3, 0.5f); tap(SW_BTN_PLAY); ok(rl_reel[3].n == 3u && !rl_arm, "CHORDS: every note of the chord on the tape; STOP ends the take");
    tap(SW_BTN_TAP); beats(0.5f); play(5, 0.3f); tap(SW_BTN_TAP); ok(rl_reel[3].n == 6u, "REC on a reel with a loop: over it"); undo(); ok(rl_reel[3].n == 3u, "UNDO: the first take alone"); tap(SW_BTN_PLAY); knob[K_KMODE] = KM_NOTES; frame();
    rl_reel[3].wear = 20; rl_reel[3].age = 65000; tap(SW_BTN_TAP); beats(60.0f); ok(rl_reel[3].len, "worn out under a take: it stays till the take ends"); tap(SW_BTN_TAP); beats(24.0f); ok(!rl_reel[3].len, "then goes"); tap(SW_BTN_PLAY);
    /* the macros */
    {   uint32_t mk = key_at(1, MV_COUNT + 1u), k = mc_dest[1][0], v0 = knob[k], v1;
        down(mk); fm1_in.enc_steps[2] += 12; frame(); frame(); ok(sw_kv[k] != v0 && knob[k] == v0, "TAPE held, KNOB 1: the setting moves"); up(mk); run(0.5f); ok(sw_kv[k] == v0, "let go: back");
        down(mk); fm1_in.enc_steps[2] += 12; frame(); frame(); black(MV_FREEZE); ok(!(rl_reel[knob[K_RL_RING]].flags & RLF_FROZEN), "FREEZE while it is held: not the reel's"); up(mk); run(0.5f); v1 = knob[k]; ok(v1 != v0 && sw_kv[k] == v1, "but the move kept"); undo(); ok(knob[k] == v0, "UNDO: back"); }
    sw_page = PG_VOICE; fm1_in.enc_steps[3] += 1; run(0.1f); ok(REC.knobs_on, "a knob turned: its dials"); black(MV_ADD); run(0.1f); ok(!REC.knobs_on && !strcmp(REC.corner[3], "NOTHING"), "a black key's word shows, the dials out of its way");
    /* the mutes, INIT */
    black(MV_COUNT + MACROS); ok(rl_mute == 1u && said("MUTED"), "POLY: muted"); black(MV_COUNT + MACROS + 1u); ok(rl_mute == 3u && said("TWINS -"), "the last: the twins"); black(MV_COUNT + MACROS); black(MV_COUNT + MACROS + 1u); ok(!rl_mute, "both again: heard");
    rl_reel[0].len = 48u; knob[K_FEEDBACK] = 40u; rl_mute = 1; frame(); saveblack(MV_ERASE); ok(knob[K_FEEDBACK] == knob0[K_FEEDBACK] && rl_reel[0].len == 48u && !rl_mute, "SAVE + ERASE: INIT, the tape kept, nothing muted"); undo(); ok(knob[K_FEEDBACK] == 40u, "UNDO: the sound back"); undo(); ok(knob[K_FEEDBACK] == knob0[K_FEEDBACK], "REDO");
    knob[K_FEEDBACK] = 41u; lp_root[7] = 55; frame(); saveblack(MV_ERASE); saveblack(MV_ERASE); ok(!rl_count() && !rl_reel[0].len && !lp_count() && said("NEW TAPE"), "SAVE + ERASE twice: a new tape"); undo(); ok(rl_reel[0].len == 48u && knob[K_FEEDBACK] == 41u && lp_root[7] == 55u, "UNDO: all of it back"); lp_root[7] = 0;
    /* a built-in preset, UNDO: the tape and the sound as they were */
    knob[K_FEEDBACK] = 37u; rl_clear(); rl_reel[2].len = 100u; (void)rl_add(2, 5, 6, 61, 9); lp_root[3] = 50; frame(); knob[K_PR_SLOT] = 10; frame(); run(0.4f); knob[K_PR_LOAD] = 1; frame(); ok(knob[K_FEEDBACK] != 37u && rl_reel[0].len, "a preset loaded"); undo();
    ok(knob[K_FEEDBACK] == 37u && !rl_reel[0].len && rl_reel[2].n == 1u && rl_note[0].note == 61u && lp_root[3] == 50u, "UNDO: sound, tape and pulse back"); undo(); ok(rl_reel[0].len && knob[K_FEEDBACK] != 37u, "REDO");
    printf("moves_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
