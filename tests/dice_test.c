/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: DICE (app_host.py; make test). Hold SAVE: THROW rolls the four lines' times, REVERSE the synth. Over many
 * rolls: every value in its range, times always in time with the tempo, the lines told apart, every engine turning up,
 * nothing else touched, each rolled synth still sounding on a stab, and about as loud as the power-on sound (the
 * trim: dice_level.h); presets keep the trim, INIT clears it, UNDO brings back the one before; THROW and REVERSE alone
 * do what they did. */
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

static double pw; static int32_t peak;
static void frame(void)
{
    fm1_ms += 17; app_frame(fm1_ms);
    static int32_t o[2 * BLOCK];
    for (int i = 0; i < 23; i++) { app_audio_block(o, BLOCK, 0); for (int j = 0; j < 2 * BLOCK; j++) { double v = o[j] / 32768.0; pw += v * v; if (abs(o[j]) > peak) peak = abs(o[j]); } }
}
static void frames(int n) { while (n--) frame(); }
static void press(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; frame(); }
static void let(uint32_t b) { fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; frame(); }
static uint32_t black(uint32_t n) { uint32_t k, p = 0; for (k = 0; k < 27u; k++) if (sw_key_black(k) && p++ == n) return 1u << k; return 0; }
static void key(uint32_t m) { fm1_in.notes |= m; fm1_in.notes_pressed |= m; frame(); fm1_in.notes &= ~m; frame(); }
static uint32_t white(uint32_t n) { uint32_t k, p = 0; for (k = 0; k < 27u; k++) if (!sw_key_black(k) && p++ == n) return 1u << k; return 0; }
static double stab_db(void)                             /* a chord on a white key, the echoes purged first: its level */
{
    ev_put(EV_PURGE, 0); frames(60); pw = 0; peak = 0;
    fm1_in.notes |= white(5); fm1_in.notes_pressed |= white(5); frames(20); fm1_in.notes &= ~white(5); frames(20);
    return 10 * log10(pw / (40 * 23 * 2 * BLOCK) + 1e-12);
}
static int same_times(const uint8_t *d0, const uint8_t *s0, const uint8_t *r0, const uint8_t *d1, const uint8_t *s1, const uint8_t *r1)
{
    for (int i = 0; i < 4; i++) if (s0[i] != s1[i] || (s0[i] == LS_A ? r0[i] != r1[i] : d0[i] != d1[i])) return 0;
    return 1;
}
static void dice(uint32_t mv) { press(SW_BTN_SAVE); key(black(mv)); let(SW_BTN_SAVE); frames(2); }
static void undo(void) { press(SW_BTN_SAVE); press(SW_BTN_OCTDN); let(SW_BTN_OCTDN); let(SW_BTN_SAVE); frames(2); }

