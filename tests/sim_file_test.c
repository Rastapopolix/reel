/* SPDX-License-Identifier: GPL-3.0-only
 * Reel (from Soft Wax): the web simulator's presets file (web/sim/sim.c web_sysex / web_sysex_out), the simulator's own file built
 * for the PC: a preset saved, the presets read out as the install page's backup (.syx), put back, and a damaged file
 * refused with nothing written. (test_sim.mjs does the same in WebAssembly, and boots a fresh simulator with the file) */
#include <stdio.h>
#include <sys/mman.h>
#include "../web/sim/sim.c"
#define NCH PR_BK_N
#define ML 72u                                         /* a chunk's message: F0 7D R L cmd ih il, 64, F7 */

static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }
static void run(uint32_t ms) { for (uint32_t i = 0; i < ms * 441u / 1280u + 1u; i++) web_render(128); }
static void tap_btn(uint32_t b) { web_buttons(1u << b); run(50); web_buttons(0); run(50); }

static uint8_t got[16384];
static uint32_t got_n;
static void drain(void) { uint32_t n = web_sysex_out(); if (got_n + n <= sizeof got) memcpy(got + got_n, sx_out, n); got_n += n; }
static int send(const uint8_t *m, uint32_t n)           /* a message in, as the page sends it: again until taken */
{
    for (int t = 0; t < 20; t++) { memcpy(sx_in, m, n); if (web_sysex(n)) return 1; run(16); drain(); }
    return 0;
}
static const uint8_t *answer(uint32_t cmd, uint32_t *from)   /* the next F0 7D R L cmd .. in what came out */
{
    for (uint32_t i = *from; i + 5u < got_n; i++)
        if (got[i] == 0xF0u && got[i + 1] == 0x7Du && got[i + 2] == 'R' && got[i + 3] == 'L' && got[i + 4] == cmd) { *from = i + 1u; return got + i; }
    return 0;
}

int main(void)
{
    static uint8_t file[NCH * ML + 6u], img[0x2000];
    uint32_t at = 0, n, i, fn = 0;
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};   /* (the registers: wasm's plain memory) */
    for (i = 0; i < 3u; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    web_nor_erase(); web_master(700); web_boot(); run(500);
    tap_btn(7); web_enc(5, 1); run(300); web_enc(5, 1); run(2000);     /* SAVE: PRESETS; KNOB 3 right twice: kept */
    ok(pr_at != 0, "a preset saved");
    memcpy(img, nor + PR_LOW, sizeof img);   /* (both sectors) */

    { const uint8_t q[] = {0xF0, 0x7D, 'R', 'L', 0x01, 0xF7}; ok(send(q, sizeof q), "the backup asked for"); }
    for (i = 0; i < 400u; i++) { run(16); drain(); }
    const uint8_t *h = answer(0x10, &at);
    ok(h && ((uint32_t)h[5] << 7 | h[6]) == NCH, "10 nh nl: every chunk on its way");
    n = h ? (uint32_t)h[5] << 7 | h[6] : 0;
    for (i = 0; i < n; i++) {
        const uint8_t *c = answer(0x11, &at);
        ok(c && ((uint32_t)c[5] << 7 | c[6]) == i && c[ML - 1u] == 0xF7u, "11 ih il: a chunk, in order, 64 bytes packed");
        if (!c) break;
        file[fn++] = 0xF0; file[fn++] = 0x7D; file[fn++] = 'R'; file[fn++] = 'L'; file[fn++] = 0x02;
        memcpy(file + fn, c + 5, ML - 5u); fn += ML - 5u;              /* (the page's file: the restore's own messages) */
    }
    { const uint8_t e[] = {0xF0, 0x7D, 'R', 'L', 0x03, 0xF7}; memcpy(file + fn, e, 6); fn += 6; }
    ok(fn == NCH * ML + 6u, "the file: the restore's messages, then 03");

    /* the restore: each part answered 12 i, then 13 0; the sector as it was */
    uint32_t w0 = nor_writes;
    got_n = 0; at = 0;
    for (i = 0; i <= n; i++) {
        ok(send(file + ML * i, i < n ? ML : 6u), "a part taken");
        run(48); drain();
        if (i < n) { const uint8_t *a = answer(0x12, &at); ok(a && ((uint32_t)a[5] << 7 | a[6]) == i, "12 ih il"); }
    }
    { const uint8_t *r = answer(0x13, &at); ok(r && r[5] == 0, "13 0: written"); }
    ok(nor_writes > w0 && !memcmp(nor + PR_LOW, img, PR_LOW_END) && !memcmp(nor + PR_MAIN, img + 0x1000u, PR_LOG), "the presets back as they were");

    /* a damaged file: 13 1, nothing written */
    file[ML * 3u + 20u] ^= 0x01u;
    w0 = nor_writes; got_n = 0; at = 0;
    for (i = 0; i <= n; i++) { (void)send(file + ML * i, i < n ? ML : 6u); run(48); drain(); }
    { const uint8_t *r = answer(0x13, &at); ok(r && r[5] == 1, "a damaged file: 13 1"); }
    ok(nor_writes == w0, "a damaged file: nothing written");

    printf("sim_file_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
