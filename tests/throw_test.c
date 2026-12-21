/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: THROW (app_host.py; make test). The THROW key, or CC 20, sends the next stab into the echoes at full send; the
 * key lit while a throw waits; the stab takes it. (Soft Wax's drum sends and snare throws went with the drums.) */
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

static uint32_t blocks;
static void frame(void) { fm1_ms += 17; app_frame(fm1_ms); }
static void run(float sec) { static int32_t o[2 * BLOCK]; int b = (int)(sec * 44100 / BLOCK); for (int i = 0; i < b; i++) { if (blocks++ % 23u == 0u) frame(); app_audio_block(o, BLOCK, 0); } }
static uint32_t black(uint32_t n) { uint32_t k, p = 0; for (k = 0; k < 27u; k++) if (sw_key_black(k) && p++ == n) return 1u << k; return 0; }
static void tap(uint32_t n)
{
    fm1_in.notes |= black(n); fm1_in.notes_pressed |= black(n); frame();
    fm1_in.notes &= ~black(n); frame();
}
static int lit(uint32_t n)                              /* black key n's LED */
{
    uint32_t k = 0, p, r;
    while (!(black(n) >> k & 1u)) k++;
    for (p = 0; p < sizeof FM1_KEYMAP[0]; p++) for (r = 1; r < 5u; r++) if (FM1_KEYMAP[r][p] == (int8_t)(14u + k)) return fm1_led[p] >> r & 1u;
    return -1;
}

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
    E.throw_armed = 0;
    sw_groove = 0; run(0.1f);                           /* (stopped: no stab takes a throw meanwhile) */
    tap(MV_THROW); run(0.02f);
    ok(E.throw_armed, "THROW: the next stab");
    ok(lit(MV_THROW) == 1, "the THROW key lit while a throw waits");
    ev_put(EV_STAB, 60); run(0.05f); frame();
    ok(!E.throw_armed && E.throw_g == 1.0f, "a stab takes it, at full send");
    ok(lit(MV_THROW) == 0, "taken: unlit");
    ev_put(EV_RELEASE, 0); run(0.05f);
    printf("throw_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
