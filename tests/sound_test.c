/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the sound's levels, through the firmware's own settings and audio (app_host.py; make test): silent when nothing
 * sounds, the echoes of a groove left alone by the delay's safety net, a howl held near the groove's level. */
#include <stdio.h>
#include <math.h>
#include <sys/mman.h>
#include <sys/wait.h>
extern int fork(void); extern void _exit(int);
static uint8_t nor[0x100000];
uint32_t sim_room=0x40000u;
int sim_erase(uint32_t o){return 0;} int sim_prog(uint32_t o,const uint8_t*p,uint32_t n){return 0;}
int sim_read(uint32_t o,uint8_t*p,uint32_t n){for(uint32_t i=0;i<n;i++)p[i]=0xFF;return 0;}
void sim_blit(uint32_t x,uint32_t y,uint32_t w,uint32_t h,const uint16_t*p){}
static float ming;
static int fails;
static float run(float sec){static int32_t o[2*BLOCK];double s=0;long n=0;int b=sec*44100/BLOCK;for(int i=0;i<b;i++){if(i%23==0){app_frame(fm1_ms);sw_frame_ms=fm1_ms;}app_audio_block(o,BLOCK,0);for(int j=0;j<2*BLOCK;j++){double v=o[j]/32767.0;s+=v*v;n++;}for(int j=0;j<4;j++)if(E.delay.ease[j]<ming)ming=E.delay.ease[j];}return 10*log10(s/n+1e-12);}
/* (Reel: Soft Wax's SKANK groove is gone; the same offbeat stabs from a one-bar loop) */
static void skank(void) { for (int i = 0; i < (int)LP_MAX; i++) { lp_root[i] = (uint8_t)(i % 4 == 2 ? 60 : 0); lp_len[i] = 1; lp_vel[i] = 100; } knob[K_PATTERN] = PAT_LOOP; knob[K_LP_BARS] = 0; }
int main(void){static const uint32_t IO[][2]={{0x10000u,0x60000u},{0x1C00000u,0x80000u},{0x1EE0000u,0x10000u}};
 for(int i=0;i<3;i++)mmap((void*)(uintptr_t)IO[i][0],IO[i][1],3,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED,-1,0);

 static const struct { const char *n; int fb, tone, reso, drv, route, filt, ch, eng, send, howl; } T[] = {
  {"as at power-on", 30, 22, 8, 10, 0, 0, 1, 0, 25, 0}, {"FM, 70 %", 35, 28, 8, 6, 0, 0, 1, 1, 25, 0},
  {"CROSS, 70 %", 35, 28, 8, 6, 3, 0, 1, 0, 35, 0}, {"DIGITAL, 60 %", 30, 22, 8, 10, 0, 0, 2, 0, 25, 0},
  {"PHASE, as at power-on", 30, 22, 8, 10, 0, 0, 1, 3, 25, 0}, {"RESON, as at power-on", 30, 22, 8, 10, 0, 0, 1, 4, 25, 0},
  {"WAVE, as at power-on", 30, 22, 8, 10, 0, 0, 1, 5, 25, 0}, {"howl: WAVE", 55, 30, 20, 10, 0, 0, 1, 5, 25, 1},
  {"howl: RESON", 55, 30, 20, 10, 0, 0, 1, 4, 25, 1},
  {"howl: TAPE", 50, 22, 20, 10, 0, 0, 1, 0, 25, 1}, {"howl: 110 %, no drive", 55, 34, 20, 0, 0, 0, 2, 0, 25, 1},
  {"howl: CROSS", 55, 30, 20, 10, 3, 0, 1, 0, 25, 1}, {"howl: CASCADE", 55, 30, 20, 0, 2, 0, 1, 0, 25, 1},
  {"howl: DUAL", 55, 30, 20, 0, 1, 0, 0, 0, 25, 1},
  {"ADRIFT, 70 %", 35, 28, 8, 6, 5, 0, 1, 0, 35, 0}, {"howl: ADRIFT", 55, 30, 20, 10, 5, 0, 1, 0, 25, 1}, {"howl: ORGAN, full send", 55, 30, 20, 0, 0, 0, 0, 2, 50, 1}};
 for (unsigned t = 0; t < sizeof T / sizeof *T; t++) {
  int st;
  fflush(stdout);
  if (!fork()) {
   fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024; skank();   /* SKANK: the groove's stabs (power-on: HAND) */
   knob[K_FEEDBACK] = T[t].fb; knob[K_ECHO_TONE] = T[t].tone; knob[K_FB_RESO] = T[t].reso; knob[K_FB_DRIVE] = T[t].drv;
   knob[K_ROUTE] = T[t].route; knob[K_FB_FILTER] = T[t].filt; knob[K_CHARACTER] = T[t].ch; knob[K_ENGINE] = T[t].eng; knob[K_SEND] = T[t].send;
   ming = 1; run(2); float idle = run(1);
   sw_groove = 1; sw_restart = 1; run(4); float g = run(8), eased = ming;
   if (T[t].howl) run(20);
   sw_groove = 0; ev_put(EV_RELEASE, 0); run(T[t].howl ? 38 : 28); float end = run(2);
   int ok = idle < -110 && (T[t].howl ? end < -12 : end < -110 && eased > 0.999f);
   printf("%s  %-24s idle %6.1f  groove %6.1f  long after %6.1f dB\n", ok ? "ok  " : "FAIL", T[t].n, idle, g, end);
   fflush(stdout); _exit(!ok);
  }
  wait(&st); fails += st != 0;
 }
 return fails != 0;
}
