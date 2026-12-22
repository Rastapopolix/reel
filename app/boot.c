/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the power-on, a reel-to-reel deck (the design's B1, "MechBoot" on the canvas): two reels with their flanges and
 * windows, the tape down past two guides to the head block (ERASE, REC, PLAY), two VU meters, the name. For about two
 * seconds the reels turn and the tape winds from one to the other, the lamps come on, the meters swing up; then the
 * main screen's deck stands there. It plays in the main loop, with the sound and the keys already live; touching
 * anything ends it. Drawn on black in either look (the deck's own colours), as the main deck is.
 * (Soft Wax's was a brush stroke and its dithered mark; the dithered mark is Soft Wax's alone.) */
#define BOOT_DRAW 400u                                  /* the deck stands there (ms) */
#define BOOT_LAMPS 700u                                 /* ERASE, then PLAY lit */
#define BOOT_FLOOD 2000u                                /* (DAY: the end; the build's number shown till here) */
#define BOOT_END 2260u

static void boot_reel(uint16_t *px, int y0, int h, float cx, float cy, float tape, float turn, uint16_t brown, uint16_t grey)
{
    int k;
    dk_disc(px, y0, h, cx, cy, 44.0f, 42.5f, grey);    /* the flange */
    dk_disc(px, y0, h, cx, cy, tape, 0.0f, brown);     /* the tape wound on */
    for (k = 0; k < 3; k++) {                          /* the flange's three windows, turning */
        float a = turn + (float)k * (6.2831853f / 3.0f);
        dk_disc(px, y0, h, cx + 27.0f * fm_cosf(a), cy + 27.0f * fm_sinf(a), 9.0f, 0.0f, 0u);
    }
    dk_disc(px, y0, h, cx, cy, 8.0f, 0.0f, grey);
    dk_disc(px, y0, h, cx, cy, 3.0f, 0.0f, 0u);
}
static void boot_vu(uint16_t *px, int y0, int h, int x, float swing, uint16_t paper, uint16_t print, uint16_t red)
{   /* a meter: its scale a wide arc (centre under the face), the top end red; the needle from its pivot at the foot */
    const float cx = (float)x + 42.0f, ay = 212.0f, py = 202.0f;
    float a;
    rec_strip_box(px, y0, h, x, 160, 84, 46, paper);
    for (a = -2.63f; a < -0.51f; a += 0.02f) {
        int top = a > -1.05f;
        rec_strip_box(px, y0, h, (int)(cx + 32.0f * fm_cosf(a)), (int)(ay + 32.0f * fm_sinf(a)), top ? 2 : 1, top ? 2 : 1, top ? red : print);
    }
    a = -2.45f + 1.65f * swing;
    dk_line(px, y0, h, cx, py, cx + 33.0f * fm_cosf(a), py + 33.0f * fm_sinf(a), 1, print);
    rec_strip_text(px, y0, h, (int)cx - 5, 165, "VU", print);
}
static void boot_strip(uint16_t *px, int y0, int h, uint16_t ink, uint16_t paper, uint32_t ms)
{
    const uint16_t brown = dk_rgb(0x6B4A2Eu, 0), grey = dk_rgb(0xB8B8B0u, 0), dark = dk_rgb(0x262626u, 0), cream = dk_rgb(0xE8E4D8u, 0);
    const uint16_t vu = dk_rgb(0xF2E3B8u, 0), print = dk_rgb(0x3A2A1Au, 0), red = dk_rgb(0xFF3B30u, 0), dim = dk_rgb(0x555555u, 0);
    float u = ms >= BOOT_END ? 1.0f : (float)ms / (float)BOOT_END, turn = 0.0045f * (float)ms;
    float sw = ms < BOOT_LAMPS ? 0.0f : (float)(ms - BOOT_LAMPS) / 900.0f;
    int y;
    (void)ink; (void)paper;
    for (y = y0; y < y0 + h; y++) { uint16_t *row = px + (y - y0) * 240; int x; for (x = 0; x < 240; x++) row[x] = 0u; }
    if (sw > 1.0f) sw = 1.0f;
    sw = sw * (0.75f + 0.08f * fm_sinf(0.011f * (float)ms));   /* (the needles up, wavering) */
    boot_reel(px, y0, h, 62.0f, 64.0f, 34.0f - 6.0f * u, -turn, brown, grey);          /* the supply reel, unwinding */
    boot_reel(px, y0, h, 178.0f, 64.0f, 22.0f + 6.0f * u, -turn * 1.4f, brown, grey);  /* the take-up, filling */
    dk_line(px, y0, h, 28.0f, 64.0f, 30.0f, 120.0f, 2, brown);   /* the tape's path, past the guides and the head */
    dk_line(px, y0, h, 30.0f, 120.0f, 104.0f, 128.0f, 2, brown);
    dk_line(px, y0, h, 136.0f, 128.0f, 210.0f, 120.0f, 2, brown);
    dk_line(px, y0, h, 210.0f, 120.0f, 200.0f, 64.0f, 2, brown);
    dk_disc(px, y0, h, 30.0f, 120.0f, 4.5f, 0.0f, grey); dk_disc(px, y0, h, 30.0f, 120.0f, 3.5f, 0.0f, dark);
    dk_disc(px, y0, h, 210.0f, 120.0f, 4.5f, 0.0f, grey); dk_disc(px, y0, h, 210.0f, 120.0f, 3.5f, 0.0f, dark);
    rec_strip_box(px, y0, h, 96, 118, 48, 18, grey);    /* the head block: ERASE, REC, PLAY */
    rec_strip_box(px, y0, h, 97, 119, 46, 16, dark);
    rec_strip_box(px, y0, h, 102, 123, 8, 8, ms >= BOOT_LAMPS / 2u && ms < BOOT_LAMPS ? cream : dim);
    rec_strip_box(px, y0, h, 116, 123, 8, 8, ms >= BOOT_LAMPS / 2u && ms < BOOT_LAMPS ? red : dim);
    rec_strip_box(px, y0, h, 130, 123, 8, 8, ms >= BOOT_LAMPS ? cream : dim);
    rec_strip_text(px, y0, h, 120 - (6 * 16 - 1) / 2, 144, "ERASE  REC  PLAY", dk_rgb(0x9A9A9Au, 0));
    boot_vu(px, y0, h, 28, sw, vu, print, red);
    boot_vu(px, y0, h, 128, sw * 1.08f, vu, print, red);
    rec_strip_text(px, y0, h, 120 - (6 * 4 - 1) / 2, 215, "REEL", cream);
}
