/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the guide's screens, taken from the firmware as it plays (app_host.py: its own main loop and audio on the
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
static void shot(const char *name)
{
    char n[512];
    FILE *f;
    snprintf(n, sizeof n, "%s/%s.ppm", dir, name);
    f = fopen(n, "wb");
    fprintf(f, "P6 240 240 255\n");
    for (uint32_t i = 0; i < 57600u; i++) { int on = swap16(fb[i]) == (sw_day ? SW_BLACK : SW_PAPER), l = on != sw_day; fputc(l ? 0xE8 : 8, f); fputc(l ? 0xE0 : 8, f); fputc(l ? 0xCC : 8, f); }
    fclose(f);
}
static void shot_rgb(const char *name)                  /* as drawn, every colour (the vinyl's third tone) */
{
    char n[512];
    FILE *f;
    snprintf(n, sizeof n, "%s/%s.ppm", dir, name);
    f = fopen(n, "wb");
    fprintf(f, "P6 240 240 255\n");
    for (uint32_t i = 0; i < 57600u; i++) { uint32_t c = swap16(fb[i]); fputc((int)((c >> 11) * 255u / 31u), f); fputc((int)(((c >> 5) & 63u) * 255u / 63u), f); fputc((int)((c & 31u) * 255u / 31u), f); }
    fclose(f);
}
/* (each scene: PATTERN SKANK, so PLAY stabs as the guide's pictures show; power-on is HAND) */
#define SCENE(...) do { if (!fork()) { fm1_ms = 1000u; app_boot_settings(); app_boot_storage(); app_boot_state(); run(40); knob[K_PATTERN] = PAT_SKANK; __VA_ARGS__; _exit(0); } wait(0); } while (0)
int main(int argc, char **argv)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    uint32_t i;
    dir = argv[1];
    for (i = 0; i < 3u; i++) if (mmap((void *)(uintptr_t)IO[i][0], IO[i][1], PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) return 2;
    nor = mmap(0, 0x100000, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    memset(nor, 0xFF, 0x100000);
    
    SCENE(press(SW_BTN_PLAY); run(9000); to(4); shot("screen-record");
          turn(1, 5); run(300); to(7); shot("screen-knobs");
          press(2); press(2); press(2); turn(2, -1); run(1500); to(10); shot("screen-lines"));
    SCENE(press(SW_BTN_TAP); to(2); key(7, 250); to(5); key(7, 120); to(10); key(12, 250); to(14); key(14, 200); run(3000);
          to(3); shot("screen-loop-rec");
          press(SW_BTN_TAP); press(SW_BTN_SEQ); run(200); turn(1, 2); press(SW_BTN_PLAY); run(3000); turn(3, 1); run(500); shot("screen-steps"));
    SCENE(for (i = 0; i < 3u; i++) pr_save(i); press(SW_BTN_PLAY); run(5000); press(SW_BTN_SAVE); turn(1, 1); run(500); to(9); shot("screen-presets"));
    SCENE(for (i = 0; i < 3u; i++) pr_save(i); press(SW_BTN_SAVE); turn(1, 1); run(200); knob[K_PR_SLOT] = 7; turn(1, 1); turn(1, -1); run(500); shot("screen-sounds"));
    SCENE(press(SW_BTN_PLAY); run(5000); press(7); turn(1, 4); turn(2, 1); run(300); to(5); shot("screen-perform"));
    SCENE(press(SW_BTN_PLAY); run(6000); press(2); turn(4, -3); turn(4, 1); press(2);   /* DELAY: TAPE; TIME */
          key(3, 60); run(2500); turn(1, 2); turn(2, -3); turn(1, -1); turn(2, 2); run(400); shot("screen-hold"));
    SCENE(press(SW_BTN_PLAY); run(5000); sw_page = PG_TIME; turn(1, 1); turn(3, 1); turn(2, -2); turn(1, 1); turn(4, 2); turn(2, 2);
          turn(1, 1); turn(3, -1); turn(1, -2); run(300); shot("screen-time"));
    SCENE(press(SW_BTN_PLAY); run(6000); fm1_in.buttons |= 4u; fm1_in.pressed |= 4u; run(500); fm1_in.enc_steps[0] += 1; run(100); shot("screen-pages");
          turn(2, 1); run(100); fm1_in.buttons = 0; run(100); sw_page = PG_DUB; fm1_in.buttons |= 2u; fm1_in.pressed |= 2u; run(50); turn(1, 1); run(100); shot("screen-help");
          fm1_in.buttons = 0; run(100); fm1_in.buttons = 1u << SW_BTN_SAVE; fm1_in.pressed |= 1u << SW_BTN_SAVE; run(700); shot("screen-save-held"));
    SCENE(press(SW_BTN_PLAY); run(3000); sw_page = PG_ABOUT; run(100); shot("screen-about"); turn(1, 1); run(100); shot("screen-about-code"); turn(1, -1); turn(1, -1); run(100); shot("screen-about-mark"));
    SCENE(sw_day = 1; sw_theme(); press(SW_BTN_PLAY); run(9000); to(4); shot("screen-day"));
    SCENE(knob[K_DR_BANK] = 3; knob[K_DR_DENS] = 14; press(SW_BTN_PLAY); press(10); run(9000); to(4); shot("screen-drums"));
    SCENE(knob[K_DR_BANK] = 3; knob[K_DR_DENS] = 14; knob[K_FEEDBACK] = 40; press(SW_BTN_PLAY); press(10); press(10); press(10); press(10); run(4000);
          turn(1, 1); turn(2, 14); turn(4, 6); run(5000); turn(2, 1); run(300); to(4); shot("screen-sends"));
    SCENE(press(SW_BTN_PLAY); run(4000); sw_page = PG_MIDIOUT; turn(1, 1); turn(2, 2); run(300); to(4); shot("screen-midiout"));
    SCENE(knob[K_BS_LEVEL] = 12; knob[K_BS_MOVE] = 12; knob[K_BS_DENS] = 13; press(SW_BTN_PLAY); run(9000); sw_page = PG_BASS; turn(2, 1); run(300); to(4); shot("screen-bass"));
    SCENE(sw_vinyl = 1; sw_theme(); press(SW_BTN_PLAY); run(9000); to(4); shot_rgb("screen-vinyl"));
    SCENE(sw_vinyl = 2; sw_theme(); press(SW_BTN_PLAY); run(9000); to(4); shot_rgb("screen-vinyl-bottle"));
    SCENE(sw_vinyl = 3; sw_theme(); press(SW_BTN_PLAY); run(9000); to(4); shot_rgb("screen-vinyl-dubblue"));
    return 0;
}
