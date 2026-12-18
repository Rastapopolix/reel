/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: QUANTISE on a recorded loop (app_host.py; make test). The notes stay where they were played; each place on
 * the grid plays the one nearest it (rounded as REC rounds, half up; a clash: the nearer, then the earlier), and 1/16
 * puts every note back. PLAY plays it so, and the rim shows it so; STEPS shows the notes as played. */
#include <stdio.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static void frames(int n) { while (n--) app_frame(fm1_ms += 17); }
static uint32_t heard[16], heard_n;                     /* the roots PLAY stabbed, in the bar */
int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; frames(1);
    knob[K_LP_BARS] = 0;                                /* one bar */
    for (int i = 0; i < 16; i++) lp_root[i] = 0;
    lp_root[1] = 48; lp_root[3] = 50; lp_root[4] = 52; lp_root[6] = 53; lp_root[15] = 55;   /* C, D, E, F, G as played */
    lp_len[1] = lp_len[3] = lp_len[4] = lp_len[6] = lp_len[15] = 1; lp_vel[1] = lp_vel[3] = lp_vel[4] = lp_vel[6] = lp_vel[15] = 100;
    knob[K_LP_QUANT] = 0;
    CHECK(lp_root_at(1) == 48 && lp_root_at(3) == 50 && lp_root_at(15) == 55 && !lp_root_at(2), "1/16: every note where it was played");
    knob[K_LP_QUANT] = 1;                               /* 1/8: 1 -> 2, 3 -> 4 (but 4 is nearer), 6 stays, 15 -> 0 (round the loop) */
    CHECK(lp_root_at(2) == 48, "1/8: a note on the 16th before an 8th rounds on to it, as REC rounds (%u)", lp_root_at(2));
    CHECK(lp_root_at(4) == 52, "1/8: two on one place, the nearer plays (%u)", lp_root_at(4));
    CHECK(lp_root_at(6) == 53, "1/8: a note on the grid stays");
    CHECK(lp_root_at(0) == 55, "1/8: the loop's last 16th rounds on to its top");
    CHECK(!lp_root_at(1) && !lp_root_at(3) && !lp_root_at(5), "1/8: nothing off the grid");
    knob[K_LP_QUANT] = 2;                               /* 1/4: 0 <- 15 (1 away) over 1 (1 away, later); 4 <- 4; 6 -> 8 */
    CHECK(lp_root_at(0) == 55 && lp_root_at(4) == 52 && lp_root_at(8) == 53 && !lp_root_at(12),
          "1/4: the nearer, then the earlier (%u %u %u %u)", lp_root_at(0), lp_root_at(4), lp_root_at(8), lp_root_at(12));
    CHECK(lp_root[1] == 48 && lp_root[3] == 50 && lp_root[6] == 53, "the notes as played are kept");
    knob[K_LP_QUANT] = 0;
    CHECK(lp_root_at(1) == 48 && lp_root_at(3) == 50 && lp_root_at(6) == 53, "back to 1/16: every note back where it was played");
    {   /* PLAY: the loop at 1/8, a bar heard */
        static int32_t o[2 * BLOCK]; uint32_t last = 99u, id = E.chord.chord_id;
        knob[K_LP_QUANT] = 1; knob[K_PATTERN] = PAT_LOOP; knob[K_SWING] = 0; frames(2);
        sw_groove = 1; sw_restart = 1;
        for (int b = 0; b < 44100 * 8 / BLOCK && heard_n < 16; b++) {
            app_audio_block(o, BLOCK, 0);
            if (b % 23 == 0) app_frame(fm1_ms += 17);
            if (E.chord.chord_id != id) { id = E.chord.chord_id; if (sw_bars == 1u) heard[sw_step] = sw_root; }
            if (sw_step != last) { last = sw_step; if (sw_bars == 1u) heard_n++; }
        }
        CHECK(heard[0] == 55 && heard[2] == 48 && heard[4] == 52 && heard[6] == 53, "PLAY at 1/8: the roots on the grid (%u %u %u %u)", heard[0], heard[2], heard[4], heard[6]);
        CHECK(!heard[1] && !heard[3] && !heard[15], "PLAY at 1/8: nothing off it");
        sw_page = PG_LOOP; frames(3);
        CHECK(REC.hit[2] && REC.hit[4] && !REC.hit[1] && !REC.hit[3], "the rim: the loop as it plays");
        sw_page = PG_STEPS; frames(3);
        CHECK(REC.hit[1] && REC.hit[3] && !REC.hit[2], "STEPS: the notes where they were played");
        sw_page = PG_LOOP; frames(2); sw_groove = 0;
    }
    printf("loopq_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
