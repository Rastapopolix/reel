/* SPDX-License-Identifier: GPL-3.0-only
 * Reel's instrument: the engine (dsp/), the tape, the knobs and pages, the keys, the screen, the presets, MIDI and the
 * audio block, without the FM-1. app/app.c includes it inside Tessera's FM-1 platform; Andamento's family host
 * (github.com/Rastapopolix/andamento-fw, platform/family/reel.c) includes it with its own stand-ins for that platform's
 * names: the library's (str_len, str_cpy, fmt_int, memset), the time (fm1_ms, irq_save, FM1_TICKS_PER_US,
 * MIDI_TICKS_PER_MS, HALF_FRAMES), the panel (fm1_in, fm1_input_edges, fm1_enc_take, fm1_led_key, the dim plane), PANEL
 * (pn, pn_*), the screen (ux, cv_begin, cv_blit, cv_px, cv_work, gfx_forget, lcd_fill, draw_text_box, MO_FONT), MIDI in
 * and out (midi_in_q .., midi_out_event, RING_PUBLISH), SysEx (sw_sx, ota_wire_send), the second core
 * (audio_worker_submit, audio_worker_join), the USB host and audio (uh_*, ua, usb: behind their switches), the flash
 * (st_read, pr_erase, pr_prog, PR_LOW, PR_MAIN) and the audio arena (_resource_start, _resource_end). A host may also set
 * RL_SR, SR, DR, MF_TICKS_FRAME and RL_STRIPS. */
#ifndef RL_STRIPS
#define RL_STRIPS 0                                     /* the deck as six strips, not rings (rings.c rg_sdeck): Andamento's; off on the FM-1 */
#endif
#ifndef RL_SR
#define RL_SR 44100u                                    /* the rate, frames a second (a host can set its own: Andamento 48 kHz; dsp.h SR, DR too) */
#endif

#include "../dsp/notes.c"
#include "../dsp/delay.c"
#include "../dsp/space.c"
#include "../dsp/drums.c"
#include "../dsp/reels.c"
#include "../dsp/engine.c"
#include "record.c"
#include "tape.c"                                       /* the reels' loops of notes */
static void rl_head_frame(void);
static void rl_set_frame(void);
static void sh_frame(void);                             /* (shed.c) */
static void mx_frame(void);
static void rl_trim(int32_t st);
static float rl_deck(void);
static uint32_t tr_reel;                                /* (SAVE + LOOP LENGTH: the reel being cut + 1) */
static void rl_move(uint32_t which, uint32_t save);
static void rl_open_close(void);
static void rl_auto_frame(void);
static uint32_t rl_auto_bars(uint32_t rate) { return 32u - rate * 3u / 2u; }   /* AUTO RATE: a new loop every 32 .. 2 bars */
static void rl_place_turn(int32_t st);
static float rl_rev_at(const RlReel *r, const RlNote *e, float fl, float tail);

#ifndef _resource_end                                   /* (a host can give its own: Andamento) */
extern uint8_t _resource_start[], _resource_end[];     /* the audio working arena (app.ld): the delay's pool */
#endif
static Engine E;                                        /* (.bss: in the pool it took the audio arena below its worst case, 2026-12-22) */
static Record REC;                                      /* the main screen (record.c) */
static volatile uint32_t sw_cpu_q8, sw_cpu_peak_q8;     /* the audio's load: 256 = all of a block's time */

/* ---- the knob pages: four knobs a page. SELECT turns the pages; ALGORITHM is CHORD and PRESETS the top reel's SOUND on
 * every page ---- */

#define BPM 72u                                         /* the tempo at power-on; a MIDI clock sets it (sw_f16) */
#define FRAMES_16TH_Q8 ((uint32_t)(RL_SR * 60u * 256u / (BPM * 4u)))   /* 9187.5 frames, Q8 */
static volatile uint32_t sw_f16 = FRAMES_16TH_Q8;       /* a 16th now: frames, Q8 (the audio's; the follower sets it) */
static float sw_step_s = 60.0f / (float)BPM / 4.0f;     /* a 16th as the delay lines take it, seconds (main loop) */

#define DIVS 16                                         /* ECHO TIME: divisions of the tempo, in 16ths (T: triplet, D: dotted) */
static const float DIV16[DIVS] = {0.5f, 2.0f / 3.0f, 1, 4.0f / 3.0f, 1.5f, 2, 8.0f / 3.0f, 3, 4, 5, 16.0f / 3.0f, 6, 7, 8,
                                  12, 16};
static const char *const DIV_NAME[DIVS] = {"1/32", "1/16T", "1/16", "1/8T", "1/16D", "1/8", "1/4T", "1/8D", "1/4",
                                           "5/16", "1/2T", "1/4D", "7/16", "1/2", "1/2D", "1 BAR"};

/* the PULSE: a short loop of 1, 2 or 4 bars under the long reels, a 16th a place: the note it plays (0: none), how
 * long (16ths), how hard, and whether as a chord (CHORD page's, on that note). REC on PULSE or STEPS records what the
 * keys play, each on the nearest QUANTISE place; STEPS writes it a place at a time. It plays whenever PLAY runs; its
 * level is on MIX */
#define LP_MAX 64u
static const uint8_t LP_BARS[3] = {1, 2, 4};
static const char *const LP_BARS_NAME[3] = {"1 BAR", "2 BARS", "4 BARS"};
static const uint8_t LP_Q[3] = {1, 2, 4};
static const char *const LP_Q_NAME[3] = {"1/16", "1/8", "1/4"};
static volatile uint8_t lp_root[LP_MAX], lp_len[LP_MAX] , lp_vel[LP_MAX];
static volatile uint8_t lp_chord[LP_MAX];                /* 1: a chord on that note */
static volatile uint32_t lp_skip = 0xFFu;              /* a place just recorded (played live): not again this pass */
static uint32_t lp_arm, lp_ask_ms;                      /* REC armed; CLEAR asked "SURE?" at */
static volatile uint32_t rl_arm;                        /* REC armed: the keys onto that reel (its number + 1) */
/* REC onto an empty reel at REC LENGTH BEATS or FREE: the loop is open, its notes kept here, timed from the first, till
 * REC again closes it there (BEATS: up to the next whole beat) */
#define RL_OPEN_N 32u
static struct { float at, len; uint8_t note, vel, key, open; } rl_open[RL_OPEN_N] REC_POOL;
static uint32_t rl_open_on, rl_open_n;                  /* open (onto the reel at rl_arm), its notes */
static float rl_open_t0;                                /* its first note's time on rl_clock (-1: none yet) */
static uint32_t rl_open_run(void) { float d = rl_clock - rl_open_t0; return d > 0.0f ? (uint32_t)d : 0u; }   /* (an open loop's ticks so far; QUANTISE may start it a little on) */
#define RL_DOWN_N 16u                                   /* the notes being recorded, still held */
static struct { float at, clk; uint8_t note, vel, key; } rl_down[RL_DOWN_N];
static uint8_t rl_mute;                                 /* POLY: every reel (1); the last key: the twins (2) */
/* REELS OUT: 0 OFF, 1 .. 16 every reel on that channel, 17 .. 27 each reel on its own: A on N, .. F on N + 5 (N = 1 .. 11) */
/* a crow output's: from CO_REEL on, seven of each kind: the reel at the top's, then A .. F's (kept by number) */
enum { CO_OFF, CO_SWAY, CO_CLOCK, CO_BEAT, CO_START, CO_REEL, CO_PITCH = CO_REEL, CO_GATE, CO_TRIG, CO_ROUND, CO_DRUM };
#define CO_DRUM1 (CO_REEL + 7u * 4u)                     /* then a drum's hits: KICK, SNARE, HATS, PERC (of any DRUMS reel) */
#define CO_MAX (CO_DRUM1 + DR_N - 1u)
/* what Just Friends or W/ plays: every reel, the reel at the top, or one, A .. F (kept by number) */
enum { CV_NONE, CV_REELS, CV_TOP, CV_A, CV_LAST = CV_A + RL_REELS - 1 };
#define MO_REELS_EACH 16u
#define MO_REELS_MAX (MO_REELS_EACH + 11u)
/* MIDI OUT's places (kept by number). KEYS OUT: OFF, ALL (every device, or the computer), DEV 1 .. 4 (the USB host's
 * ports): the keys' and the pulse's notes */
enum { MO_OFF, MO_ALL, MO_TO_N = 6 };
static uint8_t sw_dev_hash[4];                          /* DEV 1 .. 4: a hash of the device each had (presets.c keeps it; sw_devs) */
#define PR_SLOTS 7u                                     /* PRESETS: the slots (presets.c) */
#define FD_SLOTS 32u                                    /* FADERS: CC links (+ the fixed map, MIDI_CC_KNOB) */

/* the settings, four a page, in the pages' order. A name with no text is an empty place: nothing drawn, nothing kept.
 * From K_RL_LEVEL to K_RL_FRZ they show the reel at the top and, turned, set it: the tape is what a preset keeps */
enum { AW_RANDOM, AW_WALK, AW_REPLY, AW_COUNT };        /* AUTO 2's WRITE (kept by number: new ones at the end) */
enum {
    K_DK_SPEED, K_DK_TONE, K_ECHO, K_REVERB,             /* DECK (HOME): every reel at once */
    K_MX_REELS, K_MX_PULSE, K_MX_KEYS, K_IN_DRY,         /* MIX (HOME again) */
    K_ML_A, K_ML_B, K_ML_C, K_ML_D,                      /* MIX A-D: each reel's LEVEL, whichever is at the top (mx_frame) */
    K_ML_E, K_ML_F, K_ML_PULSE, K_ML_KEYS,               /* MIX E-F, and MIX's PULSE and KEYS again, so eight levels are on two pages */
    K_RL_LEVEL, K_RL_PLACE, K_RL_PITCH, K_RL_LEN,        /* REEL: the top reel's level, the head's place, the note there, its length */
    K_RL_SPEED, K_RL_DRIFT, K_RL_LOOP, K_RL_DIR,         /* REEL 2 */
    K_RL_PAN, K_RL_ECHO, K_RL_REV, K_RL_QUANT,           /* REEL 3 */
    K_RL_ARP, K_RL_ORDER, K_RL_SPARE1, K_RL_SPARE2,      /* REEL ARP: a held chord a note at a time */
    K_RL_SOUND, K_RL_TONE, K_RL_ATT, K_RL_REL,           /* VOICE (EDIT): the top reel's sound; the keys play it too */
    K_RL_PASS, K_RL_STAY, K_RL_SPARE3, K_RL_SPARE4,      /* LAYERS (ENV a third time): the top reel's notes fading one by one */
    K_RL_WEAR, K_RL_AGE, K_RL_FRZ, K_DK_AGE,             /* WEAR (ENV): the top reel's, and age added to every reel's */
    K_AG_TONE, K_AG_WAVER, K_AG_DROP, K_AG_GHOST,        /* AGEING (ENV again): what age does, on every reel */
    K_SHED, K_SHED_TO, K_SH_SPARE1, K_SH_SPARE2,         /* SHED (ENV): dropped notes stick to another reel (shed.c) */
    K_SW_RATE, K_SW_DEPTH, K_SW_DEST, K_SW_SPREAD,       /* SWAY (LFO) */
    K_MEET, K_ME_SPARE1, K_ME_SPARE2, K_ME_SPARE3,       /* MEET (LFO again): a bell as loops come round together; when they all do */
    K_EC_TIME, K_FEEDBACK, K_ECHO_TONE, K_WOBBLE,        /* ECHO (FX) */
    K_REV_DECAY, K_RV_SIZE, K_RV_DAMP, K_CHORUS,         /* SPACE (FX again) */
    K_WARP, K_JITTER, K_HISS, K_SATURATE,                /* TAPE (FX a third time): the whole mix's */
    K_TEMPO, K_RC_LEN, K_RC_TWIN, K_LP_QUANT,            /* REC (SEQ) */
    K_CLICK, K_CK_LEVEL, K_CK_SPARE1, K_CK_SPARE2,       /* CLICK (SEQ again): the metronome */
    K_AU_ON, K_AU_RATE, K_AU_DENS, K_AU_RANGE,           /* AUTO */
    K_AU_WRITE, K_AU_LEAP, K_A2_SPARE1, K_A2_SPARE2,     /* AUTO 2: how it writes a loop */
    K_PU_SOUND, K_LP_BARS, K_LP_SHIFT, K_LP_CLEAR,       /* PULSE */
    K_ST_STEP, K_ST_ROOT, K_ST_LEN, K_ST_VEL,            /* STEPS: the pulse's place under the head */
    K_KMODE, K_SCALE, K_KEY, K_TRANSPOSE,                /* KEYS (SEL) */
    K_CHORD, K_SPREAD, K_INVERSION, K_NOTES,             /* CHORD */
    K_IN_SEND, K_IN_REV, K_IN_CUT, K_IN_SPARE,           /* USB IN (GLO): the computer's audio */
    K_DR_BANK, K_DR_X, K_DR_Y, K_DR_DENS,                /* DRUMS (EDIT, a DRUMS reel at the top): the groove (groove.c) */
    K_KICK, K_SNARE, K_HATS, K_PERC,                     /* KIT: the four sounds */
    K_KICK_LVL, K_SN_LVL, K_HAT_LVL, K_PC_LVL,           /* LEVELS */
    K_DS_SPARE, K_SN_SEND, K_HAT_SEND, K_PC_SEND,        /* SENDS: each one's share of the reel's own sends (the kick: none) */
    K_EU_HATS, K_EU_PERC, K_EU_TURN, K_DR_FILL,          /* VARY */
    K_KK_TUNE, K_DR_SWING, K_DF_SPARE1, K_DF_SPARE2,     /* FEEL */
    K_RL_RING, K_RG_SPARE1, K_RG_SPARE2, K_RG_SPARE3,    /* which reel is at the top: ALGORITHM, from any page. On no button's page: here for FADERS and crow */
    K_FD_SLOT, K_FD_CC, K_FD_TGT, K_FD_IN,               /* FADERS: an outside controller's CCs. From here on: not the sound's */
    K_MO_CLOCK, K_MO_CHORDS, K_MO_CH, K_MO_REELS,        /* MIDI (GLO): what goes out; the device's, not a preset's */
    K_CR_1, K_CR_2, K_CR_3, K_CR_4,                      /* CROW (GLO): its four outputs; the device's too (crow.c) */
    K_JF, K_JF_TR, K_JF_LEV, K_JF_HOLD,                  /* JF (GLO): the reels on Just Friends */
    K_WS, K_WS_TR, K_WS_LEV, K_WS_HOLD,                  /* W/ (GLO): the same on W/ synth (JF's four, in its order) */
    K_CI_1, K_CI_2, K_CI_SPARE1, K_CI_SPARE2,            /* CROW IN (GLO): what crow's two inputs move */
    K_PR_SLOT, K_PR_LOAD, K_PR_SAVE, K_PR_START,         /* PRESETS (presets.c) */
    K_COUNT
};
#define PAGES (K_COUNT / 4)
/* what crow's inputs can move: OFF, the four moves, then these. Kept by number: add new ones at the end */
static const char *const CI_MOVE[4] = {"ADD", "FREEZE", "TWIN", "ERASE"};
static const uint8_t CI_T[] = {
    K_DK_SPEED, K_DK_TONE, K_ECHO, K_REVERB, K_MX_REELS, K_MX_PULSE, K_MX_KEYS, K_IN_DRY,
    K_RL_LEVEL, K_RL_SPEED, K_RL_DRIFT, K_RL_DIR, K_RL_PAN, K_RL_ECHO, K_RL_REV, K_RL_RING,
    K_RL_SOUND, K_RL_TONE, K_RL_ATT, K_RL_REL, K_RL_WEAR, K_RL_AGE, K_RL_FRZ, K_DK_AGE,
    K_AG_TONE, K_AG_WAVER, K_AG_DROP, K_AG_GHOST, K_SW_RATE, K_SW_DEPTH, K_SW_DEST, K_SW_SPREAD,
    K_EC_TIME, K_FEEDBACK, K_ECHO_TONE, K_WOBBLE, K_REV_DECAY, K_RV_SIZE, K_RV_DAMP, K_CHORUS,
    K_WARP, K_JITTER, K_HISS, K_SATURATE, K_TEMPO, K_AU_ON, K_AU_RATE, K_AU_DENS, K_AU_RANGE, K_AU_WRITE, K_AU_LEAP,
    K_LP_SHIFT, K_SCALE, K_KEY, K_TRANSPOSE, K_CHORD, K_SPREAD, K_INVERSION,
    K_DR_BANK, K_DR_X, K_DR_Y, K_DR_DENS, K_KICK, K_SNARE, K_HATS, K_PERC, K_KICK_LVL, K_SN_LVL, K_HAT_LVL, K_PC_LVL,
    K_SN_SEND, K_HAT_SEND, K_PC_SEND, K_EU_HATS, K_EU_PERC, K_EU_TURN, K_DR_FILL, K_KK_TUNE, K_DR_SWING, K_RL_QUANT, K_RL_ARP, K_RL_ORDER, K_SHED, K_MEET};
#define CI_TN (sizeof CI_T)
#define CI_MAX (4u + CI_TN)
static const char *const PAGE_NAME[PAGES + 2] = {"DECK", "MIX", "MIX A-D", "MIX E-F", "REEL", "REEL 2", "REEL 3", "REEL ARP", "VOICE", "LAYERS", "WEAR", "AGEING", "SHED", "SWAY", "MEET", "ECHO",
    "SPACE", "TAPE", "REC", "CLICK", "AUTO", "AUTO 2", "PULSE", "STEPS", "KEYS", "CHORD", "USB IN", "DRUMS", "KIT", "LEVELS", "SENDS", "VARY", "FEEL", "RING", "FADERS", "MIDI", "CROW", "JF", "W/", "CROW IN", "PRESETS", "PERFORM", "ABOUT"};
static const char *const PR_KEY_NAME[K_COUNT] = {   /* FROZEN from the first release: FADERS' links are keyed by them (pr_keys).
                                                     * Never change one; a new setting adds its name */
    "DECK SPEED", "DECK TONE", "ECHO", "REVERB",
    "MIX REELS", "MIX PULSE", "MIX KEYS", "USB DRY",
    "FADER A", "FADER B", "FADER C", "FADER D",
    "FADER E", "FADER F", "FADER PULSE", "FADER KEYS",
    "REEL LEVEL", "REEL PLACE", "REEL PITCH", "REEL LENGTH",
    "REEL SPEED", "REEL DRIFT", "REEL LOOP", "SPARE REEL 2",   /* (frozen: DIRECTION took the spare place and keeps its key) */
    "REEL PAN", "REEL ECHO", "REEL REVERB", "REEL QUANTISE",
    "REEL ARP", "REEL ARP ORDER", "SPARE REEL ARP A", "SPARE REEL ARP B",
    "REEL SOUND", "REEL TONE", "REEL ATTACK", "REEL RELEASE",
    "LAYERS PASSES", "LAYERS REC STAYS", "SPARE LAYERS A", "SPARE LAYERS B",
    "REEL WEAR", "REEL AGE", "REEL FREEZE", "DECK AGE",
    "TONE LOSS", "WAVER", "DROPOUTS", "GHOST",
    "SHED", "SHED TO", "SPARE SHED A", "SPARE SHED B",
    "SWAY RATE", "SWAY DEPTH", "SWAY DEST", "SWAY SPREAD",
    "MEET BELL", "SPARE MEET A", "SPARE MEET B", "SPARE MEET C",
    "ECHO TIME", "FEEDBACK", "ECHO TONE", "WOBBLE",
    "RVRB DECAY", "RVRB SIZE", "RVRB DAMP", "CHORUS",
    "WARP", "JITTER", "HISS", "SATURATE",
    "TEMPO", "REC LENGTH", "TWIN DRIFT", "QUANTISE",
    "CLICK", "CLICK LEVEL", "SPARE CLICK A", "SPARE CLICK B",
    "AUTO", "AUTO RATE", "AUTO DENSITY", "AUTO RANGE",
    "AUTO WRITE", "AUTO LEAP", "SPARE AUTO A", "SPARE AUTO B",
    "PULSE SOUND", "BARS", "PULSE SHIFT", "CLEAR",
    "STEP", "ROOT", "LENGTH", "VELOCITY",
    "KEYS MODE", "SCALE", "KEY", "TRANSPOSE",
    "CHORD", "SPREAD", "INVERSION", "NOTES",
    "USB SEND", "USB REVERB", "USB IN LOW CUT", "SPARE USB",
    "DRUM BANK", "DRUM X", "DRUM Y", "DRUM DENSITY",
    "KICK SOUND", "SNARE SOUND", "HATS SOUND", "PERC SOUND",
    "KICK LEVEL", "SNARE LEVEL", "HATS LEVEL", "PERC LEVEL",
    "SPARE DRUM A", "SNARE SEND", "HATS SEND", "PERC SEND",
    "EUCLID HATS", "EUCLID PERC", "EUCLID TURN", "DRUM FILL",
    "KICK TUNE", "DRUM SWING", "SPARE DRUM B", "SPARE DRUM C",
    "REEL RING", "SPARE RING A", "SPARE RING B", "SPARE RING C",
    "SLOT", "CC", "SETS", "IN",
    "CLOCK OUT", "NOTES OUT", "CHORD CHANNEL", "BASS CHANNEL",
    "CROW 1", "CROW 2", "CROW 3", "CROW 4",
    "JF", "JF TRANSPOSE", "JF LEVEL", "JF NOTES",
    "W/", "W/ TRANSPOSE", "W/ LEVEL", "W/ NOTES",
    "CROW IN 1", "CROW IN 2", "SPARE CROW A", "SPARE CROW B",
    "PRESET", "LOAD", "SAVE", "POWER ON"};
static const char *const K_NAME[K_COUNT] = {
    "DECK SPEED", "DECK TONE", "ECHO", "REVERB",
    "REELS LEVEL", "PULSE LEVEL", "KEYS LEVEL", "USB LEVEL",
    "LEVEL A", "LEVEL B", "LEVEL C", "LEVEL D",
    "LEVEL E", "LEVEL F", "PULSE MIX", "KEYS MIX",
    "REEL LEVEL", "HEAD", "PITCH", "NOTE LENGTH",
    "REEL SPEED", "DRIFT", "LOOP LENGTH", "DIRECTION",
    "REEL PAN", "ECHO SEND", "REVERB SEND", "REEL QUANT",
    "REEL ARP", "ARP ORDER", "", "",
    "REEL SOUND", "TONE", "ATTACK", "RELEASE",
    "PASSES", "REC STAYS", "", "",
    "WEAR", "AGE", "FREEZE", "DECK AGE",
    "TONE LOSS", "WAVER", "DROPOUTS", "GHOST",
    "SHED", "SHED TO", "", "",
    "SWAY RATE", "SWAY DEPTH", "SWAY DEST", "SWAY SPREAD",
    "MEET BELL", "", "", "",
    "ECHO TIME", "FEEDBACK", "ECHO TONE", "WOBBLE",
    "DECAY", "SIZE", "DAMP", "CHORUS",
    "WARP", "JITTER", "HISS", "SATURATE",
    "TEMPO", "REC LENGTH", "TWIN DRIFT", "QUANTISE",
    "CLICK", "CLICK LEVEL", "", "",
    "AUTO", "AUTO RATE", "DENSITY", "AUTO RANGE",
    "WRITE", "LEAP", "", "",
    "PULSE SOUND", "BARS", "PULSE SHIFT", "CLEAR",
    "PLACE", "NOTE", "LENGTH", "VELOCITY",
    "KEYS MODE", "SCALE", "KEY", "TRANSPOSE",
    "CHORD", "SPREAD", "INVERSION", "NOTES",
    "USB SEND", "USB REVERB", "USB LOW CUT", "",
    "DRUM BANK", "DRUM X", "DRUM Y", "DRUM DENSITY",
    "KICK SOUND", "SNARE SOUND", "HATS SOUND", "PERC SOUND",
    "KICK LEVEL", "SNARE LEVEL", "HATS LEVEL", "PERC LEVEL",
    "", "SNARE SEND", "HATS SEND", "PERC SEND",
    "EUCLID HATS", "EUCLID PERC", "EUCLID TURN", "DRUM FILL",
    "KICK TUNE", "SWING", "", "",
    "RING", "", "", "",
    "SLOT", "CC", "SETS", "IN",
    "CLOCK OUT", "KEYS OUT", "KEYS CH", "REELS OUT",
    "OUTPUT 1", "OUTPUT 2", "OUTPUT 3", "OUTPUT 4",
    "JUST FRIENDS", "JF TRANSPOSE", "JF LEVEL", "JF NOTES",
    "W/ SYNTH", "W/ TRANSPOSE", "W/ LEVEL", "W/ NOTES",
    "INPUT 1", "INPUT 2", "", "",
    "PRESET", "LOAD", "SAVE", "POWER ON"};
#define KT_KEY 13u                                      /* KICK TUNE at KEY's root (0: OFF, the kick as made; 1 .. 25: KEY-12 .. KEY+12) */
static uint8_t K_MAX[K_COUNT] = {
    24, 20, 20, 20,
    20, 20, 20, 20,
    20, 20, 20, 20,
    20, 20, 20, 20,
    20, 255, 73, 63,
    24, 20, 169, 1,
    20, 20, 20, 3,
    RL_ARPS - 1, AO_COUNT - 1, 0, 0,
    RS_DRUMS, 20, 20, 20,
    RL_PASSES - 1, 1, 0, 0,
    20, 19, 1, 20,
    20, 20, 20, 20,
    20, 1, 0, 0,
    20, 20, SW_DESTS - 1, 20,
    20, 0, 0, 0,
    DIVS - 1, 48, 42, 20,
    40, 20, 20, 20,
    20, 20, 20, 20,
    200, 2, 20, 2,
    2, 20, 0, 0,
    1, 20, 3, 2,
    AW_COUNT - 1, 20, 0, 0,
    RS_COUNT - 1, 2, 24, 1,
    LP_MAX - 1, 48, 15, 20,
    2, SC_TYPES - 1, 11, 24,
    CH_TYPES - 1, 3, 7, CHORD_MAX - 3,
    20, 20, 20, 0,
    7, 20, 20, 20,                                      /* (GR_BANKS - 1) */
    KK_TYPES - 1, SN_TYPES - 1, 20, PC_TYPES - 1,
    20, 20, 20, 20,
    0, 20, 20, 20,
    16, 16, 15, 10,
    KT_KEY + 12, 20, 0, 0,
    RL_REELS - 1, 0, 0, 0,
    FD_SLOTS - 1, 128, K_FD_SLOT - 1, 0,
    1, MO_TO_N - 1, 15, MO_REELS_MAX,
    CO_MAX, CO_MAX, CO_MAX, CO_MAX,
    CV_LAST, 48, 20, 1,
    CV_LAST, 48, 20, 1,
    CI_MAX, CI_MAX, 0, 0,
    PR_SLOTS + 10u - 1u, 1, 1, 1};                    /* (SLOT: the seven, then the built-in A .. J: sounds.c) */
static uint8_t knob[K_COUNT] = {                        /* at power-on */
    RL_SPEED0, 10, 14, 10,
    16, 12, 16, 20,
    16, 16, 16, 16,                                     /* (MIX A-D, E-F: shown, as the reels and MIX have them) */
    16, 16, 12, 16,
    16, 0, 0, 3,                                        /* (REEL: PITCH none; LENGTH a beat) */
    RL_SPEED0, 0, 15, 0,                                /* (REEL 2 .. WEAR: the top reel's, shown) */
    RL_MID, RL_ECHO0, RL_REV0, 0,                       /* (QUANTISE: OFF) */
    0, AO_UP, 0, 0,                                     /* (REEL ARP: OFF) */
    RS_PAD, RL_TONE0, RL_ATT0, RL_REL0,
    0, 1, 0, 0,                                         /* (LAYERS: OFF; REC STAYS) */
    0, 0, 0, 0,
    10, 10, 10, 10,
    0, 0, 0, 0,                                         /* (SHED: OFF) */
    6, 0, SW_TONE, 20,
    0, 0, 0, 0,                                         /* (MEET: no bell) */
    11, 27, 26, 10,                                     /* (ECHO: 1/4D, 54 %) */
    30, 14, 9, 0,
    6, 4, 0, 8,
    BPM - 40u, 0, 2, 0,
    0, 12, 0, 0,                                        /* (CLICK: OFF) */
    0, 16, 1, 1,                                        /* (AUTO: off; a loop every 8 bars; two notes; two octaves) */
    AW_RANDOM, 6, 0, 0,
    RS_BELL, 0, 12, 0,
    0, 0, 1, 16,
    1, SC_MINOR, 0, 12,                                 /* (KEYS: the scale's notes) */
    CH_SCALE, SP_OPEN, 0, 2,
    10, 4, 4, 0,
    0, 10, 10, 12,                                      /* (DRUMS: AMBIENT, soft clicks) */
    KK_SOFT, SN_STICK, 10, PC_SHAKER,
    16, 11, 7, 9,
    0, 16, 10, 14,
    0, 0, 0, 0,
    KT_KEY, 0, 0, 0,
    0, 0, 0, 0,                                         /* (RING: A at the top) */
    0, 32, K_DK_SPEED, 0,
    0, MO_OFF, 0, 0,
    CO_OFF, CO_OFF, CO_OFF, CO_OFF,
    0, 24, 20, 0,
    0, 24, 20, 0,
    0, 0, 0, 0,
    0, 0, 0, 1};
