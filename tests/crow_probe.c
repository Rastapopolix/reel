/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: MIDI OUT (GLO), to the computer over USB (app_host.py; make test). Off at power-on: nothing goes out.
 * CLOCK: 24 a quarter note, 96 a bar, while ON whether PLAY runs or not; Start just before the bar's first pulse when PLAY
 * starts, Stop when it stops; none while a clock is followed. KEYS OUT: the notes the keys and the pulse play, on NOTES
 * CH, to every device or one (the cable bits). REELS OUT: the reels' notes on their channel. Every note on gets its note
 * off. INIT and presets leave them. A device comes back to its DEV number. */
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
/* a one-bar pulse, chords on the offbeats */
static void skank(void) { for (int i = 0; i < (int)LP_MAX; i++) { lp_root[i] = (uint8_t)(i % 4 == 2 ? 60 : 0); lp_len[i] = 1; lp_vel[i] = 100; lp_chord[i] = 1; } knob[K_LP_BARS] = 0; }

/* what went out, in order: the status byte, the data, and the 16th it went in */
#define OUTS 200000
static struct { uint8_t st, d1, d2, step; } out[OUTS];
static uint32_t outs;
static void take(void)
{
    while (mo_r != mo_w) {
        uint32_t p = midi_out_q[mo_r % (sizeof midi_out_q / sizeof midi_out_q[0])];
        if (outs < OUTS) { out[outs].st = (uint8_t)(p >> 8); out[outs].d1 = (uint8_t)(p >> 16); out[outs].d2 = (uint8_t)(p >> 24); out[outs].step = (uint8_t)sw_step; outs++; }
        if ((p & 15u) != (p >> 12 & 15u) && (p & 15u) != 0xFu) { printf("  CIN %x for %02x\n", p & 15u, (p >> 8) & 255u); ok(0, "a packet's CIN is its status's"); }
        mo_r++;
    }
}
static void block(void) { static int32_t o[2 * BLOCK]; app_audio_block(o, BLOCK, 0); take(); }
static uint32_t blocks;
static void frame(void) { fm1_ms += 17; app_frame(fm1_ms); }
static void run(float sec) { int b = (int)(sec * 44100 / BLOCK); for (int i = 0; i < b; i++) { if (blocks++ % 23u == 0u) frame(); block(); } }
static void to_step(uint32_t st) { int guard = 400000; while (sw_step != st && guard--) { if (blocks++ % 23u == 0u) frame(); block(); } }
static uint32_t count(uint32_t from, uint32_t st, uint32_t mask) { uint32_t n = 0; for (uint32_t i = from; i < outs; i++) n += (out[i].st & mask) == st && (st != 0x90u || out[i].d2); return n; }
static uint32_t ons(uint32_t from, uint32_t ch) { uint32_t n = 0; for (uint32_t i = from; i < outs; i++) n += out[i].st == (0x90u | ch) && out[i].d2; return n; }
static uint32_t offs(uint32_t from, uint32_t ch) { uint32_t n = 0; for (uint32_t i = from; i < outs; i++) n += out[i].st == (0x80u | ch) || (out[i].st == (0x90u | ch) && !out[i].d2); return n; }
static int balanced(uint32_t from)                      /* every note on, on any channel, later off */
{
    static int8_t on[16][128];
    memset(on, 0, sizeof on);
    for (uint32_t i = from; i < outs; i++) {
        uint32_t c = out[i].st & 15u, t = out[i].st & 0xF0u;
        if (t == 0x90u && out[i].d2) { if (on[c][out[i].d1]) return 0; on[c][out[i].d1] = 1; }   /* (on twice: one never off) */
        else if (t == 0x80u || t == 0x90u) on[c][out[i].d1] = 0;
    }
    for (int c = 0; c < 16; c++) for (int n = 0; n < 128; n++) if (on[c][n]) return 0;
    return 1;
}
static void key(uint32_t white)                         /* a white key pressed and let go */
{
    uint32_t k, w = 0;
    for (k = 0; k < 27u; k++) if (!sw_key_black(k) && w++ == white) break;
    fm1_in.notes |= 1u << k; fm1_in.notes_pressed |= 1u << k; frame(); run(0.05f);
    fm1_in.notes &= ~(1u << k); frame(); run(0.05f);
}

