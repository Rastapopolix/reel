/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: SPRING (app_host.py; make test). THROW TO SPRING: THROW, and the next snare hit alone goes into a spring tank,
 * not the echoes; COLOUR's KNOB 4, SPRING, its size (Theo 2026-12-20). Only that hit feeds it (SNARE SEND's hits and
 * THROW TO SNARE's don't); it rings about REV DECAY x 1.25 and then costs nothing; a preset keeps it (ID 142). */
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


static float pk_max;
static void watch(float sec) { int b = (int)(sec * 44100 / BLOCK); for (int i = 0; i < b; i++) { if (blocks++ % 23u == 0u) frame(); block(); if (E.spring.on && E.spring.pk > pk_max) pk_max = E.spring.pk; } }
static float snare_peak(void)                           /* a plain snare hit's loudest sample, as the drums make it */
{
    Drums D = E.drums; float l[BLOCK], r[BLOCK], m = 0.0f;
    D.thrown = 0; D.throw_armed = 0;
    for (int k = 0; k < DR_N; k++) D.v[k].on = 0;
    drums_hit(&D, DR_SNARE, 1.0f);
    for (int b = 0; b < 200; b++) { for (int i = 0; i < BLOCK; i++) l[i] = r[i] = 0.0f; drums_block(&D, l, r, 0, 0, BLOCK);
        for (int i = 0; i < BLOCK; i++) { float a = fabsf(l[i]) + fabsf(r[i]); if (a > m) m = a; } }
    return m;
}

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms); sw_master = 1024; knob[K_PATTERN] = PAT_SKANK;

    ok(knob[K_SPRING] == 14 && knob[K_CRUSH] == 0 && knob[K_HALO] == 0 && K_MAX[K_SPRING] == 20 && !sw_spare(K_SPRING), "power-on: SPRING 14 (COLOUR's others off), 0 to 20, a setting");
    ok(PG_COLOUR * 4u + 3u == K_SPRING && !strcmp(K_NAME[K_SPRING], "SPRING") && !strcmp(K_SHORT[K_SPRING], "SPRG") && HELP[K_SPRING][0], "COLOUR's KNOB 4, named, with help");
    ok(K_ID[K_SPRING] == 142u && K_MAX[K_DR_THROW] == TH_SPRING, "its preset ID: 142 (claimed); THROW TO's fourth: SPRING");
    { char v[16]; knob[K_DR_THROW] = TH_SPRING; frame(); sw_val_text(K_DR_THROW, v); ok(!strcmp(v, "SPRING"), "THROW TO shows SPRING"); }

    knob[K_SEND] = 0; knob[K_DR_BANK] = 3; knob[K_DR_DENS] = 20; knob[K_SN_SEND] = 20; knob[K_FEEDBACK] = 40;
    sw_groove = 1; sw_restart = 1; run(0.5f); quiet();

    /* THROW TO SNARE: the echoes, no spring */
    knob[K_DR_THROW] = TH_SNARE; run(0.05f);
    snares = 0; tap(0); watch(2);
    ok(snares > 0 && !E.spring.on, "THROW TO SNARE: a thrown snare into the echoes, no spring");

    /* SNARE SEND's everyday hits never reach it */
    snares = 0; pk_max = 0; watch(2);
    ok(snares > 1 && !E.spring.on && pk_max == 0.0f, "the snare's own hits (SNARE SEND 20): no spring");

    /* THROW TO SPRING: the next snare alone, into the spring and not the echoes */
    knob[K_SN_SEND] = 0; knob[K_DR_THROW] = TH_SPRING; knob[K_SPRING] = 20; run(0.05f); quiet();
    ok(fabsf(E.spring.amt - 1.0f) < 1e-6f, "SPRING 20: all of it");
    sn_sg = 0.0f; snares = 0; pk_max = 0; tap(0); run(0.02f);
    ok(E.drums.spring_armed && !E.drums.throw_armed && !E.throw_armed && lit(0) == 1, "THROW: the next snare armed for the spring (the key lit), no echo throw");
    while (!snares) run(0.01f);
    uint32_t t_hit = blocks;
    ok(sn_sg < 0.0f && !E.drums.spring_armed && E.drums.v[DR_SNARE].spr, "the next snare: into the spring, not thrown into the echoes");
    watch(0.3f);
    float sp = snare_peak();
    printf("a snare hit peaks at %.3f, its spring at %.3f\n", sp, pk_max);
    ok(E.spring.on && pk_max > 0.4f * sp && pk_max < 1.5f * sp, "it rings in the spring, about as loud as the hit");
    ok(pool() < 0.5, "and the echoes stay empty");
    {   uint32_t n0 = snares; watch(1.5f);
        ok(snares > n0 && !E.drums.v[DR_SNARE].spr, "one press, one hit: the next snare plays dry"); }

    /* it rings about REV DECAY x 1.25, then stops costing anything */
    {   uint32_t t0 = t_hit, t1 = 0;
        float dec = E.spring.decay;
        while (E.spring.on && blocks - t0 < 12u * 44100u / BLOCK) { run((float)BLOCK / 44100.0f); }
        t1 = blocks - t0;
        printf("SPRING's decay %.2f s: rang %.2f s after the hit\n", dec, (double)t1 * BLOCK / 44100.0);
        ok(!E.spring.on, "rung out: idle");
        ok(t1 * (float)BLOCK / 44100.0f > 0.3f * dec && t1 * (float)BLOCK / 44100.0f < 1.6f * dec, "it rings for about its decay");
    }
    {   int ok_dec = 1; uint8_t d0 = knob[K_REV_DECAY];
        knob[K_REV_DECAY] = 0; run(0.05f); ok_dec &= fabsf(E.spring.decay - 1.0f) < 0.01f;
        knob[K_REV_DECAY] = 40; run(0.05f); ok_dec &= fabsf(E.spring.decay - 8.0f) < 0.01f;
        knob[K_REV_DECAY] = 20; run(0.05f); ok_dec &= fabsf(E.spring.decay - 2.5f) < 0.03f;
        knob[K_REV_DECAY] = d0; run(0.05f);
        ok(ok_dec, "its decay: REV DECAY x 1.25, 1 to 8 s");
    }

    /* a preset keeps it */
    {   uint8_t s[PR_SLOT_LEN];
        knob[K_SPRING] = 13; knob_f[K_SPRING] = 3; pr_pack(s);
        knob[K_SPRING] = 0; knob_f[K_SPRING] = 0; pr_unpack(s, 0);
        ok(knob[K_SPRING] == 13 && knob_f[K_SPRING] == 3, "a preset keeps SPRING and its FINE");
    }
    printf("spring_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
