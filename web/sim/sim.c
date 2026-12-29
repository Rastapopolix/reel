/* SPDX-License-Identifier: GPL-3.0-only
 * Reel in the browser: the whole firmware (app/app.c with the platform's files), as tests/app_host.py puts it
 * together for the PC, built to WebAssembly by web/sim/build.sh. This file comes last in that unit, so it sees every
 * static, and exports Felucca's browser interface (web_render, web_buttons, web_keys, web_enc, web_master, web_midi,
 * the LEDs, the screen: the names of Tessera's web/sim/sim.c), so the page and worklet drive it as they drive Tessera.
 * Audio time drives the clock: a UI frame each 16 ms of rendered sound. One core (the second never starts: its half
 * of the voices falls back to this one, as on an FM-1 whose CPU1 stalls). The flash is 1 MiB of memory; the page
 * keeps the presets' two sectors (0xF8000, 0xF9000) in the browser. No USB, no CPU budget. */
#define EXPORT __attribute__((used, visibility("default")))

/* the flash chip, behind the driver's own range checks (app_host.py: sim_erase / sim_prog / sim_read) */
static uint8_t nor[0x100000];
static uint32_t nor_writes;
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t off) { if (off + 4096u > sizeof nor) return 1; memset(nor + off, 0xFF, 4096); nor_writes++; return 0; }
int sim_prog(uint32_t off, const uint8_t *p, uint32_t n)
{
    if (off + n > sizeof nor) return 1;
    while (n--) nor[off++] &= *p++;
    nor_writes++;
    return 0;
}
int sim_read(uint32_t off, uint8_t *p, uint32_t n) { if (off + n > sizeof nor) return 1; memcpy(p, nor + off, n); return 0; }

/* the screen: 240 x 240 RGB565 in the panel's byte order, as the strips are sent */
static uint16_t screen[240 * 240];
static uint32_t screen_draws;
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
    uint32_t r, c;
    for (r = 0; r < h && y + r < 240u; r++)
        for (c = 0; c < w && x + c < 240u; c++) screen[(y + r) * 240u + x + c] = p[r * w + c];
    screen_draws++;
}

EXPORT uint8_t *web_nor(void) { return nor; }
EXPORT uint32_t web_nor_size(void) { return sizeof nor; }
EXPORT void web_nor_erase(void) { memset(nor, 0xFF, sizeof nor); }
EXPORT uint32_t web_flash_writes_count(void) { return nor_writes; }
EXPORT uint16_t *web_screen(void) { return screen; }
EXPORT uint32_t web_screen_draws(void) { return screen_draws; }
EXPORT uint32_t web_now_ms(void) { return fm1_ms; }
EXPORT uint32_t web_playing(void) { return sw_groove; }
EXPORT uint32_t web_sample_rate(void) { return 44100u; }

/* the sound: whole blocks into a little store, handed out as the page asks (128 frames a render quantum) */
static float out_l[1024], out_r[1024], fifo_l[BLOCK], fifo_r[BLOCK];
static uint32_t fifo_n, frames_ms_q;                     /* frames_ms_q: rendered frames not yet a whole ms */
static uint32_t audio_ms;
EXPORT float *web_out_l(void) { return out_l; }
EXPORT float *web_out_r(void) { return out_r; }
static void block(void)
{
    static int32_t o[2 * BLOCK];
    uint32_t i;
    while ((int32_t)(audio_ms - fm1_ms) >= 0) {         /* the UI's frames, due by now (each moves fm1_ms 16 ms) */
        uint32_t was = fm1_ms;
        app_frame(fm1_ms);
        if (fm1_ms == was) fm1_ms += 16u;
    }
    app_audio_block(o, BLOCK, 0);
    for (i = 0; i < BLOCK; i++) { fifo_l[i] = (float)o[2u * i] * (1.0f / 32768.0f); fifo_r[i] = (float)o[2u * i + 1u] * (1.0f / 32768.0f); }
    fifo_n = BLOCK;
    frames_ms_q += BLOCK * 1000u;
    audio_ms += frames_ms_q / 44100u;
    frames_ms_q %= 44100u;
}
EXPORT void web_render(uint32_t n)
{
    uint32_t i;
    if (n > 1024u) n = 1024u;
    for (i = 0; i < n; i++) {
        if (!fifo_n) block();
        out_l[i] = fifo_l[BLOCK - fifo_n];
        out_r[i] = fifo_r[BLOCK - fifo_n];
        fifo_n--;
    }
}

EXPORT void web_boot(void)
{
    fm1_ms = 1000u;
    audio_ms = 1000u;
    app_boot_settings();
    app_boot_storage();
    app_boot_state();
}

/* input, by the printed labels (Tessera's panel.c: FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+) and
 * the matrix ids Reel reads (panel.c's PANEL_DEFAULT); keys bit k = key k (F3 .. G5); encoders by role
 * (SELECT ALGORITHM PRESETS KNOB 1..4) to their matrix encoders */
static const uint8_t BTN_ID[14] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1};
static const uint8_t ENC_ID[7] = {0, 1, 6, 2, 3, 4, 5};
EXPORT void web_buttons(uint32_t labels)
{
    uint32_t b, m = 0, was = fm1_in.buttons;
    for (b = 0; b < 14u; b++) if ((labels >> b) & 1u) m |= 1u << BTN_ID[b];
    fm1_in.buttons = m;
    fm1_in.pressed |= m & ~was;
    fm1_in.released |= was & ~m;
}
EXPORT void web_keys(uint32_t mask)
{
    uint32_t was = fm1_in.notes;
    fm1_in.notes = mask;
    fm1_in.notes_pressed |= mask & ~was;
}
EXPORT void web_enc(uint32_t role, int32_t n)
{
    if (role < 7u) fm1_in.enc_steps[ENC_ID[role]] = (int16_t)(fm1_in.enc_steps[ENC_ID[role]] + n);
}
EXPORT void web_master(uint32_t v) { app_master(v > 1023u ? 1024u : v); }
/* a channel message from Web MIDI, as a USB-MIDI packet arrives: 0 = the queue was full */
EXPORT uint32_t web_midi(uint32_t status, uint32_t d1, uint32_t d2)
{
    uint32_t cin = status >= 0xF0u ? 0xFu : status >> 4;
    return (uint32_t)midi_enqueue(cin | (status & 0xFFu) << 8 | (d1 & 0x7Fu) << 16 | (d2 & 0x7Fu) << 24, 1u);
}

