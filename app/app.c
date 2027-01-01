/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the FM-1 firmware's unity build, on Tessera's platform (the tessera/ submodule). Started from Soft Wax
 * (github.com/Rastapopolix/soft-wax, 2026-12-20): the app shell, the presets, MIDI and the screen's frame are its.
 *   python3 tessera/tools/build.py --app .        (app.json: identity FM-1_733, package reel)
 *
 * The platform's files come from Tessera (boot, the audio interrupt, USB and TRS MIDI, the update entry, flash, the
 * LCD and the 5 x 7 face); this file defines the app_* hooks they call.
 * The engine is dsp/ as on the PC (the same code, Tessera's fastmath.h for libm), its hot functions in RAM
 * (.audio_text), the echoes' pool in the audio arena. One set of voices (dsp/reels.c) plays the six reels, the keys and
 * the pulse, so what you hear as you play is what the tape gets. */
#include "build_options.h"
/* the platform's switches (Tessera sets its own in melodee.c). The update entry stays on in every build: an FM-1
 * running Reel must always take an update over USB */
#ifndef MELODEE_CACHE_RAM
#define MELODEE_CACHE_RAM 0
#endif
#ifndef MELODEE_CORE1_TEST
#define MELODEE_CORE1_TEST 0                /* (fault injection: never released) */
#endif
#define MELODEE_FLASH 1                     /* the flash driver: the update entry needs it */
#define MELODEE_OTA 1                       /* the M-UPGRADE update entry */
#define MELODEE_OTA_DRYRUN 0
#define MELODEE_USB_AUDIO 1                 /* the computer into the echoes (USB IN page), and Reel out to it */
#define UH_NAME8_TEST 1                     /* (usb_host.c uh_name8: the devices' names in 8 letters, as Tessera MIDI shows them) */
#define UH_CDC 1                            /* (the host: a monome crow, USB serial: crow.c) */
#define UH_MULTI 1                          /* (the host: up to four devices on a hub at once, each part to its own: PARTS, LANES) */
#define MELODEE_USB_HOST 1                  /* SAVE + SEQ: the USB-C port as the host of a USB MIDI device (Reel the clock
                                             * and notes master); never saved: every start talks to a computer first */
#define MELODEE_CDC 0
#define MELODEE_UART 1                      /* TRS MIDI IN */
#ifndef MELODEE_ID
#define MELODEE_ID "FM-1_733"               /* "REE" on a phone's keys (Soft Wax's 382 until 2026-12-26) */
#endif
#ifndef MELODEE_VERSION
#define MELODEE_VERSION "v0.1-dev"
#endif
#if defined(__has_include) && __has_include("build_number.h")
#include "build_number.h"                   /* tools/build_number.sh: "BUILD 51", on a branch "50+938B3C8" */
#endif
#ifndef SW_BUILD
#define SW_BUILD "DEV BUILD"
#endif
/* USB: its own names (usb.c), "FM-1" kept so that every FM-1 installer finds it; its own bcdDevice so that computers
 * that knew Tessera on this FM-1 read them again */
#define APP_USB_BCD 0x0501                       /* (Reel's own: Soft Wax is 0x0409) */
#define APP_USB_STR2 {20, 3, 'R', 0, 'e', 0, 'e', 0, 'l', 0, ' ', 0, 'F', 0, 'M', 0, '-', 0, '1', 0}
#define APP_USB_STR3 {16, 3, 'R', 0, 'e', 0, 'e', 0, 'l', 0, ' ', 0, 'I', 0, 'n', 0}
#define APP_USB_STR4 {18, 3, 'R', 0, 'e', 0, 'e', 0, 'l', 0, ' ', 0, 'O', 0, 'u', 0, 't', 0}
#define TESS_BIG_SCREEN 0
#include <stdint.h>
/* the presets' two flash sectors (presets.c), and with it what the flash driver may write. Before the HAL: its files are
 * compiled with this (fm1_clock.h brings fm1_flash.h in). Never anything in the app area [0x4000, 0x93000): the
 * FM-1's bootloader checks app.bin's CRC-16 over all of it, padding included, and a write there (the old backup
 * copy at 0x8F000) made it refuse the app at the next power-on ("app incomplete") */
#define PR_LOW 0xF8000u                                 /* slots 1 .. 4 */
#define PR_MAIN 0xF9000u                                /* the device's settings, slots 5 .. 7, the log */
#define FL_RANGE_OK(off, n) (FL_STORE_OK(off, n) || FL_IN(off, n, FL_OTA_LO, FL_OTA_HI) || \
                             FL_IN(off, n, PR_LOW, PR_MAIN + 0x1000u))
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
/* the screen's SPI: lcd.c's lsb / (LCD_BAUD + 1), the platform's 4 = 12 MHz. Soft Wax sends at 30 MHz (1): tried on
 * Theo's FM-1 2026-12-18, clean, and the frames go out in well under half the time */
#ifndef LCD_BAUD
#define LCD_BAUD 1u
#endif
#include "lcd.c"
#include "gfx.c"
#include "core.h"            /* (Tessera's header: HALF_FRAMES, the audio profiler; types only, for now) */
#define MIDI_TIME_NOW() fm1_ticks()                    /* MIDI in timed in TIMER4 ticks (as Tessera): the audio */
#define MIDI_TICKS_PER_MS (1000u * FM1_TICKS_PER_US)    /* plays each event at its block, the clock's pulses measured */
#include "usb.c"
#include "midi_uart.c"

