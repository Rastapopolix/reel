/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the FM-1 firmware's unity build, on Tessera's platform (the tessera/ submodule).
 *   python3 tessera/tools/build.py --app .        (app.json: identity FM-1_382, package softwax)
 *
 * The platform's files come from Tessera (boot, the audio interrupt, USB and TRS MIDI, the update entry, flash, the
 * LCD and the 5 x 7 face); this file defines the app_* hooks they call.
 * The engine is dsp/ as on the PC (the same code, Tessera's fastmath.h for libm), its hot functions in RAM
 * (.audio_text), the delay's pool in the audio arena. Until the record screen and its knob pages: the keys play,
 * the knobs have one fixed page, and the screen lists them with the audio's load (see sw_draw). */
#include "build_options.h"
/* the platform's switches (Tessera sets its own in melodee.c). The update entry stays on in every build: an FM-1
 * running Soft Wax must always take an update over USB */
#ifndef MELODEE_CACHE_RAM
#define MELODEE_CACHE_RAM 0
#endif
#ifndef MELODEE_CORE1_TEST
#define MELODEE_CORE1_TEST 0                /* (fault injection: never released) */
#endif
#define MELODEE_FLASH 1                     /* the flash driver: the update entry needs it */
#define MELODEE_OTA 1                       /* the M-UPGRADE update entry */
#define MELODEE_OTA_DRYRUN 0
#define MELODEE_USB_AUDIO 0                 /* not yet: USB audio in and out */
#define MELODEE_USB_HOST 0                  /* not needed: Soft Wax is not the hub */
#define MELODEE_CDC 0
#define MELODEE_UART 1                      /* TRS MIDI IN */
#ifndef MELODEE_ID
#define MELODEE_ID "FM-1_382"               /* "DUB" on a phone's keys */
#endif
#ifndef MELODEE_VERSION
#define MELODEE_VERSION "v0.1-dev"
#endif
#define TESS_BIG_SCREEN 0
#include <stdint.h>
#include "fm1_time.h"
#include "fm1_sys.h"
#include "fm1_power.h"
#include "fm1_clock.h"
#include "fm1_irq.h"
#include "fm1_guard.h"
#include "fm1_cache.h"
#include "fm1_multicore.h"
#include "fm1_input.h"
#include "fm1_timer.h"
#include "fm1_audio.h"
#include "fm1_adc.h"
#include "fm1_lcd_hw.h"
#include "melodee_tables.h"

#include "libc.c"
#include "lcd.c"
#include "gfx.c"
#include "core.h"            /* (Tessera's header: HALF_FRAMES, the audio profiler; types only, for now) */
#include "usb.c"
#include "midi_uart.c"

/* the platform's SysEx hooks (Tessera: tessera_midi.c): Soft Wax takes no SysEx yet; the update and UBOOT stay the
 * platform's */
static void app_sysex_byte(uint8_t b) { (void)b; }
static int app_sysex_short(const uint8_t *m, uint32_t n) { (void)m; (void)n; return 0; }

static void hexs(char *b, uint32_t v)                  /* v as 8 hex digits (the platform's crash screen) */
{
    uint32_t i;
    for (i = 0; i < 8u; i++)
        b[i] = "0123456789ABCDEF"[(v >> (28u - 4u * i)) & 15u];
    b[8] = 0;
}

static void scr_wake_now(void) {}                       /* the crash screen wakes a dimmed screen: no dimming yet */

/* the crash screen's line: where it happened (Tessera names its page) */
static void crash_where(char *b, uint32_t audio, uint32_t stage, uint32_t page, uint32_t ms)
{
    (void)stage; (void)page; (void)ms;
    str_cpy(b, audio ? "IN AUDIO" : "MAIN LOOP", 10);
}

/* ---- the engine: dsp/ as on the PC ---- */

#define SW_DEVICE 1
#define SW_VOICES 10                    /* a 6-note chord and the last one's release (the PC has 16) */
#define SW_HOT __attribute__((noinline, section(".audio_text"), aligned(16)))
#include "../dsp/chord.c"
#include "../dsp/delay.c"
#include "../dsp/space.c"
#include "../dsp/engine.c"
#define REC_POOL __attribute__((section(".pool")))
#define REC_AUDIO SW_INLINE                             /* rec_cut, rec_stab: inside the audio's RAM code */
#include "record.c"

extern uint8_t _resource_start[], _resource_end[];     /* the audio working arena (app.ld): the delay's pool */
static Engine E;
static Record REC;                                      /* the main screen (record.c) */
static volatile uint32_t sw_cpu_q8, sw_cpu_peak_q8;     /* the audio's load: 256 = all of a block's time */

/* ---- what the panel does (until the knob pages): one fixed page ---- */

#define BPM 110u
#define STEP_S (60.0f / (float)BPM / 4.0f)             /* a 16th, seconds */
#define FRAMES_16TH_Q8 ((uint32_t)(44100u * 60u * 256u / (BPM * 4u)))   /* 6013.6 frames, Q8 */

enum { K_FEEDBACK, K_SEND, K_ECHO_TONE, K_CUTOFF, K_ROUTE, K_CHORD, K_ENGINE, K_COUNT };
static const char *const K_NAME[K_COUNT] = {"FEEDBACK", "SEND", "ECHO TONE", "CUTOFF", "ROUTE", "CHORD", "ENGINE"};
static const uint8_t K_MAX[K_COUNT] = {55, 50, 42, 48, DM_MODES - 1, CH_TYPES - 1, ENG_TYPES - 1};
/* the matrix encoders as Tessera's panel maps them by default: KNOB 1-4 = 2..5, SELECT 0, ALGORITHM 1, PRESETS 6 */
static const uint8_t K_ENC[K_COUNT] = {2, 3, 4, 5, 0, 1, 6};
static uint8_t knob[K_COUNT] = {30, 25, 22, 17, DM_MULTI, CH_M7, ENG_VA};
static const char *const ROUTE_NAME[DM_MODES] = {"MULTI", "DUAL", "CASCADE", "CROSS"};
static const char *const CHORD_NAME[CH_TYPES] = {"M7", "M9", "M11", "SUS2", "SUS4", "QUARTAL", "MAJ7", "ADD9"};
static const char *const ENGINE_NAME[ENG_TYPES] = {"VA", "FM", "ORGAN"};
static const char *const CHORD_LABEL[CH_TYPES] = {"m7", "m9", "m11", "sus2", "7sus4", "4ths", "maj7", "add9"};
static const char *const NOTE_NAME[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

/* the four lines for each route, in 16ths, as the PC's demo scenes set them: time, level, pan */
static const float ROUTE_LINES[DM_MODES][4][3] = {
    [DM_MULTI]   = {{3, 0.6f, -0.7f}, {4, 0.5f, 0.7f}, {8, 0.3f, 0.0f}, {6, 0.0f, 0.0f}},
    [DM_DUAL]    = {{3, 0.5f, -1.0f}, {3, 0.5f, 1.0f}, {8, 0.35f, -0.5f}, {8, 0.35f, 0.5f}},
    [DM_CASCADE] = {{2, 0.45f, -0.6f}, {3, 0.45f, 0.6f}, {4, 0.45f, -0.3f}, {8, 0.5f, 0.3f}},
    [DM_CROSS]   = {{3, 0.4f, -0.7f}, {4, 0.4f, 0.7f}, {5, 0.4f, -0.3f}, {7, 0.4f, 0.3f}},
};

/* events from the main loop to the audio interrupt (one writer, one reader) */
enum { EV_STAB, EV_RELEASE, EV_THROW, EV_PURGE };
static volatile uint16_t ev_q[16];
static volatile uint32_t ev_w, ev_r;
static void ev_put(uint32_t type, uint32_t arg)
{
    if (ev_w - ev_r < 16u) { ev_q[ev_w & 15u] = (uint16_t)(type << 8 | arg); ev_w++; }
}

static volatile uint32_t sw_groove, sw_root = 48u;     /* PLAY: offbeat stabs at 110 BPM on the last root played */
static uint32_t sw_hold, sw_rev;

/* the knobs' values into the engine's parameters (main loop; each a single word, so the interrupt sees old or new) */
static void sw_apply(void)
{
    ChordParams *c = &E.chord.p;
    DelayParams *d = &E.delay.p;
    uint32_t i, r = knob[K_ROUTE];
    float fb = 0.02f * (float)knob[K_FEEDBACK];
    for (i = 0; i < 4u; i++) {
        d->l[i].time = ROUTE_LINES[r][i][0] * STEP_S;
        d->l[i].level = ROUTE_LINES[r][i][1];
        d->l[i].pan = ROUTE_LINES[r][i][2];
        d->l[i].fb = r == DM_CASCADE ? fb * (0.5f + 0.15f * (float)i) : fb;
        d->l[i].hold = (int)sw_hold;
        d->l[i].rev = (int)sw_rev;
    }
    d->mode = (int)r;
    E.m.send = 0.02f * (float)knob[K_SEND];
    d->cutoff = 200.0f * fm_exp2f(0.125f * (float)knob[K_ECHO_TONE]);
    c->cutoff = 100.0f * fm_exp2f(0.125f * (float)knob[K_CUTOFF]);
    c->type = knob[K_CHORD];
    if (c->engine != (int)knob[K_ENGINE]) {
        c->engine = knob[K_ENGINE];
        c->drive = c->engine == ENG_VA ? 0.6f : c->engine == ENG_FM ? 0.4f : 0.0f;
    }
}

/* the sound at power-on: the PC's "dark basic" scene (09), without its hiss and crackle; FM is its stab (ratio 2,
 * a quick index), not the bell */
static void sw_preset(void)
{
    ChordParams *c = &E.chord.p;
    c->type = CH_M7; c->spread = SP_CLOSE; c->engine = ENG_VA; c->wave = W_SAW; c->detune = 9.0f; c->sub = 0.25f;
    c->drive = 0.6f; c->grit = 0.35f; c->level = 0.85f;
    c->a = 0.001f; c->d = 0.22f; c->s = 0.0f; c->r = 0.1f;
    c->poles = 4; c->cutoff = 420.0f; c->reso = 0.3f; c->fenv = 1.6f; c->keytrack = 0.2f;
    c->fa = 0.001f; c->fd = 0.09f; c->fs = 0.0f; c->fr = 0.08f;
    c->lfo_rate = 0.05f; c->lfo_depth = 0.3f; c->lfo_dest = LD_CUTOFF; c->width = 0.4f;
    c->ratio = 2.0f; c->index = 4.0f; c->idecay = 0.12f; c->isus = 0.15f; c->fmfb = 0.15f;
    E.chorus.p.mix = 0.35f; E.chorus.p.rate = 0.25f;
    E.delay.p.character = DC_TAPE; E.delay.p.tape = 0.6f;
    E.delay.p.hp = 220.0f; E.delay.p.reso = 0.4f; E.delay.p.drive = 0.5f;
    E.reverb.p.type = RV_HALL; E.reverb.p.size = 0.7f; E.reverb.p.decay = 3.5f; E.reverb.p.damp = 2500.0f;
    E.m.rv_dry = 0.2f; E.m.rv_wet = 0.4f;
    E.tape.p.drive = 0.5f; E.tape.p.wow = 0.4f; E.tape.p.flutter = 0.3f; E.tape.p.hiss = 0.0f; E.tape.p.crackle = 0.0f;
    sw_apply();
}

static void sw_engine_init(void)
{
    uint32_t bytes = (uint32_t)((uintptr_t)_resource_end - (uintptr_t)_resource_start);
    uint32_t n = bytes / 2u > POOL_SAMPLES ? POOL_SAMPLES : bytes / 2u;
    engine_init(&E, (int16_t *)_resource_start, (int)n);
    sw_preset();
}

/* ---- the keys: F to G, 27 of them; white = a chord's root, black (the first four) = the dub moves ---- */

static int sw_key_black(uint32_t k) { return (int)((0x54Au >> ((k + 5u) % 12u)) & 1u); }   /* key 0 is an F */
static uint32_t sw_key_place(uint32_t k)
{
    uint32_t i, n = 0;
    for (i = 0; i < k; i++) n += (uint32_t)(sw_key_black(i) == sw_key_black(k));
    return n;
}
enum { MV_THROW, MV_HOLD, MV_REVERSE, MV_PURGE, MV_COUNT };
static uint32_t sw_key_down;                            /* the white key that sounds now, + 1 */
#define SW_BTN_PLAY 12u                                  /* PLAY's matrix id (Tessera's panel default) */

/* ---- the platform's hooks: boot ---- */

static void app_boot_settings(void)                    /* Soft Wax's ink, off-white on near black */
{
    ux.bg = RGB(8, 8, 8);
    ux.theme = ux.text = ux.ink = RGB(0xE8, 0xE0, 0xCC);
}
static void app_boot_clock(uint32_t mhz) { (void)mhz; }
static void app_boot_splash(void)
{
    lcd_fill(0, 0, 240, 240, T_BG);
    draw_text_box(0, 96, 240, &AF_M, "SOFT WAX", T_THEME, 1);
    draw_text_box(0, 124, 240, &AF_S, MELODEE_VERSION, T_THEME, 1);
}
static void app_boot_state(void) { sw_engine_init(); rec_init(); }
static void app_boot_cores(void) {}
static void app_boot_start(void) {}
static void app_boot_shown(void) {}

/* ---- the main loop ---- */

static void app_loop_start(uint32_t ms) { (void)ms; }
#if MELODEE_USB_HOST
static void app_usb_host(void) {}
#endif
static void app_usb_retried(uint32_t ms) { (void)ms; }
#if MELODEE_USB_AUDIO
static void app_usb_audio_switched(void) {}
#endif
static void app_battery(int32_t b) { (void)b; }
static void app_power(uint8_t a, uint8_t c, uint8_t e) { (void)a; (void)c; (void)e; }
static uint32_t sw_master = 1024u;
static void app_master(uint32_t k10) { sw_master = k10; }
static uint32_t app_uboot_buttons(void) { return 3u; }          /* OCT- and OCT+ (their raw bits) */
static void app_uboot_countdown(uint32_t left) { (void)left; }
static void app_uboot_screen(const char *what, uint32_t wake)
{
    (void)wake;
    lcd_fill(0, 0, 240, 240, T_BG);
    draw_text_box(0, 110, 240, &AF_M, what, T_THEME, 1);
}
static void app_service(uint32_t ms) { (void)ms; }
static void app_service_after(uint32_t ms) { (void)ms; }
static void app_quiet(void) { sw_groove = 0; ev_put(EV_RELEASE, 0); }

/* ---- the screen: the record (record.c). Its corners: the audio's load, the engine and route, a knob's value as it
 * turns (else SOFT WAX), PLAY ---- */

static uint32_t sw_dirty = 0xFFFFFFFFu;                 /* (bit i: knob i turned; K_COUNT: the moves) */
static volatile uint32_t sw_cores = 1;                  /* the cores the last audio block used */
static uint32_t sw_turned, sw_turned_ms;                /* the knob last turned + 1, and when */
static uint32_t sw_frame_ms, sw_frames, sw_draw_ms;
static void sw_knob_text(uint32_t i, char *v)           /* "FEEDBACK 60%" */
{
    uint32_t n;
    str_cpy(v, K_NAME[i], 16);
    n = str_len(v);
    v[n++] = ' ';
    v += n;
    if (i == K_ROUTE) str_cpy(v, ROUTE_NAME[knob[i]], 12);
    else if (i == K_CHORD) str_cpy(v, CHORD_NAME[knob[i]], 12);
    else if (i == K_ENGINE) str_cpy(v, ENGINE_NAME[knob[i]], 12);
    else if (i == K_ECHO_TONE) fmt_int(v, (int32_t)E.delay.p.cutoff);
    else if (i == K_CUTOFF) fmt_int(v, (int32_t)E.chord.p.cutoff);
    else { fmt_int(v, (int32_t)knob[i] * 2); str_cpy(v + str_len(v), "%", 2); }
}
static void sw_draw(void)
{
    uint32_t now = fm1_ms, t, y, cpu = sw_cpu_peak_q8 * 100u >> 8;
    if (now - sw_frame_ms < 33u) return;                /* about 30 frames a second */
    rec_wear(&REC, now - sw_frame_ms > 200u ? 200u : now - sw_frame_ms);
    sw_frame_ms = now;
    str_cpy(REC.label, NOTE_NAME[sw_root % 12u], 4);
    str_cpy(REC.label + str_len(REC.label), CHORD_LABEL[knob[K_CHORD]], 6);
    str_cpy(REC.tempo, "110", 4);
    REC.hold = (uint8_t)sw_hold; REC.rev = (uint8_t)sw_rev; REC.purge = (uint8_t)(E.delay.purge != 0);
    fmt_int(REC.corner[0], (int32_t)cpu);
    str_cpy(REC.corner[0] + str_len(REC.corner[0]), sw_cores == 2u ? "% 2 CORES" : "% 1 CORE", 12);
    str_cpy(REC.corner2, "DRAW ", 8);                   /* what a frame of the record takes (ms) */
    fmt_int(REC.corner2 + 5, (int32_t)sw_draw_ms);
    str_cpy(REC.corner[1], ENGINE_NAME[knob[K_ENGINE]], 8);
    str_cpy(REC.corner[1] + str_len(REC.corner[1]), " ", 2);
    str_cpy(REC.corner[1] + str_len(REC.corner[1]), ROUTE_NAME[knob[K_ROUTE]], 10);
    if (sw_turned && now - sw_turned_ms < 1500u) sw_knob_text(sw_turned - 1u, REC.corner[2]);
    else str_cpy(REC.corner[2], "SOFT WAX", 10);
    str_cpy(REC.corner[3], REC.purge ? "PURGE" : sw_groove ? "PLAY" : "", 8);
    t = fm1_ms;
    for (y = 0; y < 240u; y += 120u) {                  /* two strips: the canvas holds 240 x 124 */
        cv_begin(240, 120, T_BG);
        rec_strip(&REC, cv_px, (int)y, 120, swap16(T_THEME), swap16(T_BG), sw_frames);
        cv_blit(0, y);
    }
    sw_frames++;
    sw_draw_ms = fm1_ms - t;
    sw_dirty = 0;
}

static void app_redraw(void) { sw_dirty = 0xFFFFFFFFu; gfx_forget(); }
static void app_frame(uint32_t m)
{
    static uint32_t load_ms;
    uint32_t i, rel = 0, press = fm1_input_edges(&rel), notes = fm1_in.notes, down = fm1_input_note_edges();
    (void)rel;
    for (i = 0; i < K_COUNT; i++) {                     /* the knobs: one step a detent */
        int32_t st = fm1_enc_take(K_ENC[i]), v = (int32_t)knob[i] + st;
        if (!st) continue;
        v = v < 0 ? 0 : v > (int32_t)K_MAX[i] ? (int32_t)K_MAX[i] : v;
        if ((uint8_t)v != knob[i]) knob[i] = (uint8_t)v;
        sw_turned = i + 1u; sw_turned_ms = fm1_ms; sw_dirty |= 1u << i;
    }
    if ((press >> SW_BTN_PLAY) & 1u) {                  /* PLAY: the offbeat groove on and off */
        sw_groove = !sw_groove;
        if (!sw_groove) ev_put(EV_RELEASE, 0);
        sw_dirty |= 1u << K_COUNT;
    }
    for (i = 0; i < 27u; i++) {
        uint32_t bit = 1u << i;
        if (sw_key_black(i)) {
            uint32_t mv = sw_key_place(i);
            if (!(down & bit) || mv >= MV_COUNT) continue;
            if (mv == MV_THROW) ev_put(EV_THROW, 0);
            else if (mv == MV_PURGE) ev_put(EV_PURGE, 0);
            else if (mv == MV_HOLD) sw_hold = !sw_hold;
            else sw_rev = !sw_rev;
            sw_dirty |= 1u << K_COUNT;
        } else if (down & bit) {                        /* a root: F1 .. G3 (key 0 = MIDI 41) */
            sw_root = 41u + i;
            sw_key_down = i + 1u;
            if (!sw_groove) ev_put(EV_STAB, sw_root);
        } else if (sw_key_down == i + 1u && !(notes & bit)) {
            sw_key_down = 0;
            if (!sw_groove) ev_put(EV_RELEASE, 0);
        }
    }
    for (i = 0; i < MV_COUNT; i++) {                    /* HOLD and REVERSE light their keys while on */
        uint32_t k, p = 0;
        for (k = 0; k < 27u; k++)
            if (sw_key_black(k) && p++ == i)
                fm1_led_key(14u + k, (i == MV_HOLD && sw_hold) || (i == MV_REVERSE && sw_rev));
    }
    sw_apply();
    if (fm1_ms - load_ms >= 500u) { load_ms = fm1_ms; sw_cpu_peak_q8 = sw_cpu_q8; }
    sw_draw();
    while (fm1_ms - m < 15u) {}
}

/* ---- the audio interrupt's hooks ---- */

static void app_audio_half(void) {}
static uint32_t sw_q8, sw_step;                         /* the bar's clock: frames into the 16th (Q8), the 16th */
SW_INLINE uint32_t sw_pos16(void)                       /* where in the bar: 65536 a bar */
{
    return (uint32_t)((float)(sw_step * FRAMES_16TH_Q8 + sw_q8) * (65536.0f / (16.0f * (float)FRAMES_16TH_Q8))) & 0xFFFFu;
}
static float sw_L[BLOCK], sw_R[BLOCK];
/* The chord's voices are most of the audio's time, so the FM-1's second core (CPU1) renders the odd ones
 * while this core renders the even ones. CPU1 runs only RAM code: this kernel and chord_voices are in
 * .audio_text, with every helper inlined (tools/audio_calls.py checks it). If CPU1 is offline, busy,
 * faulted or stalled, this core renders every voice: one core, as before. */
static float sw_cl[BLOCK], sw_cr[BLOCK], sw_L1[BLOCK], sw_R1[BLOCK];
static SW_HOT void sw_core1(void *ctx)
{
    (void)ctx;
    for (int i = 0; i < BLOCK; i++) { sw_L1[i] = 0.0f; sw_R1[i] = 0.0f; }
    chord_voices(&E.chord, sw_L1, sw_R1, BLOCK, 1, 2);
}
static SW_HOT void sw_render(void)
{
    int i, on1;
    for (i = 0; i < BLOCK; i++) { sw_cl[i] = 0.0f; sw_cr[i] = 0.0f; }
    chord_prep(&E.chord, BLOCK);                        /* control rate: before CPU1 reads it */
    on1 = audio_worker_submit(sw_core1, 0);
    chord_voices(&E.chord, sw_cl, sw_cr, BLOCK, 0, on1 ? 2 : 1);
    if (on1 && audio_worker_join()) {
        for (i = 0; i < BLOCK; i++) { sw_cl[i] += sw_L1[i]; sw_cr[i] += sw_R1[i]; }
        sw_cores = 2;
    } else
        sw_cores = 1;                                   /* (a stalled CPU1's half block is dropped, once) */
    chord_grit(&E.chord, sw_cl, sw_cr, BLOCK);
    engine_post(&E, sw_cl, sw_cr, sw_L, sw_R);
}
static SW_HOT void app_audio_block(int32_t *out, uint32_t n, uint32_t t_out)
{
    uint32_t i, j;
    (void)t_out;
    while (ev_r != ev_w) {                              /* the main loop's events */
        uint32_t e = ev_q[ev_r & 15u];
        ev_r++;
        switch (e >> 8) {
        case EV_STAB: engine_stab(&E, (int)(e & 0xFFu), 0.85f); rec_stab(&REC, sw_pos16()); break;
        case EV_RELEASE: engine_release(&E); break;
        case EV_THROW: engine_throw(&E); break;
        default: delay_purge(&E.delay); break;
        }
    }
    float vol = (float)sw_master * (32767.0f / 1024.0f);
    for (j = 0; j + BLOCK <= n; j += BLOCK) {
        sw_q8 += BLOCK * 256u;                          /* the bar turns always (the record); PLAY: stabs on the */
        if (sw_q8 >= FRAMES_16TH_Q8) {                  /* offbeat eighths (16ths 2, 6, 10, 14), a 16th long */
            sw_q8 -= FRAMES_16TH_Q8;
            sw_step = (sw_step + 1u) & 15u;
            if (sw_groove && (sw_step & 3u) == 2u) {
                engine_stab(&E, (int)sw_root, sw_step == 10u ? 0.9f : 0.75f);
                rec_stab(&REC, sw_pos16());
            } else if (sw_groove && (sw_step & 3u) == 3u)
                engine_release(&E);
        }
        sw_render();
        rec_cut(&REC, sw_pos16(), E.delay.vis, E.delay.vis_n, E.m.wet);   /* the echoes cut into the grooves */
        E.delay.vis[0] = E.delay.vis[1] = E.delay.vis[2] = E.delay.vis[3] = 0.0f;
        E.delay.vis_n = 0;
        for (i = 0; i < BLOCK; i++) {                   /* Q15 (the platform's -6 dBFS ceiling), the master knob */
            out[2u * (j + i)] = (int32_t)(fm_clampf(sw_L[i], -1.0f, 1.0f) * vol);
            out[2u * (j + i) + 1u] = (int32_t)(fm_clampf(sw_R[i], -1.0f, 1.0f) * vol);
        }
    }
}
#if MELODEE_USB_AUDIO
static const int32_t *app_audio_stems(void) { return 0; }
static uint32_t app_audio_usb_q12(void) { return 4096u; }
#endif
static void app_audio_post(int32_t *out, uint32_t n) { (void)out; (void)n; }
static uint32_t app_audio_done(uint32_t all)
{
    uint32_t q8 = all / FM1_TICKS_PER_US * 256u / (HALF_FRAMES * 1000000u / 44100u);
    sw_cpu_q8 = q8 > sw_cpu_q8 ? q8 : sw_cpu_q8 - ((sw_cpu_q8 - q8) >> 6);   /* the peak, falling slowly */
    return q8;
}

#include "audio.c"
#include "fm1_flash.h"
#include "storage_hw.c"
#include "ota.c"
#include "ota_hw.c"

/* flash, as Tessera's persist_boot checks it: writes only on the expected 1 MiB parts (0x85 Puya, 0xB3 UCUN
 * UC25HQ80), else RAM-only, and no update can write either; then what an interrupted update left */
static void app_boot_storage(void)
{
    uint32_t f = irq_save();
    uint32_t jid = FL_FAR(fl_jedec_ram)();
    flash_ok = jid == 0x856014u || jid == 0xB36014u;
    irq_restore(f);
    if (flash_ok)
        ota_boot_cleanup();
}
static int app_flash_ok(void) { return flash_ok; }

#include "main.c"