typedef struct { uint8_t k[K_COUNT], vk[ENG_TYPES][4], ed[ENG_TYPES], div[4], ms[4], sy[4], ra[4], rev; } St;
static St st(void)
{
    St s; memset(&s, 0, sizeof s);
    for (uint32_t i = 0; i < K_COUNT; i++) if (K_ID[i] && i != K_ST_STEP) s.k[i] = knob[i];
    memcpy(s.vk, vknob, sizeof vknob); memcpy(s.ed, edrive, sizeof edrive);
    memcpy(s.div, ln_div, 4); memcpy(s.ms, ln_ms, 4); memcpy(s.sy, ln_sync, 4); memcpy(s.ra, ln_ratio, 4); s.rev = sw_rev;
    return s;
}
static int is_synth(uint32_t k)                         /* what REVERSE's roll may change */
{
    return k == K_ENGINE || (k >= K_V1 && k <= K_V4) || k == K_DRIVE || (k >= K_CUTOFF && k <= K_RELEASE);
}
static int is_time(uint32_t k) { return k == K_LSYNC || k == K_LTIME || k == K_LREV; }   /* (TIME's knobs show the line LINE picks) */
static int in(const uint8_t *a, int n, uint8_t v) { for (int i = 0; i < n; i++) if (a[i] == v) return 1; return 0; }

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024;
    frames(2);

    double base = stab_db();
    printf("  power-on sound, a stab: %.1f dB\n", base);
    ok(base > -45, "the power-on sound heard on a stab (the measure works)");

    /* SAVE + THROW: the times */
    St a = st();
    dice(MV_THROW);
    St b = st();
    ok(!strcmp(REC.corner[3], "DICE"), "THROW: DICE in the corner");
    { int other = 0; for (uint32_t k = 0; k < K_COUNT; k++) if (!is_time(k) && a.k[k] != b.k[k]) { other++; printf("  changed: %s\n", K_NAME[k]); }
      ok(!other && !memcmp(a.vk, b.vk, sizeof a.vk) && a.rev == b.rev, "THROW: nothing but the times"); }
    int moved = 0, alike = 0, bad = 0, ratios = 0;
    for (int r = 0; r < 300; r++) {
        St p = st(); dice(MV_THROW); St q = st();
        moved += memcmp(p.div, q.div, 4) || memcmp(p.sy, q.sy, 4) || memcmp(p.ra, q.ra, 4);
        bad += q.sy[0] != LS_TEMPO || !in(DC_DIV_A, (int)sizeof DC_DIV_A, q.div[0]);
        for (int i = 1; i < 4; i++) {
            if (q.sy[i] == LS_A) { ratios++; bad += !in(DC_RATIO, (int)sizeof DC_RATIO, q.ra[i]); }
            else bad += q.sy[i] != LS_TEMPO || !in(DC_DIV, (int)sizeof DC_DIV, q.div[i]);
            for (int j = 0; j < i; j++) alike += q.sy[i] == q.sy[j] && (q.sy[i] == LS_A ? q.ra[i] == q.ra[j] : q.div[i] == q.div[j]);
        }
        for (int i = 0; i < 4; i++) bad += E.delay.p.l[i].time <= 0.0f || E.delay.p.l[i].time > ln_max_s(i);
    }
    ok(moved > 280, "THROW: a new set of times nearly every roll");
    ok(!bad, "THROW: every line in time with the tempo (A: a division, B .. D: a division or a ratio of A), each fitting its line");
    ok(alike < 15, "THROW: the lines told apart");
    ok(ratios > 100 && ratios < 400, "THROW: now and then a ratio of A");
    { uint32_t l = knob[K_LINE] & 3u; ok(knob[K_LSYNC] == ln_sync[l], "TIME's page shows the rolled line"); }

    /* UNDO: the times back */
    St before = st(); dice(MV_THROW); undo();
    { St u = st(); ok(same_times(u.div, u.sy, u.ra, before.div, before.sy, before.ra), "UNDO: the times back"); }

    /* SAVE + REVERSE: the synth */
    a = st(); dice(MV_REVERSE); b = st();
    { int other = 0; for (uint32_t k = 0; k < K_COUNT; k++) if (!is_synth(k) && a.k[k] != b.k[k]) { other++; printf("  changed: %s\n", K_NAME[k]); }
      ok(!other && !memcmp(a.div, b.div, 4) && !memcmp(a.sy, b.sy, 4) && a.rev == b.rev, "REVERSE: nothing but the synth (and not REVERSE)"); }
    ok(!strcmp(REC.corner[3], "DICE"), "REVERSE: DICE in the corner");
    int eng[ENG_TYPES] = {0}, range = 0, quiet = 0, loud = 0, sounded = 0, near = 0, bp = 0; double lo = 0, hi = -200, dbs[64], sum = 0;
    for (int r = 0; r < 240; r++) {
        dice(MV_REVERSE);
        uint32_t e = knob[K_ENGINE];
        eng[e % ENG_TYPES]++;
        for (int j = 0; j < 4; j++) range += knob[K_V1 + j] != vknob[e][j] || knob[K_V1 + j] > V_MAX[e][j];
        range += knob[K_CUTOFF] < 14 || knob[K_RESO] > 12 || knob[K_FTYPE] > 2 || knob[K_ATTACK] > 12 || knob[K_DECAY] < 18 || knob[K_DRIVE] > 10;
        range += knob[K_NOTES] > NOTES_MAX[e] - 1u;
        bp += knob[K_FTYPE] > 1u;
        if (r % 4 == 0) {                               /* a stab on the rolled synth */
            double db = stab_db();
            if (db < lo) lo = db; if (db > hi) hi = db;
            dbs[sounded] = db; sum += db; near += fabs(db - DC_TARGET) < 4.0;
            sounded++; quiet += db < base - 15; loud += peak >= 32767;
            if (db < base - 15) printf("  quiet: %s %.1f dB\n", ENGINE_NAME[e], db);
        }
    }
    { int all = 1; for (int e = 0; e < ENG_TYPES; e++) all &= eng[e] > 10; ok(all, "REVERSE: every engine turns up"); }
    ok(!range, "REVERSE: every value in its range, VOICE's knobs the engine's, NOTES within the engine's most");
    ok(!quiet, "REVERSE: every rolled synth sounds on a stab");
    ok(!loud, "REVERSE: none clips");
    ok(!bp, "REVERSE: LP 24 or LP 12 only (BP's level can't be matched)");
    { double m = sum / sounded, v = 0; for (int i = 0; i < sounded; i++) v += (dbs[i] - m) * (dbs[i] - m); v = sqrt(v / sounded);
      printf("  (%d stabs heard, %.1f to %.1f dB, mean %.1f, spread %.1f; the power-on sound %.1f)\n", sounded, lo, hi, m, v, base);
      ok(fabs(m - base) < 1.5 && v < 2.5, "level matched: the rolls about as loud as the power-on sound");
      printf("  (%d of %d within 4 dB)\n", near, sounded); ok(near >= sounded * 9 / 10, "nine in ten within 4 dB of it"); }

    /* the trim: kept by a preset, cleared by INIT, back with UNDO, left by THROW */
    { static uint8_t slot[PR_SLOT_LEN]; uint16_t key[K_FD_SLOT]; int8_t t;
      while (!sw_trim) dice(MV_REVERSE);
      t = sw_trim; pr_keys(key); pr_pack(slot);
      ok(slot[3] == (uint8_t)(128 + t), "a preset keeps the trim (its spare header byte)");
      sw_init(); frames(2); ok(sw_trim == 0, "INIT: no trim");
      pr_unpack(slot, key); frames(2); ok(sw_trim == t, "loaded: the trim back");
      slot[3] = 0; pr_unpack(slot, key); frames(2); ok(sw_trim == 0, "a slot from before (0 there): no trim");
      slot[0] = PS2_TAG; slot[3] = 200; pr_unpack(slot, key); frames(2); ok(sw_trim == 0, "only a v3 slot's byte is read");
      dice(MV_REVERSE); t = sw_trim; dice(MV_THROW); ok(sw_trim == t, "THROW leaves the trim");
      dice(MV_REVERSE); undo(); ok(sw_trim == t, "UNDO: the trim before the roll"); }

    /* UNDO: the synth back */
    before = st(); dice(MV_REVERSE); undo();
    { St u = st(); ok(!memcmp(u.k, before.k, sizeof u.k) && !memcmp(u.vk, before.vk, sizeof u.vk), "UNDO: the synth back"); }

    /* alone: as before */
    { uint8_t r0 = sw_rev; key(black(MV_REVERSE)); ok(sw_rev != r0, "REVERSE alone: the echoes reversed, as before"); key(black(MV_REVERSE)); }
    { St p = st(); key(black(MV_THROW)); St q = st(); ok(!memcmp(p.div, q.div, 4) && !memcmp(p.k, q.k, sizeof p.k), "THROW alone: no roll"); }

    printf("dice_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
