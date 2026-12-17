/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the drums (app_host.py; make test). Off at power-on; with a BANK they play on PLAY's groove, every voice
 * of TECHNO's middle at a high DENSITY; KIT's shape moves a
 * voice's pitch and decay; the drum pages carry the bar's hits for the spokes, the other pages none. */
#include <stdio.h>
#include <math.h>
#include <sys/mman.h>
uint32_t sim_room=0x40000u;
int sim_erase(uint32_t o){return 0;} int sim_prog(uint32_t o,const uint8_t*p,uint32_t n){return 0;}
int sim_read(uint32_t o,uint8_t*p,uint32_t n){for(uint32_t i=0;i<n;i++)p[i]=0xFF;return 0;}
void sim_blit(uint32_t x,uint32_t y,uint32_t w,uint32_t h,const uint16_t*p){}
static int fails, checks;
static void ok(int c, const char *what){checks++; if(!c){fails++; printf("FAIL %s\n", what);}}
static uint32_t heard;                                   /* the voices that sounded (bits) */
static void run(float sec){static int32_t o[2*BLOCK];int b=sec*44100/BLOCK;for(int i=0;i<b;i++){if(i%23==0){fm1_ms+=17;app_frame(fm1_ms);}app_audio_block(o,BLOCK,0);
 for(int k=0;k<4;k++)if(E.drums.v[k].on)heard|=1u<<k;}}
int main(void){static const uint32_t IO[][2]={{0x10000u,0x60000u},{0x1C00000u,0x80000u},{0x1EE0000u,0x10000u}};
 for(int i=0;i<3;i++)mmap((void*)(uintptr_t)IO[i][0],IO[i][1],3,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED,-1,0);
 fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
 ok(knob[K_DR_BANK] == 0, "BANK OFF at power-on");
 sw_groove = 1; sw_restart = 1; run(4);
 ok(!heard, "no drums at power-on");
 knob[K_DR_BANK] = 3; knob[K_DR_DENS] = 20; heard = 0; run(4);
 ok((heard & 7u) == 7u, "TECHNO at full DENSITY: kick, snare and hats");
 knob[K_DR_DENS] = 0; heard = 0; run(2);
 ok(!(heard & ~1u), "DENSITY 0: at most the strongest hits");
 knob[K_DR_DENS] = 14; knob[K_KICK] = 0; run(0.2f); float t0 = E.drums.p[0].tune, d0 = E.drums.p[0].decay;
 knob[K_KICK] = 20; run(0.2f); float t1 = E.drums.p[0].tune, d1 = E.drums.p[0].decay;
 ok(t0 > 0.0f && t1 < 0.0f && d1 > 3.0f * d0, "KIT: KICK from tight (higher, shorter) to deep (lower, longer)");
 {  /* SNARE: a choice of sounds, all short (Theo: snappy, clicky; wood block to rim, one snare) */
    int all = 1; float hz[SN_TYPES];
    for (int t = 0; t < SN_TYPES; t++) {
        knob[K_SNARE] = (uint8_t)t; app_frame(fm1_ms += 17); ok(E.drums.sn == t, "SNARE: the knob picks the sound");
        static Drums S; drums_init(&S); S.sn = t; drums_hit(&S, DR_SNARE, 1.0f); int n = 0;
        while (S.v[DR_SNARE].on && n < 44100) { float l[BLOCK] = {0}, r[BLOCK] = {0}; drums_block(&S, l, r, BLOCK); n += BLOCK; }
        all &= n < (t == SN_SNARE ? 0.16f : 0.11f) * 44100; hz[t] = S.v[DR_SNARE].dp;
    }
    ok(all, "SNARE: every sound short (the snare under 0.16 s, the rest under 0.11 s)");
    ok(hz[SN_BLOCK] != hz[SN_WOOD] && hz[SN_RIM] != hz[SN_SNARE], "SNARE: different sounds");
 }
 sw_page = PG_DRUMS; run(0.1f); uint32_t any = 0; for (int s = 0; s < 16; s++) any |= REC.dhit[s];
 ok(REC.drums_on && (any & 1u), "the DRUMS page: the bar's hits for the spokes");
 sw_page = PG_CHORD; run(0.1f); ok(!REC.drums_on, "the other pages: no spokes");
 printf("drums_test: %d checks, %d failed\n", checks, fails);
 return fails != 0;
}
