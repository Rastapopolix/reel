/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the FM-1's record screen (app/record.c) on the PC, driven by a demo's frame dump.
 *
 *   SW_VIS=1 build/render out                  (writes out/SCENE.vis beside out/SCENE.wav)
 *   make build/record_preview
 *   build/record_preview out/SCENE CHORD | ffmpeg -f rawvideo -pix_fmt rgb24 -s 720x720 -r 30 -i - \
 *       -i out/SCENE.wav -c:v libx264 -pix_fmt yuv420p -c:a aac -shortest out/SCENE.mp4
 *
 * Writes 720 x 720 RGB frames (the screen x 3) to stdout; with a third argument N, only frame N as a PPM. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include "fastmath.h"
#include "../tessera/firmware/src/mo_font.h"
#include "../app/record.c"

static const char *const NOTE[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "usage: record_preview out/SCENE CHORD [FRAME]\n"); return 2; }
    char path[512];
    snprintf(path, sizeof path, "%s.vis", argv[1]);
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); return 1; }
    int only = argc > 3 ? atoi(argv[3]) : -1;
    static Record R;
    static uint16_t px[240 * 240];
    static uint8_t rgb[720 * 720 * 3];
    const uint8_t ink[3] = {0xE8, 0xE0, 0xCC}, bg[3] = {8, 8, 8};
    float fr[16];
    int n = 0;
    rec_init();
    strcpy(R.label, "C"); strcat(R.label, argv[2]);
    strcpy(R.tempo, "110");
    strcpy(R.corner[0], "71%"); strcpy(R.corner2, "2 CORES");
    strcpy(R.corner[1], "VA"); strcpy(R.corner_tr2, "MULTI");
    strcpy(R.corner[2], "110BPM");
    strcpy(R.corner[3], "PLAY"); strcpy(R.corner_br2, getenv("SW_CLOCK") ? "USB CLOCK" : "");
    if (getenv("SW_MUTE")) R.muted = 2;
    R.view = -1;
    if (getenv("SW_LOOP")) {                    /* SW_LOOP=1: a loop's hits cut in; SW_LOOP=2: STEPS at place 5, REC armed */
        static const int H[5] = {2, 4, 10, 13, 14};
        static const char *RT[5] = {"C", "F", "", "", "G"};
        for (int i = 0; i < 5; i++) { R.hit[H[i]] = 1; strcpy(R.hroot[H[i]], RT[i]); }
        if (atoi(getenv("SW_LOOP")) == 2) { R.view = 4 * 4096 + 2048; R.cur_len = 2; }
        else { strcpy(R.corner[3], "REC"); R.corner_inv = 1; strcpy(R.corner_br2, "Q 1/16"); }
    }         /* SW_MUTE=1: line B muted on LINES */
    if (getenv("SW_KNOBS")) {                   /* SW_KNOBS=1: the DELAY page's dials in the corners (FEEDBACK turned) */
        static const char *L[4] = {"FDBK", "SEND", "TONE", "ROUT"}, *V[4] = {"60%", "50%", "2.3K", "CASCADE"};
        static const float F[4] = {0.55f, 0.5f, 0.52f, 0.0f};
        static const char *T[5] = {"DELAY", "TIME", "LINES", "DUB", "SPACE"};
        strcpy(R.k_tabs[4], T[4]);
        for (int j = 0; j < 4; j++) {
            float a = (-225.0f + 270.0f * F[j]) * 3.14159265f / 180.0f;
            strcpy(R.k_label[j], L[j]); strcpy(R.k_val[j], V[j]); strcpy(R.k_tabs[j], T[j]);
            R.k_list[j] = j == 3;
            R.kx[j] = (int8_t)lrintf(6.0f * cosf(a)); R.ky[j] = (int8_t)lrintf(6.0f * sinf(a));
        }
        R.knobs_on = 1; R.k_outline = getenv("SW_SOLID") == 0; R.k_mark = 1; R.k_tab_n = 5; R.k_tab_on = 0;
    }
    while (fread(fr, sizeof fr, 1, f) == 1) {
        float steps = fr[1] - 16.0f * (float)(int)(fr[1] / 16.0f);
        uint32_t pos = (uint32_t)(steps / 16.0f * 65536.0f) & 0xFFFFu;
        float e[4];
        for (int i = 0; i < 4; i++) e[i] = fr[2 + i] * fr[2 + i];
        rec_cut(&R, pos, e, 1, 1.0f);
        if (fr[6] > 0.5f) {
            rec_stab(&R, pos);
            int root = (int)fr[7];
            snprintf(R.label, sizeof R.label, "%s%s", NOTE[root % 12], argv[2]);
        }
        R.purge = fr[7] - (float)(int)fr[7] > 0.0005f;
        R.hold = fr[8] > 0.5f; R.rev = fr[12] > 0.5f;
        rec_wear(&R, 33);
        rec_strip(&R, px, 0, 120, 1, 0, (uint32_t)n);
        rec_strip(&R, px + 240 * 120, 120, 120, 1, 0, (uint32_t)n);
        if (only < 0 || n == only) {
            for (int y = 0; y < 720; y++)
                for (int x = 0; x < 720; x++)
                    memcpy(rgb + 3 * (y * 720 + x), px[(y / 3) * 240 + x / 3] ? ink : bg, 3);
            if (only >= 0) { printf("P6 720 720 255\n"); fwrite(rgb, sizeof rgb, 1, stdout); break; }
            fwrite(rgb, sizeof rgb, 1, stdout);
        }
        n++;
    }
    fclose(f);
    return 0;
}