static uint32_t lp_places(void) { return 16u * LP_BARS[knob[K_LP_BARS] % 3u]; }
static uint32_t lp_count(void) { uint32_t i, n = 0; for (i = 0; i < LP_MAX; i++) n += lp_root[i] != 0; return n; }
/* QUANTISE on the loop as it plays: the notes stay where they were played (lp_*), and each place on QUANTISE's grid
 * plays the note nearest it, rounded as REC rounds (half up); two on one place: the nearer, then the earlier. 1/16:
 * every place as it is. So turning QUANTISE moves a recorded pulse, and turning it back puts the notes back (Theo).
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
static const char *const SPREAD_NAME[4] = {"CLOSE", "DROP 2", "OPEN", "WIDE"};
static const char *const SCALE_NAME[SC_TYPES] = {"MINOR", "DORIAN", "PHRYG", "MAJOR", "MIXOLYD", "LYDIAN", "HARMMIN",
                                                 "PENTMIN", "PENTMAJ"};
static const char *const SW_DEST_NAME[SW_DESTS] = {"TONE", "LEVEL", "PAN", "ECHO", "PITCH"};
static const char *const SOUND_NAME[RS_SOUNDS] = {"PAD", "SINE", "FM", "FILTER", "ORGAN", "BELL", "REED", "DRUMS"};
#define GR_BANKS 8u                                     /* DRUMS' BANK (groove.c; kept by number: new ones at the end) */
static const char *const GR_NAME[GR_BANKS] = {"AMBIENT", "DUB", "AFRO", "DOWNTEMPO", "HALFTIME", "MINIMAL", "GAMELAN", "MOTORIK"};
static const uint8_t GR_GM[DR_N] = {36, 38, 42, 56};    /* General MIDI's, for REELS OUT and KEYS OUT: kick, snare, closed hat, cowbell */
static const char *const KK_NAME[KK_TYPES] = {"THUMP", "SOFT", "DUB", "PUNCH", "DRIVEN", "HARD"};
static const char *const SN_NAME[SN_TYPES] = {"BLOCK", "WOOD", "CLAVE", "STICK", "RIM", "SNARE"};
static const char *const PC_NAME[PC_TYPES] = {"TICK", "WOOD", "LOW", "TOM", "SHAKER"};
/* the dials' labels (six letters at most) and which knobs show a list value (boxed) rather than a dial */
static const char *const K_SHORT[K_COUNT] = {        /* four letters, as Tessera MIDI's; no two alike */
    "DSPD", "DTON", "ECHO", "RVRB",
    "RLS", "PULS", "KLVL", "USB",
    "A", "B", "C", "D",
    "E", "F", "PLS", "KEYS",
    "LVL", "HEAD", "PTCH", "NLEN",
    "SPD", "DRFT", "LOOP", "DIR",
    "PAN", "ESND", "RSND", "RQNT",
    "ARP", "ORDR", "", "",
    "SND", "TONE", "ATK", "REL",
    "PASS", "STAY", "", "",
    "WEAR", "AGE", "FRZ", "DAGE",
    "TLOS", "WAVR", "DROP", "GHST",
    "SHED", "TO", "", "",
    "SWRT", "SWDP", "SWTO", "SWSP",
    "BELL", "", "", "",
    "TIME", "FDBK", "ETON", "WOB",
    "DCAY", "SIZE", "DAMP", "CHRS",
    "WARP", "JITR", "HISS", "SAT",
    "TMPO", "RLEN", "TDRF", "QUAN",
    "CLCK", "CLVL", "", "",
    "AUTO", "ARAT", "DENS", "ARNG",
    "WRIT", "LEAP", "", "",
    "PSND", "BARS", "SHFT", "CLR",
    "PLCE", "NOTE", "LEN", "VEL",
    "MODE", "SCL", "KEY", "TRNS",
    "CHRD", "SPRD", "INV", "NUM",
    "USND", "UREV", "UCUT", "",
    "BANK", "X", "Y", "DDEN",
    "KICK", "SNAR", "HATS", "PERC",
    "KKLV", "SNLV", "HTLV", "PCLV",
    "", "SNSD", "HTSD", "PCSD",
    "EUHT", "EUPC", "EUTN", "FILL",
    "KTUN", "SWNG", "", "",
    "RING", "", "", "",
    "SLOT", "CC", "SETS", "IN",
    "CLK", "KOUT", "KCH", "RLOT",
    "OUT1", "OUT2", "OUT3", "OUT4",
    "JF", "JFTR", "JFLV", "JFNT",
    "W/", "W/TR", "W/LV", "W/NT",
    "IN1", "IN2", "", "",
    "PRST", "LOAD", "SAVE", "BOOT"};
static uint32_t st_edit_ms;                             /* STEPS: the same (STEP, ROOT, LENGTH, VEL turned, a key) */
static uint32_t st_hear;                                /* STEPS: NOTE turned stopped: heard once it rests */
static int sw_is_list(uint32_t k)
{
    switch (k) {
    case K_RL_SOUND: case K_RL_FRZ: case K_RL_DIR: case K_RL_QUANT: case K_RL_ARP: case K_RL_ORDER: case K_RL_PASS: case K_RL_STAY: case K_RL_RING: case K_SHED_TO: case K_SW_DEST: case K_EC_TIME: case K_RC_LEN: case K_LP_QUANT: case K_CLICK: case K_AU_ON: case K_AU_WRITE: case K_PU_SOUND: case K_LP_BARS:
    case K_LP_CLEAR: case K_ST_ROOT: case K_ST_LEN: case K_KMODE: case K_SCALE: case K_KEY: case K_CHORD: case K_SPREAD:
    case K_DR_BANK: case K_KICK: case K_SNARE: case K_PERC: case K_KK_TUNE:
    case K_FD_SLOT: case K_FD_CC: case K_FD_TGT: case K_FD_IN: case K_MO_CLOCK: case K_MO_CHORDS: case K_MO_CH: case K_MO_REELS:
    case K_CR_1: case K_CR_2: case K_CR_3: case K_CR_4: case K_JF: case K_JF_HOLD: case K_WS: case K_WS_HOLD: case K_CI_1: case K_CI_2:
    case K_PR_SLOT: case K_PR_LOAD: case K_PR_SAVE: case K_PR_START:
        return 1;
    default: return 0;
    }
}
static uint32_t sw_page;
#define PAGE_PERFORM PAGES                              /* the last page: the macros' targets and depths */
_Static_assert(PAGE_PERFORM == 41, "the page buttons' table (PB_LIST) counts the pages");

/* ---- performance macros: hold one of the five black keys after the four moves and turn KNOB 1-4; each knob moves
 * its target by up to DEPTH (% of the target's range, - turns it down) from where its page left it. Let go: the move
 * glides back (~0.2 s). Press FREEZE while a macro key is held: that key's moves stay (they become the knobs'
 * values). Two macro keys held: their moves add. PERFORM (GLO) sets each one's target and depth ---- */
#define MACROS 5u                                       /* the macro keys (the last two black keys: the mutes) */
#define MC_SLOTS 7u                                     /* FIXED: the macros a preset slot has room for (two spare) */
static const char *const MACRO_NAME[MACROS] = {"AGE", "TAPE", "SPACE", "SPEED", "DARK"};
static uint8_t mc_dest[MC_SLOTS][4] = {
    {K_DK_AGE, K_AG_DROP, K_AG_WAVER, K_HISS}, {K_WARP, K_JITTER, K_WOBBLE, K_SATURATE},
    {K_REVERB, K_REV_DECAY, K_ECHO, K_FEEDBACK}, {K_DK_SPEED, K_DK_SPEED, K_SW_DEPTH, K_SW_RATE},
    {K_DK_TONE, K_ECHO_TONE, K_REVERB, K_MX_PULSE}, {K_DK_TONE, K_DK_TONE, K_DK_TONE, K_DK_TONE}, {K_DK_TONE, K_DK_TONE, K_DK_TONE, K_DK_TONE}};
