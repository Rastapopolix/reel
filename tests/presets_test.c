/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the presets, through the firmware's own main loop and flash driver on a simulated chip (app_host.py). Each
 * power-on is a fresh process; the chip is shared memory. An argument: the PRESETS page's picture goes there (PPM) */
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
extern int fork(void); extern void _exit(int); extern void *memcpy(void *, const void *, unsigned);

static struct { uint8_t nor[0x100000]; int cut, ops, erases, bad; } *C;   /* cut: the chip dies at this operation */
static uint16_t fb[240 * 240];
uint32_t sim_room = 0x40000u;
static uint32_t sr = 1u;
static uint32_t rnd(void) { sr ^= sr << 13; sr ^= sr >> 17; sr ^= sr << 5; return sr; }
static int sim_dead(void) { return C->cut && ++C->ops >= C->cut; }
int sim_erase(uint32_t off)
{
    int dead = sim_dead();
    if (off != 0xFB000u) C->bad++;
    for (uint32_t i = 0; i < 4096u; i++) C->nor[off + i] = dead ? (uint8_t)(C->nor[off + i] | rnd()) : 0xFFu;
    C->erases++;
    if (dead) _exit(99);
    return 0;
}
int sim_prog(uint32_t off, const uint8_t *p, uint32_t n)
{
    int dead = sim_dead();
    if (off >> 12 != 0xFBu) C->bad++;
    for (uint32_t i = 0; i < (dead ? n / 2u : n); i++) C->nor[off + i] &= p[i];
    if (dead) _exit(99);
    return 0;
}
int sim_read(uint32_t off, uint8_t *p, uint32_t n) { memcpy(p, C->nor + off, n); return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
    for (uint32_t r = 0; r < h; r++) for (uint32_t c = 0; c < w; c++) fb[(y + r) * 240u + x + c] = p[r * w + c];
}

static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL  %s\n", what); } }
#define BOOT(...) do { fflush(stdout); int st_, p_ = fork(); if (!p_) { power_on(); __VA_ARGS__; fflush(stdout); _exit(fails ? 1 : 0); } \
    waitpid(p_, &st_, 0); died = WIFEXITED(st_) && WEXITSTATUS(st_) == 99; checks++; \
    if (!died && !(WIFEXITED(st_) && !WEXITSTATUS(st_))) { fails++; printf("  (the power-on at line %d, status %x)\n", __LINE__, st_); } } while (0)
static int died;
static void frames(uint32_t n) { while (n--) app_frame(fm1_ms); }
static void power_on(void)
{
    fails = 0; fm1_ms = 1000u;
    app_boot_settings(); app_boot_storage(); app_boot_state();
    frames(2);
}
static void press(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; frames(1); }
static void let(uint32_t b) { fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; frames(1); }
static void tap(uint32_t b) { press(b); frames(3); let(b); }
static void turn(uint32_t kn, int by) { fm1_in.enc_steps[kn + 1u] += by; frames(1); }     /* KNOB 1-4 */
static void key(uint32_t k) { fm1_in.notes |= 1u << k; fm1_in.notes_pressed |= 1u << k; frames(1); fm1_in.notes &= ~(1u << k); frames(1); }
static void to_slot(int s) { sw_page = PG_PRESETS; turn(1, -10); turn(1, s); }
static void ui_save(int s) { to_slot(s); frames(30); turn(3, 1); frames(30); turn(3, 1); frames(2); }
static void ui_load(int s) { to_slot(s); frames(30); turn(2, 1); frames(3); }

