/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: SELECT within the page's own button (app_host.py; make test), stopping at the ends; the names and tabs. */
#include <stdio.h>
uint32_t sim_room=0x40000u;
int sim_erase(uint32_t o){return 0;} int sim_prog(uint32_t o,const uint8_t*p,uint32_t n){return 0;}
int sim_read(uint32_t o,uint8_t*p,uint32_t n){for(uint32_t i=0;i<n;i++)p[i]=0xFF;return 0;}
void sim_blit(uint32_t x,uint32_t y,uint32_t w,uint32_t h,const uint16_t*p){}
static int fails, checks;
static void ok(int c, const char *what){checks++; if(!c){fails++; printf("FAIL %s\n", what);}}
int main(void){
 uint32_t i, b, j;
 rl_reel[0].sound = RS_DRUMS; rl_reel[0].len = 384;     /* (EDIT's drum pages: with a DRUMS reel at the top) */
 for (b = 0; b < PB_COUNT; b++) {                       /* on each button's page, SELECT keeps among that button's pages */
  uint32_t n = 0;
  while (n < PB_MAX && PB_LIST[b][n] != 0xFF) n++;
  pb_cur = b;                                           /* (its button pressed: VOICE is under two) */
  for (j = 0; j < n; j++) {
   uint32_t pg = PB_LIST[b][j];
   ok(sel_move(pg, 1) == PB_LIST[b][j + 1u < n ? j + 1u : n - 1u], "SELECT right: the button's next page, or stays at its last");
   ok(sel_move(pg, -1) == PB_LIST[b][j ? j - 1u : 0u], "SELECT left: its page before, or stays at its first");
   ok(sel_move(pg, 20) == PB_LIST[b][n - 1u] && sel_move(pg, -20) == PB_LIST[b][0], "never into another button's pages");
  }
 }
 ok(sel_move(PG_PRESETS, 1) == PG_PRESETS && sel_move(PG_PRESETS, -1) == PG_PRESETS, "PRESETS (no button's): stays");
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
     for (n = 0; n < PB_MAX && PB_LIST[b][n] != 0xFF; n++) { w += rec_text_w(PAGE_NAME[PB_LIST[b][n]], 1) + (n ? 6 : 0); ok(str_len(PAGE_NAME[PB_LIST[b][n]]) <= 8u, "a page's name: eight letters at most"); }
     if (w > 236 && n > 1u) w -= 2 * (int)(n - 1u);   /* (as the record draws a long row: 4 px apart, not 6) */
     if (w > 236) printf("  button %u: %d px\n", b, w);
     ok(w <= 236 || b == PB_GLO, "a button's tabs fit the foot");   /* (GLO's nine: the ones round the page shown, rec_strip_tabs) */
 }
 (void)i;
 printf("pages_test: %d checks, %d failed\n", checks, fails);
 return fails != 0;
}