static int8_t mc_depth[MC_SLOTS][4] = {                 /* (SPEED: down an octave, up an octave) */
    {80, 50, 50, 40}, {70, 70, 50, 60}, {50, 50, 30, 40}, {-50, 50, 60, 60}, {-50, -60, 40, -60}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static float mc_amt[MACROS][4];                         /* each macro knob's turn: 0 .. 1 */
static uint32_t mc_held, mc_keep, mc_last;              /* the macro keys down; FREEZE pressed while they were; the last */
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
    case K_DK_TONE: case K_ECHO: case K_REVERB: case K_MX_REELS: case K_MX_PULSE: case K_MX_KEYS: case K_IN_DRY: case K_DK_AGE:
    case K_AG_TONE: case K_AG_WAVER: case K_AG_DROP: case K_AG_GHOST: case K_SW_RATE: case K_SW_DEPTH: case K_SW_SPREAD:
    case K_FEEDBACK: case K_ECHO_TONE: case K_WOBBLE: case K_REV_DECAY: case K_RV_DAMP: case K_CHORUS:
    case K_WARP: case K_JITTER: case K_HISS: case K_SATURATE: case K_IN_SEND: case K_IN_REV:
        return 1;
    default: return 0;
    }
}
static const char *const CHORD_NAME[CH_TYPES] = {"M7", "M9", "M11", "SUS2", "SUS4", "QUARTAL", "MAJ7", "ADD9", "SCALE"};
static const char *const NOTE_NAME[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

/* BRAKE (SAVE + PLAY while it runs): the deck's motor cut. PLAY stops, but over one beat everything sounding slows and
 * sinks, as a tape does when its motor stops: the reels, the keys, the echoes, all fading; then the echoes are
 * emptied. PLAY during it: the motor back on */
static uint32_t br_on, br_ms, br_len;                   /* braking; since; how long (ms) */
static float br_b = 1.0f;                               /* the speed now, 1 .. 0 */
static volatile float rv_brake_s;                       /* the turn: stop in this many seconds (0: at the bar line) */
static uint32_t sw_br_len(void)                         /* one beat, ms (a quarter to a whole second) */
{
    float ms = 4000.0f * sw_step_s;
    return ms < 250.0f ? 250u : ms > 1000.0f ? 1000u : (uint32_t)ms;
}
static int sw_spare(uint32_t k) { return !K_NAME[k][0]; }   /* an empty place on a page: nothing drawn, nothing kept */
static int sw_no_macro(uint32_t k)                      /* (the top reel's are the tape's; the rest: not to be swept) */
{
    return (k >= K_ML_A && k <= K_RL_FRZ) || k == K_RL_RING || k == K_SHED || k == K_SHED_TO || k == K_MEET || k == K_SW_DEST || k == K_EC_TIME || (k >= K_TEMPO && k <= K_ST_VEL && k != K_LP_SHIFT) ||
           (k >= K_KMODE && k <= K_NOTES) || k == K_DR_BANK || (k >= K_KICK && k <= K_PERC && k != K_HATS) || k == K_KK_TUNE || k >= K_FD_SLOT || sw_spare(k);
}

/* events from the main loop to the audio interrupt (one writer, one reader): a key on (its number, its note, how hard; in
 * the pulse's sound or the top reel's), a key off (0: all), a place of the pulse heard (STEPS) */
enum { EV_KEY, EV_KEY_PULSE, EV_OFF, EV_PULSE };
#define EV_N 64u
static volatile uint32_t ev_q[EV_N];
static volatile uint32_t ev_w, ev_r;
static void ev_put(uint32_t type, uint32_t key, uint32_t note, uint32_t vel)
{
    if (ev_w - ev_r < EV_N) { ev_q[ev_w % EV_N] = type << 24 | key << 16 | note << 8 | vel; RING_PUBLISH(); ev_w++; }
}
/* and back: every note the keys and MIDI played, as the audio played it, for REC, ADD and the pulse's REC (key_take).
 * note 0: that key let go */
#define KQ_N 64u
static volatile struct { float clk, ph; uint8_t key, note, vel, root, chord, pulse; } kq[KQ_N];   /* (root: on a key's first note) */
static volatile uint32_t kq_w, kq_r;

static volatile uint32_t sw_restart;                   /* PLAY pressed: the audio starts the bar at its top */
static volatile uint32_t sw_groove;                     /* PLAY */
static volatile uint8_t sw_cc_knob[K_COUNT];            /* the audio's CCs for the main loop: value + 1 */
/* FADERS: each slot links a CC (any channel; 0xFF none) to a setting. Power-on: the 16n's CCs 32-47 on sixteen
 * settings. MIDI LEARN: hold SAVE, move a controller: its CC goes to the setting last turned (else the page's first) */
static volatile uint8_t fd_cc[FD_SLOTS] = {32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static volatile uint8_t fd_tgt[FD_SLOTS] = {K_MX_REELS, K_MX_PULSE, K_MX_KEYS, K_ECHO, K_REVERB, K_FEEDBACK, K_ECHO_TONE, K_DK_TONE,
    K_DK_SPEED, K_DK_AGE, K_SW_DEPTH, K_SW_RATE, K_WARP, K_HISS, K_REV_DECAY, K_CHORUS};
static volatile uint32_t fd_n, fd_last;                 /* CCs in (a count), the last: CC << 8 | value */
static uint32_t fd_shown = 99u;
static volatile uint8_t sw_cv_in[2];                    /* crow's inputs, 0 .. 5 V as 0 .. 127, + 1 (0: nothing new) */
static volatile uint8_t sw_cc_move;                     /* a move asked by CC 20 .. 23 (+ 1): the main loop makes it */
static volatile uint32_t sw_sync;                       /* the clock followed: 0 none, 1 USB, 2 TRS */

static float sw_k20(uint32_t k) { return 0.05f * sw_kf[k]; }
static float sw_in_cut_hz(uint32_t k) { return 25.0f * fm_exp2f(0.3f * (float)k); }   /* USB IN's LOW CUT: 31 Hz .. 1.6 kHz */
static int8_t sw_octv;                                 /* OCT- / OCT+: every note -1 .. +1 octave (not kept in presets) */
static int sw_transpose(void) { return (int)sw_kv[K_TRANSPOSE] - 12 + 12 * (int)sw_octv; }
static float ec_s = 0.5f; static uint32_t ec_fold;      /* ECHO TIME, seconds; halved this many times to fit the line */

/* the knobs' values into the engine's parameters (main loop; each a single word, so the interrupt sees old or new) */
static float sw_att(uint32_t v) { return 0.002f * fm_exp2f(0.55f * (float)v); }   /* ATTACK: 2 ms .. 4 s */
static float sw_rel(uint32_t v) { return 0.05f * fm_exp2f(0.4f * (float)v); }     /* RELEASE: 50 ms .. 13 s */
static float sw_cut(uint32_t v) { return 200.0f * fm_exp2f(0.3f * (float)v); }    /* TONE: 200 Hz .. 12.8 kHz */
static float rl_rev_s(const RlReel *r)                  /* REVERSE: the swell before each note, seconds: its RELEASE (up to 4 s) */
{
    float s = sw_rel(r->rel);
    return s > 4.0f ? 4.0f : s;
}
static float sw_reel_age(const RlReel *r)               /* how worn it sounds, 0 .. 1: its own age and DECK AGE's */
{
    float a = (rl_layers(r) ? 0.0f : (float)r->age * (1.0f / (float)RL_AGE_MAX)) + sw_k20(K_DK_AGE);   /* (LAYERS: its notes', each its own) */
    return a > 1.0f ? 1.0f : a;
}
static void sw_apply(void)
{
    uint8_t *kv = sw_kv;
    Reels *q = E.reels;
    uint32_t i, r = knob[K_RL_RING] % RL_REELS;
    float dt;
    for (i = 0; i < K_COUNT; i++) {
        int32_t v = (int32_t)knob[i] + (sw_no_macro(i) ? 0 : mc_offset(i));
        kv[i] = (uint8_t)(v < 0 ? 0 : v > (int32_t)K_MAX[i] ? (int32_t)K_MAX[i] : v);
        sw_kf[i] = (float)kv[i] + (kv[i] < K_MAX[i] && sw_is_fine(i) ? 0.125f * (float)knob_f[i] : 0.0f);
    }
    /* the voices: each reel's own, HOME's over them; the keys as the reel at the top; the pulse short */
    dt = fm_exp2f(0.3f * (sw_kf[K_DK_TONE] - 10.0f));
    for (i = 0; i < RL_REELS; i++) {
        const RlReel *e = &rl_reel[i];
        RlBus *b = &q->b[i];
        b->sound = e->sound; b->att = sw_att(e->att);
        if (rl_arp(e)) { float s = 0.4f * (float)rl_arp(e) * sw_step_s * (4.0f / (float)RL_TPB) / (rl_rate(e) * rl_deck()); if (b->att > s) b->att = s; }   /* (REEL ARP: a slow ATTACK would never be heard: it opens in under half a step) */
        b->rel = sw_rel(e->rel);
        if (e->flags & RLF_REV) {                       /* REVERSE: each note's envelope turned round, as a tape played backwards:
                                                         * it swells over what was its RELEASE (rl_rev_s: started that much early)
                                                         * and stops as quickly as it began */
            b->att = 0.45f * rl_rev_s(e); b->rel = sw_att(e->att) < 0.006f ? 0.006f : sw_att(e->att);
        }
        b->cut = sw_cut(e->tone) * dt * fm_exp2f(-3.5f * 0.1f * sw_kf[K_AG_TONE] * sw_reel_age(e));   /* (worn: the top end gone) */
        b->rate = RL_RATE[e->speed < RL_SPEEDS ? e->speed : RL_SPEED0];
        b->pan = ((float)e->pan - (float)RL_MID) / (float)RL_MID;
        b->level = 0.8f * (float)e->level / 16.0f * sw_kf[K_MX_REELS] * (1.0f / 16.0f);
        b->echo = 0.05f * (float)e->echo; b->rev = 0.05f * (float)e->rev;
    }
    {   /* the drums (SOUND's DRUMS): one set of sounds, every DRUMS reel's */
        static const float KKHZ = 36.708f;              /* KICK TUNE: KEY's root from D1 up to C#2, a kick's whatever the key; then semitones */
        DrumSet *d = &q->drums;
        d->kk = kv[K_KICK]; d->sn = kv[K_SNARE]; d->pc = kv[K_PERC]; d->hats = (float)kv[K_HATS] - 10.0f;
        d->kick_hz = kv[K_KK_TUNE] ? KKHZ * fm_exp2f((1.0f / 12.0f) * (float)((int)((kv[K_KEY] % 12u + 10u) % 12u) + (int)kv[K_KK_TUNE] - (int)KT_KEY)) : 0.0f;
        for (i = 0; i < DR_N; i++) { d->level[i] = sw_k20(K_KICK_LVL + i); d->send[i] = i ? sw_k20(K_DS_SPARE + i) : 0.0f; }
    }
    q->b[RB_KEYS] = q->b[r];
    q->b[RB_KEYS].att = sw_att(rl_reel[r].att); q->b[RB_KEYS].rel = sw_rel(rl_reel[r].rel);   /* (the keys play it forwards, REVERSE or not) */
    q->b[RB_KEYS].cut = sw_cut(rl_reel[r].tone) * dt;    /* (played now: not worn) */
    q->b[RB_KEYS].level = 0.8f * (float)rl_reel[r].level / 16.0f * sw_kf[K_MX_KEYS] * (1.0f / 16.0f);
    q->b[RB_PULSE] = (RlBus){ .level = 0.8f * sw_kf[K_MX_PULSE] * (1.0f / 16.0f), .pan = 0.0f, .cut = 1700.0f * dt, .att = 0.004f, .rel = 0.45f, .echo = 0.4f, .rev = 0.4f, .sound = kv[K_PU_SOUND] };
    q->bend = (float)((int)kv[K_DK_SPEED] - (int)RL_SPEED0);
    q->run = br_on ? br_b : 1.0f;
    q->sway.hz = (1.0f / 120.0f) * fm_exp2f(0.3f * sw_kf[K_SW_RATE]); q->sway.depth = sw_k20(K_SW_DEPTH);
    q->sway.dest = kv[K_SW_DEST]; q->sway.spread = sw_k20(K_SW_SPREAD);
    /* the echoes */
    ec_s = DIV16[kv[K_EC_TIME]] * sw_step_s; ec_fold = 0;
    while (ec_s > (float)(E.delay.ln[0].len - 1200) / DR && ec_fold < 4u) { ec_s *= 0.5f; ec_fold++; }
    E.delay.p.time = ec_s; E.delay.p.fb = 0.02f * sw_kf[K_FEEDBACK]; E.delay.p.run = br_on ? br_b : 1.0f;
    E.delay.p.cutoff = 200.0f * fm_exp2f(0.125f * sw_kf[K_ECHO_TONE]); E.delay.p.wobble = sw_k20(K_WOBBLE);
    E.m.echo = 0.1f * sw_kf[K_ECHO];
    /* the room and the machine */
    E.m.rv_level = 0.06f * sw_kf[K_REVERB];
    E.reverb.p.decay = 0.5f * fm_exp2f(0.12f * sw_kf[K_REV_DECAY]);   /* 0.5 .. 14 s */
    E.reverb.p.size = sw_k20(K_RV_SIZE); E.reverb.p.damp = 10000.0f * fm_exp2f(-0.2f * sw_kf[K_RV_DAMP]);
    E.chorus.p.mix = sw_k20(K_CHORUS);
    E.tape.p.wow = sw_k20(K_WARP); E.tape.p.flutter = sw_k20(K_JITTER); E.tape.p.hiss = sw_k20(K_HISS); E.tape.p.drive = sw_k20(K_SATURATE);
    E.in_send = 0.05f * sw_kf[K_IN_SEND]; E.in_rev = 0.05f * sw_kf[K_IN_REV];
    E.in_hp = kv[K_IN_CUT] ? onepole(sw_in_cut_hz(kv[K_IN_CUT]), SR) : 0.0f;
}

static void sw_engine_init(void)
{
    uint32_t bytes = (uint32_t)((uintptr_t)_resource_end - (uintptr_t)_resource_start);
    uint32_t n = bytes / 2u > POOL_SAMPLES ? POOL_SAMPLES : bytes / 2u;
    engine_init(&E, (int16_t *)_resource_start, (int)n);
    E.chorus.p.rate = 0.25f; E.reverb.p.type = RV_HALL;
    sw_apply();
}

/* ---- the keys: F to G, 27 of them; white = notes, black = the reels' moves, the macros, the mutes ---- */

static int sw_key_black(uint32_t k) { return (int)((0x54Au >> ((k + 5u) % 12u)) & 1u); }   /* key 0 is an F */
static uint32_t sw_key_place(uint32_t k)
{
    uint32_t i, n = 0;
    for (i = 0; i < k; i++) n += (uint32_t)(sw_key_black(i) == sw_key_black(k));
    return n;
}
enum { MV_ADD, MV_FREEZE, MV_TWIN, MV_ERASE, MV_COUNT };
static volatile uint8_t rl_lit;                         /* a bit a reel: a note of it played (the audio sets, the screen takes) */
static uint32_t sw_white(uint32_t k) { uint32_t i, w = 0; for (i = 0; i < k; i++) w += !sw_key_black(i); return w; }
/* what a key plays: KEYS MODE NOTES the note itself, SCALE the scale's notes one to a white key (the leftmost F: KEY's
 * tonic), CHORDS a chord on it. TRANSPOSE and OCT- / OCT+ move them all. Into out (MIDI notes), their count */
enum { KM_CHORDS, KM_SCALE, KM_NOTES };                 /* (kept by number) */
static uint32_t kb_chord(int root, uint8_t *out)        /* the CHORD page's chord on root */
{
    NoteParams p = { .type = sw_kv[K_CHORD], .spread = sw_kv[K_SPREAD], .inversion = sw_kv[K_INVERSION], .scale = sw_kv[K_SCALE],
                     .key = sw_kv[K_KEY], .notes = sw_kv[K_NOTES] + 1, .stack = 2, .transpose = 0 };
    float f[CHORD_MAX];
    int i, n = chord_notes(&p, root, f);
    uint32_t c = 0, j;
    for (i = 0; i < n; i++) {
        int t = (int)(f[i] + 0.5f);
        if (t < 0 || t > 127) continue;
        for (j = 0; j < c && out[j] != t; j++) {}
        if (j == c) out[c++] = (uint8_t)t;              /* (one note once) */
    }
    return c;
}
static int kb_root(uint32_t k)                          /* white key k's (0 .. 26) note */
{
    return (sw_kv[K_KMODE] == KM_SCALE ? scale_note(sw_kv[K_SCALE], sw_kv[K_KEY], (int)sw_white(k)) : 41 + (int)k) + sw_transpose();
}
#define SW_BTN_PLAY 12u                                  /* PLAY's matrix id (Tessera's panel default) */
#define SW_BTN_TAP 13u                                   /* REC's: TAP, the tempo */

/* the page buttons (matrix ids, Tessera's panel default): each opens its pages; pressed again, its next page. Back to
 * a button: the page it last showed. Its LED is lit while one of its pages shows. SAVE, tapped: PRESETS, and back */
#define PB_COUNT 9u
enum { PG_DECK, PG_MIX, PG_MIXAD, PG_MIXEF, PG_REEL, PG_REEL2, PG_REEL3, PG_REELARP, PG_VOICE, PG_LAYERS, PG_WEAR, PG_AGEING, PG_SHED, PG_SWAY, PG_MEET, PG_ECHO, PG_SPACE, PG_TAPE, PG_RCREC, PG_CLICK, PG_AUTO, PG_AUTO2,
       PG_PULSE, PG_STEPS, PG_KEYS, PG_CHORD, PG_USBIN, PG_DRUMS, PG_KIT, PG_DLEVELS, PG_DSENDS, PG_VARY, PG_FEEL, PG_RING, PG_FADERS, PG_MIDIOUT, PG_CROW, PG_JF, PG_WS, PG_CROWIN, PG_PRESETS, PG_PERFORM, PG_ABOUT };     /* (PERFORM, ABOUT: past K_COUNT, no settings of their own) */
enum { PB_FX, PB_EDIT, PB_HOME, PB_SEL, PB_ARP, PB_ENV, PB_LFO, PB_GLO, PB_SEQ };
static const uint8_t PB_ID[PB_COUNT] = {2, 6, 8, 3, 10, 4, 5, 7, 11};
/* a button, a job (Reel's own layout, 2026-12-23): HOME every reel at once; ARP the reel at the top; EDIT its sound; ENV
 * how it ages (VOICE, for ATTACK and RELEASE, was here too: Theo took it off, 2026-12-26); LFO slow movement; SEQ how loops are made; FX the room and the machine; SEL the keys; GLO the device.
 * 0xFF ends */
#define PB_MAX 9u                                       /* the most pages under a button (GLO's) */
static const uint8_t PB_LIST[PB_COUNT][PB_MAX] = {
    {PG_ECHO, PG_SPACE, PG_TAPE, 0xFF}, {PG_VOICE, PG_DRUMS, PG_KIT, PG_DLEVELS, PG_DSENDS, PG_VARY, PG_FEEL, 0xFF}, {PG_DECK, PG_MIX, PG_MIXAD, PG_MIXEF, 0xFF}, {PG_KEYS, PG_CHORD, 0xFF},
    {PG_REEL, PG_REEL2, PG_REEL3, PG_REELARP, 0xFF}, {PG_WEAR, PG_AGEING, PG_LAYERS, PG_SHED, 0xFF}, {PG_SWAY, PG_MEET, 0xFF},
    {PG_PERFORM, PG_FADERS, PG_USBIN, PG_MIDIOUT, PG_CROW, PG_CROWIN, PG_JF, PG_WS, PG_ABOUT}, {PG_RCREC, PG_CLICK, PG_AUTO, PG_AUTO2, PG_PULSE, PG_STEPS, 0xFF}};
static uint8_t pb_last[PB_COUNT] = {PG_ECHO, PG_VOICE, PG_DECK, PG_KEYS, PG_REEL, PG_WEAR, PG_SWAY, PG_PERFORM, PG_RCREC};
static uint32_t pb_cur = PB_HOME;                       /* the button last pressed */
static int rl_top_drums(void) { return rl_reel[knob[K_RL_RING] % RL_REELS].sound == RS_DRUMS; }
static uint32_t pb_n(uint32_t b)                        /* how many pages button b has: EDIT's drum pages only with a DRUMS reel at the top */
{
    uint32_t n = 0;
    if (b == PB_EDIT && !rl_top_drums()) return 1u;
    while (n < PB_MAX && PB_LIST[b][n] != 0xFF) n++;
    return n;
}
static uint32_t pb_at(uint32_t b, uint32_t pg)          /* where page pg is in button b's list + 1; 0: not there */
{
    uint32_t j;
    for (j = 0; j < pb_n(b); j++) if (PB_LIST[b][j] == pg) return j + 1u;
    return 0;
}
static uint32_t pb_of(uint32_t pg)                      /* the button page pg is under: the one last pressed, if it has it. PB_COUNT: none */
{
    uint32_t b;
    if (pb_at(pb_cur, pg)) return pb_cur;
    for (b = 0; b < PB_COUNT && !pb_at(b, pg); b++) {}
    return b;
}
/* SELECT: among the pages of the button the page is under (GLO's five, SEQ's four ..), stopping at either end; it
 * never leaves for another button's pages (Theo: turned on, it jumped into the next menu). A page under no button
 * (PRESETS) stays */
static uint32_t sel_move(uint32_t pg, int32_t st)
{
    uint32_t b = pb_of(pg), at, n = 0;
    int32_t to;
    if (b >= PB_COUNT) return pg;
    at = pb_at(b, pg);
    n = pb_n(b);
    to = (int32_t)at - 1 + st;
    return PB_LIST[b][to < 0 ? 0 : to >= (int32_t)n ? (int32_t)n - 1 : to];
}
#define SW_BTN_HOME 8u
#define SW_BTN_PTIME 3u                                  /* SEL, SAVE held: PAGE TIME */
#define SW_BTN_DARK 6u                                   /* EDIT, SAVE held: SCREEN OFF */
#define SW_BTN_LIGHTS 5u                                 /* LFO, SAVE held: LIGHTS */
#define SW_BTN_LOOK 7u                                   /* GLO, SAVE held: the next look (HOME before: too close to SAVE) */
#define SW_BTN_SAVE 9u                                   /* tapped: PRESETS; held: TAP, INIT, UNDO, the look, MIDI LEARN, AUTO .. */
#define SW_BTN_SEQ 11u
static uint32_t sw_step;                                /* (the audio's 16th, defined with the bar's clock) */
#define SW_BTN_OCTDN 0u                                  /* OCT- and OCT+: the keys' roots an octave down, up */
#define SW_BTN_OCTUP 1u
#define sw_oct ((int32_t)sw_octv)                       /* OCT- / OCT+, -1 .. 1 */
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
    if (!sw_sync) sw_f16 = g * RL_SR / 1000u * 64u;    /* a beat's frames / 4, Q8 */
}

/* ---- the platform's hooks: boot ---- */

/* Tessera's WHITE on black; its CHARCOAL on its light paper (tools/gen_ui_palettes.py) */
#define SW_BLACK RGB(0, 0, 0)
#define SW_WHITE RGB(0xF0, 0xF0, 0xF0)
#define SW_CHAR RGB(0x22, 0x22, 0x22)
#define SW_PAPER RGB(0xEC, 0xE8, 0xDC)
static uint8_t sw_day;                                  /* DAY: black on paper; else NIGHT, off-white on near black */
/* PAGE TIME (SAVE + SEL; the device's, as the look; Soft Wax's, 2026-12-24): how long a page's four dials stay up after the
 * last turn, before the deck alone again. STAY: until it is changed back */
#define PTIMES 3u
static const char *const PTIME_NAME[PTIMES] = {"2.5 S", "8 S", "STAY"};
static uint8_t sw_ptime = 1u;                            /* (8 S) */
/* the FM-1's screen may be dark (app.c, device.c): what is touched then only wakes it. Another host has none of it */
#ifndef UI_BTNS
#define UI_BTNS fm1_in.buttons
#define UI_NOTES fm1_in.notes
#define UI_DARK() ((void)0)
#define UI_SHOWN() ((void)0)
enum { ui_shut };
#endif
/* SCREEN OFF (SAVE + EDIT): dark after so long untouched, the sound going on; the battery, as the FM-1 reads it (ABOUT) */
#define DARK_N 5u
static const char *const DARK_NAME[DARK_N] = {"NEVER", "5 MIN", "15 MIN", "30 MIN", "60 MIN"}, *const BATT_NAME[5] = {"LOW", "1 BAR", "2 BARS", "3 BARS", "USB"};
static uint8_t sw_dark;
static int8_t sw_batt = -1;                             /* 0 to 3 bars, 4 on USB, -1 not known */
/* LIGHTS: how bright the 14 buttons are that aren't lit (hal/fm1_input.h's first dim plane): dark, 1/64, 1/16, 1/4, as in the family's other firmware. SAVE + LFO.
 * From 4 on the 27 keys glow with them (Theo 2026-12-29: "as an option") */
#define LIGHTS_N 7u
static const char *const LIGHT_NAME[LIGHTS_N] = {"OFF", "LOW", "MID", "HIGH", "LOW", "MID", "HIGH"};
static uint8_t sw_lights = 2u;
static void lights_glow(uint32_t on)                    /* every frame; on 0: the simulator has the panel, all dark */
{
    static const uint8_t MASK[LIGHTS_N] = {255, 63, 15, 3, 63, 15, 3};
    const int n = sw_lights > 3u ? 41 : 14;
    uint32_t p, r;
    for (p = 0; p < FM1_NCOL; p++) {
        uint32_t m = 0;                                 /* (whole at once: the scan reads it from an interrupt) */
        for (r = 1; r < 5u; r++) if (FM1_KEYMAP[r][p] >= 0 && FM1_KEYMAP[r][p] < n) m |= 1u << r;
        fm1_led_dim[0][p] = (uint8_t)m;
    }
    fm1_led_dim_mask[0] = on ? MASK[sw_lights % LIGHTS_N] : 255u;
}
static uint8_t sw_pal;                                  /* the deck's palette (record.c DK_PAL), in NIGHT and DAY */
static void sw_theme(void)
{
    ux.bg = sw_day ? SW_PAPER : SW_BLACK;
    ux.theme = ux.text = ux.ink = sw_day ? SW_CHAR : SW_WHITE;
    REC.day = sw_day; REC.pal = (uint8_t)(sw_pal % DK_PALS);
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
    static uint8_t crow_was;
    sw_devs();
    if (uh_crow && !crow_was && (!uh.msg || uh.msg == UH_MSG_MIDI || uh.msg == UH_MSG_NOMIDI)) {   /* (a crow just found: said as itself) */
        crow_was = 1; uh.msg = 0;
        uh_said = "CROW OK"; uh_said_ms = fm1_ms ? fm1_ms : 1u;
        return;
    }
    if (!uh_crow) crow_was = 0;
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
static void app_quiet(void) { sw_groove = 0; ev_put(EV_OFF, 0, 0, 0); }

/* ---- the screen: the deck (record.c). Its corners: the page, the top reel and its sound, a knob's value as it
 * turns (else the tempo), PLAY ---- */

static volatile uint32_t sw_cores = 1;                  /* the cores the last audio block used */
static uint32_t sw_init_ms;                             /* INIT pressed at (sw_init) */
static uint32_t un_shown, un_ms;                        /* UNDO (SAVE + OCT-) pressed at: the corner 1.5 s; un_ms 0: there was none */
static uint8_t un_redo;                                 /* 1: UNDO done, the next press is REDO */
static uint32_t sw_dark_ms, sw_low_ms;                 /* SAVE + EDIT pressed at: SCREEN OFF shown 1.5 s; the battery down to its last at */
static uint32_t sw_ptime_ms;                            /* SAVE + SEL pressed at: PAGE TIME shown 1.5 s */
static uint32_t sw_lit_ms;                              /* SAVE + LFO pressed at: LIGHTS shown 1.5 s */
static uint32_t sw_look_ms;                             /* SAVE + GLO pressed at: the look's name shown 1.5 s */
static uint32_t rl_ring_ms;                              /* the ring last turned at: the others dimmed, the foot names the reel, 1.5 s */
static uint32_t rl_said_ms; static char rl_said[10];   /* a move's word (TWIN B, ADD C, ERASED, FROZEN, AUTO ON ..), shown 1.5 s */
static void rl_say(const char *w);
static uint32_t sw_hand_ms;                             /* a knob last turned by hand at: a CC leaves the screen to it for 2.5 s (it still moves its setting) */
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
enum { PM_NONE, PM_LOADED, PM_NOLOAD, PM_SURE, PM_SAVED, PM_FAILED, PM_LATER, PM_OTHER };   /* (LATER: saved while playing, written on stop; OTHER: another firmware's data is there) */
static const char *pr_over(void);                       /* whose data a save to this slot would write over; 0: nobody's (presets.c) */
static int32_t pr_pend;                                 /* (presets.c: the slot saved while playing, waiting for a stop) */
static uint8_t pr_cur = 0xFF;                            /* the preset last loaded or saved (PRESET shows LOADED); 0xFF: none, or undone */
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
/* where a part goes, as shown: ALL, or the device in that port by its name in 8 letters (uh_name8: RYTM, DIGITONE),
 * DEV n while none is there; pre: before it */
static void mo_to_text(char *v, uint32_t dev, const char *pre)
{
    str_cpy(v, pre, 2);
    if (!dev) { str_cpy(v + str_len(v), "ALL", 4); return; }
#if MELODEE_USB_HOST
    {
        uint32_t s = uh_port_slot(dev - 1u);
        if (uh.on && s < UH_DEVS && uh_d[s].name[0]) { char b[9]; uh_name8(b, uh_d[s].name); if (b[0]) { str_cpy(v + str_len(v), b, 9); v[9] = 0; return; } }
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
static void sw_note_text(char *v, uint32_t note) { str_cpy(v, NOTE_NAME[note % 12u], 3); fmt_int(v + str_len(v), (int32_t)(note / 12u) - 1); }
static void sw_16ths(char *v, uint32_t k)               /* k 16ths, as a fraction of the bar */
{
    uint32_t a = k, b = 16u;
    while (!(a & 1u) && b > 1u) { a >>= 1; b >>= 1; }
    fmt_int(v, (int32_t)a);
    if (b == 1u) { str_cpy(v + str_len(v), " BAR", 5); return; }
    str_cpy(v + str_len(v), "/", 2); fmt_int(v + str_len(v), (int32_t)b);
}
static void sw_semis(char *v, int32_t t) { fmt_int(v + (t > 0), t); if (t > 0) v[0] = '+'; str_cpy(v + str_len(v), " ST", 4); }
static void sw_drift(char *v, uint32_t k)               /* 0.05 % a step */
{
    if (k == 20u) { str_cpy(v, "1%", 3); return; }
    v[0] = '0'; v[1] = '.'; v[2] = (char)('0' + k / 2u % 10u); v[3] = (char)(k & 1u ? '5' : '0'); v[4] = '%'; v[5] = 0;
}
static void sw_val_text(uint32_t i, char *v)            /* a knob's value as shown */
{
    uint32_t k = sw_kv[i], top = knob[K_RL_RING] % RL_REELS;
    const char *n = 0;
    if (i < K_COUNT && sw_spare(i)) { v[0] = 0; return; }   /* (an empty place: nothing) */
    switch (i) {
    case K_DK_SPEED: case K_RL_SPEED: if (!k) n = "HALF"; else if (k >= 24u) n = "DOUBLE"; else if (k == RL_SPEED0) n = "NORMAL"; else { sw_semis(v, (int32_t)k - (int32_t)RL_SPEED0); return; } break;
    case K_DK_TONE: if (k == 10u && !knob_f[i]) n = "AS SET"; else { fmt_int(v + (k >= 10u), (int32_t)k - 10); if (k >= 10u) v[0] = '+'; return; } break;
    case K_MX_REELS: case K_MX_PULSE: case K_MX_KEYS: case K_IN_DRY: case K_RL_LEVEL: case K_CK_LEVEL:
    case K_ML_A: case K_ML_B: case K_ML_C: case K_ML_D: case K_ML_E: case K_ML_F: case K_ML_PULSE: case K_ML_KEYS: if (!k) { n = "OFF"; break; } fmt_int(v, (int32_t)k); return;
    case K_RL_RING: v[0] = (char)('A' + k % RL_REELS); v[1] = 0; return;
    case K_RL_PLACE: {                                  /* the head's 16th, bar:16th; playing: HEAD slips */
        uint32_t c = rl_cur[top];
        if (!rl_reel[top].len) { n = "EMPTY"; break; }
        if (sw_groove) { n = "SLIP"; break; }
        fmt_int(v, (int32_t)(c / 16u) + 1); str_cpy(v + str_len(v), ":", 2); fmt_int(v + str_len(v), (int32_t)(c % 16u) + 1); return;
    }
    case K_RL_PITCH: if (rl_top_drums()) n = "-"; else if (!k) n = "NONE"; else { sw_note_text(v, k + 23u); return; } break;
    case K_RL_LEN: if (rl_at_head(top) < 0) { n = "-"; break; } sw_16ths(v, k + 1u); return;
    case K_RL_DRIFT: if (!k) n = "OFF"; else { sw_drift(v, k); return; } break;
    case K_RL_LOOP: if (!rl_reel[top].len) { n = "EMPTY"; break; } fmt_int(v, (int32_t)k + 1); str_cpy(v + str_len(v), " BT", 4); return;
    case K_RL_PAN: if (k == RL_MID) n = "MID"; else { v[0] = k < RL_MID ? 'L' : 'R'; fmt_int(v + 1, (int32_t)(k < RL_MID ? RL_MID - k : k - RL_MID)); return; } break;
    case K_RL_SOUND: case K_PU_SOUND: n = SOUND_NAME[k < RS_SOUNDS ? k : 0u]; break;
    case K_DR_BANK: n = GR_NAME[k % GR_BANKS]; break;
    case K_KICK: n = KK_NAME[k % KK_TYPES]; break;
    case K_SNARE: n = SN_NAME[k % SN_TYPES]; break;
    case K_PERC: n = PC_NAME[k % PC_TYPES]; break;
    case K_HATS: if (k == 10u) n = "0"; else { fmt_int(v + (k > 10u), (int32_t)k - 10); if (k > 10u) v[0] = '+'; return; } break;
    case K_KICK_LVL: case K_SN_LVL: case K_HAT_LVL: case K_PC_LVL: case K_SN_SEND: case K_HAT_SEND: case K_PC_SEND: case K_DR_FILL: case K_DR_SWING:
        if (!k) { n = "OFF"; break; }
        if (i == K_DR_FILL) { fmt_int(v, (int32_t)k); return; }
        break;
    case K_EU_HATS: case K_EU_PERC: if (!k) n = "MAP"; else { fmt_int(v, (int32_t)k); return; } break;
    case K_EU_TURN: fmt_int(v, (int32_t)k); return;
    case K_KK_TUNE: if (!k) n = "OFF"; else if (k == KT_KEY) n = "KEY"; else { str_cpy(v, "KEY", 4); fmt_int(v + 3 + (k > KT_KEY), (int32_t)k - (int32_t)KT_KEY); if (k > KT_KEY) v[3] = '+'; return; } break;
    case K_RL_ATT: if (rl_top_drums()) { n = "-"; break; } fmt_secs(v, sw_att(k)); return;
    case K_RL_REL: if (rl_top_drums()) { n = "-"; break; } fmt_secs(v, sw_rel(k)); return;
    case K_RL_PASS: if (rl_top_drums()) n = "-"; else if (!k) n = "OFF"; else { fmt_int(v, (int32_t)RL_PASS[k % RL_PASSES]); return; } break;
    case K_RL_STAY: n = rl_top_drums() || !rl_layers(&rl_reel[top]) ? "-" : k ? "ON" : "OFF"; break;
    case K_RL_WEAR: if (rl_layers(&rl_reel[top])) n = "-"; else if (!k) n = "OFF"; break;   /* (LAYERS: the notes age, not the reel) */
    case K_RL_AGE: if (rl_layers(&rl_reel[top]) ? !rl_age_mean(&rl_reel[top], rl_first(top)) : !rl_reel[top].age) n = "NEW"; else { fmt_int(v, (int32_t)(rl_layers(&rl_reel[top]) ? rl_age_mean(&rl_reel[top], rl_first(top)) * 100u / RL_SPENT : (uint32_t)rl_reel[top].age * 100u / RL_AGE_MAX)); str_cpy(v + str_len(v), "%", 2); return; } break;
    case K_RL_FRZ: n = k ? "FROZEN" : "OFF"; break;
    case K_RL_DIR: n = k ? "REVERSE" : "FORWARD"; break;
    case K_RL_QUANT: n = rl_top_drums() ? "-" : k ? LP_Q_NAME[(k - 1u) % 3u] : "OFF"; break;
    case K_RL_ARP: { static const char *const AN[RL_ARPS] = {"OFF", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"}; n = rl_top_drums() ? "-" : AN[k % RL_ARPS]; } break;
    case K_RL_ORDER: { static const char *const ON[AO_COUNT] = {"UP", "DOWN", "UP DOWN", "PLAYED", "RANDOM"}; n = rl_top_drums() ? "-" : ON[k % AO_COUNT]; } break;
    case K_SW_RATE: fmt_secs(v, 1.0f / E.reels->sway.hz); return;
    case K_SW_DEPTH: if (!k && !knob_f[i]) n = "OFF"; break;
    case K_SW_DEST: n = SW_DEST_NAME[k < SW_DESTS ? k : 0u]; break;
    case K_EC_TIME: str_cpy(v, DIV_NAME[k < DIVS ? k : DIVS - 1u], 6); if (ec_fold) { str_cpy(v + str_len(v), "/", 2); fmt_int(v + str_len(v), 1 << ec_fold); } return;
    case K_ECHO_TONE: sw_hz(v, E.delay.p.cutoff); return;
    case K_REV_DECAY: fmt_secs(v, E.reverb.p.decay); return;
    case K_TEMPO: fmt_int(v, (int32_t)k + 40); str_cpy(v + str_len(v), " BPM", 5); return;
    case K_RC_LEN: { static const char *const RN[3] = {"ODD", "BEATS", "FREE"}; n = RN[k % 3u]; } break;
    case K_SHED: case K_MEET: if (!k) n = "OFF"; break;
    case K_SHED_TO: n = k ? "ANY" : "NEXT"; break;
    case K_CLICK: { static const char *const CN[3] = {"OFF", "REC", "ON"}; n = CN[k % 3u]; } break;
    case K_RC_TWIN: if (!k) n = "IN STEP"; else { sw_drift(v, k); return; } break;
    case K_LP_QUANT: n = LP_Q_NAME[k % 3u]; break;
    case K_AU_ON: n = k ? "ON" : "OFF"; break;
    case K_AU_WRITE: { static const char *const WN[AW_COUNT] = {"RANDOM", "WALK", "REPLY"}; n = WN[k % AW_COUNT]; } break;
    case K_AU_RATE: fmt_int(v, (int32_t)rl_auto_bars(k)); str_cpy(v + str_len(v), " BARS", 6); return;
    case K_AU_DENS: fmt_int(v, (int32_t)k + 1); str_cpy(v + str_len(v), k ? " NOTES" : " NOTE", 7); return;
    case K_AU_RANGE: fmt_int(v, (int32_t)k + 1); str_cpy(v + str_len(v), k ? " OCTS" : " OCT", 6); return;
    case K_LP_BARS: n = LP_BARS_NAME[k % 3u]; break;
    case K_LP_SHIFT: case K_TRANSPOSE: if (k == 12u) n = "0"; else { sw_semis(v, (int32_t)k - 12); return; } break;
    case K_LP_CLEAR: if (lp_ask_ms && fm1_ms - lp_ask_ms < 1500u) n = "SURE?"; else if (!lp_count()) n = "EMPTY";
                     else { fmt_int(v, (int32_t)lp_count()); str_cpy(v + str_len(v), lp_count() > 1u ? " HITS" : " HIT", 6); return; } break;
    case K_ST_STEP: fmt_int(v, (int32_t)(k / 16u) + 1); str_cpy(v + str_len(v), ":", 2); fmt_int(v + str_len(v), (int32_t)(k % 16u) + 1); return;
    case K_ST_ROOT: if (!k) n = "NONE"; else { sw_note_text(v, k + 35u); return; } break;
    case K_ST_LEN: if (!lp_root[knob[K_ST_STEP] % LP_MAX]) { n = "-"; break; } sw_16ths(v, k + 1u); return;
    case K_ST_VEL: if (!lp_root[knob[K_ST_STEP] % LP_MAX]) n = "-"; break;
    case K_KMODE: n = k == KM_CHORDS ? "CHORDS" : k == KM_SCALE ? "SCALE" : "NOTES"; break;
    case K_SCALE: n = SCALE_NAME[k]; break;
    case K_KEY: n = NOTE_NAME[k % 12u]; break;
    case K_CHORD: n = CHORD_NAME[k]; break;
    case K_SPREAD: n = SPREAD_NAME[k]; break;
    case K_INVERSION: fmt_int(v, (int32_t)k); return;
    case K_NOTES: if (sw_kv[K_CHORD] != CH_SCALE) { n = "-"; break; } fmt_int(v, (int32_t)k + 1); return;
    case K_IN_CUT: if (!k) { n = "OFF"; break; } fmt_int(v, (int32_t)(sw_in_cut_hz(k) + 0.5f)); str_cpy(v + str_len(v), "HZ", 3); return;
    case K_FD_SLOT: fmt_int(v, (int32_t)k + 1); return;
    case K_FD_CC: if (k > 127u) n = "OFF"; else { str_cpy(v, "CC ", 4); fmt_int(v + 3, (int32_t)k); return; } break;
    case K_FD_TGT: n = sw_knob_short(k < K_FD_SLOT ? k : 0u); break;
    case K_FD_IN:
        if (!fd_n) n = "-";
        else { fmt_int(v, (int32_t)(fd_last >> 8)); str_cpy(v + str_len(v), ":", 2); fmt_int(v + str_len(v), (int32_t)(fd_last & 127u)); return; }
        break;
    case K_CR_1: case K_CR_2: case K_CR_3: case K_CR_4: {
        static const char *const CO_NAME[CO_DRUM + DR_N] = {"OFF", "SWAY", "CLOCK", "BEAT", "START", "PITCH", "GATE", "TRIG", "ROUND", "KICK", "SNARE", "HATS", "PERC"};
        uint32_t r = k < CO_REEL || k >= CO_DRUM1 ? 0u : (k - CO_REEL) % 7u;
        str_cpy(v, CO_NAME[k >= CO_DRUM1 ? CO_DRUM + (k - CO_DRUM1) % DR_N : k < CO_REEL ? k : CO_REEL + (k - CO_REEL) / 7u], 8);
        if (r) { uint32_t e = str_len(v); v[e] = ' '; v[e + 1u] = (char)('A' + r - 1u); v[e + 2u] = 0; }   /* (no letter: the top reel's) */
        return;
    }
    case K_JF: case K_WS:
        if (k < CV_A) n = k == CV_TOP ? "TOP" : k ? "REELS" : "OFF"; else { str_cpy(v, "REEL A", 7); v[5] = (char)('A' + (k - CV_A) % RL_REELS); return; }
        break;
    case K_CI_1: case K_CI_2: n = !k ? "OFF" : k <= 4u ? CI_MOVE[k - 1u] : sw_knob_short(CI_T[(k - 5u) % CI_TN]); break;
    case K_JF_TR: case K_WS_TR: if (k == 24u) n = "0"; else { sw_semis(v, (int32_t)k - 24); return; } break;
    case K_JF_LEV: case K_WS_LEV: if (!k) { n = "OFF"; break; } fmt_int(v, (int32_t)k); return;
    case K_JF_HOLD: case K_WS_HOLD: n = k ? "PLUCK" : "HELD"; break;
    case K_MO_CLOCK: n = k ? "ON" : "OFF"; break;
    case K_MO_CHORDS: if (k == MO_OFF) n = "OFF"; else { mo_to_text(v, k - 1u, ""); return; } break;
    case K_MO_CH: fmt_int(v, (int32_t)k + 1); return;
    case K_MO_REELS:
        if (!k) n = "OFF";
        else if (k <= MO_REELS_EACH) { str_cpy(v, "CH ", 4); fmt_int(v + 3, (int32_t)k); return; }
        else { uint32_t b = k - MO_REELS_EACH, e;          /* each its own: "A-F 1-6", .. "A-F 11-16" */
               str_cpy(v, "A-F ", 5); fmt_int(v + 4, (int32_t)b); e = str_len(v); v[e] = '-'; fmt_int(v + e + 1u, (int32_t)(b + 5u)); return; }
        break;
    case K_PR_SLOT:                                     /* (used or empty: on the label); the one last loaded or saved: LOADED */
        if (k >= PR_SLOTS) { v[0] = (char)('A' + k - PR_SLOTS); v[1] = 0; } else fmt_int(v, (int32_t)k + 1);
        if (k == pr_cur) str_cpy(v + str_len(v), " LOADED", 8);
        return;
    case K_PR_LOAD: case K_PR_SAVE: {
        uint32_t m = pr_msg && fm1_ms - pr_msg_ms < (pr_msg == PM_OTHER ? 5000u : 1500u) ? pr_msg : PM_NONE;
        if (i == K_PR_LOAD) n = m == PM_LOADED ? "LOADED" : m == PM_NOLOAD ? "FAILED" : knob[K_PR_SLOT] >= PR_SLOTS || pr_used >> knob[K_PR_SLOT] & 1u ? "TURN >" : "EMPTY";
        else if (knob[K_PR_SLOT] >= PR_SLOTS) n = "LOCKED";   /* (a built-in sound: not written) */
        else n = m == PM_SURE ? "SURE?" : m == PM_OTHER ? "REPLACE?" : m == PM_SAVED ? "SAVED" : m == PM_FAILED ? "FAILED" : m == PM_LATER || pr_pend == (int32_t)knob[K_PR_SLOT] ? "ON STOP" : "TURN >";
        break;
    }
    case K_PR_START: n = k ? "LAST" : "INIT"; break;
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
static const char *sw_knob_name(uint32_t i) { return K_NAME[i]; }
static const char *sw_knob_short(uint32_t i) { return K_SHORT[i]; }   /* a knob's four letters (the dials' labels) */
static void sw_dial(uint32_t j, float f)               /* a dial's stroke: 0 .. 1 of the way round (record.c) */
{
    REC.k_f[j] = (uint8_t)(250.0f * (f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f) + 0.5f);
}
static void sw_tabs(uint32_t pg)                        /* the foot: the pages of the button that has this one */
{
    uint32_t b, n = 0;
    REC.k_tab_n = 0; REC.k_tab_on = 0; REC.k_name = 0;
    b = pb_of(pg);
    if (b < PB_COUNT)
        for (n = 0; n < pb_n(b); n++) {
            str_cpy(REC.k_tabs[n], PAGE_NAME[PB_LIST[b][n]], 9);
            if (PB_LIST[b][n] == pg) REC.k_tab_on = (uint8_t)n;
            REC.k_tab_n = (uint8_t)(n + 1u);
        }
    REC.k_at = REC.k_tab_on; REC.k_of = REC.k_tab_n;
    if (!REC.k_tab_n) { str_cpy(REC.k_tabs[0], PAGE_NAME[pg], 9); REC.k_tab_n = 1; }   /* PRESETS: SAVE's alone */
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
static int sw_is_setup(uint32_t pg) { return pg == PG_PERFORM || pg == PG_FADERS || pg == PG_PRESETS; }
static void sw_list_label(void)                         /* a page button held: its pages, SELECT picks (five lines, no title) */
{
    uint32_t j, n = 0, at = pb_at(pb_down - 1u, sw_page), top;
    n = pb_n(pb_down - 1u);
    at = at ? at - 1u : 0u;
    top = n <= 5u || at < 2u ? 0u : at + 3u > n ? n - 5u : at - 2u;   /* (more than five: the lit one in the middle) */
    REC.b_title[0] = 0;
    for (j = 0; j < 5u; j++) str_cpy(REC.b_line[j], top + j < n ? PAGE_NAME[PB_LIST[pb_down - 1u][top + j]] : "", 12);
    REC.b_sel = (uint8_t)(at - top);
    str_cpy(REC.b_foot, "KNOBS: PAGE", 16);
}
#include "mon.c"
static uint8_t ab_mon;                                  /* ABOUT: MONITOR shows (KNOB 1: the words, USB HOST's scan while it is on, this, the code) */
static int32_t ab_view;                                 /* ABOUT: KNOB 1 turned: -1 the maker's mark, 0 the words, 1 the manual's code */
#if MELODEE_USB_HOST
/* ABOUT, KNOB 1 right of the words while USB HOST is on: what the port found, the devices by name, then the platform's scan port by port
 * (usb_host.c uh_diag_line, as Tessera's ABOUT). KNOB 2 scrolls */
static int uh_diag_line(uint32_t i, char *b);
static uint8_t ab_usb, ab_top;
static int ab_usb_line(uint32_t i, char *b)             /* line i (24 letters); 0: past the last */
{
    uint32_t s, n = 0;
    for (s = 0; s < UH_DEVS; s++)
        if (uh_d[s].addr && i == n++) { b[0] = (char)('0' + n); b[1] = ' '; str_cpy(b + 2, uh_d[s].name[0] ? uh_d[s].name : "DEVICE", 14); return 1; }
    if (!n && i == n++) { str_cpy(b, uh_dg.root ? "NO MIDI DEVICE" : "NOTHING FOUND", 20); return 1; }
    return uh_diag_line(i - n, b);
}
static uint32_t ab_usb_lines(void) { char b[25]; uint32_t n = 0; while (n < 48u && ab_usb_line(n, b)) n++; return n; }
static void ab_usb_turn(int32_t st, uint32_t rows)      /* KNOB 2 */
{
    const uint32_t n = ab_usb_lines(), top = n > rows ? n - rows : 0u;
    if (st > 0 && ab_top < top) ab_top++; else if (st < 0 && ab_top) ab_top--;
    if (ab_top > top) ab_top = (uint8_t)top;
}
static void ab_usb_card(void)
{
    char b[25];
    uint32_t i, n = ab_usb_lines();
    ab_usb_turn(0, HELP_LINES);
    str_cpy(REC.h_title, "USB HOST", sizeof REC.h_title);
    for (i = 0; i < HELP_LINES; i++) {
        b[0] = 0;
        if (!ab_usb_line(ab_top + i, b)) b[0] = 0;
        str_cpy(REC.h_line[i], b, sizeof REC.h_line[i]);
    }
    str_cpy(REC.h_foot, n > HELP_LINES ? "KNOB 2: MORE" : "MONITOR >", sizeof REC.h_foot);
}
#else
enum { ab_usb = 0 };
static void ab_usb_turn(int32_t st, uint32_t rows) { (void)st; (void)rows; }
#endif
static int ab_step(int32_t st)                           /* KNOB 1 between those four; 0: past them, or not on one */
{
    uint32_t at = ab_mon ? 2u : ab_usb ? 1u : !ab_view ? 0u : ab_view == 1 ? 3u : 9u;
    if (at > 3u || (st < 0 ? !at : at == 3u)) return 0;
    at = st > 0 ? at + 1u : at - 1u;
#if MELODEE_USB_HOST
    if (at == 1u && !uh.on) at = st > 0 ? 2u : 0u;
    ab_usb = at == 1u; if (ab_usb) ab_top = 0;
#else
    if (at == 1u) at = st > 0 ? 2u : 0u;
#endif
    ab_mon = at == 2u; ab_view = at == 3u;
    return 1;
}
static void ab_mon_card(void)                           /* what came and went last */
{
    char b[24];
    str_cpy(REC.h_title, "MONITOR", sizeof REC.h_title);
    str_cpy(REC.h_line[0], "MIDI IN", 21); str_cpy(REC.h_line[1], mon_says(b, mon_min), 21);
    str_cpy(REC.h_line[2], "MIDI OUT", 21); str_cpy(REC.h_line[3], mon_says(b, mon_mout), 21);
    str_cpy(REC.h_line[4], "TO, FROM CROW", 21);
    str_cpy(REC.h_line[5], mon_out[0] ? mon_out : "-", 21); str_cpy(REC.h_line[6], mon_in[0] ? mon_in : "-", 21);
    str_cpy(REC.h_foot, "MANUAL >", sizeof REC.h_foot);
}
static void sw_about(void)                              /* the name, the build, the load, who made it; or the code */
{
    char t[128];
#if MELODEE_USB_HOST
    if (!uh.on) ab_usb = 0;
    if (ab_usb && !ab_view) { ab_usb_card(); return; }
#endif
    if (ab_mon && !ab_view) { ab_mon_card(); return; }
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
    if (sw_batt >= 0) { str_cpy(t + str_len(t), sw_batt > 3 ? "\nON USB POWER" : "\nBATTERY ", 16); if (sw_batt < 4) str_cpy(t + str_len(t), BATT_NAME[sw_batt], 8); }
    str_cpy(t + str_len(t), "\nBY THEO DAINIS\nBUILT ON TESSERA\nAND MELODEE\nGPL-3.0", 56);
    help_wrap(t);
#if MELODEE_USB_HOST
    if (uh.on) { str_cpy(REC.h_foot, "< MARK  HOST >", sizeof REC.h_foot); return; }
#endif
    str_cpy(REC.h_foot, "< MARK  MONITOR >", sizeof REC.h_foot);   /* (KNOB 1 either way; short enough for the foot) */
}
static uint32_t st_shown = 999u;                        /* STEPS: the place its knobs show (999: to be read again) */
static void sw_init(void);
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
static uint32_t sw_cc_turned;                           /* sw_turned as a CC last set it: the corners show that setting's page (a faderbank) */
static void sw_corner_dials(void)                       /* the page's four knobs in the corners, its button's tabs */
{
    uint32_t pg = sw_page, k0 = pg * 4u, tk = sw_turned ? sw_turned - 1u : 0xFFFFFFFFu, j;   /* (none: no knob's; 99 was KIT's PERC) */
    if (tk == K_RL_SOUND || pg >= PAGES) { if (tk >= K_COUNT) return; if (tk / 4u != pg) k0 = tk & ~3u; }   /* (ABOUT has none of its own: a CC's knob) */
    else if (sw_turned && sw_turned == sw_cc_turned && tk < K_PR_SLOT && tk / 4u != pg && pg != PG_FADERS)
        k0 = tk & ~3u;                                  /* (moved by a CC, on another page: that page's four, it marked, its name at the foot) */
    for (j = 0; j < 4u; j++) {
        uint32_t k = k0 + j;
        char v[16];
        str_cpy(REC.k_label[j], sw_knob_short(k), 8);
        sw_val_text(k, v); v[9] = 0;
        str_cpy(REC.k_val[j], v, 10);                   /* (past seven letters: drawn small, whole) */
        REC.k_list[j] = (uint8_t)sw_is_list(k);
        sw_dial(j, K_MAX[k] ? sw_kf[k] / (float)K_MAX[k] : 0.0f);
    }
    REC.k_mark = (uint8_t)(tk >= k0 && tk < k0 + 4u ? tk - k0 + 1u : 0u);
    sw_tabs(k0 / 4u);
    REC.k_page = (uint8_t)(k0 / 4u == PG_REEL ? 0u : k0 / 4u <= PG_MIXEF ? 3u : k0 / 4u >= PG_DRUMS && k0 / 4u <= PG_FEEL && rl_top_drums() ? 2u : 1u);   /* (MOSAIC: REEL has the chosen reel large) */
    if (REC.k_mark && !pb_down) {                       /* a knob turned: its whole name at the foot (a page button held: its pages) */
        str_cpy(REC.k_tabs[0], PAGE_NAME[k0 / 4u], 9); str_cpy(REC.k_tabs[1], sw_knob_name(tk), 14);
        if (tk == K_PR_SAVE && pr_msg == PM_OTHER && fm1_ms - pr_msg_ms < 5000u) { const char *w = pr_over(); if (w) str_cpy(REC.k_tabs[1], w, 14); }   /* whose data a save would write over */
        REC.k_tab_n = 2; REC.k_tab_on = 1; REC.k_name = 1;
    }
#if MELODEE_USB_HOST
    else if (k0 / 4u >= PG_CROW && k0 / 4u <= PG_CROWIN && !pb_down) {   /* whether a crow is there at all */
        str_cpy(REC.k_tabs[0], PAGE_NAME[k0 / 4u], 9); str_cpy(REC.k_tabs[1], uh_crow ? "CROW FOUND" : uh.want ? "NO CROW" : "USB HOST OFF", 14);
        REC.k_tab_n = 2; REC.k_tab_on = 0; REC.k_name = 1;
    }
#endif
    REC.knobs_on = 1; REC.k_outline = 1;
}
static int sw_word(uint32_t now)                        /* a word in the deck's corner for a moment (UNDO, ADD C, AUTO ON, INIT, the look ..) */
{
    const uint32_t at[8] = {sw_dark_ms, sw_low_ms, sw_lit_ms, un_shown, sw_init_ms, sw_look_ms, sw_ptime_ms, rl_said_ms};
    uint32_t i;
    for (i = 0; i < 8u; i++) if (at[i] && now - at[i] < 1500u) return 1;
#if MELODEE_USB_HOST
    if (uh_said_ms && now - uh_said_ms < 2000u) return 1;
#endif
    return 0;
}
/* the page's dials away at once (a word wants the corner); under STAY they are back after it */
static void sw_dials_off(void) { sw_turned_ms = sw_ptime == 2u && sw_turned_ms ? (fm1_ms > 6001u ? fm1_ms - 6000u : 1u) : 0u; }
typedef struct { uint8_t bank, x, y, dens, turn, hats, perc, fill, swing; } GrSet;   /* a DRUMS reel's groove, as set (groove.c) */
static void gr_now(GrSet *s);
static uint32_t gr_hits(const GrSet *s, uint32_t step);
#include "meet.c"
#include "rings.c"                                      /* the MOSAIC look */
#include "boot.c"                                       /* the power-on, PHASE: the deck's rings (rings.c) */
static void sw_draw(void)
{
    uint32_t now = fm1_ms, t, y, cpu = sw_cpu_peak_q8 * 100u >> 8;
#if RL_STRIPS
    static uint32_t boot_ms, boot_done = 1;             /* (the power-on's rings, cut in two on two screens: left out) */
#else
    static uint32_t boot_ms, boot_done;                 /* the power-on animation: begun at, over */
#endif
    static uint32_t seen_page = 0xFFu, seen_list, seen_help;
    static uint32_t key_ms;                             /* sw_turned_ms as a held macro key last left it (PAGE TIME, below) */
    if (mc_held) key_ms = sw_turned_ms;                 /* (every UI frame: a quick tap seen too) */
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
                boot_strip(cv_px, (int)y, 120, swap16(SW_CHAR), swap16(SW_PAPER), now - boot_ms);
                cv_blit(0, y);
            }
            return;
        }
    }
    sw_frame_ms = now;
    {                                                   /* the tempo: a 16th's frames */
        uint32_t bpm10 = (uint32_t)(SR * 60.0f * 256.0f * 10.0f / 4.0f / (float)sw_f16 + 0.5f);
        fmt_int(REC.tempo, (int32_t)(bpm10 / 10u));
        if (sw_sync && bpm10 % 10u) {
            uint32_t n = str_len(REC.tempo);
            REC.tempo[n] = '.'; REC.tempo[n + 1] = (char)('0' + bpm10 % 10u); REC.tempo[n + 2] = 0;
        }
    }
    {   /* the page the knobs are on, large; the load only while it is high (always on ABOUT) */
        static uint32_t high;
        high = cpu >= (high ? 80u : 88u);
        if (high) { fmt_int(REC.corner[0], (int32_t)cpu); str_cpy(REC.corner[0] + str_len(REC.corner[0]), "%", 2); }
        else str_cpy(REC.corner[0], PAGE_NAME[sw_page], 9);
        str_cpy(REC.corner2, high ? "LOAD" : "", 10);
    }
    (void)sw_draw_ms;
    if (sw_page == PG_PULSE || sw_page == PG_STEPS) { str_cpy(REC.corner[1], SOUND_NAME[knob[K_PU_SOUND] % RS_COUNT], 8); str_cpy(REC.corner_tr2, "PULSE", 10); }
    else {                                              /* the reel at the top and its sound: what the keys play */
        str_cpy(REC.corner[1], SOUND_NAME[rl_reel[knob[K_RL_RING] % RL_REELS].sound % RS_SOUNDS], 8);
        str_cpy(REC.corner_tr2, "REEL A", 10); REC.corner_tr2[5] = (char)('A' + knob[K_RL_RING] % RL_REELS);
    }
    {   /* the tempo, upright (the label's turns with the record): 110BPM, or 120.5 from a clock */
        uint32_t n = str_len(REC.tempo);
        str_cpy(REC.corner[2], REC.tempo, 8);
        if (n <= 3u) str_cpy(REC.corner[2] + n, "BPM", 4);
    }
    {   /* PULSE: the shown bar's places on the wheel, a note's letter where it changes; STEPS: the wheel stops at STEP
         * (under the head), its length along the edge. With PLAY it turns with the pulse, and an edit stops it at STEP for 2 s */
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
            uint32_t rt = LP_SHOWN(b * 16u + j);
            REC.hit[j] = rt != 0;
            REC.hroot[j][0] = 0;
            if (rt && rt % 12u != prev % 12u) str_cpy(REC.hroot[j], NOTE_NAME[rt % 12u], 3);
            if (rt) prev = rt;
        }
#undef LP_SHOWN
        REC.view = still ? (int32_t)((knob[K_ST_STEP] % 16u) * 4096u) : -1;   /* (the place's start under the head) */
        REC.bar_mark = (uint8_t)(sw_page == PG_STEPS);   /* (the editor: where the bar starts) */
        REC.cur_len = still ? (uint8_t)(lp_root[knob[K_ST_STEP]] ? lp_len[knob[K_ST_STEP]] : 0u) : 0u;
        if (st) { sw_turned_ms = now; if (!sw_turned) sw_turned = K_ST_STEP + 1u; }   /* (its dials stay) */
    }
    REC.panel_on = (uint8_t)(sw_turned_ms && now - sw_turned_ms < (sw_is_setup(sw_page) ? 6000u : 2500u));
    {   /* PAGE TIME: up longer, but not over REC armed or a word in the corner. What only passed by (another page's four, by a
         * CC or PRESETS' knob; a macro key's) goes at 2.5 s as ever; STAY then shows the page's own */
        const uint32_t other = sw_turned && (sw_turned - 1u) / 4u != sw_page;
        if (!REC.panel_on && sw_turned_ms && sw_page != PG_ABOUT && !lp_arm && !rl_arm && !sw_word(now) &&
            (sw_ptime == 2u || (sw_ptime && now - sw_turned_ms < 8000u && !other && sw_turned_ms != key_ms))) {
            if (other) sw_turned = 0;
            REC.panel_on = 1;
        }
    }
    {   /* a setup page: the label is grown at once (no animation: Theo 2026-12-17), and back at once */
        uint32_t want = (REC.panel_on && sw_is_setup(sw_page) && !mc_held) || pb_list ? REC_BIG : 0u;
        if (pb_list) sw_list_label(); else if (want) sw_big_label();
        uint32_t ab = sw_page == PG_ABOUT && !pb_list && !(REC.panel_on && sw_turned) && !mc_held;   /* (CHORD, SOUND turned: their dials) */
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
                sw_val_text(k, v); v[9] = 0;
                str_cpy(REC.k_val[j], v, 10);
            }
            (void)pct;
            REC.k_list[j] = 0;
            sw_dial(j, mc_amt[mm][j]);
        }
        REC.k_mark = 0;
        str_cpy(REC.k_tabs[0], MACRO_NAME[mm], 8);
        str_cpy(REC.k_tabs[1], (mc_keep >> mm) & 1u ? "KEPT" : "FREEZE: KEEP", 14);   /* (Theo: say what keeps the moves, where it's used) */
        REC.k_tab_n = 2u; REC.k_tab_on = 0; REC.k_name = 1; REC.k_page = 0xFF;
        REC.knobs_on = 1; REC.k_outline = 1;
    } else if (REC.panel_on && sw_page == PAGE_PERFORM) {
        sw_perform_dials();
    } else if (REC.panel_on && (sw_page != PG_ABOUT || sw_turned)) {
        sw_corner_dials();
    }
    if (REC.knobs_on && !mc_held && !pb_down && rl_ring_ms && now - rl_ring_ms < 1500u && !(sw_turned && (int32_t)(sw_turned_ms - rl_ring_ms) > 0)) {   /* (a knob turned since: its own name) the ring just turned under a page's dials: which reel, its sound */
        uint32_t r = knob[K_RL_RING] % RL_REELS;
        str_cpy(REC.k_tabs[0], "REEL A", 9); REC.k_tabs[0][5] = (char)('A' + r);
        str_cpy(REC.k_tabs[1], SOUND_NAME[rl_reel[r].sound % RS_SOUNDS], 14);
        REC.k_tab_n = 2; REC.k_tab_on = 0; REC.k_name = 1; REC.k_mark = 0;   /* (none of the four is in hand) */
    }
    REC.tabs_on = (uint8_t)(!REC.knobs_on && pb_down && pb_list);   /* (a page with no knobs, its button held: its pages at the foot) */
    if (REC.tabs_on) sw_tabs(sw_page);
    REC.map_on = (uint8_t)(!REC.knobs_on && !REC.big && sw_page < PG_PRESETS + 1u);   /* (every page's dials in the corners) */
    if (REC.map_on) {                                   /* the knob map (Theo picked B): what the four knobs do, always */
        uint32_t j;
#if RL_STRIPS
        if (!REC.tabs_on) sw_tabs(sw_page);             /* (the strips' deck: the button's pages at the foot, dials with no values) */
        REC.k_mark = 0;
        for (j = 0; j < 4u; j++) { REC.k_val[j][0] = 0; REC.k_list[j] = 0; }
#endif
        for (j = 0; j < 4u; j++) {
            uint32_t k = sw_page * 4u + j, n;
            char v[16];
            str_cpy(REC.k_map[j], sw_knob_short(k), 8);
            str_cpy(REC.k_label[j], sw_knob_short(k), 8); sw_dial(j, K_MAX[k] ? sw_kf[k] / (float)K_MAX[k] : 0.0f);   /* (MOSAIC's corners: dials) */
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
            sw_init_ms && fm1_ms - sw_init_ms < 1500u ? "INIT" : lp_arm || rl_arm ? "REC" : sw_groove ? (rl_mute & 1u ? "MUTED" : "PLAY") : "", 8);
    REC.corner_inv = (uint8_t)((lp_arm || rl_arm) && !(sw_init_ms && fm1_ms - sw_init_ms < 1500u));
#if MELODEE_USB_HOST
    if (uh_said_ms && fm1_ms - uh_said_ms < 2000u) REC.corner_inv = 0;
#endif
    str_cpy(REC.corner_br2, sw_sync == 2u ? "TRS CLOCK" : sw_sync == 1u ? "USB CLOCK" : "", 12);
#if MELODEE_USB_HOST
    if (uh.want && !sw_sync) str_cpy(REC.corner_br2, uh.run ? "USB HOST" : "HOST: NONE", 12);   /* (a device found, or none yet) */
#endif
    if (lp_arm && !sw_sync) { str_cpy(REC.corner_br2, "Q ", 3); str_cpy(REC.corner_br2 + 2, LP_Q_NAME[knob[K_LP_QUANT] % 3u], 6); }
    if (rl_arm && !sw_sync) { str_cpy(REC.corner_br2, "REEL A", 7); REC.corner_br2[5] = (char)('@' + rl_arm); }
    if (rl_said_ms && fm1_ms - rl_said_ms < 1500u) { str_cpy(REC.corner[3], rl_said, sizeof rl_said); REC.corner_inv = 0; }
    if (sw_look_ms && fm1_ms - sw_look_ms < 1500u) {    /* the look just picked: NIGHT or DAY, and the palette */
        str_cpy(REC.corner[3], sw_day ? "DAY" : "NIGHT", 8); REC.corner_inv = 0;
        str_cpy(REC.corner_br2, DK_PAL[sw_pal % DK_PALS].name, 12);
    }
    if (sw_lit_ms && fm1_ms - sw_lit_ms < 1500u) {      /* LIGHTS, just picked */
        str_cpy(REC.corner[3], LIGHT_NAME[sw_lights % LIGHTS_N], 8); REC.corner_inv = 0;
        str_cpy(REC.corner_br2, sw_lights > 3u ? "LIGHTS+KEYS" : "LIGHTS", 12);
    }
    if (sw_dark_ms && fm1_ms - sw_dark_ms < 1500u) {    /* SCREEN OFF, just picked */
        str_cpy(REC.corner[3], DARK_NAME[sw_dark % DARK_N], 8); REC.corner_inv = 0;
        str_cpy(REC.corner_br2, "SCREEN OFF", 12);
    }
    if (sw_low_ms && fm1_ms - sw_low_ms < 1500u) { str_cpy(REC.corner[3], "BATTERY", 8); REC.corner_inv = 0; str_cpy(REC.corner_br2, "LOW", 12); }
    if (sw_ptime_ms && fm1_ms - sw_ptime_ms < 1500u) {  /* PAGE TIME, just picked */
        str_cpy(REC.corner[3], PTIME_NAME[sw_ptime % PTIMES], 8); REC.corner_inv = 0;
        str_cpy(REC.corner_br2, "PAGE TIME", 12);
    }
    t = fm1_ms;
    {   /* one turn for both strips (the audio moves pos meanwhile), drawn ahead by 3/4 of the frame's expected time */
        uint32_t st = (uint32_t)REC.pos >> 12, d = fr_seen[st] ? fr_q4[st] >> 4 : sw_draw_ms;
        REC.pos_drawn = (uint16_t)(REC.pos + rv_lead16((d > 250u ? 250u : d) * 3u / 4u));
        fr_at = st;
    }
    REC.rg_run = sw_groove != 0;
    REC.rg_open = (uint16_t)(rl_open_on && rl_arm && rl_open_t0 >= 0.0f ? rl_open_run() & 0xFFFu : 0u);
    REC.lw_on = (uint8_t)(sw_page == PG_STEPS || sw_page == PG_PULSE);   /* PULSE and STEPS: the loop wheel over the deck */
    {
        uint32_t i, k, q = RL_TPB / 4u;
        for (i = 0; i < RL_REELS; i++) {
            const RlReel *e = &rl_reel[i];
            uint32_t len = e->len, beats = len / RL_TPB, p, first = rl_first(i);
            REC.dk_age[i] = (uint8_t)(rl_layers(e) ? 0u : e->age >> 8); REC.dk_frz = (uint8_t)((REC.dk_frz & ~(1u << i)) | (e->flags & RLF_FROZEN ? 1u << i : 0u));
            REC.dk_r[i] = (uint8_t)(!len ? 0u : beats <= 13u ? 10u : beats >= 31u ? 27u : 10u + (beats - 13u) * 17u / 18u);
            REC.dk_nt[i] = 0;
            if (!len && rl_open_on && rl_arm == i + 1u && rl_open_t0 >= 0.0f) {   /* (an open loop: its spool growing as it records) */
                uint32_t b = rl_open_run() / RL_TPB;
                REC.dk_r[i] = (uint8_t)(b <= 13u ? 10u : b >= 31u ? 27u : 10u + (b - 13u) * 17u / 18u);
            }
            REC.rg_ph[i] = 0;
            if (!len) { REC.dk_turn[i] = 0; continue; }
            p = sw_groove ? (uint32_t)(rl_ph[i] < 0.0f ? 0.0f : rl_ph[i]) % len : i == knob[K_RL_RING] % RL_REELS ? (uint32_t)rl_cur[i] * q % len : 0u;
            REC.rg_ph[i] = (uint16_t)p;
            if (e->sound == RS_DRUMS) {                 /* DRUMS: its spool turning, a mark a bar */
                REC.dk_turn[i] = (uint16_t)(((e->flags & RLF_REV ? (len - p) % len : p) << 16) / len);
                for (k = 0; k < len && REC.dk_nt[i] < 16u; k += 4u * RL_TPB) REC.dk_t[i][REC.dk_nt[i]++] = (uint8_t)((k << 8) / len);
            } else if (e->flags & RLF_REV) {            /* REVERSE: its spool turns the other way, the notes where they sound */
                REC.dk_turn[i] = (uint16_t)((((len - p) % len) << 16) / len);
                for (k = 0; k < e->n && k < 16u && first + k < RL_NOTES; k++) {
                    uint32_t m = (len - (uint32_t)rl_rev_at(e, &rl_note[first + k], (float)len, rl_tail[i])) % len;
                    REC.dk_t[i][REC.dk_nt[i]++] = (uint8_t)((m << 8) / len);
                }
            } else {
                REC.dk_turn[i] = (uint16_t)((p << 16) / len);
                for (k = 0; k < e->n && k < 16u && first + k < RL_NOTES; k++) REC.dk_t[i][REC.dk_nt[i]++] = (uint8_t)(((sw_groove ? rl_q_at(e, rl_note[first + k].at) : (uint32_t)rl_note[first + k].at) << 8) / len);   /* (stopped: as written, where HEAD finds it) */
            }
        }
        {   /* RING: the ring swings round the shorter way to bring the chosen reel to the top; the others dim meanwhile */
            static float at;
            float want = (float)(knob[K_RL_RING] % RL_REELS), d = want - at;
            while (d > 3.0f) d -= 6.0f;
            while (d < -3.0f) d += 6.0f;
            at += fm_fabsf(d) < 0.01f ? d : 0.25f * d;
            while (at < 0.0f) at += 6.0f;
            while (at >= 6.0f) at -= 6.0f;
            REC.dk_ring = (uint16_t)(at * (65536.0f / 6.0f));
            REC.dk_rec = (uint8_t)rl_arm;
            REC.dk_sel = (uint8_t)(knob[K_RL_RING] % RL_REELS);
            REC.dk_dim = (uint8_t)(rl_ring_ms && now - rl_ring_ms < 1500u);
        }
        {   static uint32_t lit_ms[RL_REELS];               /* a reel's roller lit 120 ms from each note it plays */
            uint8_t l = rl_lit;
            rl_lit &= (uint8_t)~l;
            REC.dk_lit = 0;
            for (i = 0; i < RL_REELS; i++) {
                if ((l >> i) & 1u) lit_ms[i] = now | 1u;
                if (lit_ms[i] && now - lit_ms[i] < 120u) REC.dk_lit |= (uint8_t)(1u << i);
            }
        }
        {   static uint32_t met_ms; static uint8_t met;     /* loops that have just met: their rings whole for a moment */
            const uint32_t f = irq_save(), l = mt_lit; mt_lit = 0; irq_restore(f);
            if (l) { met = (uint8_t)l; met_ms = now | 1u; }
            REC.dk_met = met_ms && now - met_ms < 700u ? met : 0u;
        }
        {   uint32_t c = sw_bars % 10000u;                  /* the counter: the bars played */
            for (i = 0; i < 4u; i++) { REC.dk_count[3u - i] = (char)('0' + c % 10u); c /= 10u; }
            REC.dk_count[4] = 0; }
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
/* INIT (hold SAVE, press ERASE's key): every setting back to power-on; the tape, the pulse and the FADERS links stay */
static uint8_t knob0[K_COUNT], mc_dest0[MC_SLOTS][4];
static int8_t mc_depth0[MC_SLOTS][4];
static void sw_init_keep(void)                          /* (at the first frame: the power-on values) */
{
    memcpy(knob0, knob, sizeof knob);
    memcpy(mc_dest0, mc_dest, sizeof mc_dest); memcpy(mc_depth0, mc_depth, sizeof mc_depth);
}
static void sw_init(void)
{
    uint32_t i;
    for (i = 0; i < K_COUNT; i++) {                     /* (the top reel's: the tape's; the device's MIDI and the PRESETS page: kept) */
        if ((i >= K_ML_A && i <= K_RL_FRZ) || i >= K_MO_CLOCK) continue;
        knob[i] = knob0[i];
    }
    memcpy(mc_dest, mc_dest0, sizeof mc_dest); memcpy(mc_depth, mc_depth0, sizeof mc_depth);
    memset(knob_f, 0, sizeof knob_f); memset(mc_amt, 0, sizeof mc_amt); mc_keep = 0;
    sw_octv = 0; rl_mute = 0;
    fd_shown = 99u; st_shown = 999u;                    /* (FADERS' and STEPS' knobs: from the links and the pulse, not into them) */
    if (!sw_sync) sw_f16 = 169344000u / (knob[K_TEMPO] + 40u);
    sw_init_ms = fm1_ms; sw_turned = 0;
}
enum { UN_NONE, UN_INIT, UN_CLEAR, UN_KEEP, UN_TAPE, UN_LOAD };
static uint8_t un_kind;                                 /* what UNDO's buffer undoes */
#include "presets.c"
/* ---- UNDO (hold SAVE, press OCT-): back to before the last big change; again: forward again (one step, swapped each
 * press). What it takes back: INIT and a preset loaded (the sound; a load: the tape and the pulse too), the pulse's
 * CLEAR, a macro's kept moves, and what changed the tape at one press: ERASE, ADD, TWIN, a take recorded with REC.
 * Not kept at power-off ---- */
static uint8_t un_buf[PR_SND_LEN] REC_POOL;             /* the sound as a slot (pr_pack: the pulse is in it); KEEP's four */
static RlReel un_reel[RL_REELS] REC_POOL;               /* the tape */
static RlNote un_note[RL_NOTES] REC_POOL;
static void un_tape(void)                               /* the tape as it is now: about to change */
{
    memcpy(un_reel, rl_reel, sizeof rl_reel); memcpy(un_note, rl_note, sizeof rl_note);
    un_kind = UN_TAPE; un_redo = 0;
}
static void un_tape_swap(void)
{
    uint32_t i;
    for (i = 0; i < RL_REELS; i++) { const RlReel t = rl_reel[i]; rl_reel[i] = un_reel[i]; un_reel[i] = t; }
    for (i = 0; i < RL_NOTES; i++) { const RlNote t = rl_note[i]; rl_note[i] = un_note[i]; un_note[i] = t; }
    for (i = 0; i < RL_REELS; i++) if (rl_ph[i] >= (float)rl_reel[i].len) rl_ph[i] = 0.0f;
}
static void un_load(void) { un_tape(); pr_pack(un_buf); un_kind = UN_LOAD; }   /* a preset about to come in */
static void un_init(void)                               /* INIT, undoable */
{
    pr_pack(un_buf); un_kind = UN_INIT; un_redo = 0; pr_cur = 0xFF;
    sw_init();
}
static void un_clear(void)                              /* the pulse's CLEAR, undoable */
{
    uint32_t i;
    pr_pack(un_buf); un_kind = UN_CLEAR; un_redo = 0;
    for (i = 0; i < LP_MAX; i++) lp_root[i] = 0;
}
static void un_swap(void)                               /* UNDO, or REDO after one */
{
    uint8_t *now = cv_work();                           /* (the canvas: free between two drawings, as for a save) */
    uint32_t j;
    un_ms = fm1_ms ? fm1_ms : 1u;
    if (un_kind == UN_INIT || un_kind == UN_LOAD) {
        pr_cur = 0xFF;
        pr_pack(now);
        pr_unpack(un_buf, un_kind == UN_LOAD);          /* (INIT: the pulse as it is now, INIT never touches it) */
        memcpy(un_buf, now, PR_SND_LEN);
        if (un_kind == UN_LOAD) un_tape_swap();
    } else if (un_kind == UN_CLEAR) {
        pr_pack(now); pr_unpack_pulse(un_buf); memcpy(un_buf, now, PR_SND_LEN);
    } else if (un_kind == UN_TAPE) un_tape_swap();
    else if (un_kind == UN_KEEP) {                      /* a macro's kept moves: its four settings back (or on again: the
                                                         * other way round, two of them may be one setting) */
        for (j = 0; j < 4u; j++) { uint32_t q = un_redo ? 3u - j : j; uint8_t k = un_buf[2u * q], v = knob[k]; knob[k] = un_buf[2u * q + 1u]; un_buf[2u * q + 1u] = v; }
    } else { un_ms = 0; return; }                       /* (nothing to undo) */
    un_redo ^= 1u;
    sw_init_ms = 0;
}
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
    lights_glow(0);
    sw_draw();
    return 1;
}

/* the keys play the pulse's sound: on its pages, and wherever you are while it records (a reel recording: never) */
static uint32_t sw_keys_pulse(void) { return lp_arm || (!rl_arm && (sw_page == PG_PULSE || sw_page == PG_STEPS)); }
static void rl_say(const char *w)                       /* (the corners' dials make way for it) */
{
    str_cpy(rl_said, w, sizeof rl_said); rl_said_ms = fm1_ms ? fm1_ms : 1u;
    sw_dials_off();
}
/* ---- REC. On PULSE and STEPS: into the pulse. On any other page: onto the reel at the top (an empty one gets its loop:
 * REC LENGTH). PLAY starts if it was stopped. REC again, or STOP, ends the take; UNDO takes a reel's take back ---- */
/* CHORD's knobs turned while the keys play single notes: the keys play chords (else the knob would do nothing), unless
 * the pulse has chords to hear it on */
static void rl_ring_turn(int32_t st)                    /* RING: round and round, right is A, B, C (Theo 2026-12-25) */
{
    st = -(st % (int32_t)RL_REELS);
    knob[K_RL_RING] = (uint8_t)(((int32_t)knob[K_RL_RING] - st % (int32_t)RL_REELS + (int32_t)RL_REELS) % (int32_t)RL_REELS);
    rl_ring_ms = fm1_ms ? fm1_ms : 1u;
}
static void sw_chord_turned(uint32_t k)
{
    uint32_t i;
    if (k < K_CHORD || k > K_NOTES || knob[K_KMODE] == KM_CHORDS) return;
    for (i = 0; i < LP_MAX; i++) if (lp_root[i] && lp_chord[i]) return;
    knob[K_KMODE] = KM_CHORDS; rl_say("CHORDS"); sw_turned_ms = fm1_ms;   /* (its dial stays) */
}
static float rl_deck(void) { return RL_RATE[sw_kv[K_DK_SPEED] < 25u ? sw_kv[K_DK_SPEED] : RL_SPEED0]; }   /* DECK SPEED, as a rate */
static uint32_t rl_tape_note(uint32_t r, uint32_t note)  /* a note as heard, as it goes on reel r's tape: at another speed it is
                                                         * written higher or lower, so it plays back as you heard it */
{
    int n = (int)note - rl_semis(rl_reel[r].speed) - ((int)sw_kv[K_DK_SPEED] - (int)RL_SPEED0);
    return (uint32_t)(n < 0 ? 0 : n > 127 ? 127 : n);
}
static float lp_pos(void);
/* QUANTISE: time t (rl_clock's ticks) moved to the nearest place of reel r's grid as the tempo has it, so its loop starts in
 * step with the pulse. OFF, or stopped: as it is */
static float rl_snap(uint32_t r, float t)
{
    float q = (float)RL_Q[rl_qu(&rl_reel[r])], g0, x;
    if (q == 0.0f || !sw_groove) return t;
    g0 = rl_clock - lp_pos() * (float)(RL_TPB / 4u);
    x = (t - g0) / q + 0.5f;
    return g0 + q * (float)((int32_t)x - (x < 0.0f && (float)(int32_t)x != x));
}
static void rl_fresh_one(uint32_t r, const RlNote *e)   /* a note just on reel r's tape, heard as it was played: not again this pass (rl_new) */
{
    static uint32_t w;
    const RlReel *l = &rl_reel[r];
    const float fl = (float)l->len, rate = rl_rate(l) * rl_deck();
    float d, ph;
    if (!l->len || !sw_groove) return;
    if (rl_arp(l)) {                                    /* REEL ARP: a step of it due now, or just after it was let go: not on this pass */
        rl_new[w].note = 0; RING_PUBLISH();
        rl_new[w].till = rl_clock + (float)rl_arp(l) / rate; rl_new[w].at = e->at; rl_new[w].reel = (uint8_t)r; RING_PUBLISH();
        rl_new[w].note = (uint8_t)(e->note + 1u);
        w = (w + 1u) % RL_FRESH;
        return;
    }
    if (!rl_qu(l)) return;
    d = (float)rl_q_at(l, e->at) - (float)e->at;        /* how far on it plays, and how far past its own place the head is */
    ph = rl_ph[r] - (float)e->at;
    if (l->flags & RLF_REV) { d = -d; ph = rl_ph[r] - (fl - (float)e->at - (float)e->len - rl_tail[r]); }
    while (d < -0.5f * fl) d += fl;
    while (d > 0.5f * fl) d -= fl;
    while (ph < 0.0f) ph += fl;
    while (ph >= fl) ph -= fl;
    if (d <= 0.0f || ph > d) return;                    /* (moved back, or passed already: its next is a pass away) */
    rl_new[w].note = 0; RING_PUBLISH();
    rl_new[w].till = rl_clock + (d - ph + 1.5f) / rate; rl_new[w].at = e->at; rl_new[w].reel = (uint8_t)r; RING_PUBLISH();
    rl_new[w].note = (uint8_t)(e->note + 1u);
    w = (w + 1u) % RL_FRESH;
}
static void rl_fresh(uint32_t r)                         /* every note of a loop just made */
{
    uint32_t k, f = rl_first(r);
    for (k = 0; k < rl_reel[r].n && f + k < RL_NOTES; k++) rl_fresh_one(r, &rl_note[f + k]);
}
static void rl_take(uint32_t j, float clk)              /* a held note's end: onto the tape */
{
    uint32_t r = (rl_arm - 1u) % RL_REELS, len = rl_reel[r].len;
    float l = (clk - rl_down[j].clk) * rl_rate(&rl_reel[r]) * rl_deck(), p = rl_down[j].at < 0.0f ? 0.0f : rl_down[j].at;
    if (rl_arm && len) {
        if (l < (float)RL_TPB / 8.0f) l = (float)RL_TPB / 8.0f;
        if (l > (float)len) l = (float)len;
        if (rl_reel[r].flags & RLF_REV) {               /* REVERSE: written at the mirror, so it comes back when it was played */
            p = (float)len - p - l - rl_tail[r];
            while (p < 0.0f) p += (float)len;
        }
        {
            const RlNote n = {(uint16_t)((uint32_t)(p + 0.5f) % len), (uint16_t)(l + 0.5f), (uint8_t)rl_tape_note(r, rl_down[j].note), 0};
            rl_fresh_one(r, &n);                        /* (first: the audio may get to it at once) */
            if (!rl_add(r, n.at, n.len, n.note, rl_down[j].vel)) rl_say("FULL");
        }
    }
    rl_down[j].key = 0;
}
static void sw_rec_stop(void)                           /* the take's end: what is still held goes on, as long as it was */
{
    uint32_t j;
    lp_arm = 0;
    if (!rl_arm) return;
    if (rl_open_on) rl_open_close();
    else for (j = 0; j < RL_DOWN_N; j++) if (rl_down[j].key) rl_take(j, rl_clock);
    rl_arm = 0;
}
static void rec_press(void)
{
    uint32_t r = knob[K_RL_RING] % RL_REELS, j;
    if (rl_arm && rl_open_on && rl_open_n && rl_open_t0 >= 0.0f && rl_layers(&rl_reel[(rl_arm - 1u) % RL_REELS]) && !(rl_reel[(rl_arm - 1u) % RL_REELS].lay & RL_LAY_ENDS)) { rl_open_close(); rl_say("LAYERS"); return; }   /* LAYERS, REC STAYS: the loop closed, and on over it */
    if (lp_arm || rl_arm) { sw_rec_stop(); return; }
    if (sw_page != PG_PULSE && sw_page != PG_STEPS && rl_reel[r].sound == RS_DRUMS) { rl_say("DRUMS"); return; }   /* (its groove is not notes on the tape) */
    if (sw_page == PG_PULSE || sw_page == PG_STEPS) lp_arm = 1;
    else {
        un_tape();
        for (j = 0; j < RL_DOWN_N; j++) rl_down[j].key = 0;
        rl_open_on = 0;
        if (!rl_reel[r].len && knob[K_RC_LEN] % 3u) { rl_open_on = 1; rl_open_n = 0; rl_open_t0 = -1.0f; }   /* (BEATS, FREE: open) */
        else if (!rl_reel[r].len) { rl_reel[r].len = (uint16_t)(RL_LEN[r] * RL_TPB); rl_ph[r] = rl_qu(&rl_reel[r]) && sw_groove ? (rl_clock - rl_snap(r, rl_clock - 0.5f * (float)RL_Q[rl_qu(&rl_reel[r])])) * rl_rate(&rl_reel[r]) * rl_deck() : 0.0f; }   /* (QUANTISE: its splice on the tempo's grid) */
        rl_arm = r + 1u;
    }
    if (br_on) { br_on = 0; }
    E.m.brake = 1.0f;
    if (!sw_groove) { sw_groove = 1; if (!sw_sync) sw_restart = 1; }
}
static float lp_pos(void)                               /* where the pulse is, 16ths */
{
    uint32_t f = sw_f16;
    return (float)((sw_bars % (lp_places() / 16u)) * 16u + sw_step) + (float)(sw_q8 < f ? sw_q8 : f - 1u) / (float)f;
}
static void key_take(void)                              /* what the keys and MIDI played since the last frame, for ADD and REC */
{
    static uint32_t lp_at = LP_MAX, lp_key;             /* the pulse's place being recorded, the key that holds it */
    static float lp_from;
    uint32_t j;
    while (kq_r != kq_w) {
        uint32_t q = kq_r % KQ_N, key = kq[q].key, note = kq[q].note, vel = kq[q].vel, root = kq[q].root;
        float clk = kq[q].clk, ph = kq[q].ph;
        if (note) {
            if (!kq[q].pulse) { rl_hear_on(key, note, vel, clk); if (rl_arm) rl_heard[(rl_heard_at - 1u) % RL_HEARD].note = 0; }   /* (recording: on the tape already, not ADD's) */
            if (rl_arm && !kq[q].pulse && rl_open_on) {
                if (rl_open_t0 < 0.0f) rl_open_t0 = rl_snap((rl_arm - 1u) % RL_REELS, clk);
                if (rl_open_n < RL_OPEN_N) {
                    rl_open[rl_open_n].at = clk > rl_open_t0 ? clk - rl_open_t0 : 0.0f; rl_open[rl_open_n].len = 0.0f; rl_open[rl_open_n].note = (uint8_t)note;
                    rl_open[rl_open_n].vel = (uint8_t)vel; rl_open[rl_open_n].key = (uint8_t)key; rl_open[rl_open_n].open = 1; rl_open_n++;
                } else rl_say("FULL");
            } else if (rl_arm && !kq[q].pulse) {
                for (j = 0; j < RL_DOWN_N && rl_down[j].key; j++) {}
                if (j < RL_DOWN_N) { rl_down[j].at = ph; rl_down[j].clk = clk; rl_down[j].note = (uint8_t)note; rl_down[j].vel = (uint8_t)vel; rl_down[j].key = (uint8_t)key; }
            }
            if (lp_arm && root && kq[q].pulse) {                       /* the pulse: cut in at the nearest place */
                uint32_t g = LP_Q[knob[K_LP_QUANT] % 3u], n = lp_places(), at;
                lp_from = lp_pos();
                at = ((uint32_t)(lp_from / (float)g + 0.5f) * g) % n;
                lp_root[at] = (uint8_t)(root < 36u ? 36u : root > 83u ? 83u : root); lp_len[at] = 1u; lp_vel[at] = (uint8_t)(vel * 127u / RL_VEL); lp_chord[at] = kq[q].chord;
                if (at != sw_step_now()) lp_skip = at;  /* (rounded on: not played again when the pulse gets there) */
                lp_at = at; lp_key = key;
            }
        } else {
            rl_hear_off(key, clk);
            for (j = 0; j < rl_open_n; j++) if (rl_open[j].open && (!key || rl_open[j].key == key)) { rl_open[j].open = 0; rl_open[j].len = clk - rl_open_t0 - rl_open[j].at; if (rl_open[j].len < 0.0f) rl_open[j].len = 0.0f; }
            for (j = 0; j < RL_DOWN_N; j++) if (rl_down[j].key && (!key || rl_down[j].key == key)) rl_take(j, clk);
            if (lp_at < LP_MAX && (lp_key == key || !key)) {   /* its length, in 16ths (1 .. 16) */
                float d = lp_pos() - lp_from;
                if (d < 0.0f) d += (float)lp_places();
                lp_len[lp_at] = (uint8_t)(d < 1.5f ? 1u : d > 15.5f ? 16u : (uint32_t)(d + 0.5f));
                lp_at = LP_MAX;
            }
        }
        RING_PUBLISH();
        kq_r++;
    }
}

static uint32_t sw_awake(void) { return rl_arm || lp_arm || pn.sim.on; }
static void sw_power(int l) { if (!l && ui_shut) return; if (!l && sw_batt > 0) sw_low_ms = fm1_ms ? fm1_ms : 1u; sw_batt = (int8_t)l; }   /* (app.c's, once a second; gone low while the screen is dark: said once it is lit) */
static void app_frame(uint32_t m)
{
    UI_DARK();
    {   static uint32_t kept; if (!kept) { kept = 1; sw_init_keep(); } }
    if (sw_sim()) return;                               /* SIM CONTROL: the simulator plays (PANEL) */
    static uint32_t load_ms, was_down;                  /* (was_down: the keys down last frame) */
    uint32_t i, rel = 0, press = fm1_input_edges(&rel), notes = UI_NOTES, down = fm1_input_note_edges();
    static uint32_t mc_ms;                              /* (the glide's clock) */
    static uint32_t sv_ms, sv_tap, sv_page;             /* SAVE: down at, still a tap, the page to go back to */
    static uint32_t pb_ms, pb_tap;                      /* a page button: down at, still a tap */
    uint32_t sv_held = (UI_BTNS >> SW_BTN_SAVE) & 1u;
    if ((press >> SW_BTN_SAVE) & 1u) { sv_tap = 1; sv_ms = fm1_ms; }
    if (!sv_held) tr_reel = 0;
    if ((press & ~(1u << SW_BTN_SAVE)) | down) sv_tap = 0;   /* (held with another: not a tap) */
    pr_frame();
    rl_heard_rate = rl_deck();
    rl_head_frame();
    mx_frame();
    rl_set_frame(); sh_frame();
    if (sw_page >= PG_DRUMS && sw_page <= PG_FEEL && !rl_top_drums()) { sw_page = PG_VOICE; sw_turned = 0; }   /* (another reel came up: it has no such pages) */
    rl_auto_frame();
    key_take();
    if ((press >> SW_BTN_TAP) & 1u) { if (sv_held) sw_tap(); else rec_press(); }   /* (SAVE + REC: TAP, the tempo) */
    fm1_led_key(SW_BTN_TAP, (int)(lp_arm || rl_arm));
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
            if ((UI_BTNS >> SW_BTN_SAVE) & 1u) {
                uint32_t c = fd_last >> 8, t = sw_turned ? sw_turned - 1u : sw_page < PAGE_PERFORM ? sw_page * 4u : K_DK_TONE;
                uint32_t k, at = FD_SLOTS;
                if (t >= K_FD_SLOT || sw_spare(t)) t = K_DK_TONE;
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
    if (knob[K_LP_CLEAR]) {                             /* CLEAR turned right: "SURE?"; again within 1.5 s: cleared */
        knob[K_LP_CLEAR] = 0;
        if (lp_ask_ms && fm1_ms - lp_ask_ms < 1500u) { if (fm1_ms - lp_ask_ms > 200u) { un_clear(); lp_ask_ms = 0; } }   /* (UNDO brings it back; one flick isn't two turns) */
        else if (lp_count()) lp_ask_ms = fm1_ms;
    }
    {   /* STEPS: the place STEP points at; ROOT, LEN, VEL show it, and turned (or a key on STEPS), write it */
        static uint8_t kr, kl, kvl, st_last = 25u;      /* the knobs as last shown or written; the last note written (C4) */
        uint32_t at;
        if (knob[K_ST_STEP] >= lp_places()) knob[K_ST_STEP] = (uint8_t)(lp_places() - 1u);
        at = knob[K_ST_STEP];
        if (knob[K_ST_ROOT] != kr || knob[K_ST_LEN] != kl || knob[K_ST_VEL] != kvl) {
            if (at == st_shown) {                       /* turned: written */
                uint32_t was = lp_root[at];
                if (!was && knob[K_ST_ROOT]) { lp_chord[at] = knob[K_KMODE] == KM_CHORDS; knob[K_ST_LEN] = 1u; knob[K_ST_VEL] = 16u; if (!kr) knob[K_ST_ROOT] = st_last; }   /* (from NONE: the last note, an eighth) */
                lp_len[at] = (uint8_t)(knob[K_ST_LEN] + 1u);
                lp_vel[at] = (uint8_t)(knob[K_ST_VEL] * 127u / 20u);
                lp_root[at] = knob[K_ST_ROOT] ? (uint8_t)(knob[K_ST_ROOT] + 35u) : 0u;
                if (lp_root[at]) st_last = knob[K_ST_ROOT];
                if (lp_root[at] && lp_root[at] != was && knob[K_ST_ROOT] != kr) st_hear = 1;   /* (NOTE turned, or a key: heard) */
            }
            kr = knob[K_ST_ROOT]; kl = knob[K_ST_LEN]; kvl = knob[K_ST_VEL];
        }
        if (at != st_shown || (lp_root[at] ? lp_root[at] - 35u : 0u) != kr) {   /* another place, or REC wrote it */
            st_shown = at;
            kr = knob[K_ST_ROOT] = lp_root[at] ? (uint8_t)(lp_root[at] - 35u) : 0u;
            if (lp_root[at]) { st_last = kr; kl = knob[K_ST_LEN] = (uint8_t)(lp_len[at] - 1u); kvl = knob[K_ST_VEL] = (uint8_t)(lp_vel[at] * 20u / 127u); }
        }
    }
    {   /* stopped on STEPS, the head ticks over each place STEP passes, and where it comes to rest (0.12 s still) the
         * place's note plays: what is there, heard (a quick turn: only where it stops) */
        static uint32_t nd_page, nd_at, nd_ms, nd_pend;
        uint32_t pg = !sw_groove && sw_page == PG_STEPS, at = knob[K_ST_STEP] % LP_MAX;
        if (pg != nd_page) { nd_page = pg; nd_at = at; nd_pend = 0; }   /* (a page come to, or PLAY: none) */
        else if (pg && at != nd_at) { nd_at = at; nd_ms = fm1_ms; nd_pend = 1; E.tape.p.tick++; }
        if (st_hear) { if (pg) { nd_ms = fm1_ms; nd_pend = 1; } st_hear = 0; }   /* (NOTE turned: heard too) */
        if (nd_pend && fm1_ms - nd_ms >= 120u) { nd_pend = 0; if (pg && lp_root[at]) ev_put(EV_PULSE, 0, at, 0); }
    }
#if MELODEE_USB_HOST
    if (sv_held && (press >> SW_BTN_SEQ) & 1u) {        /* SAVE + SEQ: USB HOST on or off (uh_task switches the port) */
        press &= ~(1u << SW_BTN_SEQ);
        uh.want = !uh.want;
        sv_tap = 0;
    }
#endif
    if (sv_held && (press >> PB_ID[PB_ARP]) & 1u) {          /* SAVE + ARP: AUTO on or off, from any page (the design: one move) */
        press &= ~(1u << PB_ID[PB_ARP]);
        knob[K_AU_ON] = !knob[K_AU_ON];
        rl_say(knob[K_AU_ON] ? "AUTO ON" : "AUTO OFF");
        sv_tap = 0;
    }
    if (sv_held && (press >> SW_BTN_LOOK) & 1u) {       /* SAVE + GLO: the other look, kept: NIGHT or DAY (the palette
                                                         * stays: SAVE + OCT+) */
        press &= ~(1u << SW_BTN_LOOK);
        sw_day = !sw_day; pr_note(0x20u | sw_day);
        sw_theme();
        sw_look_ms = fm1_ms; sw_ptime_ms = 0; sw_lit_ms = 0; sw_dark_ms = 0;
    }
    if (sv_held && (press >> SW_BTN_LIGHTS) & 1u) {     /* SAVE + LFO: LIGHTS, kept: the next, and round */
        press &= ~(1u << SW_BTN_LIGHTS);
        sw_lights = (uint8_t)((sw_lights + 1u) % LIGHTS_N);
        pr_note(0x38u + sw_lights);
        sw_lit_ms = fm1_ms; sw_look_ms = 0; sw_ptime_ms = 0; sw_dark_ms = 0;
    }
    if (sv_held && (press >> SW_BTN_DARK) & 1u) {       /* SAVE + EDIT: SCREEN OFF, kept: the next, and round */
        press &= ~(1u << SW_BTN_DARK);
        sw_dark = (uint8_t)((sw_dark + 1u) % DARK_N);
        pr_note(0x18u + sw_dark);
        sw_dark_ms = fm1_ms; sw_look_ms = 0; sw_ptime_ms = 0; sw_lit_ms = 0; rl_said_ms = 0;
    }
    if (sv_held && (press >> SW_BTN_PTIME) & 1u) {      /* SAVE + SEL: PAGE TIME, kept: 8 S, STAY, 2.5 S, and round */
        press &= ~(1u << SW_BTN_PTIME);
        sw_ptime = (uint8_t)((sw_ptime + 1u) % PTIMES);
        pr_note(0x34u + sw_ptime);
        sw_ptime_ms = fm1_ms; sw_look_ms = 0; sw_lit_ms = 0; sw_dark_ms = 0; rl_said_ms = 0;
        sw_turned_ms = sw_turned_ms && sw_ptime ? fm1_ms - 2500u : 0u;   /* (the corner says it now; then the page, if it stays) */
    }
    for (i = 0; i < PB_COUNT; i++) {                    /* a page button */
        uint32_t at;
        if (!((press >> PB_ID[i]) & 1u)) continue;
        at = pb_of(sw_page) == i ? pb_at(i, sw_page) : 0u;
        pb_cur = i;
        if (!at) { sw_page = pb_at(i, pb_last[i]) ? pb_last[i] : PB_LIST[i][0]; sw_turned = 0; }
        pb_tap = at != 0; pb_down = i + 1u; pb_ms = fm1_ms; pb_list = pb_help = 0;
        sw_turned_ms = fm1_ms;
    }
    if (pb_down) {                                      /* held: its pages on the label after a moment; let go: a tap, its next page */
        i = pb_down - 1u;
        if ((UI_BTNS >> PB_ID[i]) & 1u) {
            if (fm1_ms - pb_ms >= PB_LIST_MS && !pb_help) { pb_list = 1; pb_tap = 0; }
            if (pb_list) sw_turned_ms = fm1_ms;
        } else {
            uint32_t at = pb_at(i, sw_page);
            if (pb_tap && at) sw_page = at < pb_n(i) ? PB_LIST[i][at] : PB_LIST[i][0];
            if (pb_tap) sw_turned = 0;
            if (!pb_help) sw_turned_ms = fm1_ms;
            pb_down = pb_list = pb_help = 0;
        }
    }
    for (i = 0; i < PB_COUNT; i++) {                    /* its LED: one of its pages shows */
        uint32_t on = pb_of(sw_page) == i;
        if (on) pb_last[i] = (uint8_t)sw_page;
        fm1_led_key(PB_ID[i], (int)on);
    }
    static uint32_t od_ms;                              /* OCT- down at: only a tap (under 0.4 s) moves the octave */
    if ((press >> SW_BTN_OCTDN) & 1u) { od_used = 0; od_ms = fm1_ms; }   /* OCT-: an octave down when let go, unless held for FINE */
    if ((press >> SW_BTN_OCTDN) & 1u && sv_held) { od_used = 1; un_swap(); un_shown = fm1_ms; rl_said_ms = 0; sw_dials_off(); }   /* SAVE + OCT-: UNDO */
    if ((rel >> SW_BTN_OCTDN) & 1u) { if (!od_used && fm1_ms - od_ms < 400u && sw_oct > -1) sw_octv--; od_used = 0; }   /* (held longer: never an octave) */
    if ((press >> SW_BTN_OCTUP) & 1u) oc_used = 0;     /* OCT+: an octave up when let go, unless it was held for help */
    if ((press >> SW_BTN_OCTUP) & 1u && sv_held) { oc_used = 1; sw_pal = (uint8_t)((sw_pal + 1u) % DK_PALS); pr_note(0x30u | sw_pal); sw_theme(); sw_look_ms = fm1_ms; sw_ptime_ms = 0; sw_lit_ms = 0; sw_dark_ms = 0; }   /* SAVE + OCT+: the next palette, kept (no octave) */
    if ((rel >> SW_BTN_OCTUP) & 1u) { if (!oc_used && sw_oct < 1) sw_octv++; oc_used = 0; }
    if (!((UI_BTNS >> SW_BTN_OCTUP) & 1u) && !pb_down) pb_help = 0;   /* (the card: only while OCT+ is down) */
    fm1_led_key(SW_BTN_OCTDN, sw_oct < 0); fm1_led_key(SW_BTN_OCTUP, sw_oct > 0);
    fm1_led_key(SW_BTN_PLAY, (int)sw_groove);
    lights_glow(1);
    if ((press >> SW_BTN_PLAY) & 1u && sv_held && sw_groove) {   /* SAVE + PLAY: the BRAKE */
        rv_brake_s = 0.001f * (float)(br_len = sw_br_len());
        br_on = 1; br_ms = fm1_ms; br_b = 1.0f;
        sw_groove = 0;
        sw_rec_stop();
    } else if ((press >> SW_BTN_PLAY) & 1u) {           /* PLAY: the reels and the pulse on and off */
        if (br_on) br_on = 0;                           /* (braking: the motor back on) */
        sw_groove = !sw_groove;
        E.m.brake = 1.0f;
        if (!sw_groove) sw_rec_stop();                  /* (STOP ends a take too) */
        else if (!sw_sync) sw_restart = 1;              /* the bar starts at its top */
        if (sw_groove && !rl_count() && !lp_count() && !knob[K_AU_ON]) rl_say("NO LOOPS");   /* (nothing to play yet: say so) */
    }
    {   /* OCT+ held, a black key pressed: its card (help_key), the key doing nothing till it comes up */
        static uint32_t kc_mask;
        kc_mask &= UI_NOTES;
        if ((UI_BTNS >> SW_BTN_OCTUP) & 1u)
            for (i = 0; i < 27u; i++)
                if (sw_key_black(i) && (down >> i & 1u)) { kc_mask |= 1u << i; oc_used = 1; pb_help = 2001u + sw_key_place(i); }
        down &= ~kc_mask; notes &= ~kc_mask;
    }
    if (br_on) {
        uint32_t t = fm1_ms - br_ms;
        br_b = t >= br_len ? 0.0f : 1.0f - (float)t / (float)br_len;
        E.m.brake = br_b;
        if (t >= br_len) { br_on = 0; br_b = 1.0f; E.m.brake = 0.0f; reels_off(E.reels, 0xFFu); for (i = 0; i < RL_V; i++) E.reels->v[i].quick = 1; delay_purge(&E.delay); }   /* (no tail left to come back with the level) */
    }
    if (!br_on && E.m.brake == 0.0f && !E.delay.purge && (down || !E.reels->sounding)) E.m.brake = 1.0f;   /* (after a BRAKE, once all is quiet: the level back) */
    for (i = 0; i < 27u; i++) {
        uint32_t bit = 1u << i;
        if (sw_key_black(i)) {
            uint32_t mv = sw_key_place(i);
            if (mv >= MV_COUNT + MACROS) {              /* POLY: every reel muted, or not; the last: the twins alone */
                if (down & bit) {
                    uint32_t b = mv - MV_COUNT - MACROS;
                    rl_mute ^= (uint8_t)(1u << b);
                    rl_say(b ? (rl_mute & 2u ? "TWINS -" : "TWINS +") : rl_mute & 1u ? "MUTED" : "REELS +");
                }
                continue;
            }
            if (mv >= MV_COUNT && mv < MV_COUNT + MACROS) {    /* a macro key: held, its knobs move */
                uint32_t mk = 1u << (mv - MV_COUNT);
                if (notes & bit) {
                    if (!(mc_held & mk)) { mc_held |= mk; mc_last = mv - MV_COUNT; sw_turned_ms = fm1_ms; }
                } else if (mc_held & mk) {
                    mc_held &= ~mk;
                    if (mc_keep & mk) {                 /* FREEZE was pressed: the moves become the knobs' values (UNDO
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
            if (!(down & bit)) continue;
            if (mv == MV_FREEZE && mc_held) { mc_keep |= mc_held; continue; }   /* (not the reel's FREEZE) */
            rl_move(mv, sv_held);
        } else if (down & bit) {                        /* a note: F2 .. G4 (key 0 = MIDI 41), or the scale's */
            int root = kb_root(i);
            if (was_down & bit) ev_put(EV_OFF, i + 1u, 0, 0);   /* (let go and struck again within a frame) */
            if (root < 0 || root > 127) continue;
            if (sw_page == PG_STEPS && !lp_arm && !rl_arm) {       /* STEPS: the key is the place's note (heard) */
                uint32_t at = knob[K_ST_STEP] % LP_MAX, nt = (uint32_t)(root < 36 ? 36 : root > 83 ? 83 : root);
                st_edit_ms = fm1_ms;                    /* (playing: the wheel stops at STEP a while) */
                if (!lp_root[at]) { lp_len[at] = 2u; lp_vel[at] = 102u; }
                lp_chord[at] = sw_kv[K_KMODE] == KM_CHORDS;
                lp_root[at] = (uint8_t)nt; st_shown = 999u;
                sw_turned = K_ST_ROOT + 1u; sw_turned_ms = fm1_ms;
                if (!sw_groove) ev_put(EV_PULSE, 0, at, 0);
            } else ev_put(sw_keys_pulse() ? EV_KEY_PULSE : EV_KEY, i + 1u, (uint32_t)root, 90u);
        }
        if (!sw_key_black(i) && ((was_down | down) & bit) && !(notes & bit)) ev_put(EV_OFF, i + 1u, 0, 0);   /* (down too: a tap within one frame) */
    }
    was_down = notes;
    {   /* the moves of macro keys let go glide back: a whole move in 0.2 s */
        uint32_t mm, j, dt = fm1_ms - mc_ms;
        float g = (float)(dt > 100u ? 100u : dt) * (1.0f / 200.0f);
        mc_ms = fm1_ms;
        for (mm = 0; mm < MACROS; mm++)
            if (!((mc_held >> mm) & 1u))
                for (j = 0; j < 4u; j++) mc_amt[mm][j] = mc_amt[mm][j] > g ? mc_amt[mm][j] - g : 0.0f;
    }
    {   /* SELECT: the page; KNOB 1-4 (encoders 2..5): its four, or with a macro key held, its four moves;
         * ALGORITHM: CHORD, PRESETS: the top reel's SOUND (encoders as Tessera's panel maps them by default). One step a detent */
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
                n = pb_n(pb_down - 1u);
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
                n = pb_n(pb_down - 1u);
                pg += (int32_t)pb_at(pb_down - 1u, sw_page) - 1;
                sw_page = PB_LIST[pb_down - 1u][pg < 0 ? 0 : pg >= n ? n - 1 : pg];
                pb_list = 1; pb_help = pb_tap = 0;
                sw_turned = 0; sw_turned_ms = fm1_ms;
                continue;
            }
            if (i < 4u && !mc_held && REC.knobs_on && sw_turned == K_RL_SOUND + 1u && sw_page != PG_VOICE && sw_page != PAGE_PERFORM) {
                sw_page = PG_VOICE; pb_cur = PB_EDIT;   /* SOUND turned on another page has VOICE's dials up: KNOB 1-4 are what they show, and
                                                         * VOICE stays (Theo 2026-12-26: ATTACK turned DECK's ECHO) */
            }
            if ((UI_BTNS >> SW_BTN_OCTUP) & 1u) {     /* OCT+ held: what the knob does, its value left alone */
                oc_used = 1;
                if (!(i < 4u && (sw_page == PG_ABOUT || (sw_page < PAGES && sw_spare(sw_page * 4u + i))))) { /* (no settings to explain: ABOUT, an empty place) */
                    uint32_t h = 1u + (i < 4u ? sw_page * 4u + i : i == 4u ? K_RL_RING : K_RL_SOUND);
                    if (h == pb_help) {                 /* the same knob turned on: its next card, or back */
                        int32_t c = (int32_t)hp_card + st;
                        hp_card = (uint32_t)(c < 0 ? 0 : c >= (int32_t)hp_cards ? (int32_t)hp_cards - 1 : c);
                    }
                    pb_help = h;
                }
                continue;
            }
            if (i == 4u) { rl_ring_turn(st); continue; }   /* ALGORITHM: the ring, whatever shows (Theo 2026-12-24) */
            sw_turned_ms = fm1_ms;
            if (i < 4u && mc_held) {                    /* a macro key held: its move */
                uint32_t mm = (mc_held >> mc_last) & 1u ? mc_last : (uint32_t)__builtin_ctz(mc_held);
                float a = mc_amt[mm][i] + (float)st * (1.0f / MC_STEPS);
                mc_amt[mm][i] = a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a;
                sw_turned = 0;
                continue;
            }
            if (i < 4u && sw_page == PG_ABOUT) { if (i == 1u && ab_usb) ab_usb_turn(st, HELP_LINES); if (!i && !ab_step(st)) { ab_view += st > 0 ? 1 : -1; if (ab_view > 1) ab_view = 1; if (ab_view < -1) ab_view = -1; } sw_turned = 0; continue; }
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
            k = i < 4u ? sw_page * 4u + i : K_RL_SOUND;
            if (k < K_COUNT && sw_spare(k)) { sw_turned = 0; continue; }   /* (an empty place) */
            if (i < 4u && (UI_BTNS >> SW_BTN_OCTDN) & 1u) od_used = 1;   /* (OCT- held to turn: no octave) */
            if (i < 4u && (UI_BTNS >> SW_BTN_OCTDN) & 1u && sw_is_fine(k)) {   /* FINE: eighths */
                v = 8 * (int32_t)knob[k] + (int32_t)knob_f[k] + st;
                v = v < 0 ? 0 : v > 8 * (int32_t)K_MAX[k] ? 8 * (int32_t)K_MAX[k] : v;
                knob[k] = (uint8_t)(v >> 3); knob_f[k] = (uint8_t)(v & 7);
            } else if (k == K_RL_LOOP && sv_held) {     /* SAVE held: cut, not stretched */
                rl_trim(st);
            } else if (k == K_RL_RING) {
                rl_ring_turn(st);
            } else if (k == K_RL_PLACE) {  /* PLACE: the head moved, or the loop slipped (rl_place_turn) */
                rl_place_turn(st);
            } else if (k == K_ST_STEP) {   /* STEP: round the record, past the last place to 1:1 */
                int32_t n = (int32_t)lp_places();
                v = ((int32_t)knob[k] % n + st % n + n) % n;
                knob[k] = (uint8_t)v;
            } else {
                v = (int32_t)knob[k] + st;
                v = v < 0 ? 0 : v > (int32_t)K_MAX[k] ? (int32_t)K_MAX[k] : v;
                while (k == K_FD_TGT && sw_spare((uint32_t)v) && v + (st > 0 ? 1 : -1) >= 0 && v + (st > 0 ? 1 : -1) <= (int32_t)K_MAX[k]) v += st > 0 ? 1 : -1;   /* (FADERS: no empty place) */
                if (k == K_FD_TGT && sw_spare((uint32_t)v)) v = knob[k];   /* (the last places are empty) */
                knob[k] = (uint8_t)v;
            }
            if (k == K_NOTES) knob[K_CHORD] = CH_SCALE;  /* (else it would do nothing) */
            sw_chord_turned(k);
            sw_turned = k + 1u; sw_hand_ms = fm1_ms; sw_cc_turned = 0;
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
    for (i = 0; i < MV_COUNT + MACROS + 2u; i++) {      /* the black keys' lights: ADD while there is something to add,
                                                         * FREEZE the top reel frozen, a macro while its moves are in, a mute on */
        uint32_t k, p = 0, on = 0, j, tr = knob[K_RL_RING] % RL_REELS;
        if (i == MV_ADD) on = (uint32_t)rl_heard_any(rl_reel[tr].len ? rl_free_reel(tr) % RL_REELS : tr);
        else if (i == MV_FREEZE) on = (rl_reel[tr].flags & RLF_FROZEN) != 0;
        else if (i >= MV_COUNT + MACROS) on = rl_mute >> (i - MV_COUNT - MACROS) & 1u;
        else if (i >= MV_COUNT) {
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
        if (i == K_NOTES) knob[K_CHORD] = CH_SCALE;
        sw_chord_turned(i);
        if (i == K_RL_PLACE) { uint32_t tr = knob[K_RL_RING] % RL_REELS, n = rl_reel[tr].len / (RL_TPB / 4u); if (n && !sw_groove) rl_cur[tr] = (uint16_t)((v - 1u) * (n - 1u) / 127u); }   /* (HEAD: along the loop, stopped) */
        if (!sw_hand_ms || fm1_ms - sw_hand_ms >= 2500u) { sw_turned = i + 1u; sw_turned_ms = fm1_ms; sw_cc_turned = sw_turned; }
    }
    for (i = 0; i < 2u; i++) {                          /* crow's inputs (crow.c): a move at 2.5 V, else a setting's range. The screen stays as it is */
        static uint8_t high;
        uint32_t v = sw_cv_in[i], t = knob[K_CI_1 + i], k;
        if (!v) continue;
        sw_cv_in[i] = 0; v--;
        if (t && t <= 4u) {
            uint32_t was = high >> i & 1u, on = was ? v >= 56u : v >= 64u;
            high = (uint8_t)((high & ~(1u << i)) | on << i);
            if (on && !was) rl_move(t - 1u, 0);
        } else if (t) {
            k = CI_T[(t - 5u) % CI_TN];
            knob[k] = (uint8_t)((v * K_MAX[k] + 63u) / 127u); knob_f[k] = 0;
            sw_chord_turned(k);
        }
    }
    if (sw_cc_move) { uint32_t m = sw_cc_move - 1u; sw_cc_move = 0; rl_move(m, 0); }
    {   /* TEMPO: turned, it sets the tempo (not while a clock is followed); else it shows TAP's or the clock's */
        static uint32_t shown = 999u;
        uint32_t f = sw_f16, bpm = (169344000u + f / 2u) / f, kb = bpm < 40u ? 0u : bpm > 240u ? 200u : bpm - 40u;
        if (shown != 999u && knob[K_TEMPO] != shown && !sw_sync) sw_f16 = 169344000u / (knob[K_TEMPO] + 40u);
        else knob[K_TEMPO] = (uint8_t)kb;
        shown = knob[K_TEMPO];
    }
    {   /* ECHO TIME follows the tempo, smoothed; a change under 0.3 % is let be (a clock's jitter would bend the
         * echoes all the time) */
        float s16 = (float)sw_f16 * (1.0f / (256.0f * SR)), d = s16 - sw_step_s;
        if (fm_fabsf(d) > 0.003f * sw_step_s) sw_step_s += d * (fm_fabsf(d) > 0.05f * sw_step_s ? 1.0f : 0.25f);
    }
    sw_apply();
    if (fm1_ms - load_ms >= 500u) { load_ms = fm1_ms; sw_cpu_peak_q8 = sw_cpu_q8; }
    if (!ui_shut) { sw_draw(); UI_SHOWN(); }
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
/* The wheel (and WARP) turns with the bar while PLAY (or a clock) runs. Stopped, it slows down evenly to the next bar line
 * (the one after if that is too near to stop by), so it rests with the label upright, where PLAY starts the bar.
 * BRAKE: it stops in rv_brake_s, evenly, wherever that leaves it */
static float rv_pos, rv_v, rv_a, rv_left;               /* bars (0..1); bars/s; bars/s/s; bars left to the line */
static float rv_vrun;                                   /* bars/s as PLAY last turned it */
static uint32_t rv_run;                                 /* 0 still, 1 turning with the bar, 2 slowing down */
SW_INLINE void sw_vis_turn(uint32_t f)
{
    const float dt = (float)BLOCK / SR;
    if (sw_groove) {
        rv_brake_s = 0.0f;
        rv_pos = (float)sw_pos16() * (1.0f / 65536.0f);
        rv_v = SR * 256.0f / (16.0f * (float)f);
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
/* The voices are most of the audio's time, so the FM-1's second core (CPU1) renders the odd ones while this core renders
 * the even ones. CPU1 runs only RAM code: this kernel and reels_voices are in .audio_text, with every helper inlined
 * (tools/audio_calls.py checks it). If CPU1 is offline, busy, faulted or stalled, this core renders every voice */
static SW_HOT void sw_core1(void *ctx)                  /* CPU1: its half of the voices, then the last block's reverb and tape */
{
    (void)ctx;
    reels_voices(E.reels, 1, 2);
    engine_side(&E);
}
static SW_HOT void sw_render(void)
{
    int on1;
    reverb_ready(&E.reverb);                            /* (so CPU1 never sets the reverb up from flash) */
    reels_prep(E.reels);                                /* control rate: before CPU1 reads it */
    on1 = audio_worker_submit(sw_core1, 0);
    reels_voices(E.reels, 0, 2);
    if (on1 && audio_worker_join()) sw_cores = 2;
    else {
        if (on1) engine_side_lost();                    /* (a stalled CPU1: its half block dropped, once; then CPU0 alone) */
        else { reels_voices(E.reels, 1, 2); engine_side(&E); }   /* (one core: CPU0 does CPU1's part too) */
        sw_cores = 1;
    }
    engine_main(&E, sw_L, sw_R);
}
/* ---- the MIDI follower: USB and TRS MIDI in, all channels (the platform's ring, timed: each event plays at its own
 * block, a fixed ~6 ms after it came, as in Tessera).
 *   Clock (24 a beat): the bar follows its pulses, six a 16th; the tempo is their interval, smoothed, and sets the
 *     record, PLAY's groove and the delay lines' times. No pulses for half a second: the bar runs on alone, at the
 *     last tempo.
 *   Start: PLAY from the top; Continue: PLAY from where it is; Stop: PLAY off. Song Position: where the next pulse
 *     lands.
 *   Notes, any channel: as the white keys, at the note they are (KEYS MODE CHORDS: a chord on each), as hard as they
 *     are played, recorded like them. The sustain pedal (CC 64) holds them.
 *   CCs: MIDI_CC_KNOB's; 20 ADD, 21 FREEZE, 22 TWIN, 23 ERASE (64 and up); FADERS' links first. 123: all notes off. ---- */
/* ---- MIDI OUT (GLO): to the computer, over USB (the FM-1's TRS jack takes MIDI in only). From the audio interrupt,
 * as the platform's midi_out_event wants. CLOCK: 24 a quarter note from Reel's own tempo, always while ON, Start on the
 * bar's top when PLAY starts, Stop when it stops; none while Reel follows a clock (it would go back to where it came
 * from). KEYS OUT: the keys' and the pulse's notes; REELS OUT: the reels' ---- */
static uint32_t mo_pc;                                  /* clock pulses sent in this 16th (6: all) */
static uint8_t mo_play;                                 /* Start sent, no Stop since */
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
    mon_midi(&mon_mout, st, d1, d2);
    midi_out_event((st >> 4) | (to & 15u) << 4 | st << 8 | (d1 & 127u) << 16 | (d2 & 127u) << 24);   /* (USB MIDI: cable, CIN, the bytes) */
}
static void mo_rt(uint32_t b) { mon_midi(&mon_mout, b, 0, 0); midi_out_event(0x0Fu | b << 8); }   /* a realtime byte: clock, Start, Stop (to all) */
/* the notes sent and not yet off: the reels' and the pulse's off when due (blocks), a key's when it lets go (key) */
#define RL_MO_N 32u
static struct { uint32_t blocks; uint8_t note, ch, to, key; } rl_mo[RL_MO_N];
static void rl_mo_off(uint32_t k) { mo_send_to(rl_mo[k].to, 0x80u | rl_mo[k].ch, rl_mo[k].note, 0); rl_mo[k].blocks = 0; }
static void mo_note(uint32_t ch, uint32_t to, uint32_t note, float vel, uint32_t blocks, uint32_t key)
{
    uint32_t k, at = RL_MO_N, soon = 0, v = (uint32_t)(vel * 127.0f + 0.5f);
    if (note > 127u || ch > 15u) return;
    for (k = 0; k < RL_MO_N; k++) {
        if (rl_mo[k].blocks && rl_mo[k].note == note && rl_mo[k].ch == ch) { rl_mo_off(k); at = k; break; }   /* (the same note again: off first) */
        if (!rl_mo[k].blocks && at == RL_MO_N) at = k;
        if (rl_mo[k].blocks && (!rl_mo[soon].blocks || rl_mo[k].blocks < rl_mo[soon].blocks)) soon = k;
    }
    if (at == RL_MO_N) { at = soon; rl_mo_off(at); }    /* (all in use: the one ending soonest, now) */
    rl_mo[at].note = (uint8_t)note; rl_mo[at].ch = (uint8_t)ch; rl_mo[at].to = (uint8_t)to; rl_mo[at].key = (uint8_t)key;
    rl_mo[at].blocks = blocks;
    mo_send_to(to, 0x90u | ch, note, v < 1u ? 1u : v > 127u ? 127u : v);
}
static uint32_t mo_blocks(float hold_s) { return 1u + (uint32_t)(hold_s * SR / (float)BLOCK); }
static void rl_mo_block(uint32_t all)                   /* each block: the notes due off (all: STOP, every one but the keys') */
{
    uint32_t k;
    for (k = 0; k < RL_MO_N; k++) if (rl_mo[k].blocks && !rl_mo[k].key && (all || !--rl_mo[k].blocks)) { rl_mo[k].blocks = 1; rl_mo_off(k); }
}
/* ---- the keys, and MIDI's: a key on, in the sound of the reel at the top (or the pulse's, on its pages), and off.
 * Numbers: 1 .. 27 the FM-1's, 28 .. 155 MIDI's notes ---- */
#define KB_MIDI 28u
static void kq_put(uint32_t key, uint32_t note, uint32_t vel, uint32_t root, uint32_t chord, uint32_t pulse)
{
    uint32_t q = kq_w % KQ_N, a = rl_arm;
    if (kq_w - kq_r >= KQ_N) return;
    kq[q].clk = rl_clock; kq[q].ph = a ? rl_ph[(a - 1u) % RL_REELS] : 0.0f;
    kq[q].key = (uint8_t)key; kq[q].note = (uint8_t)note; kq[q].vel = (uint8_t)vel; kq[q].root = (uint8_t)root; kq[q].chord = (uint8_t)chord; kq[q].pulse = (uint8_t)pulse;
    RING_PUBLISH();
    kq_w++;
}
static void gr_hit(uint32_t i, uint32_t k, float vel);
static void key_on(uint32_t key, int root, uint32_t vel, uint32_t pulse)   /* vel 1 .. 127 */
{
    uint8_t nt[CHORD_MAX];
    uint32_t chord = sw_kv[K_KMODE] == KM_CHORDS, n = 1, i;
    float v = 0.15f + 0.85f * (float)vel * (1.0f / 127.0f);
    if (root < 0 || root > 127) return;
    if (!pulse && rl_top_drums()) {                     /* the kit by hand: the white keys KICK, SNARE, HATS, PERC over and over; MIDI, General MIDI's. Not heard by ADD */
        uint32_t k = key < KB_MIDI ? sw_white(key - 1u) & 3u : root == 35 || root == 36 ? (uint32_t)DR_KICK : root >= 37 && root <= 40 ? (uint32_t)DR_SNARE :
                     root == 42 || root == 44 || root == 46 ? (uint32_t)DR_HATS : root >= 41 ? (uint32_t)DR_PERC : (uint32_t)DR_KICK;
        gr_hit(knob[K_RL_RING] % RL_REELS, k, v * sw_kf[K_MX_KEYS] * (1.0f / 16.0f));
        if (sw_kv[K_MO_CHORDS] != MO_OFF) mo_note(sw_kv[K_MO_CH] & 15u, mo_bits(sw_kv[K_MO_CHORDS] - 1u), GR_GM[k], (float)vel * (1.0f / 127.0f), 0xFFFFFFFFu, key);
        return;
    }
    nt[0] = (uint8_t)root;
    if (chord) n = kb_chord(root, nt);
    for (i = 0; i < n; i++) {
        (void)reels_key(E.reels, pulse ? RB_PULSE : RB_KEYS, (float)nt[i], v * (n > 3u ? 0.8f : 1.0f), (int)key);
        kq_put(key, nt[i], 1u + vel * (RL_VEL - 1u) / 127u, i ? 0u : (uint32_t)root, chord, pulse);
        if (sw_kv[K_MO_CHORDS] != MO_OFF) mo_note(sw_kv[K_MO_CH] & 15u, mo_bits(sw_kv[K_MO_CHORDS] - 1u), nt[i], (float)vel * (1.0f / 127.0f), 0xFFFFFFFFu, key);
    }
}
static void key_off(uint32_t key)                       /* 0: every one */
{
    uint32_t k;
    reels_key_off(E.reels, (int)key);
    for (k = 0; k < RL_MO_N; k++) if (rl_mo[k].blocks && rl_mo[k].key && (!key || rl_mo[k].key == key)) rl_mo_off(k);
    kq_put(key, 0, 0, 0, 0, 0);
}
/* the pulse: a place's note (or a chord on it), as long as it is */
static void pulse_play(uint32_t at)
{
    uint8_t nt[CHORD_MAX];
    int root = (int)lp_root[at] + (int)sw_kv[K_LP_SHIFT] - 12;
    uint32_t n = 1, i;
    float v = (float)lp_vel[at] * (1.0f / 127.0f), hold = (float)lp_len[at] * (float)sw_f16 * (1.0f / (256.0f * SR));
    if (!lp_root[at] || root < 0 || root > 127) return;
    nt[0] = (uint8_t)root;
    if (lp_chord[at]) n = kb_chord(root, nt);
    for (i = 0; i < n; i++) {
        (void)reels_note(E.reels, RB_PULSE, (float)nt[i], 0.15f + 0.85f * v * (n > 3u ? 0.8f : 1.0f), hold, 1.0f);
        if (sw_kv[K_MO_CHORDS] != MO_OFF) mo_note(sw_kv[K_MO_CH] & 15u, mo_bits(sw_kv[K_MO_CHORDS] - 1u), nt[i], v, mo_blocks(hold), 0);
    }
}
static void mo_block(void)                              /* each block: the notes' ends; Stop */
{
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

enum { MC_MOVE = 20 };                                  /* CC 20 .. 23: the four moves */
static const uint8_t MIDI_CC_KNOB[][2] = {             /* CC, knob */
    {12, K_FEEDBACK}, {13, K_ECHO}, {14, K_ECHO_TONE}, {15, K_EC_TIME}, {16, K_CHORD}, {17, K_RL_SOUND}, {18, K_SPREAD},
    {19, K_INVERSION}, {74, K_RL_TONE}, {73, K_RL_ATT}, {72, K_RL_REL}, {76, K_SW_RATE}, {77, K_SW_DEPTH}, {91, K_REVERB},
    {93, K_CHORUS}, {94, K_SATURATE}};
static struct {
    uint32_t last;                                      /* the last pulse's time (ticks) */
    float iv;                                           /* the pulses' interval, smoothed (ticks) */
    uint32_t pc;                                        /* pulses into the 16th (0..5) */
    uint32_t sus, late[4];                              /* the pedal down; the notes let go since (off when it comes up) */
} mf;
#ifndef MF_TICKS_FRAME                                  /* (a host with its own clock and rate gives its own) */
#define MF_TICKS_FRAME 544u                             /* TIMER4 ticks a frame (24 MHz / 44,117.6 Hz) */
#endif
#define MF_LOST (500u * MIDI_TICKS_PER_MS)

static uint32_t sw_step_now(void) { uint32_t n = lp_places(); return ((sw_bars % (n / 16u)) * 16u + sw_step) % n; }
/* the reels, played from the tape (tape.c), as a tape plays: each its own playhead, moved on each block at the tempo
 * times its SPEED and DRIFT, so a reel at another speed is higher and slower or lower and faster, and one with DRIFT
 * slides against the others (Reich). A note sounds when the playhead passes its start, held its length (at the
 * reel's speed), let go over the release, in the reel's SOUND at its PAN. LEVEL scales the velocity. STOP lets all go and winds every reel back to its
 * start. Following a MIDI clock: the tempo the clock's (each 16th's frames, f) */
/* WEAR (the design's "Wear"): each pass a reel ages by its WEAR (100 %: worn out in about 40 passes; 5 %: 800), unless
 * FROZEN. As it ages its notes darken (the tone lost), waver (wow and flutter), go missing or are cut short
 * (dropouts), fade, and a ghost of each sounds faintly a beat early (print-through); worn out, it is gone (the main
 * loop frees the reel) */
#define RL_AGE_STEP 82u
static uint32_t rl_rnd(void) { static uint32_t x = 0x9E3779B9u; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x; }
static float rl_rndf(void) { return (float)(rl_rnd() >> 8) * (1.0f / 16777216.0f); }   /* 0 .. 1 */
#include "crow.c"
static float rl_wow[RL_REELS];                          /* each reel's wow, a slow wobble's phase */
/* REELS OUT (MIDI's fourth): the reels' notes out on that channel (or each reel on its own), to where KEYS OUT sends
 * (else to all), each held as long as it sounds; STOP sends every one's off */
static void rl_mo_on(uint32_t reel, uint32_t note, float vel, float hold_s)
{
    uint32_t c = sw_kv[K_MO_REELS];
    if (c) mo_note((c > MO_REELS_EACH ? c - MO_REELS_EACH + reel : c) - 1u, sw_kv[K_MO_CHORDS] != MO_OFF ? mo_bits(sw_kv[K_MO_CHORDS] - 1u) : 0u, note, vel, mo_blocks(hold_s), 0);
}
/* AGEING (ENV again) sets how much of each: 10 of 20 as designed */
static float rl_rev_at(const RlReel *r, const RlNote *e, float fl, float tail)   /* where note e sounds on its reel: as written;
                                                         * REVERSE: the loop's mirror, its end where its start was, tail early */
{
    float x;
    if (!(r->flags & RLF_REV)) return (float)rl_q_at(r, e->at);
    x = fl - (float)rl_q_at(r, e->at) - (float)e->len - tail;
    while (x < 0.0f) x += fl;
    return x >= fl ? 0.0f : (float)(uint32_t)x;
}
static int rl_is_new(uint32_t i, const RlNote *e)
{
    uint32_t j;
    for (j = 0; j < RL_FRESH; j++) if (rl_new[j].note == e->note + 1u && rl_new[j].reel == i && rl_new[j].at == e->at && rl_clock < rl_new[j].till) return 1;
    return 0;
}
static int rl_q_twice(const RlReel *r, uint32_t first, uint32_t k)   /* QUANTISE: an earlier note of the same pitch has its place already */
{
    uint32_t j, at;
    if (!rl_qu(r)) return 0;
    at = rl_q_at(r, rl_note[first + k].at);
    for (j = 0; j < k; j++) if (rl_note[first + j].note == rl_note[first + k].note && rl_q_at(r, rl_note[first + j].at) == at) return 1;
    return 0;
}
#include "shed.c"
static void rl_play(const RlReel *r, uint32_t i, const RlNote *e, float sec, float rate, float ghost, float ext)
{
    float a = sw_reel_age(r), v, hold, wob, wv = 0.1f * sw_kf[K_AG_WAVER], old = rl_layers(r) ? (float)e->age * (1.0f / (float)RL_SPENT) : 0.0f;
    const float drop = a;                               /* (LAYERS: a note sinks, 36 dB from new to gone; none goes missing) */
    int note = (int)e->note + rl_semis(r->speed), k;
    if (ghost == 0.0f && a > 0.0f && rl_rndf() < 0.06f * sw_kf[K_AG_DROP] * drop) { sh_drop(i, r, e); return; }   /* a dropout */
    if (ghost == 0.0f) rl_lit |= (uint8_t)(1u << i);   /* (its roller lights: a dropout or a ghost doesn't) */
    v = (0.15f + 0.85f * (float)e->vel / (float)RL_VEL) * (1.0f - 0.7f * a) * (ghost > 0.0f ? ghost : 1.0f);
    if (old > 0.0f) { v *= fm_exp2f(-6.0f * old); a += old; if (a > 1.0f) a = 1.0f; }
    hold = ((float)e->len * sec / rate + ext) * (1.0f - 0.05f * sw_kf[K_AG_DROP] * drop * rl_rndf());   /* (cut short, now and then; REVERSE: its swell too) */
    if (hold < 0.02f) hold = 0.02f;
    wob = wv * a * (0.35f * fm_sinf(rl_wow[i]) + 0.3f * (rl_rndf() - 0.5f));     /* semitones: wow, flutter */
    k = reels_note(E.reels, (int)i, (float)note + wob, v, hold, 1.0f - 0.085f * sw_kf[K_AG_TONE] * a);
    if (k >= 0) {
        E.reels->v[k].wd = 0.4f * wv * a;       /* (and it wavers as it holds, more as it ages) */
        if (old > 0.0f && sw_kf[K_AG_TONE] > 0.0f) {    /* LAYERS: the reel's low-pass is all its notes'; an old one's own is under it */
            const RlBus *b = &E.reels->b[i];
            E.reels->v[k].dk = onepole(b->cut * RS_OPEN[b->sound] * fm_exp2f(1.0f - 0.45f * sw_kf[K_AG_TONE] * old), DR);
        }
    }
    note += (int)sw_kv[K_DK_SPEED] - (int)RL_SPEED0;
    if (ghost == 0.0f) cw_note(i, (float)note + wob, v, mo_blocks(hold));
    if (ghost == 0.0f && note >= 0) rl_mo_on(i, (uint32_t)note, v > 1.0f ? 1.0f : v, hold);   /* (REELS OUT; no ghosts) */
}
/* REEL ARP: the steps of reel i in this block, p0 to p1 (past fl: round again). Each is the reel's own note, as long as its step but a
 * gap, in the reel's sound; REVERSE: its swell first, as for any note. No print-through ghosts of it */
static void rl_arp_block(uint32_t i, float p0, float p1, float fl, float sec, float rate)
{
    static uint8_t last[RL_REELS];
    const RlReel *r = &rl_reel[i];
    uint32_t g = rl_arp(r), first = rl_first(i), k, w;
    p0 += rl_tail[i]; p1 += rl_tail[i];
    if (p0 >= fl) { p0 -= fl; p1 -= fl; }
    for (w = 0; w < 2u; w++) {
        float a = w ? -0.5f : p0, b = w ? p1 - fl : p1;
        if (w && p1 < fl) return;
        for (k = a < 0.0f ? 0u : ((uint32_t)a / g + 1u) * g; (float)k <= b && (float)k < fl; k += g) {
            uint32_t x = rl_rnd() >> 8;
            int n = rl_arp_pick(r, first, k, g, x);
            RlNote e;
            if (n >= 0 && r->arp >> 4 == AO_RANDOM && n == (int)last[i]) n = rl_arp_pick(r, first, k, g, x + 1u);   /* (not the same twice, if there is another) */
            if (n < 0 || first + (uint32_t)n >= RL_NOTES) continue;
            last[i] = (uint8_t)n;
            e = rl_note[first + (uint32_t)n];
            if (rl_is_new(i, &e)) continue;
            e.len = (uint16_t)g;
            rl_play(r, i, &e, sec, rate, 0.0f, (rl_tail[i] - 0.15f * (float)g) * sec / rate);
        }
    }
}
#include "groove.c"
static void rl_block(uint32_t f)                        /* audio: a block of BLOCK frames; f: a 16th's frames, Q8 */
{
    static uint32_t on, placed;
    uint32_t i, k, hush = 0;
    const float deck = E.reels->bend_now == 0.0f ? 1.0f : fm_exp2f(E.reels->bend_now * (1.0f / 12.0f));   /* DECK SPEED, as it glides */
    static uint8_t mute_was;
    float tick = (float)f * (1.0f / (256.0f * 6.0f)), adv = (float)BLOCK / tick, sec = tick * (1.0f / SR);   /* (frames a tick; ticks a block) */
    {   /* a MIDI clock followed: a tick a pulse, counted, not the tempo's estimate, so the reels stay in step with it
         * however long they run; SPEED and DRIFT move against it by their exact ratios */
        static uint32_t seen;
        uint32_t p = rl_pulses, d = p - seen;
        seen = p;
        if (sw_sync) adv = (float)(d > 48u ? 48u : d);
    }
    rl_clock += adv;                                    /* (the tempo's clock, stopped too: ADD's) */
    if (rl_seek >= 0) {                                 /* Start, Song Position: each reel where it would be (its own rate) */
        float at = (float)rl_seek;
        rl_seek = -1;
        for (i = 0; i < RL_REELS; i++) {
            float fl = (float)rl_reel[i].len, x = at * rl_rate(&rl_reel[i]) * deck;
            if (!rl_reel[i].len) continue;
            x -= (float)(uint32_t)(x / fl) * fl;
            rl_ph[i] = x - 0.001f;                      /* (a note there sounds with the next pulse) */
        }
        if (sw_groove) on = 1; else placed = 1;        /* (stopped: kept for when it starts) */
    }
    rl_mo_block(!sw_groove);                            /* (REELS OUT's notes off when due; STOP: all) */
    if (!sw_groove) { if (on) { on = 0; if (!br_on) reels_off(E.reels, 0xBFu); for (i = 0; i < RL_REELS; i++) rl_ph[i] = 0.0f; } return; }
    if (!on) { on = 1; if (!placed) for (i = 0; i < RL_REELS; i++) rl_ph[i] = -0.001f; placed = 0; mt_start(); memset(gr_pass, 0, sizeof gr_pass); }   /* (the notes at 0 sound on the first block) */
    if (rl_mute & ~mute_was) {                          /* a mute just on: what they hold let go, over the RELEASE */
        for (i = 0; i < RL_REELS; i++) if ((rl_mute & 1u) || (rl_reel[i].flags & RLF_TWIN)) hush |= 1u << i;
        reels_off(E.reels, hush);
        cw_hush(hush);
    }
    mute_was = rl_mute;
    for (i = 0; i < RL_REELS; i++) {
        const RlReel *r = &rl_reel[i];
        uint32_t len = r->len, first = rl_first(i);
        float rate, p0, p1, fl;
        if (!len) continue;
        rate = rl_rate(r) * deck; fl = (float)len;
        {   /* REVERSE: the swell, in this reel's ticks (half its loop at most) */
            float t = r->flags & RLF_REV ? rl_rev_s(r) * rate / sec : 0.0f;
            rl_tail[i] = t > 0.5f * fl ? 0.5f * fl : t;
        }
        p0 = rl_ph[i]; p1 = p0 + adv * rate;
        if (!((rl_mute & 1u) || ((rl_mute & 2u) && (r->flags & RLF_TWIN))))
            if (r->sound == RS_DRUMS) gr_block(i, p0, p1, fl);   /* (its notes, if it had any, wait) */
            else if (rl_arp(r)) rl_arp_block(i, p0, p1, fl, sec, rate);
            else for (k = 0; k < r->n && first + k < RL_NOTES; k++) {
                const RlNote *e = &rl_note[first + k];
                float a = rl_rev_at(r, e, fl, rl_tail[i]), ext = rl_tail[i] * sec / rate;
                if ((a > p0 && a <= p1) || (p1 >= fl && a + fl > p0 && a + fl <= p1) || (p0 < 0.0f && a == 0.0f)) { if (!rl_is_new(i, e) && !rl_q_twice(r, first, k)) rl_play(r, i, e, sec, rate, 0.0f, ext); }
                if (sw_reel_age(r) > 0.25f) {             /* print-through: its ghost a beat early, faint */
                    float g = a - (float)RL_TPB;
                    if (g < 0.0f) g += fl;
                    if (((g > p0 && g <= p1) || (p1 >= fl && g + fl > p0 && g + fl <= p1)) && rl_rndf() < 0.1f * sw_kf[K_AG_GHOST] * sw_reel_age(r))
                        rl_play(r, i, e, sec, rate, 0.15f * sw_reel_age(r), ext);
                }
            }
        if (rl_layers(r) && !(r->flags & RLF_FROZEN))   /* LAYERS: each note a pass older as it goes by, heard or muted */
            for (k = 0; k < r->n && first + k < RL_NOTES; k++) {
                RlNote *e = &rl_note[first + k];
                const int arp = rl_arp(r) != 0;         /* (REEL ARP: older once its last step has gone, so the last pass is whole) */
                float a = !arp ? rl_rev_at(r, e, fl, rl_tail[i]) : r->flags & RLF_REV ? fl - (float)e->at : (float)((e->at + e->len) % len);
                if (a >= fl) a = 0.0f;
                if (((a > p0 && a <= p1) || (p1 >= fl && a + fl > p0 && a + fl <= p1) || (!arp && p0 < 0.0f && a == 0.0f)) && !rl_is_new(i, e)) {
                    const uint32_t g = (uint32_t)e->age + RL_SPENT / rl_layers(r);
                    e->age = (uint16_t)(g > RL_SPENT ? RL_SPENT : g);
                }
            }
        if (p1 >= fl && r->wear && !rl_layers(r) && !(r->flags & RLF_FROZEN)) {   /* a pass: older */
            uint32_t g = (uint32_t)r->age + (uint32_t)r->wear * RL_AGE_STEP;
            rl_reel[i].age = (uint16_t)(g > RL_AGE_MAX ? RL_AGE_MAX : g);
        }
        rl_wow[i] += 6.2831853f * 0.3f * (float)BLOCK / SR;
        if (rl_wow[i] > 6.2831853f) rl_wow[i] -= 6.2831853f;
        if (p1 >= fl) { cw_round(i); mt_round(i); }
        while (p1 >= fl) p1 -= fl;
        rl_ph[i] = p1;
    }
}
/* REEL: PLACE turned. Stopped, the head goes round the reel at the top, a 16th a click (past the end to its start);
 * playing, that reel's loop slips a 16th a click against the others (Reich's phasing by hand; DRIFT will be the
 * automatic one) */
static void rl_place_turn(int32_t st)
{
    uint32_t r = knob[K_RL_RING] % RL_REELS, len = rl_reel[r].len, q = RL_TPB / 4u, n = (len + q - 1u) / q;
    if (!n) return;
    if (sw_groove) {
        float p = rl_ph[r] + (float)(st * (int32_t)q);   /* (the audio moves it on meanwhile: a block's worth at most lost) */
        while (p < 0.0f) p += (float)len;
        while (p >= (float)len) p -= (float)len;
        rl_ph[r] = p;
    } else rl_cur[r] = (uint16_t)(((int32_t)rl_cur[r] + st % (int32_t)n + (int32_t)n) % (int32_t)n);
}
/* REEL: PITCH and LENGTH show the note at the head of the reel at the top and, turned, write it: PITCH from NONE puts
 * a note there (the last pitch written, held a beat; an empty reel gets its own ODD length first: 13 .. 31 beats);
 * PITCH back to NONE takes it away */
static void rl_head_frame(void)                         /* main loop */
{
    static uint8_t kp, kl, last = 37u;                  /* (the knobs as last shown or written; the last pitch, C4) */
    static uint32_t shown = 0xFFFFFFFFu;
    uint32_t r = knob[K_RL_RING] % RL_REELS, q = RL_TPB / 4u, at = r << 16 | rl_cur[r], f;
    int k = rl_at_head(r);
    if (rl_reel[r].sound == RS_DRUMS) { shown = 0xFFFFFFFFu; kp = knob[K_RL_PITCH] = 0; kl = knob[K_RL_LEN]; return; }   /* (nothing written on a groove) */
    if (knob[K_RL_PITCH] != kp || knob[K_RL_LEN] != kl) {
        if (at == shown) {                              /* turned: written */
            uint32_t p = knob[K_RL_PITCH], l = ((uint32_t)knob[K_RL_LEN] + 1u) * q;
            if (k >= 0 && !p) rl_del(r, (uint32_t)k);
            else if (k >= 0) { f = rl_first(r) + (uint32_t)k; rl_note[f].note = (uint8_t)(p + 23u); rl_note[f].len = (uint16_t)l; last = (uint8_t)p; }
            else if (p) {
                if (!kp) { p = last; knob[K_RL_PITCH] = (uint8_t)p; }   /* (from NONE: the last pitch, not the lowest) */
                if (!rl_reel[r].len) { rl_reel[r].len = (uint16_t)(RL_LEN[r] * RL_TPB); rl_cur[r] %= (uint16_t)(RL_LEN[r] * 4u); }
                if (rl_add(r, (uint32_t)rl_cur[r] * q, l, p + 23u, 22u)) last = (uint8_t)p; else knob[K_RL_PITCH] = 0;   /* (the tape full: none) */
            }
            k = rl_at_head(r);
        }
        kp = knob[K_RL_PITCH]; kl = knob[K_RL_LEN];
    }
    {   uint32_t nt = k >= 0 ? rl_note[rl_first(r) + (uint32_t)k].note : 0u, pk = k < 0 ? 0u : nt < 24u ? 1u : nt > 96u ? 73u : nt - 23u;
    if (at != shown || pk != kp) {                      /* another place, or the tape changed */
        shown = at;
        kp = knob[K_RL_PITCH] = (uint8_t)pk;
        if (k >= 0) { uint32_t l = (rl_note[rl_first(r) + (uint32_t)k].len + q - 1u) / q; kl = knob[K_RL_LEN] = (uint8_t)(l < 1u ? 0u : l > 64u ? 63u : l - 1u); }
    } }
}
/* REEL 2 .. WEAR: the knobs show the top reel's own and, turned, set them. LOOP LENGTH stretches or squeezes the phrase
 * with the loop (an empty reel: its length, no notes); AGE is how worn it is: turned back, the tape is newer again */
static const uint8_t RL_KNOB[] = {K_RL_SPEED, K_RL_DRIFT, K_RL_LOOP, K_RL_DIR, K_RL_LEVEL, K_RL_PAN, K_RL_ECHO, K_RL_REV, K_RL_QUANT, K_RL_ARP, K_RL_ORDER, K_RL_SOUND, K_RL_TONE, K_RL_ATT, K_RL_REL, K_RL_PASS, K_RL_STAY, K_RL_WEAR, K_RL_AGE, K_RL_FRZ};
#define RL_KNOBS (sizeof RL_KNOB)
static uint32_t rl_knob_get(uint32_t k, const RlReel *r)
{
    switch (k) {
    case K_RL_SPEED: return r->speed == 25u ? 0u : r->speed == 26u ? 24u : r->speed;
    case K_RL_DRIFT: return r->drift;
    case K_RL_WEAR: return r->wear;
    case K_RL_SOUND: return r->sound;
    case K_RL_LOOP: { uint32_t b = (r->len + RL_TPB / 2u) / RL_TPB; return b < 1u ? 0u : b > 170u ? 169u : b - 1u; }
    case K_RL_LEVEL: return r->level;
    case K_RL_PAN: return r->pan;
    case K_RL_ECHO: return r->echo;
    case K_RL_REV: return r->rev;
    case K_RL_TONE: return r->tone;
    case K_RL_ATT: return r->att;
    case K_RL_REL: return r->rel;
    case K_RL_PASS: return (r->lay & 15u) % RL_PASSES;
    case K_RL_STAY: return !(r->lay & RL_LAY_ENDS);
    case K_RL_AGE: { uint32_t a = rl_layers(r) ? rl_age_mean(r, rl_first((uint32_t)(r - rl_reel))) * 20u / RL_SPENT : (uint32_t)r->age * 20u / RL_AGE_MAX; return a > 19u ? 19u : a; }
    case K_RL_DIR: return (r->flags & RLF_REV) != 0;
    case K_RL_QUANT: return rl_qu(r);
    case K_RL_ARP: return (r->arp & 15u) % RL_ARPS;
    case K_RL_ORDER: return (r->arp >> 4) % AO_COUNT;
    default: return (r->flags & RLF_FROZEN) != 0;
    }
}
/* SOUND to DRUMS: a groove wants whole bars, so the loop goes up to the next (an empty reel's: four bars); its notes stay on
 * it, silent. And back: the loop as it was, or empty again if there was nothing on it */
static uint16_t rl_len_was[RL_REELS];
static void rl_drums_on(uint32_t i)
{
    const uint32_t bar = 4u * RL_TPB, len = rl_reel[i].len;
    rl_len_was[i] = (uint16_t)len;
    if (rl_arm == i + 1u) sw_rec_stop();
    rl_reel[i].len = (uint16_t)(!len ? 4u * bar : len > 42u * bar ? 42u * bar : (len + bar - 1u) / bar * bar);
    if (!len) rl_ph[i] = 0.0f;
}
static void rl_drums_off(uint32_t i)
{
    const uint32_t bar = 4u * RL_TPB, was = rl_len_was[i];
    if (!rl_reel[i].n) rl_reel[i].len = 0;
    else if (was && (was + bar - 1u) / bar * bar == rl_reel[i].len) rl_reel[i].len = (uint16_t)was;
    if (rl_reel[i].len && rl_ph[i] >= (float)rl_reel[i].len) rl_ph[i] = 0.0f;
    rl_len_was[i] = 0;
}
static void rl_knob_set(uint32_t k, uint32_t v, uint32_t i)
{
    RlReel *r = &rl_reel[i];
    switch (k) {
    case K_RL_SPEED: r->speed = (uint8_t)v; break;
    case K_RL_DRIFT: r->drift = (uint8_t)v; break;
    case K_RL_WEAR: r->wear = (uint8_t)v; break;
    case K_RL_SOUND:
        if (v == RS_DRUMS && r->sound != RS_DRUMS) rl_drums_on(i);
        else if (v != RS_DRUMS && r->sound == RS_DRUMS) rl_drums_off(i);
        r->sound = (uint8_t)v;
        break;
    case K_RL_LOOP: {                                   /* the phrase stretched with it */
        uint32_t nl = (v + 1u) * RL_TPB, ol = r->len, f = rl_first(i), j;
        if (nl > RL_TICKS) nl = RL_TICKS / RL_TPB * RL_TPB;
        for (j = 0; ol && j < r->n && f + j < RL_NOTES; j++) {
            RlNote *e = &rl_note[f + j];
            uint32_t a = (uint32_t)e->at * nl / ol, l = (uint32_t)e->len * nl / ol;
            e->at = (uint16_t)(a >= nl ? nl - 1u : a); e->len = (uint16_t)(l < 1u ? 1u : l > RL_TICKS ? RL_TICKS : l);
        }
        r->len = (uint16_t)nl;
        if (rl_ph[i] >= (float)nl) rl_ph[i] = 0.0f;
        break;
    }
    case K_RL_LEVEL: r->level = (uint8_t)v; break;
    case K_RL_PAN: r->pan = (uint8_t)v; break;
    case K_RL_ECHO: r->echo = (uint8_t)v; break;
    case K_RL_REV: r->rev = (uint8_t)v; break;
    case K_RL_TONE: r->tone = (uint8_t)v; break;
    case K_RL_ATT: r->att = (uint8_t)v; break;
    case K_RL_REL: r->rel = (uint8_t)v; break;
    case K_RL_PASS: {                                   /* on: a worn reel's notes start as old as it was. Off: they keep their ages, unheard */
        const int was = rl_layers(r) != 0;
        r->lay = (uint8_t)((r->lay & RL_LAY_ENDS) | v % RL_PASSES);
        if (!was && rl_layers(r) && r->age) {
            uint32_t f = rl_first(i), j, a = (uint32_t)r->age * (RL_SPENT / 64u) / (RL_AGE_MAX / 64u);
            for (j = 0; j < r->n && f + j < RL_NOTES; j++) if (rl_note[f + j].age < a) rl_note[f + j].age = (uint16_t)(a < RL_SPENT ? a : RL_SPENT - 1u);
            r->age = 0;
        }
        break;
    }
    case K_RL_STAY: r->lay = (uint8_t)(v ? r->lay & ~RL_LAY_ENDS : r->lay | RL_LAY_ENDS); break;
    case K_RL_AGE:
        if (rl_layers(r)) {                             /* LAYERS: every note that much older or newer; all the way back, all new */
            uint32_t f = rl_first(i), j;
            const int32_t by = ((int32_t)v - (int32_t)rl_knob_get(K_RL_AGE, r)) * (int32_t)(RL_SPENT / 20u);
            for (j = 0; j < r->n && f + j < RL_NOTES; j++) { int32_t a = v ? (int32_t)rl_note[f + j].age + by : 0; rl_note[f + j].age = (uint16_t)(a < 0 ? 0 : a >= (int32_t)RL_SPENT ? (int32_t)RL_SPENT - 1 : a); }
            break;
        }
        r->age = (uint16_t)((v * RL_AGE_MAX + 19u) / 20u); break;
    case K_RL_DIR: r->flags = (uint8_t)(v ? r->flags | RLF_REV : r->flags & ~RLF_REV); break;
    case K_RL_QUANT: r->flags = (uint8_t)((r->flags & ~RLF_QU) | (v & 3u) << 4); break;
    case K_RL_ARP: r->arp = (uint8_t)((r->arp & 0xF0u) | v % RL_ARPS); break;
    case K_RL_ORDER: r->arp = (uint8_t)((r->arp & 15u) | v % AO_COUNT << 4); break;
    default: r->flags = (uint8_t)(v ? r->flags | RLF_FROZEN : r->flags & ~RLF_FROZEN); break;
    }
}
/* MIX A-D, E-F: each shows a reel's LEVEL (or MIX's PULSE, KEYS) and, turned, or moved by a CC, sets it */
static void mx_frame(void)                              /* main loop, before rl_set_frame */
{
    static uint8_t was[8], on;
    uint32_t j;
    for (j = 0; j < 8u; j++) {
        uint8_t *to = j < RL_REELS ? &rl_reel[j].level : &knob[j == 6u ? K_MX_PULSE : K_MX_KEYS], *k = &knob[K_ML_A + j];
        if (on && *k != was[j]) { *to = *k; if (j >= RL_REELS) knob_f[j == 6u ? K_MX_PULSE : K_MX_KEYS] = 0; }
        was[j] = *k = *to;
    }
    on = 1;
}
/* SAVE held and LOOP LENGTH turned: the loop cut, not stretched (Theo 2026-12-26: "shorten a reel to loop just what has been
 * recorded"). The first click left goes to the beat where its last note ends; then a beat a click, either way. What is cut
 * comes back as it is turned up again with SAVE still held (from UNDO's copy), and UNDO takes the whole turn back */
static uint32_t tr_ms;                                  /* tr_reel: the reel being cut + 1 (0: none; SAVE let go ends it) */
static void rl_trim(int32_t st)
{
    uint32_t r = knob[K_RL_RING] % RL_REELS, i, f, end = 0, nl;
    int32_t b;
    RlReel *e = &rl_reel[r];
    if (!e->len || e->sound == RS_DRUMS || rl_arm == r + 1u) return;   /* (a groove keeps its bars; a take under way its loop) */
    b = (int32_t)((e->len + RL_TPB - 1u) / RL_TPB);
    if (tr_reel != r + 1u) {
        un_tape(); tr_reel = r + 1u; tr_ms = 0;
        for (f = rl_first(r), i = 0; i < e->n && f + i < RL_NOTES; i++) { uint32_t x = (uint32_t)rl_note[f + i].at + rl_note[f + i].len; if (x > end) end = x; }
        end = (end + RL_TPB - 1u) / RL_TPB;
        if (st < 0 && end && (int32_t)end < b) { b = (int32_t)end; tr_ms = fm1_ms ? fm1_ms : 1u; } else b += st;
    } else if (st < 0 && tr_ms && fm1_ms - tr_ms < 400u) return;   /* (a quick turn stops there) */
    else b += st;
    b = b < 1 ? 1 : b > 170 ? 170 : b;
    nl = (uint32_t)b * RL_TPB;
    if (nl > RL_TICKS) nl = RL_TICKS / RL_TPB * RL_TPB;
    while (e->n && rl_note[rl_first(r) + e->n - 1u].at >= nl) rl_del(r, e->n - 1u);
    if (nl > e->len) {                                  /* longer: the notes cut in this turn back, then nothing */
        uint32_t was = e->len;
        for (f = 0, i = 0; i < r; i++) f += un_reel[i].n;
        e->len = (uint16_t)nl;
        for (i = 0; i < un_reel[r].n && f + i < RL_NOTES; i++) if (un_note[f + i].at >= was && un_note[f + i].at < nl && rl_add(r, un_note[f + i].at, un_note[f + i].len, un_note[f + i].note, un_note[f + i].vel)) rl_aged(r, un_note[f + i].at, un_note[f + i].note, un_note[f + i].age);
    }
    e->len = (uint16_t)nl;
    if (rl_ph[r] >= (float)nl) rl_ph[r] -= (float)(uint32_t)(rl_ph[r] / (float)nl) * (float)nl;
    if (rl_cur[r] * (RL_TPB / 4u) >= nl) rl_cur[r] = 0;
}
static void rl_set_frame(void)                          /* main loop */
{
    static uint8_t was[RL_KNOBS];
    static uint32_t shown = 0xFFu, faded;               /* (faded: a bit a reel whose last note has gone) */
    uint32_t i = knob[K_RL_RING] % RL_REELS, k;
    for (k = 0; k < RL_REELS; k++) if (rl_reel[k].len && rl_reel[k].age >= RL_AGE_MAX) {   /* worn out: gone, the reel free */
        if (rl_arm == k + 1u) rl_reel[k].age = RL_AGE_MAX - 1u;   /* (not under a take) */
        else rl_erase(k);
    }
    for (k = 0; k < RL_REELS; k++) if (rl_layers(&rl_reel[k])) {   /* LAYERS: the notes that are spent, gone; the last, and the reel is free (not under a take) */
        uint32_t f = rl_first(k), n = rl_reel[k].n, j;
        for (j = n; j--;) if (rl_note[f + j].age >= RL_SPENT) { uint32_t q = irq_save(); rl_del(k, j); irq_restore(q); }   /* (while it plays: the audio never sees it half done) */
        if (n && !rl_reel[k].n) faded |= 1u << k;
        if (rl_reel[k].n || !rl_reel[k].len) faded &= ~(1u << k);
        if ((faded >> k & 1u) && rl_arm != k + 1u) { rl_erase(k); faded &= ~(1u << k); }
    }
    for (k = 0; k < RL_KNOBS; k++) {
        uint32_t kk = RL_KNOB[k];
        if (i == shown && knob[kk] != was[k]) rl_knob_set(kk, knob[kk], i);   /* turned: set */
        was[k] = knob[kk] = (uint8_t)rl_knob_get(kk, &rl_reel[i]);   /* (and shown, as the reel has it now) */
    }
    shown = i;
}
/* AUTO (the design's: "Reel makes loops itself, from the scale, at a slow rate, as Music for Airports was made: a note
 * or two each, on lengths that don't line up"): playing, every AUTO RATE bars (and at once when switched on) a new
 * loop on an empty reel, else the most worn one: its own ODD length, DENSITY long notes from SCALE and KEY over AUTO
 * RANGE octaves from C3, placed on beats, a little WEAR so old loops fade as new ones come. OFF: nothing (opt-in).
 * AUTO 2's WRITE says what goes on it: RANDOM (the above, each note by itself), WALK (a line: each note a few scale steps
 * from the one before; the idea is Tessera's MARKOV), REPLY (the last phrase played, tape.c rl_call_take, a little changed: the
 * idea is its ANSWER's). LEAP: how far WALK steps, how much REPLY changes (0: as played). Both keep a semitone away
 * from the other reels' notes where they can: every pair of loops meets in the end */
static uint32_t au_rnd(void) { static uint32_t x = 0x2545F491u; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x; }
static uint32_t au_in(uint32_t note)                    /* a note of SCALE on KEY */
{
    return (uint32_t)(SCALE_BITS[knob[K_SCALE] % SC_TYPES] >> ((note + 12u - knob[K_KEY] % 12u) % 12u)) & 1u;
}
/* a note that would sound a semitone (or it and octaves) above or below one on another reel, as those reels play them
 * (SPEED's pitch). A major seventh is no clash */
static int au_clash(uint32_t r, uint32_t note)
{
    uint32_t i, k, f = 0;
    for (i = 0; i < RL_REELS; f += rl_reel[i].n, i++)
        for (k = 0; i != r && rl_reel[i].sound != RS_DRUMS && k < rl_reel[i].n && f + k < RL_NOTES; k++) {
            int d = (int)note - (int)rl_note[f + k].note - rl_semis(rl_reel[i].speed);
            if (d < 0) d = -d;
            if (d % 12 == 1) return 1;
        }
    return 0;
}
static uint32_t au_step(uint32_t note, int d, uint32_t lo, uint32_t hi)   /* d scale steps from note, turning back at lo and hi */
{
    int s = d < 0 ? -1 : 1, left = d * s, n = (int)note, t;
    for (t = 0; left > 0 && t < 128; t++) {
        if (n + s < (int)lo || n + s > (int)hi) { if (lo >= hi) break; s = -s; }
        n += s; left -= (int)au_in((uint32_t)n);
    }
    return (uint32_t)n;
}
static uint32_t au_clear(uint32_t r, uint32_t note, uint32_t not, uint32_t lo, uint32_t hi)   /* note, or the nearest in SCALE that clashes with no reel (nor is `not`); none: note */
{
    uint32_t d;
    if (note != not && !au_clash(r, note)) return note;
    for (d = 1; d <= 7u; d++) {
        if (note + d <= hi && note + d != not && au_in(note + d) && !au_clash(r, note + d)) return note + d;
        if (note >= lo + d && note - d != not && au_in(note - d) && !au_clash(r, note - d)) return note - d;
    }
    return note;
}
static void rl_auto_walk(uint32_t r, uint32_t n, uint32_t beats)
{
    uint32_t lo = 48u + knob[K_KEY] % 12u, hi = lo + 12u * (knob[K_AU_RANGE] + 1u), k, note, was = 128u, at = au_rnd() % beats, most = 1u + knob[K_AU_LEAP] * 3u / 10u;
    int d = 0;
    note = lo + au_rnd() % (hi - lo + 1u);
    if (!au_in(note)) note = au_step(note, 1, lo, hi);
    for (k = 0; k < n; k++) {
        uint32_t gap = 2u + au_rnd() % 3u;              /* (a line: a note every 2 to 4 beats, held till the next; the last one longer) */
        if (k) {
            uint32_t a = au_rnd() % most, b = au_rnd() % most, up = au_rnd() & 1u;   /* (the smaller of two: near ones more often) */
            if (d > 2 || d < -2) up = d < 0;            /* (after a jump, back the other way) */
            d = 1 + (int)(a < b ? a : b); if (!up) d = -d;
            note = au_step(note, d, lo, hi);
        }
        note = au_clear(r, note, was, lo, hi); was = note;
        (void)rl_add(r, at % beats * RL_TPB, (k + 1u < n ? gap : gap + 2u) * RL_TPB, note, 12u + au_rnd() % 12u);
        at += gap;
    }
}
static void rl_auto_reply(uint32_t r, const RlNote *c, uint32_t n, uint32_t beats)
{
    uint32_t leap = knob[K_AU_LEAP], span = leap * 7u / 20u, k, off = au_rnd() % beats * RL_TPB, len = beats * RL_TPB, back = leap >= 10u && au_rnd() % 3u == 0, one = au_rnd() % n;
    uint32_t t, best = 99u, was = 128u, src = 128u;
    int sh = 0;
    for (t = 0; leap && t < 6u && best; t++) {          /* all of it moved, up to LEAP's steps: of six places, where it clashes least */
        int s = (int)(au_rnd() % (2u * span + 1u)) - (int)span;
        uint32_t bad = 0;
        for (k = 0; k < n; k++) bad += (uint32_t)au_clash(r, au_step(c[k].note, s, 24u, 108u));
        if (bad < best) { best = bad; sh = s; }
    }
    for (k = 0; k < n; k++) {
        uint32_t note = c[back ? n - 1u - k : k].note, lo = note < 48u ? 24u : 36u, hi = note > 84u ? 108u : 96u;   /* (back: its notes the other way round, on its rhythm) */
        if (c[k].at >= len) continue;                   /* (longer than this reel) */
        if (leap) {
            int d = sh;
            if (k == one || au_rnd() % 100u < leap * 3u) {   /* (one note changed at least) */
                uint32_t what = au_rnd() % 4u;
                if (what == 3u && n > 1u && k != one) continue;   /* (left out) */
                if (what == 2u) note = note >= 60u ? note - 12u : note + 12u;
                else d += what ? 1 : -1;
            }
            {   /* (off a clash, but not onto the note before, unless the phrase says it twice) */
                uint32_t from = note;
                note = au_clear(r, au_step(note, d, lo, hi), from != src ? was : 128u, lo, hi);
                src = from; was = note;
            }
        }
        (void)rl_add(r, (c[k].at + off) % len, c[k].len, note, c[k].vel * 3u / 4u + 2u);   /* (softer than what it answers) */
    }
}
static void rl_auto_make(void)
{
    uint32_t r = rl_free_reel(rl_arm ? rl_arm - 1u : RL_REELS), i, k, n = knob[K_AU_DENS] + 1u, bits = SCALE_BITS[knob[K_SCALE] % SC_TYPES], deg[12], nd = 0, beats, call_n = 0;
    RlNote call[RL_CALL];
    if (r >= RL_REELS) return;                          /* (every reel frozen: nothing to replace) */
    if (rl_reel[r].len && !rl_reel[r].age) {            /* (none worn yet: any that isn't frozen or being recorded) */
        for (k = au_rnd() % RL_REELS, i = 0; i < RL_REELS; i++, k = (k + 1u) % RL_REELS) if (!(rl_reel[k].flags & RLF_FROZEN) && rl_reel[k].sound != RS_DRUMS && rl_arm != k + 1u) { r = k; break; }
    }
    if (knob[K_AU_WRITE] == AW_REPLY) {                 /* (before r is emptied: it may be what is answered) */
        call_n = rl_call_take(call);
        if (!call_n) {                                  /* (nothing played yet: the reel at the top, its first notes) */
            uint32_t top = knob[K_RL_RING] % RL_REELS, f = rl_first(top);
            for (; call_n < RL_CALL && call_n < rl_reel[top].n; call_n++) { call[call_n] = rl_note[f + call_n]; call[call_n].at = (uint16_t)(call[call_n].at - rl_note[f].at); }
        }
    }
    rl_erase(r);
    beats = RL_LEN[r];
    rl_reel[r].len = (uint16_t)(beats * RL_TPB); rl_reel[r].pan = (uint8_t)(4u + au_rnd() % 13u);
    if (!rl_reel[r].wear) rl_reel[r].wear = 6;
    if (call_n) { rl_auto_reply(r, call, call_n, beats); return; }
    if (knob[K_AU_WRITE] != AW_RANDOM) { rl_auto_walk(r, n, beats); return; }   /* (REPLY with nothing to answer: WALK) */
    for (i = 0; i < 12u; i++) if ((bits >> i) & 1u) deg[nd++] = i;
    for (k = 0; k < n && nd; k++) {
        uint32_t note = 48u + knob[K_KEY] % 12u + 12u * (au_rnd() % (knob[K_AU_RANGE] + 1u)) + deg[au_rnd() % nd];
        uint32_t at = (au_rnd() % beats) * RL_TPB, len = (2u + au_rnd() % 5u) * RL_TPB;
        (void)rl_add(r, at, len, note, 12u + au_rnd() % 12u);
    }
}
static void rl_auto_frame(void)                         /* main loop */
{
    static uint32_t on, bars_at;
    if (!knob[K_AU_ON] || !sw_groove) { on = 0; return; }
    if (!on) { on = 1; bars_at = sw_bars; rl_auto_make(); return; }
    if (sw_bars - bars_at >= rl_auto_bars(knob[K_AU_RATE]) && sw_bars != 0xFFFFFFFFu) { bars_at = sw_bars; rl_auto_make(); }
}
static void rl_open_close(void)                         /* REC again on an open reel: its loop as long as it ran */
{
    uint32_t r = (rl_arm - 1u) % RL_REELS, k, L;
    float rate = rl_rate(&rl_reel[r]) * rl_deck(), run = rl_clock > rl_open_t0 ? (rl_clock - rl_open_t0) * rate : 0.0f;   /* (at the tape's speed: it plays back as long as it was) */
    const RlReel keep = rl_reel[r];
    rl_open_on = 0;
    if (rl_open_t0 < 0.0f || !rl_open_n) return;        /* (nothing played: the reel stays empty) */
    L = knob[K_RC_LEN] % 3u == 1u ? ((uint32_t)run + RL_TPB - 1u) / RL_TPB * RL_TPB : (uint32_t)(run + 0.5f);
    if (L < RL_TPB) L = RL_TPB;
    if (L > RL_TICKS) L = RL_TICKS;
    rl_erase(r);
    rl_reel[r].speed = keep.speed; rl_reel[r].drift = keep.drift;
    rl_reel[r].len = (uint16_t)L;
    for (k = 0; k < rl_open_n; k++) {
        float at = rl_open[k].at * rate, len = rl_open[k].open ? run - at : rl_open[k].len * rate;
        if (at < (float)L && (rl_reel[r].flags & RLF_REV)) {   /* REVERSE: at the mirror, so it comes back when it was played */
            float t = rl_rev_s(&rl_reel[r]) * rate / (sw_step_s * 4.0f / (float)RL_TPB);
            at = (float)L - at - (len > (float)L ? (float)L : len) - (t > 0.5f * (float)L ? 0.5f * (float)L : t);
            while (at < 0.0f) at += (float)L;
        }
        if (at < (float)L && !rl_add(r, (uint32_t)at, len < 3.0f ? 3u : (uint32_t)len, rl_tape_note(r, rl_open[k].note), rl_open[k].vel)) rl_say("FULL");
    }
    rl_ph[r] = run >= (float)L ? run - (float)L : run;  /* (going on from the loop's end, its start again) */
    if (rl_ph[r] < 1.0f) rl_ph[r] = -0.001f;            /* (closed on its start: the first note sounds now, not a pass later) */
    rl_fresh(r);
}
/* the four moves (the first black keys, CC 20 .. 23), on the reel at the top:
 *   ADD: what you just played, armed or not, becomes a loop: on this reel if it is empty, else on a free one (else the
 *        most worn), which comes to the top. SAVE: what was heard is forgotten, for a new take
 *   FREEZE: it stops ageing, or ages again. SAVE: all of them
 *   TWIN: a copy on a free reel, a little fast (TWIN DRIFT), so the two slide apart. SAVE: the copy runs the other way
 *   ERASE: its tape off. SAVE: INIT, and again at once: all the tape off (a new piece)
 * UNDO takes back what changed the tape. A FROZEN reel is never taken for a new loop */
static void rl_move(uint32_t which, uint32_t save)
{
    uint32_t r = knob[K_RL_RING] % RL_REELS, d, i;
    char w[8];
    if (which == MV_ADD && save) {                      /* SAVE + ADD: forget what was heard, for a clean take (Theo 2026-12-25) */
        rl_say(rl_forget() ? "FORGOT" : "NOTHING");
    } else if (which == MV_ADD) {
        if (rl_reel[r].sound == RS_DRUMS) { rl_say("DRUMS"); return; }
        d = rl_reel[r].len ? rl_free_reel(r) : r;
        if (d >= RL_REELS) { rl_say("NO REEL"); return; }
        if (!rl_heard_any(d)) { rl_say("NOTHING"); return; }
        if (rl_arm) sw_rec_stop();
        un_tape();
        if (d != r) {                                   /* (it sounds as you played it: the top reel's voice; its place and WEAR its own) */
            RlReel *e = &rl_reel[d]; const RlReel *a = &rl_reel[r];
            e->sound = a->sound; e->tone = a->tone; e->att = a->att; e->rel = a->rel; e->level = a->level; e->echo = a->echo; e->rev = a->rev;
            e->flags = (uint8_t)((e->flags & ~RLF_QU) | (a->flags & RLF_QU)); e->arp = a->arp;   /* (and REEL ARP; QUANTISE: set before you play, it goes with the loop) */
        }
        (void)rl_add_heard(d);
        for (i = 0; i < rl_reel[d].n; i++) { RlNote *e = &rl_note[rl_first(d) + i]; e->note = (uint8_t)rl_tape_note(d, e->note); }
        knob[K_RL_RING] = (uint8_t)d;
        str_cpy(w, "ADD A", 8); w[4] = (char)('A' + d); rl_say(w);
    } else if (which == MV_FREEZE && !save) {
        rl_reel[r].flags ^= RLF_FROZEN;
        rl_say(rl_reel[r].flags & RLF_FROZEN ? "FROZEN" : "THAWED");
    } else if (which == MV_FREEZE) {                    /* all: frozen unless they all are */
        uint32_t all = 1;
        for (i = 0; i < RL_REELS; i++) if (rl_reel[i].len && !(rl_reel[i].flags & RLF_FROZEN)) all = 0;
        for (i = 0; i < RL_REELS; i++) rl_reel[i].flags = (uint8_t)(all || !rl_reel[i].len ? rl_reel[i].flags & ~RLF_FROZEN : rl_reel[i].flags | RLF_FROZEN);
        rl_say(all ? "THAW ALL" : "FRZ ALL");
    } else if (which == MV_TWIN) {
        d = rl_free_reel(r);
        if (!rl_reel[r].len || d >= RL_REELS) { rl_say(rl_reel[r].len ? "NO REEL" : "NO TWIN"); return; }
        if (rl_arm == d + 1u) sw_rec_stop();
        un_tape();
        rl_twin(r, d, knob[K_RC_TWIN]);
        if (save) rl_reel[d].flags ^= RLF_REV;          /* SAVE + TWIN: the twin runs the other way, a mirror of it (Theo 2026-12-25) */
        str_cpy(w, save ? "RTWIN A" : "TWIN A", 8); w[save ? 6 : 5] = (char)('A' + d); rl_say(rl_reel[d].n < rl_reel[r].n ? "FULL" : w);
    } else if (save) {                                  /* INIT; pressed again while its word shows: an empty tape too */
        if (un_kind == UN_INIT && !un_redo && sw_init_ms && fm1_ms - sw_init_ms < 1500u) {
            if (rl_arm || lp_arm) sw_rec_stop();
            un_tape(); un_kind = UN_LOAD;               /* (un_buf: the sound and the pulse as before the INIT) */
            rl_clear(); reels_off(E.reels, 0xBFu);
            for (i = 0; i < LP_MAX; i++) lp_root[i] = 0;
            st_shown = 999u;
            rl_say("NEW TAPE");
        } else { un_init(); sw_dials_off(); }
    }
    else {
        if (!rl_reel[r].len) { rl_say("EMPTY"); return; }
        if (rl_arm == r + 1u) sw_rec_stop();
        un_tape();
        rl_erase(r);
        reels_off(E.reels, 1u << r);                    /* (what it holds fades) */
        rl_say("ERASED");
    }
}
#include "phrase.c"
/* CLICK (SEQ again; Theo 2026-12-26): a beat, the bar's first higher, OFF, while REC is armed (onto a reel or the pulse), or
 * always, while PLAY runs. It goes straight to the output, past the echoes, the reverb and the tape, and onto no reel */
static float ck_env, ck_s = 0.0f, ck_c = 1.0f, ck_rs, ck_rc;   /* how loud now; its sine; a sample's turn */
static void ck_beat(int bar)
{
#if RL_SR == 44100
    static const float RS[2] = {0.1250436f, 0.1869486f}, RC[2] = {0.9921513f, 0.9823698f};   /* (880 Hz, 1320 Hz at 44.1 kHz) */
#endif
    if (!sw_kv[K_CLICK] || (sw_kv[K_CLICK] == 1u && !rl_arm && !lp_arm)) return;
#if RL_SR == 44100
    ck_rs = RS[bar != 0]; ck_rc = RC[bar != 0]; ck_s = 0.0f; ck_c = 1.0f;
#else                                                   /* (another rate: the same two pitches) */
    ck_rs = fm_sinf(TWO_PI * (bar ? 1320.0f : 880.0f) / SR); ck_rc = fm_cosf(TWO_PI * (bar ? 1320.0f : 880.0f) / SR); ck_s = 0.0f; ck_c = 1.0f;
#endif
    ck_env = 0.4f * (float)(sw_kv[K_CK_LEVEL] * sw_kv[K_CK_LEVEL]) * (1.0f / 400.0f);
}
static void ck_render(void)                             /* added to the mix as it goes out */
{
    uint32_t i;
    if (ck_env < 1e-4f) return;
    for (i = 0; i < BLOCK; i++) {
        float s = ck_s * ck_rc + ck_c * ck_rs, o;
        ck_c = ck_c * ck_rc - ck_s * ck_rs; ck_s = s;
        o = s * ck_env; ck_env *= 0.9975f;              /* (a hundredth in 40 ms) */
        sw_L[i] += o; sw_R[i] += o;
    }
}
static void sw_step_on(void)                            /* the next 16th: the pulse's place */
{
    uint32_t at, src;
    sw_step = (sw_step + 1u) & 15u;
    if (!sw_step) sw_bars++;
    if (!sw_groove) return;
    cw_clock(sw_step);
    if (!(sw_step & 3u)) ck_beat(!sw_step);
    at = sw_step_now();
    if (at == lp_skip) { lp_skip = 0xFFu; return; }     /* (just recorded, played live) */
    src = lp_src(at);
    if (src < LP_MAX) pulse_play(src);
}
static void mf_off(uint32_t note)                       /* a MIDI note let go (the pedal down: when it comes up) */
{
    if (mf.sus) { mf.late[note >> 5] |= 1u << (note & 31u); return; }
    key_off(KB_MIDI + note);
}
static void mf_pedal(uint32_t on)
{
    uint32_t k;
    mf.sus = on;
    if (!on) for (k = 0; k < 128u; k++) if (mf.late[k >> 5] >> (k & 31u) & 1u) { mf.late[k >> 5] &= ~(1u << (k & 31u)); key_off(KB_MIDI + k); }
}
static void mf_notes_off(void)
{
    mf.sus = 0; mf.late[0] = mf.late[1] = mf.late[2] = mf.late[3] = 0;
    key_off(0);
}
static void mf_pulse(uint32_t t, uint32_t src)
{
    uint32_t d = t - mf.last;
    if (sw_sync == src && d < MF_LOST) {
        float iv = (float)d;
        mf.iv = mf.iv > 0.0f ? mf.iv + (iv - mf.iv) * 0.08f : iv;   /* about a beat's pulses */
        float f = 6.0f * mf.iv * (256.0f / (float)MF_TICKS_FRAME);
        f = fm_clampf(f, SR * 60.0f * 256.0f / (300.0f * 4.0f), SR * 60.0f * 256.0f / (30.0f * 4.0f));
        sw_f16 = (uint32_t)f;
    } else if (sw_sync != src) {
        if (sw_sync && t - mf.last < MF_LOST) return;  /* another source is followed: this one waits */
        sw_sync = src; mf.iv = 0.0f;
    }
    mf.last = t;
    rl_pulses++;                                        /* (the reels: a tick a pulse) */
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
    if (c >= MC_MOVE && c < MC_MOVE + 4u) { if (v >= 64u) sw_cc_move = (uint8_t)(c - MC_MOVE + 1u); }
    else if (c == 64u) mf_pedal(v >= 64u);
    else if (c == 123u) mf_notes_off();
}
static void sw_midi(void)                               /* the events due by this block */
{
    uint32_t left = 64u;
    if (midi_in_overflow) {                             /* a lost note-off must never leave a note ringing */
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
        mi_r++; mon_midi(&mon_min, st, d1, d2);
        if (st == 0xF8u) mf_pulse(t, src);
        else if (st == 0xFAu || st == 0xFBu) {          /* Start, Continue */
            if (sw_sync && sw_sync != src && t - mf.last < MF_LOST) continue;
            sw_sync = src;
            if (st == 0xFAu) { sw_step = 15u; mf.pc = 5u; sw_q8 = sw_f16 - 1u; rl_seek = 0; }   /* the next pulse: the top (the reels' starts) */
            sw_groove = 1;
        } else if (st == 0xFCu) {                       /* Stop */
            if (sw_sync && sw_sync != src) continue;
            sw_groove = 0;
        } else if (st == 0xF2u) {                       /* Song Position: in 16ths */
            sw_step = ((d1 | d2 << 7) + 15u) & 15u; mf.pc = 5u; sw_q8 = sw_f16 - 1u;
            rl_seek = (int32_t)((d1 | d2 << 7) * (RL_TPB / 4u));   /* (each reel where it would be by then) */
        } else if ((st & 0xF0u) == 0x90u && d2) {
            mf.late[d1 >> 5] &= ~(1u << (d1 & 31u));
            key_on(KB_MIDI + d1, (int)d1 + sw_transpose(), d2, sw_keys_pulse());
        } else if ((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u) {
            mf_off(d1);
        } else if ((st & 0xF0u) == 0xB0u)
            mf_cc(d1, d2);
        RING_PUBLISH();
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
        uint32_t e = ev_q[ev_r % EV_N];
        ev_r++;
        switch (e >> 24) {
        case EV_KEY: case EV_KEY_PULSE: key_on(e >> 16 & 0xFFu, (int)(e >> 8 & 0xFFu), e & 0xFFu, e >> 24 == EV_KEY_PULSE); break;
        case EV_OFF: key_off(e >> 16 & 0xFFu); break;
        default: pulse_play((e >> 8 & 0xFFu) % LP_MAX); break;
        }
    }
    sw_midi();
    float vol = (float)sw_master * (32767.0f / 1024.0f);
    for (j = 0; j + BLOCK <= n; j += BLOCK) {
        /* the bar turns always. Following a clock, its pulses turn the 16ths (mf_pulse): the frames only move it between them */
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
        rl_block(f);                                    /* the reels */
        cw_block();                                     /* (crow's lines) */
        usb_in_take(j);
        bl_render();
        sw_render();
        sw_vis_turn(f);
        E.tape.p.rev_hz = rv_v;                         /* WARP: once a turn (a bar) */
        ck_render();
        REC.pos = (uint16_t)sw_vpos16();                /* where the bar is, for the loop wheel */
        for (i = 0; i < BLOCK; i++) {                   /* Q15 (the platform's -6 dBFS ceiling), the master knob */
            out[2u * (j + i)] = (int32_t)(fm_clampf(sw_L[i], -1.0f, 1.0f) * vol);
            out[2u * (j + i) + 1u] = (int32_t)(fm_clampf(sw_R[i], -1.0f, 1.0f) * vol);
        }
    }
}
#if MELODEE_USB_AUDIO
static const int32_t *app_audio_stems(void) { return 0; }   /* (the computer records Reel's stereo mix) */
static uint32_t app_audio_usb_q12(void) { return (uint32_t)(sw_kf[K_IN_DRY] * (4096.0f / 20.0f)); }   /* USB IN: DRY */
#endif
static void app_audio_post(int32_t *out, uint32_t n) { (void)out; (void)n; }
/* too much for the FM-1 (two halves in a row over 92 %, or one over 97 %): the cap on the voices comes down to one under
 * what sounds (the quietest goes, quickly), at most one every 40 ms so that each one's effect shows first. It goes up
 * again by one after a second under 88 %. If one comes back only to be shed again within 3 s, the next waits twice as
 * long (up to 8 s); 8 s with nothing shed, a second again */
#define RL_CAP 28
#define RL_CAP_LOW 6
static uint32_t sw_shed_n;                              /* notes let go so (the tests, ABOUT) */
static void sw_overload(uint32_t q8)
{
    static uint32_t over, wait, calm, need = 1u, since_back = 0xFFFFFFFFu, since_shed = 0xFFFFFFFFu;
    const uint32_t S = RL_SR / HALF_FRAMES;            /* (halves a second) */
    if (since_back != 0xFFFFFFFFu) since_back++;
    if (since_shed != 0xFFFFFFFFu) since_shed++;
    over = q8 >= 236u ? over + 1u : 0u;
    if (wait) wait--;
    else if (over >= 2u || q8 >= 248u) {
        int n = E.reels->sounding;
        if (n > E.reels->cap) n = E.reels->cap;         /* (the taken ones still fading don't count) */
        if (n > RL_CAP_LOW) {
            E.reels->cap = n - 1; sw_shed_n++;
            if (since_back < 3u * S && need < 8u) need *= 2u;   /* (back, and shed again soon: wait longer next time) */
            since_shed = 0; since_back = 0xFFFFFFFFu; calm = 0;
        }
        wait = RL_SR * 40u / 1000u / HALF_FRAMES + 1u;
    }
    if (since_shed != 0xFFFFFFFFu && since_shed >= 8u * S) need = 1u;   /* (a quiet stretch: a second again) */
    calm = q8 < 225u ? calm + 1u : 0u;                  /* (88 %: under the shedding line, 92 %, with a margin) */
    if (calm >= need * S) { calm = 0; if (E.reels->cap < RL_CAP) { E.reels->cap++; since_back = 0; } }
}
static uint32_t app_audio_done(uint32_t all)
{
    uint32_t q8 = all / FM1_TICKS_PER_US * 256u / (HALF_FRAMES * 1000000u / RL_SR);
    sw_cpu_q8 = q8 > sw_cpu_q8 ? q8 : sw_cpu_q8 - ((sw_cpu_q8 - q8) >> 6);   /* the peak, falling slowly */
    sw_overload(q8);
    return q8;
}
