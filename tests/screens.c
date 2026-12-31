/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the guide's screens, taken from the firmware as it plays (app_host.py: its own main loop and audio on the
 * PC). make screens. Only the load in the corner is set by hand (the PC has no FM-1's timing): 71 %, two cores. */
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
extern int fork(void); extern void _exit(int);
extern void *memcpy(void *, const void *, unsigned);
static uint8_t *nor;
static uint16_t fb[240 * 240];
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t off) { memset(nor + off, 0xFF, 4096); return 0; }
int sim_prog(uint32_t off, const uint8_t *p, uint32_t n) { while (n--) nor[off++] &= *p++; return 0; }
int sim_read(uint32_t off, uint8_t *p, uint32_t n) { memcpy(p, nor + off, n); return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
    for (uint32_t r = 0; r < h; r++) for (uint32_t c = 0; c < w; c++) fb[(y + r) * 240u + x + c] = p[r * w + c];
}
static void run(uint32_t ms)                            /* the main loop and the audio, side by side */
{
    static int32_t out[2 * BLOCK];
    static float owed;
    uint32_t end = fm1_ms + ms;
    while ((int32_t)(end - fm1_ms) > 0) {
        uint32_t t = fm1_ms;
        sw_cores = 2; sw_cpu_q8 = sw_cpu_peak_q8 = 182u;
        app_frame(fm1_ms);
        for (owed += (float)(fm1_ms - t) * 44.1f; owed >= (float)BLOCK; owed -= (float)BLOCK) app_audio_block(out, BLOCK, 0);
    }
}
static void press(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; run(40); fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; run(16); }
static void turn(uint32_t kn, int by) { fm1_in.enc_steps[kn + 1u] += by; run(16); }
static void key(uint32_t k, uint32_t ms) { fm1_in.notes |= 1u << k; fm1_in.notes_pressed |= 1u << k; run(ms); fm1_in.notes &= ~(1u << k); run(16); }
static void to(uint32_t step) { while (sw_step_now() != step) run(16); }
static const char *dir;
static int day;                                         /* a second run, "day": the same scenes in DAY, for the site by day */
static void shot(const char *name)                      /* as drawn, every colour (the deck's tapes) */
{
    char n[512];
    FILE *f;
    snprintf(n, sizeof n, "%s/%s.ppm", dir, name);
    f = fopen(n, "wb");
    fprintf(f, "P6 240 240 255\n");
    for (uint32_t i = 0; i < 57600u; i++) { uint32_t c = swap16(fb[i]); fputc((int)((c >> 11) * 255u / 31u), f); fputc((int)(((c >> 5) & 63u) * 255u / 63u), f); fputc((int)((c & 31u) * 255u / 31u), f); }
    fclose(f);
}
static void hero(const char *name)                       /* the deck without its corners' dials: the project page's picture (Theo 2026-12-25) */
{
    REC.map_on = REC.knobs_on = 0;
    for (int i = 0; i < 57600; i++) fb[i] = swap16(ux.bg);
    for (int y = 0; y < 240; y += 120) rec_strip(&REC, fb + y * 240, y, 120, swap16(ux.theme), swap16(ux.bg), sw_frames);
    shot(name);
}
/* (each scene from power-on) */
#define SCENE(...) do { if (!fork()) { fm1_ms = 1000u; app_boot_settings(); app_boot_storage(); app_boot_state(); run(40); if (day) { sw_day = 1; sw_theme(); } __VA_ARGS__; _exit(0); } wait(0); } while (0)
static void demo(uint32_t reels)                        /* reels with four notes each, their own lengths */
{
    static const uint8_t NT[6][4] = {{60, 67, 63, 70}, {55, 62, 58, 63}, {72, 70, 67, 75}, {48, 55, 51, 60}, {63, 67, 74, 70}, {51, 58, 60, 67}};
    for (uint32_t r = 0; r < reels; r++) { rl_reel[r].len = (uint16_t)(RL_LEN[r] * RL_TPB); for (uint32_t k = 0; k < 4u; k++) (void)rl_add(r, k * rl_reel[r].len / 4u + (k * 37u + r * 13u) % 40u, 3u * RL_TPB, NT[r][k], 20); }
}
static void hold(uint32_t b, int on) { if (on) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; } else { fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; } run(16); }
int main(int argc, char **argv)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    uint32_t i;
    dir = argv[1]; day = argc > 2;
    if (day) { sw_day = 1; sw_theme(); }                /* (the power-on, drawn without a scene) */
    for (i = 0; i < 3u; i++) if (mmap((void *)(uintptr_t)IO[i][0], IO[i][1], PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) return 2;
    nor = mmap(0, 0x100000, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    memset(nor, 0xFF, 0x100000);
    
    SCENE(demo(6); press(SW_BTN_PLAY); run(9000); shot("screen-deck"); hero("hero");
          sw_page = PG_REEL; turn(1, 1); turn(1, -1); fm1_in.enc_steps[1] += 1; run(266); shot("screen-ring");
          run(2500); press(SW_BTN_PLAY); run(800); turn(2, 9); run(400); shot("screen-head");
          sw_page = PG_REEL2; turn(2, 4); run(300); shot("screen-reel2");
          sw_page = PG_REEL3; turn(3, 4); turn(4, 2); run(300); shot("screen-reel3");
          sw_page = PG_REELARP; turn(1, 2); run(300); shot("screen-reelarp"); turn(1, -2);
          sw_page = PG_VOICE; turn(1, 5); run(300); shot("screen-voice");
          sw_page = PG_AUTO; turn(1, 1); turn(2, 1); run(300); shot("screen-auto");
          sw_page = PG_AUTO2; turn(1, 1); run(300); shot("screen-auto2");
          sw_page = PG_MIXAD; turn(2, 3); run(300); shot("screen-mixad"));
    SCENE(demo(6); rl_reel[1].age = 30000; rl_reel[3].age = 58000; rl_reel[5].flags = RLF_FROZEN; rl_reel[5].age = 20000;
          press(SW_BTN_PLAY); run(9000); shot("screen-worn"));
    SCENE(demo(6); { uint32_t j; rl_reel[0].lay = 6u; for (j = 0; j < rl_reel[0].n; j++) rl_note[j].age = (uint16_t)(RL_SPENT * (rl_reel[0].n - 1u - j) / rl_reel[0].n); rl_reel[0].flags |= RLF_FROZEN; }
          press(SW_BTN_PLAY); run(4000); rl_reel[0].flags &= (uint8_t)~RLF_FROZEN; sw_page = PG_LAYERS; turn(1, 1); turn(1, -1); run(300); shot("screen-layers"));
    SCENE(demo(6); knob[K_TEMPO] = 30; run(40); press(SW_BTN_PLAY); run(9000); sw_page = PG_MEET; turn(1, 8); run(300); shot("screen-meet"));
    SCENE(demo(3); run(100); sw_page = PG_REEL; turn(1, 3); run(800); press(SW_BTN_TAP); run(3000); key(9, 600); run(1500); key(14, 900); run(1200); shot("screen-rec"));
    {   static uint16_t b[240 * 240];
        for (int y = 0; y < 240; y += 120) boot_strip(b + y * 240, y, 120, 0, 0, 1500u);
        memcpy(fb, b, sizeof fb); shot("screen-boot"); }
    SCENE(demo(6); knob[K_RL_RING] = 1; run(40); knob[K_RL_SOUND] = RS_DRUMS; knob[K_DR_BANK] = 3; knob[K_DR_X] = 14; run(100); press(SW_BTN_PLAY); run(5000); sw_page = PG_DRUMS; turn(1, 1); turn(1, -1); run(200); shot("screen-drums"));
    SCENE(demo(4); sw_page = PG_PULSE; run(40); press(SW_BTN_TAP); to(2); key(7, 250); to(5); key(7, 120); to(10); key(12, 250); to(14); key(14, 200); run(3000);
          to(3); shot("screen-loop-rec");
          press(SW_BTN_TAP); sw_page = PG_STEPS; run(200); press(SW_BTN_PLAY); run(3000); turn(1, 2); turn(3, 1); run(500); shot("screen-steps"));
    SCENE(demo(5); for (i = 0; i < 3u; i++) pr_save(i); press(SW_BTN_PLAY); run(5000); press(SW_BTN_SAVE); turn(1, 1); run(500); shot("screen-presets"));
    SCENE(demo(5); press(SW_BTN_PLAY); run(5000); press(7); turn(1, 3); turn(2, 1); run(300); shot("screen-perform"));
    SCENE(demo(6); press(SW_BTN_PLAY); run(6000); hold(PB_ID[PB_SEQ], 1); run(500); fm1_in.enc_steps[0] += 1; run(100); shot("screen-pages");
          hold(PB_ID[PB_SEQ], 0); run(100); sw_page = PG_ECHO; hold(SW_BTN_OCTUP, 1); run(50); turn(2, 1); run(100); shot("screen-help"));
    SCENE(demo(6); press(SW_BTN_PLAY); run(3000); sw_page = PG_ABOUT; run(100); shot("screen-about"); turn(1, 1); mon_midi(&mon_min, 0x90, 48, 100); mon_midi(&mon_mout, 0x91, 60, 96); mon_line(mon_out, "output[1].volts=0.583", 21); mon_line(mon_in, "change(1,1)", 11); run(100); shot("screen-monitor"); mon_min = mon_mout = 0; mon_out[0] = mon_in[0] = 0; turn(1, 1); run(100); shot("screen-about-code"); turn(1, -1); turn(1, -1); turn(1, -1); run(100); shot("screen-about-mark"));
    SCENE(demo(6); run(100); sw_day = 1; sw_theme(); press(SW_BTN_PLAY); run(9000); shot("screen-day"); hero("hero-day"));
    SCENE(demo(6); knob[K_RL_RING] = 2; sw_pal = 1; sw_theme(); press(SW_BTN_PLAY); run(9000); shot("screen-mono"));
    SCENE(demo(6); sw_pal = 2; sw_theme(); press(SW_BTN_PLAY); run(9000); shot("screen-sunset"));
    SCENE(demo(6); sw_pal = 3; sw_theme(); press(SW_BTN_PLAY); run(9000); shot("screen-ocean"));
    SCENE(demo(6); press(SW_BTN_PLAY); run(4000); sw_page = PG_MIDIOUT; turn(1, 1); turn(2, 1); run(300); shot("screen-midiout"));
    SCENE(demo(6); press(SW_BTN_PLAY); uh_crow = 1; knob[K_CR_1] = CO_REEL; knob[K_CR_2] = CO_REEL + 7u; knob[K_CR_3] = CO_REEL + 22u; knob[K_CR_4] = CO_SWAY; run(4000); sw_page = PG_CROW; turn(1, 1); turn(1, -1); sw_turned = 0; run(300); shot("screen-crow"));
    SCENE(demo(6); press(SW_BTN_PLAY); uh_crow = 1; run(4000); sw_page = PG_JF; turn(1, 1); sw_turned = 0; run(300); shot("screen-jf"));
    return 0;
}
