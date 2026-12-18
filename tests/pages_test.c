/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: SELECT's page order (app_host.py; make test): every page once, in the buttons' order, stopping at the ends. */
#include <stdio.h>
uint32_t sim_room=0x40000u;
int sim_erase(uint32_t o){return 0;} int sim_prog(uint32_t o,const uint8_t*p,uint32_t n){return 0;}
int sim_read(uint32_t o,uint8_t*p,uint32_t n){for(uint32_t i=0;i<n;i++)p[i]=0xFF;return 0;}
void sim_blit(uint32_t x,uint32_t y,uint32_t w,uint32_t h,const uint16_t*p){}
static int fails, checks;
static void ok(int c, const char *what){checks++; if(!c){fails++; printf("FAIL %s\n", what);}}
int main(void){
 uint32_t i, b, j, n = 0, seen[sizeof sel_order] = {0};
 sel_index(0);
 ok(sel_n == sizeof sel_order, "every page in SELECT's order");
 for (i = 0; i < sel_n; i++) seen[sel_order[i]]++;
 for (i = 0; i < sizeof sel_order; i++) ok(seen[i] == 1u, "each page once");
 for (b = 0; b < PB_COUNT; b++)                        /* each button's pages in its order, the earlier buttons first */
  for (j = 0; j < 7u && PB_LIST[b][j] != 0xFF; j++) if (sel_index(PB_LIST[b][j]) >= n) { ok(sel_index(PB_LIST[b][j]) == n, "in the buttons' order"); n++; }
 ok(sel_order[0] == PB_LIST[0][0], "SELECT starts at FX's first page");
 {   /* the names: each setting a PERFORM or FADERS target can name, its name and its four letters its own */
  const char *const *t[2] = {K_NAME, K_SHORT};
  uint32_t w, a, c, same;
  for (w = 0; w < 2u; w++) for (a = 0; a < K_FD_SLOT; a++) for (c = a + 1u; c < K_FD_SLOT; c++) {
   const char *x = t[w][a], *y = t[w][c];
   if (!x[0]) continue;
   while (*x && *x == *y) { x++; y++; }
   same = *x == *y;
   if (same) printf("same %s: %s\n", w ? "letters" : "name", t[w][a]);
   ok(!same, "a name means one setting");
  }
 }
 for (uint32_t b = 0; b < PB_COUNT; b++) {             /* each button's tabs fit along the foot, whole names */
     int w = 0; uint32_t n;
     for (n = 0; n < 7u && PB_LIST[b][n] != 0xFF; n++) { w += rec_text_w(PAGE_NAME[PB_LIST[b][n]], 1) + (n ? 6 : 0); ok(str_len(PAGE_NAME[PB_LIST[b][n]]) <= 8u, "a page's name: eight letters at most"); }
     if (w > 236) printf("  button %u: %d px\n", b, w);
     ok(w <= 236, "a button's tabs fit the foot");
 }
 for (i = 0; i < sel_n; i++) printf("%s%s", i ? " " : "", PAGE_NAME[sel_order[i]]);
 printf("\npages_test: %d checks, %d failed\n", checks, fails);
 return fails != 0;
}