/* everything a preset holds, as the sound takes it */
typedef struct { uint8_t kf[K_FD_SLOT * 4], vk[4 * ENG_TYPES], ed[ENG_TYPES], ln[16], dest[28], dep[28], lp[256], bt[192]; uint16_t vm[3]; ChordParams c; float fb[4], bpm, t[4]; } Snap;
static Snap snap(void)
{
    Snap s; uint32_t i;
    memset(&s, 0, sizeof s);
    frames(30);
    for (i = 0; i < K_FD_SLOT; i++) if (i != K_ST_ROOT && i != K_ST_LEN && i != K_ST_VEL && !(i >= K_BT_STEP && i <= K_BT_FEEL)) memcpy(s.kf + 4u * i, &sw_kf[i], 4);   /* (B.STEPS' show the steps: bt[] below) */
    memcpy(s.vk, vknob, sizeof vknob); memcpy(s.ed, edrive, sizeof edrive);
    memcpy(s.ln, ln_div, 4); memcpy(s.ln + 4, ln_ms, 4); memcpy(s.ln + 8, ln_sync, 4); memcpy(s.ln + 12, ln_rev, 4);
    memcpy(s.dest, mc_dest, 28); memcpy(s.dep, mc_depth, 28);
    for (i = 0; i < LP_MAX; i++) if (lp_root[i]) { s.lp[i] = lp_root[i]; s.lp[64 + i] = lp_len[i]; s.lp[128 + i] = lp_vel[i]; s.lp[192 + i] = lp_vox[i]; }
    memcpy(s.vm, lp_vmask, sizeof s.vm);
    for (i = 0; i < BS_MAX; i++) if (bt_note[i]) { s.bt[i] = bt_note[i]; s.bt[64 + i] = bt_len[i]; s.bt[128 + i] = bt_feel[i]; }   /* BASS STEPS */
    s.c = E.chord.p; s.c.lfo_lock = 0;
    if (knob[K_ENGINE] != ENG_VA) s.c.wave = 0, s.c.sub = s.c.pw = 0;    /* (an engine not played: not heard) */
    if (knob[K_ENGINE] != ENG_FM) s.c.ratio = s.c.index = s.c.fmfb = 0;
    if (knob[K_ENGINE] != ENG_PHASE) s.c.pwave = 0, s.c.bend = 0;
    if (knob[K_ENGINE] != ENG_RESON) s.c.mat = s.c.bright = s.c.ring = s.c.strike = 0;
    if (knob[K_ENGINE] != ENG_FM && knob[K_ENGINE] != ENG_PHASE) s.c.idecay = 0;
    if (knob[K_ENGINE] != ENG_ORGAN) s.c.bar[0] = s.c.bar[1] = s.c.bar[2] = s.c.perc = 0;
    if (knob[K_ENGINE] != ENG_WAVE) s.c.wtable = 0, s.c.wpos = s.c.wmotion = 0, s.c.wt = 0;
    if (knob[K_ENGINE] == ENG_PHASE || knob[K_ENGINE] == ENG_WAVE) s.c.detune = 0;   /* (their own DETUNE: VOICE 4, in vk) */
    for (i = 0; i < 4u; i++) { s.t[i] = E.delay.p.l[i].time; s.fb[i] = E.delay.p.l[i].fb; }
    s.bpm = (float)sw_f16;
    return s;
}
static int same(const Snap *a, const Snap *b)
{
    const uint8_t *p = (const uint8_t *)a, *q = (const uint8_t *)b;
    for (uint32_t i = 0; i < 4u; i++)                   /* the lines' times follow the tempo to within 0.3 %, from above
                                                         * or from below: two snapshots can be 0.6 % apart */
        if (fm_fabsf(a->t[i] - b->t[i]) > 0.0065f * a->t[i]) { printf("  (line %u: %f s, %f s)\n", i, a->t[i], b->t[i]); return 0; }
    for (uint32_t i = 0; i < __builtin_offsetof(Snap, t); i++) if (p[i] != q[i]) { printf("  (differs at byte %u: %u, %u)\n", i, p[i], q[i]); return 0; }
    return 1;
}
static void scramble(uint32_t seed)                     /* every knob turned somewhere, as a player could */
{
    uint32_t i, k, l;
    sr = seed * 2654435761u | 1u;
    for (k = 0; k < K_FD_SLOT; k++) {
        if (k == K_LP_CLEAR || (k >= K_ST_STEP && k <= K_ST_VEL) || (k >= K_BT_STEP && k <= K_BT_FEEL) || (k >= K_RT_REELS && k <= K_RT_VOICES)) continue;   /* (LOAD TEST: not saved) */
        knob[k] = (uint8_t)(rnd() % (K_MAX[k] + 1u)); knob_f[k] = sw_is_fine(k) ? rnd() & 7u : 0;
        if (k == K_ENGINE || k == K_ROUTE || k == K_LINE) frames(1);
    }
    frames(2);
    for (l = 0; l < 4u; l++) {                          /* TIME, a line at a time */
        knob[K_LINE] = (uint8_t)l; frames(1);
        knob[K_LREV] = 0; knob[K_LSYNC] = (uint8_t)(rnd() % (K_MAX[K_LSYNC] + 1u)); frames(1);
        knob[K_LTIME] = (uint8_t)(rnd() % (K_MAX[K_LTIME] + 1u)); knob[K_LREV] = rnd() & 1u; frames(1);
    }
    for (i = 0; i < ENG_TYPES; i++) {                   /* each engine's VOICE */
        knob[K_ENGINE] = (uint8_t)i; frames(1);
        for (k = 0; k < 4u; k++) knob[K_V1 + k] = (uint8_t)(rnd() % (K_MAX[K_V1 + k] + 1u));
        knob[K_DRIVE] = rnd() % 21u; frames(1);
    }
    knob[K_ENGINE] = rnd() % ENG_TYPES; frames(1);
    for (i = 0; i < 28u; i++) {
        do k = rnd() % K_COUNT; while (sw_no_macro(k));
        mc_dest[i / 4][i & 3] = (uint8_t)k; mc_depth[i / 4][i & 3] = (int8_t)(5 * (int)(rnd() % 41u) - 100);
    }
    for (i = 0; i < LP_MAX; i++) { lp_root[i] = rnd() & 1u ? 29u + rnd() % 55u : 0u; lp_len[i] = 1u + rnd() % 16u; lp_vel[i] = (uint8_t)(rnd() % 21u * 127u / 20u); lp_vox[i] = (uint8_t)(rnd() % 4u); }   /* (STEPS' 21 velocities) */
    for (i = 0; i < 3u; i++) lp_vmask[i] = (uint16_t)(1u + rnd() % 0xFFFFu);
    frames(3);
}
static void scr(const char *path)
{
    FILE *f = fopen(path, "wb");
    fprintf(f, "P6 240 240 255\n");
    for (uint32_t i = 0; i < 57600u; i++) { uint16_t v = swap16(fb[i]); fputc(v >> 11 << 3, f); fputc((v >> 5 & 63) << 2, f); fputc((v & 31) << 3, f); }
    fclose(f);
}

