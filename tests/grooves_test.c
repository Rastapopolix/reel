/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: GROOVE's patterns (app_host.py; make test). HAND at power-on and after INIT: PLAY makes no stabs of its own,
 * the keys and MIDI notes play them, held as long as they're held, the loop untouched, the drums and bass playing. The
 * dub techno ones: DOTTED every three 16ths, PUSH the 16th before each beat, ONE the bar's one held GATE x 4. The older
 * patterns keep their numbers (a preset's LOOP still LOOP). */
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

static uint32_t stabs, steps_hit, dr_n;                 /* stabs heard, the 16ths they came on (bits), drum hits */
static int last_id = -1;
static float dr_amp[4];
static void block(void)
{
    static int32_t o[2 * BLOCK];
    app_audio_block(o, BLOCK, 0);
    if (E.chord.chord_id != last_id) { if (last_id >= 0) { stabs++; steps_hit |= 1u << sw_step; } last_id = E.chord.chord_id; }
    for (int k = 0; k < 4; k++) { if (E.drums.v[k].on && E.drums.v[k].amp > dr_amp[k] + 0.01f) dr_n++; dr_amp[k] = E.drums.v[k].on ? E.drums.v[k].amp : 0.0f; }
}
static uint32_t blocks;
static void frame(void) { fm1_ms += 17; app_frame(fm1_ms); }
static void run(float sec) { int b = (int)(sec * 44100 / BLOCK); for (int i = 0; i < b; i++) { if (blocks++ % 23u == 0u) frame(); block(); } }
static void to_step(uint32_t st) { int guard = 400000; while (sw_step != st && guard--) { if (blocks++ % 23u == 0u) frame(); block(); } }
static uint32_t white(uint32_t n) { uint32_t k, w = 0; for (k = 0; k < 27u; k++) if (!sw_key_black(k) && w++ == n) return 1u << k; return 0; }
static void down(uint32_t n) { fm1_in.notes |= white(n); fm1_in.notes_pressed |= white(n); frame(); run(0.02f); }
static void up(uint32_t n) { fm1_in.notes &= ~white(n); frame(); run(0.02f); }
static int sounding(void) { for (int i = 0; i < (int)(sizeof E.chord.v / sizeof E.chord.v[0]); i++) if (E.chord.v[i].on && E.chord.v[i].chord == E.chord.chord_id && E.chord.v[i].amp.stage && E.chord.v[i].amp.stage < 3) return 1; return 0; }
static void midi(uint32_t st, uint32_t d1, uint32_t d2) { midi_enqueue((st >> 4) | st << 8 | d1 << 16 | d2 << 24, 1); }
static uint32_t bar(uint32_t pat)                       /* the 16ths a pattern stabs on, over two bars */
{
    knob[K_PATTERN] = (uint8_t)pat; knob[K_SWING] = 0; run(0.1f);
    to_step(15); stabs = 0; steps_hit = 0;               /* (from the 16th before the bar: two whole bars) */
    run(2.0f * 16.0f * (float)sw_f16 / (256.0f * 44100.0f) - 0.01f);
    return steps_hit;
}

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
    run(0.1f);

    /* HAND: the power-on pattern, and INIT's */
    ok(knob[K_PATTERN] == PAT_HAND, "power-on: HAND");
    knob[K_PATTERN] = PAT_SKANK; sw_init(); ok(knob[K_PATTERN] == PAT_HAND, "INIT: HAND");
    knob[K_DR_BANK] = 3; knob[K_DR_DENS] = 14; run(0.1f);
    sw_groove = 1; sw_restart = 1; run(0.5f); stabs = 0; dr_n = 0; run(4);
    ok(stabs == 0, "HAND: PLAY makes no stabs of its own");
    ok(dr_n > 10, "the drums play");
    /* a key: stabs now, held while held, let go on release; nothing recorded */
    uint32_t hits = lp_count();
    to_step(5); stabs = 0; down(4);
    ok(stabs == 1 && sounding(), "HAND: a key stabs at once");
    run(1.0f); ok(sounding() && stabs == 1, "held: it sounds on, nothing else stabs");
    up(4); run(0.05f);
    ok(!sounding(), "let go: released");
    ok(lp_count() == hits, "the loop untouched");
    stabs = 0; for (int i = 0; i < 6; i++) { down(i); up(i); run(0.15f); }
    ok(stabs == 6, "every key a stab");
    /* NOTES mode: the hand stabs too */
    knob[K_KMODE] = 1; run(0.05f); stabs = 0; down(2); down(4); run(0.05f);
    ok(stabs >= 1 && sounding() && E.chord.p.own, "NOTES: the hand plays");
    up(2); up(4); run(0.05f); ok(!sounding(), "NOTES: let go, released");
    knob[K_KMODE] = 0; run(0.05f);
    /* MIDI notes in */
    stabs = 0; midi(0x90, 60, 100); midi(0x90, 63, 100); midi(0x90, 67, 100); run(0.1f);
    ok(stabs == 1 && sounding(), "HAND: a MIDI chord stabs");
    midi(0x80, 60, 0); midi(0x80, 63, 0); midi(0x80, 67, 0); run(0.1f);
    ok(!sounding(), "and lets go with its notes");
    /* SKANK as ever: its keys set the root, the groove stabs */
    knob[K_PATTERN] = PAT_SKANK; run(0.1f); to_step(1); stabs = 0; down(8); up(8); run(0.002f);
    ok(stabs == 0 && sw_root == 41u + 14u, "SKANK: a key sets the root, no stab of its own");

    /* the five: your own two, then three to start from */
    ok(PATTERNS == 5u && !strcmp(PAT_NAME[0], "HAND") && !strcmp(PAT_NAME[1], "LOOP") && !strcmp(PAT_NAME[2], "SKANK") &&
       !strcmp(PAT_NAME[3], "SPARSE") && !strcmp(PAT_NAME[4], "ONE"), "HAND LOOP SKANK SPARSE ONE");
    ok(bar(PAT_SKANK) == ((1u << 2) | (1u << 6) | (1u << 10) | (1u << 14)), "SKANK: the offbeat eighths");
    ok(bar(PAT_SPARSE) == (1u << 14) && stabs == 2, "SPARSE: the and of 4");
    ok(bar(PAT_ONE) == 1u && stabs == 2, "ONE: the bar's one");
    ok(bar(PAT_HAND) == 0u && stabs == 0, "HAND: none of its own");
    /* a preset from before: the eleven, each as the nearest kept */
    {
        static const uint8_t want[11] = {PAT_SKANK, PAT_SKANK, PAT_SKANK, PAT_SKANK, PAT_SPARSE, PAT_SPARSE, PAT_LOOP, PAT_HAND, PAT_SKANK, PAT_SKANK, PAT_ONE};
        int same = 1;
        for (int i = 0; i < 11; i++) same &= PAT_OLD[i] == want[i];
        ok(same, "the eleven before: SKANK's kin to SKANK, HALF to SPARSE, LOOP HAND ONE as they were");
        ok(pr_knob_id(66u) == K_PATTERN && pr_knob_id(117u) == K_PATTERN, "PATTERN's old ID and new: both PATTERN");
    }
    /* ONE: GATE x 4, the chord held up to a bar */
    knob[K_PATTERN] = PAT_ONE; knob[K_GATE] = 3; run(0.1f);
    { char v[16]; sw_val_text(K_GATE, v); ok(!strcmp(v, "1 BAR"), "ONE: GATE reads 1 BAR"); }
    to_step(1); run(0.001f); ok(sounding(), "ONE, GATE 1 BAR: held on");
    to_step(13); ok(sounding(), "still at the bar's last beat");
    knob[K_GATE] = 0; run(0.1f); to_step(1); to_step(6); ok(!sounding(), "GATE 1/4: let go after a beat");
    { char v[16]; knob[K_PATTERN] = PAT_SKANK; frame(); sw_val_text(K_GATE, v); ok(!strcmp(v, "1/16"), "other patterns: GATE as before"); }
    ok(K_MAX[K_PATTERN] == PATTERNS - 1u && !strcmp(PAT_NAME[PAT_LOOP], "LOOP") && !strcmp(PAT_NAME[PAT_HAND], "HAND"), "names and numbers");

    printf("grooves_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
