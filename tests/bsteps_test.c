/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: BASS STEPS (app_host.py; make test). On BSTEP a white key puts a bass note at STEP, an interval above the
 * bass's root; the same key again takes it off; NOTE moves it, LENGTH and FEEL set it; it plays so with BASS MODE on
 * STEPS, following the chord's root; FEEL's SLIDE glides in, without it the note starts on its pitch; ACCENT is louder;
 * REC on a BASS page records the bass; MODE turned to STEPS with nothing placed starts from the made line; 32 notes at
 * most; a preset keeps them (v6), an older one loads with none. */
#include <stdio.h>
#include <math.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static void frames(int n) { while (n--) { fm1_ms += 16; app_frame(fm1_ms); } }
static void key_down(uint32_t k) { fm1_in.notes |= 1u << k; fm1_in.notes_pressed |= 1u << k; frames(1); }
static void key_up(uint32_t k) { fm1_in.notes &= ~(1u << k); frames(1); }
static void key(uint32_t k) { key_down(k); key_up(k); frames(2); }
static void press(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; frames(1); fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; frames(3); }
static void turn(uint32_t kn, int by) { fm1_in.enc_steps[kn + 1u] += by; frames(2); }   /* KNOB kn (1-4) */
static uint32_t key_of(int note) { return (uint32_t)(note - 41); }   /* (key 0 is F1, MIDI 41) */
static float note_of(float hz) { return 69.0f + 12.0f * log2f(hz / 440.0f); }
/* a bar or two played: each 16th's bass note as it starts (0: none), and the note's start pitch and gate */
static int heard[64]; static float start_hz[64], start_to[64], start_gate[64];
static void play(uint32_t sixteenths)
{
    static int32_t o[2 * BLOCK];
    uint32_t got = 0, last = 0xFFFFu; float was = 0.0f;
    for (int i = 0; i < 64; i++) heard[i] = 0;
    sw_groove = 1; sw_restart = 1;
    for (int b = 0; b < 44100 * 12 / BLOCK && got < sixteenths; b++) {
        app_audio_block(o, BLOCK, 0);
        if (b % 23 == 0) { fm1_ms += 17; app_frame(fm1_ms); }
        uint32_t at = (sw_bars * 16u + sw_step) % 64u;
        if (at != last) { last = at; got++; }
        if (E.bass.gate > was + 0.01f || (E.bass.gate > 0.0f && heard[at] == 0 && fabsf(note_of(E.bass.hz_to) - (float)heard[(at + 63u) % 64u]) > 0.5f && heard[(at + 63u) % 64u])) {
            heard[at] = (int)lroundf(note_of(E.bass.hz_to)); start_hz[at] = E.bass.hz; start_to[at] = E.bass.hz_to; start_gate[at] = E.bass.gate;
        }
        was = E.bass.gate;
    }
    sw_groove = 0; frames(4);
}
int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; frames(2); sw_master = 1024;
    knob[K_PATTERN] = PAT_SKANK; knob[K_BS_LEVEL] = 12; knob[K_BS_PHRASE] = 0; knob[K_SWING] = 0; frames(2);   /* one bar */
    CHECK(knob[K_BS_MODE] == BM_GEN && !bt_count(), "power-on: the made line, nothing placed");
    press(5u); CHECK(sw_page == PG_BASS, "LFO: BASS first (the bass's own button)");
    for (int i = 0; i < 8 && sw_page != PG_BSTEPS; i++) press(5u);
    CHECK(sw_page == PG_BSTEPS, "LFO: BSTEP, its last page");
    int home = bs_note_of(0);
    {   /* placing: C (the root) at 1, G at 5, G again at 5: off */
        knob[K_BT_STEP] = 0; frames(2); key(key_of(48));
        CHECK(bt_note[0] == BT_ROOT && knob[K_BS_MODE] == BM_STEPS && bt_count() == 1u, "a key: its note at STEP, as the root; MODE to STEPS, nothing copied (%u)", bt_count());
        knob[K_BT_STEP] = 4; frames(2); key(key_of(55));
        CHECK(bt_note[4] == BT_ROOT + 7, "G: a fifth above the root (%u)", bt_note[4]);
        CHECK(knob[K_BT_NOTE] == BT_ROOT + 7, "NOTE shows the place");
        key(key_of(55));
        CHECK(!bt_note[4] && bt_count() == 1u, "the same key again: off");
        key(key_of(43));                                /* (G1: left of the root's key, C2) */
        CHECK(bt_note[4] == BT_ROOT - 5, "where it is on the keys: G1, left of the root, a fourth below (%u)", bt_note[4]);
        key(key_of(55));
        CHECK(bt_note[4] == BT_ROOT + 7, "G2 on G1's place: replaced, a fifth up (not taken off)");
        key(key_of(67));
        CHECK(bt_note[4] == BT_ROOT + 19, "G3: an octave and a fifth up (%u)", bt_note[4]);
        key(key_of(41));
        CHECK(bt_note[4] == BT_ROOT - 7, "F1, the lowest key: a fifth below (%u)", bt_note[4]);
        key(key_of(55));
        knob[K_BT_STEP] = 0; frames(3);
        CHECK(knob[K_BT_NOTE] == BT_ROOT, "STEP back: NOTE shows that place");
        turn(2, 12); frames(2);                         /* NOTE: an octave up */
        CHECK(bt_note[0] == BT_ROOT + 12, "NOTE moves it, chromatically (%u)", bt_note[0]);
        turn(3, 3); frames(2);                          /* LENGTH: 4 16ths */
        CHECK(bt_len[0] == knob[K_BT_LEN] + 1u, "LENGTH writes the place (%u)", bt_len[0]);
        turn(1, 8); frames(2); turn(2, 5); frames(2);   /* STEP: place 9, NOTE up from none */
        CHECK(bt_note[8] == 5u && knob[K_BT_STEP] == 8u, "NOTE turned at an empty place: a note there (%u)", bt_note[8]);
        turn(2, -30); frames(2);
        CHECK(!bt_note[knob[K_BT_STEP]], "NOTE fully left: none");
    }
    {   /* playing: the places' notes, from the bass's root, and following it */
        for (int i = 0; i < BS_MAX; i++) bt_note[i] = 0;
        bt_note[0] = BT_ROOT; bt_len[0] = 2; bt_feel[0] = BF_ACCENT;
        bt_note[6] = BT_ROOT + 3; bt_len[6] = 1; bt_feel[6] = 0;
        bt_note[10] = BT_ROOT + 7; bt_len[10] = 1; bt_feel[10] = BF_SLIDE;
        bt_note[9] = BT_ROOT + 5; bt_len[9] = 1; bt_feel[9] = 0;
        knob[K_BS_MODE] = BM_STEPS; bt_mode_seen = BM_STEPS; sw_page = PG_GROOVE; frames(3);
        home = bs_note_of(0);
        play(32);
        CHECK(heard[16] == home && heard[22] == home + 3 && heard[26] == home + 7, "PLAY: the notes, at their places (%d %d %d, home %d)", heard[16], heard[22], heard[26], home);
        CHECK(!heard[17] && !heard[19] && !heard[30], "nothing between");
        CHECK(start_gate[16] > start_gate[22] + 0.05f, "ACCENT: louder (%.2f, %.2f)", start_gate[16], start_gate[22]);
        CHECK(fabsf(start_hz[22] - start_to[22]) < 0.01f, "no SLIDE: on its pitch at once");
        CHECK(fabsf(start_hz[26] - start_to[26]) > 0.5f, "SLIDE: glides in from the note before (%.1f -> %.1f Hz)", start_hz[26], start_to[26]);
        sw_root = 50u; frames(2);                       /* a D chord */
        int home2 = bs_note_of(0);
        play(32);
        CHECK(home2 != home && heard[16] == home2 && heard[22] == home2 + 3, "a new root: the line moves with it (%d, %d)", heard[16], home2);
        sw_root = 48u; frames(2);
    }
    {   /* REC on a BASS page: the bass, at the nearest place */
        for (int i = 0; i < BS_MAX; i++) bt_note[i] = 0;
        knob[K_LP_QUANT] = 0; sw_page = PG_BASS; frames(2);
        press(SW_BTN_TAP);
        CHECK(bt_arm && sw_groove && !lp_arm, "REC on a BASS page: the bass armed, PLAY on");
        CHECK(knob[K_PATTERN] == PAT_SKANK && sw_page == PG_BASS, "the pattern and the page stay");
        static int32_t o[2 * BLOCK]; int done = 0;
        for (int b = 0; b < 44100 * 6 / BLOCK && !done; b++) {
            app_audio_block(o, BLOCK, 0);
            if (b % 23 == 0) { fm1_ms += 17; app_frame(fm1_ms); }
            if (sw_bars == 1u && sw_step == 8u && sw_q8 < sw_f16 / 4u) {   /* (on bar 2's 9th 16th) */
                key_down(key_of(53));
                for (int c = 0; c < 2 * 44100 / 8 / BLOCK; c++) { app_audio_block(o, BLOCK, 0); if (c % 23 == 0) { fm1_ms += 17; app_frame(fm1_ms); } }
                key_up(key_of(53)); done = 1;
            }
        }
        CHECK(bt_note[8] == BT_ROOT + 5, "the key: F, cut in at its 16th (%u)", bt_note[8]);
        CHECK(bt_len[8] >= 1u && bt_len[8] <= 3u, "as long as it was held (%u)", bt_len[8]);
        press(SW_BTN_TAP);
        CHECK(!bt_arm, "REC again: off");
        sw_groove = 0; frames(4);
    }
    {   /* REC on BSTEP with PLAY on: the record turns, the bar playing's notes on it; REC off: it stops at STEP again */
        for (int i = 0; i < BS_MAX; i++) bt_note[i] = 0;
        knob[K_BS_PHRASE] = 1; frames(2);               /* (two bars: the arcs must be the bar playing's) */
        bt_note[2] = BT_ROOT + 3; bt_len[2] = 1;        /* bar 1: the 3rd 16th */
        bt_note[16 + 9] = BT_ROOT + 7; bt_len[16 + 9] = 1;   /* bar 2: the 10th */
        sw_page = PG_BSTEPS; knob[K_BT_STEP] = 0; frames(3);
        CHECK(REC.view >= 0, "BSTEP, stopped: the record stops at STEP");
        press(SW_BTN_TAP);
        CHECK(bt_arm && sw_groove, "REC on BSTEP: armed, PLAY on");
        static int32_t o[2 * BLOCK];
        uint32_t seen1 = 0, seen2 = 0, turned = 1, pos0 = 0xFFFFFFFFu, moved = 0;
        for (int b = 0; b < 44100 * 6 / BLOCK; b++) {
            app_audio_block(o, BLOCK, 0);
            if (b % 23 == 0) {
                fm1_ms += 17; app_frame(fm1_ms);
                turned &= REC.view < 0;
                if (pos0 == 0xFFFFFFFFu) pos0 = REC.pos; else moved |= REC.pos != pos0;
                uint32_t bar = sw_bars % 2u;
                if (bar == 0u && sw_step > 3u) seen1 |= REC.blen[2] && !REC.blen[9];
                if (bar == 1u && sw_step > 3u) seen2 |= REC.blen[9] && !REC.blen[2];
            }
        }
        CHECK(turned && moved, "recording: the record turns (not stopped at STEP)");
        CHECK(seen1 && seen2, "its arcs: the bar playing's notes, each bar in turn");
        press(SW_BTN_TAP); frames(3);
        CHECK(!bt_arm && REC.view < 0, "REC off, PLAY still on: it goes on turning (Theo)");
        knob[K_BT_STEP] = 9; frames(3);
        CHECK(REC.view >= 0 && REC.blen[2] && !REC.blen[9], "STEP turned while playing: stopped at STEP, its bar's notes");
        for (int b = 0; b < 44100 * 3 / BLOCK; b++) { app_audio_block(o, BLOCK, 0); if (b % 23 == 0) { fm1_ms += 17; app_frame(fm1_ms); } }
        CHECK(REC.view < 0, "2 s after the edit: turning with the bass again");
        key(key_of(48)); frames(2);
        CHECK(REC.view >= 0, "a key while playing: stopped at STEP (where it went)");
        sw_groove = 0; frames(3);
        CHECK(REC.view >= 0, "PLAY off: stopped at STEP");
        knob[K_BS_PHRASE] = 0; frames(4);
    }
    {   /* MODE turned to STEPS with nothing placed: the made line, to start from */
        /* (Theo 2026-12-20: its first bar alone, and PHRASE to 1 BAR: build one bar, then turn PHRASE up to copy it on) */
        uint8_t hit0[16];
        for (int i = 0; i < BS_MAX; i++) bt_note[i] = 0;
        knob[K_BS_MODE] = BM_GEN; knob[K_BS_PHRASE] = 1; frames(2); bs_made = 0xFFFFFFFFu; frames(2);
        if (bs_want() != bs_made) { bs_made = bs_want(); bs_make(); }
        for (int i = 0; i < 16; i++) hit0[i] = bs_hit[i];
        knob[K_BS_MODE] = BM_STEPS; frames(2);
        uint32_t n = bt_count(), same = 1, past = 0;
        for (uint32_t i = 0; i < 16u; i++) if (!!hit0[i] != !!bt_note[i]) same = 0;
        for (uint32_t i = 16u; i < BS_MAX; i++) if (bt_note[i]) past++;
        CHECK(n > 0u && same && bt_note[0] == BT_ROOT, "STEPS: the made line's first bar copied in (%u notes)", n);
        CHECK(!past && knob[K_BS_PHRASE] == 0u, "and nothing past it: PHRASE 1 BAR (%u past, PHRASE %u)", past, knob[K_BS_PHRASE]);
        {   char v[16]; sw_val_text(K_BS_PHRASE, v); CHECK(!strcmp(v, "1 BAR"), "PHRASE shows 1 BAR"); }
        knob[K_BS_MODE] = BM_GEN; frames(2); knob[K_BS_PHRASE] = 1; knob[K_BS_MODE] = BM_STEPS; frames(2);
        CHECK(knob[K_BS_PHRASE] == 1u && bt_count() == n, "notes already placed: back to STEPS leaves PHRASE as it is");
        knob[K_BS_PHRASE] = 0; frames(2);
        CHECK(!strcmp(K_NAME[K_BT_STEP], "BASS PLACE") && !strcmp(K_NAME[K_ST_STEP], "PLACE") && !strcmp(PR_KEY_NAME[K_BT_STEP], "BASS STEP") && !strcmp(PR_KEY_NAME[K_ST_STEP], "STEP"),
              "STEPS' KNOB 1: PLACE, BSTEP's: BASS PLACE (no STEPS STEP at the foot); the frozen key names kept");
    }
    {   /* PHRASE turned up on BASS, in STEPS: the new bars start as copies; a bar with notes kept; not from a preset */
        for (int i = 0; i < BS_MAX; i++) bt_note[i] = 0;
        knob[K_BS_MODE] = BM_STEPS; bt_mode_seen = BM_STEPS; sw_page = PG_BASS; knob[K_BS_PHRASE] = 0; frames(2);
        bt_note[0] = BT_ROOT; bt_len[0] = 2; bt_feel[0] = BF_ACCENT; bt_note[6] = BT_ROOT + 7; bt_len[6] = 1; bt_feel[6] = BF_SLIDE;
        knob[K_BS_PHRASE] = 1; frames(2);
        CHECK(bt_note[16] == BT_ROOT && bt_len[16] == 2 && bt_feel[16] == BF_ACCENT && bt_note[22] == BT_ROOT + 7 && bt_feel[22] == BF_SLIDE && bt_count() == 4u, "1 to 2 bars: bar 1 copied into bar 2");
        bt_note[16 + 10] = BT_ROOT + 3; bt_len[16 + 10] = 1;   /* (bar 2 changed) */
        knob[K_BS_PHRASE] = 2; frames(2);
        CHECK(bt_note[32] == BT_ROOT && bt_note[48] == BT_ROOT && bt_note[48 + 10] == BT_ROOT + 3 && bt_note[32 + 6] == BT_ROOT + 7 && bt_count() == 10u, "2 to 4 bars: bars 1 and 2 into 3 and 4 (%u notes)", bt_count());
        knob[K_BS_PHRASE] = 0; frames(2); bt_note[0] = BT_ROOT + 5; knob[K_BS_PHRASE] = 2; frames(2);
        CHECK(bt_note[16] == BT_ROOT && bt_note[48 + 10] == BT_ROOT + 3, "shorter, then longer again: the bars kept are as they were");
        for (int i = 0; i < BS_MAX; i++) bt_note[i] = 0;
        knob[K_BS_PHRASE] = 0; frames(2); bt_note[0] = BT_ROOT; sw_page = PG_PRESETS; knob[K_BS_PHRASE] = 1; frames(2);
        CHECK(!bt_note[16], "PHRASE changed away from BASS (a preset loading): nothing copied");
        knob[K_BS_PHRASE] = 0; frames(2); knob[K_BS_MODE] = BM_GEN; bt_mode_seen = BM_GEN; sw_page = PG_BASS; knob[K_BS_PHRASE] = 1; frames(2);
        CHECK(!bt_note[16], "in GEN: nothing copied");
        knob[K_BS_PHRASE] = 0; knob[K_BS_MODE] = BM_STEPS; bt_mode_seen = BM_STEPS; frames(2);
    }
    {   /* 32 at most */
        for (int i = 0; i < BS_MAX; i++) bt_note[i] = 0;
        knob[K_BS_PHRASE] = 2; frames(2);               /* four bars */
        sw_page = PG_BSTEPS; frames(2);
        for (int i = 0; i < 40; i++) { knob[K_BT_STEP] = (uint8_t)i; frames(2); key(key_of(48)); }
        CHECK(bt_count() == BT_NOTES, "32 notes at most (%u)", bt_count());
    }
    {   /* a preset keeps them (v6); a v5 slot loads with none */
        static uint8_t s6[PR_SLOT_LEN], s5[PR_SLOT_LEN], keep[3][BS_MAX];
        uint16_t kk[K_FD_SLOT]; pr_keys(kk);
        for (int i = 0; i < BS_MAX; i++) bt_note[i] = 0;
        for (int i = 0; i < 64; i += 2) { bt_note[i] = (uint8_t)(1 + (i * 7) % 37); bt_len[i] = (uint8_t)(1 + i % 16); bt_feel[i] = (uint8_t)(i % 4); }
        for (int i = 0; i < BS_MAX; i++) { keep[0][i] = bt_note[i]; keep[1][i] = bt_note[i] ? bt_len[i] : 0; keep[2][i] = bt_note[i] ? bt_feel[i] : 0; }
        pr_pack(s6);
        CHECK(s6[0] == PS6_TAG, "a save writes v6");
        for (int i = 0; i < BS_MAX; i++) bt_note[i] = 0;
        pr_unpack(s6, kk); frames(2);
        int same = 1;
        for (int i = 0; i < BS_MAX; i++) if (bt_note[i] != keep[0][i] || (bt_note[i] && (bt_len[i] != keep[1][i] || bt_feel[i] != keep[2][i]))) same = 0;
        CHECK(same && bt_count() == 32u, "loaded: the steps come back (%u)", bt_count());
        pr_pack5(s5); pr_unpack(s5, kk); frames(2);
        CHECK(!bt_count(), "a v5 slot: no steps");
    }
    {   /* BASS MODE on to CLEAR: asks, then empties your steps (UNDO brings them back); the made line's knobs GEN ONLY */
        char v[16];
        for (int i = 0; i < BS_MAX; i++) bt_note[i] = 0;
        knob[K_BS_MODE] = BM_STEPS; frames(2);
        bt_note[0] = BT_ROOT; bt_note[5] = BT_ROOT + 3; bt_len[5] = 2;
        sw_val_text(K_BS_MOVE, v); CHECK(!strcmp(v, "GEN ONLY"), "STEPS: WANDER shows GEN ONLY");
        knob[K_BS_MODE] = 2; frames(2);
        sw_val_text(K_BS_MODE, v);
        CHECK(knob[K_BS_MODE] == BM_STEPS && bt_count() == 2u && !strcmp(v, "CLEAR?"), "turned on to CLEAR: CLEAR?, nothing gone, back on STEPS");
        knob[K_BS_MODE] = 2; frames(2);
        sw_val_text(K_BS_MODE, v);
        CHECK(knob[K_BS_MODE] == BM_STEPS && bt_count() == 0u && !strcmp(v, "CLEARED"), "again within 1.5 s: emptied, still STEPS");
        CHECK(bt_mode_seen == BM_STEPS && bt_count() == 0u, "and nothing copied in (it stayed STEPS)");
        un_swap(); CHECK(bt_count() == 2u && bt_note[5] == BT_ROOT + 3 && bt_len[5] == 2, "UNDO: the steps back");
        un_swap(); CHECK(bt_count() == 0u, "REDO: empty again");
        knob[K_BS_MODE] = 2; frames(2); fm1_ms += 2000; frames(2); knob[K_BS_MODE] = 2; frames(2);
        CHECK(knob[K_BS_MODE] == BM_STEPS && bt_ask_ms && fm1_ms - bt_cleared_ms >= 1500u, "slower than 1.5 s: it asks again, no clear");
        knob[K_BS_MODE] = BM_GEN; frames(2); knob[K_BS_MODE] = BM_STEPS; frames(2);
        CHECK(bt_count() > 0u, "empty, GEN then STEPS: the line made then, copied in");
        knob[K_BS_MODE] = BM_GEN; frames(2); sw_val_text(K_BS_MOVE, v); CHECK(strcmp(v, "GEN ONLY") != 0, "GEN: WANDER its own value");
        knob[K_BS_MODE] = BM_STEPS; frames(2);
    }
    {   /* STEP goes round the record: past the last place to 1:1, before 1:1 to the last (one bar, then two) */
        sw_groove = 0; frames(2);
        knob[K_BS_PHRASE] = 0; sw_page = PG_BSTEPS; knob[K_BT_STEP] = 14; frames(2);
        turn(1, 1); CHECK(knob[K_BT_STEP] == 15u, "BSTEP, one bar: to 1:16");
        turn(1, 1); CHECK(knob[K_BT_STEP] == 0u, "BSTEP, one bar: past 1:16 to 1:1, not 2:1");
        turn(1, -1); CHECK(knob[K_BT_STEP] == 15u, "BSTEP, one bar: back from 1:1 to 1:16");
        knob[K_BS_PHRASE] = 1; knob[K_BT_STEP] = 15; frames(2);
        turn(1, 1); CHECK(knob[K_BT_STEP] == 16u, "BSTEP, two bars: on to 2:1");
        knob[K_BT_STEP] = 31; frames(2); turn(1, 1); CHECK(knob[K_BT_STEP] == 0u, "BSTEP, two bars: past 2:16 to 1:1");
        knob[K_LP_BARS] = 0; sw_page = PG_STEPS; knob[K_ST_STEP] = 15; frames(2);
        turn(1, 1); CHECK(knob[K_ST_STEP] == 0u, "STEPS, one bar: past 1:16 to 1:1");
        turn(1, -1); CHECK(knob[K_ST_STEP] == 15u, "STEPS, one bar: back from 1:1 to 1:16");
        turn(1, 33); CHECK(knob[K_ST_STEP] == 0u, "STEPS: a fast turn wraps too");
        /* STEPS with PLAY: the record turns with the loop; an edit stops it at STEP for 2 s, then it turns on */
        frames(2); CHECK(REC.view >= 0, "STEPS stopped: the record at STEP");
        sw_groove = 1; sw_restart = 1; frames(160);
        CHECK(REC.view < 0, "STEPS playing: the record turns");
        turn(1, 1); CHECK(REC.view >= 0, "STEPS playing, STEP turned: it stops at STEP");
        frames(60); CHECK(REC.view >= 0, "... for a while");
        frames(100); CHECK(REC.view < 0, "... then turns on");
        sw_groove = 0; frames(2); CHECK(REC.view >= 0, "STEPS stopped again: at STEP");
        knob[K_BS_PHRASE] = 0; sw_page = PG_BASS; frames(2);
    }
    printf("bsteps_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
