/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: a grown label hides what turns under it (app_host.py; make test). On ABOUT (the label grown over the whole
 * record) the loop's notches and root letters, the drums' spokes and the bass's arcs are under the label, not over its
 * words: the page drawn at one turn with a loop, drums and bass, and with none, is the same inside the label. */
#include <stdio.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
static uint16_t fb[240 * 240];
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{ for (uint32_t j = 0; j < h; j++) memcpy(fb + (y + j) * 240 + x, p + j * w, w * 2); }
static void frames(int n) { while (n--) { fm1_ms += 16; app_frame(fm1_ms); } }
static void down(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; frames(1); }
static void up(uint32_t b) { fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; frames(3); }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static void draw(uint16_t *out)                         /* ABOUT at one turn, the load fixed */
{
    for (int i = 0; i < 60; i++) { REC.pos = 9000u; sw_cpu_q8 = sw_cpu_peak_q8 = 200u; app_frame(fm1_ms += 17); }
    memcpy(out, fb, sizeof fb);
}
int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    static uint16_t busy[240 * 240], bare[240 * 240];
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms);
    knob[K_PATTERN] = PAT_LOOP; knob[K_LP_BARS] = 0;
    for (int i = 0; i < 16; i += 3) { lp_root[i] = (uint8_t)(48 + i); lp_len[i] = 1; lp_vel[i] = 100; }
    knob[K_DR_BANK] = 1; knob[K_BS_LEVEL] = 14;
    for (int i = 0; i < 8 && sw_page != PG_ABOUT; i++) { down(7); up(7); frames(30); }   /* (GLO, to its last page) */
    frames(200); draw(busy);
    int under = 0;                                      /* (the loop and the rest are drawn, under the label) */
    CHECK(REC.big >= 100 && REC.help, "ABOUT grows the label (%d)", REC.big);
    for (int i = 0; i < 16; i++) under += REC.hit[i] && REC.hroot[i][0];
    CHECK(under, "a loop with its roots, to hide (%d)", under);
    for (int i = 0; i < 16; i++) lp_root[i] = 0;
    knob[K_DR_BANK] = 0; knob[K_BS_LEVEL] = 0;
    draw(bare);
    int diff = 0;
    for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) {
        int dx = x - 120, dy = y - 120;
        if (dx * dx + dy * dy < 104 * 104 && busy[y * 240 + x] != bare[y * 240 + x]) diff++;
    }
    CHECK(!diff, "ABOUT: nothing of the loop, the drums or the bass over the grown label (%d pixels)", diff);
    printf("grown_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
