/* PROBE (not part of make test): where the audio's time goes across a bar with PLAY on, by the 16th. Build and run:
 *   python3 tests/app_host.py tools/catch_probe.c build/catch_probe; ./build/catch_probe 0 db   (0: SKANK; d drums, b bass)
 * Wall time on the PC is unreliable (denormals); for instructions a 16th, run it under callgrind (each 16th is dumped):
 *   valgrind --tool=callgrind --collect-atstart=no ./build/catch_probe 0 db short */
#include <stdio.h>
#include <time.h>
#include <valgrind/callgrind.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static double now_ns(void) { struct timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return t.tv_sec * 1e9 + t.tv_nsec; }
static double au_ns[16], fr_ns[16]; static uint32_t au_n[16], fr_n[16], lab_n[16], voices_max[16];
static char tex_was[24];
int main(int argc, char **argv)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
    knob[K_PATTERN] = argc > 1 ? (uint8_t)(argv[1][0] - '0') : 0;   /* 0 SKANK */
    if (argc > 2) {
        int d = 0, b = 0; for (char *c = argv[2]; *c; c++) { d |= *c == 'd'; b |= *c == 'b'; }
        if (d) { knob[K_DR_BANK] = 1; knob[K_DR_DENS] = 20; }
        if (b) { knob[K_BS_LEVEL] = 12; knob[K_BS_DENS] = 20; }
        if (argv[2][0] == 'x') sw_master = 1024;   /* (chord muted below) */
    }
    for (int i = 0; i < 300; i++) { fm1_ms += 17; app_frame(fm1_ms); }   /* (power-on animation over) */
    sw_groove = 1; sw_restart = 1;
    static int32_t o[2 * BLOCK];
    uint32_t blocks = 0, bars0 = 0;
    int warm = 1;
    while (1) {
        uint32_t st = sw_step;
        static uint32_t st_was = 99;
        if (!warm && st != st_was) { char nm[16] = "s00"; nm[1] = (char)('0' + (st_was % 100u) / 10u); nm[2] = (char)('0' + st_was % 10u); if (st_was < 16u) CALLGRIND_DUMP_STATS_AT(nm); else CALLGRIND_ZERO_STATS; st_was = st; }
        double t0 = now_ns();
        if (!warm) CALLGRIND_TOGGLE_COLLECT;
        app_audio_block(o, BLOCK, 0);
        if (!warm) CALLGRIND_TOGGLE_COLLECT;
        double t1 = now_ns();
        if (!warm) {
            au_ns[st] += t1 - t0; au_n[st]++;
            uint32_t v = 0;
            for (int k = 0; k < (int)(sizeof E.chord.v / sizeof E.chord.v[0]); k++) v += E.chord.v[k].on != 0;
            if (v > voices_max[st]) voices_max[st] = v;
        }
        if (++blocks % 23u == 0u) {                     /* a frame every ~33 ms of audio */
            uint32_t fs = (uint32_t)REC.pos >> 12;
            for (int q = 0; q < 24; q++) tex_was[q] = rec_tex_for[q];
            fm1_ms += 33;
            double a = now_ns();
            app_frame(fm1_ms);
            double b = now_ns();
            if (!warm) {
                fr_ns[fs] += b - a; fr_n[fs]++;
                { int d = 0; for (int q = 0; q < 24; q++) d |= tex_was[q] != rec_tex_for[q]; lab_n[fs] += d; }
            }
        }
        if (warm && sw_bars == 2u) { warm = 0; bars0 = sw_bars; }
        if (!warm && sw_bars >= bars0 + (argc > 3 ? 8u : 40u)) break;
    }
    printf("16th  audio us/block  voices  frame us  label remade (40 bars)\n");
    for (int s = 0; s < 16; s++)
        printf("%3d   %8.1f        %3u   %8.1f   %u\n", s + 1, au_ns[s] / au_n[s] / 1e3, voices_max[s],
               fr_n[s] ? fr_ns[s] / fr_n[s] / 1e3 : 0.0, lab_n[s]);
    return 0;
}
