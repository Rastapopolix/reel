/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: UNDO, hold SAVE and press OCT- (app_host.py; make test). After INIT: the sound back, every setting as it
 * was, the loop as it is now; again: REDO, INIT's sound again. After the loop's CLEAR: the loop back, the sound as it is.
 * Nothing to undo: NO UNDO, nothing changes. OCT- alone still moves the octave; with SAVE it doesn't. */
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

static void frame(void) { fm1_ms += 17; app_frame(fm1_ms); { static int32_t o[2 * BLOCK]; for (int i = 0; i < 23; i++) app_audio_block(o, BLOCK, 0); } }
static void frames(int n) { while (n--) frame(); }
static void press(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; frame(); }
static void let(uint32_t b) { fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; frame(); }
static void undo(void) { press(SW_BTN_SAVE); press(SW_BTN_OCTDN); let(SW_BTN_OCTDN); let(SW_BTN_SAVE); }
static uint32_t black(uint32_t n) { uint32_t k, p = 0; for (k = 0; k < 27u; k++) if (sw_key_black(k) && p++ == n) return 1u << k; return 0; }
static void init(void)                                  /* SAVE + PURGE */
{
    press(SW_BTN_SAVE);
    fm1_in.notes |= black(MV_PURGE); fm1_in.notes_pressed |= black(MV_PURGE); frame(); fm1_in.notes &= ~black(MV_PURGE); frame();
    let(SW_BTN_SAVE);
}
static void clear(void) { knob[K_LP_CLEAR] = 1; frame(); knob[K_LP_CLEAR] = 1; frame(); }
typedef struct { uint8_t k[K_COUNT], vk[ENG_TYPES][4], ed[ENG_TYPES], ln[4]; int8_t dep[MC_SLOTS][4]; } Snd;
static Snd snd(void)                                    /* the sound's settings (the pages a preset keeps, and the arrays) */
{
    Snd s; memset(&s, 0, sizeof s);
    for (uint32_t i = 0; i < K_COUNT; i++) if (K_ID[i] && i != K_ST_STEP) s.k[i] = knob[i];
    memcpy(s.vk, vknob, sizeof vknob); memcpy(s.ed, edrive, sizeof edrive); memcpy(s.ln, ln_div, sizeof s.ln); memcpy(s.dep, mc_depth, sizeof mc_depth);
    return s;
}
static uint32_t loop_hits(void) { uint32_t i, n = 0; for (i = 0; i < LP_MAX; i++) n += lp_root[i] != 0; return n; }
static int corner(const char *t) { return !strcmp(REC.corner[3], t); }

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
    frames(2);
    Snd power = snd();

    /* nothing to undo yet */
    undo(); ok(corner("NO UNDO") && sw_oct == 0, "nothing to undo: NO UNDO, the octave left");
    { Snd a = snd(); ok(!memcmp(&a, &power, sizeof a), "and the sound left"); }

    /* a sound of one's own, and a loop */
    knob[K_FEEDBACK] = 44; knob[K_ENGINE] = ENG_FM; knob[K_ROUTE] = DM_CASCADE; knob[K_DR_BANK] = 2; knob[K_BS_LEVEL] = 9;
    vknob[ENG_FM][1] = 23; edrive[ENG_FM] = 17; mc_depth[2][1] = -77; ln_div[2] = 5; knob[K_TEMPO] = 90;
    for (uint32_t i = 0; i < 8u; i++) { lp_root[4u * i] = (uint8_t)(48u + i); lp_len[4u * i] = 2u; lp_vel[4u * i] = 100u; }
    frames(3);
    Snd mine = snd();
    ok(memcmp(&mine, &power, sizeof mine), "a sound of one's own");

    /* INIT, then UNDO: every setting back */
    init(); frames(2);
    { Snd a = snd(); ok(!memcmp(&a, &power, sizeof a) && loop_hits() == 8u, "INIT: the power-on sound, the loop kept"); }
    lp_root[1] = 60; lp_len[1] = 1; lp_vel[1] = 90;     /* (a hit added after INIT) */
    undo(); frames(1);
    { Snd a = snd(); ok(!memcmp(&a, &mine, sizeof a), "UNDO: every setting as before INIT"); }
    ok(corner("UNDO"), "the corner: UNDO");
    ok(loop_hits() == 9u && lp_root[1] == 60, "the loop as it is now (INIT never touched it)");
    ok(sw_oct == 0, "SAVE + OCT-: no octave down");
    frames(100); undo(); frames(1);
    { Snd a = snd(); ok(!memcmp(&a, &power, sizeof a), "again: REDO, INIT's sound"); }
    ok(corner("REDO") && loop_hits() == 9u, "the corner: REDO; the loop still kept");
    frames(100); undo(); frames(1);
    { Snd a = snd(); ok(!memcmp(&a, &mine, sizeof a), "and again: UNDO"); }

    /* CLEAR, then UNDO: the loop back, the sound as it is now */
    clear(); ok(loop_hits() == 0u, "CLEAR: the loop empty");
    knob[K_CUTOFF] = 7; frames(2);
    undo(); frames(1);
    ok(loop_hits() == 9u && lp_root[1] == 60 && lp_root[4] == 49, "UNDO: the loop back");
    ok(knob[K_CUTOFF] == 7 && knob[K_FEEDBACK] == 44, "the sound as it is now");
    frames(100); undo(); ok(loop_hits() == 0u, "REDO: cleared again");
    frames(100); undo(); ok(loop_hits() == 9u, "UNDO again");

    /* one step: an INIT after a CLEAR undoes the INIT */
    clear(); init(); frames(2);
    undo(); frames(1);
    ok(knob[K_CUTOFF] == 7 && loop_hits() == 0u, "the last one (INIT) undone; the CLEAR before it stays");

    /* OCT- alone: the octave, as ever */
    press(SW_BTN_OCTDN); let(SW_BTN_OCTDN); ok(sw_oct == -1, "OCT- alone: an octave down");

    printf("undo_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
