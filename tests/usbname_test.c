/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: its USB names (app_host.py; make test): "Soft Wax FM-1", "Soft Wax In", "Soft Wax Out", bcdDevice 4.09 */
#include <stdio.h>
uint32_t sim_room = 0x40000u;
int sim_erase(uint32_t o) { return 0; }
int sim_prog(uint32_t o, const uint8_t *p, uint32_t n) { return 0; }
int sim_read(uint32_t o, uint8_t *p, uint32_t n) { return 0; }
void sim_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {}
static int fails;
static void is(const uint8_t *d, unsigned n, const char *s)
{
    unsigned i, k = 0;
    while (s[k]) k++;
    if (n != 2u + 2u * k || d[0] != n || d[1] != 3) { fails++; printf("FAIL %s: length\n", s); return; }
    for (i = 0; i < k; i++) if (d[2 + 2 * i] != (uint8_t)s[i] || d[3 + 2 * i]) { fails++; printf("FAIL %s\n", s); return; }
}
int main(void)
{
    is(STR2, sizeof STR2, "Soft Wax FM-1"); is(STR3, sizeof STR3, "Soft Wax In"); is(STR4, sizeof STR4, "Soft Wax Out");
    if (DEV_DESC[12] != 0x09 || DEV_DESC[13] != 0x04) { fails++; printf("FAIL bcdDevice\n"); }
    printf("usbname_test: 4 checks, %d failed\n", fails);
    return fails != 0;
}
