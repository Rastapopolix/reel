/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the presets (RLP1, two sectors), through the firmware's own main loop and flash driver on a simulated chip (app_host.py). Each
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
    if (off != 0xF8000u && off != 0xF9000u) C->bad++;
    for (uint32_t i = 0; i < 4096u; i++) C->nor[off + i] = dead ? (uint8_t)(C->nor[off + i] | rnd()) : 0xFFu;
    C->erases++;
    if (dead) _exit(99);
    return 0;
}
int sim_prog(uint32_t off, const uint8_t *p, uint32_t n)
{
    int dead = sim_dead();
    if (off >> 12 != 0xF8u && off >> 12 != 0xF9u) C->bad++;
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
typedef struct { uint8_t kf[K_FD_SLOT * 4], dest[28], dep[28], lp[256], tape[sizeof rl_reel + sizeof rl_note]; float fb, bpm, wet, t; uint8_t lost, isnew; } Snap;
static Snap snap(void)
{
    Snap s; uint32_t i;
    memset(&s, 0, sizeof s);
    frames(30);
    for (i = 0; i < K_FD_SLOT; i++) if (i != K_ST_ROOT && i != K_ST_LEN && i != K_ST_VEL && !(i >= K_ML_A && i <= K_RL_FRZ) && i != K_RL_RING) memcpy(s.kf + 4u * i, &sw_kf[i], 4);   /* (the top reel's: the tape, compared whole) */
    memcpy(s.dest, mc_dest, 28); memcpy(s.dep, mc_depth, 28);
    for (i = 0; i < LP_MAX; i++) if (lp_root[i]) { s.lp[i] = lp_root[i]; s.lp[64 + i] = lp_len[i]; s.lp[128 + i] = lp_vel[i]; s.lp[192 + i] = lp_chord[i]; }
    memcpy(s.tape, rl_reel, sizeof rl_reel); memcpy(s.tape + sizeof rl_reel, rl_note, sizeof rl_note);
    s.t = E.delay.p.time; s.fb = E.delay.p.fb; s.wet = E.m.wet;
    s.bpm = (float)sw_f16;
    return s;
}
static int same(const Snap *a, const Snap *b)
{
    const uint8_t *p = (const uint8_t *)a, *q = (const uint8_t *)b;
    if (fm_fabsf(a->t - b->t) > 0.0065f * a->t) { printf("  (echo: %f s, %f s)\n", a->t, b->t); return 0; }   /* (it follows the tempo to within 0.3 %, from above or below) */
    for (uint32_t i = 0; i < __builtin_offsetof(Snap, t); i++) if (p[i] != q[i]) { printf("  (differs at byte %u: %u, %u)\n", i, p[i], q[i]); return 0; }
    return 1;
}
static void scramble(uint32_t seed)                     /* every knob turned somewhere, as a player could */
{
    uint32_t i, k;
    sr = seed * 2654435761u | 1u;
    for (k = 0; k < K_FD_SLOT; k++) {
        if (k == K_LP_CLEAR || (k >= K_ST_STEP && k <= K_ST_VEL) || (k >= K_ML_A && k <= K_RL_FRZ) || k == K_RL_RING) continue;   /* (the top reel's: they write the tape) */
        knob[k] = (uint8_t)(rnd() % (K_MAX[k] + 1u)); knob_f[k] = sw_is_fine(k) ? rnd() & 7u : 0;
    }
    frames(2);
    for (i = 0; i < 28u; i++) {
        do k = rnd() % K_COUNT; while (sw_no_macro(k));
        mc_dest[i / 4][i & 3] = (uint8_t)k; mc_depth[i / 4][i & 3] = (int8_t)(5 * (int)(rnd() % 41u) - 100);
    }
    for (i = 0; i < LP_MAX; i++) { lp_root[i] = rnd() & 1u ? 29u + rnd() % 55u : 0u; lp_len[i] = 1u + rnd() % 16u; lp_vel[i] = (uint8_t)(rnd() % 21u * 127u / 20u); lp_chord[i] = rnd() & 1u; }   /* (STEPS' 21 velocities) */
    rl_clear();                                         /* the tape: some reels empty, the rest with notes, up to the room */
    for (i = 0; i < RL_REELS; i++) {
        RlReel *r = &rl_reel[i];
        if (rnd() % 5u == 0u) continue;
        r->len = (uint16_t)(1u + rnd() % RL_TICKS); r->age = (uint16_t)(rnd() % 65000u); r->level = rnd() % 21u; r->pan = rnd() % 21u;
        r->speed = rnd() % RL_SPEEDS; r->drift = rnd() % 21u; r->wear = rnd() % 21u; r->sound = rnd() % RS_COUNT; r->flags = rnd() & RLF_ALL; r->arp = (uint8_t)(rnd() % RL_ARPS | rnd() % AO_COUNT << 4);
        r->tone = rnd() % 21u; r->att = rnd() % 21u; r->rel = rnd() % 21u; r->echo = rnd() % 21u; r->rev = rnd() % 21u;
        for (k = rnd() % 30u; k; k--) (void)rl_add(i, rnd() % r->len, 1u + rnd() % RL_TICKS, rnd() & 127u, rnd() % (RL_VEL + 1u));
    }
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
    memset(C->nor + 0xE0000u, 0xFF, 0x5000u);   /* (0xF8000 .. 0xF9FFF: Tessera's data, as a unit coming from Tessera MIDI) */

    BOOT(uint16_t kk[K_FD_SLOT]; pr_keys(kk);
         for (i = 0; i < K_FD_SLOT; i++) for (uint32_t j = 0; j < i; j++) if (kk[i] == kk[j]) { printf("%s %s\n", K_NAME[i], K_NAME[j]); ok(0, "two settings with one key"); });
    {   /* every setting a preset keeps has an ID, none twice, and one place in RL_ORDER; every FINE one its eighths */
        uint32_t n = 0, j, k, a, b, bad = 0;
        for (i = 0; i < K_COUNT; i++) {
            if (K_ID[i]) n++;
            for (j = 0; j < i; j++) if (K_ID[i] && K_ID[i] == K_ID[j]) { printf("  %s, %s\n", K_NAME[i], K_NAME[j]); ok(0, "two settings with one ID"); }
            if (i < K_FD_SLOT && !K_ID[i] && i != K_LP_CLEAR && !(i >= K_ST_ROOT && i <= K_ST_VEL) && !(i >= K_ML_A && i <= K_RL_FRZ) && i != K_RL_RING && i != K_CLICK && i != K_CK_LEVEL && i != K_SHED && i != K_SHED_TO && i != K_MEET && !sw_spare(i))   /* (an empty place: no setting) */ { printf("  %s\n", K_NAME[i]); ok(0, "a setting with no ID (give it the next free one in K_ID, append it to RL_ORDER)"); }
        }
        printf("presets: %u settings kept, room for %u; %u notes a preset\n", n, PS_N, RL_NOTES);
        for (k = 0; k < K_COUNT; k++) if (K_ID[k]) {
            for (a = b = 0; a < sizeof RL_ORDER; a++) b += RL_ORDER[a] == K_ID[k];
            if (b != 1u) { printf("  %s\n", K_NAME[k]); ok(0, "a setting kept has one place in RL_ORDER (append its ID)"); }
            if (!!sw_is_fine(k) != (pr_fine_at(K_ID[k]) < PS_FINE)) { printf("  %s\n", K_NAME[k]); bad++; }
        }
        ok(!bad, "a slot keeps the eighths of every FINE setting (RL_FINE: append a new FINE setting's ID)");
        for (a = 0; a < sizeof RL_ORDER; a++) for (b = 0; b < a; b++) if (RL_ORDER[a] == RL_ORDER[b]) ok(0, "an ID twice in RL_ORDER");
        for (a = 0; a < sizeof RL_FINE; a++) for (b = 0; b < a; b++) if (RL_FINE[a] == RL_FINE[b]) ok(0, "an ID twice in RL_FINE");
        ok(RL_ORDER[0] == 1u && RL_ORDER[27] == 33u && sizeof RL_ORDER >= 77u && RL_ORDER[76] == 134u, "RL_ORDER as first written (FIXED: append only)");
        ok(PR_SND_LEN == 432u && PR_SLOT_LEN == 952u && PS_NOTE == 504u, "a slot's layout as first written (FIXED)");
    }
    BOOT(uint8_t s5[PR_SLOT_LEN]; uint16_t kk[K_FD_SLOT]; pr_keys(kk); scramble(901u); (void)kk;   /* a slot from a build with fewer settings */
         uint32_t last = pr_knob_id(RL_ORDER[sizeof RL_ORDER - 1u]); pr_pack(s5);
         s5[1] = (uint8_t)(sizeof RL_ORDER - 1u); knob[last] = (uint8_t)(knob0[last] ? 0u : 1u); pr_unpack(s5, 1);
         ok(knob[last] == knob0[last], "a slot without the newest setting: it loads as at power-on"));
    BOOT(uint8_t s6[PR_SLOT_LEN]; scramble(902u); knob[K_TEMPO] = 60u; knob[K_SCALE] = 3u; frames(2); Snap a = snap(); pr_pack_slot(s6); s6[0] = PS_TAG_OLD;   /* a slot from before Reel's own pages */
         for (i = PS_VC; i < PS_LP; i++) s6[i] = (uint8_t)rnd();
         ok(pr_is_slot(s6), "an older slot is still one"); pr_unpack(s6, 1); pr_unpack_tape(s6); frames(2); Snap b = snap(); uint32_t bad = 0;
         for (i = 0; i < RL_REELS; i++) { const RlReel *p = (const RlReel *)a.tape + i; bad += p->len != rl_reel[i].len || p->n != rl_reel[i].n || p->sound != rl_reel[i].sound || p->speed != rl_reel[i].speed || rl_reel[i].tone != RL_TONE0 || rl_reel[i].att != RL_ATT0; }
         ok(!bad && !memcmp(a.tape + sizeof rl_reel, b.tape + sizeof rl_reel, sizeof rl_note), "its tape whole, with a new reel's voice");
         ok(knob[K_TEMPO] == 60u && knob[K_SCALE] == 3u && knob[K_FEEDBACK] == knob0[K_FEEDBACK] && mc_dest[0][0] == mc_dest0[0][0], "the settings Reel still has; its echoes and macros as at power-on"));
    BOOT(uint8_t sl[PR_SLOT_LEN]; uint32_t n, j, bad = 0;   /* the tape: every value read is checked; damage reads as something sane */
         for (j = 0; j < 40u; j++) {
             scramble(1000u + j); Snap a = snap(); pr_pack_slot(sl); rl_clear(); pr_unpack_tape(sl); Snap b = snap();
             bad += memcmp(a.tape, b.tape, sizeof a.tape) != 0;
             for (n = PS_REEL; n < PR_SLOT_LEN; n++) sl[n] = (uint8_t)rnd();
             pr_unpack_tape(sl);
             for (n = 0; n < RL_REELS; n++) { const RlReel *r = &rl_reel[n]; uint32_t f = rl_first(n), k;
                 if (r->len > RL_TICKS || r->level > 20u || r->pan > 20u || r->speed >= RL_SPEEDS || r->drift > 20u || r->wear > 20u || r->sound >= RS_SOUNDS || (r->n && !r->len)) bad += 100u;
                 for (k = 0; k < r->n; k++) { const RlNote *e = &rl_note[f + k]; if (e->at >= r->len || !e->len || e->note > 127u || e->vel > RL_VEL || (k && e->at < rl_note[f + k - 1u].at)) bad += 100u; } }
             if (rl_count() > RL_NOTES) bad += 100u;
         }
         ok(!bad, "the tape packs and unpacks whole; a damaged slot's tape reads as sane reels"));
    BOOT(uint32_t r;   /* the store: notes in order of start, the room shared, reels independent */
         rl_clear(); rl_reel[2].len = 24u * 17u; rl_reel[4].len = 24u * 13u;
         ok(rl_add(2, 100, 24, 60, 20) && rl_add(2, 10, 24, 62, 20) && rl_add(4, 0, 48, 67, 31) && rl_add(2, 100, 12, 64, 9), "notes in");
         ok(!rl_add(1, 0, 1, 60, 1) && !rl_add(2, 24u * 17u, 1, 60, 1), "none into an empty reel or past a loop's end");
         ok(rl_first(4) == 3u && rl_note[0].note == 62u && rl_note[1].note == 60u && rl_note[2].note == 64u && rl_note[3].note == 67u, "in order of start, the same tick after");
         rl_del(2, 0); ok(rl_reel[2].n == 2u && rl_note[0].note == 60u && rl_first(4) == 2u && rl_note[2].note == 67u, "one out");
         for (r = 0; rl_add(4, r % 300u, 1, 50, 5); r++) {}
         ok(rl_count() == RL_NOTES && r == RL_NOTES - 3u, "the room is the store's, shared");
         rl_erase(4); ok(rl_count() == 2u && !rl_reel[4].len && rl_reel[4].level == 16u, "a reel erased, its notes out"));
    BOOT(ok(!pr_used && !pr_at && !C->erases, "the sectors holding Tessera's data: no presets, nothing written, the unit starts"));
    memset(C->nor + 0xF8000u, 0xFF, 0x2000u);
    if (boot) BOOT(char n[256]; for (i = 0; i < 75u; i++) { snprintf(n, sizeof n, "%s-%04u.ppm", boot, fm1_ms - 1000u); scr(n); frames(2); });
    BOOT(frames(40); uint32_t k = 0; for (i = 0; i < 57600u; i++) k += fb[i] == rg_ink(&REC, 0, 0); ok(k > 300u, "power-on: PHASE, the deck's rings in their inks");
         turn(1, 1); frames(4); for (k = i = 0; i < 57600u; i++) k += fb[i] == swap16(ux.theme); ok(k < 15000u, "a knob turned: the main screen at once"));
    BOOT(frames(150); uint32_t k = 0; for (i = 0; i < 57600u; i++) k += fb[i] == rg_ink(&REC, 0, 0); ok(k > 500u && k < 15000u, "then the main screen, in reel A's ink"));
    {   /* DAY: on a chip with nothing saved, then beside presets (below) */
        static uint8_t blank[0x100000]; memcpy(blank, C->nor, sizeof blank);
        BOOT(S[0] = snap(); sw_page = PG_AGEING; frames(150); uint16_t night = fb[0];
             press(SW_BTN_SAVE); tap(SW_BTN_LOOK); let(SW_BTN_SAVE); frames(4);
             ok(sw_day && sw_page == PG_AGEING && ux.bg == SW_PAPER, "SAVE + GLO: DAY, the page stays"); uint32_t k = 0;
             for (i = 0; i < 57600u; i++) k += fb[i] == swap16(SW_PAPER); ok(k > 42000u, "DAY: mostly paper"); if (argc > 3) { turn(1, 1); frames(4); scr(argv[3]); });
        BOOT(ok(sw_day && ux.bg == SW_PAPER && !pr_used && fd_cc[3] == 35u && fd_tgt[3] == K_ECHO, "DAY kept on a chip without presets, the FADERS' links too");
             uint32_t k; frames(150); for (k = i = 0; i < 57600u; i++) k += fb[i] == swap16(SW_PAPER); ok(k > 42000u, "DAY: the main screen on paper after the animation");
             Snap a = snap(); ok(same(&S[0], &a), "the power-on sound as ever");
             ui_save(1); ok(pr_msg == PM_SAVED, "a save in DAY"));
        BOOT(ok(sw_day && pr_used == 2u, "DAY in a save"); press(SW_BTN_SAVE); tap(SW_BTN_LOOK); let(SW_BTN_SAVE); ok(!sw_day, "NIGHT again"));
        BOOT(ok(!sw_day && !sw_pal && pr_used == 2u, "NIGHT kept (Reel: no pressings)");
             press(SW_BTN_SAVE); tap(SW_BTN_LOOK); let(SW_BTN_SAVE); ok(sw_day, "DAY"); press(SW_BTN_SAVE); tap(SW_BTN_LOOK); let(SW_BTN_SAVE); ok(!sw_day && !sw_pal, "NIGHT: two looks, back and forth"));
        BOOT(ok(!sw_day && !sw_pal && pr_used == 2u, "plain NIGHT kept"));
        BOOT(press(SW_BTN_SAVE); tap(SW_BTN_OCTUP); let(SW_BTN_SAVE); ok(sw_pal == 1u && REC.pal == 1u && !sw_day, "SAVE + OCT+: the next palette, NIGHT stays");
             press(SW_BTN_SAVE); tap(SW_BTN_LOOK); let(SW_BTN_SAVE); ok(sw_day && sw_pal == 1u && REC.day, "DAY keeps the palette"); frames(100));
        BOOT(ok(sw_day && sw_pal == 1u, "DAY and MONO kept at power-off");
             for (i = 0; i < 3u; i++) { press(SW_BTN_SAVE); tap(SW_BTN_OCTUP); let(SW_BTN_SAVE); }
             ok(sw_pal == 0u, "round the four palettes"); press(SW_BTN_SAVE); tap(SW_BTN_LOOK); let(SW_BTN_SAVE); frames(100));
        BOOT(ok(!sw_day && !sw_pal, "NIGHT and MOSAIC again"));
        /* PAGE TIME (Soft Wax's): 8 S at first; SAVE + SEL: STAY, 2.5 S, 8 S; not over REC or a word; kept as the look */
#define PTIME() do { press(SW_BTN_SAVE); tap(SW_BTN_PTIME); let(SW_BTN_SAVE); } while (0)
        BOOT(frames(150); sw_page = PG_SPACE; turn(1, 1); frames(440); ok(sw_ptime == 1u && REC.panel_on && REC.knobs_on, "8 S from the start: a page up at 7 s"); frames(80); ok(!REC.panel_on, "gone at 8.3 s");
             fm1_in.notes = 1u << 13; fm1_in.notes_pressed |= 1u << 13; frames(4); ok(mc_held && REC.panel_on, "a macro key: its four"); fm1_in.notes = 0; frames(170); ok(!REC.panel_on, "let go: gone at 2.7 s, not 8");
             sw_cc_knob[K_RL_TONE] = 100u + 1u; frames(4); ok(REC.knobs_on && !strcmp(REC.k_label[K_RL_TONE & 3u], sw_knob_short(K_RL_TONE)) && REC.k_mark == (K_RL_TONE & 3u) + 1u && sw_page == PG_SPACE, "a CC on another page: that page's four, it marked"); frames(170); ok(!REC.panel_on, "and gone");
             PTIME(); ok(sw_ptime == 2u && sw_page == PG_SPACE, "SAVE + SEL: STAY, the page stays the page"); frames(10);
             ok(!REC.panel_on && !strcmp(REC.corner[3], "STAY") && !strcmp(REC.corner_br2, "PAGE TIME"), "the corner says it"); frames(100);
             turn(1, 1); frames(4000); ok(REC.panel_on && REC.k_mark == 1u, "STAY: up after a minute, KNOB 1 marked");
             rl_say("ADD C"); frames(4); ok(!REC.panel_on && !strcmp(REC.corner[3], "ADD C"), "a move's word: seen"); frames(100); ok(REC.panel_on, "then the page");
             rl_arm = 1; frames(4); ok(!REC.panel_on, "REC armed: the deck"); rl_arm = 0; frames(4); ok(REC.panel_on, "and back");
             sw_page = PG_ABOUT; sw_turned = 0; frames(200); ok(!REC.panel_on, "ABOUT: its card"); ok(pr_used == 2u, "the presets untouched"));
        BOOT(ok(sw_ptime == 2u && !sw_day && !sw_pal && pr_used == 2u, "STAY kept at power-off (the log)"); char v[16]; ui_save(1); sw_val_text(K_PR_SLOT, v); ok(!strcmp(v, "2 LOADED"), "saved: LOADED"); knob[K_PR_SLOT] = 0; frames(2); sw_val_text(K_PR_SLOT, v); ok(!strcmp(v, "1"), "another: not"));
        BOOT(ok(sw_ptime == 2u && !sw_day && !sw_pal, "and in a save (the header), the look as it was"); PTIME(); ok(!sw_ptime, "2.5 S");
             frames(100); sw_page = PG_SPACE; turn(1, 1); frames(125); ok(REC.panel_on, "2.5 S: up at 2 s"); frames(45); ok(!REC.panel_on, "gone at 2.7 s"));
        BOOT(ok(!sw_ptime, "2.5 S kept"); ui_save(1));
        { uint8_t *im = C->nor + PR_MAIN; im[14] &= 7u; memset(im + PR_LOG, 0xFF, PR_LOG_N); pr_w32(im + 8, pr_crc(im, PR_LOG)); }
        BOOT(ok(sw_ptime == 1u && pr_used == 2u, "presets from before PAGE TIME: 8 S, all there"));
        /* MIDI OUT: the device's, kept at power-off as the look (a log note once a change has rested 1.5 s) */
        /* CROW and JF: kept the same way, in the log, then the header; an image from before them: OFF */
        memcpy(C->nor, blank, sizeof blank); C->erases = 0;
        BOOT(frames(5); knob[K_MO_CH] = 3; frames(120); knob[K_CR_1] = 9; knob[K_CR_4] = 32; knob[K_JF] = 1; knob[K_JF_TR] = 12; knob[K_JF_HOLD] = 1; knob[K_WS] = 4; knob[K_WS_TR] = 30; knob[K_CI_2] = 20; sw_pal = 0; sw_dev_hash[3] = 0x5C; frames(120));
        BOOT(ok(knob[K_CR_1] == 9 && !knob[K_CR_2] && knob[K_CR_4] == 32 && knob[K_JF] == 1 && knob[K_JF_TR] == 12 && knob[K_JF_LEV] == 20 && knob[K_JF_HOLD] == 1 && knob[K_MO_CH] == 3 && sw_dev_hash[3] == 0x5C && knob[K_WS] == 4 && knob[K_WS_TR] == 30 && !knob[K_CI_1] && knob[K_CI_2] == 20, "CROW, JF, W/, CROW IN kept at power-off (the log)"); ui_save(5); frames(120));
        BOOT(ok(knob[K_CR_1] == 9 && knob[K_CR_4] == 32 && knob[K_JF_TR] == 12 && knob[K_JF_HOLD] == 1 && knob[K_MO_CH] == 3 && sw_dev_hash[3] == 0x5C && knob[K_WS] == 4 && knob[K_WS_TR] == 30 && knob[K_CI_2] == 20, "and in the header after a save"));
        { uint8_t *im = C->nor + PR_MAIN; memset(im + 116, 0, 4); memset(im + 124, 0, 4); memset(im + PR_LOG, 0xFF, PR_LOG_N); pr_w32(im + 8, pr_crc(im, PR_LOG)); }
        BOOT(ok(!knob[K_CR_1] && !knob[K_JF] && knob[K_JF_TR] == 24 && knob[K_JF_LEV] == 20 && knob[K_MO_CH] == 3 && pr_used, "presets from before CROW: OFF, all there"));
        memcpy(C->nor, blank, sizeof blank); C->erases = 0;
        BOOT(frames(150); ok(!C->erases && !pr_at, "an empty chip left on: MIDI OUT writes nothing"));
        BOOT(sw_page = PG_MIDIOUT; knob[K_MO_CLOCK] = 1; knob[K_MO_CHORDS] = MO_ALL + 2; knob[K_MO_REELS] = 9; frames(120);
             ok(pr_at && !pr_used, "MIDI OUT changed on an empty chip: kept, no preset made");
             uint32_t n0 = pr_log_n; for (i = 0; i < 16u; i++) { knob[K_MO_CH] = (uint8_t)i; frames(3); } knob[K_MO_CH] = 5; frames(120);
             ok(pr_log_n == n0 + 3u, "CHORD CH turned through sixteen: one record in the log (three bytes)");
             sw_dev_hash[1] = 0xA7; frames(120));
        BOOT(ok(knob[K_MO_CLOCK] == 1 && knob[K_MO_CHORDS] == MO_ALL + 2 && knob[K_MO_CH] == 5 && knob[K_MO_REELS] == 9, "MIDI OUT kept at power-off");
             ok(sw_dev_hash[1] == 0xA7 && !sw_dev_hash[0], "DEV 2's device kept");
             ui_save(1); ok(pr_msg == PM_SAVED, "a save"); knob[K_MO_CH] = 6; ui_load(1); ok(knob[K_MO_CH] == 6, "a load leaves MIDI OUT"); frames(120));
        BOOT(ok(knob[K_MO_CH] == 6 && knob[K_MO_REELS] == 9 && knob[K_MO_CLOCK] == 1, "kept through a save and a load");
             ok(sw_dev_hash[1] == 0xA7, "the devices: in the header after a save"));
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
         sw_page = PG_CHORD; knob[K_CHORD] = CH_M7; frames(1); turn(4, 1); ok(knob[K_CHORD] == CH_SCALE && knob[K_NOTES] == knob0[K_NOTES] + 1u, "NOTES turned: the chord is SCALE's");
         sw_page = PG_CHORD; knob[K_CHORD] = CH_M7; frames(1);
         press(SW_BTN_SAVE); turn(1, 1); let(SW_BTN_SAVE); ok(sw_page == PG_CHORD, "SAVE + a knob: not a tap");
         press(SW_BTN_SAVE); tap(SW_BTN_TAP); let(SW_BTN_SAVE); ok(sw_page == PG_CHORD && !lp_arm, "SAVE + REC: TAP, not a tap");
         press(SW_BTN_SAVE); frames(40); let(SW_BTN_SAVE); ok(sw_page == PG_CHORD, "SAVE held long: not a tap");
         ui_load(2); ok(!C->erases && !pr_at, "an empty slot doesn't load");
         to_slot(2); frames(30); turn(3, 1); frames(2); turn(3, 1); frames(2); turn(3, 2); ok(!C->erases, "one quick turn of SAVE only asks");
         frames(120); turn(3, 1); frames(2); ok(!C->erases, "asked too long ago: asks again"));
    for (i = 0; i < 12u; i++) {                         /* a save and a load, whatever the settings */
        uint32_t s = i % 7u;
        BOOT(scramble(i + 1u); fd_cc[5] = 70u + i; fd_tgt[5] = K_WARP; S[1] = snap(); ui_save((int)s);
             ok(pr_msg == PM_SAVED && pr_at == 0xF9000u && C->nor[pr_sector(s) + pr_slot_off(s)] == PS_TAG, "saved, in its sector"); Snap a = snap(); ok(same(&S[1], &a), "a save changes nothing");
             scramble(i + 100u); ui_load((int)s); ok(pr_msg == PM_LOADED, "loaded"); a = snap(); ok(same(&S[1], &a), "the preset comes back"));
        BOOT(Snap a = snap(); ok(same(&S[1], &a), "POWER ON LAST: there at power-on"); ok(fd_cc[5] == 70u + i && fd_tgt[5] == K_WARP, "FADERS kept"));
    }
    for (i = 0; i < 256u; i++) if (C->nor[0xF8F00u + i] != 0xFFu || C->nor[0xF9F00u + i] != 0xFFu) { ok(0, "the last 256 B of each stay erased"); break; }
    ok(!C->bad, "no write outside the presets' two sectors (never the app area: the bootloader checks it)");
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
        memcpy(app, C->nor + 0xF9000u, sizeof app);
        C->nor[0xF9000u + 900u] ^= 4u;
        BOOT(ok(pr_used == 0x0Fu && !pr_at, "MAIN torn: its slots gone, LOW's four still, the unit starts"); ui_load(2); ok(pr_msg == PM_LOADED, "LOW's load"));
        memcpy(C->nor + 0xF9000u, app, sizeof app);
        memcpy(app, C->nor + 0xF8000u, sizeof app);
        C->nor[0xF8000u + 2000u] ^= 4u;
        BOOT(ok(pr_used == 0x70u && pr_at, "LOW torn: its slots gone, MAIN's three still"); ui_load(5); ok(pr_msg == PM_LOADED, "MAIN's load"));
        memcpy(C->nor + 0xF8000u, app, sizeof app);
    }
    BOOT(ui_load(5); S[3] = snap(); ui_load(0); S[4] = snap());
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
            /* one copy: a cut in LOW's erase can lose its four (the unit still starts, MAIN's three whole); else old or new */
            BOOT(S[6].lost = (uint8_t)(!(pr_used & 0x0Fu));
                 ok((pr_used & 0x70u) == 0x70u, "cut: MAIN's three still"); ui_load(5); Snap a = snap(); ok(same(&S[3], &a), "cut: a slot in the other sector whole");
                 if (!S[6].lost) { ok(pr_used == 0x7Fu, "cut: seven slots still");
                 ui_load(0); a = snap(); int o = !memcmp(&a, &S[4], __builtin_offsetof(Snap, t)), w = !memcmp(&a, &S[5], __builtin_offsetof(Snap, t)); ok(o || w, "cut: the slot old or new");
                 S[6].isnew = (uint8_t)w; });
            if (S[6].lost) lost++; else if (S[6].isnew) now++; else was++;
        }
        printf("a save cut at each of %d steps: %d times the old preset, %d the new, %d lost (cut while its sector was rewritten: its four lost, the other three whole)\n", n - 1, was, now, lost);
        ok(n > 10 && now, "the cuts covered the save");
    }
    BOOT(fd_cc[0] = 99u; fd_tgt[0] = K_WARP; fd_shown = 99u; lp_root[0] = 50u; lp_len[0] = 3u; lp_vel[0] = 90u; frames(3);
         press(SW_BTN_SAVE); for (i = 0; i < 27u; i++) if (sw_key_black(i) && sw_key_place(i) == MV_ERASE) key(i);
         let(SW_BTN_SAVE); frames(3);
         ok(fd_cc[0] == 99u && fd_tgt[0] == K_WARP, "INIT leaves the FADERS' first link"); ok(lp_root[0] == 50u && lp_len[0] == 3u, "INIT leaves the pulse's first place");
         ok(knob[K_FEEDBACK] == knob0[K_FEEDBACK] && sw_page != PG_PRESETS, "INIT: the settings at power-on's"));
    {   /* SAVE while PLAY runs: nothing erased (the sound would stop), written 1.5 s after a stop (Theo: a glitch each save) */
        BOOT(knob[K_FEEDBACK] = 31u; frames(2); sw_groove = 1; int e0 = C->erases; ui_save(3);
             char v[16]; sw_val_text(K_PR_SAVE, v);
             ok(C->erases == e0 && pr_pend == 3 && !strcmp(v, "ON STOP"), "saved while playing: nothing erased, ON STOP");
             knob[K_FEEDBACK] = 12u; frames(2); ui_load(3); ok(knob[K_FEEDBACK] == 31u && pr_msg == PM_LOADED, "its load: the waiting copy");
             knob[K_FEEDBACK] = 20u; frames(2); sw_groove = 0; frames(60); ok(C->erases == e0, "stopped 1 s: not yet");
             frames(40); ok(C->erases == e0 + 1 && pr_pend < 0, "stopped 1.5 s: written"));
        BOOT(ui_load(3); ok(knob[K_FEEDBACK] == 31u, "after a power cycle: the sound as it was at SAVE"));
        BOOT(sw_groove = 1; knob[K_FEEDBACK] = 7u; frames(2); int e0 = C->erases; ui_save(4); ok(C->erases == e0, "slot 5 waits");
             knob[K_FEEDBACK] = 9u; frames(2); ui_save(5); ok(C->erases == e0 + 1 && pr_pend == 5, "slot 6 saved meanwhile: 5 written, 6 waits");
             sw_groove = 0; frames(100); ok(C->erases == e0 + 2, "6 written on the stop"));
        BOOT(ui_load(4); ok(knob[K_FEEDBACK] == 7u, "5 kept"); ui_load(5); ok(knob[K_FEEDBACK] == 9u, "6 kept"));
        BOOT(int e0 = C->erases; sw_groove = 0; knob[K_FEEDBACK] = 33u; frames(2); ui_save(6); ok(C->erases == e0 + 1 && pr_pend < 0 && pr_msg == PM_SAVED, "stopped: written at once, as ever"));
    }
    {   /* another firmware's work at 0xF9000 (Rinse's scenes): nothing here writes over it unasked, and asked, it is named */
        #define THEIRS() (!memcmp(C->nor + 0xF9000u, "RNS1", 4) && C->nor[0xF9800u] == 0x77u)
        #define PUT_THEIRS() do { memset(C->nor + 0xF8000u, 0xFF, 0x1000u); memset(C->nor + 0xF9000u, 0x77, 0x1000u); memcpy(C->nor + 0xF9000u, "RNS1", 4); } while (0)
        PUT_THEIRS(); int e = C->erases;
        BOOT(knob[K_MO_CLOCK] ^= 1u; frames(150); knob[K_PR_START] ^= 1u; frames(150); ok(THEIRS() && C->erases == e, "Rinse's scenes there: a setting changed writes nothing"));
        BOOT(ui_save(0); frames(5); ok(THEIRS() && pr_used & 1u && pr_msg == PM_SAVED, "  preset 1 saved, in its own sector: the scenes are left"));
        BOOT(ui_load(0); ok(pr_msg == PM_LOADED, "  and it is there at the next power-on"));
        BOOT(to_slot(5); frames(30); turn(3, 1); frames(2); char v[16]; sw_val_text(K_PR_SAVE, v);
             ok(THEIRS() && !strcmp(v, "REPLACE?") && !strcmp(REC.k_tabs[1], "RINSE"), "preset 6, which lives there: RINSE REPLACE?"); if (argc > 1) scr("build/reel-replace.ppm");
             fm1_ms += 6000u; frames(3); turn(3, 1); frames(2); ok(THEIRS(), "  left alone, it asks again"); frames(30); turn(3, 1); frames(3);
             ok(!THEIRS() && pr_msg == PM_SAVED && !pr_alien, "  turned again: saved over it"));
        BOOT(ui_load(5); ok(pr_msg == PM_LOADED, "  preset 6 kept"); to_slot(6); frames(30); turn(3, 1); frames(2); ok(pr_msg == PM_SURE, "  then SURE?, as ever"));
        PUT_THEIRS();
    }
    for (i = 0; i < 0x15000u; i++) if (C->nor[i] != 0xA5u) { ok(0, "the app's body untouched"); break; }
    printf("presets: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
