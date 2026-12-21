/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the FM-1 firmware's unity build, on Tessera's platform (the tessera/ submodule). Started from Soft Wax
 * (github.com/Rastapopolix/soft-wax, 2026-12-20): much below is still Soft Wax's, and says so.
 *   python3 tessera/tools/build.py --app .        (app.json: identity FM-1_382, package reel)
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
#define MELODEE_USB_AUDIO 1                 /* the computer into the echoes (USB IN page), and Soft Wax out to it */
#define UH_NAME8_TEST 1                     /* (usb_host.c uh_name8: the devices' names in 8 letters, as Tessera MIDI shows them) */
#define UH_MULTI 1                          /* (the host: up to four devices on a hub at once, each part to its own: PARTS, LANES) */
#define MELODEE_USB_HOST 1                  /* SAVE + SEQ: the USB-C port as the host of a USB MIDI device (Soft Wax the clock
                                             * and notes master); never saved: every start talks to a computer first */
#define MELODEE_CDC 0
#define MELODEE_UART 1                      /* TRS MIDI IN */
#ifndef MELODEE_ID
#define MELODEE_ID "FM-1_382"               /* "DUB" on a phone's keys */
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
/* the presets' flash sector (presets.c), and with it what the flash driver may write. Before the HAL: its files are
 * compiled with this (fm1_clock.h brings fm1_flash.h in). Never anything in the app area [0x4000, 0x93000): the
 * FM-1's bootloader checks app.bin's CRC-16 over all of it, padding included, and a write there (the old backup
 * copy at 0x8F000) made it refuse the app at the next power-on ("app incomplete") */
#define PR_MAIN 0xFB000u
#define FL_RANGE_OK(off, n) (FL_STORE_OK(off, n) || FL_IN(off, n, FL_OTA_LO, FL_OTA_HI) || \
                             FL_IN(off, n, PR_MAIN, PR_MAIN + 0x1000u))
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

/* the platform's SysEx hooks (Tessera: tessera_midi.c): the update and UBOOT stay the platform's. Soft Wax's own,
 * F0 7D 'S' 'W' ..: the presets' backup (presets.c pr_sysex). A message collected here (the USB interrupt), handled in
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
        if (sw_sx_at >= 3u && sw_sx[0] == 0x7Du && sw_sx[1] == 'S' && sw_sx[2] == 'W') { RING_PUBLISH(); sw_sx_n = sw_sx_at; }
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
#define SW_POOL __attribute__((section(".pool")))   /* (dsp.h: buffers set before they are read, out of the full .bss) */
#include "../dsp/chord.c"
#include "../dsp/delay.c"
#include "../dsp/space.c"
#include "../dsp/drums.c"
#include "../dsp/bass.c"
#include "../dsp/pad.c"
#include "../dsp/reels.c"
#include "../dsp/engine.c"
#define REC_POOL __attribute__((section(".pool")))
#define REC_AUDIO SW_INLINE                             /* rec_cut, rec_stab: inside the audio's RAM code */
#include "record.c"
#include "boot.c"

extern uint8_t _resource_start[], _resource_end[];     /* the audio working arena (app.ld): the delay's pool */
static Engine E;
static Record REC;                                      /* the main screen (record.c) */
static volatile uint32_t sw_cpu_q8, sw_cpu_peak_q8;     /* the audio's load: 256 = all of a block's time */

/* ---- the knob pages: eight pages of four knobs. SELECT turns the pages; ALGORITHM is CHORD and PRESETS ENGINE on
 * every page. VOICE's four are the engine's own (each engine keeps its own) ---- */

#define BPM 110u                                        /* the tempo at power-on; a MIDI clock sets it (sw_f16) */
#define FRAMES_16TH_Q8 ((uint32_t)(44100u * 60u * 256u / (BPM * 4u)))   /* 6013.6 frames, Q8 */
static volatile uint32_t sw_f16 = FRAMES_16TH_Q8;       /* a 16th now: frames, Q8 (the audio's; the follower sets it) */
static float sw_step_s = 60.0f / (float)BPM / 4.0f;     /* a 16th as the delay lines take it, seconds (main loop) */

/* ROUTE: the delay's four routings and PING-PONG, one stereo pair (A left, B right, each echo crossing over; C and
 * D silent). TIME's synced divisions, in 16ths (T: triplet, D: dotted) */
#define RT_PINGPONG DM_MODES
#define RT_ADRIFT (DM_MODES + 1)                        /* (numbers kept: presets hold ROUTE by number) */
#define ROUTES (DM_MODES + 2)
#define DIVS 16
/* MOVE's RATE: 0..48 free (0.05 Hz .. 12.8 Hz), then synced, locked to the bar: 1/16 .. 8 BARS */
#define SW_LFO_FREE 48u
#define SW_LFO_SYNCS 10u
static const float LFO16[SW_LFO_SYNCS] = {1, 4.0f / 3.0f, 2, 8.0f / 3.0f, 4, 8, 16, 32, 64, 128};
static const char *const LFO_SYNC_NAME[SW_LFO_SYNCS] = {"1/16", "1/8T", "1/8", "1/4T", "1/4", "1/2", "1 BAR", "2 BARS",
                                                     "4 BARS", "8 BARS"};
static volatile float sw_lfo_len, sw_lfo2_len;         /* the synced LFOs' cycles in 16ths; 0: free */
static const float DIV16[DIVS] = {0.5f, 2.0f / 3.0f, 1, 4.0f / 3.0f, 1.5f, 2, 8.0f / 3.0f, 3, 4, 5, 16.0f / 3.0f, 6, 7, 8,
                                  12, 16};
static const char *const DIV_NAME[DIVS] = {"1/32", "1/16T", "1/16", "1/8T", "1/16D", "1/8", "1/4T", "1/8D", "1/4",
                                           "5/16", "1/2T", "1/4D", "7/16", "1/2", "1/2D", "1 BAR"};

/* GROOVE's PATTERN: the 16ths PLAY stabs on (bit n: the bar's 16th n) and the one it leans on. Your own first, to
 * play your own rhythms in: HAND (no stabs of its own, your keys play them; the power-on one) and LOOP (the loop REC
 * records and STEPS writes); then three to start from: SKANK the offbeat eighths, SPARSE the and of 4, ONE the bar's
 * one (GATE x 4). Kept in a preset under its own ID (presets.c: 117); a preset from before (ID 66, eleven patterns)
 * comes in through PAT_OLD, each retired pattern as the nearest kept one */
#define PATTERNS 5
#define PAT_HAND 0u
#define PAT_LOOP 1u
#define PAT_SKANK 2u
#define PAT_SPARSE 3u
#define PAT_ONE 4u
static const uint16_t PAT_MASK[PATTERNS] = {0, 0, 0x4444, 0x4000, 0x0001};
static const uint8_t PAT_ACCENT[PATTERNS] = {16, 10, 10, 14, 0};   /* the 16th accented (16: none) */
static const char *const PAT_NAME[PATTERNS] = {"HAND", "LOOP", "SKANK", "SPARSE", "ONE"};
/* the eleven before: SKANK, 1 DROP, DOUBLE, BUBBLE (the offbeat's kin: SKANK), HALF, SPARSE (one late hit: SPARSE),
 * LOOP, HAND, DOTTED, PUSH (off the beat: SKANK), ONE */
static const uint8_t PAT_OLD[11] = {PAT_SKANK, PAT_SKANK, PAT_SKANK, PAT_SKANK, PAT_SPARSE, PAT_SPARSE, PAT_LOOP, PAT_HAND,
                                    PAT_SKANK, PAT_SKANK, PAT_ONE};
/* PAD's PITCH: musical intervals along SCALE (Theo 2026-12-20): each pad note moved that many steps of the scale, so
 * the pad stays in key (in C minor, a Cm7 a third up is Ebmaj7). Kept by number (preset ID 137); ID 133's five (a
 * fifth or a fourth either way, or none, in semitones) and 129's semitones before it load as the nearest of these */
#define PD_INTS 7u
#define PD_INT0 3u                                      /* (none: power-on) */
static const int8_t PD_DEG[PD_INTS] = {-4, -3, -2, 0, 2, 3, 4};   /* steps along the scale */
static const char *const PD_INT_NAME[PD_INTS] = {"5TH DN", "4TH DN", "3RD DN", "0", "3RD UP", "4TH UP", "5TH UP"};
#define PD_OLD_N 5u
static const int8_t PD_OLD_ST[PD_OLD_N] = {-7, -5, 0, 5, 7};    /* ID 133's five, in semitones */
static const uint8_t PD_OLD_TO[PD_OLD_N] = {0, 1, 3, 5, 6};     /* and where each is now */
/* PAD 2's MOVE RATE: bars a sweep, kept by number; SWELL's power-on (1.2 s, as the pad always swelled) */
#define PD_RATES 4u
static const uint8_t PD_RATE_BARS[PD_RATES] = {1, 2, 4, 8};
#define PD_SWELL0 12u
static uint32_t pd_pitch_was = 0xFFFFFFFFu;            /* (PITCH as last applied: turned, the pad's notes moved) */
static float pd_swell_s(uint32_t k) { return 0.1f * fm_exp2f(0.3f * (float)(k > 20u ? 20u : k)); }   /* 0.1 .. 6.4 s */
/* BASS 3's FOLLOW, kept by number (a preset's): ROOT each stab's, PEDAL a held note, BAR the bar's first stab's */
enum { BS_ROOT, BS_PEDAL, BS_BAR, BS_FOLLOWS };
/* BASS 3's MODE, kept by number: GEN the line made from WANDER, DENSITY and PHRASE; STEPS your own (BASS STEPS) */
enum { BM_GEN, BM_STEPS };
/* ANSWER (answer.c), a note delay: its times (16ths) and what each repeat does */
#define AN_TIMES 9u
static const uint8_t AN_T16[AN_TIMES] = {0, 1, 2, 3, 4, 6, 8, 12, 16};     /* 16ths: OFF, 1/16, 1/8, 3/16 (dotted 1/8) .. 1 BAR */
static const char *const AN_TIME_NAME[AN_TIMES] = {"OFF", "1/16", "1/8", "3/16", "1/4", "3/8", "1/2", "3/4", "1 BAR"};
enum { AN_SAME, AN_FIFTH, AN_FOURTH, AN_OCT, AN_DRIFT, AN_CHANGES };   /* (5TH, 4TH: where UP and DOWN were; Theo: those */
static const char *const AN_CHANGE_NAME[AN_CHANGES] = {"SAME", "5TH", "4TH", "OCTAVE", "DRIFT"};   /* didn't sound good) */
/* LOOP: 1, 2 or 4 bars, a 16th a place: the root it stabs (0: none), how long (16ths) and how hard. REC (armed)
 * records what the keys play, each stab on the nearest QUANTISE place; STEPS writes it a place at a time. PLAY with
 * PATTERN LOOP plays it, TRANSPOSE (and a key played over it) moving it */
#define LP_MAX 64u
static const uint8_t LP_BARS[3] = {1, 2, 4};
static const char *const LP_BARS_NAME[3] = {"1 BAR", "2 BARS", "4 BARS"};
static const uint8_t LP_Q[3] = {1, 2, 4};
static const char *const LP_Q_NAME[3] = {"1/16", "1/8", "1/4"};
static volatile uint8_t lp_root[LP_MAX], lp_len[LP_MAX] , lp_vel[LP_MAX];
/* NOTES voicings in the LOOP: a place's voicing (0 none, 1..3) and the loop's three (white keys held, bit j: the j-th) */
static volatile uint8_t lp_vox[LP_MAX];
static uint16_t lp_vmask[3];
static uint8_t lp_vox_of(uint32_t own)                  /* the voicing's number; a new one takes a free one, else the least used */
{
    uint32_t k, i, use[3] = {0, 0, 0}, best = 0;
    own &= 0xFFFFu;
    if (!own) return 0;
    for (k = 0; k < 3u; k++) if (lp_vmask[k] == own) return (uint8_t)(k + 1u);
    for (i = 0; i < LP_MAX; i++) if (lp_root[i] && lp_vox[i]) use[lp_vox[i] - 1u]++;
    for (k = 1; k < 3u; k++) if (use[k] < use[best]) best = k;
    for (i = 0; i < LP_MAX; i++) if (lp_vox[i] == best + 1u && !lp_root[i]) lp_vox[i] = 0;
    lp_vmask[best] = (uint16_t)own;
    return (uint8_t)(best + 1u);
}
static volatile uint32_t lp_skip = 0xFFu;              /* a place just recorded (played live): not again this pass */
static volatile int32_t lp_live;                        /* a key played over it: semitones */
static uint32_t lp_arm, lp_ask_ms;                      /* REC armed; CLEAR asked "SURE?" at */
static uint16_t pat_mask(uint32_t p) { return PAT_MASK[p < PATTERNS ? p : 0u]; }
static const char *const GATE_NAME[4] = {"1/16", "1/8", "3/16", "1/4"};
static const char *const GATE_ONE_NAME[4] = {"1/4", "1/2", "3/4", "1 BAR"};   /* (ONE: GATE x 4, the chord let swell) */

/* SENDS' THROW: what the THROW key (and CC 20) catches: the next stab, the next stab and the next snare, or the snare alone */
enum { TH_STAB, TH_BOTH, TH_SNARE, TH_SPRING, TH_COUNT };   /* (SPRING: the next snare into the spring alone) */
/* MIDI OUT's NOTES: what goes to the computer, each adding to the last (the drums on channel 10, General MIDI's) */
/* MIDI OUT's places (kept by number). CHORDS OUT: OFF, ALL (every device, or the computer), DEV 1 .. 4 (the USB host's
 * ports). A part (PARTS, LANES): SOFT WAX (its own sound only), MIDI (to the device alone: Soft Wax's own silent, its
 * line still made), BOTH; each to ALL or DEV 1 .. 4. LANES: GM CH n (the drums on one channel, General MIDI's notes),
 * or 4 CH n (kick on n, snare n + 1, hats n + 2, percussion n + 3, each on note 60: a drum machine's tracks) */
enum { MO_OFF, MO_ALL, MO_TO_N = 6 };
enum { MP_SW, MP_MIDI, MP_BOTH = 6, MP_N = 11 };
enum { ML_GM, ML_LANES = 16, ML_N = 29 };
static uint8_t sw_dev_hash[4];                          /* DEV 1 .. 4: a hash of the device each had (presets.c keeps it; sw_devs) */
static uint32_t mp_dev(uint32_t v) { return v == MP_SW ? 0u : (v - 1u) % 5u; }   /* a part's device: 0 ALL, 1 .. 4 */
static int mp_out(uint32_t v) { return v != MP_SW; }  /* its MIDI goes out */
static int mp_own(uint32_t v) { return v == MP_SW || v >= MP_BOTH; }   /* Soft Wax's own sound plays */
static const char *const TH_NAME[TH_COUNT] = {"STAB", "+SNARE", "SNARE", "SPRING"};
#define PR_SLOTS 7u                                     /* PRESETS: the slots (presets.c) */
#define FD_SLOTS 32u                                    /* FADERS: CC links (+ the fixed map, MIDI_CC_KNOB) */

enum {
    K_FEEDBACK, K_ECHO_TONE, K_FB_RESO, K_FB_DRIVE,      /* DUB: what is ridden while the echoes run (HOME's first) */
    K_MX_STAB, K_MX_DRUM, K_BS_LEVEL, K_PD_LEVEL,        /* MIXER (HOME again): each part's level, the stabs' and drums' with their sends; BASS and PAD LEVEL are the parts' own */
    K_LINE, K_LTIME, K_LSYNC, K_LREV,                    /* TIME: the line LINE picks (each line keeps its own) */
    K_LON_A, K_LON_B, K_LON_C, K_LON_D,                  /* LINES: each line heard or muted (its loop runs on) */
    K_SEND, K_ROUTE, K_FB_FILTER, K_CHARACTER,           /* ECHO (FX's first): set and left */
    K_ENGINE, K_CHORD, K_SPREAD, K_INVERSION,            /* CHORD: ENGINE first (top left) */
    K_SCALE, K_KEY, K_NOTES, K_STACK,                    /* SCALE: CHORD's SCALE (Ensemble Oscillator-style) */
    K_TRANSPOSE, K_KMODE, K_GLIDE, K_CHOKE,              /* KEYS: every note, the sounding chord too (HOME again); MODE: CHORDS / NOTES */
    K_AN_MODE, K_AN_SPACE, K_AN_VARY, K_AN_FADE,         /* ANSWER (answer.c) */
    K_PD_OCT, K_PD_PITCH, K_PD_TONE, K_PD_NOTES,         /* PAD (SEL again): the chord held under the stabs (its LEVEL on MIXER); NOTES: 1 .. 4 of them */
    K_PD_MOVE, K_PD_RATE, K_PD_SWELL, K_PD_DUCK,         /* PAD 2: TONE swept up and back (how far, over how many bars), the swell, a dip with each kick */
    K_RT_REELS, K_RT_STACK, K_RT_SOUND, K_RT_VOICES,     /* LOAD TEST (Reel, 2026-12-21; not saved): reels playing on PLAY, notes each, the sound, the notes held at most */
    K_BS_MODE, K_BS_PHRASE, K_BS_FOLLOW, K_BS_PEDAL,     /* BASS (LFO): what the line is: MODE the line made (GEN) or your own (STEPS, CLEAR), its length, what it follows (its LEVEL on MIXER) */
    K_BS_MOVE, K_BS_DENS, K_BS_GRID, K_BS_LEN,           /* BASS 2: the line made (GEN's alone): how far it wanders, how many notes, their grid and length */
    K_BS_ACCENT, K_BS_SLIDE, K_BS_OCT, K_BS_TONE,        /* BASS 3: how it sounds (GEN and STEPS): the one's accent, the glide, octave, tone */
    K_BT_STEP, K_BT_NOTE, K_BT_LEN, K_BT_FEEL,           /* BASS STEPS (SEQ again): the bass's place under the needle, its note (from the root), length, accent and slide */
    K_V1, K_V2, K_V3, K_V4,                              /* VOICE: the engine's */
    K_CUTOFF, K_RESO, K_ENV_AMT, K_FTYPE,                /* FILTER */
    K_DRIVE, K_GRIT, K_DT_SPARE1, K_DT_SPARE2,           /* DIRT (EDIT a third time): the chord's own dirt, before and after its filter */
    K_FATTACK, K_FDECAY, K_FSUSTAIN, K_FRELEASE,         /* F.ENV (ENV again): the filter's envelope (ENV AMOUNT: how far) */
    K_ATTACK, K_DECAY, K_SUSTAIN, K_RELEASE,             /* SHAPE (ENV's first): the chord's level envelope */
    K_LFO_RATE, K_LFO_DEPTH, K_LFO_DEST, K_LFO_SHAPE,    /* LFO: the first LFO */
    K_L2_RATE, K_L2_DEPTH, K_L2_DEST, K_L2_SHAPE,        /* LFO 2: a second LFO (LFO again) */
    K_REVERB, K_REV_DECAY, K_CHORUS, K_SATURATE,         /* SPACE: the whole mix's: reverb, chorus, SATURATE's tape */
    K_WOBBLE, K_FLUTTER, K_AGE, K_DROPOUT,               /* TAPE: the delay's (WOBBLE, FLUTTER: every CHARACTER) */
    K_CRUSH, K_FOLD, K_HALO, K_SPRING,                   /* COLOUR: the echoes' feedback path; SPRING: a thrown snare's spring */
    K_TEMPO, K_PATTERN, K_SWING, K_GATE,                 /* GROOVE: PLAY's part */
    K_LP_BARS, K_LP_QUANT, K_LP_SHIFT, K_LP_CLEAR,       /* LOOP: what REC records into, how */
    K_ST_STEP, K_ST_ROOT, K_ST_LEN, K_ST_VEL,            /* STEPS: the loop's place under the needle */
    K_DR_BANK, K_DR_X, K_DR_Y, K_DR_DENS,                /* DRUMS (ARP's first): an ATLAS map, where on it, how busy */
    K_KICK, K_SNARE, K_HATS, K_PERC,                     /* KIT: KICK, SNARE, PERC: their sounds; HATS from tight (high, short) to deep (low, long) */
    K_KICK_LVL, K_SN_LVL, K_HAT_LVL, K_PC_LVL,           /* MIX: the drums' levels */
    K_DR_THROW, K_SN_SEND, K_HAT_SEND, K_PC_SEND,        /* SENDS: what THROW catches (THROW TO); the drums into the echoes (the kick stays dry) */
    K_EU_HATS, K_EU_PERC, K_EU_TURN, K_DR_FILL,          /* VARY (ARP a fifth time): the hats and percussion Euclidean (0: the map's), turned; a fill every fourth bar */
    K_IN_SEND, K_IN_REV, K_IN_DRY, K_IN_CUT,             /* USB IN (GLO): the computer's audio into the echoes */
    K_FD_SLOT, K_FD_CC, K_FD_TGT, K_FD_IN,               /* FADERS: an outside controller's CCs */
    K_MO_CLOCK, K_MO_CHORDS, K_MO_CH, K_MO_LCC,          /* MIDI OUT (GLO): the clock, the stabs (to a device or all), the mixer's level CC; the device's, not a preset's */
    K_SF_CRACKLE, K_SF_HISS, K_SF_WARP, K_SF_JITTER,     /* SURFACE (FX, last): the record player's crackle, hiss, warp (slow wow), jitter (flutter); the device's, as MIDI OUT */
    K_MP_BASS, K_MP_BCH, K_MP_PAD, K_MP_PCH,             /* PARTS (GLO): the bass and the pad, Soft Wax's, MIDI's or both, a device and a channel; the device's */
    K_MD_DRUMS, K_MD_LANES, K_MD_SPARE1, K_MD_SPARE2,    /* LANES (GLO): the drums the same, on one channel (GM notes) or four (a lane each); the device's */
    K_PR_SLOT, K_PR_LOAD, K_PR_SAVE, K_PR_START,         /* PRESETS (presets.c). These two pages last: not the sound's */
    K_COUNT
};
#define PAGES (K_COUNT / 4)
static const char *const PAGE_NAME[PAGES + 2] = {"DUB", "MIXER", "TIME", "LINES", "ECHO", "CHORD", "SCALE", "KEYS", "ANSWER", "PAD", "PAD 2", "LOAD", "BASS", "BASS 2", "BASS 3", "BSTEP", "VOICE", "FILTER", "DIRT", "F.ENV", "SHAPE", "LFO", "LFO 2", "SPACE", "TAPE", "COLOUR", "GROOVE", "LOOP", "STEPS", "DRUMS", "KIT", "MIX", "SENDS", "VARY", "USB IN", "FADERS", "MIDI", "SURFACE", "PART", "LANE", "PRESETS", "PERFORM", "ABOUT"};   /* (GLO's seven tabs in 236 px: MIDI, PART, LANE short) */
static const char *const PR_KEY_NAME[K_COUNT] = {   /* FROZEN: the names as they were when v1 slots and FADERS links
                                                     * were keyed by them (pr_keys). Never change one; a new setting adds its name */
    "FEEDBACK", "ECHO TONE", "FB RESO", "FB DRIVE",
    "MIX STABS", "MIX DRUMS", "BASS LEVEL", "PAD LEVEL",
    "LINE", "TIME", "SYNC", "REVERSE",
    "LINE A", "LINE B", "LINE C", "LINE D",
    "SEND", "ROUTE", "FB FILTER", "CHARACTER",
    "ENGINE", "CHORD", "SPREAD", "INVERSION",
    "SCALE", "KEY", "NOTES", "STACK",
    "TRANSPOSE", "KEYS MODE", "GLIDE", "CHOKE",
    "ANSWER TIME", "ANSWER REPEATS", "ANSWER CHANGE", "ANSWER FADE",
    "PAD OCTAVE", "PAD PITCH", "PAD TONE", "PAD NOTES",
    "PAD MOVE", "MOVE RATE", "PAD SWELL", "PAD DUCK",
    "LOAD REELS", "LOAD STACK", "LOAD SOUND", "LOAD VOICES",
    "BASS MODE", "PHRASE", "BASS FOLLOW", "PEDAL NOTE",
    "MOVEMENT", "BASS DENSITY", "BASS GRID", "BASS LENGTH",
    "BASS ACCENT", "BASS SLIDE", "BASS OCTAVE", "BASS TONE",
    "BASS STEP", "BASS STEP NOTE", "BASS STEP LENGTH", "BASS STEP FEEL",
    "", "", "", "",
    "CUTOFF", "RESO", "ENV AMT", "TYPE",
    "DRIVE", "GRIT", "SPARE DIRT 1", "SPARE DIRT 2",
    "F ATTACK", "F DECAY", "F SUSTAIN", "F RELEASE",
    "ATTACK", "DECAY", "SUSTAIN", "RELEASE",
    "LFO RATE", "LFO DEPTH", "LFO DEST", "LFO SHAPE",
    "LFO2 RATE", "LFO2 DEPTH", "LFO2 DEST", "LFO2 SHAPE",
    "REVERB", "REV DECAY", "CHORUS", "SATURATE",
    "WOBBLE", "FLUTTER", "AGE", "DROPOUT",
    "CRUSH", "FOLD", "HALO", "SPRING",
    "TEMPO", "PATTERN", "SWING", "GATE",
    "BARS", "QUANTISE", "TRANSPOSE", "CLEAR",
    "STEP", "ROOT", "LENGTH", "VELOCITY",
    "DRUM BANK", "DRUM X", "DRUM Y", "DENSITY",
    "KICK SOUND", "SNARE", "HATS", "PERC SOUND",
    "KICK LEVEL", "SNARE LEVEL", "HATS LEVEL", "PERC LEVEL",
    "THROW TARGET", "SNARE SEND", "HATS SEND", "PERC SEND",
    "EUCLID HATS", "EUCLID PERC", "EUCLID TURN", "DRUM FILL",
    "USB SEND", "USB REVERB", "USB DRY", "USB IN LOW CUT",
    "SLOT", "CC", "SETS", "IN",
    "CLOCK OUT", "NOTES OUT", "CHORD CHANNEL", "BASS CHANNEL",
    "CRACKLE", "HISS", "WARP", "JITTER",
    "BASS OUT", "BASS OUT CHANNEL", "PAD OUT", "PAD OUT CHANNEL",
    "DRUMS OUT", "DRUM LANES", "", "",
    "PRESET", "LOAD", "SAVE", "POWER ON"};
static const char *const K_NAME[K_COUNT] = {
    "FEEDBACK", "ECHO CUTOFF", "ECHO RESO", "ECHO DRIVE",
    "STAB LEVEL", "DRUM LEVEL", "BASS LEVEL", "PAD LEVEL",
    "LINE", "TIME", "SYNC", "REVERSE",
    "LINE A", "LINE B", "LINE C", "LINE D",
    "ECHO SEND", "ROUTE", "ECHO TYPE", "CHARACTER",
    "ENGINE", "CHORD", "SPREAD", "INVERSION",
    "SCALE", "KEY", "NOTES", "STACK",
    "TRANSPOSE", "KEYS MODE", "GLIDE", "CHOKE",
    "ANSWER", "REPEATS", "CHANGE", "FADE",
    "PAD OCTAVE", "PAD PITCH", "PAD TONE", "PAD NOTES",
    "PAD MOVE", "MOVE RATE", "PAD SWELL", "PAD DUCK",
    "LOAD REELS", "LOAD STACK", "LOAD SOUND", "LOAD VOICES",
    "BASS MODE", "BASS PHRASE", "BASS FOLLOW", "BASS PEDAL",
    "BASS WANDER", "BASS DENSITY", "BASS GRID", "BASS LENGTH",
    "BASS ACCENT", "BASS SLIDE", "BASS OCTAVE", "BASS TONE",
    "BASS PLACE", "BASS NOTE", "NOTE LENGTH", "FEEL",      /* (BASS PLACE: not BSTEP BASS STEP at the foot; names are each one setting's) */
    "", "", "", "",
    "CUTOFF", "RESO", "ENV AMOUNT", "FILTER TYPE",
    "DRIVE", "GRIT", "", "",
    "F ATTACK", "F DECAY", "F SUSTAIN", "F RELEASE",
    "ATTACK", "DECAY", "SUSTAIN", "RELEASE",
    "LFO RATE", "LFO DEPTH", "LFO DEST", "LFO SHAPE",
    "LFO 2 RATE", "LFO 2 DEPTH", "LFO 2 DEST", "LFO 2 SHAPE",
    "REVERB", "REVERB DECAY", "CHORUS", "SATURATE",
    "WOBBLE", "FLUTTER", "AGE", "DROPOUT",
    "CRUSH", "FOLD", "HALO", "SPRING",
    "TEMPO", "PATTERN", "SWING", "GATE",
    "BARS", "QUANTISE", "LOOP SHIFT", "CLEAR",
    "PLACE", "ROOT", "LENGTH", "VELOCITY",                /* (PLACE: "STEPS PLACE" at the foot, not STEPS STEP) */
    "DRUM BANK", "DRUM X", "DRUM Y", "DRUM DENSITY",
    "KICK", "SNARE", "HATS", "PERC",
    "KICK LEVEL", "SNARE LEVEL", "HATS LEVEL", "PERC LEVEL",
    "THROW TO", "SNARE SEND", "HATS SEND", "PERC SEND",
    "EUCLID HATS", "EUCLID PERC", "EUCLID TURN", "DRUM FILL",
    "USB SEND", "USB REVERB", "USB DRY", "USB LOW CUT",
    "SLOT", "CC", "SETS", "IN",
    "CLOCK OUT", "CHORDS OUT", "CHORD CH", "LEVEL CC",
    "CRACKLE", "HISS", "WARP", "JITTER",
    "BASS OUT", "BASS CH", "PAD OUT", "PAD CH",
    "DRUMS OUT", "DRUM LANES", "", "",
    "PRESET", "LOAD", "SAVE", "POWER ON"};
static uint8_t K_MAX[K_COUNT] = {
    55, 42, 20, 20,
    20, 20, 20, 20,
    3, DIVS - 1, 1, 5,
    1, 1, 1, 1,
    50, ROUTES - 1, DF_TYPES - 1, DC_TYPES - 1,
    ENG_TYPES - 1, CH_TYPES - 1, 3, 7,
    SC_TYPES - 1, 11, 7, 2,
    24, 1, 24, 1,
    AN_TIMES - 1, 7, AN_CHANGES - 1, 20,
    4, PD_INTS - 1, 20, PAD_NOTES - 1,
    20, PD_RATES - 1, 20, 20,
    6, 3, RS_COUNT - 1, 10,
    2, 2, BS_FOLLOWS - 1, 12,                            /* (MODE: GEN, STEPS, CLEAR: turned to, it asks, and comes back to STEPS) */
    20, 20, 2, 20,
    20, 20, 2, 20,
    63, 37, 15, 3,
    0, 0, 0, 0,
    48, 20, 40, 3,
    20, 20, 0, 0,
    48, 48, 20, 48,
    48, 48, 20, 48,
    SW_LFO_FREE + SW_LFO_SYNCS, 20, LD_COUNT - 1, 2,
    SW_LFO_FREE + SW_LFO_SYNCS, 20, LD_COUNT - 1, 2,
    20, 40, 20, 20,
    20, 20, 20, 20,
    20, 20, 20, 20,
    200, PATTERNS - 1, 12, 3,
    2, 2, 24, 1,
    LP_MAX - 1, 48, 15, 20,
    3, 20, 20, 20,
    KK_TYPES - 1, SN_TYPES - 1, 20, PC_TYPES - 1,
    20, 20, 20, 20,
    TH_COUNT - 1, 20, 20, 20,
    16, 16, 15, 10,
    20, 20, 20, 20,
    FD_SLOTS - 1, 128, K_FD_SLOT - 1, 0,
    1, MO_TO_N - 1, 15, 119,
    20, 20, 20, 20,
    MP_N - 1, 15, MP_N - 1, 15,
    MP_N - 1, ML_N - 1, 0, 0,
    PR_SLOTS + 10u - 1u, 1, 1, 1};                    /* (SLOT: the seven, then the built-in A .. J: sounds.c) */
static uint8_t knob[K_COUNT] = {                        /* the power-on sound: the PC's "dark basic" scene (09) */
    30, 22, 8, 10,
    16, 16, 0, 0,
    0, 0, 1, 0,
    1, 1, 1, 1,
    25, DM_MULTI, DF_LP, DC_TAPE,
    ENG_VA, CH_M7, SP_CLOSE, 0,
    SC_MINOR, 0, 3, 0,
    12, 0, 4, 1,
    0, 2, 0, 6,
    1, PD_INT0, 8, PAD_NOTES - 1,
    0, 1, PD_SWELL0, 0,                                 /* (PAD 2: no MOVE, 2 bars, the swell as before, no DUCK) */
    0, 1, RS_PAD, 2,                                    /* (LOAD: no reels, 2 notes each, PAD, 16 voices) */
    BM_GEN, 1, 0, 0,
    6, 10, 0, 10,
    10, 0, 1, 8,
    0, 0, 1, 0,
    0, 0, 0, 0,
    17, 6, 16, 0,
    12, 7, 0, 0,
    0, 26, 0, 25,
    0, 31, 0, 27,
    0, 6, LD_CUTOFF, 0,
    12, 0, LD_PAN, 0,
    10, 28, 7, 10,
    12, 12, 0, 0,
    0, 0, 0, 14,
    BPM - 40u, PAT_HAND, 0, 0,
    0, 0, 12, 0,
    0, 0, 1, 16,
    0, 10, 10, 12,
    KK_DUB, SN_RIM, 10, PC_WOOD,
    18, 12, 7, 9,
    TH_STAB, 0, 0, 0,
    0, 0, 0, 0,
    10, 4, 20, 4,
    0, 32, K_FEEDBACK, 0,
    0, MO_OFF, 0, 7,
    0, 0, 8, 6,
    MP_SW, 1, MP_SW, 2,
    MP_SW, ML_GM + 9, 0, 0,
    0, 0, 0, 1};   /* (SURFACE: no crackle or hiss; WARP and JITTER as the tape stage always had) */
static uint32_t lp_places(void) { return 16u * LP_BARS[knob[K_LP_BARS] % 3u]; }
static uint32_t lp_count(void) { uint32_t i, n = 0; for (i = 0; i < LP_MAX; i++) n += lp_root[i] != 0; return n; }
/* QUANTISE on the loop as it plays: the notes stay where they were played (lp_*), and each place on QUANTISE's grid
 * plays the note nearest it, rounded as REC rounds (half up); two on one place: the nearer, then the earlier. 1/16:
 * every place as it is. So turning QUANTISE moves a recorded loop, and turning it back puts the notes back (Theo).
 * The place played at at, or LP_MAX: none */
