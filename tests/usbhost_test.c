/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: USB HOST (app_host.py; make test). SAVE + SEQ asks the port to be a host, again a device; the page stays,
 * SAVE isn't a tap. What the port finds shows in the corner (app_usb_host), and USB HOST at the foot while it's on.
 * Never saved: every start is a device (uh.want 0). The host stack itself is Tessera's (its usb_host tests). */
#include <stdio.h>
#include <sys/mman.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) p[i] = 0xFF; return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails, checks;
static void ok(int c, const char *what) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }
static void frames(int n) { while (n--) { fm1_ms += 17; app_frame(fm1_ms); } }
static void press(uint32_t b) { fm1_in.buttons |= 1u << b; fm1_in.pressed |= 1u << b; frames(2); }
static void let(uint32_t b) { fm1_in.buttons &= ~(1u << b); fm1_in.released |= 1u << b; frames(2); }

static void kturn(uint32_t i, int d) { fm1_in.enc_steps[i + 2u] += d; frames(3); }
#define KNOB1(d) kturn(0, d)
#define KNOB2(d) kturn(1, d)

int main(void)
{
    static const uint32_t IO[][2] = {{0x10000u, 0x60000u}, {0x1C00000u, 0x80000u}, {0x1EE0000u, 0x10000u}};
    for (int i = 0; i < 3; i++) mmap((void *)(uintptr_t)IO[i][0], IO[i][1], 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    fm1_ms = 1000; app_boot_settings(); app_boot_state(); flash_ok = 0; app_frame(fm1_ms);
    frames(200);
    ok(!uh.want, "power-on: a device (never saved)");
    sw_page = PG_DECK; frames(2);
    press(SW_BTN_SAVE); press(SW_BTN_SEQ); let(SW_BTN_SEQ); let(SW_BTN_SAVE);
    ok(uh.want && sw_page == PG_DECK, "SAVE + SEQ: USB HOST asked for, the page stays (not SEQ's, not PRESETS)");
    uh.msg = UH_MSG_ON; app_usb_host(); frames(3);
    ok(!strcmp(REC.corner[3], "HOST ON"), "the corner: HOST ON");
    ok(!strcmp(REC.corner_br2, "HOST: NONE"), "the foot: no device yet");
    uh.run = 1; uh.msg = UH_MSG_MIDI; app_usb_host(); frames(3);
    ok(!strcmp(REC.corner[3], "MIDI OK") && !strcmp(REC.corner_br2, "USB HOST"), "a MIDI device: MIDI OK, USB HOST at the foot");
    frames(150);
    ok(strcmp(REC.corner[3], "MIDI OK") != 0, "the message gone after 2 s");
    uh.run = 0;
    press(SW_BTN_SAVE); press(SW_BTN_SEQ); let(SW_BTN_SEQ); let(SW_BTN_SAVE);
    ok(!uh.want && sw_page == PG_DECK, "SAVE + SEQ again: back to a device");
    uh.msg = UH_MSG_OFF; app_usb_host(); frames(3);
    if (strcmp(REC.corner[3], "NO HOST") || REC.corner_br2[0]) printf("  corner %s, foot %s\n", REC.corner[3], REC.corner_br2);
    ok(!strcmp(REC.corner[3], "NO HOST") && !REC.corner_br2[0], "NO HOST, the foot clear");
    press(SW_BTN_SEQ); let(SW_BTN_SEQ); ok(sw_page == PG_RCREC && !uh.want, "SEQ alone: its page, as ever");
    /* ABOUT while the host is on: KNOB 1 right of the words, the scan (Theo, 29 Dec: the port's state on every firmware) */
    uh.run = 0; uh.on = 1; sw_page = PG_ABOUT; ab_view = 0; frames(3);
    ok(!strcmp(REC.h_foot, "< MARK  HOST >"), "ABOUT, the host on: the foot leads to it");
    KNOB1(1); ok(!strcmp(REC.h_title, "USB HOST") && !strcmp(REC.h_line[0], "NOTHING FOUND"), "KNOB 1: the scan, nothing plugged in");
    memcpy(uh_d[0].name, "EP-40 RIDDIM", 13); uh_d[0].addr = 1;
    uh_dg.root = UH_R_HUB; uh_dg.root_cls = 9; uh_dg.ports[0] = uh_dg.nbr[0] = 4;
    for (int i = 0; i < 4; i++) { uh_dg.res[0][i] = i ? UH_R_EMPTY : UH_R_MIDI; uh_dg.st[0][i] = 0x103; }
    frames(3);
    for (int i = 0; i < HELP_LINES; i++) printf("  |%s\n", REC.h_line[i]);
    ok(!strncmp(REC.h_line[0], "1 EP-40 RIDDIM", 14), "a device: its name first");
    if (strncmp(REC.h_line[0], "1 EP-40 RIDDIM", 14)) printf("  %s\n", REC.h_line[0]);
    { char was[24]; memcpy(was, REC.h_line[1], sizeof REC.h_line[1]); KNOB2(1); ok(!strcmp(REC.h_line[0], was), "KNOB 2 scrolls"); KNOB2(-1); }
    KNOB1(1); ok(!strcmp(REC.h_title, "MONITOR"), "KNOB 1 on: MONITOR"); KNOB1(1); ok(ab_view == 1 && !strcmp(REC.h_title, "MANUAL"), "KNOB 1 on: the manual's code");
    KNOB1(-1); KNOB1(-1); ok(!strcmp(REC.h_title, "USB HOST"), "and back through both");
    KNOB1(-1); ok(!ab_view && !ab_usb && strcmp(REC.h_title, "USB HOST"), "to the words");
    KNOB1(1); uh.on = 0; uh_d[0].addr = 0; frames(3);
    ok(!strcmp(REC.h_foot, "< MARK  MONITOR >"), "the host off: the words, the scan gone");
    KNOB1(1); ok(!strcmp(REC.h_title, "MONITOR") && !strcmp(REC.h_line[1], "-") && !strcmp(REC.h_line[6], "-"), "and KNOB 1 goes straight to MONITOR: nothing yet");
    mon_midi(&mon_min, 0x90, 61, 127); mon_midi(&mon_min, 0xF8, 0, 0); mon_midi(&mon_mout, 0xBF, 105, 127); mon_line(mon_out, "output[1].volts=0.5 output[2]()", 31); crow_in((const uint8_t *)"^^change(1,1)\n\r", 15); frames(3);
    ok(!strcmp(REC.h_line[1], "C#4 ON 127 CH1") && !strcmp(REC.h_line[3], "CC 105 127 CH16") && !strcmp(REC.h_line[5], "output[1].volts=0.5") && !strcmp(REC.h_line[6], "change(1,1)"), "  what came and went last, not the clock");
    { char b[24]; uint32_t bad = 0; for (uint32_t s = 0x80; s < 256; s++) for (uint32_t a = 0; a < 128; a++) for (uint32_t v = 0; v < 128; v += 127) bad += strlen(mon_says(b, s | a << 8 | v << 16)) > 16; ok(!bad, "  every message in sixteen letters"); }
    KNOB1(1); ok(ab_view == 1 && !ab_mon, "then the code");
    printf("usbhost_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
