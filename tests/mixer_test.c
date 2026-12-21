/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: MIXER, HOME's second page (app_host.py; make test). STABS and DRUMS: 16 as ever, 0 silent, (k / 16)^2;
 * BASS and PAD: BASS LEVEL and PAD LEVEL again, either one turned moves the other, a preset's LEVEL shows on both. */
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
static void frames(int n) { while (n--) { fm1_ms += 17; app_frame(fm1_ms); } }
static void settle(void) { frames(120); }   /* (the knobs' smoothing) */

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms);
    settle();
    ok(pb_at(2, PG_MIXER) == 2u && pb_at(2, PG_DUB) == 1u, "HOME: DUB, then MIXER");
    float c0 = E.chord.p.level;
    ok(knob[K_MX_STAB] == 16, "power-on: 16, as ever");
    knob[K_MX_STAB] = 8; settle();
    ok(fabsf(E.chord.p.level - 0.25f * c0) < 1e-4f, "STABS 8: a quarter (-12 dB)");
    knob[K_MX_STAB] = 20; settle();
    ok(fabsf(E.chord.p.level - 1.5625f * c0) < 1e-4f, "20: about +4 dB");
    ok(sw_spare(K_MX_SPARE1) && sw_spare(K_MX_SPARE2) && sw_spare(K_MX_SPARE3) && sw_no_macro(K_MX_SPARE1) && !sw_no_macro(K_MX_STAB),
       "Reel: MIXER's other three places spare (the drums, bass and pad went), no macro aims there");
    {   /* a FADERS link kept to the old mirrors ("MIX BASS", "MIX PAD"): to nothing now */
        uint16_t kk[K_FD_SLOT]; pr_keys(kk);
        ok(pr_knob_of(kk, pr_key_of("MIX BASS")) == K_COUNT && pr_knob_of(kk, pr_key_of("MIX PAD")) == K_COUNT, "an old link to MIXER's BASS or PAD: none");
        ok(pr_key_of("FEEDBACK") == kk[K_FEEDBACK], "pr_key_of: the keys pr_keys makes");
    }
    printf("mixer_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
