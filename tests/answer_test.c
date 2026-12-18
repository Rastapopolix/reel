/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: ANSWER's FADE turned while it answers (app_host.py; make test). On NEVER the answers keep coming; FADE then
 * turned to 16X, 1X, or below what was already played, must never play a stab louder than one at full velocity (the
 * count once wrapped: a blast). And FADE's count, once played, ends the answers. */
#include <stdio.h>
#include <math.h>
#include <sys/mman.h>
uint32_t sim_room=0x40000u;
int sim_erase(uint32_t o){return 0;} int sim_prog(uint32_t o,const uint8_t*p,uint32_t n){return 0;}
int sim_read(uint32_t o,uint8_t*p,uint32_t n){for(uint32_t i=0;i<n;i++)p[i]=0xFF;return 0;}
void sim_blit(uint32_t x,uint32_t y,uint32_t w,uint32_t h,const uint16_t*p){}
static int fails, checks;
static void ok(int c, const char *what){checks++; if(!c){fails++; printf("FAIL %s\n", what);}}
static float vmax; static double rms_s; static long rms_n;
static void run(float sec){static int32_t o[2*BLOCK];int b=sec*44100/BLOCK;for(int i=0;i<b;i++){if(i%23==0){app_frame(fm1_ms);sw_frame_ms=fm1_ms;}app_audio_block(o,BLOCK,0);
 for(int j=0;j<2*BLOCK;j++){double v=o[j]/32767.0;rms_s+=v*v;rms_n++;}for(int v=0;v<(int)(sizeof E.chord.v/sizeof E.chord.v[0]);v++)if(E.chord.v[v].vel>vmax)vmax=E.chord.v[v].vel;}}
static double rms(void){double r=10*log10(rms_s/(rms_n?rms_n:1)+1e-12);rms_s=0;rms_n=0;return r;}
static void phrase(void){an_hear(48,100);run(0.15f);an_release();run(0.3f);an_hear(53,100);run(0.15f);an_release();}
int main(void){static const uint32_t IO[][2]={{0x10000u,0x60000u},{0x1C00000u,0x80000u},{0x1EE0000u,0x10000u}};
 for(int i=0;i<3;i++)mmap((void*)(uintptr_t)IO[i][0],IO[i][1],3,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED,-1,0);
 fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024; knob[K_PATTERN] = PAT_SKANK;   /* SKANK: the groove's stabs (power-on: HAND) */
 const uint8_t NEVER = K_MAX[K_AN_FADE];
 static const struct { const char *n; uint8_t to; } T[] = {{"NEVER to 16X", 15}, {"NEVER to 1X", 0}, {"16X to 2X after 8", 1}};
 knob[K_AN_MODE] = AN_PLAYED; knob[K_AN_SPACE] = 2; knob[K_AN_VARY] = 0;
 sw_groove = 1; sw_restart = 1; run(1);
 for (unsigned t = 0; t < sizeof T / sizeof *T; t++) {
  char w[80];
  knob[K_AN_FADE] = t == 2 ? 15 : NEVER; run(0.1f);
  phrase(); run(t == 2 ? 20 : 45);                              /* ~ 8 answers at 16X; ~ 35 on NEVER */
  ok(an.ans > (t == 2 ? 4u : 16u), "answers played before FADE turned");
  rms(); vmax = 0;
  knob[K_AN_FADE] = T[t].to; run(12);
  double r = rms();
  printf("%-20s answers since %2u  loudest stab vel %.2f  output %.1f dB\n", T[t].n, (unsigned)an.ans, vmax, r);
  snprintf(w, sizeof w, "%s: no stab past full velocity", T[t].n); ok(vmax <= 1.0f, w);
  snprintf(w, sizeof w, "%s: output not a blast", T[t].n); ok(r < -10.0, w);
  run(30);
  snprintf(w, sizeof w, "%s: FADE's count played, the answers end", T[t].n); ok(an.phase == AN_IDLE, w);
 }
 printf("answer_test: %d checks, %d failed\n", checks, fails);
 return fails != 0;
}
