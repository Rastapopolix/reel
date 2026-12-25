/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the main screen's turn (app_host.py; make test). Both strips of a frame are drawn from one turn (the loop
 * wheel's) even if the audio moves the bar on between them; drawn ahead by 3/4 of the time this 16th's frames take, as
 * the wheel turns (slowing to the bar line: never past it; still: not at all). */
#include <stdio.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
static int strips; static uint16_t pos_seen[2];
static uint16_t fb[240][240];
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
    for (uint32_t i = 0; i < w * h; i++) if (y + i / w < 240u && x + i % w < 240u) fb[y + i / w][x + i % w] = p[i];
    if (strips < 2) pos_seen[strips] = REC.pos_drawn;
    strips++;
    REC.pos = (uint16_t)(REC.pos + 3000u);             /* the audio, between the strips: the needle moves on */
}
static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms);

    /* a note plays at the capstan: its band at its roller's side facing it, on every reel, whichever is at the top */
    {   int top, s, there = 0, away = 0;
        sw_pal = 2; sw_theme();                         /* (the spools: SUNSET's; MOSAIC's rings: mosaic_test.c) */
        for (int i = 0; i < 200; i++) { fm1_ms += 17; app_frame(fm1_ms); }
        rl_clear(); for (s = 0; s < 6; s++) { rl_reel[s].len = (uint16_t)((13u + 3u * (uint32_t)s) * RL_TPB); rl_add((uint32_t)s, 5u * RL_TPB, RL_TPB, 60, 25); }
        for (top = 0; top < 6; top++) {
            knob[K_RL_RING] = (uint8_t)top; sw_groove = 1;
            for (int half = 0; half < 2; half++) {
                for (int i = 0; i < 90; i++) { for (s = 0; s < 6; s++) rl_ph[s] = 5.0f * RL_TPB + (half ? 0.5f * (float)rl_reel[s].len : 0.0f), rl_ph[s] -= rl_ph[s] >= (float)rl_reel[s].len ? (float)rl_reel[s].len : 0.0f; fm1_ms += 17; app_frame(fm1_ms); }
                for (s = 0; s < 6; s++) {
                    float a = 6.2831853f * ((float)(s - top) / 6.0f - 0.25f), d = 27.5f;
                    int x = (int)(REC_C + d * fm_cosf(a) + 0.5f), y = (int)(REC_C + d * fm_sinf(a) + 0.5f), n = 0;
                    for (int q = 0; q < 9; q++) n += fb[y - 1 + q / 3][x - 1 + q % 3] == dk_rgb(DK_TONE[0][DT_TICK], 0);
                    if (!half) there += n > 0; else away += n > 0;
                }
            }
        }
        {   int bad = 0;                                 /* along the belt at one speed, all the way round, never a jump */
            for (int rs = 10; rs <= 27; rs++) {
                dk_belt_t b; float x0, y0, x, y, tx, ty; int far = 0;
                dk_belt(&b, 120.0f, 0.5f, 0.8660254f, 70.0f, 31.0f, (float)rs); dk_at(&b, 0.0f, &x0, &y0, &tx, &ty);
                for (int i = 1; i <= 400; i++) {
                    float st = b.len / 400.0f, dx, dy, m, ex, ey;
                    dk_at(&b, i == 400 ? 0.0f : (float)i * st, &x, &y, &tx, &ty); dx = x - x0; dy = y - y0; m = fm_sqrtf(dx * dx + dy * dy);
                    if (m < 0.9f * st || m > 1.05f * st || dx * tx + dy * ty < 0.9f * m) bad++;
                    ex = x - 155.0f; ey = y - 120.0f - 70.0f * 0.8660254f; if (fm_sqrtf(ex * ex + ey * ey) > (float)rs + 2.5f) far++; x0 = x; y0 = y;
                }
                if (far < 40) bad++;                     /* (much of the way: off the spool) */
            }
            ok(!bad, "a note's band: along the whole belt at one speed"); if (bad) printf("  %d\n", bad); }
        sw_groove = 0; ok(there == 36 && !away, "each reel's note at the capstan as it plays, and only then");
        if (there != 36 || away) printf("  %d of 36, %d\n", there, away);
        rl_clear(); knob[K_RL_RING] = 0; sw_pal = 0; sw_theme(); }
    /* one turn for both strips */
    for (int i = 0; i < 200; i++) { fm1_ms += 17; app_frame(fm1_ms); }   /* (the power-on animation over) */
    strips = 0; REC.pos = 1234u; fm1_ms += 17; app_frame(fm1_ms);
    ok(strips >= 2 && pos_seen[0] == 1234u && pos_seen[1] == 1234u, "both strips drawn from the one turn, as the frame began");

    /* drawn ahead: frames in this 16th took 100 ms, the record turns half a bar a second: 75 ms ahead, 0.0375 bar */
    {   uint32_t st = 1234u >> 12, want = (uint32_t)(0.5f * 0.075f * 65536.0f);
        fr_seen[st] = 1; fr_q4[st] = 100u << 4;
        rv_run = 1; rv_v = 0.5f;
        strips = 0; REC.pos = 1234u; fm1_ms += 40; app_frame(fm1_ms);
        ok(strips >= 2 && pos_seen[0] == 1234u + want && pos_seen[1] == pos_seen[0], "turning: drawn 3/4 of the frame's time ahead, both strips");
        fr_seen[st] = 1; fr_q4[st] = 100u << 4;          /* (the frame above taught it 0 ms: the PC draws in no time) */
        rv_run = 2; rv_v = 0.5f; rv_a = 1.0f; rv_left = 0.01f;
        strips = 0; REC.pos = 1234u; fm1_ms += 40; app_frame(fm1_ms);
        ok(pos_seen[0] == 1234u + (uint32_t)(0.01f * 65536.0f), "slowing to the bar line: no further than it");
        rv_run = 0; rv_v = 0.0f;
        strips = 0; REC.pos = 1234u; fm1_ms += 40; app_frame(fm1_ms);
        ok(pos_seen[0] == 1234u, "still: where it is");
        ok(fr_q4[st] < (100u << 4), "a frame's time taught to its 16th"); }

    printf("record_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
