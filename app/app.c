/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the FM-1 firmware's unity build, on Tessera's platform (the tessera/ submodule).
 *   python3 tessera/tools/build.py --app .        (app.json: identity FM-1_382, package softwax)
 *
 * The platform's files come from Tessera (boot, the audio interrupt, USB and TRS MIDI, the update entry, flash, the
 * LCD and the 5 x 7 face); this file defines the app_* hooks they call. FIRST BUILD (a tracer): the platform and a
 * test voice, a chord stab from a sine table on the offbeats at 110 BPM, to find what the platform still needs
 * from Tessera and to boot. The real engine (dsp/) comes next, its buffers in the audio arena. */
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

/* ---- the test voice: a minor 9th stab on the offbeats, 110 BPM, from a sine table ---- */

#define SW_SR 44100u
static int16_t sw_sin[256];
static uint32_t sw_ph[5], sw_inc[5];
static int32_t sw_env;                                  /* Q15 */
static uint32_t sw_frames, sw_beat;
static volatile uint32_t sw_cpu_q8;

static void sw_voice_init(void)
{
    static const uint16_t hz100[5] = {13081, 15556, 19600, 23308, 29366};   /* C3 Eb3 G3 Bb3 D4, x100 */
    uint32_t i;
    for (i = 0; i < 256u; i++) {                       /* a sine from the parabola, no libm */
        int32_t x = (int32_t)(i & 127u) * 256 - 16384;    /* -16384..16383 over half a turn */
        int32_t y = 32767 - ((x * x) >> 13);
        sw_sin[i] = (int16_t)(i < 128u ? y : -y);
    }
    for (i = 0; i < 5u; i++)                           /* phase steps in 1/2^32 of a turn: 2^32 / 4410000 ~ 974 */
        sw_inc[i] = (uint32_t)hz100[i] * 974u;     /* (no 64-bit division in the JieLi runtime) */
}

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
    draw_text_box(0, 124, 240, &AF_M, "TRACER", T_THEME, 1);
}
static void app_boot_state(void) { sw_voice_init(); }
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
static void app_quiet(void) { sw_env = 0; }
static void app_redraw(void) {}
static void app_frame(uint32_t m)
{
    while (fm1_ms - m < 15u) {}
}

/* ---- the audio interrupt's hooks ---- */

static void app_audio_half(void) {}
static void app_audio_block(int32_t *out, uint32_t n, uint32_t t_out)
{
    uint32_t i, k;
    (void)t_out;
    for (i = 0; i < n; i++) {
        /* a stab on each offbeat eighth: 110 BPM, an eighth = 12027 frames */
        if (sw_frames++ >= 12027u) {
            sw_frames = 0;
            if (sw_beat++ & 1u) sw_env = 32767;
        }
        int32_t s = 0;
        for (k = 0; k < 5u; k++) {
            sw_ph[k] += sw_inc[k];
            s += sw_sin[sw_ph[k] >> 24];
        }
        s = (s / 5) * sw_env >> 15;
        s = s * (int32_t)sw_master >> 11;              /* the master knob, half level at the top */
        sw_env -= sw_env >> 11;                        /* ~0.1 s decay */
        out[2u * i] = out[2u * i + 1u] = s;
    }
}
#if MELODEE_USB_AUDIO
static const int32_t *app_audio_stems(void) { return 0; }
static uint32_t app_audio_usb_q12(void) { return 4096u; }
#endif
static void app_audio_post(int32_t *out, uint32_t n) { (void)out; (void)n; }
static uint32_t app_audio_done(uint32_t all)
{
    sw_cpu_q8 = all / FM1_TICKS_PER_US * 256u / (HALF_FRAMES * 1000000u / SW_SR);
    return sw_cpu_q8;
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