static uint32_t lp_src(uint32_t at)
{
    uint32_t q = LP_Q[knob[K_LP_QUANT] % 3u], n = lp_places(), d;
    if (q <= 1u) return lp_root[at % LP_MAX] ? at % LP_MAX : LP_MAX;
    if (at % q) return LP_MAX;
    for (d = 0; d < q / 2u + 1u; d++) {                 /* (q/2 before rounds on to here; q/2 after, to the next) */
        uint32_t e = (at + n - d) % n, l = (at + d) % n;
        if (lp_root[e]) return e;
        if (d < q / 2u && lp_root[l]) return l;
    }
    return LP_MAX;
}
static uint32_t lp_root_at(uint32_t at) { uint32_t s = lp_src(at); return s < LP_MAX ? lp_root[s] : 0u; }
static uint32_t lp_first(void) { uint32_t i; for (i = 0; i < lp_places(); i++) if (lp_root[i]) return lp_root[i]; return 0; }
/* VOICE: each engine's four, their ranges and power-on values */
static const char *const V_NAME[ENG_TYPES][4] = {{"WAVE", "DETUNE", "SUB", "PW"}, {"RATIO", "INDEX", "I DECAY", "FM FB"},
                                                 {"8'", "4'", "2 2/3'", "PERC"}, {"WAVE", "BEND", "B DECAY", "DETUNE"},
                                                 {"MATERIAL", "BRIGHT", "RING", "STRIKE"}, {"TABLE", "POSITION", "MOTION", "DETUNE"}};
static const uint8_t V_MAX[ENG_TYPES][4] = {{W_TYPES - 1, 40, 20, 18}, {7, 32, 40, 20}, {8, 8, 8, 8}, {PD_TYPES - 1, 20, 40, 40}, {30, 20, 40, 20}, {WT_TABLES - 1, 20, 20, 40}};
static uint8_t vknob[ENG_TYPES][4] = {{W_SAW, 9, 5, 9}, {3, 16, 29, 3}, {8, 5, 3, 4}, {PD_RESO, 14, 31, 8}, {0, 11, 24, 6}, {0, 6, 8, 8}};
static uint8_t edrive[ENG_TYPES] = {12, 8, 0, 6, 2, 6};          /* DRIVE: each engine keeps its own too */
static const float FM_RATIO[8] = {0.5f, 1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 5.0f, 7.0f};
static const char *const FM_RATIO_NAME[8] = {"0.5", "1", "1.5", "2", "3", "4", "5", "7"};
static const char *const WAVE_NAME[W_TYPES] = {"SAW", "SQUARE", "TRI"};
static const char *const MAT_NAME[4] = {"STRING", "WIRE", "BAR", "BELL"};   /* RESON: at 0, a third, two thirds, full */
static const char *const PD_NAME[PD_TYPES] = {"SAW", "SQUARE", "PULSE", "DOUBLE", "RESO", "RESO 2"};
static const char *const FB_FILTER_NAME[DF_TYPES] = {"LP", "BP", "HP"};
static const char *const CHARACTER_NAME[DC_TYPES] = {"RESAMP", "TAPE", "DIGITAL"};
static const char *const SPREAD_NAME[4] = {"CLOSE", "DROP 2", "OPEN", "WIDE"};
static const char *const SCALE_NAME[SC_TYPES] = {"MINOR", "DORIAN", "PHRYG", "MAJOR", "MIXOLYD", "LYDIAN", "HARMMIN",
                                                 "PENTMIN", "PENTMAJ"};
static const char *const SCALE_LABEL[SC_TYPES] = {"min", "dor", "phr", "maj", "mix", "lyd", "hm", "pm", "pM"};
static const char *const STACK_NAME[3] = {"3RDS", "4THS", "5THS"};
static const uint8_t NOTES_MAX[ENG_TYPES] = {7, 6, 8, 6, 6, 6};  /* SCALE's NOTES: FM's six is the CPU's most (M11: 71 %) */
static const char *const FTYPE_NAME[4] = {"LP 24", "LP 12", "BP", "HP"};
static const char *const LFO_DEST_NAME[LD_COUNT] = {"CUTOFF", "PITCH", "PAN", "AMP", "PW", "INDEX", "E SEND", "E FDBK", "E CUT", "E RESO", "REVERB", "RESO", "ATTACK", "RELEASE", "ENV AMT"};   /* (added at the end: presets keep them by number) */
static const char *const LFO_SHAPE_NAME[3] = {"SINE", "TRI", "S+H"};
/* the dials' labels (six letters at most) and which knobs show a list value (boxed) rather than a dial */
static const char *const K_SHORT[K_COUNT] = {        /* four letters, as Tessera MIDI's */
    "FDBK", "ECUT", "ERES", "EDRV",
    "STAB", "DRUM", "BASS", "PAD",
    "LINE", "TIME", "SYNC", "REV",
    "A", "B", "C", "D",
    "ESND", "ROUT", "ETYP", "CHAR",
    "ENG", "CHRD", "SPRD", "INV",
    "SCAL", "KEY", "NOTE", "STCK",
    "TRNS", "KEYS", "GLID", "CHOK",
    "ANS", "RPTS", "CHNG", "FADE",
    "POCT", "PTCH", "PTON", "PNTS",
    "PMOV", "PRAT", "PSWL", "PDCK",
    "RLS", "RSTK", "RSND", "RVOI",
    "MODE", "PHRS", "FOLW", "PEDL",
    "WNDR", "BDNS", "GRID", "BLEN",
    "ACNT", "SLID", "BOCT", "TONE",
    "BSTP", "BNOT", "BSLN", "FEEL",
    "", "", "", "",
    "CUT", "RESO", "ENV", "TYPE",
    "DRIV", "GRIT", "", "",
    "FATK", "FDEC", "FSUS", "FREL",
    "ATK", "DEC", "SUS", "REL",
    "RATE", "DPTH", "DEST", "SHPE",
    "RAT2", "DPT2", "DST2", "SHP2",
    "REVB", "DCAY", "CHRS", "SAT",
    "WOW", "FLUT", "AGE", "DROP",
    "CRSH", "FOLD", "HALO", "SPRG",
    "TMPO", "PATT", "SWNG", "GATE",
    "BARS", "QUAN", "SHFT", "CLR",
    "STEP", "ROOT", "LEN", "VEL",
    "BANK", "X", "Y", "DENS",
    "KICK", "SNR", "HATS", "PERC",
    "K LV", "S LV", "H LV", "P LV",
    "THRW", "SSND", "HSND", "PSND",
    "E HT", "E PC", "TURN", "FILL",
    "USND", "UREV", "UDRY", "UCUT",
    "SLOT", "CC", "SETS", "IN",
    "CLK", "CHDS", "CH", "LVCC",
    "CRKL", "HISS", "WARP", "JITR",
    "BASS", "B CH", "PAD", "P CH",
    "DRMS", "LANE", "", "",
    "SLOT", "LOAD", "SAVE", "BOOT"};
static const char *const V_SHORT[ENG_TYPES][4] = {{"WAVE", "DTUN", "SUB", "PW"}, {"RATI", "INDX", "IDEC", "FMFB"},
                                                  {"8'", "4'", "2'", "PERC"}, {"WAVE", "BEND", "BDEC", "DTUN"}, {"MATL", "BRIT", "RING", "STRK"},
                                                  {"TABL", "POS", "MOTN", "DTUN"}};
/* BASS STEPS: a note an interval from the bass's root (bs_note_of), kept as BT_ROOT + semitones (1 .. 37: -12 .. +24; 0: none) */
#define BT_ROOT 13
#define BS_MAX 64u                                      /* the bass's places: four bars of 16ths */
#define BT_NOTES 32u                                    /* BASS STEPS' notes at most: what a preset keeps */
enum { BF_ACCENT = 1, BF_SLIDE = 2 };                   /* a place's FEEL */
static volatile uint8_t bt_note[BS_MAX], bt_len[BS_MAX], bt_feel[BS_MAX];
static int bs_note_of(uint32_t deg);                    /* (with the bass, below) */
static uint32_t bs_steps(void);
static uint32_t bt_count(void);
static uint32_t bt_edit_ms;                             /* BSTEP: the last edit (STEP, NOTE, LENGTH, FEEL turned, a key) */
static uint32_t st_edit_ms;                             /* STEPS: the same (STEP, ROOT, LENGTH, VEL turned, a key) */
static uint32_t st_hear;                                /* STEPS: ROOT turned stopped: the chord heard once it rests */
static uint32_t st_keyed;                               /* STEPS: ROOT set by a key (already heard as it was pressed) */
static int bt_still(void);
static void bt_from_gen(void);
static int sw_is_list(uint32_t k)
{
    switch (k) {
    case K_ROUTE: case K_LINE: case K_LTIME: case K_LSYNC: case K_LREV: case K_LON_A: case K_LON_B: case K_LON_C:
    case K_LON_D: case K_FB_FILTER: case K_CHARACTER:
    case K_CHORD: case K_ENGINE: case K_SPREAD: case K_SCALE: case K_KEY: case K_STACK: case K_KMODE: case K_CHOKE: case K_AN_MODE: case K_AN_SPACE: case K_AN_VARY:
    case K_DR_BANK: case K_DR_THROW: case K_SNARE: case K_KICK: case K_PERC: case K_BS_PHRASE: case K_BS_GRID: case K_BS_OCT: case K_PD_OCT: case K_PD_RATE: case K_RT_SOUND: case K_BS_FOLLOW: case K_BS_PEDAL: case K_BS_MODE: case K_BT_NOTE: case K_BT_LEN: case K_BT_FEEL: case K_FTYPE: case K_LFO_DEST: case K_L2_DEST: case K_LFO_SHAPE: case K_L2_SHAPE: case K_PATTERN: case K_GATE: case K_LP_BARS: case K_LP_QUANT: case K_FD_CC:
    case K_MO_CLOCK: case K_MO_CHORDS: case K_MO_CH: case K_MO_LCC: case K_MP_BASS: case K_MP_BCH: case K_MP_PAD: case K_MP_PCH: case K_MD_DRUMS: case K_MD_LANES:
    case K_FD_TGT: case K_FD_IN: case K_LP_CLEAR: case K_ST_ROOT: case K_ST_LEN: case K_FD_SLOT:
    case K_PR_SLOT: case K_PR_LOAD: case K_PR_SAVE: case K_PR_START:
        return 1;
    case K_V1: return knob[K_ENGINE] != ENG_ORGAN && knob[K_ENGINE] != ENG_RESON;
    default: return 0;
    }
}
static uint32_t sw_page, sw_engine_shown = 99u;
#define PAGE_PERFORM PAGES                              /* the last page: the macros' targets and depths */
_Static_assert(PAGE_PERFORM == 41, "the page buttons' table (PB_LIST) counts forty-two pages");

/* ---- performance macros: hold one of the five black keys after the four moves and turn KNOB 1-4; each knob moves
 * its target by up to DEPTH (% of the target's range, - turns it down) from where its page left it. Let go: the move
 * glides back (~0.2 s). Press HOLD while a macro key is held: that key's moves stay (they become the knobs'
 * values). Two macro keys held: their moves add. PERFORM (the page after SPACE) sets each one's target and depth ---- */
#define MACROS 5u                                       /* the macro keys (the last two black keys: the mutes, below) */
#define MC_SLOTS 7u                                     /* FIXED: the macros a preset slot keeps (SWAY and SWELL were the */
                                                        /* sixth and seventh: their places stay, unused, so presets load) */
static const char *const MACRO_NAME[MACROS] = {"SPIRAL", "FILTER", "SPACE", "DIRT", "DARK"};
static uint8_t mc_dest[MC_SLOTS][4] = {
    {K_FEEDBACK, K_ECHO_TONE, K_SEND, K_FB_RESO}, {K_CUTOFF, K_RESO, K_ENV_AMT, K_LFO_DEPTH},
    {K_REVERB, K_REV_DECAY, K_CHORUS, K_SEND}, {K_DRIVE, K_GRIT, K_FB_DRIVE, K_FB_RESO},
    {K_CUTOFF, K_ECHO_TONE, K_RELEASE, K_REVERB}, {K_LFO_RATE, K_LFO_DEPTH, K_CHORUS, K_V2},
    {K_ATTACK, K_RELEASE, K_SUSTAIN, K_SEND}};
static int8_t mc_depth[MC_SLOTS][4] = {
    {60, -40, 60, 60}, {50, 60, 50, 60}, {60, 50, 60, 50}, {70, 70, 70, 40},
    {-60, -60, 50, 40}, {50, 70, 50, 50}, {60, 60, 80, 40}};
static float mc_amt[MACROS][4];                         /* each macro knob's turn: 0 .. 1 */
static uint32_t mc_held, mc_keep, mc_last;              /* the macro keys down; HOLD pressed while they were; the last */
static uint32_t mc_edit_key, mc_edit_slot;              /* PERFORM's: the key and knob being set */
#define MC_STEPS 24.0f                                  /* detents from none to a whole move */

static int32_t mc_offset(uint32_t k)                    /* the macros' move on knob k now, in its steps */
{
    uint32_t m, j;
    float o = 0.0f;
    for (m = 0; m < MACROS; m++)
        for (j = 0; j < 4u; j++)
            if (mc_dest[m][j] == k && mc_amt[m][j] > 0.0f) o += mc_amt[m][j] * 0.01f * (float)mc_depth[m][j];
    return (int32_t)(o * (float)K_MAX[k] + (o < 0.0f ? -0.5f : 0.5f));
}
static uint8_t sw_kv[K_COUNT];                          /* the knobs as the sound takes them: + the macros' moves */
/* FINE: OCT- held, KNOB 1-4 turn a smooth knob in eighths of its step (knob_f; SAVE held before, Theo moved it); a plain turn keeps the eighths, so the
 * knobs move as before. sw_kf: sw_kv with the eighths, what the smooth settings take */
static uint8_t knob_f[K_COUNT];
static float sw_kf[K_COUNT];
static int sw_is_fine(uint32_t k)
{
    switch (k) {
    case K_FEEDBACK: case K_SEND: case K_ECHO_TONE: case K_FB_RESO: case K_FB_DRIVE: case K_V2: case K_V3: case K_V4:
    case K_CUTOFF: case K_RESO: case K_ENV_AMT: case K_FATTACK: case K_FDECAY: case K_FSUSTAIN: case K_FRELEASE: case K_ATTACK: case K_DECAY: case K_SUSTAIN: case K_RELEASE:
    case K_LFO_DEPTH: case K_L2_DEPTH: case K_DRIVE: case K_REVERB: case K_REV_DECAY: case K_CHORUS: case K_GRIT:
    case K_PD_MOVE: case K_PD_SWELL: case K_PD_DUCK:
    case K_WOBBLE: case K_FLUTTER: case K_AGE: case K_DROPOUT: case K_CRUSH: case K_FOLD: case K_HALO: case K_SPRING: case K_SATURATE: case K_SF_CRACKLE: case K_SF_HISS: case K_SF_WARP: case K_SF_JITTER: case K_BS_LEVEL: case K_BS_LEN: case K_BS_TONE: case K_BS_SLIDE: case K_BS_ACCENT: case K_PD_LEVEL: case K_PD_TONE: case K_MX_STAB: case K_MX_DRUM:
    case K_IN_SEND: case K_IN_REV: case K_IN_DRY:
        return 1;
    case K_V1: return knob[K_ENGINE] == ENG_ORGAN || knob[K_ENGINE] == ENG_RESON;      /* (VA's wave and FM's ratio are lists) */
    case K_LFO_RATE: return knob[K_LFO_RATE] < SW_LFO_FREE;   /* (synced: whole divisions) */
    case K_L2_RATE: return knob[K_L2_RATE] < SW_LFO_FREE;
    default: return 0;
    }
}
static const char *const ROUTE_NAME[ROUTES] = {"MULTI", "DUAL", "CASCADE", "CROSS", "PING", "ADRIFT"};
static const char *const CHORD_NAME[CH_TYPES] = {"M7", "M9", "M11", "SUS2", "SUS4", "QUARTAL", "MAJ7", "ADD9", "SCALE"};
static const char *const ENGINE_NAME[ENG_TYPES] = {"VA", "FM", "ORGAN", "PHASE", "RESON", "WAVE"};
static const char *const CHORD_LABEL[CH_TYPES] = {"m7", "m9", "m11", "sus2", "7sus4", "4ths", "maj7", "add9", ""};
static const char *const NOTE_NAME[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

/* the four lines for each route, in 16ths, as the PC's demo scenes set them: time, level, pan. A route turned to
 * sets the lines' synced times to its own (TIME then changes them) */
static const float ROUTE_LINES[ROUTES][4][3] = {
    [DM_MULTI]   = {{3, 0.6f, -0.7f}, {4, 0.5f, 0.7f}, {8, 0.3f, 0.0f}, {6, 0.0f, 0.0f}},
    [DM_DUAL]    = {{3, 0.5f, -1.0f}, {3, 0.5f, 1.0f}, {8, 0.35f, -0.5f}, {8, 0.35f, 0.5f}},
    [DM_CASCADE] = {{2, 0.45f, -0.6f}, {3, 0.45f, 0.6f}, {4, 0.45f, -0.3f}, {8, 0.5f, 0.3f}},
    [DM_CROSS]   = {{3, 0.4f, -0.7f}, {4, 0.4f, 0.7f}, {5, 0.4f, -0.3f}, {7, 0.4f, 0.3f}},
    [RT_PINGPONG] = {{3, 0.6f, -1.0f}, {3, 0.6f, 1.0f}, {8, 0.0f, 0.0f}, {8, 0.0f, 0.0f}},
    [RT_ADRIFT]   = {{3, 0.4f, -0.8f}, {5, 0.35f, 0.8f}, {4, 0.35f, -0.35f}, {7, 0.4f, 0.35f}},
};

/* TIME: each line's own. SYNCED: a division of the tempo (too long for the line: halved till it fits, shown "/2");
 * FREE: milliseconds, 20 ms to the line's most; LINE A (B, C and D): A's time by a ratio (Samarkanda's fifteen), so
 * they follow A. REVERSE: the line plays backwards (the REVERSE key: all four). HOLD: the line loops what it has (the
 * HOLD key: all four; with KNOB 1-4 turned, A-D one by one). A held line's TIME is its SPEED, in steps that fit the
 * music: octaves, fifths and fourths (DIGITAL has no speed: there TIME stays the loop's length) */
enum { LS_FREE, LS_TEMPO, LS_A };                        /* SYNC */
enum { LM_SPEED = LS_A + 1 };                            /* what TIME's knob is: SYNC's three, or this */
#define RATIOS 15u
#define RATIO_1 7u
static const float RATIO[RATIOS] = {1.0f / 8, 1.0f / 6, 1.0f / 5, 1.0f / 4, 1.0f / 3, 1.0f / 2, 2.0f / 3, 1, 3.0f / 2, 2, 3, 4, 5, 6, 8};
static const char *const RATIO_NAME[RATIOS] = {"A 1:8", "A 1:6", "A 1:5", "A 1:4", "A 1:3", "A 1:2", "A 2:3", "A 1:1", "A 3:2", "A 2:1", "A 3:1",
                                               "A 4:1", "A 5:1", "A 6:1", "A 8:1"};
#define SPEEDS 13u
#define SPEED_1 6u
static const int8_t SPEED_ST[SPEEDS] = {-24, -19, -17, -12, -7, -5, 0, 5, 7, 12, 17, 19, 24};     /* semitones */
static uint8_t ln_div[4], ln_ms[4], ln_sync[4] = {1, 1, 1, 1}, ln_rev[4], ln_ratio[4] = {RATIO_1, RATIO_1, RATIO_1, RATIO_1};
static uint8_t ln_burn[4];                              /* held and BURN: written back through the path each pass */
static uint8_t ln_hold[4], ln_speed[4] = {SPEED_1, SPEED_1, SPEED_1, SPEED_1};     /* (not a preset's: the loop isn't either) */
static uint32_t ln_mode, ln_play_shown;                 /* TIME's knob as it stands; HOLD/REV as last shown */
static uint32_t ln_held(void) { return (uint32_t)(ln_hold[0] | ln_hold[1] << 1 | ln_hold[2] << 2 | ln_hold[3] << 3); }
static void ln_hold_all(uint32_t on) { uint32_t i; for (i = 0; i < 4u; i++) { ln_hold[i] = (uint8_t)on; ln_burn[i] = 0; } }
/* HOLD on the beat: while PLAY runs (or a clock is followed) a HOLD caught or let go waits for the next beat, the loop
 * then a whole number of beats from where the bar is; SAVE held: now. hq_want: the lines as they will be */
static volatile uint8_t hq_pend, hq_want;
/* MUTE: the last two black keys, DRUMS and BASS. A tap mutes or brings back on the next bar line (the key blinks while
 * it waits; again before then: nothing changes); SAVE held or the groove stopped: at once. A note sounding rings out;
 * DRUM BANK and BASS LEVEL stay as they are, and presets don't keep the mutes (INIT clears them). CC 28 / 29 (64 and
 * up: muted) act at once */
enum { MU_DRUMS = 1, MU_BASS = 2 };
static volatile uint8_t mu_on, mu_want, mu_pend;
/* BRAKE (SAVE + PLAY while it runs): the record's motor cut. PLAY stops as usual, but over one beat the echoes slow to
 * a standstill, falling in pitch as a tape echo's do (held at their place: every line caught, its speed going to 0;
 * DIGITAL has no speed, so its echoes fade), the dry parts fade, and the record stops where the beat leaves it. Then
 * the lines are emptied. PLAY during it: the motor back on, the echoes speed up again. The dry parts come back with
 * the next stab, key or PLAY */
static uint32_t br_on, br_ms, br_len;                   /* braking; since; how long (ms) */
static float br_b = 1.0f;                               /* the speed now, 1 .. 0 */
static volatile float rv_brake_s;                       /* the record: stop in this many seconds (0: at the bar line) */
static uint32_t sw_br_len(void)                         /* one beat, ms (a quarter to a whole second) */
{
    float ms = 4000.0f * sw_step_s;
    return ms < 250.0f ? 250u : ms > 1000.0f ? 1000u : (uint32_t)ms;
}
static uint32_t ln_want(void) { return hq_pend ? hq_want : ln_held(); }
static void ln_hold_apply(uint32_t w)                   /* (the audio loop's too: on the beat, straight to the delay) */
{
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        ln_hold[i] = (uint8_t)((w >> i) & 1u);
        if (!ln_hold[i]) ln_burn[i] = 0;
        E.delay.p.l[i].hold = ln_hold[i]; E.delay.p.l[i].burn = ln_burn[i];
    }
}
/* HOLD/REV's value for line l: NORMAL, REVERSE, HOLD, HOLD+R, BURN, BURN+R */
static uint8_t ln_play(uint32_t l) { return (uint8_t)(ln_rev[l] | (ln_hold[l] ? (ln_burn[l] ? 4u : 2u) : 0u)); }
static uint32_t ln_shown = 99u, ln_sync_shown, route_shown = 99u;
static uint32_t ln_mode_of(uint32_t l)                  /* what line l's TIME is: SYNC's three, or a held line's SPEED */
{
    return ln_hold[l] && sw_kv[K_CHARACTER] != DC_DIGITAL ? LM_SPEED : ln_sync[l];
}
static uint8_t ln_fold[4];                              /* SYNCED halved this many times to fit */
static float ln_ms_of(uint32_t v) { return 20.0f * fm_exp2f((float)v * (1.0f / 16.0f)); }   /* FREE's steps */
static float ln_max_s(uint32_t i) { return (float)(E.delay.ln[i].len - 8) / DR; }
static uint8_t ln_ms_max(uint32_t i)                    /* FREE's top step for line i */
{
    uint32_t v = 0;
    while (v < 250u && ln_ms_of(v + 1u) <= 1000.0f * ln_max_s(i)) v++;
    return (uint8_t)v;
}
static uint8_t ln_div_of(float s16)                     /* the division nearest a time in 16ths */
{
    uint32_t i, b = 0;
    for (i = 1; i < DIVS; i++) if (fm_fabsf(DIV16[i] - s16) < fm_fabsf(DIV16[b] - s16)) b = i;
    return (uint8_t)b;
}
static int sw_spare(uint32_t k)                         /* an empty place on a page: nothing drawn, nothing kept (a setting takes it later) */
{
    return k == K_DT_SPARE1 || k == K_DT_SPARE2 || k == K_MD_SPARE1 || k == K_MD_SPARE2;
}
static int sw_no_macro(uint32_t k)
{
    return k == K_CHORD || k == K_ENGINE || k == K_DR_BANK || k == K_DR_THROW || (k >= K_EU_HATS && k <= K_DR_FILL) || k == K_SNARE || k == K_KICK || k == K_PERC || k == K_BS_GRID || k == K_BS_OCT || k == K_PD_OCT || k == K_BS_FOLLOW || k == K_BS_PEDAL || k == K_KMODE || k == K_CHOKE || (k >= K_LINE && k <= K_LON_D) || k == K_TEMPO || k == K_PATTERN ||
           (k >= K_LP_BARS && k <= K_ST_VEL && k != K_LP_SHIFT) || k == K_BS_MODE || (k >= K_BT_STEP && k <= K_BT_FEEL) || (k >= K_RT_REELS && k <= K_RT_VOICES) || k >= K_FD_SLOT || sw_spare(k);   /* (an empty place: no setting) */
}

/* events from the main loop to the audio interrupt (one writer, one reader) */
enum { EV_STAB, EV_RELEASE, EV_THROW, EV_PURGE, EV_RETUNE, EV_PAD_OFF, EV_BASS, EV_PAD_NOTES };
static volatile uint16_t ev_q[16];
static volatile uint32_t ev_w, ev_r;
static void ev_put(uint32_t type, uint32_t arg)
{
    if (ev_w - ev_r < 16u) { ev_q[ev_w & 15u] = (uint16_t)(type << 8 | arg); ev_w++; }
}

static volatile uint32_t sw_restart;                   /* PLAY pressed: the audio starts the bar at its top */
static volatile uint32_t sw_groove, sw_root = 48u;     /* PLAY: the groove (PATTERN) at 110 BPM on the last root played */
static int sw_live(void) { return !sw_groove || knob[K_PATTERN] == PAT_HAND; }   /* keys and MIDI notes stab (stopped, or HAND) */
static uint32_t sw_rev;
static volatile uint8_t sw_cc_knob[K_COUNT];            /* the audio's CCs for the main loop: value + 1 */
/* FADERS: each slot links a CC (any channel; 0xFF none) to a setting. Power-on: the 16n's CCs 32-47 on sixteen
 * settings. MIDI LEARN: hold SAVE, move a controller: its CC goes to the setting last turned (else the page's first) */
