/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: SENDS, the drums into the echoes (app_host.py; make test). Off at power-on, so the drums stay dry; SNARE,
 * HATS and PERC SEND feed the delay, the kick never; THROW's target: the next stab, the next stab and snare, or the snare
 * alone, from the key and CC 20; the THROW key lit while a throw waits; a preset keeps the four, an older slot loads them
 * as at power-on. */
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

static uint32_t snares;                                 /* snare hits heard, and the last one's send */
static float sn_amp, sn_sg;
static void block(void)
{
    static int32_t o[2 * BLOCK];
    app_audio_block(o, BLOCK, 0);
    DrumVoice *v = &E.drums.v[DR_SNARE];
    if (v->on && v->amp > sn_amp + 0.01f) { snares++; sn_sg = v->sg; }
    sn_amp = v->on ? v->amp : 0.0f;
}
static uint32_t blocks;
static void frame(void) { fm1_ms += 17; app_frame(fm1_ms); }
static void run(float sec) { int b = (int)(sec * 44100 / BLOCK); for (int i = 0; i < b; i++) { if (blocks++ % 23u == 0u) frame(); block(); } }
static uint32_t black(uint32_t n) { uint32_t k, p = 0; for (k = 0; k < 27u; k++) if (sw_key_black(k) && p++ == n) return 1u << k; return 0; }
static void tap(uint32_t n)
{
    fm1_in.notes |= black(n); fm1_in.notes_pressed |= black(n); frame();
    fm1_in.notes &= ~black(n); frame();
}
static int lit(uint32_t n)                              /* black key n's LED */
{
    uint32_t k = 0, p, r;
    while (!(black(n) >> k & 1u)) k++;
    for (p = 0; p < sizeof FM1_KEYMAP[0]; p++) for (r = 1; r < 5u; r++) if (FM1_KEYMAP[r][p] == (int8_t)(14u + k)) return fm1_led[p] >> r & 1u;
    return -1;
}
static double pool(void)                               /* what the echoes hold: the delay's memory */
{
    double a = 0.0;
    for (int i = 0; i < E.delay.pool_n; i++) a += fabs((double)E.delay.pool[i]);
    return a / E.delay.pool_n;
}
static void quiet(void)                                 /* the echoes emptied */
{
    ev_put(EV_PURGE, 0); run(1.5f);
}

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024; knob[K_PATTERN] = PAT_SKANK;   /* SKANK: the groove's stabs (power-on: HAND) */

    ok(knob[K_DR_THROW] == TH_STAB && !knob[K_SN_SEND] && !knob[K_HAT_SEND] && !knob[K_PC_SEND], "power-on: THROW the stab, no sends");
    ok(pb_at(4, PG_DSEND) == 4u, "SENDS: ARP's fourth page (the drums', then the bass's)");

    /* the drums alone, the chord kept out of the echoes (ECHO SEND 0): with no sends, nothing reaches the delay */
    knob[K_SEND] = 0; knob[K_DR_BANK] = 3; knob[K_DR_DENS] = 20; knob[K_FEEDBACK] = 40;
    sw_groove = 1; sw_restart = 1; run(0.5f); quiet();
    snares = 0; run(3);
    ok(snares > 2, "the groove: the snare plays");
    ok(pool() < 0.5, "no sends: the drums stay dry");

    /* SNARE SEND: into the echoes; the kick never, whatever the others */
    knob[K_SN_SEND] = 20; run(0.1f);
    ok(fabsf(E.drums.send[DR_SNARE] - 1.0f) < 1e-6f && E.drums.send[DR_KICK] == 0.0f, "SNARE SEND 20: full; the kick none");
    run(3);
    double sn = pool();
    ok(sn > 5.0, "SNARE SEND: the echoes fill");
    knob[K_SN_SEND] = 0; knob[K_HAT_SEND] = 10; knob[K_PC_SEND] = 10; run(0.1f);
    ok(fabsf(E.drums.send[DR_HATS] - 0.5f) < 1e-6f && fabsf(E.drums.send[DR_PERC] - 0.5f) < 1e-6f, "HATS, PERC SEND 10: half");
    knob[K_HAT_SEND] = 0; knob[K_PC_SEND] = 0; run(0.1f); quiet();
    {   /* the kick alone, every send up: still dry */
        static Drums S; float l[BLOCK], r[BLOCK], xl[BLOCK], xr[BLOCK], x = 0.0f;
        drums_init(&S); S.send[DR_SNARE] = S.send[DR_HATS] = S.send[DR_PERC] = 1.0f; drums_hit(&S, DR_KICK, 1.0f);
        for (int b = 0; b < 200; b++) {
            for (int i = 0; i < BLOCK; i++) l[i] = r[i] = xl[i] = xr[i] = 0.0f;
            drums_block(&S, l, r, xl, xr, BLOCK);
            for (int i = 0; i < BLOCK; i++) x += fabsf(xl[i]) + fabsf(xr[i]);
        }
        ok(x == 0.0f, "the kick: nothing into the echoes");
        drums_init(&S); S.send[DR_SNARE] = 0.5f; drums_hit(&S, DR_SNARE, 1.0f);
        for (int i = 0; i < BLOCK; i++) l[i] = r[i] = xl[i] = xr[i] = 0.0f;
        drums_block(&S, l, r, xl, xr, BLOCK);
        float a = 0.0f, b = 0.0f;
        for (int i = 0; i < BLOCK; i++) { a += fabsf(l[i] + r[i]); b += fabsf(xl[i] + xr[i]); }
        ok(fabsf(b / a - 0.5f) < 0.01f, "SNARE SEND 0.5: half the snare into the echoes, the dry sound as it was");
    }

    /* THROW: STAB (as before), +SNARE, SNARE; the key and CC 20 alike */
    E.throw_armed = 0; E.drums.throw_armed = 0;
    sw_groove = 0; run(0.1f);                           /* (stopped: no stab or snare takes a throw meanwhile) */
    tap(MV_THROW); run(0.02f);
    ok(E.throw_armed && !E.drums.throw_armed, "THROW STAB: the next stab");
    ok(lit(MV_THROW) == 1, "the THROW key lit while a throw waits");
    E.throw_armed = 0; frame();
    ok(lit(MV_THROW) == 0, "taken: unlit");
    knob[K_DR_THROW] = TH_BOTH; run(0.05f); tap(MV_THROW); run(0.02f);
    ok(E.throw_armed && E.drums.throw_armed, "THROW +SNARE: the next stab and the next snare");
    E.throw_armed = 0; E.drums.throw_armed = 0;
    knob[K_DR_THROW] = TH_SNARE; run(0.05f); mf_cc(20, 127); run(0.02f);
    ok(!E.throw_armed && E.drums.throw_armed, "THROW SNARE, by CC 20: the snare alone");
    ok(lit(MV_THROW) == 1, "a snare throw waiting: lit");
    {   /* no drums playing (BANK OFF, or muted): THROW takes the stab, whatever its target */
        uint8_t bank = knob[K_DR_BANK]; E.drums.throw_armed = 0;
        knob[K_DR_BANK] = 0; run(0.05f); tap(MV_THROW); run(0.02f);
        ok(E.throw_armed && !E.drums.throw_armed, "THROW SNARE, the drums off: the stab instead");
        E.throw_armed = 0; knob[K_DR_BANK] = bank; mu_on = MU_DRUMS; run(0.05f); tap(MV_THROW); run(0.02f);
        ok(E.throw_armed && !E.drums.throw_armed, "the drums muted: the stab too");
        E.throw_armed = 0; mu_on = 0; run(0.05f); mf_cc(20, 127); run(0.02f);
        ok(!E.throw_armed && E.drums.throw_armed, "the drums back: the snare");
    }

    /* the thrown snare: that hit alone at full send, the next back to SNARE SEND (0); its echoes heard */
    quiet(); sw_groove = 1; sw_restart = 1; snares = 0;
    while (snares < 1 && blocks < 4000000u) run(0.01f);
    ok(sn_sg == 1.0f && !E.drums.throw_armed, "the next snare: thrown, at full send");
    run(0.5f);
    double th = pool();
    ok(th > 1.0, "the thrown snare: in the echoes");
    uint32_t was = snares;
    while (snares == was && blocks < 4000000u) run(0.01f);
    ok(sn_sg < 0.0f, "the snare after it: SNARE SEND again");
    frame(); ok(lit(MV_THROW) == 0, "thrown: unlit");

    /* presets: the four kept (past the knob list), and a slot without them loads them as at power-on */
    {
        static uint8_t s[PR_SLOT_LEN]; uint16_t key[K_FD_SLOT]; pr_keys(key);
        knob[K_DR_THROW] = TH_BOTH; knob[K_SN_SEND] = 14; knob[K_HAT_SEND] = 3; knob[K_PC_SEND] = 20; knob[K_FEEDBACK] = 33;
        pr_pack(s);                                     /* v5: in the main list */
        knob[K_DR_THROW] = TH_STAB; knob[K_SN_SEND] = knob[K_HAT_SEND] = knob[K_PC_SEND] = 0;
        pr_unpack(s, key);
        ok(knob[K_DR_THROW] == TH_BOTH && knob[K_SN_SEND] == 14 && knob[K_HAT_SEND] == 3 && knob[K_PC_SEND] == 20, "a preset keeps THROW and the sends");
        { uint32_t a; for (a = 0; PR5_ORDER[a] != K_ID[K_DR_THROW]; a++) {} s[PS5_KNOB + a] = 200; }   /* out of range: held to the top */
        pr_unpack(s, key); ok(knob[K_DR_THROW] == TH_COUNT - 1u, "a v5 value past the top: held there");
        knob[K_DR_THROW] = TH_BOTH; pr_pack4(s);         /* v4: at PS3_EXTRA */
        knob[K_DR_THROW] = TH_STAB; knob[K_SN_SEND] = knob[K_HAT_SEND] = knob[K_PC_SEND] = 0;
        pr_unpack(s, key);
        ok(knob[K_DR_THROW] == TH_BOTH && knob[K_SN_SEND] == 14 && knob[K_HAT_SEND] == 3 && knob[K_PC_SEND] == 20, "a v4 preset keeps THROW and the sends (502 .. 505)");
        ok(knob[K_FEEDBACK] == 33, "and the knob list as before");
        for (int i = 0; i < (int)PS3_EXTRA_N; i++) s[PS3_EXTRA + i] = 0;    /* a slot saved before them */
        pr_unpack(s, key);
        ok(knob[K_DR_THROW] == TH_STAB && !knob[K_SN_SEND] && !knob[K_HAT_SEND] && !knob[K_PC_SEND] && knob[K_FEEDBACK] == 33,
           "an older slot: THROW and the sends as at power-on, the rest as saved");
        s[PS3_EXTRA] = 200;                             /* out of range: held to the top */
        pr_unpack(s, key); ok(knob[K_DR_THROW] == TH_COUNT - 1u, "a value past the top: held there");
        mc_dest[0][0] = K_SN_SEND; pr_pack(s); mc_dest[0][0] = K_FEEDBACK; pr_unpack(s, key);
        ok(mc_dest[0][0] == K_SN_SEND, "a macro on SNARE SEND: kept");
        ok(sw_no_macro(K_DR_THROW) && !sw_no_macro(K_SN_SEND), "THROW (a list) takes no macro; the sends do");
    }

    printf("throw_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
