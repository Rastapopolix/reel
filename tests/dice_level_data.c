/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the data DICE's loudness model is fitted to (tools/fit_dice_level.py builds and runs this; not in make
 * test). Rolls the synth N times (argv[1], default 1500); for each, with no trim, plays a stab as dice_test does and
 * prints the model's inputs (dc_features: the firmware's own) and the stab's level in dB. The first line: the
 * power-on sound's level, the target. */
#include <stdio.h>
#include <math.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;   /* (unused here) */
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }

static double pw; static int32_t peak;
static void frame(void)
{
    fm1_ms += 17; app_frame(fm1_ms);
    static int32_t o[2 * BLOCK];
    for (int i = 0; i < 23; i++) { app_audio_block(o, BLOCK, 0); for (int j = 0; j < 2 * BLOCK; j++) { double v = o[j] / 32768.0; pw += v * v; if (abs(o[j]) > peak) peak = abs(o[j]); } }
}
static void frames(int n) { while (n--) frame(); }
static void press(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; frame(); }
static void let(uint32_t b) { fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; frame(); }
static uint32_t black(uint32_t n) { uint32_t k, p = 0; for (k = 0; k < 27u; k++) if (sw_key_black(k) && p++ == n) return 1u << k; return 0; }
static void key(uint32_t m) { fm1_in.notes |= m; fm1_in.notes_pressed |= m; frame(); fm1_in.notes &= ~m; frame(); }
static uint32_t white(uint32_t n) { uint32_t k, p = 0; for (k = 0; k < 27u; k++) if (!sw_key_black(k) && p++ == n) return 1u << k; return 0; }
static double stab_db(void)                             /* a chord on a white key, the echoes purged first: its level */
{
    ev_put(EV_PURGE, 0); frames(60); pw = 0; peak = 0;
    fm1_in.notes |= white(5); fm1_in.notes_pressed |= white(5); frames(20); fm1_in.notes &= ~white(5); frames(20);
    return 10 * log10(pw / (40 * 23 * 2 * BLOCK) + 1e-12);
}
static int same_times(const uint8_t *d0, const uint8_t *s0, const uint8_t *r0, const uint8_t *d1, const uint8_t *s1, const uint8_t *r1)
{
    for (int i = 0; i < 4; i++) if (s0[i] != s1[i] || (s0[i] == LS_A ? r0[i] != r1[i] : d0[i] != d1[i])) return 0;
    return 1;
}
static void dice(uint32_t mv) { press(SW_BTN_SAVE); key(black(mv)); let(SW_BTN_SAVE); frames(2); }
static void undo(void) { press(SW_BTN_SAVE); press(SW_BTN_OCTDN); let(SW_BTN_OCTDN); let(SW_BTN_SAVE); frames(2); }


int main(int argc, char **argv)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    int n = argc > 1 ? atoi(argv[1]) : 1500;
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
    frames(2);
    printf("target %.3f\n", stab_db());
    for (int r = 0; r < n; r++) {
        float f[DC_NF];
        dice(MV_REVERSE);
        sw_trim = 0; frames(2);                         /* (the model is fitted with no trim) */
        dc_features(f);
        double db = stab_db();
        for (int i = 0; i < DC_NF; i++) printf("%.5f ", f[i]);
        printf("%.3f\n", db);
    }
    return 0;
}
