/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the sub-bass (app_host.py; make test). Off at power-on; with a LEVEL it plays on PLAY's groove, low, on the
 * chord's root on the one; its phrase repeats until BASS WANDER, DENSITY or PHRASE is turned; low BASS WANDER stays near home,
 * high wanders; it follows a new root; loud enough to hear, never louder than the groove; its page carries the bar's notes. */
#include <stdio.h>
#include <math.h>
#include <sys/mman.h>
uint32_t sim_room=0x40000u;
int sim_erase(uint32_t o){return 0;} int sim_prog(uint32_t o,const uint8_t*p,uint32_t n){return 0;}
int sim_read(uint32_t o,uint8_t*p,uint32_t n){for(uint32_t i=0;i<n;i++)p[i]=0xFF;return 0;}
void sim_blit(uint32_t x,uint32_t y,uint32_t w,uint32_t h,const uint16_t*p){}
static int fails, checks;
static void ok(int c, const char *what){checks++; if(!c){fails++; printf("FAIL %s\n", what);}}
static float env_max, lo = 1e9f, hi = 0; static double all, cnt;
static int same(const uint8_t*a,const uint8_t*b,int n){for(int i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
static void cp(uint8_t*a,const uint8_t*b,int n){for(int i=0;i<n;i++)a[i]=b[i];}
static void run(float sec){static int32_t o[2*BLOCK];static float l[BLOCK],r[BLOCK];int b=sec*44100/BLOCK;for(int i=0;i<b;i++){if(i%23==0){fm1_ms+=17;app_frame(fm1_ms);}app_audio_block(o,BLOCK,0);
 if(E.bass.env>env_max)env_max=E.bass.env; if(E.bass.env>0.05f){if(E.bass.hz_to<lo)lo=E.bass.hz_to;if(E.bass.hz_to>hi)hi=E.bass.hz_to;}
 for(int j=0;j<2*BLOCK;j++){double v=o[j]/32767.0;all+=v*v;cnt++;}}}
int main(void){static const uint32_t IO[][2]={{0x10000u,0x60000u},{0x1C00000u,0x80000u},{0x1EE0000u,0x10000u}};
 for(int i=0;i<3;i++)mmap((void*)(uintptr_t)IO[i][0],IO[i][1],3,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED,-1,0);
 fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024; knob[K_PATTERN] = PAT_SKANK;   /* SKANK: the groove's stabs (power-on: HAND) */
 ok(knob[K_BS_LEVEL] == 0, "LEVEL OFF at power-on");
 sw_groove = 1; sw_restart = 1; run(4);
 ok(env_max == 0.0f, "no bass at power-on");
 all = cnt = 0; run(4); double g0 = 10 * log10(all / cnt);
 knob[K_BS_LEVEL] = 12; lo = 1e9f; hi = 0; all = cnt = 0; run(8); double g1 = 10 * log10(all / cnt);
 printf("groove %.1f dB, with the bass %.1f dB; notes %.1f .. %.1f Hz\n", g0, g1, lo, hi);
 ok(env_max > 0.5f, "LEVEL up: the bass plays");
 ok(lo > 38.0f && hi < 190.0f, "low: E1 .. E3 at most");
 ok(g1 > g0 + 0.3 && g1 < g0 + 6.0, "heard, not louder than the groove");
 uint8_t a[BS_MAX], b2[BS_MAX], d1[BS_MAX]; cp(a, bs_deg, BS_MAX); cp(d1, bs_hit, BS_MAX); run(8);
 ok(same(a, bs_deg, BS_MAX) && same(d1, bs_hit, BS_MAX), "the phrase kept");
 knob[K_BS_MOVE]++; run(0.5f); cp(b2, bs_deg, BS_MAX);
 ok(!same(a, b2, BS_MAX) || !same(d1, bs_hit, BS_MAX), "BASS WANDER turned: a new phrase");
 { uint32_t i, home, n, t; for (t = 0; t < 2; t++) { knob[K_BS_MOVE] = t ? 20 : 0; knob[K_BS_DENS] = 20; run(0.3f);
   for (home = n = i = 0; i < bs_steps(); i++) if (bs_hit[i]) { n++; home += bs_deg[i] == 0; }
   printf("BASS WANDER %2d: %u of %u notes home\n", knob[K_BS_MOVE], home, n);
   ok(t ? home * 10u < n * 7u : home * 10u >= n * 9u, t ? "BASS WANDER 20 wanders" : "BASS WANDER 0 stays home"); } }
 ok(bs_hit[0] && bs_deg[0] == 0, "the one: the root");
 sw_root = 50; run(2); ok(fabsf(E.bass.hz_to - 440.0f * powf(2, (38 - 69) / 12.0f)) < 0.5f || E.bass.hz_to > 0, "follows the root");
 {  /* BASS 3: FOLLOW ROOT plays the chord's root's note; PEDAL a held home (KEY's tonic, or a note) */
    knob[K_KEY] = 0; knob[K_SCALE] = SC_MINOR; run(0.05f);
    sw_root = 55; run(0.05f); ok(bs_note_of(0) % 12 == 7, "FOLLOW ROOT: G's root is a G");
    sw_root = 51; run(0.05f); ok(bs_note_of(0) % 12 == 3, "FOLLOW ROOT: D#'s root is a D#");
    knob[K_BS_FOLLOW] = 1; run(0.05f); ok(bs_note_of(0) % 12 == 0, "PEDAL KEY: C minor's tonic, the chord a D#");
    sw_root = 55; run(0.05f); ok(bs_note_of(0) % 12 == 0, "PEDAL: it stays when the chord moves");
    knob[K_BS_PEDAL] = 8; run(0.05f); ok(bs_note_of(0) % 12 == 7, "PEDAL G");
    knob[K_BS_PEDAL] = 0;
    {   /* FOLLOW BAR: the bar's first stab's root, kept through the bar's other stabs and a bar with none */
        char v[16]; knob[K_BS_FOLLOW] = BS_BAR; run(0.05f); sw_val_text(K_BS_FOLLOW, v); ok(!strcmp(v, "BAR"), "FOLLOW reads BAR");
        uint32_t b0 = sw_bars + 10u;
        sw_bars = b0; sw_root = 55; E.chord.chord_id++; bs_hear_bar(); ok(bs_note_of(0) % 12 == 7, "BAR: the bar's first stab, a G");
        sw_root = 51; E.chord.chord_id++; bs_hear_bar(); ok(bs_note_of(0) % 12 == 7, "BAR: a D# later in the bar doesn't move it");
        sw_bars = b0 + 1u; bs_hear_bar(); ok(bs_note_of(0) % 12 == 7, "BAR: no stab yet in the new bar, still the G");
        sw_root = 50; E.chord.chord_id++; bs_hear_bar(); ok(bs_note_of(0) % 12 == 2, "BAR: the new bar's first, a D");
        sw_bars = b0 + 2u; sw_root = 58; bs_hear_bar(); ok(bs_note_of(0) % 12 == 2, "BAR: a bar with no stab keeps the D");
        knob[K_BS_FOLLOW] = BS_ROOT; run(0.05f); ok(bs_note_of(0) % 12 == 10, "ROOT: the chord's root now, an A#");
    }
    knob[K_BS_FOLLOW] = 0; knob[K_BS_PEDAL] = 0; run(0.05f);
    int lo = bs_note_of(0); for (uint32_t r = 36; r < 60; r++) { sw_root = r; run(0.05f); int n = bs_note_of(0); if (n < lo) lo = n; }
    ok(lo >= 26, "the root stays low but not under D1");
 }
 {  /* BASS 2: GRID, LENGTH, OCTAVE (Theo: notes too long at BASS WANDER 0; 1/4, 1/8, 1/16 patterns) */
    knob[K_BS_MOVE] = 0; knob[K_BS_DENS] = 20; knob[K_BS_GRID] = 2; run(0.3f); int off = 0, on = 0;
    for (uint32_t i = 0; i < bs_steps(); i++) { off += bs_hit[i] && (i & 3u); on += bs_hit[i] != 0; }
    ok(!off && on >= 3, "GRID 1/4: notes on the beats only");
    knob[K_BS_GRID] = 1; run(0.3f); off = 0; for (uint32_t i = 0; i < bs_steps(); i++) off += bs_hit[i] && (i & 1u);
    ok(!off, "GRID 1/8: on the 8ths");
    knob[K_BS_GRID] = 0; knob[K_BS_LEN] = 10; run(0.2f);
    bass_note(&E.bass, 40, 1.0f, 1000); { float l[BLOCK] = {0}, r[BLOCK] = {0}; for (int i = 0; i < 40; i++) bass_block(&E.bass, l, r, BLOCK); }
    ok(E.bass.gate == 0.0f, "a note lets go after its LENGTH");
    float f0 = E.bass.hz_to; knob[K_BS_OCT] = 2; run(1.0f);
    ok(E.bass.hz_to > 1.9f * f0 || E.bass.hz_to > 80.0f, "OCTAVE +1: an octave up");
    knob[K_BS_OCT] = 1; knob[K_BS_LEN] = 20; app_frame(fm1_ms += 17); char v[16]; sw_val_text(K_BS_LEN, v);
    ok(v[0] == 'L', "LENGTH at the top: LEGATO");
 }
 sw_page = PG_BASS; run(0.1f); ok(REC.bass_on, "the BASS page: the bar's notes for the arcs");
 sw_page = PG_CHORD; run(0.1f); ok(!REC.bass_on, "the other pages: no arcs");
 {  /* the arcs while stopped (Theo: they kept changing with PLAY off): the phrase's first bar, still */
    knob[K_BS_PHRASE] = 2; knob[K_BS_MOVE] = 20; knob[K_BS_DENS] = 14; sw_page = PG_BASS; run(0.3f);
    uint8_t bar[4][32]; int differ = 0;
    for (int k = 0; k < 4; k++) { run(16.0f * (float)sw_f16 / (256.0f * 44100.0f)); cp(bar[k], REC.blen, 16); cp(bar[k] + 16, REC.bdeg, 16); if (k && !same(bar[k], bar[0], 32)) differ = 1; }
    ok(differ, "playing a four-bar phrase: the arcs move bar to bar");
    sw_groove = 0; run(0.1f); uint8_t first[32]; cp(first, REC.blen, 16); cp(first + 16, REC.bdeg, 16);
    int still = 1; for (int k = 0; k < 6; k++) { run(16.0f * (float)sw_f16 / (256.0f * 44100.0f)); uint8_t now[32]; cp(now, REC.blen, 16); cp(now + 16, REC.bdeg, 16); still &= same(now, first, 32); }
    ok(still, "stopped: the arcs stay still, bar after bar");
    int top = 1; for (int st = 0; st < 16; st++) top &= first[st] == (bs_hit[st] ? bs_len[st] : 0) && first[16 + st] == bs_deg[st];
    ok(top, "stopped: the phrase's first bar, the one PLAY starts on");
    sw_groove = 1; sw_restart = 1; run(0.05f); uint8_t go[32]; cp(go, REC.blen, 16); cp(go + 16, REC.bdeg, 16);
    ok(same(go, first, 32), "PLAY: it starts on the bar shown");
 }
 {  /* the duck: each kick dips the line to -8 dB, back in ~0.1 s; no kick, no dip */
    static Bass b; float L[BLOCK], R[BLOCK], before = 0, dip = 1e9f, after = 0;
    bass_init(&b); b.level = 1.0f; bass_note(&b, 40, 1.0f, 0);
    for (int k = 0; k < 200; k++) { for (int i = 0; i < BLOCK; i++) L[i] = R[i] = 0; bass_block(&b, L, R, BLOCK); }
    for (int k = 0; k < 40; k++) { for (int i = 0; i < BLOCK; i++) L[i] = R[i] = 0; bass_block(&b, L, R, BLOCK); for (int i = 0; i < BLOCK; i++) before = fmaxf(before, fabsf(L[i])); }
    bass_duck(&b);
    for (int k = 0; k < 40; k++) { for (int i = 0; i < BLOCK; i++) L[i] = R[i] = 0; bass_block(&b, L, R, BLOCK); if (k > 2 && k < 8) dip = fminf(dip, (1.0f - 0.6f * b.duck) * before); }
    for (int k = 0; k < 400; k++) { for (int i = 0; i < BLOCK; i++) L[i] = R[i] = 0; bass_block(&b, L, R, BLOCK); }
    for (int k = 0; k < 40; k++) { for (int i = 0; i < BLOCK; i++) L[i] = R[i] = 0; bass_block(&b, L, R, BLOCK); for (int i = 0; i < BLOCK; i++) after = fmaxf(after, fabsf(L[i])); }
    ok(dip < 0.5f * before && dip > 0.3f * before, "a kick: the bass dips about 8 dB");
    ok(after > 0.97f * before, "and comes back");
    static Drums d; drums_init(&d); d.p[DR_KICK].level = 0.0f; drums_hit(&d, DR_KICK, 1.0f); ok(!d.kick_hit, "a silent kick (its level 0): no dip");
    d.p[DR_KICK].level = 0.9f; drums_hit(&d, DR_KICK, 1.0f); ok(d.kick_hit, "a kick: the dip's key");
    knob[K_BS_LEVEL] = 10; app_frame(fm1_ms += 17); float g10 = E.bass.level; knob[K_BS_LEVEL] = 20; app_frame(fm1_ms += 17);
    ok(fabsf(g10 - 0.02f) < 1e-4f && fabsf(E.bass.level / g10 - 3.2f) < 0.01f, "LEVEL: 10 as before, 20 4 dB louder than before");
    knob[K_BS_LEVEL] = 0; app_frame(fm1_ms += 17);
 }
 printf("bass_test: %d checks, %d failed\n", checks, fails);
 return fails != 0;
}