/* the platform's SysEx hooks (Tessera: tessera_midi.c): the update and UBOOT stay the platform's. Reel's own,
 * F0 7D 'R' 'L' ..: the presets' backup (presets.c pr_sysex); and the family's, 'T' 'P': the travelling phrase (phrase.c). A message collected here (the USB interrupt), handled in
 * the main loop; one at a time (the install page waits for each answer) */
static uint8_t sw_sx[80], sw_sx_at, sw_sx_on;
static volatile uint8_t sw_sx_n;                        /* a whole message waits: its length (0: none) */
static void app_sysex_byte(uint8_t b)
{
    if (b >= 0xF8u) return;                             /* (realtime, anywhere) */
    if (b == 0xF0u) { sw_sx_on = !sw_sx_n; sw_sx_at = 0; return; }
    if (!sw_sx_on) return;
    if (b == 0xF7u) {
        sw_sx_on = 0;
        if (sw_sx_at >= 3u && sw_sx[0] == 0x7Du && ((sw_sx[1] == 'R' && sw_sx[2] == 'L') || (sw_sx[1] == 'T' && sw_sx[2] == 'P'))) { RING_PUBLISH(); sw_sx_n = sw_sx_at; }
    } else if (b & 0x80u || sw_sx_at >= sizeof sw_sx) sw_sx_on = 0;
    else sw_sx[sw_sx_at++] = b;
}
static int app_sysex_short(const uint8_t *m, uint32_t n) { (void)m; (void)n; return 0; }

static void hexs(char *b, uint32_t v)                  /* v as 8 hex digits (the platform's crash screen) */
{
    uint32_t i;
    for (i = 0; i < 8u; i++)
        b[i] = "0123456789ABCDEF"[(v >> (28u - 4u * i)) & 15u];
    b[8] = 0;
}

static void scr_wake_now(void);                         /* device.c: the crash screen wakes a dark one */

/* the crash screen's line: where it happened (Tessera names its page) */
static void crash_where(char *b, uint32_t audio, uint32_t stage, uint32_t page, uint32_t ms)
{
    (void)stage; (void)page; (void)ms;
    str_cpy(b, audio ? "IN AUDIO" : "MAIN LOOP", 10);
}

/* ---- the engine and the instrument: reel_ui.c (dsp/, the tape, the knobs and pages, the keys, the screen, the presets,
 * MIDI and the audio block), which Andamento runs too. What it takes from here: the hot code and the pools in their
 * sections, and the platform's files above (the list is at its top) ---- */

#define SW_DEVICE 1
#define SW_HOT __attribute__((noinline, section(".audio_text"), aligned(16)))
#define SW_POOL __attribute__((section(".pool")))   /* (dsp.h: buffers set before they are read, out of the full .bss) */
#define DSP_POOL __attribute__((section(".pool")))   /* a big table out of .bss: zeroed at start-up as .bss is */
#define REC_POOL __attribute__((section(".pool")))
/* ---- the screen off after a while, the battery: the family's device.c, the same file in every panel firmware. Its lights, knobs and clock are not used here ---- */
static uint8_t sw_dark; static void sw_power(int l); static uint32_t sw_awake(void);
#define DEV_DARK (sw_awake() ? 0u : sw_dark)            /* (never while it records: the touch that ends a take must count; nor while the simulator has the panel) */
#define DEV_LIGHTS 2
#define DEV_POWER(l) sw_power(l)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#define dev_t dev_touch_                               /* (sys/types.h has a dev_t too: the PC tests) */
#include "device.c"
#undef dev_t
#pragma GCC diagnostic pop
static uint8_t ui_shut;                                 /* the screen is dark or waking: nothing is drawn, and the panel says nothing; all the rest goes on */
#define UI_BTNS (ui_shut ? 0u : fm1_in.buttons)
#define UI_NOTES (ui_shut ? 0u : fm1_in.notes)
#define UI_DARK() (ui_shut = (uint8_t)dev_frame())
#define UI_SHOWN() dev_shown()
#include "reel_ui.c"

#include "audio.c"
#include "fm1_flash.h"
#include "storage_hw.c"
static int pr_erase(uint32_t off)                       /* as st_erase: the sound stops for the erase (0.05 - 0.3 s) */
{
    uint32_t took, f;
    int rc;
    if (off != PR_MAIN && off != PR_LOW) return -8;
    f = irq_save();
    audio_silence();
    fm1__led_lines(0);
    rc = FL_FAR(fl_erase4k_ram)(off, &took);
    irq_restore(f);
    return rc;
}
static int pr_prog(uint32_t off, const void *src, uint32_t n)
{
    if (!FL_IN(off, n, PR_MAIN, PR_MAIN + PR_LEN) && !FL_IN(off, n, PR_LOW, PR_LOW + PR_LEN)) return -8;
    return fl_write(off, src, n);
}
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
    rl_clear(); memset(rl_cur, 0, sizeof rl_cur); memset(rl_heard, 0, sizeof rl_heard); { uint32_t j; for (j = 0; j < RL_FRESH; j++) rl_new[j].note = 0; }   /* (the pool is not zeroed at power-on) */
    pr_boot();
}
static int app_flash_ok(void) { return flash_ok; }

#include "main.c"
