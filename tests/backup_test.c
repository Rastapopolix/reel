/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the presets' backup over SysEx (app_host.py; make test), through the firmware's main loop on a simulated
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
static uint8_t in[200][80]; static uint32_t in_n[200], ins;    /* the FM-1's messages, as the page gets them */
static void frames(uint32_t n)
{
    static uint8_t m[80]; static uint32_t k;
    while (n--) {
        fm1_ms += 16; app_frame(fm1_ms);
        while (so_r != so_w) {                          /* USB-MIDI SysEx packets into messages */
            uint32_t p = sx_out_q[so_r++ % 64u], cin = p & 15u, c = cin == 4u || cin == 7u ? 3u : cin - 4u, j;
            for (j = 0; j < c; j++) { uint8_t b = (uint8_t)(p >> (8u * (j + 1u))); if (b == 0xF0) k = 0; if (k < 80u) m[k++] = b; }
            if (cin != 4u && ins < 200u) { memcpy(in[ins], m, k); in_n[ins++] = k; k = 0; }
        }
    }
}
static void send(const uint8_t *m, uint32_t n) { for (uint32_t i = 0; i < n; i++) app_sysex_byte(m[i]); frames(1); }
static uint8_t file[70][80]; static uint32_t file_n[70];
static uint32_t restore(int bad, int skip)              /* the file back, as the page sends it: its answer */
{
    uint32_t i, r = 99;
    ins = 0;
    for (i = 0; i <= 69u; i++) {
        uint8_t m[80];
        if ((int)i == skip) continue;
        memcpy(m, file[i], file_n[i]);
        if ((int)i == bad) m[30] ^= 1;
        send(m, file_n[i]);
    }
    for (i = 0; i < ins; i++) if (in[i][4] == 0x13u) r = in[i][5];
    return r;
}
int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    static uint8_t saved[3840];
    uint32_t i, j;
    static const uint8_t ASK[] = {0xF0, 0x7D, 'S', 'W', 1, 0xF7};
    for (i = 0; i < 3u; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    __builtin_memset(nor, 0xFF, sizeof nor);
    fm1_ms = 1000; app_boot_settings(); app_boot_storage(); app_boot_state(); frames(4);
    ins = 0; send(ASK, 6); frames(3);
    CHECK(ins == 1u && in[0][4] == 0x10u && in[0][5] == 0u, "nothing saved yet: 10 00");
    knob[K_FEEDBACK] = 40; pr_save(1); knob[K_FEEDBACK] = 12; pr_save(4);
    memcpy(saved, nor + 0xFB000u, 3840u);
    ins = 0; send(ASK, 6); frames(40);
    CHECK(ins == 69u + 1u && in[0][4] == 0x10u && in[0][5] == 69u, "the backup: 10 n, then n chunks (%u)", ins);
    for (i = 0; i < 69u && i + 1u < ins; i++) {     /* the page's file: each chunk as a restore message, then 03 */
        CHECK(in[i + 1][4] == 0x11u && in[i + 1][5] == i && in_n[i + 1] == 71u, "chunk %u", i);
        memcpy(file[i], in[i + 1], in_n[i + 1]); file[i][4] = 2; file_n[i] = in_n[i + 1];
    }
    file[69u][0] = 0xF0; file[69u][1] = 0x7D; file[69u][2] = 'S'; file[69u][3] = 'W'; file[69u][4] = 3; file[69u][5] = 0xF7; file_n[69u] = 6;
    knob[K_FEEDBACK] = 55; pr_save(1); pr_save(6);      /* changed since */
    CHECK(restore(10, -1) == 1u && pr_restored == 0u, "a damaged file: refused, nothing written");
    CHECK(restore(-1, 40) == 1u && pr_restored == 0u, "a chunk missing: refused, nothing written");
    CHECK(__builtin_memcmp(nor + 0xFB000u, saved, 3840u) != 0, "(the presets as changed)");
    knob[K_FEEDBACK] = 21;
    CHECK(restore(-1, -1) == 0u && pr_restored == 1u, "a whole file: written");
    for (j = 0, i = 0; i < 3840u; i++) j += nor[0xFB000u + i] != saved[i];
    CHECK(!j, "the presets as they were backed up (%u bytes differ)", j);
    CHECK(pr_used == ((1u << 1) | (1u << 4)), "slots 2 and 5 in use, 7 no longer (%x)", pr_used);
    CHECK(knob[K_FEEDBACK] == 21u, "the sound playing stays");
    pr_load(1); CHECK(knob[K_FEEDBACK] == 40u, "slot 2 loads as it was backed up");
    printf("backup_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