static volatile uint8_t fd_cc[FD_SLOTS] = {32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static volatile uint8_t fd_tgt[FD_SLOTS] = {K_FEEDBACK, K_SEND, K_ECHO_TONE, K_FB_RESO, K_FB_DRIVE, K_CUTOFF, K_RESO,
    K_ENV_AMT, K_DRIVE, K_GRIT, K_ATTACK, K_RELEASE, K_LFO_DEPTH, K_REVERB, K_CHORUS, K_SWING};
static volatile uint32_t fd_n, fd_last;                 /* CCs in (a count), the last: CC << 8 | value */
static uint32_t fd_shown = 99u;
static volatile uint8_t sw_cc_hold, sw_cc_rev, sw_cc_line[4], sw_cc_mute[2];          /* 1 off, 2 on (main loop takes them) */
static volatile uint32_t sw_sync;                       /* the clock followed: 0 none, 1 USB, 2 TRS */

static float sw_time(float v) { return 0.001f * fm_exp2f(0.25f * v); }   /* 1 ms .. 4 s */
static float sw_k20(uint32_t k) { return 0.05f * sw_kf[k]; }
static const char *const DR_BANK_NAME[4] = {"OFF", "DUB", "REGGAE", "TECHNO"};
/* BANK as the knob steps through it: OFF, TECHNO, DUB, REGGAE. The value stays the bank (presets keep it), only the order turns */
static const uint8_t DR_BANK_AT[4] = {0, 2, 3, 1}, DR_BANK_OF[4] = {0, 3, 1, 2};
static float sw_in_cut_hz(uint32_t k) { return 25.0f * fm_exp2f(0.3f * (float)k); }   /* USB IN's LOW CUT: 31 Hz .. 1.6 kHz */
static const char *const SN_NAME[SN_TYPES] = {"BLOCK", "WOOD", "CLAVE", "STICK", "RIM", "SNARE"};   /* KIT: SNARE's sounds */
static const char *const KK_NAME[KK_TYPES] = {"THUMP", "SOFT", "DUB", "PUNCH", "DRIVEN", "HARD"};   /* KICK's */
static const char *const PC_NAME[PC_TYPES] = {"TICK", "WOOD", "LOW", "TOM", "SHAKER"};               /* PERC's */
static int8_t sw_octv;                                 /* OCT- / OCT+: every note -1 .. +1 octave (not kept in presets) */
static int8_t pd_octv;                                 /* (sw_octv as the chord last took it: the pad leaves it out) */
static volatile uint32_t sw_own;                        /* KEYS MODE NOTES: white keys held (bit j = white key j) */
static int sw_transpose(void) { return (int)sw_kv[K_TRANSPOSE] - 12 + 12 * (int)sw_octv; }

/* the knobs' values into the engine's parameters (main loop; each a single word, so the interrupt sees old or new) */
static int16_t wt_cyc[WT_LEN] REC_POOL;                 /* WAVE: the table's cycles (wt_build) */
static float wt_tmp[256] REC_POOL;
static int8_t sw_trim;                                  /* the synth's level, half dB steps: DICE sets it to match a roll; presets keep it, INIT clears it */
static uint32_t wt_made = 99u;
/* MIXER's BASS and PAD are BASS LEVEL and PAD LEVEL again: whichever was moved since last time (a knob, a CC, a macro,
 * a preset) the other takes; not kept in a preset themselves (K_ID 0) */
static void sw_apply(void)
{
    ChordParams *c = &E.chord.p;
    DelayParams *d = &E.delay.p;
    uint8_t *kv = sw_kv;
    uint32_t i, r, eng = knob[K_ENGINE];
    float fb;
    if (eng != sw_engine_shown) {                       /* VOICE's four: the engine's own */
        sw_engine_shown = eng;
        for (i = 0; i < 4u; i++) { knob[K_V1 + i] = vknob[eng][i]; K_MAX[K_V1 + i] = V_MAX[eng][i]; }
        knob[K_DRIVE] = edrive[eng];
    }
    for (i = 0; i < 4u; i++) vknob[eng][i] = knob[K_V1 + i];
    edrive[eng] = knob[K_DRIVE];
    for (i = 0; i < K_COUNT; i++) {
        int32_t v = (int32_t)knob[i] + (sw_no_macro(i) ? 0 : mc_offset(i));
        kv[i] = (uint8_t)(v < 0 ? 0 : v > (int32_t)K_MAX[i] ? (int32_t)K_MAX[i] : v);
        sw_kf[i] = (float)kv[i] + (kv[i] < K_MAX[i] && sw_is_fine(i) ? 0.125f * (float)knob_f[i] : 0.0f);
    }
    for (i = 0; i < 2u; i++) {   /* a macro moves RATE within its side: free or synced (LFO, LFO 2) */
        uint32_t k = i ? K_L2_RATE : K_LFO_RATE;
        uint32_t lo = knob[k] > SW_LFO_FREE ? SW_LFO_FREE + 1u : 0u, hi = lo ? K_MAX[k] : SW_LFO_FREE;
        float len;
        kv[k] = (uint8_t)(kv[k] < lo ? lo : kv[k] > hi ? hi : kv[k]);
        len = lo ? LFO16[kv[k] - SW_LFO_FREE - 1u] : 0.0f;
        if (i) sw_lfo2_len = len; else sw_lfo_len = len;
        if (lo) sw_kf[k] = (float)kv[k];
    }
    if (knob[K_ROUTE] != route_shown) {                 /* a route turned to: its times */
        route_shown = knob[K_ROUTE];
        for (i = 0; i < 4u; i++) ln_div[i] = ln_div_of(ROUTE_LINES[route_shown][i][0]);
        ln_shown = 99u;
    }
    {   /* TIME's knobs: the line LINE picks */
        uint32_t l = knob[K_LINE] & 3u;
        if (l != ln_shown) {
            ln_shown = l;
            K_MAX[K_LSYNC] = l ? LS_A : LS_TEMPO;
            knob[K_LSYNC] = ln_sync[l]; knob[K_LREV] = ln_play(l);
            ln_play_shown = knob[K_LREV]; ln_sync_shown = 99u;
        }
        if (knob[K_LREV] != ln_play_shown) {
            ln_rev[l] = knob[K_LREV] & 1u; ln_hold[l] = knob[K_LREV] >= 2u; ln_burn[l] = knob[K_LREV] >= 4u;
        }
        knob[K_LREV] = ln_play(l);                      /* (the HOLD key may have moved it) */
        ln_play_shown = knob[K_LREV];
        if (knob[K_LSYNC] != ln_sync_shown) {
            if (ln_sync_shown == 1u && !knob[K_LSYNC]) {    /* to FREE: from where SYNCED had it */
                float ms = 1000.0f * DIV16[ln_div[l]] * sw_step_s, m = 0.0f;
                uint8_t v = 0, top = ln_ms_max(l);
                while (v < top && ln_ms_of(v + 1u) <= ms) v++;
                m = ln_ms_of(v);
                if (v < top && ln_ms_of(v + 1u) - ms < ms - m) v++;
                ln_ms[l] = v;
            }
            if (ln_sync_shown != 99u && knob[K_LSYNC] == LS_A) {    /* to LINE A: the ratio nearest what it had */
                float q = d->l[l].time / d->l[0].time;
                ln_ratio[l] = 0;
                for (i = 1; i < RATIOS; i++)
                    if (fm_fabsf(fm_log2f(RATIO[i] / q)) < fm_fabsf(fm_log2f(RATIO[ln_ratio[l]] / q))) ln_ratio[l] = (uint8_t)i;
            }
            ln_sync[l] = knob[K_LSYNC]; ln_sync_shown = ln_sync[l];
            ln_mode = 99u;
        }
        {   /* TIME's knob: what SYNC makes it, or a held line's SPEED */
            uint32_t m = ln_mode_of(l);
            uint8_t *at = m == LM_SPEED ? &ln_speed[l] : m == LS_A ? &ln_ratio[l] : m == LS_TEMPO ? &ln_div[l] : &ln_ms[l];
            if (m != ln_mode) {
                ln_mode = m;
                K_MAX[K_LTIME] = m == LM_SPEED ? (uint8_t)(SPEEDS - 1u) : m == LS_A ? (uint8_t)(RATIOS - 1u) : m == LS_TEMPO ? (uint8_t)(DIVS - 1) : ln_ms_max(l);
                knob[K_LTIME] = *at;
            }
            *at = knob[K_LTIME];
        }
    }
    r = kv[K_ROUTE];
    fb = 0.02f * sw_kf[K_FEEDBACK];
    for (i = 0; i < 4u; i++) {
        float t, top = ln_max_s(i);
        uint8_t f = 0;
        if (ln_sync[i]) {
            t = ln_sync[i] == LS_A ? RATIO[ln_ratio[i]] * d->l[0].time : DIV16[ln_div[i]] * sw_step_s;
            while (t > top && f < 4u) { t *= 0.5f; f++; }
        } else t = 0.001f * ln_ms_of(ln_ms[i]);
        ln_fold[i] = f;
        d->l[i].time = t;
        d->l[i].level = knob[K_LON_A + i] ? ROUTE_LINES[r][i][1] : 0.0f;   /* LINES: muted, the loop runs on */
        d->l[i].pan = ROUTE_LINES[r][i][2];
        d->l[i].fb = r == DM_CASCADE ? fb * (0.5f + 0.15f * (float)i) : fb;
        if (!ln_hold[i]) ln_speed[i] = SPEED_1;             /* (the next HOLD starts as the line plays) */
        d->l[i].speed = ln_speed[i] == SPEED_1 ? 1.0f : fm_exp2f((1.0f / 12.0f) * (float)SPEED_ST[ln_speed[i] % SPEEDS]);
        d->l[i].hold = ln_hold[i];
        if (br_on) {                                    /* BRAKE: caught, slowing; heard to the last fifth, then gone */
            d->l[i].hold = 1;
            d->l[i].speed *= fm_maxf(br_b, 0.02f);
            d->l[i].level *= sw_kv[K_CHARACTER] == DC_DIGITAL ? br_b : fm_minf(1.0f, br_b * 5.0f);
        }
        if (!ln_hold[i]) ln_burn[i] = 0;                /* (let go: the next HOLD starts plain) */
        d->l[i].burn = ln_burn[i];
        d->l[i].rev = (int)(sw_rev || ln_rev[i]);
    }
    d->mode = r == RT_PINGPONG ? DM_DUAL : r == RT_ADRIFT ? DM_ADRIFT : (int)r;   /* PING-PONG: DUAL's A-B pair alone */
    E.m.send = 0.02f * sw_kf[K_SEND];
    d->cutoff = 200.0f * fm_exp2f(0.125f * sw_kf[K_ECHO_TONE]);
    d->fmode = kv[K_FB_FILTER]; d->reso = sw_k20(K_FB_RESO); d->drive = sw_k20(K_FB_DRIVE);
    d->character = kv[K_CHARACTER];
    d->crush = sw_k20(K_CRUSH); d->fold = sw_k20(K_FOLD); d->halo = sw_k20(K_HALO);
    E.spring.amt = sw_k20(K_SPRING);                    /* SPRING: how big THROW TO SPRING's splash is (0: none) */
    d->tape = sw_k20(K_WOBBLE); d->flutter = sw_k20(K_FLUTTER); d->age = sw_k20(K_AGE); d->dropout = sw_k20(K_DROPOUT);
    E.tape.p.drive = sw_k20(K_SATURATE);                /* (the whole mix's tape: 0.5 as it always was, at 10) */
    E.tape.p.crackle = sw_k20(K_SF_CRACKLE); E.tape.p.hiss = sw_k20(K_SF_HISS);   /* SURFACE: over everything */
    E.tape.p.wow = sw_k20(K_SF_WARP); E.tape.p.flutter = sw_k20(K_SF_JITTER);
    c->type = kv[K_CHORD]; c->engine = (int)eng; c->spread = kv[K_SPREAD]; c->inversion = kv[K_INVERSION];
    K_MAX[K_NOTES] = (uint8_t)(NOTES_MAX[eng] - 1u);
    if (knob[K_NOTES] > K_MAX[K_NOTES]) knob[K_NOTES] = K_MAX[K_NOTES];
    c->own = kv[K_KMODE] ? sw_own : 0u;                 /* KEYS MODE NOTES: the held voicing */
    c->scale = kv[K_SCALE]; c->key = kv[K_KEY]; c->notes = 1 + (int)(kv[K_NOTES] > K_MAX[K_NOTES] ? K_MAX[K_NOTES] : kv[K_NOTES]);
    c->stack = 2 + kv[K_STACK];
    c->transpose = sw_transpose();                      /* KEYS: TRANSPOSE and OCTAVE (OCT- / OCT+) on every note */
    pd_octv = sw_octv;                                  /* (the OCT buttons' part of it, taken off the pad's notes again) */
    c->glide = 0.01f * fm_exp2f(0.25f * sw_kf[K_GLIDE]) * 0.5f;   /* 5 ms .. 320 ms (power-on 4: 10 ms, as before) */
    c->choke = kv[K_CHOKE];
    E.bass.level = 0.002f * sw_kf[K_BS_LEVEL] * (1.0f + 0.06f * fm_maxf(0.0f, sw_kf[K_BS_LEVEL] - 10.0f));   /* BASS: LEVEL (0: off); 10 up a little steeper: +4 dB at 20 */
    E.bass.tone = 0.05f * sw_kf[K_BS_TONE];             /* BASS 2: TONE */
    E.bass.kg = 1.0f - fm_expf(-1.0f / (0.012f * fm_exp2f(0.235f * sw_kf[K_BS_SLIDE]) * SR));   /* BASS 3: SLIDE, 12 ms .. ~300 ms */
    {   /* MIXER: STABS and DRUMS, 16 as Soft Wax has always been, (k / 16)^2: 0 silent, 20 about +4 dB */
        float dg = sw_kf[K_MX_DRUM] / 16.0f;
        E.drums.level = 0.4f * dg * dg;
    }
    E.pad.level = 0.05f * sw_kf[K_PD_LEVEL];            /* PAD: LEVEL (0: off), OCTAVE (-2 .. +2), PITCH (a fifth down .. up), TONE */
    E.pad.shift = 12.0f * ((float)(kv[K_PD_OCT] > 4u ? 4u : kv[K_PD_OCT]) - 2.0f);   /* (OCTAVE glides; PITCH moves its notes: pd_notes) */
    if (kv[K_PD_PITCH] != pd_pitch_was) { pd_pitch_was = kv[K_PD_PITCH]; ev_put(EV_RETUNE, 0); }   /* (sounding: its notes moved now) */
    E.pad.swell = pd_swell_s(kv[K_PD_SWELL]);
    E.pad.move = 0.05f * sw_kf[K_PD_MOVE]; E.pad.duck = 0.05f * sw_kf[K_PD_DUCK];
    E.pad.tone = 0.05f * sw_kf[K_PD_TONE];
    E.reels->sound = (int)kv[K_RT_SOUND]; E.reels->cap = 8 + 4 * (int)kv[K_RT_VOICES];   /* LOAD TEST */
    if ((int)kv[K_PD_NOTES] + 1 != E.pad.max) { E.pad.max = (int)kv[K_PD_NOTES] + 1; ev_put(EV_PAD_NOTES, 0); }   /* PAD NOTES: 1 .. 4 (picked: root, fifth, the lowest) */
    E.pad.keep_len = (int)(32.0f * sw_step_s * SR);     /* (it lets go two bars after the last stab) */
    E.pad.track = mp_out(kv[K_MP_PAD]);                /* (PAD OUT MIDI or BOTH: the chord followed at LEVEL OFF too) */
    if (!mp_own(kv[K_MP_PAD])) E.pad.level = 0.0f;     /* (MIDI alone: Soft Wax's pad silent, its notes still out) */
    E.in_send = 0.05f * sw_kf[K_IN_SEND];               /* USB IN: into the echoes, the reverb; the low cut (0: none) */
    E.in_rev = 0.05f * sw_kf[K_IN_REV];
    E.in_hp = kv[K_IN_CUT] ? onepole(sw_in_cut_hz(kv[K_IN_CUT]), SR) : 0.0f;
    E.drums.sn = (int)kv[K_SNARE]; E.drums.kk = (int)kv[K_KICK]; E.drums.pc = (int)kv[K_PERC];   /* KIT: SNARE's, KICK's, PERC's sounds */
    {   /* the drums: KIT (each sound's shape: 10 as it was made; down tighter, higher, up deeper, longer) and MIX */
        static const float DEC[DR_N] = {0.42f, 0.18f, 0.053f, 0.12f};   /* decays at 10 (s) */
        for (i = 0; i < DR_N; i++) {
            float sh = i == DR_HATS ? sw_kf[K_HATS] - 10.0f : 0.0f;   /* (KICK, SNARE, PERC: a choice of sounds, each as made) */
            E.drums.p[i].tune = -0.8f * sh;
            E.drums.p[i].decay = DEC[i] * fm_exp2f(0.18f * sh);
            E.drums.p[i].level = 0.05f * (float)kv[K_KICK_LVL + i];
            E.drums.send[i] = i == DR_KICK ? 0.0f : sw_k20(K_SN_SEND + i - 1u);   /* SENDS: into the echoes (the kick: none) */
        }
    }
    {   /* the chord's notes changed: the sounding chord glides to them (chord_retune) */
        static uint32_t was = 0xFFFFFFFFu;
        uint32_t now = kv[K_CHORD] | kv[K_SPREAD] << 4 | kv[K_INVERSION] << 6 | kv[K_SCALE] << 9 | kv[K_KEY] << 13 |
                       kv[K_NOTES] << 17 | kv[K_STACK] << 20 | kv[K_TRANSPOSE] << 23 | (uint32_t)(sw_octv + 1) << 28;
        if (now != was) { if (was != 0xFFFFFFFFu) ev_put(EV_RETUNE, 0); was = now; }
    }
    if (eng != ENG_VA) { c->detune = (float)vknob[ENG_VA][1]; c->sub = 0.05f * (float)vknob[ENG_VA][2]; }   /* (VA's, for all) */
    if (eng == ENG_VA) {
        c->wave = kv[K_V1]; c->detune = sw_kf[K_V2]; c->sub = sw_k20(K_V3); c->pw = 0.05f * (sw_kf[K_V4] + 1.0f);
    } else if (eng == ENG_FM) {
        c->ratio = FM_RATIO[kv[K_V1] & 7u]; c->index = 0.25f * sw_kf[K_V2];
        c->idecay = 0.01f * fm_exp2f(0.125f * sw_kf[K_V3]); c->fmfb = sw_k20(K_V4);
    } else if (eng == ENG_PHASE) {
        c->pwave = kv[K_V1]; c->bend = sw_k20(K_V2); c->idecay = 0.01f * fm_exp2f(0.125f * sw_kf[K_V3]); c->detune = sw_kf[K_V4];
    } else if (eng == ENG_WAVE) {
        c->wpos = sw_k20(K_V2); c->wmotion = sw_k20(K_V3); c->detune = sw_kf[K_V4];
        if (kv[K_V1] != wt_made || !c->wt) {               /* TABLE turned: its cycles made (a few ms, here in the main loop) */
            c->wt = 0;
            wt_build(wt_cyc, wt_tmp, kv[K_V1]);
            wt_made = kv[K_V1]; c->wtable = kv[K_V1]; c->wt = wt_cyc;
        }
    } else if (eng == ENG_RESON) {
        c->mat = sw_kf[K_V1] * (1.0f / 30.0f); c->bright = sw_k20(K_V2); c->ring = 0.15f * fm_exp2f(sw_kf[K_V3] * (1.0f / 6.3f)); c->strike = sw_k20(K_V4);
    } else {
        c->bar[0] = 0.125f * sw_kf[K_V1]; c->bar[1] = 0.125f * sw_kf[K_V2];
        c->bar[2] = 0.125f * sw_kf[K_V3]; c->perc = 0.125f * sw_kf[K_V4];
    }
    c->cutoff = 100.0f * fm_exp2f(0.125f * sw_kf[K_CUTOFF]);
    c->reso = sw_k20(K_RESO); c->fenv = 0.1f * sw_kf[K_ENV_AMT];
    c->ftype = kv[K_FTYPE] <= 1u ? FT_LP : kv[K_FTYPE] == 2u ? FT_BP : FT_HP;
    c->poles = kv[K_FTYPE] == 0u ? 4 : 2;
    c->fa = sw_time(sw_kf[K_FATTACK]); c->fd = sw_time(sw_kf[K_FDECAY]); c->fs = sw_k20(K_FSUSTAIN); c->fr = sw_time(sw_kf[K_FRELEASE]);
    c->a = sw_time(sw_kf[K_ATTACK]); c->d = sw_time(sw_kf[K_DECAY]); c->s = sw_k20(K_SUSTAIN); c->r = sw_time(sw_kf[K_RELEASE]);
    c->level = sw_trim ? 0.85f * fm_exp2f((float)sw_trim * (0.5f / 6.0206f)) : 0.85f;   /* (sw_preset's 0.85, DICE's trim on it) */
    { float st = sw_kf[K_MX_STAB] / 16.0f; c->level *= st * st; }   /* MIXER: STABS */
    c->lfo_rate = 0.05f * fm_exp2f(fm_minf(sw_kf[K_LFO_RATE], (float)SW_LFO_FREE) * (1.0f / 6.0f)); c->lfo_depth = sw_k20(K_LFO_DEPTH);
    c->lfo_dest = kv[K_LFO_DEST]; c->drive = sw_k20(K_DRIVE);
    c->lfo2_rate = 0.05f * fm_exp2f(fm_minf(sw_kf[K_L2_RATE], (float)SW_LFO_FREE) * (1.0f / 6.0f)); c->lfo2_depth = sw_k20(K_L2_DEPTH);
    c->lfo2_dest = kv[K_L2_DEST]; c->lfo2_shape = kv[K_L2_SHAPE];
    c->lfo_shape = kv[K_LFO_SHAPE];                     /* (LFO: its SHAPE, as LFO 2's: SMOOTH first, as it always was) */
    E.m.rv_level = 0.06f * sw_kf[K_REVERB];
    E.fb_top = 0.02f * (float)K_MAX[K_FEEDBACK];        /* (an LFO on FEEDBACK: no further than the knob goes) */
    E.reverb.p.decay = 0.5f * fm_exp2f(0.1f * sw_kf[K_REV_DECAY]);
    E.spring.decay = clampf(1.25f * E.reverb.p.decay, 1.0f, 8.0f);   /* SPRING rings a little longer than the reverb */
    E.chorus.p.mix = sw_k20(K_CHORUS); c->grit = sw_k20(K_GRIT);
}

/* the sound at power-on: the PC's "dark basic" scene (09), without its hiss and crackle (what the knobs don't set);
 * FM is its stab (ratio 2, a quick index), not the bell */
static void sw_preset(void)
{
    ChordParams *c = &E.chord.p;
    c->level = 0.85f; c->keytrack = 0.2f; c->width = 0.4f;
    c->isus = 0.15f;
    E.chorus.p.rate = 0.25f;
    E.delay.p.hp = 220.0f;
    E.reverb.p.type = RV_HALL; E.reverb.p.size = 0.7f; E.reverb.p.damp = 2500.0f;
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
/* KEYS MODE NOTES: the white keys are the SCALE's notes from KEY's tonic (white key 0, the F, is the tonic); the keys held
 * together are the voicing (chord_notes' own), kept after they're let go for the groove's stabs, until a new hand */
static uint32_t sw_white(uint32_t k) { uint32_t i, w = 0; for (i = 0; i < k; i++) w += !sw_key_black(i); return w; }
static uint32_t sw_white_mask(void) { uint32_t i, m = 0; for (i = 0; i < 27u; i++) if (!sw_key_black(i)) m |= 1u << i; return m; }
#define SW_BTN_PLAY 12u                                  /* PLAY's matrix id (Tessera's panel default) */
#define SW_BTN_TAP 13u                                   /* REC's: TAP, the tempo */

/* the page buttons (matrix ids, Tessera's panel default): each opens its pages; pressed again, its next page. Back to
 * a button: the page it last showed. Its LED is lit while one of its pages shows. SAVE, tapped: PRESETS, and back */
#define PB_COUNT 9u
enum { PG_DUB, PG_MIXER, PG_TIME, PG_LINES, PG_DELAY, PG_CHORD, PG_SCALE, PG_KEYS, PG_ANSWER, PG_PAD, PG_PAD2, PG_RTEST, PG_BASS, PG_BASS2, PG_BASS3, PG_BSTEPS, PG_VOICE, PG_FILTER, PG_DIRT, PG_FENV, PG_SHAPE, PG_MOVE, PG_MOVE2, PG_SPACE, PG_TAPE, PG_COLOUR,
       PG_GROOVE, PG_LOOP, PG_STEPS, PG_DRUMS, PG_KIT, PG_DMIX, PG_DSEND, PG_DVARY, PG_USBIN, PG_FADERS, PG_MIDIOUT, PG_SURFACE, PG_PARTS, PG_LANES, PG_PRESETS, PG_PERFORM, PG_ABOUT };     /* (PERFORM, ABOUT: past K_COUNT, no settings of their own) */
static const uint8_t PB_ID[PB_COUNT] = {2, 6, 8, 3, 10, 4, 5, 7, 11};  /* FX EDIT HOME SEL ARP ENV LFO GLO SEQ */
static const uint8_t PB_LIST[PB_COUNT][7] = {          /* its pages, 0xFF ends (seven: none). HOME: DUB, the riding page;
                                                         * FX the echoes, the mix, SURFACE; EDIT the chord's sound; SEL the notes;
                                                         * ARP the drums; ENV the envelopes and the LFOs; LFO the bass; GLO the
                                                         * device's; SEQ the groove and the loop (Theo's layout, tidied: each
                                                         * part a button, 2026-12-20) */
    {PG_DELAY, PG_TIME, PG_LINES, PG_TAPE, PG_COLOUR, PG_SPACE, PG_SURFACE}, {PG_VOICE, PG_FILTER, PG_DIRT, 0xFF}, {PG_DUB, PG_MIXER, 0xFF},
    {PG_CHORD, PG_SCALE, PG_KEYS, PG_ANSWER, PG_PAD, PG_PAD2, PG_RTEST}, {PG_DRUMS, PG_KIT, PG_DMIX, PG_DSEND, PG_DVARY, 0xFF}, {PG_SHAPE, PG_FENV, PG_MOVE, PG_MOVE2, 0xFF},
    {PG_BASS, PG_BASS2, PG_BASS3, PG_BSTEPS, 0xFF}, {PG_PERFORM, PG_FADERS, PG_USBIN, PG_MIDIOUT, PG_PARTS, PG_LANES, PG_ABOUT}, {PG_GROOVE, PG_LOOP, PG_STEPS, 0xFF}};
static uint8_t pb_last[PB_COUNT] = {PG_DELAY, PG_VOICE, PG_DUB, PG_CHORD, PG_DRUMS, PG_SHAPE, PG_BASS, PG_PERFORM,
                                    PG_GROOVE};
static uint32_t pb_at(uint32_t b, uint32_t pg)          /* where page pg is in button b's list + 1; 0: not there */
{
    uint32_t j;
    for (j = 0; j < 7u && PB_LIST[b][j] != 0xFF; j++) if (PB_LIST[b][j] == pg) return j + 1u;
    return 0;
}
/* SELECT: among the pages of the button the page is under (FX's seven, EDIT's three ..), stopping at either end; it
 * never leaves for another button's pages (Theo: turned on, it jumped into the next menu). A page under no button
 * (PRESETS) stays */
static uint32_t sel_move(uint32_t pg, int32_t st)
{
    uint32_t b, at = 0, n = 0;
    int32_t to;
    for (b = 0; b < PB_COUNT && !(at = pb_at(b, pg)); b++) {}
    if (!at) return pg;
    while (n < 7u && PB_LIST[b][n] != 0xFF) n++;
    to = (int32_t)at - 1 + st;
    return PB_LIST[b][to < 0 ? 0 : to >= (int32_t)n ? (int32_t)n - 1 : to];
}
#define SW_BTN_HOME 8u
#define SW_BTN_LOOK 7u                                   /* GLO, SAVE held: the next look (HOME before: too close to SAVE) */
#define SW_BTN_SAVE 9u                                   /* tapped: PRESETS; held: TAP, FINE, INIT, UNDO, DAY, MIDI LEARN, HOLD now */
#define SW_BTN_SEQ 11u                                   /* GROOVE, LOOP, STEPS (the BASS pages: LFO) */
static uint32_t sw_step;                                /* (the audio's 16th, defined with the bar's clock) */
#define SW_BTN_OCTDN 0u                                  /* OCT- and OCT+: the keys' roots an octave down, up */
#define SW_BTN_OCTUP 1u
#define sw_oct ((int32_t)sw_octv)                       /* OCT- / OCT+, -1 .. 1 */
static uint32_t rec_key_at = LP_MAX;                    /* REC: the place the held key was cut at */
/* BASS STEPS' editing: REC armed on a BASS page records the bass; the key held, the place it went to; STEP's place
 * shown; MODE as last seen (turned to STEPS with nothing placed: the made line copied in, to start from) */
static uint32_t bt_arm, bt_key, bt_key_at = 64u, bt_shown = 999u, bt_mode_seen, bt_ask_ms, bt_cleared_ms;   /* (ask, cleared: MODE's CLEAR) */
static float bt_key_pos;
static volatile uint32_t bt_skip = 0xFFu;               /* a place just recorded (heard as played): not again this pass */
static int sw_bass_page(void);
static void bt_key_down(uint32_t i);
static int bt_play_note_v(uint32_t v);
static float rec_key_pos;                               /* (where in the loop it went down, 16ths) */
static uint32_t sw_bars;                                /* (the bar count, defined with the bar's clock) */
static volatile uint32_t sw_q8;
static uint32_t sw_step_now(void);

/* TAP (REC): the tempo from the last taps' average (up to four gaps; a gap over 2 s starts again), 40-240 BPM.
 * Not while a MIDI clock is followed: the clock sets it */
static uint32_t tap_ms, tap_on, tap_k, tap_at, tap_gap[4];   /* last tap; a run started; gaps held; next place */
static void sw_tap(void)
{
    uint32_t now = fm1_ms, g = now - tap_ms, i, sum = 0;
    tap_ms = now;
    if (!tap_on || g > 2000u) { tap_on = 1u; tap_k = 0; tap_at = 0; return; }
    tap_gap[tap_at] = g; tap_at = (tap_at + 1u) & 3u;
    if (tap_k < 4u) tap_k++;
    for (i = 0; i < tap_k; i++) sum += tap_gap[i];
    g = sum / tap_k;
    if (g < 250u) g = 250u;
    if (g > 1500u) g = 1500u;
    if (!sw_sync) sw_f16 = g * 44100u / 1000u * 64u;    /* a beat's frames / 4, Q8 */
}

/* ---- the platform's hooks: boot ---- */

#define SW_BLACK RGB(8, 8, 8)
#define SW_PAPER RGB(0xE8, 0xE0, 0xCC)
static uint8_t sw_day;                                  /* DAY: black on paper; else NIGHT, off-white on near black */
/* VINYL (NIGHT only): the record pressed in a colour, a third tone; its label, the needle and every word stay paper */
#define VINYLS 4u
static const uint16_t VINYL_INK[VINYLS] = {SW_PAPER, RGB(200, 78, 62), RGB(96, 170, 118), RGB(96, 146, 214)};
static const char *const VINYL_NAME[VINYLS] = {"PAPER", "OXBLOOD", "BOTTLE", "DUB BLUE"};
static uint8_t sw_vinyl;
static void sw_theme(void)
{
    ux.bg = sw_day ? SW_PAPER : SW_BLACK;
    ux.theme = ux.text = ux.ink = sw_day ? SW_BLACK : SW_PAPER;
    REC.vin = !sw_day && sw_vinyl % VINYLS ? swap16(VINYL_INK[sw_vinyl % VINYLS]) : 0u;
}
static void app_boot_settings(void) { sw_theme(); }     /* (NIGHT until the flash is read: pr_boot) */
static void app_boot_clock(uint32_t mhz) { (void)mhz; }
static void app_boot_splash(void)
{
    lcd_fill(0, 0, 240, 240, SW_PAPER);                 /* the paper, in both themes; the record is drawn on it in the main loop (boot.c) */
}
static void app_boot_state(void) { sw_engine_init(); rec_init(); }
static void app_boot_cores(void) {}
static void app_boot_start(void) {}
static void app_boot_shown(void) {}

/* ---- the main loop ---- */

static void app_loop_start(uint32_t ms) { (void)ms; }
#if MELODEE_USB_HOST
static const char *uh_said;                             /* what the host port found, in the corner 2 s */
static uint32_t uh_said_ms;
/* DEV 1 .. 4 kept over power-off (Theo: the Rytm always DEV 2): the host gives a device the port its VID:PID had in
 * this run (usb_host.c uh_mid), else a free one; presets.c keeps a hash of each port's device (sw_dev_hash), and a
 * device that comes back with a hash another port kept is swapped there (uh_port_swap), unless the device in that port
 * is the one it kept. A device in a port nobody kept: that port keeps it */
static uint32_t sw_dev_h(uint32_t id) { uint32_t h = (id * 2654435761u) >> 24; return h ? h : 1u; }
static void sw_devs(void)
{
    uint32_t p, q;
    if (!uh.on) return;
    for (p = 0; p < UH_DEVS && p < 4u; p++) {
        uint32_t h;
        if (!uh_mid[p] || uh_port_slot(p) == UH_DEVS) continue;   /* (no device there now) */
        h = sw_dev_h(uh_mid[p]);
        if (h == sw_dev_hash[p]) continue;
        for (q = 0; q < 4u && !(q != p && sw_dev_hash[q] == h); q++) {}
        if (q < 4u && !(uh_mid[q] && uh_port_slot(q) != UH_DEVS && sw_dev_h(uh_mid[q]) == sw_dev_hash[q])) { uh_port_swap(p, q); continue; }
        sw_dev_hash[p] = (uint8_t)h;                    /* (new here: this port keeps it) */
    }
}
static void app_usb_host(void)                          /* after uh_task */
{
    sw_devs();
    if (!uh.msg) return;
    uh_said = uh.msg == UH_MSG_ON ? "HOST ON" : uh.msg == UH_MSG_OFF ? "NO HOST" : uh.msg == UH_MSG_MIDI ? "MIDI OK" :
              uh.msg == UH_MSG_NOMIDI ? "NO MIDI" : uh.msg == UH_MSG_LOW ? "LOW SPD" : "LOST";
    uh_said_ms = fm1_ms ? fm1_ms : 1u;
    uh.msg = 0;
}
#endif
static void app_usb_retried(uint32_t ms) { (void)ms; }
#if MELODEE_USB_AUDIO
static void app_usb_audio_switched(void) {}
#endif
static void app_battery(int32_t b) { (void)b; }
static void app_power(uint8_t a, uint8_t c, uint8_t e) { (void)a; (void)c; (void)e; }
static uint32_t sw_master = 1024u;
static void app_master(uint32_t k10) { sw_master = k10; pn.master = (uint16_t)k10; }   /* (PANEL's MASTER: panel_link.c) */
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
 * turns (else the tempo), PLAY ---- */

static volatile uint32_t sw_cores = 1;                  /* the cores the last audio block used */
static uint32_t sw_init_ms;                             /* INIT pressed at (sw_init) */
static uint32_t un_shown, un_ms;                        /* UNDO (SAVE + OCT-) pressed at: the corner 1.5 s; un_ms 0: there was none */
static uint8_t un_redo;                                 /* 1: UNDO done, the next press is REDO */
static uint32_t dc_ms;                                  /* DICE (SAVE + THROW / REVERSE, dice.c) rolled at: the corner 1.5 s */
static uint8_t sw_mark;                                 /* SAVE + OCT+ (not on SAVE's card): the herdboy on the label, not the chord */
static uint32_t dr_hits(uint32_t bank, uint32_t step);   /* (with the drums, below) */
static void bs_show(void);                              /* (with the bass, below) */
static uint32_t sw_look_ms;                             /* SAVE + GLO pressed at: the look's name shown 1.5 s */
static uint32_t sw_turned, sw_turned_ms;                /* the knob last turned + 1, and when */
static uint32_t sw_frame_ms, sw_frames, sw_draw_ms;
/* drawn ahead: a frame takes 80-170 ms on the FM-1 (longer while a stab rings: its voices take the CPU), and reaches the
 * panel as it is drawn (the top strip half way, the bottom at the end). So the record is drawn where it will be then,
 * by the time the frames that began in this 16th of the bar took: each 16th's own (Q4, an eighth new each time) */
static uint16_t fr_q4[16];
static uint8_t fr_seen[16], fr_at;
static uint32_t rv_lead16(uint32_t ms);                 /* (with the record's turn, below) */
/* PRESETS (presets.c): the slots that hold one, the last loaded or saved, POWER ON (1: it loads), a load due at the
 * first frame; what LOAD and SAVE show, and since when */
enum { PM_NONE, PM_LOADED, PM_NOLOAD, PM_SURE, PM_SAVED, PM_FAILED, PM_LATER };   /* (LATER: saved while playing, written on stop) */
static int32_t pr_pend;                                 /* (presets.c: the slot saved while playing, waiting for a stop) */
static uint32_t pr_used, pr_wait, pr_msg, pr_msg_ms, pr_shown;
static uint8_t pr_last, pr_start = 1;
static const char *sw_knob_name(uint32_t i);
static const char *sw_knob_short(uint32_t i);
static void sw_hz(char *v, float hz)                    /* 800HZ, 2.3K, 12K: five letters at most */
{
    uint32_t h = (uint32_t)(hz + 0.5f);
    if (h < 1000u) { fmt_int(v, (int32_t)h); str_cpy(v + str_len(v), "HZ", 3); return; }
    if (h < 10000u) {
        fmt_int(v, (int32_t)(h / 1000u)); str_cpy(v + str_len(v), ".", 2);
        fmt_int(v + str_len(v), (int32_t)(h % 1000u / 100u));
    } else fmt_int(v, (int32_t)(h / 1000u));
    str_cpy(v + str_len(v), "K", 2);
}
static void ln_text(uint32_t l, char *v)                /* line l's TIME: 1/8D, A 1:2, 350MS, +7 ST */
{
    uint32_t m = ln_mode_of(l);
    if (m == LM_SPEED) {                                /* semitones from the loop as it was caught */
        int32_t st = SPEED_ST[ln_speed[l] % SPEEDS];
        if (st > 0) { v[0] = '+'; fmt_int(v + 1, st); } else fmt_int(v, st);
        str_cpy(v + str_len(v), " ST", 4);
        return;
    }
    if (m == LS_FREE) { fmt_int(v, (int32_t)(ln_ms_of(ln_ms[l]) + 0.5f)); str_cpy(v + str_len(v), "MS", 3); return; }
    str_cpy(v, m == LS_A ? RATIO_NAME[ln_ratio[l] % RATIOS] : DIV_NAME[ln_div[l] < DIVS ? ln_div[l] : DIVS - 1u], 8);
    if (ln_fold[l]) { str_cpy(v + str_len(v), "/", 2); fmt_int(v + str_len(v), 1 << ln_fold[l]); }
}
/* where a part goes, as shown: ALL, or the device in that port by its name in 8 letters (uh_name8: RYTM, DIGITONE),
 * DEV n while none is there; pre: "+" for BOTH (Soft Wax's own as well) */
static void mo_to_text(char *v, uint32_t dev, const char *pre)
{
    str_cpy(v, pre, 2);
    if (!dev) { str_cpy(v + str_len(v), "ALL", 4); return; }
#if MELODEE_USB_HOST
    {
        uint32_t s = uh_port_slot(dev - 1u);
        if (uh.on && s < UH_DEVS && uh_d[s].name[0]) { char b[9]; uh_name8(b, uh_d[s].name); if (b[0]) { str_cpy(v + str_len(v), b, 9); v[8] = 0; return; } }
    }
#endif
    str_cpy(v + str_len(v), "DEV ", 5); fmt_int(v + str_len(v), (int32_t)dev);
}
static void fmt_secs(char *v, float t)                  /* a time: "540 MS" under a second, then tenths, "2.4 S" */
{
    int32_t ms = (int32_t)(t * 1000.0f + 0.5f), d = (ms + 50) / 100;
    if (ms < 1000) { fmt_int(v, ms); str_cpy(v + str_len(v), " MS", 4); return; }
    fmt_int(v, d / 10); str_cpy(v + str_len(v), ".", 2); fmt_int(v + str_len(v), d % 10); str_cpy(v + str_len(v), " S", 3);
}
static void sw_val_text(uint32_t i, char *v)            /* a knob's value as shown */
{
    if ((i == K_BS_MOVE || i == K_BS_DENS || i == K_BS_GRID || i == K_BS_LEN) && knob[K_BS_MODE] == BM_STEPS) {
        str_cpy(v, "GEN ONLY", 9); return;              /* (BASS 2: the line made, idle while your own steps play) */
    }
    uint32_t k = sw_kv[i], eng = knob[K_ENGINE];
    const char *n = 0;
    if (i < K_COUNT && sw_spare(i)) { v[0] = 0; return; }   /* (an empty place: nothing) */
    switch (i) {
    case K_ROUTE: n = ROUTE_NAME[k]; break;
    case K_FD_SLOT: fmt_int(v, (int32_t)k + 1); return;
    case K_MO_CLOCK: n = k ? "ON" : "OFF"; break;
    case K_MO_CHORDS: if (k == MO_OFF) n = "OFF"; else { mo_to_text(v, k - 1u, ""); return; } break;
    case K_MO_CH: case K_MP_BCH: case K_MP_PCH: fmt_int(v, (int32_t)k + 1); return;
    case K_MO_LCC: if (!k) n = "OFF"; else { str_cpy(v, "CC ", 4); fmt_int(v + 3, (int32_t)k); return; } break;
    case K_MP_BASS: case K_MP_PAD: case K_MD_DRUMS:
        if (k == MP_SW) n = "REEL"; else if (k == MP_MIDI) n = "MIDI ALL"; else { mo_to_text(v, mp_dev(k), k >= MP_BOTH ? "+" : ""); return; } break;
    case K_MD_LANES:
        if (k < ML_LANES) { str_cpy(v, "GM CH ", 7); fmt_int(v + 6, (int32_t)k + 1); }
        else { str_cpy(v, "CH ", 4); fmt_int(v + 3, (int32_t)(k - ML_LANES) + 1); str_cpy(v + str_len(v), "-", 2); fmt_int(v + str_len(v), (int32_t)(k - ML_LANES) + 4); }
        return;
    case K_FD_CC: if (k > 127u) n = "OFF"; else { str_cpy(v, "CC ", 4); fmt_int(v + 3, (int32_t)k); return; } break;
    case K_FD_TGT: n = sw_knob_short(k < K_FD_SLOT ? k : 0u); break;
    case K_FD_IN:
        if (!fd_n) n = "-";
        else { fmt_int(v, (int32_t)(fd_last >> 8)); str_cpy(v + str_len(v), ":", 2); fmt_int(v + str_len(v), (int32_t)(fd_last & 127u)); return; }
        break;
    case K_PR_SLOT: if (k >= PR_SLOTS) { v[0] = (char)('A' + k - PR_SLOTS); v[1] = 0; } else fmt_int(v, (int32_t)k + 1); return;   /* (used or empty: on the label) */
    case K_PR_LOAD: case K_PR_SAVE: {
        uint32_t m = pr_msg && fm1_ms - pr_msg_ms < 1500u ? pr_msg : PM_NONE;
        if (i == K_PR_LOAD) n = m == PM_LOADED ? "LOADED" : m == PM_NOLOAD ? "FAILED" : knob[K_PR_SLOT] >= PR_SLOTS || pr_used >> knob[K_PR_SLOT] & 1u ? "TURN >" : "EMPTY";
        else if (knob[K_PR_SLOT] >= PR_SLOTS) n = "LOCKED";   /* (a built-in sound: not written) */
        else n = m == PM_SURE ? "SURE?" : m == PM_SAVED ? "SAVED" : m == PM_FAILED ? "FAILED" : m == PM_LATER || pr_pend == (int32_t)knob[K_PR_SLOT] ? "ON STOP" : "TURN >";
        break;
    }
    case K_PR_START: n = k ? "LAST" : "INIT"; break;
    case K_LP_BARS: n = LP_BARS_NAME[k % 3u]; break;
    case K_LP_QUANT: n = LP_Q_NAME[k % 3u]; break;
    case K_LP_CLEAR: if (fm1_ms - lp_ask_ms < 1500u) n = "SURE?"; else if (!lp_count()) n = "EMPTY";
                     else { fmt_int(v, (int32_t)lp_count()); str_cpy(v + str_len(v), " HITS", 6); return; } break;
    case K_ST_STEP: fmt_int(v, (int32_t)(k / 16u) + 1); str_cpy(v + str_len(v), ":", 2); fmt_int(v + str_len(v), (int32_t)(k % 16u) + 1); return;
    case K_ST_ROOT: if (!k) n = "-"; else { str_cpy(v, NOTE_NAME[(k + 35u) % 12u], 3); fmt_int(v + str_len(v), (int32_t)((k + 35u) / 12u) - 1); return; } break;
    case K_ST_LEN: {                                    /* in 16ths, as a fraction of the bar */
        uint32_t a = k + 1u, b = 16u;
        while (!(a & 1u) && b > 1u) { a >>= 1; b >>= 1; }
        if (b == 1u) { fmt_int(v, (int32_t)a); str_cpy(v + str_len(v), " BAR", 5); return; }
        fmt_int(v, (int32_t)a); str_cpy(v + str_len(v), "/", 2); fmt_int(v + str_len(v), (int32_t)b); return;
    }
    case K_DR_BANK: n = DR_BANK_NAME[k & 3u]; break;
    case K_DR_THROW: n = TH_NAME[k < TH_COUNT ? k : TH_STAB]; break;
    case K_EU_HATS: case K_EU_PERC:                     /* 0: the map's; else hits in the bar */
        if (!k) n = "MAP"; else { fmt_int(v, (int32_t)k); str_cpy(v + str_len(v), "/16", 4); return; }
        break;
    case K_DR_FILL: if (!k) n = "OFF"; break;
    case K_BS_PHRASE: n = k == 0u ? "1 BAR" : k == 1u ? "2 BARS" : "4 BARS"; break;
    case K_BS_MOVE: if (!k) n = "1 NOTE"; break;
    case K_BS_GRID: n = k == 0u ? "1/16" : k == 1u ? "1/8" : "1/4"; break;
    case K_BS_LEN: if (k >= 20u) n = "LEGATO"; break;
    case K_BS_OCT: n = k == 0u ? "-1" : k == 2u ? "+1" : "0"; break;
    case K_BS_FOLLOW: n = k == BS_PEDAL ? "PEDAL" : k == BS_BAR ? "BAR" : "ROOT"; break;
    case K_BS_PEDAL: { static const char *const PN[13] = {"KEY", "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}; n = PN[k > 12u ? 12u : k]; } break;        /* (0: the root alone; then %) */
    case K_BS_MODE: n = fm1_ms - bt_ask_ms < 1500u ? "CLEAR?" : fm1_ms - bt_cleared_ms < 1500u ? "CLEARED" : k == BM_STEPS ? "STEPS" : k > BM_STEPS ? "CLEAR" : "GEN"; break;
    case K_PD_NOTES: fmt_int(v, (int32_t)k + 1); str_cpy(v + str_len(v), k ? " NOTES" : " NOTE", 7); return;
    case K_BT_STEP: fmt_int(v, (int32_t)(k / 16u) + 1); str_cpy(v + str_len(v), ":", 2); fmt_int(v + str_len(v), (int32_t)(k % 16u) + 1); return;
    case K_BT_NOTE: if (!k) n = "-"; else {                 /* the note it plays now: from the bass's root, as it follows the chord */
        int nt = bs_note_of(0) + (int)k - BT_ROOT + 12 * ((int)(sw_kv[K_BS_OCT] > 2u ? 2u : sw_kv[K_BS_OCT]) - 1);
        nt = nt < 12 ? 12 : nt;
        str_cpy(v, NOTE_NAME[nt % 12], 3); fmt_int(v + str_len(v), nt / 12 - 1); return;
    } break;
    case K_BT_LEN: fmt_int(v, (int32_t)k + 1); str_cpy(v + str_len(v), "/16", 4); return;
    case K_BT_FEEL: { static const char *const FN[4] = {"PLAIN", "ACCENT", "SLIDE", "BOTH"}; n = FN[k & 3u]; } break;
    case K_BS_LEVEL: case K_PD_LEVEL: case K_MX_STAB: case K_MX_DRUM: if (!k) { n = "OFF"; break; } fmt_int(v, (int32_t)k); return;
    case K_PD_OCT: { static const char *const PO[5] = {"-2", "-1", "0", "+1", "+2"}; n = PO[k > 4u ? 4u : k]; } break;
    case K_PD_PITCH: n = PD_INT_NAME[k < PD_INTS ? k : PD_INT0]; break;   /* (a fifth, fourth or third either way, or none) */
    case K_RT_REELS: if (!k) n = "OFF"; break;
    case K_RT_STACK: fmt_int(v, (int32_t)k + 1); str_cpy(v + str_len(v), k ? " NOTES" : " NOTE", 7); return;
    case K_RT_SOUND: { static const char *const RN[RS_COUNT] = {"PAD", "SINE", "FM", "FILTER"}; n = RN[k < RS_COUNT ? k : 0u]; } break;
    case K_RT_VOICES: fmt_int(v, (int32_t)(8u + 4u * k)); return;
    case K_PD_RATE: { static const char *const PR[PD_RATES] = {"1 BAR", "2 BARS", "4 BARS", "8 BARS"}; n = PR[k < PD_RATES ? k : 1u]; } break;
    case K_PD_SWELL: fmt_secs(v, pd_swell_s(k)); return;
    case K_IN_CUT: if (!k) { n = "OFF"; break; } fmt_int(v, (int32_t)(sw_in_cut_hz(k) + 0.5f)); str_cpy(v + str_len(v), "HZ", 3); return;
    case K_SNARE: n = SN_NAME[k < SN_TYPES ? k : SN_RIM]; break;
    case K_KICK: n = KK_NAME[k < KK_TYPES ? k : KK_DUB]; break;
    case K_PERC: n = PC_NAME[k < PC_TYPES ? k : PC_WOOD]; break;
    case K_HATS:                                        /* TIGHT .. DEEP, 0 as made */
        if (k > 10u) v[0] = '+', fmt_int(v + 1, (int32_t)k - 10); else fmt_int(v, (int32_t)k - 10); return;
    case K_TRANSPOSE: if (k > 12u) v[0] = '+', fmt_int(v + 1, (int32_t)k - 12); else fmt_int(v, (int32_t)k - 12); return;
    case K_KMODE: n = k ? "NOTES" : "CHORDS"; break;
    case K_GLIDE: fmt_int(v, (int32_t)(E.chord.p.glide * 1000.0f + 0.5f)); str_cpy(v + str_len(v), "MS", 3); return;
    case K_CHOKE: n = k ? "ON" : "OFF"; break;
    case K_LP_SHIFT: if (k > 12u) v[0] = '+', fmt_int(v + 1, (int32_t)k - 12); else fmt_int(v, (int32_t)k - 12); return;
    case K_TEMPO: fmt_int(v, (int32_t)k + 40); str_cpy(v + str_len(v), " BPM", 5); return;
    case K_PATTERN: n = PAT_NAME[k < PATTERNS ? k : 0u]; break;
    case K_SWING: fmt_int(v, 50 + 2 * (int32_t)k); str_cpy(v + str_len(v), "%", 2); return;
    case K_GATE: n = (knob[K_PATTERN] == PAT_ONE ? GATE_ONE_NAME : GATE_NAME)[k & 3u]; break;
    case K_LINE: v[0] = (char)('A' + (k & 3u)); v[1] = 0; return;
    case K_LSYNC: n = k == LS_A ? "LINE A" : k ? "SYNCED" : "FREE"; break;
    case K_LREV: n = k == 5u ? "BURN+R" : k == 4u ? "BURN" : k == 3u ? "HOLD+R" : k == 2u ? "HOLD" : k ? "REVERSE" : "NORMAL"; break;
    case K_LON_A: case K_LON_B: case K_LON_C: case K_LON_D: n = k ? "ON" : "OFF"; break;
    case K_LTIME: ln_text(knob[K_LINE] & 3u, v); return;
    case K_FB_FILTER: n = FB_FILTER_NAME[k]; break;
    case K_CHARACTER: n = CHARACTER_NAME[k]; break;
    case K_CHORD: n = CHORD_NAME[k]; break;
    case K_ENGINE: n = ENGINE_NAME[k]; break;
    case K_SPREAD: n = SPREAD_NAME[k]; break;
    case K_SCALE: n = SCALE_NAME[k]; break;
    case K_KEY: n = NOTE_NAME[k % 12u]; break;
    case K_NOTES: fmt_int(v, (int32_t)k + 1); return;
    case K_STACK: n = STACK_NAME[k]; break;
    case K_AN_MODE: n = AN_TIME_NAME[k % AN_TIMES]; break;
    case K_AN_SPACE: fmt_int(v, (int32_t)k + 1); str_cpy(v + str_len(v), " X", 3); return;
    case K_AN_VARY: n = AN_CHANGE_NAME[k % AN_CHANGES]; break;
    case K_FTYPE: n = FTYPE_NAME[k]; break;
    case K_LFO_DEST: case K_L2_DEST: n = eng == ENG_WAVE && k == LD_INDEX ? "WT POS" : LFO_DEST_NAME[k]; break;   /* (WAVE: INDEX moves POSITION) */
    case K_LFO_SHAPE: case K_L2_SHAPE: n = LFO_SHAPE_NAME[k % 3u]; break;
    case K_ECHO_TONE: sw_hz(v, E.delay.p.cutoff); return;
    case K_CUTOFF: sw_hz(v, E.chord.p.cutoff); return;
    case K_INVERSION: fmt_int(v, (int32_t)k); return;
    case K_ENV_AMT: {
        uint32_t c = (uint32_t)(sw_kf[i] * 10.0f + 0.5f);   /* hundredths of an octave */
        fmt_int(v, (int32_t)(c / 100u)); str_cpy(v + str_len(v), ".", 2);
        if (c % 100u < 10u) str_cpy(v + str_len(v), "0", 2);
        fmt_int(v + str_len(v), (int32_t)(c % 100u)); str_cpy(v + str_len(v), "OCT", 4); return;
    }
    case K_SUSTAIN: if (eng == ENG_RESON) n = "-"; break;
    case K_FATTACK: case K_FDECAY: case K_FRELEASE: {   /* (the filter's envelope runs on every engine) */
        uint32_t ms = (uint32_t)(sw_time(sw_kf[i]) * 1000.0f + 0.5f);
        fmt_int(v, (int32_t)ms); str_cpy(v + str_len(v), "MS", 3); return;
    }
    case K_ATTACK: case K_DECAY: case K_RELEASE: {
        if (eng == ENG_RESON && i != K_ATTACK) { n = "-"; break; }   /* (it rings by itself: RING) */
        uint32_t ms = (uint32_t)(sw_time(sw_kf[i]) * 1000.0f + 0.5f);
        fmt_int(v, (int32_t)ms); str_cpy(v + str_len(v), "MS", 3); return;
    }
    case K_REV_DECAY: fmt_secs(v, E.reverb.p.decay); return;   /* (was whole seconds: several clicks looked the same, Theo 2026-12-20) */
    case K_LFO_RATE: case K_L2_RATE: {
        if (k > SW_LFO_FREE) { str_cpy(v, LFO_SYNC_NAME[k - SW_LFO_FREE - 1u], 8); return; }
        uint32_t c = (uint32_t)((i == K_L2_RATE ? E.chord.p.lfo2_rate : E.chord.p.lfo_rate) * 100.0f + 0.5f);
        fmt_int(v, (int32_t)(c / 100u)); str_cpy(v + str_len(v), ".", 2);
        if (c % 100u < 10u) str_cpy(v + str_len(v), "0", 2);
        fmt_int(v + str_len(v), (int32_t)(c % 100u)); str_cpy(v + str_len(v), "HZ", 3); return;
    }
    case K_V1: if (eng == ENG_VA) n = WAVE_NAME[k]; else if (eng == ENG_FM) n = FM_RATIO_NAME[k & 7u]; else if (eng == ENG_PHASE) n = PD_NAME[k % PD_TYPES]; else if (eng == ENG_WAVE) n = WT_NAME[k % WT_TABLES];
        else if (eng == ENG_RESON && k % 10u == 0u && !knob_f[K_V1]) n = MAT_NAME[k / 10u & 3u]; break;
    case K_V2: if (eng == ENG_VA) { fmt_int(v, (int32_t)(sw_kf[i] + 0.5f)); str_cpy(v + str_len(v), " CT", 4); return; } break;
    case K_V4: if (eng == ENG_PHASE || eng == ENG_WAVE) { fmt_int(v, (int32_t)(sw_kf[i] + 0.5f)); str_cpy(v + str_len(v), " CT", 4); return; } break;
    case K_V3: if (eng == ENG_FM || eng == ENG_PHASE) { fmt_int(v, (int32_t)(E.chord.p.idecay * 1000.0f + 0.5f)); str_cpy(v + str_len(v), "MS", 3); return; }
        if (eng == ENG_RESON) { uint32_t t = (uint32_t)(E.chord.p.ring * 10.0f + 0.5f); fmt_int(v, (int32_t)(t / 10u)); str_cpy(v + str_len(v), ".", 2); fmt_int(v + str_len(v), (int32_t)(t % 10u)); str_cpy(v + str_len(v), " S", 3); return; } break;
    default: break;
    }
    if (n) { str_cpy(v, n, 10); return; }
    if (sw_is_fine(i)) {                                /* FINE's eighths show as tenths of a % */
        uint32_t c = (uint32_t)(sw_kf[i] * 1000.0f / (float)(K_MAX[i] ? K_MAX[i] : 1u) + 0.5f);
        fmt_int(v, (int32_t)(c / 10u));
        if (c % 10u) { str_cpy(v + str_len(v), ".", 2); fmt_int(v + str_len(v), (int32_t)(c % 10u)); }
    } else fmt_int(v, (int32_t)(k * 100u / (K_MAX[i] ? K_MAX[i] : 1u)));
    str_cpy(v + str_len(v), "%", 2);
}
static const char *sw_knob_name(uint32_t i)
{
    if (i == K_LTIME && ln_mode == LM_SPEED) return "SPEED";
    if (i == K_LREV) return "HOLD/REV";
    return i >= K_V1 && i <= K_V4 ? V_NAME[knob[K_ENGINE]][i - K_V1] : K_NAME[i];
}
static const char *sw_knob_short(uint32_t i)            /* a knob's four letters (the dials' labels) */
{
    if (i == K_LTIME && ln_mode == LM_SPEED) return "SPD";
    if (i == K_LREV) return "H/R";
    return i >= K_V1 && i <= K_V4 ? V_SHORT[knob[K_ENGINE]][i - K_V1] : K_SHORT[i];
}
static void sw_knob_text(uint32_t i, char *v)           /* "FEEDBACK 60%" */
{
    str_cpy(v, sw_knob_name(i), 12);
    str_cpy(v + str_len(v), " ", 2);
    sw_val_text(i, v + str_len(v));
}
static void sw_panel_cell(char *line, uint32_t at, uint32_t i, int mark)   /* "NAME     VALUE" in 19 places from at */
{
    char v[16];
    uint32_t n;
    const char *nm = sw_knob_name(i);
    for (n = 0; n < 19u; n++) line[at + n] = ' ';
    if (mark) line[at] = '>';
    for (n = 0; nm[n] && n < 10u; n++) line[at + 1u + n] = nm[n];
    sw_val_text(i, v);
    for (n = 0; v[n] && n < 8u; n++) line[at + 11u + n] = v[n];
    line[at + 19u] = 0;
}
static void sw_dial(uint32_t j, float f)               /* a dial's stroke: 0 .. 1 of the way round (record.c) */
{
    REC.k_f[j] = (uint8_t)(250.0f * (f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f) + 0.5f);
}
static void sw_tabs(uint32_t pg)                        /* the foot: the pages of the button that has this one */
{
    uint32_t b, n = 0;
    REC.k_tab_n = 0; REC.k_tab_on = 0;
    for (b = 0; b < PB_COUNT && !REC.k_tab_n; b++)       /* the first button with this page: its pages */
        if (pb_at(b, pg))
            for (n = 0; n < 7u && PB_LIST[b][n] != 0xFF; n++) {
                str_cpy(REC.k_tabs[n], PAGE_NAME[PB_LIST[b][n]], 9);
                if (PB_LIST[b][n] == pg) REC.k_tab_on = (uint8_t)n;
                REC.k_tab_n = (uint8_t)(n + 1u);
            }
    if (!REC.k_tab_n) { str_cpy(REC.k_tabs[0], PAGE_NAME[pg], 8); REC.k_tab_n = 1; }   /* PRESETS: SAVE's alone */
}
static void sw_pct(char *v, int32_t p)                  /* +60% */
{
    v[0] = p < 0 ? '-' : '+';
    fmt_int(v + 1, p < 0 ? -p : p);
}
/* the setup pages' list, on the label grown over the inner grooves (record.c): PERFORM the macro's four moves, FADERS and
 * PRESETS the four slots round the chosen one */
#define PB_LIST_MS 200u                         /* a page button held this long: its pages on the label (was 350) */
static uint32_t pb_down, pb_list, pb_help;             /* a page button held (+ 1); its pages on the label; the knob helped with + 1 */
static uint32_t oc_used;                                /* OCT+ held and a knob turned: help, not an octave up */
static uint32_t od_used;                                /* OCT- held and a knob turned (FINE), or with SAVE (UNDO): not an octave down */
static uint32_t sv_card;                                /* SAVE held, nothing else yet: what it does with the other controls */
#include "help.c"
static int sw_is_setup(uint32_t pg) { return pg == PG_PERFORM || pg == PG_FADERS || pg == PG_PRESETS || pg == PG_TIME; }
static void sw_list_label(void)                         /* a page button held: its pages, SELECT picks (five lines, no title) */
{
    uint32_t j, n = 0, at = pb_at(pb_down - 1u, sw_page), top;
    while (n < 7u && PB_LIST[pb_down - 1u][n] != 0xFF) n++;
    at = at ? at - 1u : 0u;
    top = n <= 5u || at < 2u ? 0u : at + 3u > n ? n - 5u : at - 2u;   /* (seven, FX's: the lit one in the middle) */
    REC.b_title[0] = 0;
    for (j = 0; j < 5u; j++) str_cpy(REC.b_line[j], top + j < n ? PAGE_NAME[PB_LIST[pb_down - 1u][top + j]] : "", 12);
    REC.b_sel = (uint8_t)(at - top);
    str_cpy(REC.b_foot, "KNOBS: PAGE", 16);
}
static int32_t ab_view;                                 /* ABOUT: KNOB 1 turned: -1 the maker's mark, 0 the words, 1 the manual's code,
                                                         * then 2 .. 11 the ten ox-herding pictures (an easter egg: past the manual's code, KNOB 1
                                                         * still right; all ten, always: Theo 2026-12-19; the guide doesn't say) */
static uint8_t ox_buf[MARK_ABOUT_N * ((MARK_ABOUT_N + 7) / 8)] REC_POOL;   /* a picture unpacked (pool, not .bss: that is full) */
static int32_t ox_have = -1;
static uint32_t ox_unpack(uint32_t i)                   /* picture i (0 ..) into ox_buf; its packed bytes used */
{
    const uint8_t *p = OX_PICS + OX_AT[i], *end = OX_PICS + OX_AT[i + 1];
    uint32_t n = 0;
    while (p < end && n < sizeof ox_buf) {
        uint32_t c = *p++;
        if (c < 128u) { uint32_t k = c + 1u; while (k-- && p < end && n < sizeof ox_buf) ox_buf[n++] = *p++; }   /* c + 1 as they are */
        else { uint32_t k = 257u - c; uint8_t v = p < end ? *p++ : 0u; while (k-- && n < sizeof ox_buf) ox_buf[n++] = v; }
    }
    ox_have = (int32_t)i;
    return n;
}
static void sw_about(void)                              /* the name, the build, the load, who made it; or the code */
{
    char t[96];
    REC.h_pic = 0; REC.h_name = (uint8_t)(ab_view > 1);
    if (ab_view > 1) {                                  /* an ox-herding picture: its number and name under it */
        uint32_t i = (uint32_t)ab_view - 2u;
        if (i != 5u) { if (ox_have != (int32_t)i) (void)ox_unpack(i); REC.h_pic = ox_buf; }   /* (the sixth: the mark) */
        REC.h_title[0] = 0;
        fmt_int(REC.h_foot, (int32_t)i + 1);
        str_cpy(REC.h_foot + str_len(REC.h_foot), " ", 2);
        str_cpy(REC.h_foot + str_len(REC.h_foot), OX_NAME[i], sizeof REC.h_foot - str_len(REC.h_foot));
        return;
    }
    if (ab_view > 0) {
        str_cpy(REC.h_title, "MANUAL", sizeof REC.h_title);
        str_cpy(REC.h_foot, "KNOB 1: BACK", sizeof REC.h_foot);
        return;
    }
    if (ab_view < 0) {                                  /* the maker's mark: the herdboy riding the ox home */
        REC.h_title[0] = 0;
        str_cpy(REC.h_foot, "KNOB 1: BACK", sizeof REC.h_foot);
        return;
    }
    str_cpy(REC.h_title, "REEL", sizeof REC.h_title);
    str_cpy(t, SW_BUILD "\nLOAD ", sizeof t);
    fmt_int(t + str_len(t), (int32_t)(sw_cpu_peak_q8 * 100u >> 8));
    str_cpy(t + str_len(t), sw_cores == 2u ? "% 2 CORES" : "% 1 CORE", 12);
    str_cpy(t + str_len(t), "\nBY THEO DAINIS\nBUILT ON TESSERA\nAND MELODEE\nGPL-3.0", 56);
    help_wrap(t);
    str_cpy(REC.h_foot, "< MARK  MANUAL >", sizeof REC.h_foot);   /* (KNOB 1 either way; short enough for the foot) */
}
#include "sounds.c"
static void sw_big_label(void)
{
    uint32_t j, at = sw_page == PG_FADERS ? knob[K_FD_SLOT] : knob[K_PR_SLOT], all = sw_page == PG_FADERS ? FD_SLOTS : (uint32_t)K_MAX[K_PR_SLOT] + 1u, top;
    if (sw_page == PG_PERFORM) {
        str_cpy(REC.b_title, MACRO_NAME[mc_edit_key], 8);
        for (j = 0; j < 4u; j++) {
            str_cpy(REC.b_line[j], sw_knob_short(mc_dest[mc_edit_key][j]), 6);
            str_cpy(REC.b_line[j] + str_len(REC.b_line[j]), " ", 2);
            sw_pct(REC.b_line[j] + str_len(REC.b_line[j]), mc_depth[mc_edit_key][j]);
        }
        REC.b_sel = (uint8_t)mc_edit_slot;
        str_cpy(REC.b_foot, "HOLD KEY + TURN", 16);
        return;
    }
    if (sw_page == PG_TIME) {                           /* the four lines at once: B A 1:2, C HOLD +7 (R: backwards) */
        uint32_t w = 0;
        str_cpy(REC.b_title, "TIME", 8);
        for (j = 0; j < 4u; j++) {
            char t[16], *b = REC.b_line[j];
            uint32_t sp = ln_mode_of(j) == LM_SPEED, n;
            ln_text(j, t);
            n = str_len(t);
            if (sp) t[n - 3u] = 0;                      /* (no room for ST) */
            b[0] = (char)('A' + j); b[1] = ' '; b[2] = 0;
            if (sp && ln_burn[j]) str_cpy(b + 2, sw_rev || ln_rev[j] ? "B+R " : "BURN ", 6);
            else if (sp) str_cpy(b + 2, sw_rev || ln_rev[j] ? "H+R " : "HOLD ", 6);
            else if (ln_hold[j]) str_cpy(b + 2, ln_burn[j] ? (sw_rev || ln_rev[j] ? "BR " : "B ") : sw_rev || ln_rev[j] ? "HR " : "H ", 4);     /* (DIGITAL) */
            else if (sw_rev || ln_rev[j]) str_cpy(b + 2, "R ", 3);
            if (ln_fold[j] && !sp && str_len(b) + n > 10u) { while (t[--n] != '/') {} t[n] = 0; }   /* (its /2: in the corner) */
            str_cpy(b + str_len(b), t, 12u - str_len(b));
            if (str_len(b) > w) w = str_len(b);
        }
        for (j = 0; j < 4u; j++)                        /* as wide as each other: the letters one under another */
            while (str_len(REC.b_line[j]) < w) str_cpy(REC.b_line[j] + str_len(REC.b_line[j]), " ", 2);
        REC.b_sel = knob[K_LINE] & 3u;
        str_cpy(REC.b_foot, "HOLD + KNOB 1-4", 16);
        return;
    }
    top = at < 1u ? 0u : at + 3u > all ? all - 4u : at - 1u;
    str_cpy(REC.b_title, PAGE_NAME[sw_page], 8);
    for (j = 0; j < 4u; j++) {
        uint32_t k = top + j;
        if (sw_page == PG_PRESETS && k >= PR_SLOTS) {   /* a built-in sound: its letter and name */
            REC.b_line[j][0] = (char)('A' + k - PR_SLOTS); REC.b_line[j][1] = ' ';
            str_cpy(REC.b_line[j] + 2, SOUNDS[(k - PR_SLOTS) % SOUNDS_N].name, 9);
        } else if (sw_page == PG_PRESETS) {
            fmt_int(REC.b_line[j], (int32_t)k + 1);
            str_cpy(REC.b_line[j] + 1, pr_used >> k & 1u ? " USED" : " EMPTY", 8);
        } else if (fd_cc[k] > 127u) str_cpy(REC.b_line[j], "OFF", 8);
        else {
            fmt_int(REC.b_line[j], fd_cc[k]);
            str_cpy(REC.b_line[j] + str_len(REC.b_line[j]), " ", 2);
            str_cpy(REC.b_line[j] + str_len(REC.b_line[j]), sw_knob_short(fd_tgt[k] < K_FD_SLOT ? fd_tgt[k] : 0u), 6);
        }
    }
    REC.b_sel = (uint8_t)(at - top);
    str_cpy(REC.b_foot, sw_page == PG_FADERS ? "CC > SETTING" : SW_BUILD, 16);   /* (PRESETS: which firmware this is) */
}
static uint32_t mc_edit_turned;                         /* PERFORM: the knob last turned + 1 */
static void sw_perform_dials(void)                      /* PERFORM's corners: KEY, KNOB, SETS, DEPTH */
{
    static const char *const L[4] = {"KEY", "KNOB", "SETS", "DPTH"};
    int32_t d = mc_depth[mc_edit_key][mc_edit_slot];
    uint32_t j;
    for (j = 0; j < 4u; j++) { str_cpy(REC.k_label[j], L[j], 8); REC.k_list[j] = j < 3u; }
    str_cpy(REC.k_val[0], MACRO_NAME[mc_edit_key], 8);
    fmt_int(REC.k_val[1], (int32_t)mc_edit_slot + 1);
    str_cpy(REC.k_val[2], sw_knob_short(mc_dest[mc_edit_key][mc_edit_slot]), 8);
    sw_pct(REC.k_val[3], d); str_cpy(REC.k_val[3] + str_len(REC.k_val[3]), "%", 2);
    sw_dial(0, (float)mc_edit_key / (float)(MACROS - 1u)); sw_dial(1, (float)mc_edit_slot / 3.0f);
    sw_dial(2, (float)mc_dest[mc_edit_key][mc_edit_slot] / (float)(K_FD_SLOT - 1u)); sw_dial(3, 0.5f + 0.005f * (float)d);
    REC.k_mark = (uint8_t)mc_edit_turned;
    sw_tabs(PG_PERFORM);
    REC.knobs_on = 1; REC.k_outline = 1;
}
static void sw_corner_dials(void)                       /* the page's four knobs in the corners, its button's tabs */
{
    uint32_t pg = sw_page, k0 = pg * 4u, tk = sw_turned ? sw_turned - 1u : 0xFFFFFFFFu, j;   /* (none: no knob's; 99 was KIT's PERC) */
    if (tk == K_CHORD || tk == K_ENGINE) { if (tk / 4u != pg) k0 = tk & ~3u; }
    for (j = 0; j < 4u; j++) {
        uint32_t k = k0 + j;
        char v[16];
        str_cpy(REC.k_label[j], sw_knob_short(k), 8);
        sw_val_text(k, v); v[8] = 0;
        str_cpy(REC.k_val[j], v, 10);
        REC.k_list[j] = (uint8_t)sw_is_list(k);
        if (REC.k_list[j] && str_len(REC.k_val[j]) > 7u) REC.k_val[j][7] = 0;    /* (boxed: 7 fit) */
        sw_dial(j, K_MAX[k] ? sw_kf[k] / (float)K_MAX[k] : 0.0f);
    }
    REC.k_mark = (uint8_t)(tk >= k0 && tk < k0 + 4u ? tk - k0 + 1u : 0u);
    sw_tabs(k0 / 4u);
    if (REC.k_mark && !pb_down) {                       /* a knob turned: its whole name at the foot (a page button held: its pages) */
        str_cpy(REC.k_tabs[0], PAGE_NAME[k0 / 4u], 9); str_cpy(REC.k_tabs[1], sw_knob_name(tk), 14);
        REC.k_tab_n = 2; REC.k_tab_on = 1;
    }
    if (pg == PG_RTEST && !REC.k_mark && !pb_down) {   /* LOAD TEST: the load and the notes sounding, at the foot */
        char *a = REC.k_tabs[0], *b = REC.k_tabs[1];
        str_cpy(a, "LOAD ", 9); fmt_int(a + str_len(a), (int32_t)(sw_cpu_peak_q8 * 100u >> 8)); str_cpy(a + str_len(a), "%", 2);
        str_cpy(b, "NOTES ", 9); fmt_int(b + str_len(b), (int32_t)E.reels->sounding);
        REC.k_tab_n = 2; REC.k_tab_on = 1;
    }
    REC.knobs_on = 1; REC.k_outline = 1;
}
static void sw_draw(void)
{
    uint32_t now = fm1_ms, t, y, cpu = sw_cpu_peak_q8 * 100u >> 8;
    static uint32_t boot_ms, boot_done;                 /* the power-on animation: begun at, over */
    static uint32_t seen_page = 0xFFu, seen_list, seen_help;
    uint32_t moved = sw_page != seen_page || pb_list != seen_list || pb_help != seen_help;   /* a page, the list, a card */
    if (now - sw_frame_ms < (moved ? 8u : 33u)) return; /* about 30 frames a second; a move drawn at once (the next UI frame) */
    seen_page = sw_page; seen_list = pb_list; seen_help = pb_help;
    if (!boot_done) {
        if (!boot_ms) boot_ms = now;
        if (now - boot_ms >= (sw_day ? BOOT_FLOOD : BOOT_END) || fm1_in.notes || fm1_in.buttons || sw_turned_ms || sw_groove) boot_done = 1;
        else {
            sw_frame_ms = now;
            for (y = 0; y < 240u; y += 120u) {
                cv_begin(240, 120, SW_PAPER);
                boot_strip(cv_px, (int)y, 120, swap16(SW_BLACK), swap16(SW_PAPER), now - boot_ms);
                if (now - boot_ms < BOOT_FLOOD) rec_strip_text(cv_px, (int)y, 120, 4, 229, SW_BUILD, swap16(SW_BLACK));
                cv_blit(0, y);
            }
            return;
        }
    }
    rec_wear(&REC, now - sw_frame_ms > 200u ? 200u : now - sw_frame_ms);
    sw_frame_ms = now;
    REC.mark = sw_mark;
    str_cpy(REC.label, NOTE_NAME[(uint32_t)((int32_t)sw_root + 120 + E.chord.p.transpose) % 12u], 4);
    if (knob[K_CHORD] == CH_SCALE) {                    /* the chord's lowest note and the scale */
        float nt[CHORD_MAX];
        int nn = chord_notes(&E.chord.p, (int)sw_root, nt);
        str_cpy(REC.label, NOTE_NAME[(uint32_t)(nn > 0 ? (int)nt[0] : (int)sw_root) % 12u], 4);
        str_cpy(REC.label + str_len(REC.label), SCALE_LABEL[knob[K_SCALE]], 4);
    } else
        str_cpy(REC.label + str_len(REC.label), CHORD_LABEL[knob[K_CHORD]], 6);
    {                                                   /* the tempo: a 16th's frames */
        uint32_t bpm10 = (uint32_t)(44100.0f * 60.0f * 256.0f * 10.0f / 4.0f / (float)sw_f16 + 0.5f);
        fmt_int(REC.tempo, (int32_t)(bpm10 / 10u));
        if (sw_sync && bpm10 % 10u) {
            uint32_t n = str_len(REC.tempo);
            REC.tempo[n] = '.'; REC.tempo[n + 1] = (char)('0' + bpm10 % 10u); REC.tempo[n + 2] = 0;
        }
    }
    REC.hold = (uint8_t)ln_held();
    REC.burn = (uint8_t)(ln_burn[0] | ln_burn[1] << 1 | ln_burn[2] << 2 | ln_burn[3] << 3);
    REC.rev = (uint8_t)(sw_rev ? 15u : (uint32_t)(ln_rev[0] | ln_rev[1] << 1 | ln_rev[2] << 2 | ln_rev[3] << 3));
    REC.purge = (uint8_t)(E.delay.purge != 0);
    REC.muted = (uint8_t)(!knob[K_LON_A] | !knob[K_LON_B] << 1 | !knob[K_LON_C] << 2 | !knob[K_LON_D] << 3);
    {   /* the page the knobs are on, large; the load only while it is high (always on ABOUT) */
        static uint32_t high;
        high = cpu >= (high ? 80u : 88u);
        if (high) { fmt_int(REC.corner[0], (int32_t)cpu); str_cpy(REC.corner[0] + str_len(REC.corner[0]), "%", 2); }
        else str_cpy(REC.corner[0], PAGE_NAME[sw_page], 9);
        str_cpy(REC.corner2, high ? "LOAD" : "", 10);
    }
    (void)sw_draw_ms;
    str_cpy(REC.corner[1], ENGINE_NAME[knob[K_ENGINE]], 8);  /* the engine, large; the route under it */
    str_cpy(REC.corner_tr2, ROUTE_NAME[knob[K_ROUTE]], 10);
    {   /* the tempo, upright (the label's turns with the record): 110BPM, or 120.5 from a clock */
        uint32_t n = str_len(REC.tempo);
        str_cpy(REC.corner[2], REC.tempo, 8);
        if (n <= 3u) str_cpy(REC.corner[2] + n, "BPM", 4);
    }
    {   /* LOOP: the shown bar's places cut into the rim, a root's letter where it changes; STEPS: the record stops
         * at STEP (under the needle), its length along the edge. With PLAY it turns with the loop, as BSTEP's does,
         * and an edit stops it at STEP for 2 s */
        uint32_t ed = sw_page == PG_STEPS, still;
        {   static uint8_t was[4] = {0xFF};
            if (ed && was[0] != 0xFF && (knob[K_ST_STEP] != was[0] || knob[K_ST_ROOT] != was[1] || knob[K_ST_LEN] != was[2] || knob[K_ST_VEL] != was[3])) st_edit_ms = now;
            was[0] = ed ? knob[K_ST_STEP] : 0xFF; was[1] = knob[K_ST_ROOT]; was[2] = knob[K_ST_LEN]; was[3] = knob[K_ST_VEL];
        }
        still = ed && (!sw_groove || (st_edit_ms && now - st_edit_ms < 2000u));
        uint32_t n = lp_places(), st = ed, b = still ? knob[K_ST_STEP] / 16u : (sw_step_now() / 16u) % (n / 16u), j;
        uint32_t prev = 0;
#define LP_SHOWN(i) (st ? (uint32_t)lp_root[i] : lp_root_at(i))   /* (STEPS: as played; elsewhere: as QUANTISE plays it) */
        for (j = n; j-- > 0;) if (LP_SHOWN(j)) { prev = LP_SHOWN(j); break; }   /* (the last root before the loop's top) */
        for (j = 0; j < b * 16u; j++) if (LP_SHOWN(j)) prev = LP_SHOWN(j);
        for (j = 0; j < 16u; j++) {
            uint32_t rt = knob[K_PATTERN] == PAT_LOOP || st || lp_arm ? LP_SHOWN(b * 16u + j) : 0u;
            REC.hit[j] = rt != 0;
            REC.hroot[j][0] = 0;
            if (rt && rt % 12u != prev % 12u) str_cpy(REC.hroot[j], NOTE_NAME[rt % 12u], 3);
            if (rt) prev = rt;
        }
#undef LP_SHOWN
        REC.view = still ? (int32_t)((knob[K_ST_STEP] % 16u) * 4096u) : -1;   /* (the place's start under the needle: 1:1, the label upright) */
        REC.bar_mark = (uint8_t)(sw_page == PG_STEPS || sw_page == PG_BSTEPS);   /* (the editors: where the bar starts) */
        REC.cur_len = still ? (uint8_t)(lp_root[knob[K_ST_STEP]] ? lp_len[knob[K_ST_STEP]] : 0u) : 0u;
        if (st) { sw_turned_ms = now; if (!sw_turned) sw_turned = K_ST_STEP + 1u; }   /* (its dials stay) */
        if (bt_still()) {                               /* BSTEP: the same, at the bass's STEP (playing: it turns, bt_still) */
            uint32_t at = knob[K_BT_STEP] % BS_MAX;
            REC.view = (int32_t)((at % 16u) * 4096u);
            REC.cur_len = (uint8_t)(bt_note[at] ? bt_len[at] : 0u);
            sw_turned_ms = now; if (!sw_turned) sw_turned = K_BT_STEP + 1u;
        }
    }
    REC.panel_on = (uint8_t)(sw_page == PG_RTEST || (sw_turned_ms && now - sw_turned_ms < (sw_is_setup(sw_page) && sw_page != PG_TIME ? 6000u : 2500u)));  /* (LOAD TEST: the dials stay, the load at the foot) */
    {   /* a setup page: the label is grown at once (no animation: Theo 2026-12-17), and back at once */
        uint32_t want = (REC.panel_on && sw_is_setup(sw_page) && !mc_held) || pb_list ? REC_BIG : 0u;
        if (pb_list) sw_list_label(); else if (want) sw_big_label();
        uint32_t ab = sw_page == PG_ABOUT && !pb_list && !(REC.panel_on && sw_turned) && !mc_held;   /* (CHORD, ENGINE turned: their dials) */
        REC.help = (uint8_t)(pb_help != 0 || sv_card || ab || pn.sim.on);
        {   static uint32_t hp_was;                     /* another card (or none): from its first */
            uint32_t id = pn.sim.on ? 1002u : pb_help ? pb_help : sv_card ? 1000u : ab ? 1001u : 0u;   /* (a knob: 1 .. K_COUNT + 1) */
            if (id != hp_was) { hp_was = id; hp_card = 0; }
        }
        REC.h_foot[0] = 0; REC.h_day = sw_day;
        if (pn.sim.on) {                                /* SIM CONTROL (sw_sim): how to take the panel back */
            str_cpy(REC.h_title, "SIM CONTROL", sizeof REC.h_title);
            help_wrap("THE PANEL PLAYS THE SIMULATOR. HOLD FX + GLO TO TAKE IT BACK");
            str_cpy(REC.h_foot, pn.sim.on == 2u ? "LET GO: BACK" : pn.sim.t0 ? "HOLD ON" : "", sizeof REC.h_foot);
        }
        else if (pb_help >= 2001u) help_key(pb_help - 2001u);   /* (a black key: 2001 ..) */
        else if (pb_help) help_knob(pb_help - 1u);
        else if (sv_card) { str_cpy(REC.h_title, "SAVE HELD", sizeof REC.h_title); help_wrap(HELP_SAVE); }
        else if (ab) { sw_about(); if (ab_view) REC.help = ab_view == 1 ? 2u : 3u; }
        if (REC.help) want = REC_HELP;
        REC.big = (uint8_t)want;
        REC.b_inv = (uint8_t)(pb_list && !REC.help);   /* (the page menu: the label dark) */
    }
    REC.knobs_on = 0;
    if (REC.panel_on && mc_held) {                      /* a macro key held: its four moves, as dials */
        uint32_t mm = (mc_held >> mc_last) & 1u ? mc_last : (uint32_t)__builtin_ctz(mc_held), j;
        for (j = 0; j < 4u; j++) {
            int32_t pct = (int32_t)(mc_amt[mm][j] * (float)mc_depth[mm][j]);
            uint32_t k = mc_dest[mm][j];
            str_cpy(REC.k_label[j], sw_knob_short(k), 8);
            {   /* the setting as it is now, the push in it (Theo: CUT showed 0 %, the push, while the FILTER page said
                 * 800 Hz); the dial: how far the push has gone */
                char v[16];
                sw_val_text(k, v); v[8] = 0;
                str_cpy(REC.k_val[j], v, 9);
            }
            (void)pct;
            REC.k_list[j] = 0;
            sw_dial(j, mc_amt[mm][j]);
        }
        REC.k_mark = 0;
        str_cpy(REC.k_tabs[0], MACRO_NAME[mm], 8);
        str_cpy(REC.k_tabs[1], (mc_keep >> mm) & 1u ? "KEPT" : "HOLD: KEEP", 14);   /* (Theo: say HOLD keeps the moves, where it's used) */
        REC.k_tab_n = 2u; REC.k_tab_on = 0;
        REC.knobs_on = 1; REC.k_outline = 1;
    } else if (REC.panel_on && sw_page == PAGE_PERFORM) {
        sw_perform_dials();
    } else if (REC.panel_on && (sw_page != PG_ABOUT || sw_turned)) {
        sw_corner_dials();
    }
    REC.tabs_on = (uint8_t)(!REC.knobs_on && pb_down && pb_list);   /* (a page with no knobs, its button held: its pages at the foot) */
    if (REC.tabs_on) sw_tabs(sw_page);
    REC.map_on = (uint8_t)(!REC.knobs_on && !REC.big && sw_page < PG_FADERS);
    if (REC.map_on) {                                   /* the knob map (Theo picked B): what the four knobs do, always */
        uint32_t j;
        for (j = 0; j < 4u; j++) {
            uint32_t k = sw_page * 4u + j, n;
            char v[16];
            str_cpy(REC.k_map[j], sw_knob_short(k), 8);
            n = str_len(REC.k_map[j]);
            REC.k_map[j][n++] = ' ';
            sw_val_text(k, v); v[7] = 0;
            str_cpy(REC.k_map[j] + n, v, 8);
        }
    }
#if MELODEE_USB_HOST
    if (uh_said_ms && fm1_ms - uh_said_ms < 2000u) str_cpy(REC.corner[3], uh_said, 8); else
#endif
    str_cpy(REC.corner[3], un_shown && fm1_ms - un_shown < 1500u ? (!un_ms ? "NO UNDO" : un_redo ? "UNDO" : "REDO") :
            sw_init_ms && fm1_ms - sw_init_ms < 1500u ? "INIT" : dc_ms && fm1_ms - dc_ms < 1500u ? "DICE" : REC.purge ? "PURGE" : lp_arm ? "REC" : sw_groove ? "PLAY" : "", 8);
    REC.corner_inv = (uint8_t)(lp_arm && !REC.purge && !(sw_init_ms && fm1_ms - sw_init_ms < 1500u));
#if MELODEE_USB_HOST
    if (uh_said_ms && fm1_ms - uh_said_ms < 2000u) REC.corner_inv = 0;
#endif
    str_cpy(REC.corner_br2, sw_sync == 2u ? "TRS CLOCK" : sw_sync == 1u ? "USB CLOCK" : "", 12);
#if MELODEE_USB_HOST
    if (uh.want && !sw_sync) str_cpy(REC.corner_br2, uh.run ? "USB HOST" : "HOST: NONE", 12);   /* (a device found, or none yet) */
#endif
    if (lp_arm && !sw_sync) { str_cpy(REC.corner_br2, "Q ", 3); str_cpy(REC.corner_br2 + 2, LP_Q_NAME[knob[K_LP_QUANT] % 3u], 6); }
    {   /* DRUMS, KIT, MIX: the bar's hits as spokes on the record (only there: the chord's record stays clear) */
        uint32_t bank = knob[K_DR_BANK] & 3u, st;
        REC.drums_on = (uint8_t)(bank && (sw_page == PG_DRUMS || sw_page == PG_KIT || sw_page == PG_DMIX || sw_page == PG_DSEND || sw_page == PG_DVARY));
        if (REC.drums_on) for (st = 0; st < 16u; st++) REC.dhit[st] = (uint8_t)dr_hits(bank, st);
        bs_show();                                      /* BASS: the bar's notes as arcs, only there */
    }
    if (sw_look_ms && fm1_ms - sw_look_ms < 1500u) {    /* the look just picked: NIGHT or DAY, and NIGHT's pressing */
        str_cpy(REC.corner[3], sw_day ? "DAY" : "NIGHT", 8); REC.corner_inv = 0;
        str_cpy(REC.corner_br2, sw_day ? "" : VINYL_NAME[sw_vinyl % VINYLS], 12);
    }
    t = fm1_ms;
    {   /* one turn for both strips (the audio moves pos meanwhile), drawn ahead by 3/4 of the frame's expected time */
        uint32_t st = (uint32_t)REC.pos >> 12, d = fr_seen[st] ? fr_q4[st] >> 4 : sw_draw_ms;
        REC.pos_drawn = (uint16_t)(REC.pos + rv_lead16((d > 250u ? 250u : d) * 3u / 4u));
        fr_at = st;
    }
    for (y = 0; y < 240u; y += 120u) {                  /* two strips: the canvas holds 240 x 124 */
        cv_begin(240, 120, T_BG);
        rec_strip(&REC, cv_px, (int)y, 120, swap16(T_THEME), swap16(T_BG), sw_frames);
        cv_blit(0, y);
    }
    sw_frames++;
    sw_draw_ms = fm1_ms - t;
    if (!REC.help && REC.view < 0) {                    /* (help, ABOUT, STEPS: not the turning record's frames) */
        uint32_t d = sw_draw_ms > 250u ? 250u : sw_draw_ms;
        fr_q4[fr_at] = fr_seen[fr_at] ? (uint16_t)(fr_q4[fr_at] - (fr_q4[fr_at] >> 3) + (d << 1)) : (uint16_t)(d << 4);
        fr_seen[fr_at] = 1;
    }
}

static void app_redraw(void) { gfx_forget(); }
/* INIT (hold SAVE, press PURGE): every setting back to power-on; the FADERS links (and a LOOP) stay */
static uint8_t knob0[K_COUNT], vknob0[ENG_TYPES][4], edrive0[ENG_TYPES], mc_dest0[MC_SLOTS][4];
static int8_t mc_depth0[MC_SLOTS][4];
static void sw_init_keep(void)                          /* (at the first frame: the power-on values) */
{
    memcpy(knob0, knob, sizeof knob); memcpy(vknob0, vknob, sizeof vknob); memcpy(edrive0, edrive, sizeof edrive);
    memcpy(mc_dest0, mc_dest, sizeof mc_dest); memcpy(mc_depth0, mc_depth, sizeof mc_depth);
}
static uint32_t st_shown = 999u;                        /* STEPS: the place its knobs show (999: to be read again) */
static int sw_bass_page(void) { return sw_page == PG_BASS || sw_page == PG_BASS2 || sw_page == PG_BASS3 || sw_page == PG_BSTEPS; }
/* the HOLD key: nothing held, all four lines at once; something held, let go of it as the key comes up, so that the key
 * held down with KNOB 1-4 turned can hold or let go of A-D one by one without losing a loop */
static void ln_hold_to(uint32_t w)                      /* HOLD's lines to w: on the next beat while PLAY runs */
{
    w &= 15u;
    if (!sw_groove || (fm1_in.buttons >> SW_BTN_SAVE) & 1u) { hq_pend = 0; ln_hold_apply(w); }
    else if (w == ln_held()) hq_pend = 0;
    else { hq_want = (uint8_t)w; hq_pend = 1; }
}
static void mu_to(uint32_t w)                           /* the mutes to w: on the next bar line while PLAY runs */
{
    w &= MU_DRUMS | MU_BASS;
    if (!sw_groove || (fm1_in.buttons >> SW_BTN_SAVE) & 1u) { mu_pend = 0; mu_on = (uint8_t)w; }
    else if (w == mu_on) mu_pend = 0;
    else { mu_want = (uint8_t)w; mu_pend = 1; }
}
static uint32_t mu_wants(void) { return mu_pend ? mu_want : mu_on; }
enum { HK_UP, HK_CAUGHT, HK_LET, HK_KNOBS };
static uint32_t hold_key;
static uint32_t hk_ms, hk_time;                         /* OP2 (HOLD) went down then; it has opened TIME since */
#define HK_TIME_MS 300u                                 /* kept down this long: to TIME (Theo 2026-12-20) */
static void hk_to_time(void)                            /* OP2 kept down (or a knob turned with it): TIME, to hold lines and set SPEED */
{
    hk_time = 1;
    if (sw_page != PG_TIME) { sw_page = PG_TIME; sw_turned = 0; }
    sw_turned_ms = fm1_ms;
}
static void sw_init(void)
{
    uint32_t i;
    uint8_t slot = knob[K_PR_SLOT], start = knob[K_PR_START], mo[16];
    memcpy(mo, knob + K_MO_CLOCK, 16);                  /* (MIDI OUT, SURFACE, PARTS, LANES: the device's) */                   /* (and SURFACE, K_SF_CRACKLE ..: the device's too) */                   /* (MIDI OUT: the setup's, as FADERS' links: INIT and presets leave it) */
    memcpy(knob, knob0, sizeof knob); memcpy(vknob, vknob0, sizeof vknob); memcpy(edrive, edrive0, sizeof edrive);
    memcpy(mc_dest, mc_dest0, sizeof mc_dest); memcpy(mc_depth, mc_depth0, sizeof mc_depth);
    memset(knob_f, 0, sizeof knob_f); memset(mc_amt, 0, sizeof mc_amt); mc_keep = 0;
    for (i = 0; i < 4u; i++) { ln_sync[i] = 1; ln_rev[i] = 0; ln_ms[i] = 0; ln_ratio[i] = RATIO_1; }
    knob[K_PR_SLOT] = slot; knob[K_PR_START] = start; sw_octv = 0;
    memcpy(knob + K_MO_CLOCK, mo, 16);
    route_shown = 99u; ln_shown = 99u; sw_engine_shown = 99u;
    fd_shown = 99u; st_shown = 999u;                    /* (FADERS' and STEPS' knobs: from the links and the LOOP, not into them) */
    ln_hold_all(0); hq_pend = 0; hold_key = HK_UP; sw_rev = 0;
    mu_pend = 0; mu_on = 0; sw_trim = 0;
    sw_init_ms = fm1_ms; sw_turned = 0;
}
#include "presets.c"
/* ---- UNDO (hold SAVE, press OCT-): back to before the last INIT or the loop's CLEAR; again: forward again (one step,
 * swapped each press). INIT's undo brings the sound back as a preset load would (held lines let go), the loop as it is
 * now (INIT never touches it); CLEAR's brings the loop back, the sound as it is. Not kept at power-off ---- */
enum { UN_NONE, UN_INIT, UN_CLEAR, UN_BCLEAR, UN_KEEP };
static uint8_t un_kind;                                 /* what the buffer undoes */
static uint8_t un_buf[PR_SLOT_LEN];                     /* INIT's: the sound as a slot (pr_pack); CLEAR's: the loop */
#define UN_LOOP (4u * LP_MAX + 6u)
_Static_assert(UN_LOOP <= PR_SLOT_LEN, "the loop fits the undo's buffer");
static void un_loop_out(uint8_t *b)                     /* the loop into b (UN_LOOP bytes) */
{
    uint32_t i;
    for (i = 0; i < LP_MAX; i++) { b[i] = lp_root[i]; b[LP_MAX + i] = lp_len[i]; b[2u * LP_MAX + i] = lp_vel[i]; b[3u * LP_MAX + i] = lp_vox[i]; }
    for (i = 0; i < 3u; i++) pr_w16(b + 4u * LP_MAX + 2u * i, lp_vmask[i]);
}
static void un_loop_in(const uint8_t *b)
{
    uint32_t i;
    for (i = 0; i < LP_MAX; i++) { lp_root[i] = b[i]; lp_len[i] = b[LP_MAX + i]; lp_vel[i] = b[2u * LP_MAX + i]; lp_vox[i] = b[3u * LP_MAX + i]; }
    for (i = 0; i < 3u; i++) lp_vmask[i] = pr_r16(b + 4u * LP_MAX + 2u * i);
    lp_live = 0; lp_skip = 0xFFu;
}
static void un_init(void)                               /* INIT, undoable */
{
    pr_pack(un_buf); un_kind = UN_INIT; un_redo = 0;
    sw_init();
    ev_put(EV_PAD_OFF, 0);
}
static void un_clear(void)                              /* the loop's CLEAR, undoable */
{
    uint32_t i;
    un_loop_out(un_buf); un_kind = UN_CLEAR; un_redo = 0;
    for (i = 0; i < LP_MAX; i++) { lp_root[i] = 0; lp_vox[i] = 0; }
    lp_vmask[0] = lp_vmask[1] = lp_vmask[2] = 0;
    lp_live = 0;
}
static void un_bass_out(uint8_t *b) { memcpy(b, (const void *)bt_note, BS_MAX); memcpy(b + BS_MAX, (const void *)bt_len, BS_MAX); memcpy(b + 2u * BS_MAX, (const void *)bt_feel, BS_MAX); }
static void un_bass_in(const uint8_t *b) { memcpy((void *)bt_note, b, BS_MAX); memcpy((void *)bt_len, b + BS_MAX, BS_MAX); memcpy((void *)bt_feel, b + 2u * BS_MAX, BS_MAX); bt_shown = 999u; }
_Static_assert(3u * BS_MAX <= PR_SLOT_LEN, "the bass steps fit the undo's buffer");
static void un_bclear(void)                             /* BASS MODE's CLEAR: your steps emptied, undoable (the next turn to
                                                         * STEPS from GEN copies the line made then, to start from) */
{
    un_bass_out(un_buf); un_kind = UN_BCLEAR; un_redo = 0;
    memset((void *)bt_note, 0, BS_MAX);
    bt_shown = 999u;
}
static void un_swap(void)                               /* UNDO, or REDO after one */
{
    uint8_t *now = cv_work();                           /* (the canvas: free between two drawings, as for a save) */
    un_ms = fm1_ms;
    if (un_kind == UN_INIT) {
        uint16_t key[K_FD_SLOT];
        pr_keys(key);
        pr_pack(now); un_loop_out(now + PR_SLOT_LEN);   /* (the loop now: kept) */
        pr_unpack(un_buf, key);
        un_loop_in(now + PR_SLOT_LEN);
        memcpy(un_buf, now, PR_SLOT_LEN);
    } else if (un_kind == UN_CLEAR) {
        un_loop_out(now); un_loop_in(un_buf); memcpy(un_buf, now, UN_LOOP);
    } else if (un_kind == UN_KEEP) {                    /* a macro's kept moves: its four settings swapped back (or on again) */
        uint32_t j;
        for (j = 0; j < 4u; j++) { uint8_t k = un_buf[2u * j], v = knob[k]; knob[k] = un_buf[2u * j + 1u]; un_buf[2u * j + 1u] = v; }
    } else if (un_kind == UN_BCLEAR) {
        un_bass_out(now); un_bass_in(un_buf); memcpy(un_buf, now, 3u * BS_MAX);
    } else { un_ms = 0; return; }                       /* (nothing to undo) */
    un_redo ^= 1u;
    sw_init_ms = 0;
}
#include "dice.c"                                       /* DICE: SAVE + THROW the lines' times, SAVE + REVERSE the synth */
/* PANEL and SIM CONTROL (the platform's: panel_link.c in usb.c). While a web simulator listens, PANEL streams this
 * panel to it (pn_service, every frame), so Reel plays in the simulator as on the FM-1, for demos filmed from the
 * page. SIM CONTROL: the simulator asks for it (its box "only the simulator": PANEL 3); then the FM-1 stops its groove,
 * takes none of its own panel (the simulator plays), shows how to take it back, FX and GLO lit. FX + GLO held 1 s and
 * let go, or the simulator gone, ends it. Not saved: every start without it. Returns 1 while it is on (the frame is the
 * simulator's) */
static uint32_t sw_sim(void)
{
    uint32_t labels = pn_labels(fm1_in.buttons, PN_BTN_DEF), e, k, lit;
    pn_service(fm1_ms, labels, fm1_in.notes);
    if (pn.sim_req) {
        pn.sim_req = 0;
        if (!pn.sim.on && pn.on) { pn_sim_start(); app_quiet(); }
    }
    if (!pn.sim.on) return 0;
    for (e = 0; e < 7u; e++) (void)pn_take(e, fm1_enc_take(e));   /* (the turns go on to the simulator) */
    (void)fm1_input_edges(0); (void)fm1_input_note_edges();          /* (and nothing waits for the panel's return) */
    if (pn_sim_poll(labels, fm1_ms) == 2u) {
        pn.sim.on = 0;
        gfx_forget();                                   /* (the whole screen again; sw_draw puts the card away) */
        return 0;
    }
    lit = (fm1_ms / 500u) & 1u;                         /* FX and GLO blink, the rest dark */
    for (k = 0; k < 14u; k++) fm1_led_key(k, k == PN_BTN_DEF[PN_FX] || k == PN_BTN_DEF[PN_GLO] ? (int)lit : 0);
    for (k = 0; k < 27u; k++) fm1_led_key(14u + k, 0);
    sw_draw();
    return 1;
}

static void app_frame(uint32_t m)
{
    {   static uint32_t kept; if (!kept) { kept = 1; sw_init_keep(); } }
    if (sw_sim()) return;                               /* SIM CONTROL: the simulator plays (PANEL) */
    static uint32_t load_ms;
    uint32_t i, rel = 0, press = fm1_input_edges(&rel), notes = fm1_in.notes, down = fm1_input_note_edges();
    static uint32_t mc_ms;                              /* (the glide's clock) */
    static uint32_t sv_ms, sv_tap, sv_page;             /* SAVE: down at, still a tap, the page to go back to */
    static uint32_t pb_ms, pb_tap;                      /* a page button: down at, still a tap */
    uint32_t sv_held = (fm1_in.buttons >> SW_BTN_SAVE) & 1u;
    if ((press >> SW_BTN_SAVE) & 1u) { sv_tap = 1; sv_ms = fm1_ms; }
    if ((press & ~(1u << SW_BTN_SAVE)) | down) sv_tap = 0;   /* (held with another: not a tap) */
    pr_frame();
    {   /* REC: arms recording into the LOOP (its LED lit): PATTERN goes to LOOP and PLAY starts; again: disarmed.
         * SAVE held + REC: TAP, the tempo */
        if ((press >> SW_BTN_TAP) & 1u) {
            if ((fm1_in.buttons >> SW_BTN_SAVE) & 1u) sw_tap();
            else if (bt_arm) bt_arm = 0;
            else if (sw_bass_page()) {                  /* on a BASS page: REC records the bass line (MODE to STEPS) */
                bt_arm = 1; lp_arm = 0;
                if (knob[K_BS_MODE] != BM_STEPS) { knob[K_BS_MODE] = BM_STEPS; bt_mode_seen = BM_STEPS; }   /* (from what's placed: no copy) */
                if (!sw_groove) { sw_groove = 1; if (!sw_sync) { sw_restart = 1; } }
            } else if (!lp_arm) {
                lp_arm = 1; knob[K_PATTERN] = PAT_LOOP; lp_live = 0;
                if (!sw_groove) { sw_groove = 1; if (!sw_sync) { sw_restart = 1; } }
                sw_page = PG_LOOP; sw_turned = K_LP_QUANT + 1u; sw_turned_ms = fm1_ms;
            } else lp_arm = 0;
        }
        fm1_led_key(SW_BTN_TAP, (int)(lp_arm || bt_arm));
    }
    {   /* FADERS: SLOT's link on the page's CC and SETS; MIDI LEARN with SAVE held */
        static uint32_t seen;
        uint32_t sl = knob[K_FD_SLOT] % FD_SLOTS, n = fd_n;
        if (sl != fd_shown) {
            fd_shown = sl;
            knob[K_FD_CC] = fd_cc[sl] > 127u ? 128u : fd_cc[sl];
            knob[K_FD_TGT] = fd_tgt[sl] < K_FD_SLOT ? fd_tgt[sl] : 0u;
        }
        fd_cc[sl] = knob[K_FD_CC] > 127u ? 0xFF : knob[K_FD_CC];
        fd_tgt[sl] = knob[K_FD_TGT];
        if (n != seen) {
            seen = n;
            if ((fm1_in.buttons >> SW_BTN_SAVE) & 1u) {
                uint32_t c = fd_last >> 8, t = sw_turned ? sw_turned - 1u : sw_page < PAGE_PERFORM ? sw_page * 4u : K_CUTOFF;
                uint32_t k, at = FD_SLOTS;
                if (t >= K_FD_SLOT) t = K_CUTOFF;
                for (k = 0; k < FD_SLOTS && at == FD_SLOTS; k++) if (fd_cc[k] == c) at = k;
                for (k = 0; k < FD_SLOTS && at == FD_SLOTS; k++) if (fd_cc[k] == 0xFF) at = k;
                if (at == FD_SLOTS) at = sl;
                fd_cc[at] = (uint8_t)c; fd_tgt[at] = (uint8_t)t;
                knob[K_FD_SLOT] = (uint8_t)at; fd_shown = 99u;
                sw_turned = t + 1u; sw_turned_ms = fm1_ms;
                sv_tap = 0;
            }
        }
    }
    if (knob[K_BS_MODE] > BM_STEPS) {                   /* BASS MODE turned on to CLEAR: "SURE?"; again within 1.5 s: your
                                                         * steps emptied (UNDO brings them back). Either way it stays STEPS */
        knob[K_BS_MODE] = BM_STEPS;
        if (fm1_ms - bt_ask_ms < 1500u) { un_bclear(); bt_ask_ms = 0; bt_cleared_ms = fm1_ms; }
        else bt_ask_ms = fm1_ms;
    }
    if (knob[K_LP_CLEAR]) {                             /* CLEAR turned right: "SURE?"; again within 1.5 s: cleared */
        knob[K_LP_CLEAR] = 0;
        if (fm1_ms - lp_ask_ms < 1500u) { un_clear(); lp_ask_ms = 0; }   /* (UNDO brings it back) */
        else lp_ask_ms = fm1_ms;
    }
    {   /* STEPS: the place STEP points at; ROOT, LEN, VEL show it, and turned (or a key on STEPS), write it */
        static uint8_t kr, kl, kvl;                     /* the knobs as last shown or written */
        uint32_t at;
        if (knob[K_ST_STEP] >= lp_places()) knob[K_ST_STEP] = (uint8_t)(lp_places() - 1u);
        at = knob[K_ST_STEP];
        if (knob[K_ST_ROOT] != kr || knob[K_ST_LEN] != kl || knob[K_ST_VEL] != kvl) {
            if (at == st_shown) {                       /* turned: written */
                uint32_t was = lp_root[at];
                lp_len[at] = (uint8_t)(knob[K_ST_LEN] + 1u);
                lp_vel[at] = (uint8_t)(knob[K_ST_VEL] * 127u / 20u);
                lp_root[at] = knob[K_ST_ROOT] ? (uint8_t)(knob[K_ST_ROOT] + 35u) : 0u;
                if (lp_root[at] && !was) knob[K_PATTERN] = PAT_LOOP;   /* (a stab placed: PLAY plays the loop) */
                if (lp_root[at] && lp_root[at] != was && knob[K_ST_ROOT] != kr && !st_keyed) st_hear = 1;   /* (ROOT turned: heard) */
            }
            st_keyed = 0;
            kr = knob[K_ST_ROOT]; kl = knob[K_ST_LEN]; kvl = knob[K_ST_VEL];
        }
        if (at != st_shown || (lp_root[at] ? lp_root[at] - 35u : 0u) != kr) {   /* another place, or REC wrote it */
            st_shown = at;
            kr = knob[K_ST_ROOT] = lp_root[at] ? (uint8_t)(lp_root[at] - 35u) : 0u;
            if (lp_root[at]) { kl = knob[K_ST_LEN] = (uint8_t)(lp_len[at] - 1u); kvl = knob[K_ST_VEL] = (uint8_t)(lp_vel[at] * 20u / 127u); }
        }
    }
    if (knob[K_BS_MODE] != bt_mode_seen) {              /* MODE turned to STEPS, nothing placed: the made line, to start from */
        bt_mode_seen = knob[K_BS_MODE];
        if (bt_mode_seen == BM_STEPS && !bt_count()) { bt_from_gen(); knob[K_BS_PHRASE] = 0; bt_shown = 999u; }   /* (one bar: Theo 2026-12-20) */
    }
    {   /* BASS PHRASE turned up in STEPS (on BASS, not a preset loading): the bars it adds start as copies of the ones there
         * were, 1 bar into the 2nd, 2 into the 3rd and 4th (Theo: bar one's notes onto the next). A bar that already has
         * notes (left from a longer PHRASE) is kept as it is; BT_NOTES at most */
        static uint32_t was_n;
        uint32_t n = bs_steps();
        if (was_n && n > was_n && sw_page == PG_BASS && knob[K_BS_MODE] == BM_STEPS) {
            uint32_t at, i, c = bt_count();
            for (at = was_n; at < n; at += 16u) {
                for (i = 0; i < 16u && !bt_note[at + i]; i++) {}
                if (i < 16u) continue;                  /* (a bar with notes: kept) */
                for (i = 0; i < 16u && c < BT_NOTES; i++) {
                    uint32_t from = (at + i) % was_n;
                    if (!bt_note[from]) continue;
                    bt_note[at + i] = bt_note[from]; bt_len[at + i] = bt_len[from]; bt_feel[at + i] = bt_feel[from]; c++;
                }
            }
            bt_shown = 999u;
        }
        was_n = n;
    }
    {   /* NEEDLE DROP: stopped on STEPS or BSTEP, the needle ticks over each place STEP passes, and where it comes to
         * rest (0.12 s still) the place's stab or bass note plays, briefly: what is there, heard (a quick turn: only
         * where it stops) */
        static uint32_t nd_page, nd_at, nd_ms, nd_pend, nd_rel, nd_rel_ms;
        uint32_t pg = !sw_groove && (sw_page == PG_STEPS || sw_page == PG_BSTEPS) ? sw_page + 1u : 0u;
        uint32_t at = sw_page == PG_STEPS ? knob[K_ST_STEP] % LP_MAX : knob[K_BT_STEP];
        if (pg != nd_page) { nd_page = pg; nd_at = at; nd_pend = 0; }   /* (a page come to, or PLAY: no drop) */
        else if (pg && at != nd_at) { nd_at = at; nd_ms = fm1_ms; nd_pend = 1; E.tape.p.tick++; }
        if (st_hear) { if (pg == PG_STEPS + 1u) { nd_ms = fm1_ms; nd_pend = 1; } st_hear = 0; }   /* (ROOT turned: heard too) */
        if (nd_pend && fm1_ms - nd_ms >= 120u) {
            nd_pend = 0;
            if (pg == PG_STEPS + 1u && lp_root[at]) {
                int32_t r = (int32_t)lp_root[at] + (int32_t)sw_kv[K_LP_SHIFT] - 12 + lp_live;
                uint32_t rt = (uint32_t)(r < 24 ? 24 : r > 96 ? 96 : r);
                if (knob[K_KMODE] && lp_vox[at]) {      /* (NOTES: the place's voicing, as the loop plays it) */
                    sw_own = lp_vmask[(lp_vox[at] - 1u) % 3u];
                    E.chord.p.own = sw_own; E.chord.p.own_shift = (int)rt - (int)lp_root[at];
                }
                ev_put(EV_STAB, rt); nd_rel = 1; nd_rel_ms = fm1_ms;
            } else if (pg == PG_BSTEPS + 1u && bt_note[at]) ev_put(EV_BASS, (uint32_t)bt_play_note_v(bt_note[at]));
        }
        if (nd_rel && fm1_ms - nd_rel_ms >= 250u) { nd_rel = 0; if (!notes && !sw_groove) ev_put(EV_RELEASE, 0); }
    }
    {   /* BSTEP: the place STEP points at; NOTE, LENGTH, FEEL show it, and turned (or a key there), write it */
        static uint8_t kn, kl, kf;                      /* the knobs as last shown or written */
        uint32_t at, n = bs_steps();
        if (knob[K_BT_STEP] >= n) knob[K_BT_STEP] = (uint8_t)(n - 1u);
        at = knob[K_BT_STEP];
        static uint8_t ks = 0xFF;
        if (sw_page == PG_BSTEPS && ks != 0xFF && (knob[K_BT_STEP] != ks || knob[K_BT_NOTE] != kn || knob[K_BT_LEN] != kl || knob[K_BT_FEEL] != kf)) bt_edit_ms = fm1_ms;   /* (an edit: the record stops at STEP a while) */
        ks = knob[K_BT_STEP];
        if (knob[K_BT_NOTE] != kn || knob[K_BT_LEN] != kl || knob[K_BT_FEEL] != kf) {
            if (at == bt_shown && sw_page == PG_BSTEPS) {   /* turned: written */
                if (knob[K_BS_MODE] != BM_STEPS) { knob[K_BS_MODE] = BM_STEPS; bt_mode_seen = BM_STEPS; }   /* (in GEN: to STEPS, from what's placed) */
                if (knob[K_BT_NOTE] && !bt_note[at] && bt_count() >= BT_NOTES) knob[K_BT_NOTE] = 0;   /* (full: what a preset keeps) */
                if (knob[K_BT_NOTE] != bt_note[at] && knob[K_BT_NOTE] && !sw_groove) ev_put(EV_BASS, (uint32_t)bt_play_note_v(knob[K_BT_NOTE]));
                bt_len[at] = (uint8_t)(knob[K_BT_LEN] + 1u);
                bt_feel[at] = knob[K_BT_FEEL];
                bt_note[at] = knob[K_BT_NOTE];
            }
            kn = knob[K_BT_NOTE]; kl = knob[K_BT_LEN]; kf = knob[K_BT_FEEL];
        }
        if (at != bt_shown || bt_note[at] != kn) {      /* another place, or a key or REC wrote it */
            bt_shown = at;
            kn = knob[K_BT_NOTE] = bt_note[at];
            if (bt_note[at]) { kl = knob[K_BT_LEN] = (uint8_t)(bt_len[at] - 1u); kf = knob[K_BT_FEEL] = bt_feel[at]; }
        }
    }
#if MELODEE_USB_HOST
    if (sv_held && (press >> SW_BTN_SEQ) & 1u) {        /* SAVE + SEQ: USB HOST on or off (uh_task switches the port) */
        press &= ~(1u << SW_BTN_SEQ);
        uh.want = !uh.want;
        sv_tap = 0;
    }
#endif
    if (sv_held && (press >> SW_BTN_LOOK) & 1u) {       /* SAVE + GLO: the next look, kept: NIGHT, DAY, then NIGHT's
                                                         * pressings OXBLOOD, BOTTLE, DUB BLUE, and NIGHT (PAPER) again */
        press &= ~(1u << SW_BTN_LOOK);
        if (sw_day) { sw_day = 0; sw_vinyl = 1; pr_note(0x20u); pr_note(0x31u); }
        else if (!sw_vinyl) { sw_day = 1; pr_note(0x21u); }
        else { sw_vinyl = (uint8_t)((sw_vinyl + 1u) % VINYLS); pr_note(0x30u | sw_vinyl); }
        sw_theme();
        sw_look_ms = fm1_ms;
    }
    if (hold_key != HK_UP && !hk_time && fm1_ms - hk_ms >= HK_TIME_MS) hk_to_time();   /* OP2 kept down: TIME (a tap: no) */
    for (i = 0; i < PB_COUNT; i++) {                    /* a page button */
        uint32_t at;
        if (!((press >> PB_ID[i]) & 1u)) continue;
        at = pb_at(i, sw_page);
        if (!at) { sw_page = pb_last[i]; sw_turned = 0; }
        pb_tap = at != 0; pb_down = i + 1u; pb_ms = fm1_ms; pb_list = pb_help = 0;
        sw_turned_ms = fm1_ms;
    }
    if (pb_down) {                                      /* held: its pages on the label after a moment; let go: a tap, its next page */
        i = pb_down - 1u;
        if ((fm1_in.buttons >> PB_ID[i]) & 1u) {
            if (fm1_ms - pb_ms >= PB_LIST_MS && !pb_help) { pb_list = 1; pb_tap = 0; }
            if (pb_list) sw_turned_ms = fm1_ms;
        } else {
            uint32_t at = pb_at(i, sw_page);
            if (pb_tap && at) sw_page = at < 7u && PB_LIST[i][at] != 0xFF ? PB_LIST[i][at] : PB_LIST[i][0];
            if (pb_tap) sw_turned = 0;
            if (!pb_help) sw_turned_ms = fm1_ms;
            pb_down = pb_list = pb_help = 0;
        }
    }
    for (i = 0; i < PB_COUNT; i++) {                    /* its LED: one of its pages shows */
        uint32_t on = pb_at(i, sw_page) != 0;
        if (on) pb_last[i] = (uint8_t)sw_page;
        fm1_led_key(PB_ID[i], (int)on);
    }
    static uint32_t od_ms;                              /* OCT- down at: only a tap (under 0.4 s) moves the octave */
    if ((press >> SW_BTN_OCTDN) & 1u) { od_used = 0; od_ms = fm1_ms; }   /* OCT-: an octave down when let go, unless held for FINE */
    if ((press >> SW_BTN_OCTDN) & 1u && sv_held) { od_used = 1; un_swap(); un_shown = fm1_ms; }   /* SAVE + OCT-: UNDO */
    if ((rel >> SW_BTN_OCTDN) & 1u) { if (!od_used && fm1_ms - od_ms < 400u && sw_oct > -1) sw_octv--; od_used = 0; }   /* (held longer: never an octave) */
    if ((press >> SW_BTN_OCTUP) & 1u) oc_used = 0;     /* OCT+: an octave up when let go, unless it was held for help */
    if ((press >> SW_BTN_OCTUP) & 1u && sv_held) { oc_used = 1; sw_mark = !sw_mark; }   /* SAVE + OCT+: the herdboy on the label, or the chord again */
    if ((rel >> SW_BTN_OCTUP) & 1u) { if (!oc_used && sw_oct < 1) sw_octv++; oc_used = 0; }
    if (!((fm1_in.buttons >> SW_BTN_OCTUP) & 1u) && !pb_down) pb_help = 0;   /* (the card: only while OCT+ is down) */
    fm1_led_key(SW_BTN_OCTDN, sw_oct < 0); fm1_led_key(SW_BTN_OCTUP, sw_oct > 0);
    fm1_led_key(SW_BTN_PLAY, (int)sw_groove);
    if ((press >> SW_BTN_PLAY) & 1u && sv_held && sw_groove) {   /* SAVE + PLAY: the BRAKE */
        rv_brake_s = 0.001f * (float)(br_len = sw_br_len());
        br_on = 1; br_ms = fm1_ms; br_b = 1.0f;
        sw_groove = 0; ev_put(EV_RELEASE, 0);
    } else if ((press >> SW_BTN_PLAY) & 1u) {           /* PLAY: the offbeat groove on and off */
        if (br_on) br_on = 0;                           /* (braking: the motor back on; the lines let go glide back) */
        sw_groove = !sw_groove;
        E.m.brake = 1.0f;
        if (!sw_groove) ev_put(EV_RELEASE, 0);
        else if (!sw_sync) sw_restart = 1;              /* the bar starts at its top: where the record stopped */
    }
    {   /* OCT+ held, a black key pressed: its card (help_key), the key doing nothing till it comes up */
        static uint32_t kc_mask;
        kc_mask &= fm1_in.notes;
        if ((fm1_in.buttons >> SW_BTN_OCTUP) & 1u)
            for (i = 0; i < 27u; i++)
                if (sw_key_black(i) && (down >> i & 1u)) { kc_mask |= 1u << i; oc_used = 1; pb_help = 2001u + sw_key_place(i); }
        down &= ~kc_mask; notes &= ~kc_mask;
    }
    if (br_on) {
        uint32_t t = fm1_ms - br_ms;
        br_b = t >= br_len ? 0.0f : 1.0f - (float)t / (float)br_len;
        E.m.brake = br_b;
        if (t >= br_len) { br_on = 0; br_b = 1.0f; E.m.brake = 0.0f; delay_purge(&E.delay); }
    }
    if (down && !br_on) E.m.brake = 1.0f;               /* (a key after a BRAKE: the dry parts back) */
    for (i = 0; i < 27u; i++) {
        uint32_t bit = 1u << i;
        if (sw_key_black(i)) {
            uint32_t mv = sw_key_place(i);
            if (mv >= MV_COUNT + MACROS) {                 /* DRUMS, BASS: mute or bring back */
                if (down & bit) mu_to(mu_wants() ^ (mv == MV_COUNT + MACROS ? MU_DRUMS : MU_BASS));
                continue;
            }
            if (mv >= MV_COUNT && mv < MV_COUNT + MACROS) {    /* a macro key: held, its knobs move */
                uint32_t mk = 1u << (mv - MV_COUNT);
                if (notes & bit) {
                    if (!(mc_held & mk)) { mc_held |= mk; mc_last = mv - MV_COUNT; sw_turned_ms = fm1_ms; }
                } else if (mc_held & mk) {
                    mc_held &= ~mk;
                    if (mc_keep & mk) {                 /* HOLD was pressed: the moves become the knobs' values (UNDO
                                                         * puts the four back, Theo: a keep you regret costs nothing) */
                        uint32_t j, k;
                        for (j = 0; j < 4u; j++) { un_buf[2u * j] = (uint8_t)mc_dest[mv - MV_COUNT][j]; un_buf[2u * j + 1u] = knob[mc_dest[mv - MV_COUNT][j]]; }
                        un_kind = UN_KEEP; un_redo = 0;
                        for (j = 0; j < 4u; j++) {
                            float o = mc_amt[mv - MV_COUNT][j] * 0.01f * (float)mc_depth[mv - MV_COUNT][j];
                            int32_t v;
                            k = mc_dest[mv - MV_COUNT][j];
                            v = (int32_t)knob[k] + (int32_t)(o * (float)K_MAX[k] + (o < 0.0f ? -0.5f : 0.5f));
                            knob[k] = (uint8_t)(v < 0 ? 0 : v > (int32_t)K_MAX[k] ? (int32_t)K_MAX[k] : v);
                            mc_amt[mv - MV_COUNT][j] = 0.0f;
                        }
                        mc_keep &= ~mk;
                    }
                }
                continue;
            }
            if (mv == MV_HOLD && hold_key && !(notes & bit)) {
                if (hold_key == HK_LET) ln_hold_to(0);
                hold_key = HK_UP;
            }
            if (!(down & bit) || mv >= MV_COUNT) continue;
            if (mv == MV_HOLD && mc_held) { mc_keep |= mc_held; continue; }   /* (not the delay's HOLD) */
            if (mv == MV_THROW && (fm1_in.buttons >> SW_BTN_SAVE) & 1u) dc_roll(0);   /* DICE: the lines' times (UNDO takes it back) */
            else if (mv == MV_REVERSE && (fm1_in.buttons >> SW_BTN_SAVE) & 1u) dc_roll(1);   /* DICE: the synth */
            else if (mv == MV_THROW) ev_put(EV_THROW, 0);
            else if (mv == MV_PURGE && (fm1_in.buttons >> SW_BTN_SAVE) & 1u) un_init();   /* INIT (UNDO brings the sound back) */
            else if (mv == MV_PURGE) ev_put(EV_PURGE, 0);
            else if (mv == MV_HOLD) {
                if (ln_want()) hold_key = HK_LET;
                else { ln_hold_to(15u); hold_key = HK_CAUGHT; }
                hk_ms = fm1_ms; hk_time = 0;
            }
            else sw_rev = !sw_rev;
        } else if ((down & bit) && (sw_page == PG_BSTEPS || (bt_arm && sw_groove))) {   /* a bass note */
            bt_key_down(i);
            continue;
        } else if (down & bit) {                        /* a root: F1 .. G3 (key 0 = MIDI 41) */
            uint32_t loop = knob[K_PATTERN] == PAT_LOOP && sw_groove;
            sw_root = 41u + i;                         /* (OCTAVE and TRANSPOSE: on the notes, chord_notes) */
            if (knob[K_KMODE]) {                        /* NOTES: this key joins the hand held (a new hand: none held) */
                uint32_t own = notes & sw_white_mask() & ~bit ? sw_own : 0u, j, n = 0;
                float nt[CHORD_MAX];
                own |= 1u << sw_white(i);
                for (j = 0; j < 32u; j++) if ((own >> j) & 1u && ++n > NOTES_MAX[knob[K_ENGINE] % ENG_TYPES]) own &= ~(1u << j);   /* (the CPU's most) */
                sw_own = own;
                E.chord.p.own = own; E.chord.p.own_shift = 0;   /* (at once: the stab below reads it) */
                chord_notes(&E.chord.p, 0, nt);
                sw_root = (uint32_t)((int)nt[0] - E.chord.p.transpose);   /* the lowest: the bass's, ANSWER's, the loop's root */
                loop = 0;                               /* (over a LOOP: the voicing changes, not its roots) */
                if (!sw_live() && !lp_arm && sw_page != PG_STEPS) { sw_key_down = i + 1u; continue; }
            }
            sw_key_down = i + 1u;
            if (sw_page == PG_STEPS) {                  /* STEPS: the key is the place's root (heard) */
                st_edit_ms = fm1_ms;                    /* (playing: the record stops at STEP a while) */
                st_keyed = 1;
                knob[K_ST_ROOT] = (uint8_t)(sw_root - 35u);
                if (!lp_root[knob[K_ST_STEP] % LP_MAX]) { knob[K_ST_LEN] = 1u; knob[K_ST_VEL] = 16u; }
                lp_vox[knob[K_ST_STEP] % LP_MAX] = knob[K_KMODE] ? lp_vox_of(sw_own) : 0u;   /* (NOTES: the hand, its voicing) */
                sw_turned = K_ST_ROOT + 1u; sw_turned_ms = fm1_ms;
                if (!sw_groove) ev_put(EV_STAB, sw_root);
            } else if (lp_arm && sw_groove) {           /* REC: heard now, cut into the loop at the nearest place */
                uint32_t q = LP_Q[knob[K_LP_QUANT] % 3u], n = lp_places(), f = sw_f16;
                float pos = (float)((sw_bars % (n / 16u)) * 16u + sw_step) + (float)(sw_q8 < f ? sw_q8 : f - 1u) / (float)f;
                uint32_t at = ((uint32_t)(pos / (float)q + 0.5f) * q) % n;
                lp_root[at] = (uint8_t)sw_root; lp_len[at] = 1u; lp_vel[at] = 100u;
                lp_vox[at] = knob[K_KMODE] ? lp_vox_of(sw_own) : 0u;   /* NOTES: the hand's voicing too (three a loop) */
                rec_key_at = at; rec_key_pos = pos;
                if (at != sw_step_now()) lp_skip = at;   /* (rounded on: not stabbed again when the loop gets there) */
                ev_put(EV_STAB, sw_root);
            } else if (loop) {                          /* over the LOOP: it moves (its first root to this key) */
                uint32_t r0 = lp_first();
                if (r0) lp_live = (int32_t)sw_root - (int32_t)r0;
            } else if (sw_live()) ev_put(EV_STAB, sw_root);   /* (stopped, or HAND: the key plays) */
        } else if (bt_key == i + 1u && !(notes & bit)) {   /* the bass's key let go: REC, the note's length (1 .. 16) */
            bt_key = 0;
            if (bt_key_at < BS_MAX) {
                uint32_t n = bs_steps(), f = sw_f16;
                float pos = (float)((sw_bars % (n / 16u)) * 16u + sw_step) + (float)(sw_q8 < f ? sw_q8 : f - 1u) / (float)f;
                float d = pos - bt_key_pos;
                if (d < 0.0f) d += (float)n;
                bt_len[bt_key_at] = (uint8_t)(d < 1.5f ? 1u : d > 15.5f ? 16u : (uint32_t)(d + 0.5f));
                bt_key_at = BS_MAX;
            }
        } else if (knob[K_KMODE] && !(notes & bit) && sw_key_down && !(notes & sw_white_mask()) && rec_key_at >= LP_MAX) {
            sw_key_down = 0;                            /* NOTES: the hand let go, all of it */
            if (sw_live()) ev_put(EV_RELEASE, 0);
        } else if (!knob[K_KMODE] && sw_key_down == i + 1u && !(notes & bit)) {
            sw_key_down = 0;
            if (rec_key_at < LP_MAX) {                  /* REC: the key's length, in 16ths (1 .. 16) */
                uint32_t n = lp_places(), f = sw_f16;
                float pos = (float)((sw_bars % (n / 16u)) * 16u + sw_step) + (float)(sw_q8 < f ? sw_q8 : f - 1u) / (float)f;
                float d = pos - rec_key_pos;
                if (d < 0.0f) d += (float)n;
                lp_len[rec_key_at] = (uint8_t)(d < 1.5f ? 1u : d > 15.5f ? 16u : (uint32_t)(d + 0.5f));
                rec_key_at = LP_MAX;
                ev_put(EV_RELEASE, 0);
            } else if (sw_live()) ev_put(EV_RELEASE, 0);
        }
    }
    {   /* the moves of macro keys let go glide back: a whole move in 0.2 s */
        uint32_t mm, j, dt = fm1_ms - mc_ms;
        float g = (float)(dt > 100u ? 100u : dt) * (1.0f / 200.0f);
        mc_ms = fm1_ms;
        for (mm = 0; mm < MACROS; mm++)
            if (!((mc_held >> mm) & 1u))
                for (j = 0; j < 4u; j++) mc_amt[mm][j] = mc_amt[mm][j] > g ? mc_amt[mm][j] - g : 0.0f;
    }
    {   /* SELECT: the page; KNOB 1-4 (encoders 2..5): its four, or with a macro key held, its four moves;
         * ALGORITHM: CHORD, PRESETS: ENGINE (encoders as Tessera's panel maps them by default). One step a detent */
        int32_t pg = pn_take(0, fm1_enc_take(0));       /* (pn_take: PANEL sends the turn on, panel_link.c) */
        if (pg && sv_card) {                            /* SAVE's card up: SELECT moves through its cards (the card stays) */
            int32_t c = (int32_t)hp_card + pg;
            hp_card = (uint32_t)(c < 0 ? 0 : c >= (int32_t)hp_cards ? (int32_t)hp_cards - 1 : c);
            pg = 0;
        }
        if (pg) {
            sv_tap = 0;
            if (pb_down) {                              /* a page button held: among its pages */
                int32_t n = 0;
                while (n < 7 && PB_LIST[pb_down - 1u][n] != 0xFF) n++;
                pg += (int32_t)pb_at(pb_down - 1u, sw_page) - 1;
                sw_page = PB_LIST[pb_down - 1u][pg < 0 ? 0 : pg >= n ? n - 1 : pg];
                pb_list = 1; pb_help = pb_tap = 0;
            } else {
                sw_page = sel_move(sw_page, pg);        /* (within this button's pages) */
            }
            sw_turned = 0; sw_turned_ms = fm1_ms;
        }
        for (i = 0; i < 6u; i++) {
            uint32_t e = i < 4u ? 2u + i : i == 4u ? 1u : 6u;
            int32_t st = pn_take(e, fm1_enc_take(e)), v;
            uint32_t k;
            if (!st) continue;
            sv_tap = 0;
            if (pb_down) {                              /* a page button held: any knob moves among its pages, as SELECT */
                int32_t n = 0, pg = st;
                while (n < 7 && PB_LIST[pb_down - 1u][n] != 0xFF) n++;
                pg += (int32_t)pb_at(pb_down - 1u, sw_page) - 1;
                sw_page = PB_LIST[pb_down - 1u][pg < 0 ? 0 : pg >= n ? n - 1 : pg];
                pb_list = 1; pb_help = pb_tap = 0;
                sw_turned = 0; sw_turned_ms = fm1_ms;
                continue;
            }
            if ((fm1_in.buttons >> SW_BTN_OCTUP) & 1u) {     /* OCT+ held: what the knob does, its value left alone */
                oc_used = 1;
                if (!(i < 4u && (sw_page == PG_ABOUT || (sw_page < PAGES && sw_spare(sw_page * 4u + i))))) { /* (no settings to explain: ABOUT, an empty place) */
                    uint32_t h = 1u + (i < 4u ? sw_page * 4u + i : i == 4u ? K_CHORD : K_ENGINE);
                    if (h == pb_help) {                 /* the same knob turned on: its next card, or back */
                        int32_t c = (int32_t)hp_card + st;
                        hp_card = (uint32_t)(c < 0 ? 0 : c >= (int32_t)hp_cards ? (int32_t)hp_cards - 1 : c);
                    }
                    pb_help = h;
                }
                continue;
            }
            sw_turned_ms = fm1_ms;
            if (i < 4u && hold_key) {                   /* HOLD held: line A-D on its own, right held, left let go */
                uint32_t w = hold_key == HK_CAUGHT && st > 0 ? 0u : ln_want();   /* (left: all but this one) */
                hold_key = HK_KNOBS;
                ln_hold_to(st > 0 ? w | 1u << i : w & ~(1u << i));
                knob[K_LINE] = (uint8_t)i;                      /* (LINE on it: let go, KNOB 2 is its SPEED) */
                hk_to_time();
                sw_turned = 0;
                continue;
            }
            if (i < 4u && mc_held) {                    /* a macro key held: its move */
                uint32_t mm = (mc_held >> mc_last) & 1u ? mc_last : (uint32_t)__builtin_ctz(mc_held);
                float a = mc_amt[mm][i] + (float)st * (1.0f / MC_STEPS);
                mc_amt[mm][i] = a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a;
                sw_turned = 0;
                continue;
            }
            if (i < 4u && sw_page == PG_ABOUT) { if (!i) { int32_t top = 1 + OX_N; ab_view = st > 0 ? (ab_view < top ? ab_view + 1 : top) : (ab_view > -1 ? ab_view - 1 : -1); } sw_turned = 0; continue; }
            if (i < 4u && sw_page == PAGE_PERFORM) {    /* PERFORM: KEY, KNOB, TARGET, DEPTH */
                mc_edit_turned = i + 1u;
                if (i == 0u) { v = (int32_t)mc_edit_key + st; mc_edit_key = (uint32_t)(v < 0 ? 0 : v > (int32_t)MACROS - 1 ? (int32_t)MACROS - 1 : v); }
                else if (i == 1u) { v = (int32_t)mc_edit_slot + st; mc_edit_slot = (uint32_t)(v < 0 ? 0 : v > 3 ? 3 : v); }
                else if (i == 2u) {
                    v = (int32_t)mc_dest[mc_edit_key][mc_edit_slot];
                    do { v += st > 0 ? 1 : -1; } while (v >= 0 && v < (int32_t)K_COUNT && sw_no_macro((uint32_t)v));
                    if (v >= 0 && v < (int32_t)K_COUNT) mc_dest[mc_edit_key][mc_edit_slot] = (uint8_t)v;
                } else {
                    v = (int32_t)mc_depth[mc_edit_key][mc_edit_slot] + 5 * st;
                    mc_depth[mc_edit_key][mc_edit_slot] = (int8_t)(v < -100 ? -100 : v > 100 ? 100 : v);
                }
                sw_turned = 0;
                continue;
            }
            k = i < 4u ? sw_page * 4u + i : i == 4u ? K_CHORD : K_ENGINE;
            uint8_t was = knob[k];
            if (i < 4u && (fm1_in.buttons >> SW_BTN_OCTDN) & 1u) od_used = 1;   /* (OCT- held to turn: no octave) */
            if (i < 4u && (fm1_in.buttons >> SW_BTN_OCTDN) & 1u && sw_is_fine(k)) {   /* FINE: eighths */
                v = 8 * (int32_t)knob[k] + (int32_t)knob_f[k] + st;
                v = v < 0 ? 0 : v > 8 * (int32_t)K_MAX[k] ? 8 * (int32_t)K_MAX[k] : v;
                knob[k] = (uint8_t)(v >> 3); knob_f[k] = (uint8_t)(v & 7);
            } else if (k == K_DR_BANK) {               /* (TECHNO first after OFF) */
                v = (int32_t)DR_BANK_AT[knob[k] & 3u] + st;
                knob[k] = DR_BANK_OF[v < 0 ? 0 : v > 3 ? 3 : v];
            } else if (k == K_ST_STEP || k == K_BT_STEP) {   /* STEP: round the record, past the last place to 1:1 */
                int32_t n = (int32_t)(k == K_ST_STEP ? lp_places() : bs_steps());
                v = ((int32_t)knob[k] % n + st % n + n) % n;
                knob[k] = (uint8_t)v;
            } else {
                v = (int32_t)knob[k] + st;
                v = v < 0 ? 0 : v > (int32_t)K_MAX[k] ? (int32_t)K_MAX[k] : v;
                while (k == K_FD_TGT && sw_spare((uint32_t)v) && v + (st > 0 ? 1 : -1) >= 0 && v + (st > 0 ? 1 : -1) <= (int32_t)K_MAX[k]) v += st > 0 ? 1 : -1;   /* (FADERS: no empty place) */
                knob[k] = (uint8_t)v;
            }
            if (k >= K_SCALE && k <= K_STACK && knob[k] != was) knob[K_CHORD] = CH_SCALE;   /* (else it would do nothing) */
            sw_turned = k + 1u;
            if (k == K_ENGINE) sw_apply();              /* (VOICE's four follow the engine at once) */
        }
    }
    /* SAVE tapped (let go within 0.5 s, nothing else touched): PRESETS, or from there the page before. Its LED: PRESETS */
    if ((rel >> SW_BTN_SAVE) & 1u && sv_tap && !sv_held) {
        sv_tap = 0;
        if (fm1_ms - sv_ms < 500u) {
            sw_page = sw_page == PG_PRESETS ? sv_page : PG_PRESETS;
            sw_turned = 0; sw_turned_ms = fm1_ms;
        }
    }
    sv_card = sv_held && sv_tap && fm1_ms - sv_ms >= 500u;
    if (sw_page != PG_PRESETS) sv_page = sw_page;
    fm1_led_key(SW_BTN_SAVE, sw_page == PG_PRESETS);
    for (i = 0; i < MV_COUNT + MACROS + 2u; i++) {      /* HOLD and REVERSE light their keys while on; a macro */
        uint32_t k, p = 0, on;                          /* key while its moves are in; DRUMS and BASS while muted */
        if (i < MV_COUNT) on = (i == MV_HOLD && (hq_pend ? (fm1_ms >> 6) & 1u : ln_held())) || (i == MV_REVERSE && sw_rev) ||   /* (waiting: blinks) */
                             (i == MV_THROW && (E.throw_armed || E.drums.throw_armed || E.drums.spring_armed));   /* (THROW: while a throw waits) */
        else if (i >= MV_COUNT + MACROS) {
            uint32_t b = i == MV_COUNT + MACROS ? MU_DRUMS : MU_BASS;
            on = mu_pend && ((mu_want ^ mu_on) & b) ? (fm1_ms >> 6) & 1u : (mu_on & b) != 0u;
        } else {
            uint32_t j;
            on = (mc_held >> (i - MV_COUNT)) & 1u;
            for (j = 0; j < 4u; j++) on |= mc_amt[i - MV_COUNT][j] > 0.0f;
        }
        for (k = 0; k < 27u; k++)
            if (sw_key_black(k) && p++ == i)
                fm1_led_key(14u + k, (int)on);
    }
    for (i = 0; i < K_COUNT; i++) {                     /* MIDI CCs (sw_midi): a knob's range from 0..127 */
        uint32_t v = sw_cc_knob[i];
        if (!v) continue;
        sw_cc_knob[i] = 0;
        knob[i] = (uint8_t)(((v - 1u) * K_MAX[i] + 63u) / 127u); knob_f[i] = 0;
        if (i >= K_SCALE && i <= K_STACK) knob[K_CHORD] = CH_SCALE;
        sw_turned = i + 1u; sw_turned_ms = fm1_ms;
    }
    if (sw_cc_hold) { ln_hold_to(sw_cc_hold == 2u ? 15u : 0u); sw_cc_hold = 0; }
    for (i = 0; i < 4u; i++)
        if (sw_cc_line[i]) { ln_hold_to(sw_cc_line[i] == 2u ? ln_want() | 1u << i : ln_want() & ~(1u << i)); sw_cc_line[i] = 0; }
    if (hq_pend && !sw_groove) { hq_pend = 0; ln_hold_apply(hq_want); }   /* (stopped while waiting: now) */
    if (mu_pend && !sw_groove) { mu_pend = 0; mu_on = mu_want; }
    for (i = 0; i < 2u; i++)                            /* MUTE's CCs: at once (the sequencer sending them keeps the time) */
        if (sw_cc_mute[i]) {
            uint32_t b = i ? MU_BASS : MU_DRUMS, on = sw_cc_mute[i] == 2u ? b : 0u, w = (mu_wants() & ~b) | on;
            mu_pend = 0; mu_on = (uint8_t)((mu_on & ~b) | on);   /* (the other part's wait goes on) */
            if (w != mu_on) { mu_want = (uint8_t)w; mu_pend = 1; }
            sw_cc_mute[i] = 0;
        }
    if (sw_cc_rev) { sw_rev = sw_cc_rev == 2u; sw_cc_rev = 0; }
    {   /* GROOVE's TEMPO: turned, it sets the tempo (not while a clock is followed); else it shows TAP's or the clock's */
        static uint32_t shown = 999u;
        uint32_t f = sw_f16, bpm = (169344000u + f / 2u) / f, kb = bpm < 40u ? 0u : bpm > 240u ? 200u : bpm - 40u;
        if (shown != 999u && knob[K_TEMPO] != shown && !sw_sync) sw_f16 = 169344000u / (knob[K_TEMPO] + 40u);
        else knob[K_TEMPO] = (uint8_t)kb;
        shown = knob[K_TEMPO];
    }
    {   /* the delay lines follow the tempo, smoothed; a change under 0.3 % is let be (a clock's jitter would bend
         * TAPE's echoes all the time) */
        float s16 = (float)sw_f16 * (1.0f / (256.0f * 44100.0f)), d = s16 - sw_step_s;
        if (fm_fabsf(d) > 0.003f * sw_step_s) sw_step_s += d * (fm_fabsf(d) > 0.05f * sw_step_s ? 1.0f : 0.25f);
    }
    sw_apply();
    if (fm1_ms - load_ms >= 500u) { load_ms = fm1_ms; sw_cpu_peak_q8 = sw_cpu_q8; }
    sw_draw();
    while (fm1_ms - m < 15u) {}
}

/* ---- the audio interrupt's hooks ---- */

static void app_audio_half(void) {}
static volatile uint32_t sw_q8;
static uint32_t sw_step, sw_bars;                         /* the bar's clock: frames into the 16th (Q8), the 16th */
SW_INLINE uint32_t sw_pos16(void)                       /* where in the bar: 65536 a bar */
{
    uint32_t f = sw_f16;
    return (uint32_t)((float)(sw_step * f + (sw_q8 < f ? sw_q8 : f - 1u)) * (65536.0f / 16.0f) / (float)f) & 0xFFFFu;
}
/* The record turns with the bar while PLAY (or a clock) runs. Stopped, it slows down evenly to the next bar line
 * (the one after if that is too near to stop by), so it rests with the label upright, where PLAY starts the bar.
 * BRAKE: it stops in rv_brake_s, evenly, wherever that leaves it */
static float rv_pos, rv_v, rv_a, rv_left;               /* bars (0..1); bars/s; bars/s/s; bars left to the line */
static float rv_vrun;                                   /* bars/s as PLAY last turned it (the needle's crackle: rv_v / this) */
static uint32_t rv_run;                                 /* 0 still, 1 turning with the bar, 2 slowing down */
SW_INLINE void sw_vis_turn(uint32_t f)
{
    const float dt = (float)BLOCK / 44100.0f;
    if (sw_groove) {
        rv_brake_s = 0.0f;
        rv_pos = (float)sw_pos16() * (1.0f / 65536.0f);
        rv_v = 44100.0f * 256.0f / (16.0f * (float)f);
        rv_vrun = rv_v;
        rv_run = 1;
        return;
    }
    if (!rv_run) return;
    if (rv_run == 1) {
        if (rv_brake_s > 0.0f) {                        /* (BRAKE) */
            rv_left = 0.5f * rv_v * rv_brake_s;
            rv_a = rv_v / rv_brake_s;
        } else {
            rv_left = 1.0f - rv_pos;
            if (rv_left < 0.15f) rv_left += 1.0f;
            rv_a = rv_v * rv_v / (2.0f * rv_left);
        }
        rv_run = 2;
    }
    float s = rv_v * dt;
    rv_v -= rv_a * dt;
    if (rv_v <= 0.0f || s >= rv_left) {                 /* at rest: on the bar line, or where the BRAKE left it */
        rv_pos += rv_left; rv_pos -= fm_floorf(rv_pos); if (rv_pos > 0.9999f) rv_pos = 0.0f;
        rv_v = 0.0f; rv_run = 0; return;
    }
    rv_pos += s; rv_left -= s;
    if (rv_pos >= 1.0f) rv_pos -= 1.0f;
}
SW_INLINE uint32_t sw_vpos16(void) { return (uint32_t)(rv_pos * 65536.0f) & 0xFFFFu; }   /* the record's turn */
static uint32_t rv_lead16(uint32_t ms)                 /* how far the record turns in ms (65536 a bar), as it is turning now */
{
    float t = (float)ms * 0.001f, v = rv_v, d;
    if (rv_run == 1u) d = v * t;
    else if (rv_run == 2u) {                            /* slowing to the bar line: no further than it */
        d = v * t - 0.5f * rv_a * t * t;
        if (d > rv_left) d = rv_left;
        if (d < 0.0f) d = 0.0f;
    } else return 0u;
    return (uint32_t)(d * 65536.0f) & 0xFFFFu;
}
static float sw_L[BLOCK], sw_R[BLOCK];
/* The chord's voices are most of the audio's time, so the FM-1's second core (CPU1) renders the odd ones
 * while this core renders the even ones. CPU1 runs only RAM code: this kernel and chord_voices are in
 * .audio_text, with every helper inlined (tools/audio_calls.py checks it). If CPU1 is offline, busy,
 * faulted or stalled, this core renders every voice: one core, as before. */
static float sw_cl[BLOCK], sw_cr[BLOCK], sw_L1[BLOCK], sw_R1[BLOCK];
static volatile int sw_held;                             /* (engine_held, read before CPU1 takes the voices) */
static SW_HOT void sw_core1(void *ctx)                  /* CPU1: its half of the voices, then the drums, bass, pad, the
                                                         * last block's reverb and tape (engine_side) */
{
    (void)ctx;
    for (int i = 0; i < BLOCK; i++) { sw_L1[i] = 0.0f; sw_R1[i] = 0.0f; }
    chord_voices(&E.chord, sw_L1, sw_R1, BLOCK, 1, 2);
    reels_voices(E.reels, 1, 2);                        /* (Reel: the odd voices here, the even on CPU0) */
    engine_side(&E, sw_held);
}
static SW_HOT void sw_render(void)
{
    int i, on1;
    for (i = 0; i < BLOCK; i++) { sw_cl[i] = 0.0f; sw_cr[i] = 0.0f; }
    chord_prep(&E.chord, BLOCK);                        /* control rate: before CPU1 reads it */
    sw_held = engine_held(&E);
    reverb_ready(&E.reverb);                            /* (so CPU1 never sets the reverb up from flash) */
    reels_prep(E.reels);                                /* (Reel: who sounds, before CPU1 reads it) */
    on1 = audio_worker_submit(sw_core1, 0);
    chord_voices(&E.chord, sw_cl, sw_cr, BLOCK, 0, on1 ? 2 : 1);
    reels_voices(E.reels, 0, 2);
    if (on1 && audio_worker_join()) {
        for (i = 0; i < BLOCK; i++) { sw_cl[i] += sw_L1[i]; sw_cr[i] += sw_R1[i]; }
        sw_cores = 2;
    } else {
        if (on1) engine_side_lost();                    /* (a stalled CPU1: its half block dropped, once; then CPU0 alone) */
        else { reels_voices(E.reels, 1, 2); engine_side(&E, sw_held); }   /* (one core: CPU0 does CPU1's part too) */
        sw_cores = 1;
    }
    chord_grit(&E.chord, sw_cl, sw_cr, BLOCK);
    engine_main(&E, sw_cl, sw_cr, sw_L, sw_R);
}
/* ---- the MIDI follower: USB and TRS MIDI in, all channels (the platform's ring, timed: each event plays at its own
 * block, a fixed ~6 ms after it came, as in Tessera).
 *   Clock (24 a beat): the bar follows its pulses, six a 16th; the tempo is their interval, smoothed, and sets the
 *     record, PLAY's groove and the delay lines' times. No pulses for half a second: the bar runs on alone, at the
 *     last tempo.
 *   Start: PLAY from the top; Continue: PLAY from where it is; Stop: PLAY off. Song Position: where the next pulse
 *     lands.
 *   Notes: a chord stabs (its lowest note is the root; the notes of a chord gathered for 3 ms); all released: the
 *     stab released. With PLAY on (a pattern but HAND), notes set the groove's root, as the keys do.
 *   CCs: 12 FEEDBACK, 13 SEND, 14 ECHO TONE, 15 ROUTE, 16 CHORD, 17 ENGINE, 18 SPREAD, 19 INVERSION, 74 CUTOFF,
 *     71 RESO, 73 ATTACK, 75 DECAY, 72 RELEASE, 76 LFO RATE, 77 LFO DEPTH, 91 REVERB, 93 CHORUS, 94 DRIVE, 95 GRIT;
 *     20 THROW, 21 HOLD, 22 REVERSE, 23 PURGE, 24-27 HOLD line A-D, 28 MUTE DRUMS, 29 MUTE BASS (64 and up: on / do it).
 *     123: all notes off. ---- */
/* ---- MIDI OUT (GLO): to the computer, over USB (the FM-1's TRS jack takes MIDI in only). From the audio interrupt,
 * as the platform's midi_out_event wants. CLOCK: 24 a quarter note from Soft Wax's own tempo, always while ON, Start on
 * the bar's top when PLAY starts, Stop when it stops; none while Soft Wax follows a clock (it would go back to where it
 * came from). NOTES: the stabs (each stab's notes on, the last's off), then the bass, then the drums on channel 10
 * (General MIDI's notes, a short note each) ---- */
static uint8_t mo_cn[CHORD_MAX], mo_cn_n, mo_cn_ch, mo_cn_to;   /* the stab's notes sent, on their channel, to its devices */
static uint8_t mo_bn, mo_bn_ch, mo_bn_to;               /* the bass note sent + 1 (0: none) */
static int32_t mo_bn_left;                              /* its samples to go (a held note: < 0) */
static uint8_t mo_dn;                                   /* the drums sent (bits KICK SNARE HATS PERC), their notes, channels */
static uint8_t mo_dnote[DR_N], mo_dch[DR_N], mo_dto[DR_N];
static int32_t mo_dn_left;
static uint32_t mo_pc;                                  /* clock pulses sent in this 16th (6: all) */
static uint8_t mo_play;                                 /* Start sent, no Stop since */
static const uint8_t MO_SN[SN_TYPES] = {76, 77, 75, 37, 40, 38};   /* BLOCK WOOD CLAVE STICK RIM SNARE: GM's nearest */
static const uint8_t MO_PC[PC_TYPES] = {76, 77, 47, 45, 70};       /* TICK WOOD LOW TOM SHAKER */
/* where a part goes: the USB host's ports as cable bits (0: all; to a computer always 0, its one cable) */
static uint32_t mo_bits(uint32_t dev)                   /* dev 0: all, 1 .. 4: DEV 1 .. 4 */
{
#if MELODEE_USB_HOST
    if (uh.on && dev) return 1u << ((dev - 1u) & 3u);
#endif
    (void)dev;
    return 0u;
}
static void mo_send_to(uint32_t to, uint32_t st, uint32_t d1, uint32_t d2)
{
    midi_out_event((st >> 4) | (to & 15u) << 4 | st << 8 | (d1 & 127u) << 16 | (d2 & 127u) << 24);   /* (USB MIDI: cable, CIN, the bytes) */
}
static void mo_rt(uint32_t b) { midi_out_event(0x0Fu | b << 8); }   /* a realtime byte: clock, Start, Stop (to all) */
static void mo_chord_off(void)
{
    uint32_t i;
    for (i = 0; i < mo_cn_n; i++) mo_send_to(mo_cn_to, 0x80u | mo_cn_ch, mo_cn[i], 0);
    mo_cn_n = 0;
}
static int an_degrees(int note, int d);                 /* (answer.c: a note moved d steps along SCALE) */
static int pd_notes(float *f, int n)                    /* the pad's notes: PITCH's steps along SCALE (0: as they are); OCT- / OCT+ */
{                                                       /* move the stabs only, the pad stays put (Theo 2026-12-20) */
    int d = PD_DEG[sw_kv[K_PD_PITCH] < PD_INTS ? sw_kv[K_PD_PITCH] : PD_INT0], i;
    float o = 12.0f * (float)pd_octv;
    for (i = 0; i < n; i++) f[i] = d ? (float)an_degrees((int)(f[i] - o + 0.5f), d) : f[i] - o;
    return n;
}
static void sw_stab_x(int root, float vel, int pad)     /* a stab: the engine's, the pad's (not ANSWER's repeats), its notes out */
{
    engine_stab(&E, root, vel);
    if (pad && (E.pad.level > 0.0f || E.pad.track)) { float f[CHORD_MAX]; pad_chord(&E.pad, f, pd_notes(f, chord_notes(&E.chord.p, root, f))); }
    mo_chord_off();
    if (sw_kv[K_MO_CHORDS] != MO_OFF) {
        float f[CHORD_MAX];
        int n = chord_notes(&E.chord.p, root, f), i, j;
        uint32_t v = (uint32_t)(vel * 127.0f + 0.5f);
        if (n > E.chord.room) n = E.chord.room;         /* (the notes the engine plays) */
        mo_cn_ch = (uint8_t)(sw_kv[K_MO_CH] & 15u);
        mo_cn_to = (uint8_t)mo_bits(sw_kv[K_MO_CHORDS] - 1u);
        for (i = 0; i < n; i++) {
            int nt = (int)(f[i] + 0.5f);
            if (nt < 0 || nt > 127) continue;
            for (j = 0; j < mo_cn_n && mo_cn[j] != nt; j++) {}
            if (j < mo_cn_n) continue;                  /* (one note once) */
            mo_cn[mo_cn_n++] = (uint8_t)nt;
            mo_send_to(mo_cn_to, 0x90u | mo_cn_ch, (uint32_t)nt, v < 1u ? 1u : v > 127u ? 127u : v);
        }
    }
}
static void sw_stab(int root, float vel) { sw_stab_x(root, vel, 1); }
static void sw_retune(void)                             /* the chord's notes changed: the sounding chord and the pad glide to them */
{
    float f[CHORD_MAX];
    chord_retune(&E.chord);
    pad_retune(&E.pad, f, pd_notes(f, chord_notes(&E.chord.p, E.chord.root, f)));
}
static void sw_release(void) { engine_release(&E); mo_chord_off(); }
static void mo_bass_off(void) { if (mo_bn) { mo_send_to(mo_bn_to, 0x80u | mo_bn_ch, mo_bn - 1u, 0); mo_bn = 0; } }
static void sw_bass_note(int note, float vel, int hold) /* the bass: Soft Wax's (PARTS: BASS OUT SOFT WAX or BOTH), out (MIDI, BOTH) */
{
    uint32_t to = sw_kv[K_MP_BASS];
    if (mp_own(to)) bass_note(&E.bass, note, vel, hold);
    mo_bass_off();
    if (mp_out(to) && note >= 0 && note < 128) {
        uint32_t v = (uint32_t)(vel * 110.0f + 0.5f);
        mo_bn_ch = (uint8_t)(sw_kv[K_MP_BCH] & 15u);
        mo_bn_to = (uint8_t)mo_bits(mp_dev(to));
        mo_send_to(mo_bn_to, 0x90u | mo_bn_ch, (uint32_t)note, v < 1u ? 1u : v);
        mo_bn = (uint8_t)(note + 1); mo_bn_left = hold > 0 ? hold : -1;
    }
}
static void sw_bass_off(void) { bass_off(&E.bass); mo_bass_off(); }
static void mo_drums_off(void)
{
    uint32_t k;
    for (k = 0; k < DR_N; k++) if (mo_dn >> k & 1u) mo_send_to(mo_dto[k], 0x80u | mo_dch[k], mo_dnote[k], 0);
    mo_dn = 0;
}
static void mo_drum_lane(uint32_t k, uint32_t *ch, uint32_t *note)   /* LANES: GM CH n (one channel, GM's notes), 4 CH n (a lane each) */
{
    uint32_t l = sw_kv[K_MD_LANES];
    if (l < ML_LANES) { *ch = l & 15u; *note = k == DR_KICK ? 36u : k == DR_SNARE ? MO_SN[E.drums.sn % SN_TYPES] : k == DR_HATS ? 42u : MO_PC[E.drums.pc % PC_TYPES]; }
    else { *ch = (l - ML_LANES + k) & 15u; *note = 60u; }
}
static void sw_drum(uint32_t k, float vel)              /* a drum: Soft Wax's (LANES: DRUMS OUT SOFT WAX or BOTH), out (MIDI, BOTH) */
{
    uint32_t to = sw_kv[K_MD_DRUMS], ch, nt;
    if (mp_own(to)) drums_hit(&E.drums, (int)k, vel);
    if (!mp_out(to)) return;
    if (mo_dn >> k & 1u) mo_send_to(mo_dto[k], 0x80u | mo_dch[k], mo_dnote[k], 0);
    mo_drum_lane(k, &ch, &nt);
    mo_dnote[k] = (uint8_t)nt; mo_dch[k] = (uint8_t)ch; mo_dto[k] = (uint8_t)mo_bits(mp_dev(to));
    mo_send_to(mo_dto[k], 0x90u | ch, nt, (uint32_t)(vel * 127.0f));
    mo_dn |= (uint8_t)(1u << k); mo_dn_left = 2205;     /* (50 ms) */
}
/* the pad's held chord out (PARTS: PAD OUT MIDI or BOTH; its notes as given, OCTAVE and PITCH on, not thinned by an
 * overload) on PAD CH. Each block, its changes only: a note it no longer has off, a new one on; one the chords share
 * stays held. MIDI alone: Soft Wax's pad silent (pad.track: it still follows the chords). It lets go two bars after the
 * last stab or at INIT, and PAD OUT back to SOFT WAX lets it go at once */
static uint8_t mo_pn[PAD_NOTES], mo_pn_n, mo_pn_ch, mo_pn_to;   /* the pad's notes sent, on their channel, to its devices */
static void mo_pad(void)
{
    uint8_t want[PAD_NOTES];
    uint32_t n = 0, i, j, pv = sw_kv[K_MP_PAD], ch = sw_kv[K_MP_PCH] & 15u, to = mo_bits(mp_dev(pv));
    if (!mo_pn_n && !mp_out(pv)) return;
    if (mp_out(pv) && E.pad.keep > 0 && (E.pad.level > 0.0f || E.pad.track))
        for (i = 0; i < (uint32_t)E.pad.nwant && i < PAD_NOTES; i++) {
            float x = E.pad.want[i] + E.pad.shift + 0.5f;
            if (x < 0.0f || x >= 128.0f) continue;
            for (j = 0; j < n && want[j] != (uint8_t)x; j++) {}
            if (j == n) want[n++] = (uint8_t)x;
        }
    if (ch != mo_pn_ch || to != mo_pn_to) { for (i = 0; i < mo_pn_n; i++) mo_send_to(mo_pn_to, 0x80u | mo_pn_ch, mo_pn[i], 0); mo_pn_n = 0; mo_pn_ch = (uint8_t)ch; mo_pn_to = (uint8_t)to; }
    for (i = 0; i < mo_pn_n;) {                         /* gone: off */
        for (j = 0; j < n && want[j] != mo_pn[i]; j++) {}
        if (j < n) { i++; continue; }
        mo_send_to(mo_pn_to, 0x80u | mo_pn_ch, mo_pn[i], 0);
        mo_pn[i] = mo_pn[--mo_pn_n];
    }
    for (j = 0; j < n; j++) {                           /* new: on */
        for (i = 0; i < mo_pn_n && mo_pn[i] != want[j]; i++) {}
        if (i < mo_pn_n) continue;
        mo_send_to(mo_pn_to, 0x90u | mo_pn_ch, want[j], 90u);
        mo_pn[mo_pn_n++] = want[j];
    }
}
/* MIXER's levels as a CC (MIDI OUT: LEVEL CC, 0 OFF) to the parts that go out: BASS LEVEL on BASS CH, PAD LEVEL on PAD
 * CH, DRUMS on each lane's channel (GM: the one). Sent when a level, a part's place or channel, or the CC changes, so a
 * part switched to MIDI starts where the mixer is. 0 .. 20 (16 for DRUMS: MIXER's unity) as 0 .. 127. From the audio
 * thread, as every note: the main loop only sets what is wanted */
static uint8_t mo_lv_sent[3][4];                        /* per part (BASS, PAD, DRUMS): the CC value sent + 1 a channel slot */
static uint32_t mo_lv_key[3];                           /* the place, channel and CC it was sent for */
static void mo_levels(void)
{
    uint32_t cc = sw_kv[K_MO_LCC], p, l;
    for (p = 0; p < 3u; p++) {
        uint32_t pv = p == 0u ? sw_kv[K_MP_BASS] : p == 1u ? sw_kv[K_MP_PAD] : sw_kv[K_MD_DRUMS];
        uint32_t lv = p == 0u ? sw_kv[K_BS_LEVEL] : p == 1u ? sw_kv[K_PD_LEVEL] : sw_kv[K_MX_DRUM];
        uint32_t top = p == 2u ? 16u : 20u, val = (lv >= top ? top : lv) * 127u / top;
        uint32_t ch0 = p == 0u ? sw_kv[K_MP_BCH] : p == 1u ? sw_kv[K_MP_PCH] : sw_kv[K_MD_LANES];
        uint32_t key = pv | ch0 << 8 | cc << 16, lanes = p == 2u && sw_kv[K_MD_LANES] >= ML_LANES ? 4u : 1u;
        if (!cc || !mp_out(pv)) { mo_lv_key[p] = 0xFFFFFFFFu; continue; }
        if (key != mo_lv_key[p]) { mo_lv_key[p] = key; memset(mo_lv_sent[p], 0, 4); }
        for (l = 0; l < lanes; l++) {
            uint32_t ch, nt;
            if (mo_lv_sent[p][l] == val + 1u) continue;
            if (p == 2u) mo_drum_lane(l, &ch, &nt); else ch = ch0 & 15u;
            mo_send_to(mo_bits(mp_dev(pv)), 0xB0u | ch, cc, val);
            mo_lv_sent[p][l] = (uint8_t)(val + 1u);
        }
    }
}
static void mo_block(void)                              /* each block: the notes' ends; Stop */
{
    mo_pad();
    mo_levels();
    if (mo_bn && mo_bn_left > 0 && (mo_bn_left -= BLOCK) <= 0) mo_bass_off();
    if (mo_dn && (mo_dn_left -= BLOCK) <= 0) mo_drums_off();
    if (mo_play && (!sw_groove || !sw_kv[K_MO_CLOCK] || sw_sync)) { mo_rt(0xFCu); mo_play = 0; }   /* Stop */
}
static SW_HOT void mo_pulses(uint32_t f, uint32_t q)    /* the clock's pulses due in this 16th, up to q (of f); every block: in RAM */
{
    while (mo_pc < 6u && q >= mo_pc * (f / 6u)) {
        if (mo_pc == 0u && !sw_step && sw_groove && !mo_play && sw_kv[K_MO_CLOCK]) { mo_rt(0xFAu); mo_play = 1; }   /* Start: the bar's top */
        if (sw_kv[K_MO_CLOCK]) mo_rt(0xF8u);
        mo_pc++;
    }
}
#include "answer.c"

/* THROW (the first black key, CC 20): the next stab at full send, and/or the next snare hit (SENDS: THROW) */
static void sw_throw(void)
{
    uint32_t t = (sw_kv[K_DR_BANK] & 3u) && !(mu_on & MU_DRUMS) ? sw_kv[K_DR_THROW] : TH_STAB;   /* (no drums playing: the stab) */
    if (t == TH_SPRING) { drums_spring(&E.drums); return; }   /* (Theo 2026-12-20: the spring on its own, not with the echoes) */
    if (t != TH_SNARE) engine_throw(&E);
    if (t != TH_STAB) drums_throw(&E.drums);
}
enum { MC_THROW = 20, MC_HOLD, MC_REVERSE, MC_PURGE, MC_HOLD_A, MC_MUTE_DRUMS = 28, MC_MUTE_BASS };   /* (A .. D: 24 .. 27) */
static const uint8_t MIDI_CC_KNOB[][2] = {             /* CC, knob */
    {12, K_FEEDBACK}, {13, K_SEND}, {14, K_ECHO_TONE}, {15, K_ROUTE}, {16, K_CHORD}, {17, K_ENGINE}, {18, K_SPREAD},
    {19, K_INVERSION}, {74, K_CUTOFF}, {71, K_RESO}, {73, K_ATTACK}, {75, K_DECAY}, {72, K_RELEASE}, {76, K_LFO_RATE},
    {77, K_LFO_DEPTH}, {91, K_REVERB}, {93, K_CHORUS}, {94, K_DRIVE}, {95, K_GRIT}};
static struct {
    uint32_t last;                                      /* the last pulse's time (ticks) */
    float iv;                                           /* the pulses' interval, smoothed (ticks) */
    uint32_t pc;                                        /* pulses into the 16th (0..5) */
    uint32_t held[4], low_vel, last_note;               /* the notes held; the gathered chord's loudest; the last */
    uint32_t gather, stabbed;                           /* blocks left to gather a chord; the notes stabbed */
} mf;
#define MF_TICKS_FRAME 544u                             /* TIMER4 ticks a frame (24 MHz / 44,117.6 Hz) */
#define MF_LOST (500u * MIDI_TICKS_PER_MS)

/* PLAY's groove: GROOVE's PATTERN, each stab GATE 16ths long; SWING holds back the odd 16ths' stabs (up to half a 16th,
 * counted in frames by the audio loop: sw_pend) */
static uint32_t sw_gate_left, sw_pend, sw_pend_vel;
static uint32_t sw_loop_gate, sw_loop_vel;              /* LOOP's place: its length and velocity (0: GROOVE's) */
static void sw_groove_stab(uint32_t accent)
{
    sw_stab((int)sw_root, sw_loop_vel ? 0.3f + 0.7f * (float)sw_loop_vel / 127.0f : accent ? 0.9f : 0.75f);
    rec_stab(&REC, sw_vpos16());
    sw_gate_left = sw_loop_gate ? sw_loop_gate : (1u + (sw_kv[K_GATE] & 3u)) * (knob[K_PATTERN] == PAT_ONE ? 4u : 1u);   /* (ONE: x 4) */
    an_hear(sw_root, sw_loop_vel ? sw_loop_vel : accent ? 115u : 95u, sw_gate_left);   /* (ANSWER repeats the groove's and the loop's stabs too) */
}
static uint32_t sw_step_now(void) { uint32_t n = lp_places(); return ((sw_bars % (n / 16u)) * 16u + sw_step) % n; }
/* DRUMS: Tessera's ATLAS maps (gen_atlas_banks.h: 25 kick / snare / hat patterns a genre, Grids' layout; read from
 * flash, nothing unpacked), blended at MAP X, Y as Grids does; a part hits where its chance passes DENSITY's line
 * (over 192: an accent). PERC: where the kick or the snare just misses it (Grids' and ATLAS's tom). Each 16th */
#define GEN_AB_N 14
#define GEN_ATLAS_UNPACKED 0
#include "gen_atlas_banks.h"
static volatile uint32_t dr_pend, dr_pend_hits;          /* a swung 16th's hits (4 bits, + accents << 4) */
static uint32_t dr_mix(uint32_t a, uint32_t b, uint32_t t) { return (a * (255u - t) + b * t) >> 8; }
static uint32_t dr_level(uint32_t bank, uint32_t step, uint32_t part)
{
    const uint8_t (*n)[96] = GEN_ATLAS_BANK[bank - 1u];
    uint32_t x = sw_kv[K_DR_X] * 255u / 20u, y = sw_kv[K_DR_Y] * 255u / 20u, o = part * 32u + (step & 15u) * 2u;
    uint32_t i = x >> 6, j = y >> 6, fx = (x << 2) & 0xFFu, fy = (y << 2) & 0xFFu;
    if (i > 3u) { i = 3u; fx = 255u; }
    if (j > 3u) { j = 3u; fy = 255u; }
    return dr_mix(dr_mix(n[i * 5u + j][o], n[(i + 1u) * 5u + j][o], fx),
                  dr_mix(n[i * 5u + j + 1u][o], n[(i + 1u) * 5u + j + 1u][o], fx), fy);
}
static void dr_play(uint32_t hits)
{
    uint32_t k;
    for (k = 0; k < DR_N; k++)
        if ((hits >> k) & 1u) sw_drum(k, (hits >> (4u + k)) & 1u ? 1.0f : k == DR_PERC ? 0.6f : 0.75f);
}
static uint32_t dr_euclid(uint32_t k, uint32_t step, uint32_t turn)   /* a hit at this 16th, k in the bar, turned */
{
    return (((step + 16u - (turn & 15u)) & 15u) * k) % 16u < k;
}
static uint32_t dr_hits(uint32_t bank, uint32_t step)  /* a 16th's hits (4 bits, + accents << 4) */
{
    uint32_t thr, k, lv[3], hits = 0, win;
    (void)GEN_AB_SNARE;
    thr = 255u - sw_kv[K_DR_DENS] * 255u / 20u;
    for (k = 0; k < 3u; k++) {
        lv[k] = dr_level(bank, step, k);
        if (lv[k] && lv[k] > thr) hits |= (1u << k) | (lv[k] > 192u ? 1u << (4u + k) : 0u);
    }
    win = 64u * sw_kv[K_DR_DENS] / 20u;
    if (!(hits & 3u))
        for (k = 0; k < 2u; k++) if (lv[k] && lv[k] + win > thr) { hits |= 1u << DR_PERC; break; }
    {   /* VARY: the hats and percussion spread evenly instead (Euclidean: k hits as even as 16ths allow), TURN along the
         * bar; the hats a further eighth on, so 4 hits are the offbeats */
        uint32_t t = sw_kv[K_EU_TURN];
        if (sw_kv[K_EU_HATS]) hits = (hits & ~(0x11u << DR_HATS)) | (dr_euclid(sw_kv[K_EU_HATS], step, t + 2u) << DR_HATS);
        if (sw_kv[K_EU_PERC]) hits = (hits & ~(0x11u << DR_PERC)) | (dr_euclid(sw_kv[K_EU_PERC], step, t) << DR_PERC);
    }
    return hits;
}
/* FILL: the last beat of every fourth bar changes, a different change each time (a hash of which fourth bar); more FILL,
 * bigger ones: an extra kick, a snare, both, a flam, a roll, a drop to a lone snare, falling toms */
static uint32_t dr_fill(uint32_t hits, uint32_t bar, uint32_t step)
{
    uint32_t f = sw_kv[K_DR_FILL], h, kind, s = step & 15u;
    if (!f || (bar & 3u) != 3u || s < 12u) return hits;
    h = (bar >> 2) * 2654435761u; h ^= h >> 15;
    kind = h % (2u + (f * 5u) / 10u);                   /* FILL 1: kick or snare .. 10: any of the seven */
    switch (kind) {
    case 0: if (s == 14u) hits |= 1u << DR_KICK; break;
    case 1: if (s == 15u) hits |= 0x11u << DR_SNARE; break;
    case 2: if (s == 14u) hits |= 1u << DR_KICK; if (s == 15u) hits |= 0x11u << DR_SNARE; break;
    case 3: if (s == 13u) hits |= 1u << DR_SNARE; if (s == 15u) hits |= 0x11u << DR_SNARE; break;
    case 4: hits |= (1u << DR_SNARE) | (s == 15u ? 0x10u << DR_SNARE : 0u); break;
    case 5: hits &= ~((0x11u << DR_KICK) | (0x11u << DR_HATS)); if (s == 15u) hits |= 0x11u << DR_SNARE; break;
    default: if (s >= 13u) hits = (hits & ~(0x11u << DR_HATS)) | (1u << DR_PERC) | (s == 13u ? 0x10u << DR_PERC : 0u); break;
    }
    return hits;
}
static void dr_step(void)
{
    uint32_t bank = sw_kv[K_DR_BANK] & 3u, hits;
    if (!bank || mu_on & MU_DRUMS) return;
    hits = dr_fill(dr_hits(bank, sw_step), sw_bars, sw_step);
    if (!hits) return;
    if ((sw_step & 1u) && sw_kv[K_SWING]) {             /* swung as the stabs */
        dr_pend = 1u + (uint32_t)((float)sw_f16 * 0.04f * (float)sw_kv[K_SWING]);
        dr_pend_hits = hits;
    } else dr_play(hits);
}
/* BASS: a sub line on the chord's roots, a Markov walk over the scale's degrees from the root (ROOT, its fifth, octave,
 * third, seventh, fourth), each step leaning back home; MOVEMENT how far it wanders, DENSITY how many 16ths it plays
 * (a dub step's weights: the one always). The phrase (PHRASE bars) is made once and kept, played on whatever root the
 * chord has now; turning MOVEMENT, DENSITY or PHRASE makes a new one. Off at LEVEL 0 (power-on). On the 16ths, as the drums */
static uint8_t bs_hit[BS_MAX], bs_len[BS_MAX], bs_deg[BS_MAX];   /* a 16th: a note starts; its length (16ths); its degree */
static uint32_t bs_made = 0xFFFFFFFFu, bs_rng = 0x2545F491u, bs_left;
static volatile uint32_t bs_pend, bs_pend_note, bs_pend_hold;   /* a swung 16th's note, held back as the stab */
static uint32_t bs_rnd(uint32_t n) { bs_rng = bs_rng * 1664525u + 1013904223u; return (bs_rng >> 16) % n; }
static uint32_t bs_steps(void) { return 16u << (sw_kv[K_BS_PHRASE] > 2u ? 2u : sw_kv[K_BS_PHRASE]); }
static void bs_make(void)
{
    static const uint8_t W16[16] = {100, 8, 22, 45, 28, 8, 55, 18, 70, 12, 32, 45, 28, 8, 50, 22};   /* a step's weight */
    static const uint8_t DEG[6] = {0, 4, 7, 2, 6, 3}, AWAY[6] = {0, 40, 30, 20, 15, 10};   /* root, 5th, 8ve, 3rd, 7th, 4th */
    uint32_t i, n = bs_steps(), mov = sw_kv[K_BS_MOVE], dens = sw_kv[K_BS_DENS], at = 0, last = 0;
    uint32_t g = 1u << (sw_kv[K_BS_GRID] > 2u ? 2u : sw_kv[K_BS_GRID]);   /* GRID: notes on every 16th, 8th or beat */
    for (i = 0; i < n; i++) {
        uint32_t w = W16[i & 15u] * (dens + 1u) * (g + 1u) / 22u;   /* (coarser grids: fewer places, each likelier) */
        bs_hit[i] = (uint8_t)(!(i & 15u) || (!(i % g) && bs_rnd(100u) < w));
        if (!bs_hit[i]) continue;
        if (!(i & 15u)) last = 0;                       /* a bar starts at home */
        else {
            uint32_t k, tot = 0, wt[6], r;
            for (k = 0; k < 6u; k++) {
                wt[k] = k == 0u ? (last == 0u ? 22u - mov : 14u + (20u - mov) / 2u) : AWAY[k] * mov / 10u;
                if (k && k == last) wt[k] /= 3u;        /* (a leap once, then home or elsewhere) */
                if (last && k > 2u) wt[k] /= 2u;        /* (no chain of colour notes: low tension) */
                tot += wt[k];
            }
            r = bs_rnd(tot ? tot : 1u);
            for (k = 0; k < 5u && r >= wt[k]; k++) r -= wt[k];
            last = k;
        }
        bs_deg[i] = DEG[last];
    }
    for (i = 0; i < n; i++) {                           /* each note's room: to the next, at most four grid steps */
        uint32_t d = 1u;
        if (!bs_hit[i]) { bs_len[i] = 0; continue; }
        while (d < 4u * g && !bs_hit[(i + d) % n]) d++;
        bs_len[i] = (uint8_t)d;
        at++;
    }
    (void)at;
}
/* FOLLOW BAR: the root of the bar's first stab, kept till the next bar's (Theo: ROOT is dragged about by stabs of
 * different pitches in one bar). A stab in the 16th before the one counts for the new bar (played a hair early); a
 * bar with no stab keeps the last. Heard in bs_step, after the 16th's own stab */
static uint32_t bs_broot = 48u, bs_bbar = 0xFFFFFFFFu;
static int bs_cid;
static void bs_hear_bar(void)
{
    if (E.chord.chord_id == bs_cid) return;
    bs_cid = E.chord.chord_id;
    if (bs_bbar != sw_bars) { bs_bbar = sw_bars; bs_broot = sw_root; }
}
static int bs_note_of(uint32_t deg)                    /* the line's note: the chord's root, low, moved along the scale */
{
    uint32_t f = sw_kv[K_BS_FOLLOW];
    int pc = f == BS_PEDAL ? (sw_kv[K_BS_PEDAL] ? (int)sw_kv[K_BS_PEDAL] - 1 : (int)sw_kv[K_KEY] % 12) :
             (int)((f == BS_BAR ? bs_broot : sw_root) % 12u);   /* PEDAL: a held home; BAR: the bar's first */
    int root = (pc + 12 - 4) % 12 + 28;                 /* E1 .. D#2 */
    int n = an_degrees(root, (int)deg);
    return n > 52 ? n - 12 : n;
}
/* BASS STEPS (MODE STEPS): your own line, a 16th a place over PHRASE's bars. A place's note is an interval from the
 * bass's root (bs_note_of(0)), so it follows the chord as the made line does (FOLLOW's ROOT, BAR, PEDAL); its length in
 * 16ths; its feel: ACCENT as loud as the one, SLIDE glides in from the note before (without, it starts on its own
 * pitch). Placed on BSTEP (a key, NOTE) or by REC on a BASS page; BT_NOTES at most (what a preset keeps) */
static uint32_t bt_count(void) { uint32_t i, n = 0; for (i = 0; i < BS_MAX; i++) n += bt_note[i] != 0; return n; }
/* BSTEP's record: stopped at STEP while PLAY is off; with PLAY on it turns with the bass, the bar playing's notes on it
 * (Theo: as when recording), and stops at STEP for 2 s after an edit, so you see the place you're changing. REC armed:
 * it always turns */
static int bt_still(void)
{
    if (sw_page != PG_BSTEPS) return 0;
    if (!sw_groove) return 1;
    return !bt_arm && bt_edit_ms && fm1_ms - bt_edit_ms < 2000u;
}
static uint32_t bs_want(void) { return sw_kv[K_BS_MOVE] | sw_kv[K_BS_DENS] << 8 | sw_kv[K_BS_PHRASE] << 16 | sw_kv[K_BS_GRID] << 24; }
static void bt_from_gen(void)                           /* STEPS turned to, nothing placed: the made line's first bar, to start
                                                         * from (PHRASE to 1 BAR: build one bar, turn PHRASE up to copy it on) */
{
    uint32_t i, n = 16u, c = 0;
    int home = bs_note_of(0);
    if (bs_want() != bs_made) { bs_made = bs_want(); bs_make(); }
    for (i = 0; i < BS_MAX; i++) bt_note[i] = 0;
    for (i = 0; i < n && c < BT_NOTES; i++) {
        int d;
        if (!bs_hit[i]) continue;
        d = BT_ROOT + bs_note_of(bs_deg[i]) - home;
        bt_note[i] = (uint8_t)(d < 1 ? 1 : d > 37 ? 37 : d);
        bt_len[i] = bs_len[i] ? bs_len[i] : 1u;
        bt_feel[i] = (uint8_t)(i & 15u ? 0u : BF_ACCENT);   /* (the one: as loud as the made line has it) */
        c++;
    }
}
static int bt_play_note_v(uint32_t v)                   /* a place's note (v: as kept) as it plays now */
{
    int nt = bs_note_of(0) + (int)v - BT_ROOT + 12 * ((int)(sw_kv[K_BS_OCT] > 2u ? 2u : sw_kv[K_BS_OCT]) - 1);
    return nt < 12 ? 12 : nt > 96 ? 96 : nt;
}
static int bt_play_note(uint32_t i) { return bt_play_note_v(bt_note[i]); }
static int bt_key_pitch(uint32_t i)                     /* a key's note: its own (CHORDS) or the scale's (NOTES) */
{
    ChordParams p = E.chord.p;
    float nt[CHORD_MAX];
    if (!knob[K_KMODE]) return 41 + (int)i;
    p.own = 1u << sw_white(i); p.own_shift = 0;
    chord_notes(&p, 0, nt);
    return (int)nt[0] - p.transpose;
}
/* a key as a bass note: on BSTEP, at STEP (the same note again: taken off); with REC armed for the bass and PLAY on,
 * at the nearest QUANTISE place, its length as long as it is held. The note: the key's own (CHORDS) or the scale's
 * (NOTES), where it is on the keys (Theo 2026-12-19: not folded above the root): the root's key in the keys' lowest
 * octave is the root, keys left of it go below, right of it above (past two octaves up: an octave down); NOTE moves
 * it chromatically, an octave down or two up */
static void bt_key_down(uint32_t i)
{
    int key = bt_key_pitch(i), lo = bt_key_pitch(0), rk, off;
    uint32_t v, at, n = bs_steps();
    rk = lo + ((bs_note_of(0) - lo) % 12 + 12) % 12;    /* (the root's key: the first at or right of the lowest) */
    off = key - rk;
    while (off > 24) off -= 12;
    while (off < -12) off += 12;
    v = (uint32_t)(BT_ROOT + off);
    if (knob[K_BS_MODE] != BM_STEPS) { knob[K_BS_MODE] = BM_STEPS; bt_mode_seen = BM_STEPS; }   /* (in GEN: to STEPS, from what's placed; MODE turned copies the made line) */
    bt_shown = 999u;
    if (!(bt_arm && sw_groove)) {                       /* BSTEP: at STEP */
        at = knob[K_BT_STEP] % n;
        bt_edit_ms = fm1_ms;                            /* (playing: the record stops at STEP a while, bt_still) */
        if (bt_note[at] && (int)bt_note[at] - BT_ROOT == off) { bt_note[at] = 0; return; }   /* (the same note again: off) */
        if (!bt_note[at] && bt_count() >= BT_NOTES) return;   /* (full) */
        if (!bt_note[at]) { bt_len[at] = (uint8_t)(knob[K_BT_LEN] + 1u); bt_feel[at] = 0; }
        bt_note[at] = (uint8_t)v;
        sw_turned = K_BT_NOTE + 1u; sw_turned_ms = fm1_ms;
        ev_put(EV_BASS, (uint32_t)bt_play_note_v(v));
        return;
    }
    {   /* REC: heard now, cut in at the nearest place */
        uint32_t q = LP_Q[knob[K_LP_QUANT] % 3u], f = sw_f16, now_at = (sw_bars * 16u + sw_step) % n;
        float pos = (float)((sw_bars % (n / 16u)) * 16u + sw_step) + (float)(sw_q8 < f ? sw_q8 : f - 1u) / (float)f;
        at = ((uint32_t)(pos / (float)q + 0.5f) * q) % n;
        if (!bt_note[at] && bt_count() >= BT_NOTES) return;
        bt_note[at] = (uint8_t)v; bt_len[at] = 1u; bt_feel[at] = (uint8_t)(at & 15u ? 0u : BF_ACCENT);
        bt_key = i + 1u; bt_key_at = at; bt_key_pos = pos;
        if (at != now_at) bt_skip = at;                 /* (rounded on: not played again when the bass gets there) */
        ev_put(EV_BASS, (uint32_t)bt_play_note_v(v));
    }
}
static void bt_step(void)
{
    uint32_t n = bs_steps(), i = (sw_bars * 16u + sw_step) % n;
    if (bs_left && !--bs_left) sw_bass_off();
    if (i == bt_skip) { bt_skip = 0xFFu; return; }
    if (!bt_note[i] || mu_on & MU_BASS) return;
    bs_left = bt_len[i] ? bt_len[i] : 1u;
    {
        uint32_t f = bt_feel[i], hold = 1u + (uint32_t)((float)bs_left * (f & BF_SLIDE ? 1.0f : 0.92f) * (float)(sw_f16 >> 8));
        uint32_t note = (uint32_t)bt_play_note(i) | (f & BF_ACCENT ? 0x100u : 0x80u) | (f & BF_SLIDE ? 0u : 0x200u);
        if ((sw_step & 1u) && sw_kv[K_SWING]) {
            bs_pend = 1u + (uint32_t)((float)sw_f16 * 0.04f * (float)sw_kv[K_SWING]);
            bs_pend_note = note; bs_pend_hold = hold;
        } else {
            sw_bass_note((int)(note & 0x7Fu), note & 0x100u ? 1.0f : 1.0f - 0.02f * sw_kf[K_BS_ACCENT], (int)hold);
            if (note & 0x200u) E.bass.hz = E.bass.hz_to;    /* (no SLIDE: on its pitch at once) */
        }
    }
}
static void bs_step(void)
{
    uint32_t n, i, want;
    bs_hear_bar();
    if (!sw_kv[K_BS_LEVEL]) { if (bs_left) { bs_left = 0; sw_bass_off(); } return; }
    if (sw_kv[K_BS_MODE] == BM_STEPS) { bt_step(); return; }
    want = bs_want();
    if (want != bs_made) { bs_made = want; bs_make(); }
    n = bs_steps();
    i = (sw_bars * 16u + sw_step) % n;
    if (bs_left && !--bs_left) sw_bass_off();
    if (!bs_hit[i] || mu_on & MU_BASS) return;         /* (muted: the note sounding rings out) */
    bs_left = bs_len[i];
    {   /* LENGTH: a share of the grid's step (at the top, LEGATO: to the next note); OCTAVE */
        uint32_t g = 1u << (sw_kv[K_BS_GRID] > 2u ? 2u : sw_kv[K_BS_GRID]);
        float len = sw_kf[K_BS_LEN] >= 20.0f ? (float)bs_len[i] : (float)(bs_len[i] < g ? bs_len[i] : g) * (0.1f + 0.045f * sw_kf[K_BS_LEN]);
        uint32_t hold = 1u + (uint32_t)(len * (float)(sw_f16 >> 8));
        int nt = bs_note_of(bs_deg[i]) + 12 * ((int)(sw_kv[K_BS_OCT] > 2u ? 2u : sw_kv[K_BS_OCT]) - 1);
        uint32_t note = (uint32_t)nt | (i & 15u ? 0x80u : 0x100u);   /* (the one: louder) */
        if ((sw_step & 1u) && sw_kv[K_SWING]) {
            bs_pend = 1u + (uint32_t)((float)sw_f16 * 0.04f * (float)sw_kv[K_SWING]);
            bs_pend_note = note; bs_pend_hold = hold;
        } else sw_bass_note((int)(note & 0x7Fu), note & 0x100u ? 1.0f : 1.0f - 0.02f * sw_kf[K_BS_ACCENT], (int)hold);   /* ACCENT: the rest under the one */
    }
}
static void bs_show(void)                              /* BASS: this bar's notes for the record's arcs */
{
    uint32_t n, b, st;
    REC.bass_on = (uint8_t)((sw_page == PG_BASS || sw_page == PG_BASS2 || sw_page == PG_BASS3 || sw_page == PG_BSTEPS) && (sw_kv[K_BS_LEVEL] || sw_page == PG_BSTEPS));
    if (!REC.bass_on) return;
    n = bs_steps();
    if (sw_kv[K_BS_MODE] == BM_STEPS || sw_page == PG_BSTEPS) {   /* (BSTEP: the bar STEP is in; recording, the bar playing) */
        b = bt_still() ? (knob[K_BT_STEP] % n) / 16u * 16u : sw_groove ? (sw_bars * 16u) % n : 0u;
        for (st = 0; st < 16u; st++) {
            int d = (int)bt_note[b + st] - BT_ROOT;
            REC.blen[st] = bt_note[b + st] ? bt_len[b + st] : 0u;
            REC.bdeg[st] = (uint8_t)(d <= 0 ? 0 : d >= 21 ? 7 : d / 3);   /* (higher, further out: as the made line's degrees) */
        }
        return;
    }
    if (bs_made == 0xFFFFFFFFu) { REC.bass_on = 0; return; }   /* (the phrase is made on the beat, by the groove) */
    b = sw_groove ? (sw_bars * 16u) % n : 0u;          /* (stopped: the bar PLAY starts on, still; the record's bars turn on) */
    for (st = 0; st < 16u; st++) {
        REC.blen[st] = bs_hit[b + st] ? bs_len[b + st] : 0u;
        REC.bdeg[st] = bs_deg[b + st];
    }
}
static void sw_stab_step(uint32_t pat);
/* LOAD TEST: the reels' clock. Each reel its own length in beats, a note (or a stack) twice a pass, each held to the
 * next, so the notes overlap as a tape loop's would; the lengths prime, so they never line up (the load at its worst
 * when several turn over together) */
static const uint8_t RL_LEN[6] = {13, 17, 19, 23, 29, 31};
static const int8_t RL_NOTE[6][2] = {{0, 7}, {12, 10}, {3, 5}, {-5, -2}, {15, 19}, {7, 14}};
static const int8_t RL_STACK[4] = {0, 7, 12, 19};
static uint32_t rl_beat[6];
static void rl_step(void)
{
    static uint32_t on;
    uint32_t i, n = sw_kv[K_RT_REELS] > 6u ? 6u : sw_kv[K_RT_REELS];
    if (!sw_groove || !n) { if (on) { on = 0; reels_off(E.reels); for (i = 0; i < 6u; i++) rl_beat[i] = 0; } return; }
    on = 1;
    if (sw_step & 3u) return;                           /* on the beat */
    for (i = 0; i < n; i++) {
        uint32_t len = RL_LEN[i], half = (len + 1u) / 2u, at = rl_beat[i]++ % len, s;
        if (at != 0u && at != half) continue;
        {
            float hold = (float)(at ? len - half : half) * 4.0f * sw_step_s;
            int base = (int)sw_root + RL_NOTE[i][at ? 1 : 0];
            for (s = 0; s <= sw_kv[K_RT_STACK] && s < 4u; s++) reels_note(E.reels, (float)(base + RL_STACK[s]), 0.7f, hold);
        }
    }
}
static void sw_step_on(void)                            /* the next 16th: PLAY's groove, ANSWER */
{
    uint32_t pat = knob[K_PATTERN] < PATTERNS ? knob[K_PATTERN] : 0u;
    sw_step = (sw_step + 1u) & 15u;
    if (!sw_step) sw_bars++;
    if (hq_pend && !(sw_step & 3u)) { hq_pend = 0; ln_hold_apply(hq_want); }   /* HOLD on the beat */
    if (mu_pend && !sw_step) { mu_on = mu_want; mu_pend = 0; }               /* MUTE on the bar line */
    an_tick();
    rl_step();                                          /* LOAD TEST */
    if (!sw_groove) { sw_gate_left = 0; sw_pend = 0; dr_pend = 0; bs_pend = 0; if (bs_left) { bs_left = 0; sw_bass_off(); } return; }
    dr_step();
    if (sw_gate_left && --sw_gate_left == 0u) sw_release();
    sw_stab_step(pat);
    bs_step();                                          /* (after this 16th's stab: the bass hears its root) */
}
static void sw_stab_step(uint32_t pat)                  /* this 16th's groove or loop stab */
{
    uint32_t acc;
    if (pat == PAT_LOOP) {                              /* LOOP: its place now */
        uint32_t at = sw_step_now(), src = lp_src(at), rt = src < LP_MAX ? lp_root[src] : 0u;
        if (at == lp_skip) { lp_skip = 0xFFu; return; }
        if (!rt) return;
        {
            int32_t r = (int32_t)rt + (int32_t)sw_kv[K_LP_SHIFT] - 12 + lp_live;
            sw_root = (uint32_t)(r < 24 ? 24 : r > 96 ? 96 : r);
            if (knob[K_KMODE] && lp_vox[src]) {        /* NOTES: the place's voicing, moved as its root is */
                sw_own = lp_vmask[(lp_vox[src] - 1u) % 3u];
                E.chord.p.own = sw_own; E.chord.p.own_shift = (int)sw_root - (int)rt;
            }
        }
        sw_loop_gate = lp_len[src]; sw_loop_vel = lp_vel[src] ? lp_vel[src] : 1u;
        if ((sw_step & 1u) && sw_kv[K_SWING]) {
            sw_pend = 1u + (uint32_t)((float)sw_f16 * 0.04f * (float)sw_kv[K_SWING]);
            sw_pend_vel = 0;
        } else sw_groove_stab(0);
        return;
    }
    sw_loop_gate = 0; sw_loop_vel = 0;
    if (!((pat_mask(pat) >> sw_step) & 1u)) return;
    acc = sw_step == PAT_ACCENT[pat];
    if ((sw_step & 1u) && sw_kv[K_SWING]) {
        sw_pend = 1u + (uint32_t)((float)sw_f16 * 0.04f * (float)sw_kv[K_SWING]);   /* frames, Q8 */
        sw_pend_vel = acc;
    } else sw_groove_stab(acc);
}
static uint32_t mf_lowest(void)
{
    uint32_t w;
    for (w = 0; w < 4u; w++)
        if (mf.held[w]) return w * 32u + (uint32_t)__builtin_ctz(mf.held[w]);
    return 128u;
}
static void mf_notes_off(void)
{
    mf.held[0] = mf.held[1] = mf.held[2] = mf.held[3] = 0;
    mf.gather = 0;
    if (mf.stabbed && sw_live()) sw_release();
    mf.stabbed = 0;
}
static void mf_pulse(uint32_t t, uint32_t src)
{
    uint32_t d = t - mf.last;
    if (sw_sync == src && d < MF_LOST) {
        float iv = (float)d;
        mf.iv = mf.iv > 0.0f ? mf.iv + (iv - mf.iv) * 0.08f : iv;   /* about a beat's pulses */
        float f = 6.0f * mf.iv * (256.0f / (float)MF_TICKS_FRAME);
        f = fm_clampf(f, 44100.0f * 60.0f * 256.0f / (300.0f * 4.0f), 44100.0f * 60.0f * 256.0f / (30.0f * 4.0f));
        sw_f16 = (uint32_t)f;
    } else if (sw_sync != src) {
        if (sw_sync && t - mf.last < MF_LOST) return;  /* another source is followed: this one waits */
        sw_sync = src; mf.iv = 0.0f;
    }
    mf.last = t;
    if (++mf.pc >= 6u) { mf.pc = 0; sw_q8 = 0; sw_step_on(); }
    else sw_q8 = mf.pc * (sw_f16 / 6u);
}
static void mf_cc(uint32_t c, uint32_t v)
{
    uint32_t k, hit = 0;
    fd_last = c << 8 | v; fd_n++;
    for (k = 0; k < FD_SLOTS; k++)                      /* FADERS' links first */
        if (fd_cc[k] == c) { sw_cc_knob[fd_tgt[k]] = (uint8_t)(v + 1u); hit = 1; }
    if (hit) return;
    for (k = 0; k < sizeof MIDI_CC_KNOB / sizeof MIDI_CC_KNOB[0]; k++)
        if (MIDI_CC_KNOB[k][0] == c) { sw_cc_knob[MIDI_CC_KNOB[k][1]] = (uint8_t)(v + 1u); return; }
    if (c == MC_THROW && v >= 64u) sw_throw();
    else if (c == MC_PURGE && v >= 64u) delay_purge(&E.delay);
    else if (c == MC_HOLD) sw_cc_hold = (uint8_t)(v >= 64u ? 2u : 1u);
    else if (c >= MC_HOLD_A && c < MC_HOLD_A + 4u) sw_cc_line[c - MC_HOLD_A] = (uint8_t)(v >= 64u ? 2u : 1u);
    else if (c == MC_REVERSE) sw_cc_rev = (uint8_t)(v >= 64u ? 2u : 1u);
    else if (c == MC_MUTE_DRUMS || c == MC_MUTE_BASS) sw_cc_mute[c - MC_MUTE_DRUMS] = (uint8_t)(v >= 64u ? 2u : 1u);
    else if (c == 123u) mf_notes_off();
}
static void sw_midi(void)                               /* the events due by this block */
{
    uint32_t left = 64u;
    if (midi_in_overflow) {                             /* a lost note-off must never leave a chord ringing */
        mi_r = mi_w;
        mf_notes_off();
        RING_PUBLISH();
        midi_in_overflow = 0;
    }
    while (mi_r != mi_w && left--) {
        uint32_t at = mi_r % MQ, pkt = midi_in_q[at], st = (pkt >> 8) & 0xFFu, t = midi_in_time[at];
        uint32_t src = midi_in_source[at] == 2u ? 2u : 1u, d1 = (pkt >> 16) & 0x7Fu, d2 = (pkt >> 24) & 0x7Fu;
        if (midi_render_timed && (int32_t)(t - midi_render_time) > 0)
            break;                                      /* (not yet: a later block's) */
        mi_r++;
        if (st == 0xF8u) mf_pulse(t, src);
        else if (st == 0xFAu || st == 0xFBu) {          /* Start, Continue */
            if (sw_sync && sw_sync != src && t - mf.last < MF_LOST) continue;
            sw_sync = src;
            if (st == 0xFAu) { sw_step = 15u; mf.pc = 5u; sw_q8 = sw_f16 - 1u; }   /* the next pulse: the top */
            sw_groove = 1;
        } else if (st == 0xFCu) {                       /* Stop */
            if (sw_sync && sw_sync != src) continue;
            sw_groove = 0;
            sw_release();
        } else if (st == 0xF2u) {                       /* Song Position: in 16ths */
            sw_step = ((d1 | d2 << 7) + 15u) & 15u; mf.pc = 5u; sw_q8 = sw_f16 - 1u;
        } else if ((st & 0xF0u) == 0x90u && d2) {
            mf.held[d1 >> 5] |= 1u << (d1 & 31u);
            if (!mf.gather) mf.low_vel = 0;
            if (d2 > mf.low_vel) mf.low_vel = d2;
            mf.last_note = d1;
            mf.gather = 4u;                             /* ~3 ms: the chord's other notes */
        } else if ((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u) {
            mf.held[d1 >> 5] &= ~(1u << (d1 & 31u));
            if (mf_lowest() == 128u && !mf.gather) {
                if (mf.stabbed && sw_live()) { sw_release(); an_release(); }
                mf.stabbed = 0;
            }
        } else if ((st & 0xF0u) == 0xB0u)
            mf_cc(d1, d2);
        RING_PUBLISH();
    }
    if (mf.gather && !--mf.gather) {                    /* the chord gathered: its lowest note is the root */
        uint32_t r = mf_lowest();
        if (r == 128u) r = mf.last_note;                /* (a chord shorter than the gathering) */
        while (r < 36u) r += 12u;
        while (r > 71u) r -= 12u;
        sw_root = r;
        if (sw_live()) {                                /* (stopped, or HAND: the notes play) */
            sw_stab((int)r, 0.5f + 0.5f * (float)mf.low_vel / 127.0f);
            rec_stab(&REC, sw_vpos16());
            mf.stabbed = 1;
            an_hear(r, mf.low_vel, 0);
            if (mf_lowest() == 128u) { sw_release(); mf.stabbed = 0; }
        }
    }
    if (sw_sync && (int32_t)(midi_render_time - mf.last) > (int32_t)MF_LOST)
        sw_sync = 0;                                    /* the clock stopped: the bar runs on at its tempo */
}

/* USB IN: the computer's audio for the echoes, read from the platform's playback ring ahead of ua_audio, which then
 * moves past it (and mixes it in dry at DRY, app_audio_usb_q12). Only what has arrived; silence otherwise */
static uint32_t usb_in_have, usb_in_at;
SW_INLINE void usb_in_take(uint32_t j)
{
    uint32_t i;
#if MELODEE_USB_AUDIO
    if (usb_in_have > j) {
        for (i = 0; i < BLOCK; i++) {
            uint32_t p = ((usb_in_at + j + i) & (UA_RING - 1u)) * 2u;
            int ok = j + i < usb_in_have;
            E.in_l[i] = ok ? (float)ua.play[p] * (0.4f / 32768.0f) : 0.0f;
            E.in_r[i] = ok ? (float)ua.play[p + 1u] * (0.4f / 32768.0f) : 0.0f;
        }
        return;
    }
#endif
    (void)j;
    for (i = 0; i < BLOCK; i++) E.in_l[i] = E.in_r[i] = 0.0f;
}
static SW_HOT void app_audio_block(int32_t *out, uint32_t n, uint32_t t_out)
{
    uint32_t i, j;
    (void)t_out;
    usb_in_have = 0;
#if MELODEE_USB_AUDIO
    if (ua.play_alt && ua.play_ready && usb.up && usb.config && !usb.suspended) {
        usb_in_at = ua.pr;
        usb_in_have = *(volatile uint32_t *)&ua.pw - usb_in_at;
        if (usb_in_have > UA_RING) usb_in_have = 0;     /* (a reset under way) */
    }
#endif
    while (ev_r != ev_w) {                              /* the main loop's events */
        uint32_t e = ev_q[ev_r & 15u];
        ev_r++;
        switch (e >> 8) {
        case EV_STAB: sw_stab((int)(e & 0xFFu), 0.85f); rec_stab(&REC, sw_vpos16()); an_hear(e & 0xFFu, 108u, 0); break;
        case EV_RELEASE: sw_release(); an_release(); break;
        case EV_THROW: sw_throw(); break;
        case EV_RETUNE: sw_retune(); break;
        case EV_PAD_OFF: pad_off(&E.pad); break;        /* (INIT: the pad lets go, its +PAD notes too) */
        case EV_PAD_NOTES: pad_room(&E.pad, E.pad.room); break;   /* (PAD NOTES turned: the held chord as many notes now) */
        case EV_BASS: sw_bass_note((int)(e & 0x7Fu), 1.0f, (int)(0.3f * SR)); E.bass.hz = E.bass.hz_to; break;   /* (BSTEP: the note placed, heard) */
        default: delay_purge(&E.delay); break;
        }
    }
    sw_midi();
    float vol = (float)sw_master * (32767.0f / 1024.0f);
    for (j = 0; j + BLOCK <= n; j += BLOCK) {
        /* the bar turns always (the record); PLAY: stabs on the offbeat eighths (16ths 2, 6, 10, 14), a 16th long.
         * Following a clock, its pulses turn the 16ths (mf_pulse): the frames only move the needle between them */
        uint32_t f = sw_f16;
        if (sw_restart) { sw_restart = 0; sw_step = 15u; sw_q8 = f - 1u; sw_bars = 0xFFFFFFFFu; mo_pc = 6u; }   /* the next frames: the bar's top */
        sw_q8 += BLOCK * 256u;
        if (sw_sync) {
            uint32_t lim = (mf.pc + 1u) * (f / 6u);
            if (sw_q8 >= lim) sw_q8 = lim - 1u;
        } else {
            mo_pulses(f, sw_q8 < f ? sw_q8 : f - 1u);   /* MIDI OUT's clock: this 16th's pulses, then the next's */
            if (sw_q8 >= f) {
                sw_q8 -= f;
                if (sw_q8 >= f) sw_q8 = 0;
                sw_step_on();
                mo_pc = 0;
                mo_pulses(f, sw_q8);
            }
        }
        mo_block();
        if (bs_pend) {                                  /* the bass's swung 16th, the same */
            if (bs_pend <= BLOCK * 256u) {
                bs_pend = 0;
                if (sw_groove) { sw_bass_note((int)(bs_pend_note & 0x7Fu), bs_pend_note & 0x100u ? 1.0f : 1.0f - 0.02f * sw_kf[K_BS_ACCENT], (int)bs_pend_hold); if (bs_pend_note & 0x200u) E.bass.hz = E.bass.hz_to; }
            }
            else bs_pend -= BLOCK * 256u;
        }
        if (dr_pend) {                                  /* the drums' swung 16th, held back as the stab */
            if (dr_pend <= BLOCK * 256u) { dr_pend = 0; if (sw_groove) dr_play(dr_pend_hits); }
            else dr_pend -= BLOCK * 256u;
        }
        if (sw_pend) {                                  /* a swung stab, held back */
            if (sw_pend <= BLOCK * 256u) { sw_pend = 0; if (sw_groove) sw_groove_stab(sw_pend_vel); }
            else sw_pend -= BLOCK * 256u;
        }
        {   /* the LFOs synced: their phase from the bar (64 bars hold every cycle a whole number of times) */
            float len = sw_lfo_len, len2 = sw_lfo2_len;
            float pos = (float)((sw_bars & 63u) * 16u + sw_step) + (float)(sw_q8 < f ? sw_q8 : f - 1u) / (float)f;
            if (len > 0.0f) {
                float ph = pos / len;
                E.chord.p.lfo_lock = ph - (float)(int)ph;
            } else E.chord.p.lfo_lock = -1.0f;
            if (len2 > 0.0f) {
                float ph = pos / len2;
                E.chord.p.lfo2_lock = ph - (float)(int)ph;
            } else E.chord.p.lfo2_lock = -1.0f;
        }
        usb_in_take(j);
        sw_render();
        sw_vis_turn(f);
        {   /* PAD MOVE: TONE swept up and back, a smooth cycle over MOVE RATE's bars, from the bar line while PLAY
             * runs (stopped: on at the tempo, from where it was) */
            static float ph;
            float bars = (float)PD_RATE_BARS[sw_kv[K_PD_RATE] < PD_RATES ? sw_kv[K_PD_RATE] : 1u];
            if (sw_groove) ph = ((float)(sw_bars % (uint32_t)bars) + (float)sw_pos16() * (1.0f / 65536.0f)) / bars;
            else { ph += (float)BLOCK / (44100.0f * 16.0f * sw_step_s * bars); if (ph >= 1.0f) ph -= 1.0f; }
            E.pad.mv = E.pad.move * (0.5f - 0.5f * fm_cosf(6.2831853f * ph));
        }
        E.tape.p.rev_hz = rv_v;                         /* SURFACE: WARP once a turn; the crackle while the record turns */
        E.tape.p.turn = rv_run && rv_vrun > 0.0f ? fm_minf(1.0f, rv_v / rv_vrun) : 0.0f;
        rec_cut(&REC, sw_vpos16(), E.delay.vis, E.delay.vis_n, E.m.wet);   /* the echoes cut into the grooves */
        E.delay.vis[0] = E.delay.vis[1] = E.delay.vis[2] = E.delay.vis[3] = 0.0f;
        E.delay.vis_n = 0;
        for (i = 0; i < BLOCK; i++) {                   /* Q15 (the platform's -6 dBFS ceiling), the master knob */
            out[2u * (j + i)] = (int32_t)(fm_clampf(sw_L[i], -1.0f, 1.0f) * vol);
            out[2u * (j + i) + 1u] = (int32_t)(fm_clampf(sw_R[i], -1.0f, 1.0f) * vol);
        }
    }
}
#if MELODEE_USB_AUDIO
static const int32_t *app_audio_stems(void) { return 0; }   /* (the computer records Soft Wax's stereo mix) */
static uint32_t app_audio_usb_q12(void) { return (uint32_t)(sw_kf[K_IN_DRY] * (4096.0f / 20.0f)); }   /* USB IN: DRY */
#endif
static void app_audio_post(int32_t *out, uint32_t n) { (void)out; (void)n; }
/* too much for the FM-1 (two blocks in a row over 92 %, or one over 97 %): a note goes (the pad's first, then the stab's),
 * at most one every 40 ms so that each one's effect shows first, and chord_on keeps to the notes that fitted
 * (E.chord.room). A note comes back after a second under 88 %: under the line it was shed at, with a margin, so a load
 * sitting at 80-90 % with drums and bass gets its notes back (Theo: the pad faded more often than not). If one comes
 * back only to be shed again within 3 s, the next waits twice as long (up to 8 s); 8 s with nothing shed, a second
 * again. Another ENGINE starts afresh */
static uint32_t sw_shed_n;                              /* notes let go so (the tests) */
static void sw_overload(uint32_t q8)
{
    static uint32_t over, wait, calm, eng = 99u, need = 1u, since_back = 0xFFFFFFFFu, since_shed = 0xFFFFFFFFu;
    const uint32_t S = 44100u / HALF_FRAMES;            /* (halves a second) */
    if (E.chord.p.engine != (int)eng) { eng = (uint32_t)E.chord.p.engine; E.chord.room = VOICES; E.pad.room = PAD_NOTES; calm = 0; need = 1u; }
    if (since_back != 0xFFFFFFFFu) since_back++;
    if (since_shed != 0xFFFFFFFFu) since_shed++;
    over = q8 >= 236u ? over + 1u : 0u;
    if (wait) wait--;
    else if (over >= 2u || q8 >= 248u) {
        int n = chord_count(&E.chord), p = pad_count(&E.pad);
        uint32_t was = sw_shed_n;
        if (p > 1) { pad_shed(&E.pad, p - 1); E.pad.room = p - 1; sw_shed_n++; }   /* (the pad's notes go first, down to one) */
        else if (n > 1 && chord_shed(&E.chord, n - 1)) { sw_shed_n++; E.chord.room = n - 1; }
        else if (p) { pad_shed(&E.pad, 0); E.pad.room = 0; sw_shed_n++; }   /* (then the stab's, then the pad's last) */
        wait = 44100u * 40u / 1000u / HALF_FRAMES + 1u;   /* (40 ms: a drum hit's spike passes before the next goes) */
        if (sw_shed_n != was) {
            if (since_back < 3u * S && need < 8u) need *= 2u;   /* (back, and shed again soon: wait longer next time) */
            since_shed = 0; since_back = 0xFFFFFFFFu; calm = 0;
        }
    }
    if (since_shed != 0xFFFFFFFFu && since_shed >= 8u * S) need = 1u;   /* (a quiet stretch: a second again) */
    calm = q8 < 225u ? calm + 1u : 0u;                  /* (88 %: under the shedding line, 92 %, with a margin) */
    if (calm >= need * S) {                             /* calm long enough: a note back, the stab's first, then the pad's,
                                                         * sounding again at once if its chord still holds (pad_room) */
        calm = 0;
        if (E.chord.room < VOICES) { E.chord.room++; since_back = 0; }
        else if (E.pad.room < PAD_NOTES) { pad_room(&E.pad, E.pad.room + 1); since_back = 0; }
    }
}
static uint32_t app_audio_done(uint32_t all)
{
    uint32_t q8 = all / FM1_TICKS_PER_US * 256u / (HALF_FRAMES * 1000000u / 44100u);
    sw_cpu_q8 = q8 > sw_cpu_q8 ? q8 : sw_cpu_q8 - ((sw_cpu_q8 - q8) >> 6);   /* the peak, falling slowly */
    sw_overload(q8);
    return q8;
}

#include "audio.c"
#include "fm1_flash.h"
#include "storage_hw.c"
static int pr_erase(uint32_t off)                       /* as st_erase: the sound stops for the erase (0.05 - 0.3 s) */
{
    uint32_t took, f;
    int rc;
    if (off != PR_MAIN) return -8;
    f = irq_save();
    audio_silence();
    fm1__led_lines(0);
    rc = FL_FAR(fl_erase4k_ram)(off, &took);
    irq_restore(f);
    return rc;
}
static int pr_prog(uint32_t off, const void *src, uint32_t n)
{
    if (!FL_IN(off, n, PR_MAIN, PR_MAIN + PR_LEN)) return -8;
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
    pr_boot();
}
static int app_flash_ok(void) { return flash_ok; }

#include "main.c"
