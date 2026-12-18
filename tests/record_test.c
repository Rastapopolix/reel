/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the record's drawing (app_host.py; make test). The dust list (rec_dust.h) is every place rec_dust() gives
 * anything, no more; the dust pass's 3 x 3 search finds every pixel a speck covers, at every turn of the record (the
 * long way: every pixel of the disc against every speck); and both strips of a frame are drawn from one turn even if
 * the audio moves the needle between them; drawn ahead by 3/4 of the time this 16th's frames take, as the record turns
 * (slowing to the bar line: never past it; still: not at all). */
#include <stdio.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
static int strips; static uint16_t pos_seen[2];
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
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

    /* the list: exactly the places with dust */
    {   static uint8_t in[128][1024];
        int extra = 0, missing = 0, sorted = 1;
        for (int i = 0; i < REC_DUSTN; i++) {
            in[REC_DUSTL[i][0]][REC_DUSTL[i][1]] = 1;
            if (i && REC_DUSTL[i][0] < REC_DUSTL[i - 1][0]) sorted = 0;
        }
        for (uint32_t r = 0; r < 128u; r++) for (uint32_t a = 0; a < 1024u; a++) {
            int d = rec_dust(a, r) != 0;
            missing += d && !in[r][a]; extra += !d && in[r][a];
        }
        ok(!missing && !extra, "the dust list: every place rec_dust() gives anything, and only those");
        ok(sorted && REC_DUSTN > 100, "by radius, a few hundred places"); }

    /* the 3 x 3 search: at each of the 1024 turns, every pixel a speck covers is within it */
    {   int lost = 0, covered = 0;
        for (uint32_t rot4 = 0; rot4 < 1024u; rot4++) {
            for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) {
                int o, th; uint32_t r2, a, rr;
                rec_geo(x, y, &o, &th);
                r2 = rec_r2[o];
                if (r2 > 2u * REC_DISC || !(rec_ring[r2] & 0x20)) continue;
                rr = r2 >> 1; a = (rot4 - ((uint32_t)th >> 1)) & 1023u;
                if (!rec_dust(a, rr)) continue;
                {   /* the pass's guess for that speck, as rec_strip makes it */
                    uint32_t t = (rot4 - a) & 1023u;
                    float ph = (float)(2u * t + 1u) * (6.2831853f / 2048.0f), rad = (float)rr + 0.5f;
                    int cx = REC_C + (int)fm_floorf(rad * fm_sinf(ph)), cy = REC_C + (int)fm_floorf(-rad * fm_cosf(ph));
                    covered++;
                    if (x < cx - 1 || x > cx + 1 || y < cy - 1 || y > cy + 1) lost++;
                }
            }
        }
        printf("  (%d speck pixels over 1024 turns, %d outside the search)\n", covered, lost);
        ok(covered > 100000 && !lost, "the dust pass's 3 x 3: every speck's pixels, at every turn"); }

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
