/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: USB IN (app_host.py; make test). The computer's audio, as it waits in the platform's playback ring, goes
 * into the echoes at SEND and the reverb at REVERB, its lows cut at LOW CUT; DRY is what the platform mixes in itself.
 * Nothing when the computer isn't playing. The ring is filled here as the USB service would, and moved on as ua_audio. */
#include <stdio.h>
#include <math.h>
#include <sys/mman.h>
uint32_t sim_room=0x40000u;
int sim_erase(uint32_t o){return 0;} int sim_prog(uint32_t o,const uint8_t*p,uint32_t n){return 0;}
int sim_read(uint32_t o,uint8_t*p,uint32_t n){for(uint32_t i=0;i<n;i++)p[i]=0xFF;return 0;}
void sim_blit(uint32_t x,uint32_t y,uint32_t w,uint32_t h,const uint16_t*p){}
static int fails, checks;
static void ok(int c, const char *what){checks++; if(!c){fails++; printf("FAIL %s\n", what);} else printf("ok   %s\n", what);}
static double ph;
static int playing;
static double run(float sec)                             /* the output's RMS over the last half */
{
    static int32_t o[2 * 64];
    int b = (int)(sec * 44100 / 64); double e = 0; long n = 0;
    for (int i = 0; i < b; i++) {
        if (i % 23 == 0) { fm1_ms += 17; app_frame(fm1_ms); }
        if (playing) while (ua.pw - ua.pr < 512u) {      /* the computer: a 196 Hz tone, half scale, then silence */
            uint32_t p = (ua.pw & 1023u) * 2u;
            int16_t s = (int16_t)(playing == 1 ? 16384.0 * sin(ph) : 0.0); ph += 2 * M_PI * 196 / 44100;
            ua.play[p] = ua.play[p + 1u] = s; ua.pw++;
        }
        app_audio_block(o, 64, 0);
        if (playing) ua.pr += 64u;
        if (i > b / 2) for (int j = 0; j < 128; j++) { e += (double)o[j] * o[j]; n++; }
    }
    return sqrt(e / n) / 32768.0;
}
int main(void){static const uint32_t IO[][2]={{0x10000u,0x60000u},{0x1C00000u,0x80000u},{0x1EE0000u,0x10000u}};
 for(int i=0;i<3;i++)mmap((void*)(uintptr_t)IO[i][0],IO[i][1],3,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED,-1,0);
 fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
 ok(knob[K_IN_SEND] == 10 && knob[K_IN_DRY] == 20 && app_audio_usb_q12() == 4096u, "power-on: SEND 50 %, DRY 100 % (the platform's mix)");
 double quiet = run(1.0f);
 usb.up = 1; usb.config = 1; ua.play_alt = 1; ua.play_ready = 1; playing = 1;
 double sent = run(2.0f);
 ok(sent > 10 * quiet + 0.001, "the computer's audio comes back in the echoes");
 printf("     silence %.5f, USB into the echoes %.5f\n", quiet, sent);
 playing = 2; run(0.3f); playing = 1;
 knob[K_IN_SEND] = 0; knob[K_IN_REV] = 0; app_frame(fm1_ms += 17); E.delay.purge = 1; run(1.0f);
 double off = run(1.0f);
 ok(off < sent / 10, "SEND and REVERB 0: none of it in the echoes");
 knob[K_IN_REV] = 20; app_frame(fm1_ms += 17); double rev = run(1.5f);
 ok(rev > 3 * off, "REVERB: into the reverb");
 knob[K_IN_REV] = 0; knob[K_IN_SEND] = 20; knob[K_IN_CUT] = 20; app_frame(fm1_ms += 17);
 ok(E.in_hp > 0.1f, "LOW CUT: the filter set");
 E.delay.purge = 1; run(0.5f); double cut = run(1.5f);
 knob[K_IN_CUT] = 0; app_frame(fm1_ms += 17); E.delay.purge = 1; run(0.5f); double full = run(1.5f);
 ok(cut < full / 2, "LOW CUT 1.6 kHz: a 196 Hz tone mostly gone from the echoes");
 printf("     LOW CUT: %.5f, OFF: %.5f\n", cut, full);
 ua.play_ready = 0; E.delay.purge = 1; run(1.5f); double idle = run(1.0f);
 ok(idle < full / 20, "the computer not playing (ring not ready): nothing taken");
 char v[16]; knob[K_IN_CUT] = 4; app_frame(fm1_ms += 17); sw_val_text(K_IN_CUT, v); printf("     LOW CUT 4: %s\n", v); ok(v[0] == 0x35 && v[1] == 0x37 && v[2] == 0x48, "LOW CUT reads in Hz");
 printf("usbin_test: %d checks, %d failed\n", checks, fails);
 return fails != 0;
}
