/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the presets' backup over SysEx (RLP1: both sectors, chunk numbers in two bytes) (app_host.py; make test), through the firmware's main loop on a simulated
 * chip, as the install page talks to it: out, then back in whole; a damaged or short file never written. */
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
#define N PR_BK_N
static uint8_t file[N + 1][80]; static uint32_t file_n[N + 1];
static uint32_t restore(int bad, int skip)              /* the file back, as the page sends it: its answer */
{
    uint32_t i, r = 99;
    ins = 0;
    for (i = 0; i <= N; i++) {
        uint8_t m[80];
        if ((int)i == skip) continue;
        memcpy(m, file[i], file_n[i]);
        if ((int)i == bad) m[30] ^= 1;
        send(m, file_n[i]);
    }
    for (i = 0; i < ins; i++) if (in[i][4] == 0x13u) r = in[i][5];
    return r;
}
static uint32_t backup(void)                            /* the page's BACK UP: the file made; its chunks' count */
{
    static const uint8_t ASK[] = {0xF0, 0x7D, 'R', 'L', 1, 0xF7};
    uint32_t i, n;
    ins = 0; send(ASK, 6); frames(120);
    n = ins && in[0][4] == 0x10u ? (uint32_t)in[0][5] << 7 | in[0][6] : 0u;
    for (i = 0; i < n && i + 1u < ins; i++) {           /* each chunk as a restore message, then 03 */
        CHECK(in[i + 1][4] == 0x11u && ((uint32_t)in[i + 1][5] << 7 | in[i + 1][6]) == i && in_n[i + 1] == 72u, "chunk %u", i);
        memcpy(file[i], in[i + 1], in_n[i + 1]); file[i][4] = 2; file_n[i] = in_n[i + 1];
    }
    file[N][0] = 0xF0; file[N][1] = 0x7D; file[N][2] = 'R'; file[N][3] = 'L'; file[N][4] = 3; file[N][5] = 0xF7; file_n[N] = 6;
    return ins == n + 1u ? n : 0u;
}
int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    static uint8_t saved[0x2000];
    uint32_t i, j;
    static const uint8_t ASK[] = {0xF0, 0x7D, 'R', 'L', 1, 0xF7}, OLD[] = {0xF0, 0x7D, 'S', 'W', 1, 0xF7};
    for (i = 0; i < 3u; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    __builtin_memset(nor, 0xFF, sizeof nor);
    fm1_ms = 1000; app_boot_settings(); app_boot_storage(); app_boot_state(); frames(4);
    ins = 0; send(ASK, 6); frames(3);
    CHECK(ins == 1u && in[0][4] == 0x10u && in[0][5] == 0u && in[0][6] == 0u, "nothing saved yet: 10 00 00");
    ins = 0; send(OLD, 6); frames(3);
    CHECK(ins == 0u, "Soft Wax's header: not answered (neither takes the other's file)");
    knob[K_FEEDBACK] = 40; rl_reel[3].len = 24u * 19u; (void)rl_add(3, 48, 200, 57, 25); pr_save(1);
    knob[K_FEEDBACK] = 12; rl_clear(); pr_save(4);
    memcpy(saved, nor + 0xF8000u, sizeof saved);
    CHECK(N > 127u && backup() == N, "the backup: 10 nh nl, then n chunks, both sectors (%u)", N);
    knob[K_FEEDBACK] = 55; pr_save(1); pr_save(6);      /* changed since */
    CHECK(restore(10, -1) == 1u && pr_restored == 0u, "a damaged file: refused, nothing written");
    CHECK(restore(-1, 40) == 1u && pr_restored == 0u, "a chunk missing: refused, nothing written");
    CHECK(restore(-1, N - 1u) == 1u && pr_restored == 0u, "the last chunk missing: refused, nothing written");
    CHECK(__builtin_memcmp(nor + 0xF8000u, saved, sizeof saved) != 0, "(the presets as changed)");
    knob[K_FEEDBACK] = 21;
    CHECK(restore(-1, -1) == 0u && pr_restored == 1u, "a whole file: written");
    for (j = 0, i = 0; i < sizeof saved; i++) j += nor[0xF8000u + i] != saved[i];
    CHECK(!j, "both sectors as they were backed up (%u bytes differ)", j);
    CHECK(pr_used == ((1u << 1) | (1u << 4)), "slots 2 and 5 in use, 7 no longer (%x)", pr_used);
    CHECK(knob[K_FEEDBACK] == 21u, "the sound playing stays");
    pr_load(1); CHECK(knob[K_FEEDBACK] == 40u && rl_reel[3].n == 1u && rl_note[0].note == 57u && rl_note[0].len == 200u, "slot 2 loads as it was backed up, its tape too");
    /* another firmware's save where MAIN goes: asked first; while it plays: not at all */
    __builtin_memcpy(nor + 0xF9000u, "RNS1", 4); pr_look(); { static uint8_t was[0x2000]; memcpy(was, nor + 0xF8000u, sizeof was);
      CHECK(restore(-1, -1) == 4u && !__builtin_memcmp(was, nor + 0xF8000u, sizeof was), "another firmware's: 4, nothing written");
      static const uint8_t YES[] = {0xF0, 0x7D, 'R', 'L', 3, 1, 0xF7}; sw_groove = 1; ins = 0; send(YES, 7); CHECK(ins && in[ins - 1][4] == 0x13u && in[ins - 1][5] == 5u, "playing: 5"); sw_groove = 0;
      ins = 0; send(YES, 7); CHECK(ins && in[ins - 1][4] == 0x13u && in[ins - 1][5] == 0u, "03 01: written over, from the chunks sent before");
      for (j = 0, i = 0; i < sizeof saved; i++) j += nor[0xF8000u + i] != saved[i]; CHECK(!j, "  both sectors (%u bytes differ)", j); pr_restored = 1u; }
    /* a unit with presets only in MAIN: the file's LOW half is zeros, and a restore of it empties LOW */
    sim_erase(0xF8000u); sim_erase(0xF9000u); pr_at = 0; pr_used = 0; pr_boot();
    knob[K_FEEDBACK] = 33; pr_save(5);
    CHECK(pr_used == 1u << 5 && backup() == N, "a backup of MAIN alone");
    knob[K_FEEDBACK] = 9; pr_save(0); pr_save(2);
    CHECK(pr_used == ((1u << 5) | 5u), "(LOW's slots since)");
    CHECK(restore(-1, -1) == 0u && pr_used == 1u << 5, "restored: LOW emptied, as the file had it");
    for (i = 0; i < 4096u && nor[0xF8000u + i] == 0xFFu; i++) {}
    CHECK(i == 4096u, "LOW erased");
    pr_load(5); CHECK(knob[K_FEEDBACK] == 33u, "MAIN's slot as backed up");
    printf("backup_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
