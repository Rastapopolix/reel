/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: overload (app_host.py; make test). The FM-1's timing is made up here, so much for the block and so much a
 * note: the fading notes go, the held ones never, and the next chord makes its room first. */
#include <stdio.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static uint32_t base = 40u, each = 26u, worst, late, halves;
static void half(void)                                  /* 128 frames, then what they "cost" */
{
    static int32_t out[256];
    uint32_t k, n = 0, q8;
    for (k = 0; k < 4u; k++) app_audio_block(out + 64u * k, 32, 0);
    for (k = 0; k < 10u; k++) n += E.chord.v[k].on != 0;
    q8 = base + each * n;
    if (q8 > worst) worst = q8;
    late += q8 > 256u; halves++;
    app_audio_done((uint32_t)((unsigned long long)q8 * 24u * (128u * 1000000u / 44100u) / 256u) + 24u);
}
static void run(float s) { for (uint32_t i = 0; i < (uint32_t)(s * 344.5f); i++) half(); }
static uint32_t playing(void) { uint32_t k, n = 0; for (k = 0; k < 10u; k++) n += E.chord.v[k].on && !E.chord.v[k].choke && E.chord.v[k].chord == E.chord.chord_id; return n; }
int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    uint32_t i;
    for (i = 0; i < 3u; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_storage(); app_boot_state(); app_frame(fm1_ms);
    E.chord.p.choke = 0; E.chord.p.r = 4.0f; E.chord.p.type = CH_M9; E.chord.p.engine = ENG_FM; run(0.1f);
    /* room for (256 - 40) / 26 = 8 notes: five and the last five's tails are too many */
    for (i = 0; i < 12u; i++) { chord_on(&E.chord, 45 + (int)i % 3, 1); CHECK(playing() == 5u, "stab %u: all its notes (%u)", i, playing()); run(0.5f); CHECK(playing() == 5u, "stab %u: they stay (%u)", i, playing());
                                if (i == 1u) { CHECK(late && sw_shed_n, "the second stab is too much, once"); late = 0; } }
    CHECK(late <= 2u * 10u, "then a late block only where one chord fades into the next (%u of %u)", late, halves);
    CHECK(sw_shed_n && E.chord.room < 10, "room for %d", E.chord.room);
    printf("load: worst %u %%, %u late blocks in 10 stabs, room for %d notes\n", worst * 100u >> 8, late, E.chord.room);
    chord_off(&E.chord); base = 20u; each = 5u; run(30); CHECK(E.chord.room == 10, "time again: the room comes back (%d)", E.chord.room);
    each = 60u; sw_shed_n = 0; chord_on(&E.chord, 45, 1); run(1); CHECK(playing() == 5u && !sw_shed_n, "a held chord alone is never thinned (%u)", playing());
    E.chord.room = 3; E.chord.p.engine = ENG_VA; each = 5u; run(0.1f); CHECK(E.chord.room == 10, "another engine starts afresh");
    each = 5u; base = 100u; E.chord.p.choke = 1; sw_shed_n = 0; for (i = 0; i < 8u; i++) { chord_on(&E.chord, 45, 1); run(0.3f); } CHECK(!sw_shed_n, "nothing goes while there is time");
    printf("load_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