/* the presets' file (presets.c pr_sysex: F0 7D 'R' 'L' ..), as the install page sends it to an FM-1 over USB: a whole
 * message in (0: the last one isn't handled yet, send it again), and the firmware's SysEx out since the last call, as
 * bytes. The page's SAVE and LOAD PRESETS speak it, so a file from here restores on an FM-1, and an FM-1's here */
static uint8_t sx_in[80], sx_out[256];
EXPORT uint8_t *web_sx_in(void) { return sx_in; }
EXPORT uint8_t *web_sx_out(void) { return sx_out; }
EXPORT uint32_t web_sysex(uint32_t n)
{
    uint32_t i;
    if (sw_sx_n || n > sizeof sx_in) return 0;
    for (i = 0; i < n; i++) app_sysex_byte(sx_in[i]);
    return 1;
}
EXPORT uint32_t web_sysex_out(void)
{
    uint32_t n = 0;
    while (so_r != so_w && n + 3u <= sizeof sx_out) {   /* (USB-MIDI's packets: CIN 4 three bytes on; 5, 6, 7 the end) */
        uint32_t p = sx_out_q[so_r % (sizeof sx_out_q / sizeof sx_out_q[0])], cin = p & 15u, k = cin == 5u ? 1u : cin == 6u ? 2u : 3u, j;
        for (j = 0; j < k; j++) sx_out[n++] = (uint8_t)(p >> (8u + 8u * j));
        so_r++;
    }
    return n;
}

/* the LEDs: bit b = the button labelled b, keys bit k (Tessera's tess_core.c, from the same matrix) */
static uint32_t led_on(const uint8_t *l, uint32_t id)
{
    uint32_t c, r;
    for (c = 0; c < sizeof fm1_led; c++)
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][c] == (int8_t)id) return (l[c] >> r) & 1u;
    return 0;
}
static uint32_t led_btns(const uint8_t *l)
{
    uint32_t b, m = 0;
    for (b = 0; b < 14u; b++) m |= led_on(l, BTN_ID[b]) << b;
    return m;
}
static uint32_t led_keys(const uint8_t *l)
{
    uint32_t k, m = 0;
    for (k = 0; k < 27u; k++) m |= led_on(l, 14u + k) << k;
    return m;
}
EXPORT uint32_t web_lit_buttons(void) { return led_btns(fm1_led); }
EXPORT uint32_t web_lit_keys(void) { return led_keys(fm1_led); }
EXPORT uint32_t web_dim_buttons(void) { return fm1_led_dim_mask[0] == 255u ? 0u : led_btns(fm1_led_dim[0]) & ~led_btns(fm1_led); }   /* (LIGHTS; its levels all drawn alike) */
EXPORT uint32_t web_dim_keys(void) { return fm1_led_dim_mask[0] == 255u ? 0u : led_keys(fm1_led_dim[0]) & ~led_keys(fm1_led); }
EXPORT uint32_t web_dim_level(void) { return 0; }
/* the page's four knobs in words, beside the screen's four-letter labels (the page's KNOBS IN WORDS): the page's name, then
 * a line a knob, its full name, its value and what it does (help.c's text), tabs between; a page without knobs: its name
 * alone. While a macro key is down: its name and its four moves */
static char words[1200];
static uint32_t wn;
static void wput(const char *s) { while (*s && wn + 1u < sizeof words) words[wn++] = *s++; words[wn] = 0; }
static void wline(const char *name, const char *val, const char *what) { wput("\n"); wput(name); wput("\t"); wput(val); wput("\t"); wput(what); }
static void wknob(uint32_t k, const char *what)
{
    char v[24];
    if (k < K_COUNT && sw_spare(k)) { wline("", "", ""); return; }
    sw_val_text(k, v);
    wline(sw_knob_name(k), v, what ? what : HELP[k]);
}
EXPORT const char *web_words(void)
{
    uint32_t j;
    wn = 0; words[0] = 0;
    if (mc_held) {
        uint32_t m = (mc_held >> mc_last) & 1u ? mc_last : (uint32_t)__builtin_ctz(mc_held);
        wput(MACRO_NAME[m]);
        for (j = 0; j < 4u; j++) wknob(mc_dest[m][j], "While you hold the key: the macro's move. Let go and it glides back.");
    } else if (sw_page == PG_PERFORM) {
        wput("PERFORM");
        sw_perform_dials();
        for (j = 0; j < 4u; j++) wline(HELP_P_NAME[j], j == 2u ? sw_knob_name(mc_dest[mc_edit_key][mc_edit_slot]) : REC.k_val[j], HELP_P[j]);
    } else {
        wput(sw_page < K_COUNT / 4u ? PAGE_NAME[sw_page] : "ABOUT");
        if (sw_page < K_COUNT / 4u) for (j = 0; j < 4u; j++) wknob(sw_page * 4u + j, 0);
    }
    return words;
}
EXPORT uint32_t web_words_len(void) { return wn; }
EXPORT uint32_t web_breath_buttons(void) { return 0; }
EXPORT uint32_t web_breath_keys(void) { return 0; }
