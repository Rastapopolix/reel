/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the built-in sounds (app_host.py; make test). Each loads from PRESETS (A .. J after the seven slots) and plays
 * PLAY's groove near the power-on sound's level, with no clipping, the delay's safety net left alone, and silence
 * again once let go; SAVE never writes one. An argument: a WAV of each goes to that folder (to listen to). */
#include <stdio.h>
#include <math.h>
#include <sys/mman.h>
#include <sys/wait.h>
extern int fork(void); extern void _exit(int);
uint32_t sim_room = 0x40000u;
static int writes;
int sim_erase(uint32_t o) { writes++; return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { writes++; return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static float ming, peak;
static FILE *wav;
static float run(float sec)
{
    static int32_t o[2 * BLOCK];
    double s = 0; long n = 0;
    int b = sec * 44100 / BLOCK;
    for (int i = 0; i < b; i++) {
        if (i % 23 == 0) { fm1_ms += 17; app_frame(fm1_ms); sw_frame_ms = fm1_ms; }
        app_audio_block(o, BLOCK, 0);
        for (int j = 0; j < 2 * BLOCK; j++) {
            double v = o[j] / 32767.0; s += v * v; n++;
            if (fabs(v) > peak) peak = (float)fabs(v);
            if (wav) { int x = o[j] > 32767 ? 32767 : o[j] < -32768 ? -32768 : o[j]; int16_t h = (int16_t)x; fwrite(&h, 2, 1, wav); }
        }
        for (int j = 0; j < 4; j++) if (E.delay.ease[j] < ming) ming = E.delay.ease[j];
    }
    return 10 * log10(s / n + 1e-12);
}
static void wav_head(FILE *f, uint32_t bytes)
{
    uint32_t h[11] = {0x46464952u, 36u + bytes, 0x45564157u, 0x20746D66u, 16u, 0x00020001u, 44100u, 44100u * 4u, 0x00100004u, 0x61746164u, bytes};
    fwrite(h, 4, 11, f);
}
int main(int argc, char **argv)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    int fails = 0, checks = 0;
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    checks++; if ((sizeof SOUNDS / sizeof SOUNDS[0]) != 10u) { fails++; printf("FAIL ten sounds (%u)\n", (unsigned)(sizeof SOUNDS / sizeof SOUNDS[0])); }
    for (unsigned t = 0; t < (sizeof SOUNDS / sizeof SOUNDS[0]); t++) {
        int st;
        fflush(stdout);
        if (!fork()) {
            int bad = 0;
            char nm[200];
            fm1_ms = 1000; app_boot_settings(); app_boot_state(); app_frame(fm1_ms); sw_master = 1024;
            knob[K_PR_SLOT] = (uint8_t)(7u + t); app_frame(fm1_ms += 17);
            sw_val_text(K_PR_SLOT, nm);
            if (nm[0] != (char)('A' + t)) { bad = 1; printf("FAIL %s: SLOT reads %s\n", SOUNDS[t].name, nm); }
            knob[K_PR_LOAD] = 1; app_frame(fm1_ms += 300);
            if (knob[K_ENGINE] != SOUNDS[t].eng || pr_msg != PM_LOADED) { bad = 1; printf("FAIL %s: not loaded\n", SOUNDS[t].name); }
            writes = 0; knob[K_PR_SAVE] = 1; app_frame(fm1_ms += 300); knob[K_PR_SAVE] = 1; app_frame(fm1_ms += 300);
            if (writes) { bad = 1; printf("FAIL %s: SAVE wrote\n", SOUNDS[t].name); }
            if (argc > 1) { snprintf(nm, sizeof nm, "%s/%c-%s.wav", argv[1], 'a' + t, SOUNDS[t].name); wav = fopen(nm, "wb"); wav_head(wav, 0); }
            ming = 1; peak = 0;
            /* (Reel: the sounds no longer bring a groove: each one's old rhythm from a one-bar loop, SKANK's offbeats or
             * SPARSE's one late stab) */
            {   static const uint8_t SPARSE_ONE[10] = {0, 0, 1, 0, 1, 0, 0, 0, 1, 1};   /* GLASS, VOCAL, WASH, ADRIFT */
                for (int i = 0; i < (int)LP_MAX; i++) {
                    int on = SPARSE_ONE[t % 10] ? i % 16 == 14 : i % 4 == 2;
                    lp_root[i] = (uint8_t)(on ? 60 : 0); lp_len[i] = 1; lp_vel[i] = 100;
                }
            }
            knob[K_PATTERN] = PAT_LOOP; knob[K_LP_BARS] = 0; app_frame(fm1_ms += 17);
            sw_groove = 1; sw_restart = 1; run(4); float g = run(8);
            sw_groove = 0; ev_put(EV_RELEASE, 0); run(26); float end = run(2);
            if (wav) { long b = ftell(wav) - 44; fseek(wav, 0, SEEK_SET); wav_head(wav, (uint32_t)b); fclose(wav); }
            bad |= g < (t == 3 ? -33.0f : -27.0f) || g > -15.0f || peak > 0.98f || ming < 0.999f || end > -80.0f;   /* (SKANK: its drums and bass gone, a little quieter) */
            printf("%s %c %-9s groove %6.1f dB  peak %5.2f  net %.3f  after %6.1f dB\n", bad ? "FAIL" : "ok  ", 'A' + t, SOUNDS[t].name, g, peak, ming, end);
            fflush(stdout); _exit(bad);
        }
        wait(&st);
        checks++; fails += st != 0;
    }
    printf("sounds_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
