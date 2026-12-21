/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: KEYS MODE (app_host.py; make test). CHORDS: a white key is a chord's root, as before. NOTES: the white keys
 * are the SCALE's notes from KEY's tonic, the keys held together are the voicing, kept for the groove after they're let
 * go, until a new hand; capped at the engine's NOTES most */
#include <stdio.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; } int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }
/* (Reel: Soft Wax's SKANK groove is gone; the same offbeat stabs from a one-bar loop) */
static void skank(void) { for (int i = 0; i < (int)LP_MAX; i++) { lp_root[i] = (uint8_t)(i % 4 == 2 ? 60 : 0); lp_len[i] = 1; lp_vel[i] = 100; } knob[K_PATTERN] = PAT_LOOP; knob[K_LP_BARS] = 0; }
static void frames(uint32_t n) { while (n--) { app_frame(fm1_ms); fm1_ms += 16u; } }
static void down(uint32_t k) { fm1_in.notes |= 1u << k; fm1_in.notes_pressed |= 1u << k; frames(1); }
static void up(uint32_t k) { fm1_in.notes &= ~(1u << k); frames(1); }
static int pop(uint32_t m) { int n = 0; while (m) { n += (int)(m & 1u); m >>= 1; } return n; }
static int sounding(void) { int n = 0; for (unsigned v = 0; v < sizeof E.chord.v / sizeof E.chord.v[0]; v++) n += E.chord.v[v].on && (E.chord.v[v].amp.stage == 1 || E.chord.v[v].amp.stage == 2); return n; }
static void play(float sec) { static int32_t o[2 * BLOCK]; int b = (int)(sec * 44100 / BLOCK); for (int i = 0; i < b; i++) { if (i % 23 == 0) frames(1); app_audio_block(o, BLOCK, 0); } }
int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; frames(2); sw_master = 1024;
    float nt[16];

    /* CHORDS (power-on): a white key, a chord of NOTES on it */
    ok(knob[K_KMODE] == 0, "power-on: CHORDS");
    down(4); play(0.1f);
    ok(E.chord.p.own == 0u, "CHORDS: no own voicing");
    ok(sw_root == 45u, "CHORDS: key 4 (A) is the root");
    ok(sounding() >= 2, "CHORDS: a chord sounds");
    up(4); play(0.5f);

    /* NOTES: keys 0 and 4 (white 0 and 2) held = the scale's 1st and 3rd from KEY's tonic */
    knob[K_KMODE] = 1; frames(2);
    down(0); down(4); play(0.1f);
    ok(E.chord.p.own == 0x5u, "NOTES: white keys 0 and 2 held");
    int n = chord_notes(&E.chord.p, 0, nt);
    int tonic = 41 + (((E.chord.p.key % 12) + 12 - 5) % 12) + E.chord.p.transpose;
    ok(n == 2, "NOTES: two keys, two notes");
    ok((int)nt[0] == tonic, "NOTES: white key 0 is KEY's tonic");
    ok((int)nt[1] - (int)nt[0] == 3 || (int)nt[1] - (int)nt[0] == 4, "NOTES: white key 2 is the scale's third");
    ok(sw_root == (uint32_t)(tonic - E.chord.p.transpose), "NOTES: the root is the lowest note");
    ok(sounding() == 2, "NOTES: the two notes sound");
    up(0); ok(sw_key_down != 0u, "NOTES: one key let go, the hand still holds");
    up(4); play(0.5f);
    ok(E.chord.p.own == 0x5u, "NOTES: let go, the voicing is kept");

    /* a new hand replaces it */
    down(2); play(0.05f);
    ok(E.chord.p.own == 0x2u, "NOTES: a new hand, a new voicing");
    up(2);

    /* the engine's most: FM, six */
    knob[K_ENGINE] = 1; frames(2);
    for (uint32_t k = 0; k < 27u; k++) if (!((0x54Au >> ((k + 5u) % 12u)) & 1u)) down(k);
    ok(pop(E.chord.p.own) == 6, "NOTES: FM holds six at most");
    for (uint32_t k = 0; k < 27u; k++) up(k);

    /* over the groove: the keys set the voicing, the groove stabs it */
    knob[K_ENGINE] = 0; skank(); frames(2);   /* (SKANK: the groove stabs) */
    sw_groove = 1; sw_restart = 1; play(0.5f);
    down(7); down(11); up(7); up(11);
    ok(E.chord.p.own == ((1u << 4) | (1u << 6)), "NOTES over the groove: the voicing changes");
    play(2.0f);
    ok(E.chord.p.own == ((1u << 4) | (1u << 6)), "NOTES over the groove: kept while it plays");
    sw_groove = 0; play(0.5f);

    /* the LOOP records each hand's voicing (three a loop): REC over PATTERN LOOP, two hands, then played back */
    knob[K_PATTERN] = PAT_LOOP; sw_groove = 1; sw_restart = 1; lp_arm = 1; play(0.3f);
    down(0); down(4); up(0); up(4); play(1.0f);                   /* hand A: white 0 + 2 */
    down(7); down(11); up(7); up(11); play(1.0f);                 /* hand B: white 4 + 6 */
    lp_arm = 0;
    {
        int a = 0, b = 0, va = 0, vb = 0;
        for (int i = 0; i < LP_MAX; i++) if (lp_root[i] && lp_vox[i]) {
            uint16_t m = lp_vmask[lp_vox[i] - 1];
            if (m == 0x5u) a++, va = lp_vox[i]; else if (m == ((1u << 4) | (1u << 6))) b++, vb = lp_vox[i];
        }
        ok(a == 1 && b == 1 && va != vb, "LOOP: each hand's place keeps its voicing");
        int sawA = 0, sawB = 0;
        for (int t = 0; t < 400; t++) { play(0.02f); sawA |= E.chord.p.own == 0x5u; sawB |= E.chord.p.own == ((1u << 4) | (1u << 6)); }
        ok(sawA && sawB, "LOOP: played back, the voicings follow the places");
        knob[K_LP_SHIFT] = 14; frames(2);                         /* LOOP SHIFT +2 */
        int shifted = 0;
        for (int t = 0; t < 400; t++) { play(0.02f); shifted |= E.chord.p.own_shift == 2; }
        ok(shifted, "LOOP SHIFT moves a voicing too");
        knob[K_LP_SHIFT] = 12;
    }
    ok(lp_vox_of(0x5u) == lp_vox_of(0x5u), "a voicing already kept: the same number");
    lp_vox_of(0x100u); ok(lp_vox_of(0x200u) != 0, "past three, the least used is replaced");
    sw_groove = 0; skank(); play(0.5f);

    /* back to CHORDS: no own voicing */
    knob[K_KMODE] = 0; frames(2); play(0.05f);
    ok(E.chord.p.own == 0u, "CHORDS again: the chord builder's notes");
    printf("keys_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
