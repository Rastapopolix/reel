/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the reels (app_host.py; make test). The pages' knobs show and set the top reel's own; the head writes; the tape
 * plays each note once a pass, at SPEED and DECK SPEED; DRIFT, HALF, WEAR, FREEZE; REC onto a reel, its own length or as
 * played; AUTO; a MIDI clock followed exactly; the mutes; the overload guard. It also prints what each sound costs here on
 * the PC against one PAD note, a guide only: the FM-1 is the measure. */
#include <stdio.h>
#include <math.h>
#include <time.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }

static float peak, step_max, last;
static int most;
static void block(void)
{
    static int32_t o[2 * BLOCK];
    app_audio_block(o, BLOCK, 0);
    for (int i = 0; i < 2 * BLOCK; i++) {
        float s = (float)o[i] / 32767.0f, d = fabsf(s - last);
        if (fabsf(s) > peak) peak = fabsf(s);
        if (i & 1) { if (d > step_max) step_max = d; last = s; }
    }
    if (E.reels->sounding > most) most = E.reels->sounding;
}
#define HALF_FRAMES 128
static uint32_t blocks;
static void frame(void) { fm1_ms += 17; app_frame(fm1_ms); }
static void run(float sec) { int b = (int)(sec * 44100 / BLOCK); for (int i = 0; i < b; i++) { if (blocks++ % 23u == 0u) frame(); block(); } }
static int held_n(void) { int n = 0; for (int k = 0; k < RL_V; k++) if (E.reels->v[k].gate > 0.0f) n++; return n; }
static double cost(int sound, int voices)               /* the reels' share of a block, here */
{
    static Reels R; float l[BLOCK], r[BLOCK], el[BLOCK], er[BLOCK], v[BLOCK]; clock_t t; int i;
    reels_init(&R); R.cap = voices;
    for (i = 0; i < RL_BUSES; i++) R.b[i] = (RlBus){ .level = 0.8f, .cut = 1700.0f, .att = 0.1f, .rel = 1.0f, .sound = sound };
    for (i = 0; i < voices; i++) reels_note(&R, i % 6, 40.0f + (float)(i * 5 % 36), 0.7f, 100.0f, 1.0f);
    t = clock();
    for (i = 0; i < 20000; i++) { for (int j = 0; j < BLOCK; j++) l[j] = r[j] = el[j] = er[j] = v[j] = 0.0f; reels_block(&R, l, r, el, er, v, BLOCK); }
    return (double)(clock() - t) / CLOCKS_PER_SEC / 20000.0;
}
static void tap(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; frame(); fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; frame(); }

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); sw_pal = 2; sw_theme(); /* (SUNSET: the old deck, its ring turned as the knob; MOSAIC: mosaic_test.c) */ flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;

    ok(pb_at(PB_ARP, PG_REEL) == 1u && pb_at(PB_ARP, PG_REEL2) == 2u && pb_at(PB_ARP, PG_REEL3) == 3u, "REEL, REEL 2, REEL 3: ARP's pages (the reels' button)");
    {   /* REEL 2, REEL 3: the top reel's own, shown and set; LOOP LENGTH stretches the phrase */
        char v[16];
        rl_clear(); rl_reel[3].len = 8u * RL_TPB; rl_reel[3].speed = 25u; rl_reel[3].pan = 4u;
        (void)rl_add(3, 2u * RL_TPB, RL_TPB, 60, 20); (void)rl_add(3, 6u * RL_TPB, 2u * RL_TPB, 62, 20);
        knob[K_RL_RING] = 3; frame(); frame();
        sw_val_text(K_RL_PAN, v);
        ok(knob[K_RL_SPEED] == 0u && knob[K_RL_LOOP] == 7u && !strcmp(v, "L6"), "the top reel's shown: HALF, 8 beats, L6");
        knob[K_RL_LOOP] = 15u; knob[K_RL_DRIFT] = 7u; knob[K_RL_FRZ] = 1u; frame(); frame();
        ok(rl_reel[3].len == 16u * RL_TPB && rl_note[1].at == 12u * RL_TPB && rl_note[1].len == 4u * RL_TPB && rl_reel[3].drift == 7u && (rl_reel[3].flags & RLF_FROZEN), "turned: the loop 16 beats, its notes stretched; DRIFT; FROZEN");
        knob[K_RL_RING] = 4; frame(); frame();
        ok(knob[K_RL_LOOP] == 0u && knob[K_RL_DRIFT] == 0u && knob[K_RL_FRZ] == 0u && rl_reel[3].drift == 7u, "another reel at the top: its own shown, the last one left");
        knob[K_RL_AGE] = 10u; knob[K_RL_TONE] = 15u; knob[K_RL_ECHO] = 3u; frame(); frame();
        ok(knob[K_RL_AGE] == 10u && rl_reel[4].age > 0x7000u && rl_reel[4].age < 0x9000u && rl_reel[4].tone == 15u && rl_reel[4].echo == 3u, "AGE half way, TONE, ECHO SEND: set");
        knob[K_RL_AGE] = 19u; frame(); frame(); ok(rl_reel[4].age < RL_AGE_MAX && knob[K_RL_AGE] == 19u, "AGE all the way: worn, not gone");
        knob[K_RL_AGE] = 0u; frame(); frame(); ok(!rl_reel[4].age, "AGE turned back: new again");
        sw_val_text(K_RL_SPEED, v); ok(!strcmp(v, "NORMAL"), "SPEED in the middle: NORMAL");
        sw_val_text(K_RL_DRIFT, v); knob[K_RL_DRIFT] = 7u; frame(); { char w[16]; sw_val_text(K_RL_DRIFT, w); ok(!strcmp(v, "OFF") && !strcmp(w, "0.35%") && rl_reel[4].drift == 7u, "DRIFT: OFF, 0.35%"); } knob[K_RL_DRIFT] = 0u;
        frame(); rl_clear(); knob[K_RL_RING] = 0; frame();
    }
    {   /* REEL: RING, PLACE, PITCH, LENGTH, stopped: the note at the head written; playing: PLACE slips */
        char v[16];
        ok(!K_ID[K_RL_RING] && !K_ID[K_RL_PLACE] && !K_ID[K_RL_PITCH] && !K_ID[K_RL_LEN] && sw_no_macro(K_RL_PITCH), "REEL's knobs: not settings (the tape is saved), no macro aims there");
        sw_page = PG_REEL; frame();
        sw_page = PG_SPACE; sw_turned = K_CHORUS + 1u; sw_turned_ms = fm1_ms; frame(); fm1_in.enc_steps[1] = 1; frame(); fm1_in.enc_steps[1] = 0; frame(); frame(); frame();
        ok(sw_page == PG_SPACE && sw_turned == K_CHORUS + 1u && REC.knobs_on && !strcmp(REC.k_tabs[0], "REEL F") && REC.dk_dim, "ALGORITHM: the ring, from any page; the page and its dials stay, the foot names the reel");
        for (int q = 0; q < 100; q++) frame();
        ok(!REC.dk_dim && !strcmp(REC.k_tabs[0], "SPACE"), "a moment later: the page's foot again"); sw_page = PG_REEL; frame();
        ok(knob[K_RL_RING] == 5u, "RING right: the ring turns right (clockwise), F comes up from the left, round past A");
        fm1_in.enc_steps[1] = -3; frame(); fm1_in.enc_steps[1] = 0; frame();
        ok(knob[K_RL_RING] == 2u && REC.dk_sel == 2u, "RING left three: the ring turns left, C at the top");
        sw_val_text(K_RL_PLACE, v); ok(!strcmp(v, "EMPTY"), "an empty reel: PLACE EMPTY");
        knob[K_RL_PITCH] = 1; frame(); frame();
        ok(rl_reel[2].len == 19u * RL_TPB && rl_reel[2].n == 1u && rl_note[rl_first(2)].note == 60u && knob[K_RL_PITCH] == 37u, "PITCH from NONE: a note at the head, the last pitch (C4); the reel its own length (19 beats)");
        fm1_in.enc_steps[3] = 5; frame(); fm1_in.enc_steps[3] = 0; frame();
        sw_val_text(K_RL_PLACE, v); ok(rl_cur[2] == 5u && !strcmp(v, "1:6") && knob[K_RL_PITCH] == 0u, "PLACE: the head five 16ths on, nothing there");
        knob[K_RL_PITCH] = 1; frame(); ok(knob[K_RL_PITCH] == 37u, "from NONE: the last pitch"); knob[K_RL_PITCH] = 40; frame(); knob[K_RL_LEN] = 7; frame(); frame();
        ok(rl_reel[2].n == 2u && rl_note[rl_first(2) + 1u].at == 5u * RL_TPB / 4u && rl_note[rl_first(2) + 1u].len == 2u * RL_TPB, "a second note there, LENGTH 1/2");
        fm1_in.enc_steps[3] = -5; frame(); fm1_in.enc_steps[3] = 0; frame();
        ok(knob[K_RL_PITCH] == 37u, "back to the first: PITCH shows it");
        knob[K_RL_PITCH] = 0; frame(); frame();
        ok(rl_reel[2].n == 1u && rl_note[rl_first(2)].note == 63u, "PITCH to NONE: that note gone");
        fm1_in.enc_steps[3] = -1; frame(); fm1_in.enc_steps[3] = 0; frame();
        ok(rl_cur[2] == 75u, "PLACE back past the start: the reel's last 16th");
        sw_groove = 1; frame(); { float p0 = rl_ph[2] < 0.0f ? 0.0f : rl_ph[2]; fm1_in.enc_steps[3] = 2; frame(); fm1_in.enc_steps[3] = 0;
        ok(fabsf(rl_ph[2] - (p0 + 2.0f * RL_TPB / 4.0f)) < 0.01f && rl_cur[2] == 75u, "playing: PLACE slips the loop two 16ths, the head stays"); }
        sw_groove = 0; frame(); rl_clear(); knob[K_RL_RING] = 0; sw_page = PG_DECK; frame();
    }
    {   /* six full reels: capped, no clip, no click; STOP lets them all go */
        rl_clear();
        for (uint32_t r = 0; r < 6u; r++) { rl_reel[r].len = (uint16_t)(RL_LEN[r] * RL_TPB / 2u); for (uint32_t k = 0; k < 14u; k++) (void)rl_add(r, k * rl_reel[r].len / 14u, 5u * RL_TPB, 43u + (k * 5u + r * 7u) % 32u, 22); }
        frame(); ok(E.reels->cap == RL_CAP, "at most 28 notes held");
        sw_groove = 1; sw_restart = 1; most = 0; peak = 0; run(20.0f);
        ok(most > 20, "PLAY: the reels sound"); ok(held_n() <= RL_CAP, "the cap holds");
        ok(peak > 0.05f && peak < 0.99f, "six full reels do not clip"); ok(step_max < 0.25f, "a note taken does not click");
        printf("  six full reels: most %d sounding, peak %.2f\n", most, peak);
        for (int k = 0; k < 12; k++) { sw_overload(250u); for (int j = 0; j < 80; j++) sw_overload(230u); run(0.2f); }
        ok(E.reels->cap < RL_CAP - 6 && E.reels->cap >= RL_CAP_LOW, "too much for the FM-1: the cap comes down a note at a time");
        for (int j = 0; j < 60 * 44100 / HALF_FRAMES; j++) sw_overload(180u);
        ok(E.reels->cap == RL_CAP, "and back when it is calm");
        sw_groove = 0; run(0.2f); ok(held_n() == 0, "STOP: every note let go");
        run(30.0f); ok(E.reels->sounding == 0, "and then silent: nothing to make");
    }
    {   /* the tape: a note at a reel's start sounds once a pass, at its pitch with SPEED, held its length */
        int passes = 0, was = 0; float pitch = 0.0f;
        rl_clear();
        rl_reel[2].len = 4u * RL_TPB; rl_reel[2].speed = RL_SPEED0 + 7u; (void)rl_add(2, 0, RL_TPB, 48, 31);
        sw_groove = 1; sw_restart = 1;
        for (int b = 0; b < (int)(8.0f * 4.0f * 4.0f * sw_step_s * 44100.0f / BLOCK); b++) {   /* (eight passes of four beats) */
            if (blocks++ % 23u == 0u) frame();
            block();
            int g = held_n();
            if (g && !was) { passes++; for (int k = 0; k < RL_V; k++) if (E.reels->v[k].gate > 0.0f) pitch = E.reels->v[k].note; }
            was = g;
        }
        ok(passes >= 11 && passes <= 13, "a reel of four beats at SPEED +7: once a pass, the tape 1.5 times as fast (12 in 8 passes' time)");
        ok(pitch == 55.0f, "SPEED +7: the note a fifth up");
        {   /* DECK SPEED: every reel, pitch and time; the keys not */
            knob[K_DK_SPEED] = 0; run(3.0f); float p0 = rl_ph[2]; int n0 = 0; double go = 0.0; p0 = rl_ph[2];
            for (int b = 0; b < (int)(16.0f * sw_step_s * 44100.0f / BLOCK); b++) { if (blocks++ % 23u == 0u) frame(); float q0 = rl_ph[2]; block(); float d = rl_ph[2] - q0; if (d < 0) d += 4.0f * RL_TPB; go += d; n0++; }
            ok(fabs(go - 4.0 * RL_TPB * 0.5 * RL_RATE[RL_SPEED0 + 7u]) < 3.0, "DECK SPEED an octave down: half as fast");
            ok(E.reels->bend_now < -11.9f, "and an octave down, glided there");
            knob[K_DK_SPEED] = RL_SPEED0; run(3.0f);
        }
        printf("  a reel of 4 beats over 8 passes: %d notes, at %.0f\n", passes, pitch);
        {   /* DRIFT: two reels alike but one 1 % fast slide apart; HALF: half the speed */
            sw_groove = 0; run(0.1f); rl_clear();
            for (int r = 0; r < 3; r++) { rl_reel[r].len = 16u * RL_TPB; (void)rl_add(r, 0, 6, 60, 10); }
            rl_reel[1].drift = 20; rl_reel[2].speed = 25;
            sw_groove = 1; run(20.0f);
            float t0 = rl_ph[0], d = rl_ph[1] - t0, beats = 20.0f / (4.0f * sw_step_s);   /* (the beats played, about) */
            while (d < -8.0f * RL_TPB) d += 16.0f * RL_TPB;
            printf("  DRIFT 20 over %.0f beats: %.1f ticks ahead (1 %%: %.1f); HALF at %.1f of %.1f\n", beats, d, beats * RL_TPB * 0.01f, rl_ph[2], t0);
            ok(fabsf(d - beats * RL_TPB * 0.01f) < 3.0f, "DRIFT 20: 1 % fast, sliding ahead");
            { float h = rl_ph[2] * 2.0f, w = rl_ph[0]; while (h - w > 8.0f * RL_TPB) h -= 16.0f * RL_TPB; while (w - h > 8.0f * RL_TPB) h += 16.0f * RL_TPB;
              ok(fabsf(h - w) < 1.0f, "HALF: half the speed"); }
            sw_groove = 0; run(0.1f); rl_clear(); rl_reel[2].len = 4u * RL_TPB; (void)rl_add(2, 0, RL_TPB, 48, 31); sw_groove = 1;
        }
        {   /* SOUND and PAN: each reel's own */
            sw_groove = 0; run(0.1f); rl_clear();
            rl_reel[0].len = rl_reel[1].len = 8u * RL_TPB; rl_reel[0].sound = RS_FM; rl_reel[0].pan = 0; rl_reel[1].sound = RS_SINE; rl_reel[1].pan = 15;
            (void)rl_add(0, 0, RL_TPB, 60, 20); (void)rl_add(1, 0, RL_TPB, 67, 20); frame();
            sw_groove = 1; run(0.3f);
            int fm = 0, sn = 0;
            for (int k = 0; k < RL_V; k++) { const RlVoice *v = &E.reels->v[k]; if (v->gate <= 0.0f) continue;
                if (v->note == 60.0f && v->snd == RS_FM && v->bus == 0) fm++;
                if (v->note == 67.0f && v->snd == RS_SINE && v->bus == 1) sn++; }
            ok(fm == 1 && sn == 1 && E.reels->b[0].pan == -1.0f && E.reels->b[1].pan == 0.5f, "each reel's notes in its own SOUND, at its own PAN (hard left; half right)");
            sw_groove = 0; run(0.1f); rl_clear(); rl_reel[2].len = 4u * RL_TPB; rl_reel[2].speed = RL_SPEED0 + 7u; (void)rl_add(2, 0, RL_TPB, 48, 31); sw_groove = 1;
        }
        {   /* WEAR: older each pass; darker, quieter, notes missing; FROZEN stops it; worn out, the reel is free */
            sw_groove = 0; run(0.1f); rl_clear();
            rl_reel[0].len = rl_reel[1].len = RL_TPB; rl_reel[0].wear = rl_reel[1].wear = 20;
            (void)rl_add(0, 0, 6, 60, 20); (void)rl_add(1, 0, 6, 64, 20);
            sw_groove = 1; run(4.0f * sw_step_s * 10.0f);    /* (ten passes: a beat each) */
            uint16_t a10 = rl_reel[0].age;
            rl_reel[1].flags = RLF_FROZEN; uint16_t f10 = rl_reel[1].age;
            ok(a10 >= 8u * 20u * 82u && a10 <= 12u * 20u * 82u, "WEAR 100 %: older each pass (about 1640 a pass)");
            float br = 1.0f, vel = 1.0f; int heard = 0;
            for (int b = 0; b < (int)(4.0f * sw_step_s * 20.0f * 44100.0f / BLOCK); b++) {   /* (twenty passes more) */
                if (blocks++ % 23u == 0u) frame();
                block();
                for (int k = 0; k < RL_V; k++) { const RlVoice *v = &E.reels->v[k]; if (v->gate > 0.0f && fabsf(v->note - 60.0f) < 1.0f && v->vel > 0.05f) { heard++; br = v->br; vel = v->vel; } }
            }
            printf("  WEAR: age %u after ten passes; the last note heard at brightness %.2f, velocity %.2f\n", a10, br, vel);
            ok(br < 0.8f && vel < 0.6f, "worn: darker and quieter");
            {   /* WOW: a worn reel's held note wavers as it holds; a new reel's is steady */
                static Reels W; reels_init(&W); W.cap = 8; W.b[0] = (RlBus){ .level = 0.8f, .cut = 1700.0f, .att = 0.01f, .rel = 1.0f, .sound = RS_SINE };
                int k1 = reels_note(&W, 0, 60.0f, 0.5f, 3.0f, 1.0f), k2 = reels_note(&W, 0, 60.0f, 0.5f, 3.0f, 1.0f);
                float l[BLOCK], rr[BLOCK], el[BLOCK], er[BLOCK], vv[BLOCK], lo1 = 1e9f, hi1 = 0.0f, lo2 = 1e9f, hi2 = 0.0f;
                W.v[k1].wd = 0.4f;
                for (int b = 0; b < 1500; b++) {
                    for (int j = 0; j < BLOCK; j++) l[j] = rr[j] = el[j] = er[j] = vv[j] = 0.0f;
                    reels_block(&W, l, rr, el, er, vv, BLOCK);
                    if (W.v[k1].inc[0] < lo1) lo1 = W.v[k1].inc[0]; if (W.v[k1].inc[0] > hi1) hi1 = W.v[k1].inc[0];
                    if (W.v[k2].inc[0] < lo2) lo2 = W.v[k2].inc[0]; if (W.v[k2].inc[0] > hi2) hi2 = W.v[k2].inc[0];
                }
                float c1 = 1200.0f * log2f(hi1 / lo1), c2 = 1200.0f * log2f(hi2 / lo2);
                printf("  WOW: a worn note swings %.0f cents as it holds, a new one %.1f\n", c1, c2);
                ok(c1 > 40.0f && c1 < 150.0f && c2 < 0.5f, "a worn reel's held note wavers (wow and flutter); a new reel's doesn't");
            }
            ok(rl_reel[1].age == f10, "FROZEN: no older");
            run(4.0f * sw_step_s * 20.0f); frame(); frame();
            ok(!rl_reel[0].len && !rl_reel[0].n && rl_reel[1].len, "worn out: the reel gone, free again (the frozen one stays)");
            sw_groove = 0; run(0.1f); rl_clear(); rl_reel[2].len = 4u * RL_TPB; rl_reel[2].speed = RL_SPEED0 + 7u; (void)rl_add(2, 0, RL_TPB, 48, 31); sw_groove = 1;
        }
        {   /* REC on a REEL page: onto the reel at the top; an empty one its own length; the key's note as played */
            sw_groove = 0; run(0.1f); rl_clear(); knob[K_RL_RING] = 3; knob[K_KMODE] = KM_NOTES; sw_page = PG_REEL; frame(); frame();
            fm1_in.buttons |= 1u << SW_BTN_TAP; fm1_in.pressed |= 1u << SW_BTN_TAP; frame(); fm1_in.buttons &= ~(1u << SW_BTN_TAP); fm1_in.released |= 1u << SW_BTN_TAP; frame();
            ok(rl_arm == 4u && sw_groove && rl_reel[3].len == 23u * RL_TPB && !lp_arm, "REC on REEL: armed onto D, its 23 beats, PLAY started, the pulse not armed");
            run(4.0f * sw_step_s * 2.3f);               /* (about two beats in) */
            uint32_t ky = 0; while (sw_key_black(ky)) ky++;
            float p0 = rl_ph[3];
            fm1_in.notes |= 1u << ky; fm1_in.notes_pressed |= 1u << ky; frame(); fm1_in.notes_pressed = 0;
            run(4.0f * sw_step_s * 1.5f);               /* (held a beat and a half) */
            fm1_in.notes &= ~(1u << ky); frame(); block(); frame();
            ok(rl_reel[3].n == 1u && fabsf((float)rl_note[0].at - p0) < 6.0f && fabsf((float)rl_note[0].len - 1.5f * RL_TPB) < 4.0f && rl_note[0].note == 41u + ky,
               "a key while armed: its note where the tape was, as long as it was held");
            printf("  REC: the note at %u (tape at %.1f), %u ticks long\n", rl_note[0].at, p0, rl_note[0].len);
            fm1_in.buttons |= 1u << SW_BTN_TAP; fm1_in.pressed |= 1u << SW_BTN_TAP; frame(); fm1_in.buttons &= ~(1u << SW_BTN_TAP); fm1_in.released |= 1u << SW_BTN_TAP; frame();
            ok(!rl_arm, "REC again: disarmed");
            sw_groove = 0; run(0.1f); rl_clear(); knob[K_RL_RING] = 0; sw_page = PG_DECK; frame();
            rl_reel[2].len = 4u * RL_TPB; rl_reel[2].speed = RL_SPEED0 + 7u; (void)rl_add(2, 0, RL_TPB, 48, 31); sw_groove = 1;
        }
        {   /* AUTO: off, nothing; on, a loop at once, then every AUTO RATE bars, notes from the scale */
            sw_groove = 0; run(0.1f); rl_clear(); knob[K_SCALE] = SC_PENT_MIN; knob[K_KEY] = 2;
            sw_groove = 1; run(4.0f * 4.0f * sw_step_s * 3.0f);
            ok(!rl_count(), "AUTO OFF: no loops made");
            ok(K_ID[K_AU_ON] == 143u && K_ID[K_AU_RANGE] == 146u, "AUTO saved (IDs 143 .. 146)");

            knob[K_AU_ON] = 1; knob[K_AU_RATE] = 20; knob[K_AU_DENS] = 2; frame(); frame();
            int made = 0; for (int r = 0; r < 6; r++) made += rl_reel[r].len != 0;
            ok(made == 1 && rl_count() >= 1u && rl_count() <= 3u, "AUTO ON: a loop at once, up to three notes (DENSITY 3)");
            run(4.0f * 4.0f * sw_step_s * 6.5f); frame();
            made = 0; for (int r = 0; r < 6; r++) made += rl_reel[r].len != 0;
            int inscale = 1; for (uint32_t k = 0; k < rl_count(); k++) inscale &= (SCALE_BITS[SC_PENT_MIN] >> ((rl_note[k].note + 12u - 2u) % 12u)) & 1u;
            ok(made >= 3 && made <= 5 && inscale, "every two bars another, each on its own reel, the notes in the scale and key");
            printf("  AUTO: %d reels after about 6 bars, %u notes\n", made, rl_count());
            knob[K_AU_ON] = 0; knob[K_SCALE] = SC_MINOR; knob[K_KEY] = 0; frame();
            sw_groove = 0; run(0.1f); rl_clear(); rl_reel[2].len = 4u * RL_TPB; rl_reel[2].speed = RL_SPEED0 + 7u; (void)rl_add(2, 0, RL_TPB, 48, 31); sw_groove = 1;
        }
        {   /* AUTO 2: WALK's line, REPLY's phrase, neither a semitone from another reel */
            static const uint8_t ON[3] = {60, 63, 67};
            RlNote c[RL_CALL];
            int steps = 1, wide = 0, in = 1, clash = 0, notes = 0, n60 = 0;
            ok(K_ID[K_AU_WRITE] == 172u && K_ID[K_AU_LEAP] == 173u && knob0[K_AU_WRITE] == AW_RANDOM, "AUTO 2 saved (IDs 172, 173); RANDOM at power-on");
            sw_groove = 0; run(0.1f); rl_clear(); knob[K_SCALE] = SC_MINOR; knob[K_KEY] = 0; knob[K_AU_DENS] = 3; knob[K_AU_RANGE] = 1; knob[K_AU_WRITE] = AW_WALK;
            for (int leap = 0; leap <= 20; leap += 20) {
                knob[K_AU_LEAP] = (uint8_t)leap;
                for (int t = 0; t < 400; t++) {         /* (alone: only its own steps) */
                    rl_clear(); for (int r = 1; r < 6; r++) rl_reel[r].len = 24, rl_reel[r].flags = RLF_FROZEN;
                    rl_auto_make();
                    uint32_t lo = 127, hi = 0; for (uint32_t k = 0; k < rl_reel[0].n; k++) { uint32_t x = rl_note[k].note; in &= au_in(x) && x >= 48u && x <= 72u; if (x < lo) lo = x; if (x > hi) hi = x; }
                    if (rl_reel[0].n != 4u) steps = 0;
                    if (!leap && hi - lo > 6u) steps = 0;   /* (three steps of a scale) */
                    if (leap && hi - lo > 6u) wide++;
                }
            }
            ok(in && steps, "WALK: four notes in the scale and range; LEAP 0: step by step");
            ok(wide > 200, "  LEAP 20: wide");
            knob[K_AU_LEAP] = 6; rl_clear();
            for (int t = 0; t < 600; t++) {
                rl_auto_make(); for (int r = 0; r < 6; r++) rl_reel[r].age = (uint16_t)(rl_reel[r].age + 100u);
                for (uint32_t r = 0, f = 0; r < 6u; f += rl_reel[r].n, r++) for (uint32_t k = 0; k < rl_reel[r].n; k++) { notes++; clash += au_clash(r, rl_note[f + k].note); }
            }
            printf("  WALK: %d of %d notes a semitone from another reel's\n", clash, notes);
            ok(clash * 50 < notes, "  the reels keep off each other's semitones");
            /* REPLY */
            rl_clear(); knob[K_AU_WRITE] = AW_REPLY; memset(rl_heard, 0, sizeof rl_heard); rl_heard_at = 0;
            ok(!rl_call_take(c), "REPLY: nothing played: nothing to answer"); rl_auto_make(); ok(rl_reel[0].n == 4u, "  so WALK");
            rl_hear_on(1, 50, 20, 100.0f); rl_hear_off(1, 110.0f);
            for (int i = 0; i < 3; i++) { rl_hear_on(2, ON[i], 20, 400.0f + 24.0f * (float)i); rl_hear_off(2, 410.0f + 24.0f * (float)i); }
            ok(rl_call_take(c) == 3u && c[0].note == 60u && c[2].note == 67u && c[2].at == 48u && c[1].len == 10u, "REPLY: the last phrase, not what came long before");
            knob[K_AU_LEAP] = 0; rl_clear(); rl_auto_make();
            for (uint32_t k = 0; k < rl_reel[0].n; k++) n60 += rl_note[k].note == 60u || rl_note[k].note == 63u || rl_note[k].note == 67u;
            ok(rl_reel[0].n == 3u && n60 == 3, "  LEAP 0: as played");
            for (uint32_t k = 0; k < RL_HEARD; k++) rl_heard[k].note = 0;
            ok(rl_call_take(c) == 3u, "  ADD took it: still answered");
            knob[K_AU_LEAP] = 10; int same = 0, some = 1; in = 1;
            for (int t = 0; t < 400; t++) {
                rl_clear(); rl_auto_make(); n60 = 0; some &= rl_reel[0].n >= 1u && rl_reel[0].n <= 3u;
                for (uint32_t k = 0; k < rl_reel[0].n; k++) { in &= (int)au_in(rl_note[k].note); n60 += rl_note[k].note == 60u || rl_note[k].note == 63u || rl_note[k].note == 67u; }
                same += n60 == 3;
            }
            printf("  REPLY at LEAP 10: %d of 400 with the notes as played\n", same);
            int rep = 0; knob[K_AU_LEAP] = 6; clash = notes = 0; rl_clear();
            for (int t = 0; t < 600; t++) {
                rl_auto_make(); for (int r = 0; r < 6; r++) rl_reel[r].age = (uint16_t)(rl_reel[r].age + 100u);
                for (uint32_t r = 0, f = 0; r < 6u; f += rl_reel[r].n, r++) for (uint32_t k = 0; k < rl_reel[r].n; k++) { notes++; clash += au_clash(r, rl_note[f + k].note); rep += k && rl_note[f + k].note == rl_note[f + k - 1u].note; }
            }
            printf("  REPLY: %d of %d notes a semitone from another reel's, %d the same as the one before\n", clash, notes, rep);
            ok(clash * 50 < notes && rep * 10 < notes, "  REPLY keeps off the others' semitones, and its shape");
            ok(in && some && same < 60, "  LEAP 10: changed, in the scale, never empty");
            memset(rl_heard, 0, sizeof rl_heard); rl_heard_at = 0;
            knob[K_AU_WRITE] = knob0[K_AU_WRITE]; knob[K_AU_LEAP] = knob0[K_AU_LEAP]; knob[K_AU_DENS] = knob0[K_AU_DENS]; knob[K_AU_RANGE] = knob0[K_AU_RANGE]; frame();
            sw_groove = 0; run(0.1f); rl_clear(); rl_reel[2].len = 4u * RL_TPB; rl_reel[2].speed = RL_SPEED0 + 7u; (void)rl_add(2, 0, RL_TPB, 48, 31); sw_groove = 1;
        }
        {   /* REC LENGTH FREE and BEATS: an empty reel's loop as long as it was recorded */
            for (int mode = 2; mode >= 1; mode--) {
                sw_groove = 0; run(0.1f); rl_clear(); knob[K_RC_LEN] = (uint8_t)mode; knob[K_RL_RING] = 4; sw_page = PG_REEL; frame(); frame();
                fm1_in.buttons |= 1u << SW_BTN_TAP; fm1_in.pressed |= 1u << SW_BTN_TAP; frame(); fm1_in.buttons &= ~(1u << SW_BTN_TAP); frame();
                ok(rl_arm == 5u && rl_open_on && !rl_reel[4].len, "REC onto an empty reel at FREE or BEATS: open, no length yet");
                run(0.7f);
                uint32_t ky = 0; while (sw_key_black(ky)) ky++;
                fm1_in.notes |= 1u << ky; fm1_in.notes_pressed |= 1u << ky; frame(); fm1_in.notes_pressed = 0; run(4.0f * sw_step_s * 1.0f);
                fm1_in.notes &= ~(1u << ky); frame();
                run(4.0f * sw_step_s * 4.4f);           /* (the loop five and a bit beats from its first note) */
                fm1_in.buttons |= 1u << SW_BTN_TAP; fm1_in.pressed |= 1u << SW_BTN_TAP; frame(); fm1_in.buttons &= ~(1u << SW_BTN_TAP); frame();
                printf("  REC %s: the loop %u ticks (%.2f beats), %u note at %u\n", mode == 2 ? "FREE" : "BEATS", rl_reel[4].len, rl_reel[4].len / (float)RL_TPB, rl_reel[4].n, rl_note[0].at);
                if (mode == 2) ok(!rl_arm && rl_reel[4].len > 5u * RL_TPB && rl_reel[4].len < 6u * RL_TPB && rl_reel[4].n == 1u && rl_note[0].at == 0u, "FREE: REC again closes it, as long as it ran (about 5.4 beats), the note at its start");
                else ok(rl_reel[4].len == 6u * RL_TPB && rl_reel[4].n == 1u, "BEATS: up to the next whole beat (6)");
            }
            knob[K_RC_LEN] = 0; sw_groove = 0; run(0.1f); rl_clear(); knob[K_RL_RING] = 0; sw_page = PG_DECK; frame();
            ok(K_ID[K_RC_LEN] == 147u && K_ID[K_RC_TWIN] == 148u, "REC's two saved (147, 148)");
            rl_reel[2].len = 4u * RL_TPB; rl_reel[2].speed = RL_SPEED0 + 7u; (void)rl_add(2, 0, RL_TPB, 48, 31); sw_groove = 1;
        }
        {   /* a MIDI clock followed: the reels a tick a pulse, in step however long; DRIFT and HALF by their exact ratios;
             * Start at their starts; Song Position each where it would be */
            static uint32_t smp; uint32_t pulses = 0; double next = 0.0;
            #define MIN(st, a, b) do { uint32_t w_ = mi_w % (uint32_t)(sizeof midi_in_q / sizeof midi_in_q[0]); midi_in_q[w_] = 0x0Fu | (uint32_t)(st) << 8 | (uint32_t)(a) << 16 | (uint32_t)(b) << 24; midi_in_time[w_] = smp * 544u; midi_in_source[w_] = 1; mi_w++; } while (0)
            sw_groove = 0; run(0.2f); rl_clear();
            for (int r = 0; r < 3; r++) rl_reel[r].len = 16u * RL_TPB;
            rl_reel[1].drift = 20; rl_reel[2].speed = 25;
            MIN(0xFA, 0, 0);
            for (int b = 0; b < (int)(30.0f * 44100.0f / BLOCK); b++) {   /* (30 s at 120 BPM: 1440 pulses) */
                while ((double)smp >= next) { MIN(0xF8, 0, 0); pulses++; next += 44100.0 / 48.0; }
                if (blocks++ % 23u == 0u) frame();
                block(); smp += BLOCK;
            }
            float want0 = fmodf((float)pulses, 16.0f * RL_TPB), want1 = fmodf((float)pulses * 1.01f, 16.0f * RL_TPB), want2 = fmodf((float)pulses * 0.5f, 16.0f * RL_TPB);   /* (the first pulse after Start: tick 0, the reel then at 1) */
            printf("  MIDI clock, %u pulses: A %.2f (%.2f), B with DRIFT %.2f (%.2f), C at HALF %.2f (%.2f)\n", pulses, rl_ph[0], want0, rl_ph[1], want1, rl_ph[2], want2);
            ok(sw_sync && fabsf(rl_ph[0] - want0) < 0.02f && fabsf(rl_ph[1] - want1) < 0.05f && fabsf(rl_ph[2] - want2) < 0.02f, "a clock followed: the reels exactly a tick a pulse after 1440 of them, DRIFT and HALF by their exact ratios");
            MIN(0xF2, 37, 0); block(); smp += BLOCK;
            ok(fabsf(rl_ph[0] - 222.0f) < 0.01f && fabsf(rl_ph[2] - 111.0f) < 0.01f, "Song Position 37: A at 222 ticks, C (HALF) at 111");
            MIN(0xFC, 0, 0); block(); smp += BLOCK;
            sw_groove = 0; sw_sync = 0; run(0.2f); rl_clear();
            rl_reel[2].len = 4u * RL_TPB; rl_reel[2].speed = RL_SPEED0 + 7u; (void)rl_add(2, 0, RL_TPB, 48, 31); sw_groove = 1;
        }
        rl_mute = 1; most = 0; run(4.0f); ok(held_n() == 0, "POLY's mute: the reels silent, running on"); ok(rl_ph[2] > 0.0f, "(running)");
        rl_mute = 2; rl_reel[2].flags = 0; { int h = 0; for (int k = 0; k < 40; k++) { run(0.1f); h += held_n() > 0; } ok(h > 0, "the twins' mute: a reel that is no twin plays"); }
        rl_reel[2].flags = RLF_TWIN; run(3.0f); { int h = 0; for (int k = 0; k < 40; k++) { run(0.1f); h += held_n() > 0; } ok(h == 0, "a twin doesn't"); }
        rl_mute = 0; rl_reel[2].flags = 0;
        sw_groove = 0; run(0.2f);
        ok(rl_ph[2] == 0.0f, "STOP: the reels wound back to their start");
    }
    {   /* the rollers: each lit as its reel plays a note, for a moment; a reel with none never */
        int on2 = 0, off2 = 0, other = 0;
        rl_clear(); rl_reel[2].len = 4u * RL_TPB; (void)rl_add(2, 0, RL_TPB / 2u, 60, 31); rl_reel[5].len = 13u * RL_TPB;
        sw_groove = 1;
        for (int k = 0; k < 200; k++) { run(0.03f); if (REC.dk_lit & 4u) on2++; else off2++; if (REC.dk_lit & ~4u) other++; }
        sw_groove = 0; run(0.2f); rl_clear();
        ok(on2 > 0 && off2 > on2 && !other, "a roller lit as its reel plays, then dark; the reel with no notes never");
    }
    {   double b0 = cost(RS_PAD, 1) / 1.0;
        static const char *const N[RS_COUNT] = {"PAD", "SINE", "FM", "FILTER", "ORGAN", "BELL", "REED"};
        printf("  here on the PC, a block's reels (one note = 1):\n");
        for (int s = 0; s < RS_COUNT; s++) printf("    %-6s  8: %5.1f  16: %5.1f  24: %5.1f  48: %5.1f\n", N[s],
            cost(s, 8) / b0, cost(s, 16) / b0, cost(s, 24) / b0, cost(s, 48) / b0);
    }
    printf("reels_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
