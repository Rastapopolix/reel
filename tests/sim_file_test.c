/* SPDX-License-Identifier: GPL-3.0-only
 * Reel (from Soft Wax): the web simulator's presets file (web/sim/sim.c web_sysex / web_sysex_out), the simulator's own file built
 * for the PC: a preset saved, the presets read out as the install page's backup (.syx), put back, and a damaged file
 * refused with nothing written. (test_sim.mjs does the same in WebAssembly, and boots a fresh simulator with the file) */
#include <stdio.h>
#include <sys/mman.h>
#include "../web/sim/sim.c"
#define NCH ((PR_LEN + 55u) / 56u)                     /* (the harness cuts PR_BK_N at its "/") */

static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }
static void run(uint32_t ms) { for (uint32_t i = 0; i < ms * 441u / 1280u + 1u; i++) web_render(128); }
static void tap_btn(uint32_t b) { web_buttons(1u << b); run(50); web_buttons(0); run(50); }

static uint8_t got[8192];
static uint32_t got_n;
static void drain(void) { uint32_t n = web_sysex_out(); if (got_n + n <= sizeof got) memcpy(got + got_n, sx_out, n); got_n += n; }
static int send(const uint8_t *m, uint32_t n)           /* a message in, as the page sends it: again until taken */
{
    for (int t = 0; t < 20; t++) { memcpy(sx_in, m, n); if (web_sysex(n)) return 1; run(16); drain(); }
    return 0;
}
static const uint8_t *answer(uint32_t cmd, uint32_t *from)   /* the next F0 7D S W cmd .. in what came out */
{
    for (uint32_t i = *from; i + 5u < got_n; i++)
        if (got[i] == 0xF0u && got[i + 1] == 0x7Du && got[i + 2] == 'S' && got[i + 3] == 'W' && got[i + 4] == cmd) { *from = i + 1u; return got + i; }
    return 0;
}

int main(void)
{
    static uint8_t file[NCH * 71u + 6u], img[PR_LEN];
    uint32_t at = 0, n, i, fn = 0;
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};   /* (the registers: wasm's plain memory) */
    for (i = 0; i < 3u; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    web_nor_erase(); web_master(700); web_boot(); run(500);
    tap_btn(7); web_enc(5, 1); run(300); web_enc(5, 1); run(2000);     /* SAVE: PRESETS; KNOB 3 right twice: kept */
    ok(pr_at != 0, "a preset saved");
    memcpy(img, nor + pr_at, PR_LEN);

    { const uint8_t q[] = {0xF0, 0x7D, 'S', 'W', 0x01, 0xF7}; ok(send(q, sizeof q), "the backup asked for"); }
    for (i = 0; i < 200u; i++) { run(16); drain(); }
    const uint8_t *h = answer(0x10, &at);
    ok(h && h[5] == NCH, "10 n: every chunk on its way");
    n = h ? h[5] : 0;
    for (i = 0; i < n; i++) {
        const uint8_t *c = answer(0x11, &at);
        ok(c && c[5] == i && c[70] == 0xF7u, "11 i: a chunk, in order, 64 bytes packed");
        if (!c) break;
        file[fn++] = 0xF0; file[fn++] = 0x7D; file[fn++] = 'S'; file[fn++] = 'W'; file[fn++] = 0x02;
        memcpy(file + fn, c + 5, 66); fn += 66;              /* (the page's file: the restore's own messages) */
    }
    { const uint8_t e[] = {0xF0, 0x7D, 'S', 'W', 0x03, 0xF7}; memcpy(file + fn, e, 6); fn += 6; }
    ok(fn == NCH * 71u + 6u, "the file: the restore's messages, then 03");

    /* the restore: each part answered 12 i, then 13 0; the sector as it was */
    uint32_t w0 = nor_writes;
    got_n = 0; at = 0;
    for (i = 0; i <= n; i++) {
        ok(send(file + 71u * i, i < n ? 71u : 6u), "a part taken");
        run(48); drain();
        if (i < n) { const uint8_t *a = answer(0x12, &at); ok(a && a[5] == i, "12 i"); }
    }
    { const uint8_t *r = answer(0x13, &at); ok(r && r[5] == 0, "13 0: written"); }
    ok(nor_writes > w0 && !memcmp(nor + pr_at, img, PR_LOG), "the presets back as they were");

    /* a damaged file: 13 1, nothing written */
    file[71u * 3u + 20u] ^= 0x01u;
    w0 = nor_writes; got_n = 0; at = 0;
    for (i = 0; i <= n; i++) { (void)send(file + 71u * i, i < n ? 71u : 6u); run(48); drain(); }
    { const uint8_t *r = answer(0x13, &at); ok(r && r[5] == 1, "a damaged file: 13 1"); }
    ok(nor_writes == w0, "a damaged file: nothing written");

    printf("sim_file_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