int main(int argc, char **argv)
{
    const char *boot = argc > 2 ? argv[2] : 0;          /* the power-on animation's frames go there: NAME-ms.ppm */
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    Snap *S = mmap(0, 1u << 20, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    uint32_t i;
    for (i = 0; i < 3u; i++)                            /* the chip's registers: plain memory */
        if (mmap((void *)(uintptr_t)IO[i][0], IO[i][1], PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) { perror("mmap"); return 2; }
    C = mmap(0, sizeof *C, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    memset(C->nor, 0xFF, sizeof C->nor);
    memset(C->nor, 0xA5, 0x15000u); memset(C->nor + 0x90000u, 0x5A, 0x6B000u); memset(C->nor + 0xFC000u, 0x3C, 0x4000u);
    memset(C->nor + 0xE0000u, 0xFF, 0x5000u); memset(C->nor + 0xFB000u, 0xFF, 4096);

    BOOT(uint16_t kk[K_FD_SLOT]; pr_keys(kk);
         for (i = 0; i < K_FD_SLOT; i++) for (uint32_t j = 0; j < i; j++) if (kk[i] == kk[j]) { printf("%s %s\n", K_NAME[i], K_NAME[j]); ok(0, "two settings with one key"); });
    {   /* v2 slots: every setting a preset keeps has an ID, none twice, and they fit */
        uint32_t n = 0, j;
        for (i = 0; i < K_COUNT; i++) {
            if (K_ID[i] && !pr_extra(i)) n++;              /* (PR_EXTRA's: past the list, PS3_EXTRA) */
            for (j = 0; j < i; j++) if (K_ID[i] && K_ID[i] == K_ID[j]) { printf("  %s, %s\n", K_NAME[i], K_NAME[j]); ok(0, "two settings with one ID"); }
            if (i < K_FD_SLOT && !K_ID[i] && i != K_LP_CLEAR && !(i >= K_ST_ROOT && i <= K_ST_VEL) && !(i >= K_BT_STEP && i <= K_BT_FEEL) && !(i >= K_RT_REELS && i <= K_RT_VOICES) && !sw_spare(i))   /* (an empty place: no setting; LOAD TEST's: not saved) */ { printf("  %s\n", K_NAME[i]); ok(0, "a setting with no ID (give it the next free one in K_ID)"); }
        }
        printf("presets: %u settings kept, room for %u (v6)\n", n + PS3_EXTRA_N, PS6_N);
        {   /* v5: every setting kept has its place in PR5_ORDER, once; every FINE one its eighths (PR5_FINE) */
            uint32_t k, bad = 0, a, b;
            for (k = 0; k < K_COUNT; k++) if (K_ID[k]) {
                for (a = b = 0; a < sizeof PR5_ORDER; a++) b += PR5_ORDER[a] == K_ID[k];
                if (b != 1u) { printf("  %s\n", K_NAME[k]); ok(0, "a setting kept has one place in PR5_ORDER (append its ID)"); }
                if ((k == K_V1 || sw_is_fine(k)) != (pr5_fine_at(K_ID[k]) < PS5_FINE)) bad++;   /* (VOICE 1: FINE on ORGAN and RESON) */
            }
            ok(!bad, "a v5 slot keeps the eighths of every FINE setting (PR5_FINE: append a new FINE setting's ID)");
            for (a = 0; a < sizeof PR5_ORDER; a++) for (b = 0; b < a; b++) if (PR5_ORDER[a] == PR5_ORDER[b]) ok(0, "an ID twice in PR5_ORDER");
            for (a = 0; a < sizeof PR5_FINE; a++) for (b = 0; b < a; b++) if (PR5_FINE[a] == PR5_FINE[b]) ok(0, "an ID twice in PR5_FINE");
            ok(PR5_ORDER[0] == 1u && PR5_ORDER[27] == 33u && sizeof PR5_ORDER >= 118u && PR5_ORDER[117] == 133u, "PR5_ORDER as first written (FIXED: append only)");
        }
        for (i = 0; i < PS3_EXTRA_N; i++) ok(K_ID[PR_EXTRA[i]] && K_MAX[PR_EXTRA[i]] < 255u, "an extra setting: an ID (for the macros), a byte");
    }
    for (i = 0; i < 6u; i++)                            /* a v1 slot (before IDs) loads as it was saved */
        BOOT(uint8_t old[PR_SLOT_LEN]; uint16_t kk[K_FD_SLOT]; pr_keys(kk); scramble(i + 300u);
             for (uint32_t k = 0; k < K_COUNT; k++) if (K_ID[k] > 72u) knob[k] = knob0[k], knob_f[k] = 0;   /* (newer than v1) */
             memset((void *)lp_vox, 0, sizeof lp_vox); memset(lp_vmask, 0, sizeof lp_vmask);
             memset((void *)bt_note, 0, sizeof bt_note);   /* (no BASS STEPS before v6) */
             Snap a = snap();
             pr_pack1(old, kk); scramble(i + 400u); pr_unpack(old, kk); Snap b = snap(); ok(same(&a, &b), "a v1 slot loads"));
    for (i = 0; i < 6u; i++)                            /* a v4 slot (2026-12-18 .. v5) loads as it was saved */
        BOOT(uint8_t old[PR_SLOT_LEN]; uint16_t kk[K_FD_SLOT]; pr_keys(kk); scramble(i + 500u);
             for (uint32_t k = 0, n = 0; k < K_COUNT; k++) if (K_ID[k] && !pr_extra(k) && (++n > PS4_N || K_ID[k] >= 138u)) knob[k] = knob0[k], knob_f[k] = 0;   /* (past its list; PAD 2, newer than v4) */
             memset((void *)bt_note, 0, sizeof bt_note);   /* (no BASS STEPS before v6) */
             Snap a = snap(); pr_pack4(old); ok(old[0] == PS4_TAG, "a v4 slot made");
             scramble(i + 600u); pr_unpack(old, kk); Snap b = snap(); ok(same(&a, &b), "a v4 slot loads"));
    for (i = 0; i < 6u; i++)                            /* a v3 slot: PS2_N settings, every one's eighths, by ID */
        BOOT(uint8_t old[PR_SLOT_LEN]; uint16_t kk[K_FD_SLOT]; pr_keys(kk); scramble(i + 700u);
             uint32_t n = 0, acc = 0, bits = 0, k; uint8_t *q;
             for (k = 0; k < K_COUNT; k++) if (K_ID[k] && !pr_extra(k) && ++n > PS2_N) knob[k] = knob0[k], knob_f[k] = 0;
             for (k = 0; k < PS3_EXTRA_N; k++) knob[PR_EXTRA[k]] = knob0[PR_EXTRA[k]];   /* (a v3 slot's extras: below) */
             memset((void *)bt_note, 0, sizeof bt_note);   /* (no BASS STEPS before v6) */
             Snap a = snap(); pr_pack4(old); memset(old + PS2_KNOB, 0, PS_MORE - PS2_KNOB); old[0] = PS3_TAG;
             for (k = n = 0; k < K_COUNT && n < PS2_N; k++) if (K_ID[k] && !pr_extra(k)) { old[PS2_KNOB + 2u * n] = K_ID[k]; old[PS2_KNOB + 2u * n + 1u] = knob[k]; n++; }
             old[1] = (uint8_t)n;
             for (k = 0; k < PS3_EXTRA_N; k++) old[PS3_EXTRA + k] = 0;   /* (none: power-on) */
             for (k = 0, q = old + PS2_KNOB + 2u * PS2_N, n = 0; k < K_COUNT && n < old[1]; k++) if (K_ID[k] && !pr_extra(k)) {
                 n++; acc |= (uint32_t)(knob_f[k] & 7u) << bits; for (bits += 3u; bits >= 8u; bits -= 8u) { *q++ = (uint8_t)acc; acc >>= 8; } }
             if (bits) *q = (uint8_t)acc;
             scramble(i + 800u); pr_unpack(old, kk); Snap b = snap(); ok(same(&a, &b), "a v3 slot loads"));
    BOOT(uint8_t s5[PR_SLOT_LEN]; uint16_t kk[K_FD_SLOT]; pr_keys(kk); scramble(901u);   /* a v5 slot from a build with fewer settings */
         uint32_t last = pr_knob_id(PR5_ORDER[sizeof PR5_ORDER - 1u]); pr_pack5(s5); ok(s5[0] == PS5_TAG, "a v5 slot made");
         s5[1] = (uint8_t)(sizeof PR5_ORDER - 1u); knob[last] = (uint8_t)(knob0[last] ? 0u : 1u); pr_unpack(s5, kk);
         ok(knob[last] == knob0[last], "a v5 slot without the newest setting: it loads as at power-on"));
    if (boot) BOOT(char n[256]; for (i = 0; i < 75u; i++) { snprintf(n, sizeof n, "%s-%04u.ppm", boot, fm1_ms - 1000u); scr(n); frames(2); });
    BOOT(frames(40); uint32_t k = 0; for (i = 0; i < 57600u; i++) k += fb[i] == swap16(ux.theme); ok(k > 30000u, "power-on: ink on paper");
         turn(1, 1); frames(4); for (k = i = 0; i < 57600u; i++) k += fb[i] == swap16(ux.theme); ok(k < 15000u, "a knob turned: the main screen at once"));
    BOOT(frames(150); uint32_t k = 0; for (i = 0; i < 57600u; i++) k += fb[i] == swap16(ux.theme); ok(k > 500u && k < 15000u, "then the main screen"));
    {   /* DAY: on a chip with nothing saved, then beside presets (below) */
        static uint8_t blank[0x100000]; memcpy(blank, C->nor, sizeof blank);
        BOOT(S[0] = snap(); sw_page = PG_MOVE; frames(150); uint16_t night = fb[0];
             press(SW_BTN_SAVE); tap(SW_BTN_LOOK); let(SW_BTN_SAVE); frames(4);
             ok(sw_day && sw_page == PG_MOVE && ux.bg == SW_PAPER, "SAVE + GLO: DAY, the page stays"); uint32_t k = 0;
             for (i = 0; i < 57600u; i++) k += fb[i] == swap16(SW_PAPER); ok(k > 42000u, "DAY: mostly paper"); if (argc > 3) { turn(1, 1); frames(4); scr(argv[3]); });
        BOOT(ok(sw_day && ux.bg == SW_PAPER && !pr_used && fd_cc[3] == 35u && fd_tgt[3] == K_FB_RESO, "DAY kept on a chip without presets, the FADERS' links too");
             uint32_t k; frames(150); for (k = i = 0; i < 57600u; i++) k += fb[i] == swap16(SW_PAPER); ok(k > 42000u, "DAY: the main screen on paper after the animation");
             Snap a = snap(); ok(same(&S[0], &a), "the power-on sound as ever");
             ui_save(1); ok(pr_msg == PM_SAVED, "a save in DAY"));
        BOOT(ok(sw_day && pr_used == 2u, "DAY in a save"); press(SW_BTN_SAVE); tap(SW_BTN_LOOK); let(SW_BTN_SAVE); ok(!sw_day, "NIGHT again"));
        BOOT(ok(!sw_day && sw_vinyl == 1u && REC.vin == swap16(VINYL_INK[1]) && pr_used == 2u, "NIGHT kept, pressed OXBLOOD");
             frames(150); uint32_t k = 0; for (i = 0; i < 57600u; i++) k += fb[i] == swap16(VINYL_INK[1]); ok(k > 500u, "OXBLOOD: the record in its colour");
             for (k = i = 0; i < 57600u; i++) k += fb[i] == swap16(SW_PAPER); ok(k > 500u, "OXBLOOD: label and words still paper");
             press(SW_BTN_SAVE); tap(SW_BTN_LOOK); let(SW_BTN_SAVE); press(SW_BTN_SAVE); tap(SW_BTN_LOOK); let(SW_BTN_SAVE);
             press(SW_BTN_SAVE); tap(SW_BTN_LOOK); let(SW_BTN_SAVE); ok(!sw_day && !sw_vinyl && !REC.vin, "BOTTLE, DUB BLUE, then plain NIGHT"));
        BOOT(ok(!sw_day && !sw_vinyl && pr_used == 2u, "plain NIGHT kept"));
        /* MIDI OUT: the device's, kept at power-off as the look (a log note once a change has rested 1.5 s) */
        memcpy(C->nor, blank, sizeof blank); C->erases = 0;
        BOOT(frames(150); ok(!C->erases && !pr_at, "an empty chip left on: MIDI OUT writes nothing"));
        BOOT(sw_page = PG_MIDIOUT; knob[K_MO_CLOCK] = 1; knob[K_MO_CHORDS] = MO_ALL + 2; knob[K_MO_LCC] = 95; frames(120);
             ok(pr_at && !pr_used, "MIDI OUT changed on an empty chip: kept, no preset made");
             uint32_t n0 = pr_log_n; for (i = 0; i < 16u; i++) { knob[K_MO_CH] = (uint8_t)i; frames(3); } knob[K_MO_CH] = 5; frames(120);
             ok(pr_log_n == n0 + 3u, "CHORD CH turned through sixteen: one record in the log (three bytes)");
             knob[K_MP_BASS] = MP_MIDI + 2; knob[K_MP_BCH] = 9; knob[K_MP_PAD] = MP_BOTH + 1; knob[K_MP_PCH] = 13; knob[K_MD_DRUMS] = MP_MIDI + 3; knob[K_MD_LANES] = ML_LANES + 4;
             sw_dev_hash[1] = 0xA7; frames(120));
        BOOT(ok(knob[K_MO_CLOCK] == 1 && knob[K_MO_CHORDS] == MO_ALL + 2 && knob[K_MO_CH] == 5 && knob[K_MO_LCC] == 95, "MIDI OUT kept at power-off");
             ok(knob[K_MP_BASS] == MP_MIDI + 2 && knob[K_MP_BCH] == 9 && knob[K_MP_PAD] == MP_BOTH + 1 && knob[K_MP_PCH] == 13 && knob[K_MD_DRUMS] == MP_MIDI + 3 && knob[K_MD_LANES] == ML_LANES + 4, "PARTS and LANES kept (the log)");
             ok(sw_dev_hash[1] == 0xA7 && !sw_dev_hash[0], "DEV 2's device kept");
             ui_save(1); ok(pr_msg == PM_SAVED, "a save"); knob[K_MO_CH] = 6; ui_load(1); ok(knob[K_MO_CH] == 6, "a load leaves MIDI OUT"); frames(120));
        BOOT(ok(knob[K_MO_CH] == 6 && knob[K_MO_LCC] == 95 && knob[K_MO_CLOCK] == 1, "kept through a save and a load");
             ok(knob[K_MP_BASS] == MP_MIDI + 2 && knob[K_MP_PCH] == 13 && knob[K_MD_LANES] == ML_LANES + 4 && sw_dev_hash[1] == 0xA7, "PARTS, LANES, the devices: in the header after a save"));
        {   /* an image from before PARTS: NOTES +PAD and BASS CH 10 in the header, nothing at 120 .. 127 */
            uint8_t *im = C->nor + PR_MAIN;
            memset(im + PR_MP, 0, 8); im[PR_MO + 1u] = 4u + 1u; im[PR_MO + 2u] = 2u + 1u; im[PR_MO + 3u] = 9u + 1u;
            memset(im + PR_LOG, 0xFF, PR_LOG_N); pr_w32(im + 8, pr_crc(im, PR_LOG));
        }
        BOOT(ok(knob[K_MO_CHORDS] == MO_ALL && knob[K_MP_BASS] == MP_BOTH && knob[K_MD_DRUMS] == MP_BOTH && knob[K_MP_PAD] == MP_BOTH, "an older build's +PAD: everything out to all, Soft Wax's sound too");
             ok(knob[K_MP_BCH] == 9 && knob[K_MP_PCH] == 3 && knob[K_MD_LANES] == ML_GM + 9 && knob[K_MO_LCC] == 7, "its BASS CH, the pad on CHORD CH + 1, GM CH 10"));
        {
            uint8_t *im = C->nor + PR_MAIN;
            memset(im + PR_MP, 0, 8); im[PR_MO + 1u] = 1u + 1u; im[PR_MO + 3u] = 1u + 1u;
            memset(im + PR_LOG, 0xFF, PR_LOG_N); im[PR_LOG] = 0x46u; im[PR_LOG + 1u] = 0x63u;   /* (its log: NOTES +BASS, BASS CH 4) */
            pr_w32(im + 8, pr_crc(im, PR_LOG));
        }
        BOOT(ok(knob[K_MO_CHORDS] == MO_ALL && knob[K_MP_BASS] == MP_BOTH && knob[K_MD_DRUMS] == MP_SW && knob[K_MP_BCH] == 3, "an older build's log: +BASS on BASS CH 4");
             knob[K_MO_CH] = 6; frames(120));
        /* SURFACE: the device's as MIDI OUT (the header after it, the log's 0x80 ..) */
        BOOT(ok(knob[K_SF_CRACKLE] == 0 && knob[K_SF_WARP] == 8 && knob[K_SF_JITTER] == 6, "SURFACE at power-on");
             knob[K_SF_CRACKLE] = 12; knob[K_SF_HISS] = 20; knob[K_SF_WARP] = 0; frames(120));
        BOOT(ok(knob[K_SF_CRACKLE] == 12 && knob[K_SF_HISS] == 20 && knob[K_SF_WARP] == 0 && knob[K_SF_JITTER] == 6 && knob[K_MO_CH] == 6, "SURFACE kept at power-off, MIDI OUT too");
             ui_save(1); knob[K_SF_JITTER] = 15; frames(120));
        BOOT(ok(knob[K_SF_JITTER] == 15 && knob[K_SF_CRACKLE] == 12, "kept from the log after a save (the header rewritten)"); ui_load(1); ok(knob[K_SF_JITTER] == 15, "a load leaves SURFACE");
             knob[K_MP_PAD] = MP_MIDI; frames(120));
        BOOT(ok(knob[K_MP_PAD] == MP_MIDI && knob[K_MO_CH] == 6, "PAD OUT kept at power-off"); knob[K_MP_PAD] = MP_SW; frames(120));
        BOOT(ok(knob[K_MP_PAD] == MP_SW, "and back to SOFT WAX"));
        memcpy(C->nor, blank, sizeof blank); C->erases = 0;
    }
    BOOT(ok(!pr_at && !pr_used && !C->erases, "an empty chip: nothing loaded or written");
         S[0] = snap();
         sw_page = PG_CHORD; frames(1); tap(SW_BTN_SAVE); ok(sw_page == PG_PRESETS, "SAVE tapped: PRESETS");
         for (i = 0; i <= PG_PERFORM; i++) { sw_page = i; sw_turned = 0; sw_turned_ms = fm1_ms; frames(4);   /* every page draws */
             for (uint32_t b = 0; b < REC.k_tab_n; b++) ok(REC.k_tabs[b][0] >= 'A' && REC.k_tabs[b][0] <= 'Z', "a page's tabs have their names"); }
         sw_page = PG_CHORD; frames(2); sw_page = PG_PRESETS; frames(2);
         if (argc > 1) { frames(10); scr(argv[1]); }
         tap(SW_BTN_SAVE); ok(sw_page == PG_CHORD, "tapped again: back");
         sw_page = PG_SCALE; turn(1, 1); ok(knob[K_CHORD] == CH_SCALE && knob[K_SCALE] == 1u, "SCALE turned: the chord is SCALE's");
         sw_page = PG_CHORD; knob[K_CHORD] = CH_M7; frames(1);
         press(SW_BTN_SAVE); turn(1, 1); let(SW_BTN_SAVE); ok(sw_page == PG_CHORD, "SAVE + a knob: not a tap");
         press(SW_BTN_SAVE); tap(SW_BTN_TAP); let(SW_BTN_SAVE); ok(sw_page == PG_CHORD && !lp_arm, "SAVE + REC: TAP, not a tap");
         press(SW_BTN_SAVE); frames(40); let(SW_BTN_SAVE); ok(sw_page == PG_CHORD, "SAVE held long: not a tap");
         ui_load(2); ok(!C->erases && !pr_at, "an empty slot doesn't load");
         to_slot(2); frames(30); turn(3, 1); frames(2); turn(3, 1); frames(2); turn(3, 2); ok(!C->erases, "one quick turn of SAVE only asks");
         frames(120); turn(3, 1); frames(2); ok(!C->erases, "asked too long ago: asks again"));
    for (i = 0; i < 12u; i++) {                         /* a save and a load, whatever the settings */
        uint32_t s = i % 7u;
        BOOT(scramble(i + 1u); fd_cc[5] = 70u + i; fd_tgt[5] = K_GRIT; S[1] = snap(); ui_save((int)s);
             ok(pr_msg == PM_SAVED && pr_at == 0xFB000u && C->nor[0xFB000u + 128u + 512u * s] == 0x5Fu, "saved, as v6"); Snap a = snap(); ok(same(&S[1], &a), "a save changes nothing");
             scramble(i + 100u); ui_load((int)s); ok(pr_msg == PM_LOADED, "loaded"); a = snap(); ok(same(&S[1], &a), "the preset comes back"));
        BOOT(Snap a = snap(); ok(same(&S[1], &a), "POWER ON LAST: there at power-on"); ok(fd_cc[5] == 70u + i && fd_tgt[5] == K_GRIT, "FADERS kept"));
    }
    for (i = 0; i < 256u; i++) if (C->nor[0xFBF00u + i] != 0xFFu) { ok(0, "the last 256 B stay erased"); break; }
    ok(!C->bad, "no write outside the presets' sector (never the app area: the bootloader checks it)");
    BOOT(sw_page = PG_PRESETS; turn(4, -1); frames(2); ok(!pr_start, "POWER ON INIT"));
    BOOT(Snap a = snap(); ok(!pr_start && same(&S[0], &a), "INIT at power-on");
         sw_page = PG_PRESETS; turn(4, 1));
    {   /* loads: no erase, the last one is LAST, the log cleared at a power-on */
        int e = C->erases;
        BOOT(for (i = 0; i < 50u; i++) ui_load((int)(i % 6u)));
        ok(C->erases == e, "a load doesn't erase");
        BOOT(ok(pr_last == 1u, "LAST is the last loaded"); for (i = 0; i < 50u; i++) ui_load((int)(i % 5u)));
        BOOT(ok(pr_last == 4u && pr_log_n == 0u, "a long log: cleared, LAST kept"));
        BOOT(ok(pr_last == 4u, "and again"));
    }
    {   /* the app area is never written (the FM-1's bootloader checks its CRC-16: "app incomplete"); a torn sector */
        static uint8_t app[0x1000];
        memset(C->nor + 0x8F000u, 0x77, 4096); memcpy(app, C->nor + 0x8F000u, sizeof app);
        BOOT(S[2] = snap(); ui_save(6); ok(pr_msg == PM_SAVED, "saved"));
        BOOT(Snap a = snap(); ok(same(&S[2], &a), "all there at power-on"));
        ok(!memcmp(app, C->nor + 0x8F000u, sizeof app), "the app area's end untouched by saves and power-ons");
        memcpy(app, C->nor + 0xFB000u, sizeof app);
        C->nor[0xFB000u + 900u] ^= 4u;
        BOOT(ok(!pr_used && !pr_at, "torn: no presets, the unit starts"));
        memcpy(C->nor + 0xFB000u, app, sizeof app);
    }
    BOOT(ui_load(3); S[3] = snap(); ui_load(0); S[4] = snap());
    {   /* the power cut at every step of a save */
        static uint8_t keep[0x100000];
        int n, was = 0, now = 0, lost = 0;
        memcpy(keep, C->nor, sizeof keep);
        for (n = 1;; n++) {
            memcpy(C->nor, keep, sizeof keep);
            C->ops = 0; C->cut = 0;
            BOOT(scramble(777u); S[5] = snap(); C->cut = n; C->ops = 0; ui_save(0));
            C->cut = 0;
            if (!died) break;
            /* one copy: a cut in the erase can lose them all (the unit still starts); else old or new, whole */
            BOOT(S[6].vk[1] = (uint8_t)(pr_used == 0u);
                 if (!S[6].vk[1]) { ok(pr_used == 0x7Fu, "cut: seven slots still"); ui_load(3); Snap a = snap(); ok(same(&S[3], &a), "cut: another slot whole");
                 ui_load(0); a = snap(); int o = !memcmp(&a, &S[4], __builtin_offsetof(Snap, t)), w = !memcmp(&a, &S[5], __builtin_offsetof(Snap, t)); ok(o || w, "cut: the slot old or new");
                 S[6].vk[0] = (uint8_t)w; });
            if (S[6].vk[1]) lost++; else if (S[6].vk[0]) now++; else was++;
        }
        printf("a save cut at each of %d steps: %d times the old preset, %d the new, %d lost (cut in the erase)\n", n - 1, was, now, lost);
        ok(n > 10 && now, "the cuts covered the save");
    }
    BOOT(knob[K_ENGINE] = ENG_RESON; frames(3); key(7); static int32_t out[512]; for (i = 0; i < 300u; i++) app_audio_block(out, 32, 0); uint32_t on = 0; for (i = 0; i < sizeof E.chord.v / sizeof *E.chord.v; i++) on += E.chord.v[i].on;
         ok(on == 4u, "RESON: a key struck and let go rings on, four notes");
         char v[16]; sw_val_text(K_DECAY, v); ok(v[0] == '-', "RESON: DECAY shows it does nothing"); sw_val_text(K_V1, v); ok(v[0] == 'S' && v[1] == 'T', "RESON: MATERIAL at 0 is STRING"));
    BOOT(uint8_t old[PR_SLOT_LEN]; uint16_t kk[K_FD_SLOT]; pr_keys(kk); vknob[ENG_PHASE][1] = 3u; knob[K_V2] = 12u; frames(2);   /* a preset from before PHASE */
         pr_pack1(old, kk); old[2] = 0; memset(old + ps_v(ENG_PHASE), 0, 4); old[ps_ed(ENG_PHASE)] = 0; pr_unpack(old, kk); frames(2);
         ok(vknob[ENG_PHASE][1] == vknob0[ENG_PHASE][1] && edrive[ENG_PHASE] == edrive0[ENG_PHASE] && vknob[ENG_VA][1] == 12u, "an older preset leaves PHASE as at power-on"));
    BOOT(fd_cc[0] = 99u; fd_tgt[0] = K_GRIT; fd_shown = 99u; lp_root[0] = 50u; lp_len[0] = 3u; lp_vel[0] = 90u; frames(3);
         press(SW_BTN_SAVE); for (i = 0; i < 27u; i++) if (sw_key_black(i) && sw_key_place(i) == MV_PURGE) key(i);
         let(SW_BTN_SAVE); frames(3);
         ok(fd_cc[0] == 99u && fd_tgt[0] == K_GRIT, "INIT leaves the FADERS' first link"); ok(lp_root[0] == 50u && lp_len[0] == 3u, "INIT leaves the LOOP's first place");
         ok(knob[K_FEEDBACK] == 30u && sw_page != PG_PRESETS, "INIT: the settings at power-on's"));
    {   /* SAVE while PLAY runs: nothing erased (the sound would stop), written 1.5 s after a stop (Theo: a glitch each save) */
        BOOT(knob[K_FEEDBACK] = 41u; frames(2); sw_groove = 1; int e0 = C->erases; ui_save(3);
             char v[16]; sw_val_text(K_PR_SAVE, v);
             ok(C->erases == e0 && pr_pend == 3 && !strcmp(v, "ON STOP"), "saved while playing: nothing erased, ON STOP");
             knob[K_FEEDBACK] = 12u; frames(2); ui_load(3); ok(knob[K_FEEDBACK] == 41u && pr_msg == PM_LOADED, "its load: the waiting copy");
             knob[K_FEEDBACK] = 20u; frames(2); sw_groove = 0; frames(60); ok(C->erases == e0, "stopped 1 s: not yet");
             frames(40); ok(C->erases == e0 + 1 && pr_pend < 0, "stopped 1.5 s: written"));
        BOOT(ui_load(3); ok(knob[K_FEEDBACK] == 41u, "after a power cycle: the sound as it was at SAVE"));
        BOOT(sw_groove = 1; knob[K_FEEDBACK] = 7u; frames(2); int e0 = C->erases; ui_save(4); ok(C->erases == e0, "slot 5 waits");
             knob[K_FEEDBACK] = 9u; frames(2); ui_save(5); ok(C->erases == e0 + 1 && pr_pend == 5, "slot 6 saved meanwhile: 5 written, 6 waits");
             sw_groove = 0; frames(100); ok(C->erases == e0 + 2, "6 written on the stop"));
        BOOT(ui_load(4); ok(knob[K_FEEDBACK] == 7u, "5 kept"); ui_load(5); ok(knob[K_FEEDBACK] == 9u, "6 kept"));
        BOOT(int e0 = C->erases; sw_groove = 0; knob[K_FEEDBACK] = 33u; frames(2); ui_save(6); ok(C->erases == e0 + 1 && pr_pend < 0 && pr_msg == PM_SAVED, "stopped: written at once, as ever"));
    }
    for (i = 0; i < 0x15000u; i++) if (C->nor[i] != 0xA5u) { ok(0, "the app's body untouched"); break; }
    printf("presets: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