int main_old(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024; skank(); knob[K_KMODE] = KM_CHORDS;
    usb.config = 1;                                     /* (a computer there: MIDI out has somewhere to go) */

    ok(!knob[K_MO_CLOCK] && knob[K_MO_CHORDS] == MO_OFF && knob[K_MO_CH] == 0 && knob[K_MO_REELS] == 0, "power-on: MIDI OUT off");
    ok(pb_at(PB_GLO, PG_MIDIOUT) == 4u, "MIDI OUT: GLO's fourth page");
    sw_groove = 1; sw_restart = 1; run(4); key(3);
    ok(outs == 0, "off: nothing goes out, the stabs playing");

    /* CLOCK: 96 a bar while PLAY runs; Start on the bar's top, then its first pulse */
    knob[K_MO_CLOCK] = 1; run(0.1f);
    ok(count(0, 0xFAu, 0xFFu) == 0, "turned ON while playing: no Start in the middle of a bar");
    to_step(0); uint32_t at = outs;
    ok(count(0, 0xFAu, 0xFFu) == 1 && out[at - 2].st == 0xFAu && out[at - 1].st == 0xF8u && out[at - 1].step == 0, "Start at the next bar's top, then the bar's first pulse");
    to_step(15); to_step(0); run(0.001f);
    ok(count(at, 0xF8u, 0xFFu) == 96u, "96 pulses a bar (after its first, up to the next bar's first)");
    {   /* even: from 110 BPM, the pulses ~22.7 ms apart (a block's jitter) */
        uint32_t f = sw_f16, b0 = outs; run(2.0f);
        uint32_t n = count(b0, 0xF8u, 0xFFu); float want = 2.0f * 44100.0f * 256.0f * 6.0f / (float)f;
        ok(fabsf((float)n - want) <= 2.0f, "24 a quarter note at the tempo");
    }
    sw_groove = 0; at = outs; run(0.05f);
    ok(count(at, 0xFCu, 0xFFu) == 1, "PLAY stopped: Stop");
    at = outs; run(1.0f);
    ok(count(at, 0xF8u, 0xFFu) > 24u && count(at, 0xFAu, 0xFFu) == 0, "stopped: the clock runs on, no Start");
    sw_groove = 1; sw_restart = 1; at = outs; run(0.02f);
    ok(count(at, 0xFAu, 0xFFu) == 1 && out[at].st != 0xF8u, "PLAY again: Start first, no stray pulses before it");
    {
        uint32_t i = at; while (i < outs && out[i].st != 0xFAu) i++;
        ok(i + 1 < outs && out[i + 1].st == 0xF8u && out[i + 1].step == 0, "and the bar's first pulse after it");
    }
    sw_sync = 1; at = outs; run(0.5f);
    ok(count(at, 0xF8u, 0xFFu) == 0 && count(at, 0xFCu, 0xFFu) == 1, "a clock followed: Stop, and no clock of our own");
    sw_sync = 0; sw_groove = 0; knob[K_MO_CLOCK] = 0; run(0.2f);

    /* KEYS OUT: the stabs on CHORD CH */
    knob[K_MO_CHORDS] = MO_ALL; knob[K_MO_CH] = 2; run(0.05f);
    at = outs; key(5);
    uint32_t n1 = ons(at, 2);
    ok(n1 >= 3u && n1 == offs(at, 2) && count(at, 0x80u, 0x80u) == 2u * n1, "a stab: its notes on and off, channel 3 alone");
    {
        uint8_t f[CHORD_MAX]; int n = (int)kb_chord(kb_root(9), f), same = n == (int)n1;   /* (white key 5: key 9) */
        for (uint32_t i = at, j = 0; i < outs && same; i++) if (out[i].st == 0x92u && out[i].d2) same = out[i].d1 == f[j++];
        ok(same, "the notes the chord plays");
    }
    sw_groove = 1; sw_restart = 1; at = outs; run(4);
    ok(ons(at, 2) > 10u && ons(at, 1) == 0 && count(at, 0x99u, 0xFFu) == 0, "the groove's stabs out");
    sw_groove = 0; run(0.3f);
    ok(balanced(0), "every stab's note off");

    /* devices: the cable bits name DEV n's port (the USB host on); to a computer, cable 0 */
    {
        char v[16];
        knob[K_MO_CHORDS] = MO_ALL + 2; run(0.05f); at = outs;
        uint32_t q0 = mo_w; key(5);
        ok(ons(at, 2) >= 3u, "KEYS OUT DEV 2 with no USB host: to the computer still");
        int bits0 = 1; for (uint32_t i = q0; i != mo_w; i++) bits0 &= !(midi_out_q[i % (sizeof midi_out_q / sizeof midi_out_q[0])] & 0xF0u);
        ok(bits0, "no USB host: cable 0 (the computer's one)");
        uh.on = 1; uh.run = 1; uh.out_mps = 64; q0 = mo_w; key(5);
        int bits2 = 1, any = 0;
        for (uint32_t i = q0; i != mo_w; i++) { uint32_t pk = midi_out_q[i % (sizeof midi_out_q / sizeof midi_out_q[0])]; if ((pk >> 12 & 15u) == 9u || (pk >> 12 & 15u) == 8u) { any = 1; bits2 &= (pk >> 4 & 15u) == 2u; } }
        ok(any && bits2, "USB host on, KEYS OUT DEV 2: its notes for port 2 alone");
        frame(); sw_val_text(K_MO_CHORDS, v); ok(!strcmp(v, "DEV 2"), "shown DEV 2 with no device there");
        /* a device back to the port it had: the hash kept for DEV 2, the device found in port 0 */
        uh_mid[0] = 0x1935000Cu; sw_dev_hash[1] = (uint8_t)sw_dev_h(0x1935000Cu); sw_dev_hash[0] = 0;
        uh_d[0].addr = 1; uh_d[0].lp = 0; sw_devs();
        ok(uh_mid[1] == 0x1935000Cu && uh_d[0].lp == 1u && !uh_mid[0], "a device kept as DEV 2, found as DEV 1: back to DEV 2");
        sw_devs(); ok(uh_mid[1] == 0x1935000Cu && sw_dev_hash[1] == (uint8_t)sw_dev_h(0x1935000Cu), "and it stays there");
        uh_mid[0] = 0x05510AAAu; uh_d[1].addr = 2; uh_d[1].lp = 0; sw_devs();
        ok(sw_dev_hash[0] == (uint8_t)sw_dev_h(0x05510AAAu) && uh_mid[0] == 0x05510AAAu, "a new device in a port nobody kept: that port keeps it");
        memset(uh_d, 0, sizeof uh_d); memset(uh_mid, 0, sizeof uh_mid); memset(sw_dev_hash, 0, 4);
        uh.on = 0; uh.run = 0; uh.out_mps = 0; knob[K_MO_CHORDS] = MO_OFF; run(0.3f);
    }

    /* INIT and a preset leave MIDI OUT */
    knob[K_MO_CLOCK] = 1; knob[K_MO_CHORDS] = MO_ALL; knob[K_MO_CH] = 7; knob[K_MO_REELS] = 9;
    sw_init();
    ok(knob[K_MO_CLOCK] == 1 && knob[K_MO_CHORDS] == MO_ALL && knob[K_MO_CH] == 7 && knob[K_MO_REELS] == 9, "INIT leaves MIDI OUT");
    {
        static uint8_t s[PR_SLOT_LEN]; 
        knob[K_MO_CH] = 1; pr_pack(s); knob[K_MO_CH] = 11; pr_unpack(s, 1);
        ok(knob[K_MO_CH] == 11 && knob[K_MO_CLOCK] == 1, "a preset loaded leaves MIDI OUT");
        ok(!K_ID[K_MO_CLOCK] && !K_ID[K_MO_CH] && sw_no_macro(K_MO_CHORDS), "MIDI OUT: in no preset, no macro");
    }

    {   /* REELS OUT: the reels' notes on that channel, each as long as it sounds, every on off; OFF: none */
        sw_groove = 0; run(0.2f); knob[K_MO_CHORDS] = MO_OFF; knob[K_MO_CLOCK] = 0; frame();
        rl_clear(); rl_reel[0].len = 4u * RL_TPB; (void)rl_add(0, 0, RL_TPB, 62, 31); (void)rl_add(0, 2u * RL_TPB, 3u * RL_TPB / 2u, 65, 31);
        uint32_t o0 = outs;
        sw_groove = 1; sw_restart = 1; run(4.0f * sw_step_s * 8.0f);   /* (two passes) */
        ok(!ons(o0, 3), "REELS OUT OFF: none");
        sw_groove = 0; run(0.2f);
        knob[K_MO_REELS] = 4; frame(); o0 = outs;
        sw_groove = 1; sw_restart = 1; run(4.0f * sw_step_s * 8.0f - 0.05f);
        uint32_t n62 = 0, n65 = 0, k, on_at = 0, off_at = 0;
        for (k = o0; k < outs; k++) if (out[k].st == 0x93u && out[k].d2) { n62 += out[k].d1 == 62u; n65 += out[k].d1 == 65u; if (out[k].d1 == 62u && !on_at) on_at = k; }
        for (k = on_at; k < outs; k++) if ((out[k].st == 0x83u || (out[k].st == 0x93u && !out[k].d2)) && out[k].d1 == 62u) { off_at = k; break; }
        ok(n62 == 2u && n65 == 2u, "REELS OUT CH 4: each note once a pass, on channel 4");
        ok(off_at > on_at, "its note off after it");
        sw_groove = 0; run(0.2f);
        ok(balanced(o0), "STOP: every note on off");
        knob[K_MO_REELS] = 0; rl_clear(); frame();
    }
    {   /* REELS OUT each on its own: A on N, .. F on N + 5 */
        char v[16];
        knob[K_MO_REELS] = MO_REELS_EACH + 3u; frame(); frame(); sw_val_text(K_MO_REELS, v);
        ok(!strcmp(v, "A-F 3-8"), "REELS OUT: A-F 3-8");
        knob[K_MO_REELS] = MO_REELS_MAX; frame(); frame(); sw_val_text(K_MO_REELS, v);
        ok(!strcmp(v, "A-F 11-16") && K_MAX[K_MO_REELS] == MO_REELS_MAX, "the last: A-F 11-16");
        knob[K_MO_REELS] = MO_REELS_EACH + 3u; frame();
        rl_clear(); rl_reel[0].len = 4u * RL_TPB; (void)rl_add(0, 0, RL_TPB, 62, 31);
        rl_reel[4].len = 4u * RL_TPB; (void)rl_add(4, RL_TPB, RL_TPB, 67, 31);
        uint32_t o0 = outs, a3 = 0, e7 = 0, wrong = 0, k;
        sw_groove = 1; sw_restart = 1; run(4.0f * sw_step_s * 8.0f - 0.05f);
        for (k = o0; k < outs; k++) if ((out[k].st & 0xF0u) == 0x90u && out[k].d2) {
            if (out[k].d1 == 62u) { a3 += out[k].st == 0x92u; wrong += out[k].st != 0x92u; }
            if (out[k].d1 == 67u) { e7 += out[k].st == 0x96u; wrong += out[k].st != 0x96u; } }
        ok(a3 == 2u && e7 == 2u && !wrong, "reel A on channel 3, reel E on channel 7");
        sw_groove = 0; run(0.2f);
        ok(balanced(o0), "STOP: every note on off, each on its channel");
        knob[K_MO_REELS] = 0; rl_clear(); frame();
    }
    printf("midiout_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
#include <time.h>
static int cmp(const void*a,const void*b){double x=*(double*)a,y=*(double*)b;return x<y?-1:x>y;}
static uint32_t bytes, lines, pk, worst_q; static char seen[4000]; static uint32_t sn;
static void drain(void){ uint8_t b[64]; uint32_t n, q = cr_qw - cr_qr; if (q > worst_q) worst_q = q; while ((n = crow_take(b, 64))) { bytes += n; pk++; for (uint32_t i = 0; i < n; i++) { lines += b[i] == '\n'; if (sn < sizeof seen - 1) seen[sn++] = (char)b[i]; } } }
int main(void)
{
    static double T[2][20000]; int pass, i;
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024; uh_crow = 1;
    for (i = 0; i < 40; i++) frame();
    for (i = 0; i < 6; i++) { rl_reel[i].len = (uint16_t)(3u * RL_TPB); for (int k = 0; k < 6; k++) rl_add((uint32_t)i, (uint32_t)k * RL_TPB / 2u, RL_TPB / 3u, 48u + 3u * (uint32_t)(i + k), 25u); }
    knob[K_SW_DEPTH] = 20; knob[K_SW_RATE] = 20; knob[K_TEMPO] = 200;
    for (pass = 0; pass < 2; pass++) {
        if (pass) { cw_jf = 1; cw_wt = 1; cw_out[0] = CO_SWAY; cw_out[1] = CO_PITCH; cw_out[2] = CO_GATE; cw_out[3] = CO_REEL; cw_in[0] = CI_SPEED; cw_in[1] = CI_ADD; }
        sw_groove = 1; run(1.0f); drain(); bytes = lines = pk = worst_q = sn = 0;
        for (i = 0; i < 20000; i++) { struct timespec a, b; if (i % 23 == 0) { frame(); if (pass) crow_in((const uint8_t *)"^^stream(1,1.25)\n\r", 18); }
            clock_gettime(CLOCK_MONOTONIC, &a); cw_block(); clock_gettime(CLOCK_MONOTONIC, &b); block(); drain();
            T[pass][i] = (b.tv_sec - a.tv_sec) * 1e9 + (b.tv_nsec - a.tv_nsec); }
        qsort(T[pass], 20000, 8, cmp); double s = 0; for (i = 0; i < 20000; i++) s += T[pass][i];
        printf("%s: cw_block mean %.0f ns, 99%% %.0f ns; %u B/s, %u lines/s, %u packets/s; queue most %u B\n", pass ? "all on" : "off", s / 20000, T[pass][19800], (unsigned)(bytes / (20000.0 * BLOCK / 44100)), (unsigned)(lines / (20000.0 * BLOCK / 44100)), (unsigned)(pk / (20000.0 * BLOCK / 44100)), worst_q);
    }
    { struct timespec a, b; clock_gettime(CLOCK_MONOTONIC, &a); for (i = 0; i < 20000; i++) block(); clock_gettime(CLOCK_MONOTONIC, &b); printf("a whole audio block: %.0f ns\n", ((b.tv_sec - a.tv_sec) * 1e9 + (b.tv_nsec - a.tv_nsec)) / 20000); }
    seen[sn] = 0; printf("%.1400s\n", seen); printf("DECK SPEED from 1.25 V: %u\n", knob[K_DK_SPEED]); return 0;
}
