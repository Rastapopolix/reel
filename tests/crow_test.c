/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: crow (GLO > CROW, JF; app/crow.c), the test the crow: every line it is sent, taken a packet at a time as TIMER5
 * does. Nothing while all is OFF; the outputs; Just Friends, a voice a reel; STOP, a mute, crow pulled out and back;
 * the settings kept as MIDI's are. */
#include <stdio.h>
#include <math.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }

extern double atof(const char *);
extern char *strstr(const char *, const char *), *strchr(const char *, int);
static char got[400000]; static uint32_t gn, packets, big, split, depth;   /* what crow was sent since clr() */
static void clr(void) { gn = 0; got[0] = 0; }
static void take(void)
{
    uint8_t b[64]; uint32_t n;
    if (cr_qw - cr_qr > depth) depth = cr_qw - cr_qr;
    mo_r = mo_w;
    while ((n = crow_take(b, 64))) {
        packets++; if (n > 64) big++; if (b[n - 1] != '\n') split++;
        if (gn + n < sizeof got) { memcpy(got + gn, b, n); gn += n; got[gn] = 0; }
    }
}
static uint32_t cnt(const char *s) { uint32_t n = 0; for (const char *p = got; (p = strstr(p, s)); p += strlen(s)) n++; return n; }
static const char *at(const char *s) { return strstr(got, s); }
static void block(void) { static int32_t o[2 * BLOCK]; app_audio_block(o, BLOCK, 0); take(); }
static uint32_t blocks;
static void frame(void) { fm1_ms += 17; app_frame(fm1_ms); }
static void run(float sec) { int b = (int)(sec * 44100 / BLOCK); for (int i = 0; i < b; i++) { if (blocks++ % 11u == 0u) frame(); block(); } }
static void off(void) { for (int k = K_CR_1; k <= K_JF; k++) knob[k] = 0; }
int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    int i; char v[16]; const char *a, *b;
    for (i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
    ok(!knob[K_CR_1] && !knob[K_CR_4] && !knob[K_JF], "power-on: all OFF");
    /* the tape: A: C4 at 0 for a beat, a loop of 4 beats; B: E4 at beat 1, 4 beats */
    rl_clear(); knob[K_TEMPO] = 80; knob[K_RL_RING] = 0; frame();   /* 120 BPM: a beat 0.5 s */
    rl_reel[0].len = 4u * RL_TPB; rl_reel[1].len = 4u * RL_TPB; rl_add(0, 0, RL_TPB, 60, 25); rl_add(1, RL_TPB, RL_TPB, 64, 25);
    frame();
    uh_crow = 1; sw_groove = 1; run(4.0f); ok(!gn, "crow there, all OFF: nothing sent"); sw_groove = 0; run(0.5f);
    uh_crow = 0; knob[K_CR_1] = CO_SWAY; knob[K_JF] = 1; run(0.5f); ok(!gn, "no crow: nothing");
    uh_crow = 1; run(0.5f); ok(!strncmp(got, "crow.reset()\n", 13), "crow found with an output set: reset first");
    ok(at("ii.pullup(true) ii.jf.mode(1)\n") && cnt("mode(") == 1u, "JF's synth mode, once");
    off(); clr(); run(0.2f); ok(at("ii.jf.play_voice(0,0,0) ii.jf.mode(0)\n") && at("output[1].volts=0\n"), "OFF: every voice let go, its mode back; the output 0 V"); clr(); run(1.0f); ok(!gn, "then nothing");
    /* JF */
    knob[K_JF] = 1; clr(); run(0.02f); sw_groove = 1; run(0.23f); ok(at("ii.jf.mode(1)\n") && !at("play_voice("), "JF just on, the reels already turning: nothing to it for 0.3 s");
    run(0.15f); ok(cnt("ii.jf.play_voice(1,1,") == 1u && !at("play_voice(1,1,0)"), "then the note still sounding, once"); sw_groove = 0; run(0.2f);
    knob[K_JF] = 0; run(0.1f); knob[K_JF] = 1; clr(); run(0.02f); sw_groove = 1; run(0.15f); sw_groove = 0; run(0.5f); ok(at("ii.jf.mode(1)\n") && !at("play_voice("), "a note over before that: never sent, nor its end");
    clr(); sw_groove = 1; run(1.9f);
    a = at("ii.jf.play_voice(1,1,"); b = at("ii.jf.play_voice(1,1,0)"); ok(a && b && a < b && cnt("play_voice(1,") == 2u, "reel A: voice 1, C4 1 V; let go at its end");
    ok(at("ii.jf.play_voice(2,1.333,") && cnt("play_voice(2,") == 2u, "reel B: voice 2, E4 1.333 V");
    sw_groove = 0; run(0.2f); knob[K_JF_HOLD] = 1; frame(); clr(); sw_groove = 1; run(1.9f); ok(cnt("play_voice(1,") == 1u && !at(",0)"), "PLUCK: no note's end");
    sw_groove = 0; run(0.2f); knob[K_JF_HOLD] = 0; knob[K_JF_TR] = 12; frame(); clr(); sw_groove = 1; run(0.2f); ok(at("play_voice(1,0,") != 0, "JF TRANSPOSE -12: an octave down");
    clr(); sw_groove = 0; run(0.1f); ok(at("ii.jf.play_voice(1,0,0)") != 0, "STOP: let go"); knob[K_JF_TR] = 24;
    knob[K_JF_LEV] = 0; frame(); clr(); sw_groove = 1; run(0.2f); ok(!at("play_voice"), "JF LEVEL OFF: none"); sw_groove = 0; run(0.1f); knob[K_JF_LEV] = 20;
    frame(); clr(); sw_groove = 1; run(0.2f); rl_mute = 1; run(0.1f); ok(at("ii.jf.play_voice(1,1,0)") != 0, "MUTE: let go"); rl_mute = 0; sw_groove = 0; run(0.1f);
    /* the outputs */
    off(); knob[K_CR_1] = CO_GATE; knob[K_CR_2] = CO_PITCH; run(0.2f);
    knob[K_CR_1] = CO_REEL + 7u; knob[K_CR_2] = CO_REEL + 2u; knob[K_CR_3] = CO_REEL + 14u; knob[K_CR_4] = CO_REEL + 21u + 2u; run(0.3f);
    sw_val_text(K_CR_1, v); ok(!strcmp(v, "GATE"), "GATE: the top reel's"); sw_val_text(K_CR_2, v); ok(!strcmp(v, "PITCH B"), "PITCH B");
    sw_val_text(K_CR_3, v); ok(!strcmp(v, "TRIG"), "TRIG"); sw_val_text(K_CR_4, v); ok(!strcmp(v, "ROUND B"), "ROUND B"); ok(cnt("output[2].volts=1.333\n") == 1u, "PITCH B: reel B's last note, at once");
    clr(); sw_groove = 1; run(3.9f);
    ok(cnt("output[1].volts=5\n") == 2u && cnt("output[1].volts=0\n") == 2u, "GATE: up and down at each note of the top reel");
    ok(!at("output[2].volts=") , "PITCH B: the same note again, not sent again");
    ok(cnt("output[3](pulse(0.01,5))\n") == 2u, "TRIG: a pulse at each"); ok(cnt("output[4](pulse(0.01,5))\n") == 1u, "ROUND: as the reel comes round");
    knob[K_RL_RING] = 1; run(0.3f); clr(); run(2.0f); ok(cnt("output[1].volts=5\n") == 1u, "another reel at the top: GATE is its"); knob[K_RL_RING] = 0;
    sw_groove = 0; run(0.2f); knob[K_CR_1] = CO_REEL + 7u + 1u; knob[K_CR_2] = CO_REEL + 1u; rl_reel[0].speed = 0; frame(); run(0.1f); clr(); sw_groove = 1; run(0.2f);
    a = at("output[2].volts=0\n"); b = at("output[1].volts=5"); ok(a && b && a < b, "HALF speed: an octave down; the pitch before its gate"); rl_reel[0].speed = RL_SPEED0;
    sw_groove = 0; run(0.2f); knob[K_CR_1] = CO_CLOCK; knob[K_CR_2] = CO_BEAT; knob[K_CR_3] = CO_START; knob[K_CR_4] = CO_SWAY; knob[K_SW_DEPTH] = 20; knob[K_SW_RATE] = 20; run(0.2f);
    ok(!cnt("output[1](") && !cnt("output[2]("), "stopped: no clock"); clr(); sw_groove = 1; run(3.99f);
    ok(cnt("output[1](") >= 31u && cnt("output[1](") <= 33u, "CLOCK: a pulse a 16th"); ok(cnt("output[2](") >= 7u && cnt("output[2](") <= 9u, "BEAT: a pulse a beat"); ok(cnt("output[3](") == 1u, "START: one");
    ok(cnt("output[4].volts=") > 100u && cnt("output[4].volts=") < 260u, "SWAY: 60 a second at most");
    { int hi = 0; for (a = got; (a = strstr(a, "output[4].volts=")); a += 16) { double x = atof(a + 16); if (x > 5.0 || x < -5.0) hi = 99; if (x > 4.5) hi |= 1; if (x < -4.5) hi |= 2; } run(20.0f);
      for (a = got; (a = strstr(a, "output[4].volts=")); a += 16) { double x = atof(a + 16); if (x > 5.0 || x < -5.0) hi = 99; if (x > 4.5) hi |= 1; if (x < -4.5) hi |= 2; } ok(hi == 3, "SWAY: -5 .. 5 V, no more"); }
    /* pulled out and back */
    uh_crow = 0; run(0.3f); clr(); run(0.5f); ok(!gn, "pulled out: nothing"); uh_crow = 1; run(0.2f); ok(!strncmp(got, "crow.reset()\n", 13) && at("output[4].slew=0.02"), "back: reset, and all of it again");
    /* the most there is: six reels of fast notes, every output, JF */
    knob[K_JF] = 1; knob[K_CR_1] = CO_REEL + 1u; knob[K_CR_2] = CO_REEL + 8u; knob[K_CR_3] = CO_CLOCK; rl_clear(); knob[K_TEMPO] = 200;
    for (i = 0; i < 6; i++) { rl_reel[i].len = 3u * RL_TPB; for (int k = 0; k < 12; k++) rl_add((uint32_t)i, (uint32_t)k * RL_TPB / 4u, RL_TPB / 5u, 48u + (uint32_t)(i + k), 25u); }
    sw_groove = 0; run(0.3f); depth = packets = 0; sw_groove = 1; clr(); run(10.0f); sw_groove = 0; run(0.5f);
    { static double last[7]; int bad = 0; for (a = got; (a = strstr(a, "play_voice(")); a++) { int vo = a[11] - '0'; const char *c = strchr(a + 13, ','); if (vo < 1 || vo > 6 || !c) { bad++; continue; } last[vo] = atof(c + 1); }
      for (i = 1; i <= 6; i++) bad += last[i] != 0.0; ok(!bad, "after STOP every voice was let go, whatever was dropped"); }
    printf("  the busiest: %.1f KB/s, %u packets/s, queue %u of %u B\n", gn / 10.5 / 1024, packets / 11u, depth, (unsigned)sizeof cr_q);
    ok(depth < sizeof cr_q - 60u && !big && !split, "the queue never full; whole lines, 64 bytes a packet at most");
    /* chords: one reel alone, each note a voice of its own; W/ on four voices, gated or plucked */
    off(); knob[K_JF] = 0; run(0.3f); rl_clear(); knob[K_TEMPO] = 80; knob[K_RL_RING] = 0; frame();
    rl_reel[0].len = rl_reel[1].len = 4u * RL_TPB; for (i = 0; i < 4; i++) rl_add(0, 0, RL_TPB, 60u + 3u * (uint32_t)i, 25); rl_add(1, 2u * RL_TPB, RL_TPB, 72, 25);
    knob[K_JF] = CV_TOP; knob[K_WS] = CV_REELS; frame(); clr(); run(0.4f);
    ok(at("ii.jf.mode(1)\n") && at("ii.pullup(true) ii.wsyn.ar_mode(0)\n"), "JF and W/ on: their modes, W/ gated");
    clr(); sw_groove = 1; run(0.4f); ok(cnt("ii.jf.play_voice(") == 4u && cnt("ii.wsyn.play_voice(") == 4u && !at(",0)"), "a chord on one reel: four voices of each");
    ok(at("ii.wsyn.play_voice(1,1,") && at("ii.wsyn.play_voice(2,1.25,") && at("ii.wsyn.play_voice(3,1.5,") && at("ii.wsyn.play_voice(4,1.75,"), "every note of it, 1 V an octave");
    clr(); run(0.4f); ok(cnt("ii.jf.play_voice(") == 4u && cnt(",0)") == 8u, "all let go at its end"); clr(); run(0.4f); ok(cnt("ii.wsyn.play_voice(") == 1u && !at("ii.jf"), "TOP: only the reel at the top on JF; REELS: the other on W/ too");
    sw_groove = 0; run(0.3f); knob[K_JF] = CV_A + 1; knob[K_WS_HOLD] = 1; knob[K_WS_TR] = 36; frame(); clr(); run(0.2f); ok(at("ii.wsyn.play_voice(3,0,0) ii.wsyn.play_voice(4,0,0)\n") && at("ii.wsyn.ar_mode(1)\n"), "PLUCK: W/ let go, then its AR mode");
    clr(); sw_groove = 1; run(1.9f); ok(cnt("ii.jf.play_voice(") == 2u && at("ii.jf.play_voice(") && at(",2,") && at("ii.wsyn.play_voice(") && at(",3,") && !strstr(at("ii.wsyn"), "wsyn.play_voice(1,2,0)"), "REEL B on JF; W/ an octave up");
    sw_val_text(K_JF, v); ok(!strcmp(v, "REEL B"), "REEL B"); sw_val_text(K_WS, v); ok(!strcmp(v, "REELS"), "REELS");
    sw_groove = 0; run(0.2f); knob[K_WS] = 0; frame(); clr(); run(0.2f); ok(at("ii.wsyn.play_voice(1,0,0)") && !at("ar_mode"), "W/ OFF: let go"); knob[K_JF] = 0; knob[K_WS_HOLD] = 0; knob[K_WS_TR] = 24; run(0.2f);
    /* more notes than voices: whatever happened, nothing left held */
    knob[K_WS] = CV_REELS; knob[K_JF] = CV_TOP; rl_clear(); knob[K_TEMPO] = 200; for (i = 0; i < 6; i++) { rl_reel[i].len = 3u * RL_TPB; for (int k = 0; k < 14; k++) rl_add((uint32_t)i, (uint32_t)k * 5u, 30, 40u + (uint32_t)(3 * i + k), 25u); }
    run(0.3f); depth = 0; clr(); sw_groove = 1; run(8.0f); sw_groove = 0; run(1.0f);
    { static double last[2][7]; int bad = 0, m; for (m = 0; m < 2; m++) { const char *w = m ? "ii.wsyn.play_voice(" : "ii.jf.play_voice("; size_t wl = strlen(w); for (a = got; (a = strstr(a, w)); a += wl) { int vo = a[wl] - '0'; const char *c = strchr(a + wl + 2, ','); if (vo < 1 || vo > (m ? 4 : 6) || !c) { bad++; continue; } last[m][vo] = atof(c + 1); } for (i = 1; i < 7; i++) bad += last[m][i] != 0.0; }
      ok(!bad, "after STOP every voice of both was let go"); ok(depth < sizeof cr_q - 60u && !split && !big, "and the queue never full"); printf("  JF and W/ flat out: queue %u of %u B\n", depth, (unsigned)sizeof cr_q); }
    /* the inputs */
    knob[K_JF] = knob[K_WS] = 0; run(0.3f); clr();
    { static const char IN[] = "^^stream(1,2.5)\n\r^^stream(2,0.1)\n\rhello\n\r^^stream(1,"; uint32_t e; for (e = 5; CI_T[e - 5] != K_FEEDBACK; e++) {}
      knob[K_CI_1] = (uint8_t)e; knob[K_CI_2] = 2; run(0.1f); ok(at("input[1].mode('stream',0.02)\n") && at("input[2].mode('stream',0.02)\n"), "CROW IN: the inputs streaming");
      knob[K_FEEDBACK] = 0; sw_turned = K_RL_ATT + 1; crow_in((const uint8_t *)IN, sizeof IN - 1); run(0.1f); ok(knob[K_FEEDBACK] == 24, "2.5 V: half of FEEDBACK's range"); ok(sw_turned == K_RL_ATT + 1, "and the screen stays on the knob in hand");
      crow_in((const uint8_t *)"5.0)\n\r", 6); run(0.1f); ok(knob[K_FEEDBACK] == 48, "a line in two pieces: 5 V, all of it");
      ok(!(rl_reel[0].flags & RLF_FROZEN), "FREEZE: not yet"); crow_in((const uint8_t *)"^^stream(2,4)\n\r", 15); run(0.1f); ok((rl_reel[0].flags & RLF_FROZEN) != 0, "over 2.5 V: FREEZE"); crow_in((const uint8_t *)"^^stream(2,2.4)\n\r", 17); run(0.1f); crow_in((const uint8_t *)"^^stream(2,2.6)\n\r", 17); run(0.1f); ok((rl_reel[0].flags & RLF_FROZEN) != 0, "a wobble at the edge: not again");
      sw_val_text(K_CI_2, v); ok(!strcmp(v, "FREEZE"), "FREEZE, named"); knob[K_CI_1] = knob[K_CI_2] = 0; clr(); run(0.1f); ok(at("input[1].mode('none')\n") && at("input[2].mode('none')\n"), "OFF: no more of them"); }
    for (i = 0; i < (int)CI_TN; i++) for (int k = i + 1; k < (int)CI_TN; k++) if (CI_T[i] == CI_T[k] || sw_spare(CI_T[i])) ok(0, "CROW IN's list: each once");
    /* the device's: no preset, no macro, INIT leaves them */
    ok(!K_ID[K_CR_1] && !K_ID[K_JF] && sw_no_macro(K_CR_1) && sw_no_macro(K_JF_LEV), "in no preset, no macro"); knob[K_JF] = 1; knob[K_CR_4] = CO_SWAY; knob[K_WS] = 3; sw_init(); ok(knob[K_JF] == 1 && knob[K_CR_4] == CO_SWAY && knob[K_WS] == 3, "INIT leaves them");
    printf("crow_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
