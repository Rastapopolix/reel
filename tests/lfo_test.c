/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: MOVE / MOVE 2's destinations on the echoes, the reverb and RESO (app_host.py; make test). Each, at full
 * depth over the groove: it reaches what it names (chord_prep's value for engine_post swings +-1), the others stay
 * still, finite, no blast */
#include <stdio.h>
#include <math.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; } int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }
static double lo_db, hi_db, all; static int bad;
static void run(float sec)   /* the level in 50 ms windows: its lowest and highest */
{
    static int32_t o[2 * BLOCK]; int b = (int)(sec * 44100 / BLOCK); double s = 0; int w = 0, per = (int)(0.05f * 44100 / BLOCK);
    lo_db = 1e9; hi_db = -1e9; all = 0;
    for (int i = 0; i < b; i++) {
        if (i % 23 == 0) { fm1_ms += 17; app_frame(fm1_ms); }
        app_audio_block(o, BLOCK, 0);
        for (int j = 0; j < 2 * BLOCK; j++) { double v = o[j] / 32767.0; if (v != v) bad = 1; s += v * v; all = fmax(all, fabs(v)); }
        if (++w == per) { double d = 10 * log10(s / (per * 2 * BLOCK) + 1e-12); if (i > b / 4) { lo_db = fmin(lo_db, d); hi_db = fmax(hi_db, d); } s = 0; w = 0; }
    }
}
int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024; knob[K_PATTERN] = PAT_SKANK;   /* SKANK: the groove's stabs (power-on: HAND) */
    static const char *const N[] = {"E SEND", "E FDBK", "E CUT", "E RESO", "REVERB", "RESO"};
    knob[K_REVERB] = 8; knob[K_LFO_RATE] = 18; sw_groove = 1; sw_restart = 1;
    knob[K_LFO_DEPTH] = 0; run(6); double base = hi_db - lo_db;
    printf("no LFO: swing %.1f dB\n", base);
    for (int d = LD_SEND; d <= LD_RESO; d++) {
        char w[80];
        knob[K_LFO_DEST] = (uint8_t)d; knob[K_LFO_DEPTH] = 20; run(6);
        printf("%-7s swing %.1f dB, peak %.2f, %s\n", N[d - LD_SEND], hi_db - lo_db, all, sw_knob_name(K_LFO_DEST));
        snprintf(w, sizeof w, "%s: finite, no blast", N[d - LD_SEND]); ok(!bad && all < 1.0, w);
        if (d != LD_RESO) {
            float mn = 9, mx = -9, other = 0;
            for (int k = 0; k < 3000; k++) {
                static int32_t o[2 * BLOCK]; app_audio_block(o, BLOCK, 0); if (k % 23 == 0) { fm1_ms += 17; app_frame(fm1_ms); }
                const ChordBlock *b = &E.chord.blk; float v[5] = {b->send_lfo, b->fb_lfo, b->ecut_lfo, b->ereso_lfo, b->rev_lfo};
                mn = fminf(mn, v[d - LD_SEND]); mx = fmaxf(mx, v[d - LD_SEND]);
                for (int q = 0; q < 5; q++) if (q != d - LD_SEND) other = fmaxf(other, fabsf(v[q]));
            }
            snprintf(w, sizeof w, "%s: reaches it, +-1", N[d - LD_SEND]); ok(mn < -0.9f && mx > 0.9f && other == 0.0f, w);
        }
        { char v[16]; sw_val_text(K_LFO_DEST, v); snprintf(w, sizeof w, "%s: its name", N[d - LD_SEND]); ok(!strcmp(v, N[d - LD_SEND]), w); }
    }
    /* ATTACK and RELEASE: the amp envelope's times swing x 1/4 .. x 4 with the LFO, the others untouched */
    for (int d = LD_ATTACK; d <= LD_RELEASE; d++) {
        static const char *const M[2] = {"ATTACK", "RELEASE"};
        char w[80], v[16];
        float lo = 1e9f, hi = 0, base_ai, base_rc;
        knob[K_ATTACK] = 8; knob[K_RELEASE] = 8;   /* (mid times: none at a floor) */
        knob[K_LFO_DEPTH] = 0; knob[K_LFO_DEST] = (uint8_t)d; run(0.3f);
        base_ai = E.chord.blk.ai; base_rc = E.chord.blk.rc;
        knob[K_LFO_DEPTH] = 20; run(0.3f);
        for (int k = 0; k < 3000; k++) {
            static int32_t o[2 * BLOCK]; app_audio_block(o, BLOCK, 0); if (k % 23 == 0) { fm1_ms += 17; app_frame(fm1_ms); }
            float x = d == LD_ATTACK ? base_ai / E.chord.blk.ai : base_rc / E.chord.blk.rc;   /* the time's ratio (tc: about 1 / the time) */
            lo = fminf(lo, x); hi = fmaxf(hi, x);
            if (d == LD_ATTACK) ok(E.chord.blk.rc == base_rc || base_rc == 0.0f, "ATTACK: RELEASE untouched");
        }
        printf("%-7s time x %.2f .. x %.2f\n", M[d - LD_ATTACK], lo, hi);
        snprintf(w, sizeof w, "%s: its time from about x 1/4 to x 4", M[d - LD_ATTACK]); ok(lo < 0.3f && lo > 0.2f && hi > 3.5f && hi < 4.1f, w);
        run(2); snprintf(w, sizeof w, "%s: finite, no blast", M[d - LD_ATTACK]); ok(!bad && all < 1.0, w);
        sw_val_text(K_LFO_DEST, v); snprintf(w, sizeof w, "%s: its name", M[d - LD_ATTACK]); ok(!strcmp(v, M[d - LD_ATTACK]), w);
    }
    printf("lfo_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
