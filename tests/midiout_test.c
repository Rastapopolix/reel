/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: MIDI OUT (GLO), to the computer over USB (app_host.py; make test). Off at power-on: nothing goes out.
 * CLOCK: 24 a quarter note, 96 a bar, while ON whether PLAY runs or not; Start just before the bar's first pulse when PLAY
 * starts, Stop when it stops; none while a clock is followed. CHORDS OUT: each stab's notes on CHORD CH, the last
 * stab's off first. PARTS and LANES: the bass, the pad, the drums each Soft Wax's, MIDI's (Soft Wax's own silent) or
 * both, to a device (the cable bits) on its channel; the drums on GM CH n or four lanes; LEVEL CC: the mixer's levels.
 * Every note on gets its note off. INIT and presets leave them. A device comes back to its DEV number. */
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

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024; knob[K_PATTERN] = PAT_SKANK;   /* SKANK: the groove's stabs (power-on: HAND) */
    usb.config = 1;                                     /* (a computer there: MIDI out has somewhere to go) */

    ok(!knob[K_MO_CLOCK] && knob[K_MO_CHORDS] == MO_OFF && knob[K_MO_CH] == 0 && knob[K_MO_LCC] == 7 && knob[K_MP_BASS] == MP_SW && knob[K_MP_BCH] == 1 && knob[K_MP_PAD] == MP_SW && knob[K_MP_PCH] == 2 && knob[K_MD_DRUMS] == MP_SW && knob[K_MD_LANES] == ML_GM + 9, "power-on: all Soft Wax's, channels 1, 2 and 3, GM CH 10, CC 7");
    ok(pb_at(7, PG_MIDIOUT) == 4u, "MIDI OUT: GLO's fourth page");
    knob[K_DR_BANK] = 3; knob[K_DR_DENS] = 20; knob[K_BS_LEVEL] = 12; knob[K_BS_DENS] = 20;
    sw_groove = 1; sw_restart = 1; run(4); key(3);
    ok(outs == 0, "off: nothing goes out, drums, bass and stabs playing");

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
    ok(count(at, 0xF8u, 0xFFu) > 40u && count(at, 0xFAu, 0xFFu) == 0, "stopped: the clock runs on, no Start");
    sw_groove = 1; sw_restart = 1; at = outs; run(0.02f);
    ok(count(at, 0xFAu, 0xFFu) == 1 && out[at].st != 0xF8u, "PLAY again: Start first, no stray pulses before it");
    {
        uint32_t i = at; while (i < outs && out[i].st != 0xFAu) i++;
        ok(i + 1 < outs && out[i + 1].st == 0xF8u && out[i + 1].step == 0, "and the bar's first pulse after it");
    }
    sw_sync = 1; at = outs; run(0.5f);
    ok(count(at, 0xF8u, 0xFFu) == 0 && count(at, 0xFCu, 0xFFu) == 1, "a clock followed: Stop, and no clock of our own");
    sw_sync = 0; sw_groove = 0; knob[K_MO_CLOCK] = 0; run(0.2f);

    /* CHORDS OUT: the stabs on CHORD CH */
    knob[K_MO_CHORDS] = MO_ALL; knob[K_MO_CH] = 2; run(0.05f);
    at = outs; key(5);
    uint32_t n1 = ons(at, 2);
    ok(n1 >= 3u && n1 == offs(at, 2) && count(at, 0x80u, 0x80u) == 2u * n1, "a stab: its notes on and off, channel 3 alone");
    {
        float f[16]; int n = chord_notes(&E.chord.p, (int)sw_root, f), same = n == (int)n1;
        for (uint32_t i = at, j = 0; i < outs && same; i++) if (out[i].st == 0x92u && out[i].d2) same = out[i].d1 == (int)(f[j++] + 0.5f);
        ok(same, "the notes the chord plays");
    }
    sw_groove = 1; sw_restart = 1; at = outs; run(4);
    ok(ons(at, 2) > 10u && ons(at, 1) == 0 && count(at, 0x99u, 0xFFu) == 0, "the groove's stabs out; no bass, no drums");
    sw_groove = 0; run(0.3f);
    ok(balanced(0), "every stab's note off");

    /* PARTS, LANES: the bass on BASS CH, the drums on GM CH 10; BOTH: Soft Wax's own sound too */
    knob[K_MP_BASS] = MP_BOTH; knob[K_MP_BCH] = 4; knob[K_MD_DRUMS] = MP_BOTH; knob[K_MO_LCC] = 0; run(0.05f);
    sw_groove = 1; sw_restart = 1; at = outs; run(6);
    ok(ons(at, 4) > 4u, "BASS OUT +ALL: the bass on channel 5");
    ok(ons(at, 9) > 10u, "DRUMS OUT +ALL: the drums on channel 10");
    {
        int gm = 1;
        for (uint32_t i = at; i < outs; i++) if (out[i].st == 0x99u && out[i].d2) gm &= out[i].d1 == 36 || out[i].d1 == 42 || out[i].d1 == 40 || out[i].d1 == 77;
        ok(gm, "GM CH 10: General MIDI's notes, kick 36, rim 40, hats 42, wood 77");
    }
    {   /* BOTH: Soft Wax's drums and bass still sound */
        float pk = 0; static int32_t o[2 * BLOCK];
        for (int b = 0; b < 44100 * 2 / BLOCK; b++) { app_audio_block(o, BLOCK, 0); take(); if (b % 23 == 0) frame(); for (int k = 0; k < 2 * BLOCK; k++) pk = fmaxf(pk, fabsf((float)o[k])); }
        ok(pk > 0.0f, "BOTH: Soft Wax's sound as well");
    }
    mu_on = MU_DRUMS | MU_BASS; at = outs; run(2);
    ok(ons(at, 9) == 0 && ons(at, 4) == 0, "muted: no drum or bass notes");
    mu_on = 0;
    /* MIDI alone: Soft Wax's own silent, the notes out */
    knob[K_MP_BASS] = MP_MIDI; knob[K_MD_DRUMS] = MP_MIDI; run(0.2f); at = outs;
    {
        uint32_t bass_on = 0, kick_on = 0; static int32_t o[2 * BLOCK];
        for (int b = 0; b < 44100 * 3 / BLOCK; b++) {
            app_audio_block(o, BLOCK, 0); take(); if (b % 23 == 0) frame();
            bass_on |= E.bass.env > 1e-3f; kick_on |= E.drums.v[DR_KICK].amp > 1e-3f;
        }
        ok(ons(at, 4) > 2u && ons(at, 9) > 5u, "MIDI ALL: the bass and drums still go out");
        ok(!bass_on && !kick_on, "MIDI ALL: Soft Wax's bass and drums silent");
    }
    /* LANES: four channels from n, note 60 each (a drum machine's tracks) */
    knob[K_MD_LANES] = ML_LANES + 9; run(0.1f); at = outs; run(4);
    {
        int lanes = 1; uint32_t seen = 0;
        for (uint32_t i = at; i < outs; i++) if ((out[i].st & 0xF0u) == 0x90u && out[i].d2 && (out[i].st & 15u) != 4u && (out[i].st & 15u) != 2u) {
            uint32_t c = out[i].st & 15u; lanes &= c >= 9u && c <= 12u && out[i].d1 == 60u; seen |= 1u << (c - 9u);
        }
        ok(lanes && (seen & 1u) && (seen & 4u), "CH 10-13: kick on 10, snare 11, hats 12, perc 13, all on note 60");
    }
    {   char v[16]; sw_val_text(K_MD_LANES, v); ok(!strcmp(v, "CH 10-13"), "LANES shows CH 10-13"); knob[K_MD_LANES] = ML_GM + 9; frame(); sw_val_text(K_MD_LANES, v); ok(!strcmp(v, "GM CH 10"), "and GM CH 10"); }
    /* LEVEL CC: the mixer's levels to the parts that go out, when they change */
    knob[K_MO_LCC] = 95; run(0.1f);
    {
        uint32_t i, b = 0, d = 0;
        at = outs; knob[K_BS_LEVEL] = 20; run(0.1f);
        for (i = at; i < outs; i++) if (out[i].st == 0xB4u && out[i].d1 == 95u) b = out[i].d2 + 1u;
        ok(b == 128u, "BASS LEVEL at the top: CC 95 = 127 on BASS CH");
        at = outs; run(0.5f);
        for (i = at; i < outs; i++) d += (out[i].st & 0xF0u) == 0xB0u;
        ok(d == 0, "and nothing again while it rests");
        at = outs; knob[K_MX_DRUM] = 8; run(0.1f); d = 0;
        for (i = at; i < outs; i++) if (out[i].st == 0xB9u && out[i].d1 == 95u) d = out[i].d2 + 1u;
        ok(d == 64u, "DRUMS at half: 63 on the drums' channel");
        at = outs; knob[K_MP_BASS] = MP_SW; run(0.1f); knob[K_BS_LEVEL] = 10; run(0.1f); d = 0;
        for (i = at; i < outs; i++) d += out[i].st == 0xB4u;
        ok(d == 0, "a part back to SOFT WAX: no CC for it");
        knob[K_MX_DRUM] = 16; knob[K_BS_LEVEL] = 12; knob[K_MO_LCC] = 0;
    }
    knob[K_MD_DRUMS] = MP_SW; run(0.2f); at = outs; run(2);
    ok(ons(at, 9) == 0 && ons(at, 4) == 0 && ons(at, 2) > 0, "PARTS back to SOFT WAX: the stabs alone");
    knob[K_MO_CHORDS] = MO_OFF; run(0.5f); sw_groove = 0; run(0.5f);
    ok(balanced(0), "everything sent: each note on, then off");

    /* PAD OUT: the pad's held chord on PAD CH, its changes only */
    knob[K_MP_PAD] = MP_BOTH; knob[K_MP_PCH] = 3; knob[K_PD_LEVEL] = 12; knob[K_PD_OCT] = 2; run(0.2f);
    at = outs; key(5); run(0.05f);
    {
        uint32_t want = 0, okn = 1, i, j;
        for (i = 0; i < (uint32_t)E.pad.nwant; i++) {
            uint32_t nt = (uint32_t)(E.pad.want[i] + E.pad.shift + 0.5f), seen = 0;
            for (j = at; j < outs; j++) seen += out[j].st == 0x93u && out[j].d2 && out[j].d1 == nt;
            okn &= seen == 1u; want++;
        }
        ok(want >= 3u && ons(at, 3) == want && okn, "PAD OUT: the pad's notes on PAD CH 4, each once");
        ok(offs(at, 3) == 0, "held: no note off while it sounds");
    }
    {   /* the next chord: the notes it shares stay held, the others off and on */
        uint8_t before[8]; uint32_t nb = 0, i, j, k, shared = 0, reoff = 0;
        for (i = 0; i < (uint32_t)E.pad.nwant; i++) before[nb++] = (uint8_t)(E.pad.want[i] + E.pad.shift + 0.5f);
        at = outs; key(7); run(0.05f);                  /* (a third up: three notes shared) */
        for (i = 0; i < (uint32_t)E.pad.nwant; i++) {
            uint8_t nt = (uint8_t)(E.pad.want[i] + E.pad.shift + 0.5f);
            for (j = 0; j < nb; j++) if (before[j] == nt) {
                shared++;
                for (k = at; k < outs; k++) reoff += (out[k].st == 0x83u || out[k].st == 0x93u) && out[k].d1 == nt;
            }
        }
        ok(shared >= 1u && !reoff, "a note both chords have: held through the change, not sent again");
        ok(ons(at, 3) >= 1u && offs(at, 3) == ons(at, 3), "the others: off, the new ones on");
    }
    at = outs; run(6.0f);
    ok(offs(at, 3) >= 3u && balanced(0), "two bars after the last stab: the pad lets go, every note off");
    knob[K_MP_PAD] = MP_MIDI; run(0.1f); key(5); run(0.3f);
    ok(ons(outs > 40 ? outs - 40 : 0, 3) >= 1u && pad_count(&E.pad) == 0, "PAD OUT MIDI: the notes out, Soft Wax's pad silent");
    at = outs; key(7); run(0.05f);
    ok(ons(at, 3) >= 1u && pad_count(&E.pad) == 0, "MIDI: a new chord still goes out, nothing sounds inside");
    knob[K_MP_PAD] = MP_BOTH; key(5); run(0.05f); at = outs; knob[K_MP_PAD] = MP_SW; run(0.1f);
    ok(offs(at, 3) >= 3u && balanced(0), "PAD OUT back to SOFT WAX: its notes off at once");
    knob[K_MP_PAD] = MP_BOTH; key(5); run(0.05f); at = outs; knob[K_MP_PCH] = 6; run(0.1f);
    ok(offs(at, 3) >= 3u && ons(at, 6) >= 3u, "PAD CH turned: off on the old channel, on on the new");
    at = outs; un_init(); run(0.1f);
    ok(offs(at, 6) >= 3u && balanced(0), "INIT: the pad off, its notes off");
    knob[K_MP_PAD] = MP_SW; run(0.2f);

    /* devices: the cable bits name DEV n's port (the USB host on); to a computer, cable 0 */
    {
        char v[16];
        knob[K_MO_CHORDS] = MO_ALL + 2; run(0.05f); at = outs;
        uint32_t q0 = mo_w; key(5);
        ok(ons(at, 2) >= 3u, "CHORDS OUT DEV 2 with no USB host: to the computer still");
        int bits0 = 1; for (uint32_t i = q0; i != mo_w; i++) bits0 &= !(midi_out_q[i % (sizeof midi_out_q / sizeof midi_out_q[0])] & 0xF0u);
        ok(bits0, "no USB host: cable 0 (the computer's one)");
        uh.on = 1; uh.run = 1; uh.out_mps = 64; q0 = mo_w; key(5);
        int bits2 = 1, any = 0;
        for (uint32_t i = q0; i != mo_w; i++) { uint32_t pk = midi_out_q[i % (sizeof midi_out_q / sizeof midi_out_q[0])]; if ((pk >> 12 & 15u) == 9u || (pk >> 12 & 15u) == 8u) { any = 1; bits2 &= (pk >> 4 & 15u) == 2u; } }
        ok(any && bits2, "USB host on, CHORDS OUT DEV 2: its notes for port 2 alone");
        frame(); sw_val_text(K_MO_CHORDS, v); ok(!strcmp(v, "DEV 2"), "shown DEV 2 with no device there");
        knob[K_MP_BASS] = MP_BOTH + 3; frame(); sw_val_text(K_MP_BASS, v); ok(!strcmp(v, "+DEV 3"), "BASS OUT BOTH to DEV 3: +DEV 3");
        knob[K_MP_BASS] = MP_MIDI; frame(); sw_val_text(K_MP_BASS, v); ok(!strcmp(v, "MIDI ALL"), "MIDI ALL");
        knob[K_MP_BASS] = MP_SW; frame(); sw_val_text(K_MP_BASS, v); ok(!strcmp(v, "REEL"), "REEL (the firmware's own sound)");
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

    /* INIT and a preset leave MIDI OUT, PARTS and LANES */
    knob[K_MO_CLOCK] = 1; knob[K_MO_CHORDS] = MO_ALL; knob[K_MO_CH] = 7; knob[K_MO_LCC] = 95;
    knob[K_MP_BASS] = MP_MIDI + 1; knob[K_MP_BCH] = 9; knob[K_MP_PAD] = MP_BOTH; knob[K_MP_PCH] = 3; knob[K_MD_DRUMS] = MP_MIDI + 2; knob[K_MD_LANES] = ML_LANES;
    sw_init();
    ok(knob[K_MO_CLOCK] == 1 && knob[K_MO_CHORDS] == MO_ALL && knob[K_MO_CH] == 7 && knob[K_MO_LCC] == 95, "INIT leaves MIDI OUT");
    ok(knob[K_MP_BASS] == MP_MIDI + 1 && knob[K_MP_BCH] == 9 && knob[K_MP_PAD] == MP_BOTH && knob[K_MP_PCH] == 3 && knob[K_MD_DRUMS] == MP_MIDI + 2 && knob[K_MD_LANES] == ML_LANES, "and PARTS and LANES");
    {
        static uint8_t s[PR_SLOT_LEN]; uint16_t key_[K_FD_SLOT]; pr_keys(key_);
        knob[K_MO_CH] = 1; pr_pack(s); knob[K_MO_CH] = 11; knob[K_MP_BCH] = 12; pr_unpack(s, key_);
        ok(knob[K_MO_CH] == 11 && knob[K_MO_CLOCK] == 1 && knob[K_MP_BCH] == 12, "a preset loaded leaves MIDI OUT and PARTS");
        ok(!K_ID[K_MO_CLOCK] && !K_ID[K_MO_CH] && !K_ID[K_MP_BASS] && !K_ID[K_MD_LANES] && sw_no_macro(K_MO_CHORDS) && sw_no_macro(K_MP_BASS), "MIDI OUT, PARTS, LANES: in no preset, no macro");
    }
    ok(pb_at(7, PG_PARTS) == 5u && pb_at(7, PG_LANES) == 6u, "PARTS and LANES: GLO's fifth and sixth pages");

    printf("midiout_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
