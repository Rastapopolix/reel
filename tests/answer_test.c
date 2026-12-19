/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: ANSWER, the note delay (app_host.py; make test). OFF at power-on: nothing comes back. On: each stab comes
 * back REPEATS times, ANSWER's time apart on the 16ths, each softer by FADE, moved by CHANGE; the repeats are never
 * heard again (no runaway); the groove's stabs come back too; OFF again: none left waiting. */
#include <stdio.h>
#include <math.h>
#include <sys/mman.h>
uint32_t sim_room=0x40000u;
int sim_erase(uint32_t o){return 0;} int sim_prog(uint32_t o,const uint8_t*p,uint32_t n){return 0;}
int sim_read(uint32_t o,uint8_t*p,uint32_t n){for(uint32_t i=0;i<n;i++)p[i]=0xFF;return 0;}
void sim_blit(uint32_t x,uint32_t y,uint32_t w,uint32_t h,const uint16_t*p){}
static int fails, checks;
static void ok(int c, const char *what){checks++; if(!c){fails++; printf("FAIL %s\n", what);}}
/* the 16ths stabbed, and each one's root and velocity, as an_tick plays them */
static uint32_t t16[64], root[64], nst; static float vel[64];
static float newest_vel(void) { float m = 0; for (int i = 0; i < (int)(sizeof E.chord.v / sizeof E.chord.v[0]); i++) if (E.chord.v[i].on && E.chord.v[i].chord == E.chord.chord_id && E.chord.v[i].vel > m) m = E.chord.v[i].vel; return m; }
static void atick(void) { int was = E.chord.chord_id; an_tick(); if (E.chord.chord_id != was && nst < 64u) { t16[nst] = an.t; root[nst] = (uint32_t)E.chord.root; vel[nst] = newest_vel(); nst++; } }
static void ticks(uint32_t n) { while (n--) atick(); }
static void reset(void) { an.n = 0; an.rel = 0; nst = 0; }

int main(void){static const uint32_t IO[][2]={{0x10000u,0x60000u},{0x1C00000u,0x80000u},{0x1EE0000u,0x10000u}};
 for(int i=0;i<3;i++)mmap((void*)(uintptr_t)IO[i][0],IO[i][1],3,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED,-1,0);
 fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
 ok(knob[K_AN_MODE] == 0, "power-on: ANSWER OFF");
 { char v[16]; sw_val_text(K_AN_MODE, v); ok(!strcmp(v, "OFF"), "OFF reads OFF"); }
 reset(); an_hear(48, 100, 0); ticks(40); ok(nst == 0, "OFF: nothing comes back");

 /* 1/8 (two 16ths), three repeats, SAME, FADE 6 */
 knob[K_AN_MODE] = 2; knob[K_AN_SPACE] = 2; knob[K_AN_VARY] = AN_SAME; knob[K_AN_FADE] = 6; app_frame(fm1_ms); sw_apply();
 { char v[16]; sw_val_text(K_AN_MODE, v); ok(!strcmp(v, "1/8"), "1/8"); sw_val_text(K_AN_SPACE, v); ok(!strcmp(v, "3 X"), "3 X"); }
 reset(); uint32_t t0 = an.t; an_hear(48, 100, 0); ticks(20);
 ok(nst == 3, "three repeats");
 ok(nst == 3 && t16[0] == t0 + 2 && t16[1] == t0 + 4 && t16[2] == t0 + 6, "an eighth apart, on the 16ths");
 ok(nst == 3 && root[0] == root[1] && root[1] == root[2], "SAME: the same root");
 ok(nst == 3 && vel[0] > vel[1] && vel[1] > vel[2], "each softer");
 ok(an.n == 0, "none left waiting");

 /* FADE 0: as loud each time; CHANGE 5TH: up a fifth, back, up; 4TH: a fourth */
 knob[K_AN_FADE] = 0; knob[K_AN_VARY] = AN_FIFTH; app_frame(fm1_ms); sw_apply();
 reset(); an_hear(48, 100, 0); ticks(20);
 ok(nst == 3 && fabsf(vel[0] - vel[2]) < 1e-4f, "FADE 0: no fading");
 ok(nst == 3 && root[0] == root[1] + 7 && root[2] == root[0], "5TH: up a fifth, back, up");
 knob[K_AN_VARY] = AN_FOURTH; app_frame(fm1_ms); sw_apply();
 reset(); an_hear(48, 100, 0); ticks(20);
 ok(nst == 3 && root[0] == root[1] + 5 && root[2] == root[0], "4TH: up a fourth, back, up");
 knob[K_AN_VARY] = AN_OCT; app_frame(fm1_ms); sw_apply();
 reset(); an_hear(48, 100, 0); ticks(20);
 ok(nst == 3 && root[0] == root[1] + 12 && root[2] == root[0], "OCTAVE: up, back, up");

 /* the repeats aren't heard again: eight repeats, a full FADE, nothing past them */
 knob[K_AN_VARY] = AN_SAME; knob[K_AN_SPACE] = 7; knob[K_AN_MODE] = 1; app_frame(fm1_ms); sw_apply();
 reset(); an_hear(48, 127, 0); ticks(64);
 ok(nst == 8, "eight repeats, then none (no runaway)");
 knob[K_AN_FADE] = 20; app_frame(fm1_ms); sw_apply();
 reset(); an_hear(48, 127, 0); ticks(64);
 ok(nst < 3, "FADE at the top: gone after a repeat or two");

 /* a hold heard sets the repeats' length (up to the time apart) */
 knob[K_AN_FADE] = 6; knob[K_AN_SPACE] = 1; knob[K_AN_MODE] = 4; app_frame(fm1_ms); sw_apply();   /* 1/4 */
 reset(); an_hear(48, 100, 0); ticks(3); an_release();
 ok(an.n == 2 && an.q[0].hold == 3 && an.q[1].hold == 3, "held three 16ths: each repeat three");
 ticks(20);

 /* the groove's stabs come back too */
 for (uint32_t p = 0; p < PATTERNS; p++) if (!strcmp(PAT_NAME[p], "SKANK")) knob[K_PATTERN] = (uint8_t)p;
 sw_groove = 1; sw_restart = 1;
 { static int32_t o[2 * BLOCK]; for (int i = 0; i < 400; i++) { if (i % 23 == 0) { fm1_ms += 17; app_frame(fm1_ms); } app_audio_block(o, BLOCK, 0); } }
 ok(an.id > 3u, "the groove's stabs are heard");
 sw_groove = 0;

 /* OFF while some wait: they go */
 reset(); an_hear(48, 100, 0); ok(an.n == 2, "two waiting");
 knob[K_AN_MODE] = 0; app_frame(fm1_ms); sw_apply(); ticks(1); ok(an.n == 0 && !an.rel, "OFF: none left");
 printf("answer_test: %d checks, %d failed\n", checks, fails);
 return fails != 0;
}
