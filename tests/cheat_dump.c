/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: what the cheat sheet lists, from the firmware's own tables (app_host.py; tools/gen_cheatsheet.py):
 * the build, each page button's pages in order, and every page's four knobs, as JSON on stdout. */
#include <stdio.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
int main(void)
{
    uint32_t b, j, p;
    printf("{\"build\": \"%s\", \"buttons\": [", SW_BUILD);
    for (b = 0; b < PB_COUNT; b++) {
        printf("%s[", b ? ", " : "");
        for (j = 0; j < 7u && PB_LIST[b][j] != 0xFF; j++) printf("%s\"%s\"", j ? ", " : "", PAGE_NAME[PB_LIST[b][j]]);
        printf("]");
    }
    printf("], \"pages\": {");
    for (p = 0; p < sizeof K_NAME / sizeof *K_NAME / 4u; p++) {   /* (PAGES: a macro app_host leaves out) */
        printf("%s\"%s\": [", p ? ", " : "", PAGE_NAME[p]);
        for (j = 0; j < 4u; j++) printf("%s\"%s\"", j ? ", " : "", K_NAME[p * 4u + j]);
        printf("]");
    }
    printf("}}\n");
    return 0;
}
