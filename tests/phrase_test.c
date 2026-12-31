/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the travelling phrase (app/phrase.c; app_host.py; make test): out as one pass sounds, in onto an empty reel, nonsense refused. */
#include <stdio.h>
#include <sys/mman.h>
extern void *memcpy(void *, const void *, unsigned);
static uint8_t nor[0x100000];
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t off) { for (uint32_t i = 0; i < 4096u; i++) nor[off + i] = 0xFF; return 0; }
int sim_prog(uint32_t off, const uint8_t *p, uint32_t n) { while (n--) nor[off++] &= *p++; return 0; }
int sim_read(uint32_t off, uint8_t *p, uint32_t n) { memcpy(p, nor + off, n); return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static uint8_t in[300][80]; static uint32_t in_n[300], ins;    /* the FM-1's messages, as the page gets them */
static void frames(uint32_t n)
{
    static uint8_t m[80]; static uint32_t k;
    while (n--) {
        fm1_ms += 16; app_frame(fm1_ms);
        while (so_r != so_w) {                          /* USB-MIDI SysEx packets into messages */
            uint32_t p = sx_out_q[so_r++ % 64u], cin = p & 15u, c = cin == 4u || cin == 7u ? 3u : cin - 4u, j;
            for (j = 0; j < c; j++) { uint8_t b = (uint8_t)(p >> (8u * (j + 1u))); if (b == 0xF0) k = 0; if (k < 80u) m[k++] = b; }
            if (cin != 4u && ins < 300u) { memcpy(in[ins], m, k); in_n[ins++] = k; k = 0; }
        }
    }
}
static void send(const uint8_t *m, uint32_t n) { for (uint32_t i = 0; i < n; i++) app_sysex_byte(m[i]); frames(1); }
static uint8_t got[2][80]; static uint32_t got_n;
static uint32_t ask(void) { static const uint8_t A[] = {0xF0, 0x7D, 'T', 'P', 1, 0xF7}; ins = 0; send(A, 6); frames(4); got_n = 0; for (uint32_t i = 0; i < ins && i < 2; i++) if (in[i][4] == 0x11u) { memcpy(got[got_n], in[i], 80); CHECK(in_n[i] == 15u + 4u * in[i][13], "a part's length"); got_n++; } return got_n; }
static uint32_t give(uint32_t parts) { uint32_t r = 99; ins = 0; for (uint32_t i = 0; i < parts; i++) { uint8_t m[80]; memcpy(m, got[i], 80); m[4] = 2; m[14u + 4u * m[13]] = 0xF7; send(m, 15u + 4u * m[13]); } frames(3); for (uint32_t i = 0; i < ins; i++) if (in[i][4] == 0x13u) r = in[i][5]; return r; }
#define NOTE(p, k) (got[p] + 14 + 4 * (k))
int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (uint32_t i = 0; i < 3u; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    __builtin_memset(nor, 0xFF, sizeof nor); fm1_ms = 1000; app_boot_settings(); app_boot_storage(); app_boot_state(); frames(4);
    CHECK(ask() == 0 && ins == 1 && in[0][4] == 0x10u && !in[0][5], "an empty reel: 10 00");
    rl_reel[0].len = 13u * 24u; for (uint32_t k = 0; k < 20; k++) (void)rl_add(0, k * 12u + (k & 1u), 18u, 48u + k, 10u + k); frames(2);
    CHECK(ask() == 2 && got[0][5] == 0 && got[1][5] == 1 && got[0][6] == 2 && got[0][7] == 1 && !got[0][8] && got[0][9] == 52 && got[0][13] == 16 && got[1][13] == 4, "20 notes: two parts, 52 steps");
    CHECK((got[0][11] | got[0][12] << 7) == 0x5AD, "KEY's scale, minor (%x)", got[0][11] | got[0][12] << 7);
    CHECK(NOTE(0, 3)[0] == 6 && NOTE(0, 3)[1] == 51 && NOTE(0, 3)[2] == 3 && NOTE(1, 0)[0] == 32 && NOTE(1, 3)[1] == 67, "each at its step, pitch and length");
    CHECK(give(2) == 0 && knob[K_RL_RING] == 1 && rl_reel[1].len == 13u * 24u && rl_reel[1].n == 20, "back in: onto the next empty reel, which comes to the top");
    { uint32_t w = 0; for (uint32_t k = 0; k < 20; k++) { const RlNote *a = &rl_note[k], *b = &rl_note[20 + k]; w += a->note != b->note || (a->at + 3) / 6 != b->at / 6 || a->len != b->len || b->vel + 2 < a->vel * 85 / 100 || b->vel > 31; } CHECK(!w, "  the same phrase (%u off)", w); }
    un_swap(); CHECK(!rl_reel[1].len && rl_reel[0].n == 20, "UNDO takes it off again"); un_swap();
    /* speed, reverse, age */
    rl_clear(); rl_reel[0].len = 96; (void)rl_add(0, 24, 24, 60, 31); knob[K_RL_RING] = 0; rl_reel[0].speed = 0; frames(2); CHECK(ask() == 1 && got[0][9] == 32 && NOTE(0, 0)[0] == 8 && NOTE(0, 0)[1] == 48 && NOTE(0, 0)[2] == 8 && NOTE(0, 0)[3] == 127, "half speed: twice as long, an octave down");
    rl_reel[0].speed = RL_SPEED0; rl_reel[0].flags = RLF_REV; frames(2); CHECK(ask() == 1 && NOTE(0, 0)[0] == 8, "REVERSE: as heard"); rl_reel[0].flags = 0;
    rl_reel[0].len = 4000; for (uint32_t k = 0; k < 40; k++) (void)rl_add(0, 30 + 12 * k, 6, 60, 20); frames(2); CHECK(ask() == 2 && got[0][9] == 124 && got[0][13] + got[1][13] == 32, "a long, full one: 124 steps, the first 32");
    rl_reel[0].age = 64000; knob[K_AG_DROP] = 20; frames(2); { uint32_t few = 0, v = 0; for (int k = 0; k < 30; k++) { ask(); for (uint32_t p = 0; p < got_n; p++) { few += got[p][13]; for (uint32_t q = 0; q < got[p][13]; q++) if (NOTE(p, q)[3] > v) v = NOTE(p, q)[3]; } } CHECK(few < 30 * 12 && v < 50, "worn out: most gone, the rest faint (%u, %u)", few, v); }
    rl_reel[0].sound = RS_DRUMS; frames(2); CHECK(ask() == 0, "a groove has no notes to give");
    /* refused */
    rl_clear(); rl_reel[0].len = 96; (void)rl_add(0, 0, 24, 60, 31); frames(2); ask(); { uint8_t ok_[80]; memcpy(ok_, got[0], 80);
      static const struct { uint8_t at, v; } BAD[] = {{9, 0}, {9, 125}, {10, 12}, {7, 2}, {6, 3}, {5, 1}, {13, 0}, {14, 16}, {16, 0}, {17, 0}};
      for (uint32_t i = 0; i < sizeof BAD / sizeof *BAD; i++) { memcpy(got[0], ok_, 80); got[0][BAD[i].at] = BAD[i].v; CHECK(give(1) == 1 && rl_count() == 1, "nonsense at %u: 1, nothing taken", BAD[i].at); }
      memcpy(got[0], ok_, 80); rl_arm = 1; CHECK(give(1) == 5, "recording: busy"); rl_arm = 0; for (uint32_t i = 0; i < 6; i++) rl_reel[i].len = 96; CHECK(give(1) == 6, "no empty reel: no room"); for (uint32_t i = 1; i < 6; i++) rl_reel[i].len = 0; while (rl_count() < RL_NOTES) (void)rl_add(0, 0, 6, 40, 9); CHECK(give(1) == 6, "the tape full: no room"); }
    { uint32_t x = 5; for (int r = 0; r < 4000; r++) { uint8_t m[80]; m[0] = 0xF0; m[1] = 0x7D; m[2] = 'T'; m[3] = 'P'; uint32_t n = 5; x = x * 1664525u + 1013904223u; const uint32_t l = 5 + (x >> 9) % 74u; for (; n < l; n++) { x = x * 1664525u + 1013904223u; m[n] = x >> 25; } m[4] = 1 + (r & 1); m[n++] = 0xF7; if (r % 50 == 0) rl_clear(); send(m, n); } CHECK(rl_count() <= RL_NOTES, "4000 of nonsense: still standing"); }
    printf("phrase_test: %u checks, %d failed\n", checks, fails); return fails != 0;
}
