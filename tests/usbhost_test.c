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
    printf("usbhost_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
