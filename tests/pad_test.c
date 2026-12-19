/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the pad (app_host.py; make test). Off at power-on; with a LEVEL it holds the played chord's lowest notes
 * under the groove, heard but under it; OCTAVE and PITCH move it (PITCH a fifth at most either way); it follows a new
 * chord but not ANSWER's repeats; it lets go two bars after the last stab and then costs nothing; LEVEL OFF lets go;
 * an overload takes its notes before the stab's; presets keep it, and a slot from before it loads it off. */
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
static double all, cnt;
static float env_max;
static void run(float sec)
{
    static int32_t o[2 * BLOCK];
    int b = (int)(sec * 44100 / BLOCK);
    for (int i = 0; i < b; i++) {
        if (i % 23 == 0) { fm1_ms += 17; app_frame(fm1_ms); }
        app_audio_block(o, BLOCK, 0);
        for (int k = 0; k < PAD_V; k++) if (E.pad.v[k].env > env_max) env_max = E.pad.v[k].env;
        for (int j = 0; j < 2 * BLOCK; j++) { double v = o[j] / 32767.0; all += v * v; cnt++; }
    }
}
static int notes_now(float *out)                         /* the pad's sounding notes, low to high */
{
    int n = 0;
    for (int k = 0; k < PAD_V; k++) if (E.pad.v[k].gate > 0.0f) out[n++] = E.pad.v[k].note;
    for (int i = 1; i < n; i++) for (int j = i; j > 0 && out[j] < out[j - 1]; j--) { float t = out[j]; out[j] = out[j - 1]; out[j - 1] = t; }
    return n;
}
static int chord_lowest(int root, float *out)            /* what the pad should hold for a stab on root */
{
    float f[8];
    int n = chord_notes(&E.chord.p, root, f), m = 0;
    for (int i = 1; i < n; i++) for (int j = i; j > 0 && f[j] < f[j - 1]; j--) { float t = f[j]; f[j] = f[j - 1]; f[j - 1] = t; }
    for (int i = 0; i < n && m < PAD_NOTES; i++) if (!m || f[i] != out[m - 1]) out[m++] = f[i];
    return m;
}
static int streq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static int same_notes(const float *a, int na, const float *b, int nb)
{
    if (na != nb) return 0;
    for (int i = 0; i < na; i++) if (fabsf(a[i] - b[i]) > 0.01f) return 0;
    return 1;
}
int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
    knob[K_PATTERN] = PAT_SKANK;
    char v[16];
    float a[PAD_V], b[PAD_V];

    ok(knob[K_PD_LEVEL] == 0, "LEVEL OFF at power-on");
    sw_groove = 1; sw_restart = 1; env_max = 0; run(3);
    ok(env_max == 0.0f && !pad_count(&E.pad), "no pad at power-on");
    all = cnt = 0; run(4); double g0 = 10 * log10(all / cnt);

    knob[K_PD_LEVEL] = 12; all = cnt = 0; run(3); all = cnt = 0; run(4); double g1 = 10 * log10(all / cnt);
    printf("groove %.1f dB, with the pad %.1f dB\n", g0, g1);
    ok(pad_count(&E.pad) > 0, "LEVEL up: the pad plays");
    ok(g1 > g0 + 0.3 && g1 < g0 + 6.0, "heard, not louder than the groove");
    int na = notes_now(a), nb = chord_lowest((int)sw_root, b);
    ok(same_notes(a, na, b, nb), "it holds the chord's lowest notes (four at most)");
    ok(na <= PAD_NOTES && na >= 2, "two to four notes");

    /* OCTAVE and PITCH: the whole pad, PITCH a fifth either way at most */
    ok(fabsf(E.pad.shift + 12.0f) < 0.01f, "power-on: an octave under the chord");
    sw_val_text(K_PD_OCT, v); ok(streq(v, "-1"), "OCTAVE shows -1");
    knob[K_PD_OCT] = 4; run(0.05f); ok(fabsf(E.pad.shift - 24.0f) < 0.01f, "OCTAVE +2: two octaves up");
    sw_val_text(K_PD_OCT, v); ok(streq(v, "+2"), "OCTAVE shows +2");
    knob[K_PD_OCT] = 0; run(0.05f); ok(fabsf(E.pad.shift + 24.0f) < 0.01f, "OCTAVE -2: two octaves down");
    /* PITCH: musical intervals only (Theo): a fifth or a fourth down or up, or none */
    { static const float ST[5] = {-7, -5, 0, 5, 7}; static const char *const NM[5] = {"5TH DN", "4TH DN", "0", "4TH UP", "5TH UP"};
      ok(K_MAX[K_PD_PITCH] == 4u && knob[K_PD_PITCH] == 2u, "PITCH: five steps, none at power-on");
      knob[K_PD_OCT] = 2;
      for (int i = 0; i < 5; i++) { knob[K_PD_PITCH] = (uint8_t)i; run(0.05f); sw_val_text(K_PD_PITCH, v);
          ok(fabsf(E.pad.shift - ST[i]) < 0.01f && streq(v, NM[i]), "PITCH: each interval, named"); } }
    knob[K_PD_PITCH] = 3; run(0.05f); run(0.3f); ok(fabsf(E.pad.sh - E.pad.shift) < 0.01f, "it glides there, and arrives");
    knob[K_PD_OCT] = 1; knob[K_PD_PITCH] = 2; run(0.3f);

    /* a new chord: it follows; ANSWER's repeats (UP the scale): it stays on the chord played */
    sw_root = 53; run(1.2f);
    na = notes_now(a); nb = chord_lowest(53, b); ok(same_notes(a, na, b, nb), "a new root: the pad follows it");
    knob[K_AN_MODE] = 4; knob[K_AN_SPACE] = 3; knob[K_AN_VARY] = AN_FIFTH; run(2);
    na = notes_now(a); ok(same_notes(a, na, b, nb), "ANSWER UP's repeats don't move it");
    knob[K_AN_MODE] = 0; run(0.5f);

    /* stopped: it lets go two bars after the last stab, swells out, then costs nothing */
    sw_groove = 0; ev_put(EV_RELEASE, 0);
    float bar = 16.0f * sw_step_s;
    run(1.5f * bar); ok(pad_count(&E.pad) > 0, "stopped: it holds on a while");
    run(0.7f * bar + 0.1f); ok(!pad_count(&E.pad), "two bars after the last stab: it lets go");
    run(8); { int idle = 1; for (int k = 0; k < PAD_V; k++) idle &= E.pad.v[k].env == 0.0f; ok(idle, "then silent: nothing left running"); }

    /* LEVEL OFF while it sounds: it lets go */
    sw_groove = 1; sw_restart = 1; run(1.5f); ok(pad_count(&E.pad) > 0, "PLAY again: it comes back");
    knob[K_PD_LEVEL] = 0; run(0.5f); ok(!pad_count(&E.pad), "LEVEL OFF: it lets go");
    knob[K_PD_LEVEL] = 12; run(1.5f);

    /* an overload: the pad's notes go before the stab's */
    {
        int p0 = pad_count(&E.pad), r0 = E.chord.room;
        sw_overload(250u);
        ok(pad_count(&E.pad) == p0 - 1 && E.pad.room == p0 - 1 && E.chord.room == r0, "an overload: a pad note goes first, the stab keeps its room");
        for (int i = 0; i < 3000; i++) sw_overload(250u);
        ok(pad_count(&E.pad) == 0 && E.pad.room == 0, "more: the pad down to one, then (no stab sounding to give room) its last");
        for (int i = 0; i < 4000; i++) sw_overload(100u);
        ok(E.chord.room == SW_VOICES && E.pad.room == p0, "calm again (seconds): the stab's room, then all the pad's");
        ok(pad_count(&E.pad) == p0, "and the pad's notes sound again (its chord still holds), not just its room (Theo)");
    }

    /* the guard gives back at 80-90 % (under its 92 % line, with a margin), and backs off if a note comes back too soon */
    {
        const int S = 44100 / 128 /* (HALF_FRAMES) */;
        int p0 = pad_count(&E.pad), i;
        for (i = 0; i < 10 * S; i++) sw_overload(100u);   /* (a long calm: the backoff forgotten) */
        sw_overload(250u); ok(pad_count(&E.pad) == p0 - 1, "a note shed");
        for (i = 0; i < S - 2; i++) sw_overload(220u);
        ok(pad_count(&E.pad) == p0 - 1, "86 %: not back before a second");
        for (i = 0; i < 3; i++) sw_overload(220u);
        ok(pad_count(&E.pad) == p0, "86 % for a second: back (it used to want 80 %)");
        for (i = 0; i < 2 * S; i++) sw_overload(228u);
        ok(pad_count(&E.pad) == p0, "89 %: kept");
        for (i = 0; i < 40; i++) sw_overload(250u);    /* (shed again straight after coming back) */
        int p1 = pad_count(&E.pad);
        ok(p1 < p0, "shed again");
        for (i = 0; i < S + 2; i++) sw_overload(200u);
        ok(pad_count(&E.pad) == p1, "shed again soon after it came back: the next waits longer than a second");
        for (i = 0; i < 2 * S; i++) sw_overload(200u);
        ok(pad_count(&E.pad) > p1, "but comes back after the longer wait");
        for (i = 0; i < 20 * S; i++) sw_overload(100u);
        ok(pad_count(&E.pad) == p0, "all back after a calm stretch");
    }

    /* PAD NOTES: 1 the root, 2 the root and its fifth, 4 at power-on (old presets unchanged) */
    {
        ok(K_MAX[K_PD_NOTES] == 3 && streq(K_NAME[K_PD_NOTES], "PAD NOTES") && streq(PR_KEY_NAME[K_PD_NOTES], "PAD NOTES") && K_ID[K_PD_NOTES] == 136, "PAD NOTES: its names, range and ID");
        ok(!sw_spare(K_PD_NOTES), "no longer a spare knob");
        int p0 = pad_count(&E.pad), i, root = 0, fifth = 0;
        ok(p0 == 4 && E.pad.max == 4, "power-on: 4 notes");
        knob[K_PD_NOTES] = 1; run(0.5f);
        ok(pad_count(&E.pad) == 2, "2: two notes");
        for (i = 0; i < PAD_V; i++) if (E.pad.v[i].gate > 0.0f) {
            float d = E.pad.v[i].note - E.pad.want[0];
            if (d > -0.01f && d < 0.01f) root = 1;
            else if (((int)(d + 0.5f)) % 12 == 7) fifth = 1;
        }
        ok(root && fifth, "2: the root and its fifth (the dub bed)");
        ok(E.pad.nwant == 4, "the chord itself kept whole (MIDI OUT +PAD)");
        knob[K_PD_NOTES] = 0; run(0.5f);
        ok(pad_count(&E.pad) == 1, "1: the root alone");
        knob[K_PD_NOTES] = 3; for (i = 0; i < 20 * (44100 / 128 /* (HALF_FRAMES) */); i++) sw_overload(100u); run(0.5f);
        ok(pad_count(&E.pad) == 4, "4 again: all four back");
    }

    /* presets: PAD's four in a slot's knob list (LEVEL's and TONE's FINE eighths too); a slot from before it loads it off */
    {
        static uint8_t s[512];
        uint32_t k;
        ok(pr5_fine_at(K_ID[K_PD_LEVEL]) < PS5_FINE && pr5_fine_at(K_ID[K_PD_TONE]) < PS5_FINE, "LEVEL's and TONE's eighths kept (v5)");
        knob[K_PD_LEVEL] = 9; knob[K_PD_OCT] = 3; knob[K_PD_PITCH] = 3; knob[K_PD_TONE] = 15; knob_f[K_PD_LEVEL] = 5; knob_f[K_PD_TONE] = 3;
        pr_pack(s);
        knob[K_PD_LEVEL] = 0; knob[K_PD_OCT] = 1; knob[K_PD_PITCH] = 7; knob[K_PD_TONE] = 8; knob_f[K_PD_LEVEL] = knob_f[K_PD_TONE] = 0;
        pr_unpack(s, 0);
        ok(knob[K_PD_LEVEL] == 9 && knob[K_PD_OCT] == 3 && knob[K_PD_PITCH] == 3 && knob[K_PD_TONE] == 15 && knob_f[K_PD_LEVEL] == 5 && knob_f[K_PD_TONE] == 3, "a v5 slot keeps PAD, LEVEL's and TONE's FINE");
        knob[K_PD_LEVEL] = 9; knob[K_PD_OCT] = 3; knob[K_PD_PITCH] = 3; knob[K_PD_TONE] = 15; knob_f[K_PD_LEVEL] = 5; knob_f[K_PD_TONE] = 3;
        pr_pack4(s);                                    /* (a v4 slot: the IDs 129's semitones were kept under) */
        knob[K_PD_LEVEL] = 0; knob[K_PD_OCT] = 1; knob[K_PD_PITCH] = 7; knob[K_PD_TONE] = 8; knob_f[K_PD_LEVEL] = knob_f[K_PD_TONE] = 0;
        pr_unpack(s, 0);
        ok(knob[K_PD_LEVEL] == 9 && knob[K_PD_OCT] == 3 && knob[K_PD_PITCH] == 3 && knob[K_PD_TONE] == 15, "a slot keeps PAD");
        ok(knob_f[K_PD_LEVEL] == 5 && knob_f[K_PD_TONE] == 3, "and LEVEL's and TONE's FINE");
        {   /* a slot from the semitone PITCH (ID 129, 7: none): the nearest interval */
            static const uint8_t ST[6] = {12, 7, 0, 9, 14, 3}, WANT[6] = {3, 2, 0, 2, 4, 1};
            for (int j = 0; j < 6; j++) {
                for (k = 0; k < s[1]; k++) if (s[240 + 2 * k] == K_ID[K_PD_PITCH]) { s[240 + 2 * k] = 129u; s[241 + 2 * k] = ST[j]; }
                for (k = 0; k < s[1]; k++) if (s[240 + 2 * k] == 129u) s[241 + 2 * k] = ST[j];
                pr_unpack(s, 0); ok(knob[K_PD_PITCH] == WANT[j], "an old PITCH in semitones: the nearest interval");
            }
        }
        for (k = 0; k < s[1]; k++) if ((s[240 + 2 * k] >= K_ID[K_PD_LEVEL] && s[240 + 2 * k] <= K_ID[K_PD_TONE]) || s[240 + 2 * k] == 129u || s[240 + 2 * k] == K_ID[K_PD_PITCH]) s[240 + 2 * k] = 0;   /* (as a slot from before PAD) */
        knob[K_PD_LEVEL] = 9; pr_unpack(s, 0);
        ok(knob[K_PD_LEVEL] == 0 && knob[K_PD_OCT] == 1 && knob[K_PD_PITCH] == 2 && knob[K_PD_TONE] == 8, "a slot from before PAD: the pad as at power-on (off)");
    }
    /* the tables line up: PAD's names, short names, ranges and power-on values where its knobs are, the last where it was */
    ok(streq(K_NAME[K_PD_LEVEL], "PAD LEVEL") && streq(K_NAME[K_PD_TONE], "PAD TONE") && streq(PR_KEY_NAME[K_PD_PITCH], "PAD PITCH"), "PAD's names in place");
    ok(streq(K_SHORT[K_PD_OCT], "POCT") && streq(K_SHORT[K_COUNT - 1], "BOOT") && streq(K_NAME[K_COUNT - 1], "POWER ON") && streq(PR_KEY_NAME[K_COUNT - 1], "POWER ON"), "short names and names end where they should");
    ok(K_MAX[K_PD_OCT] == 4 && K_MAX[K_PD_TONE] == 20 && K_MAX[K_PR_START] == 1 && K_MAX[K_BS_MOVE] == 20, "ranges in place");
    ok(streq(PAGE_NAME[PG_PAD], "PAD") && streq(PAGE_NAME[PG_BASS], "BASS") && streq(PAGE_NAME[PG_ABOUT], "ABOUT") && PG_PAD * 4u == K_PD_OCT && PG_MIXER * 4u + 3u == K_PD_LEVEL, "the PAD page where its knobs are (its LEVEL on MIXER)");
    printf("pad: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
