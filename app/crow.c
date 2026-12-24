/* PROBE, NOT FOR MERGE: what a monome crow costs in Reel. Trimmed from Tessera's crow.c (GPL-3.0-only, Theo Dainis).
 * CW_STAGE 1: the text queue, the line reader and the USB slot. 2: + Just Friends, a voice a reel. 3: + four outputs,
 * two inputs and W/ in tape mode. The settings are volatile bytes here, not pages. */
#define CR_Q 256u
static char cr_q[CR_Q] SW_POOL;
static volatile uint32_t cr_qw, cr_qr;
static char cr_ln[72] SW_POOL;
static uint32_t cr_lnn;
#define CW_SET volatile
enum { CO_OFF, CO_SWAY, CO_PITCH, CO_GATE, CO_CLOCK, CO_REEL };          /* an output (CO_REEL + r: reel r comes round) */
enum { CI_OFF, CI_SPEED, CI_ADD, CI_FREEZE };
static CW_SET uint8_t cw_jf, cw_wt, cw_out[4], cw_in[2];
static struct {
    uint8_t live, jf, wt, nev, used, tb, hold_on[6], pend_out[4], osent[4], in_was[2], wsent;
    volatile uint8_t in_mode_hi[2], act;
    volatile int16_t in_mv[2];
    int16_t mv[6], omv[4]; uint16_t hold[6], blk, at[4], wat;
    int32_t wsp;
    struct { int16_t mv, lv; uint8_t v; } ev[16];
} cw SW_POOL;
static int crow_wants(void) { return cr_qw != cr_qr; }
static uint32_t cr_room(void) { return CR_Q - (cr_qw - cr_qr); }
static int cr_line(char *b, char *e)
{
    uint32_t n = (uint32_t)(e - b) + 1u, i;
    if (cr_room() < n) return 0;
    *e = '\n';
    for (i = 0; i < n; i++) cr_q[(cr_qw + i) % CR_Q] = b[i];
    RING_PUBLISH();
    cr_qw += n;
    return 1;
}
static uint32_t crow_take(uint8_t *b, uint32_t max)
{
    uint32_t n = 0, r = cr_qr, w = cr_qw, i, k;
    RING_PUBLISH();
    while (r != w) {
        for (k = 0; r + k != w && cr_q[(r + k) % CR_Q] != '\n'; k++) {}
        if (r + k == w) break;
        k++;
        if (n + k > max) { if (n) break; k = max; }
        for (i = 0; i < k; i++) b[n + i] = (uint8_t)cr_q[(r + i) % CR_Q];
        n += k; r += k;
    }
    cr_qr = r;
    return n;
}
static char *cr_s(char *d, const char *s) { while (*s) *d++ = *s++; return d; }
#if CW_STAGE >= 2
static char *cr_volts(char *d, int32_t mv)
{
    uint32_t v, f, p;
    if (mv < 0) { *d++ = '-'; mv = -mv; }
    v = (uint32_t)mv / 1000u; f = (uint32_t)mv % 1000u;
    if (v > 9u) *d++ = (char)('0' + v / 10u);
    *d++ = (char)('0' + v % 10u);
    if (f) { *d++ = '.'; for (p = 100u; f; p /= 10u) { *d++ = (char)('0' + f / p); f %= p; } }
    return d;
}
static void cw_ev(uint32_t v, int32_t mv, int32_t lv)
{
    if (cw.nev >= 16u) { if (lv) return; cw.nev = 15u; }
    cw.ev[cw.nev].v = (uint8_t)v; cw.ev[cw.nev].mv = (int16_t)mv; cw.ev[cw.nev++].lv = (int16_t)lv;
}
static void cw_jf_block(void)                           /* the voices let go when due; the calls out, whole lines */
{
    char b[72], *d = b;
    uint32_t i, j;
    if (cw_jf && !cw.jf) { if (cr_room() < 64u) return; d = cr_s(d, "ii.pullup(true) ii.jf.mode(1)"); cr_line(b, d); cw.jf = 1; d = b; }
    if (!cw_jf && cw.jf) { if (cr_room() < 64u) return; d = cr_s(d, "ii.jf.play_voice(0,0,0) ii.jf.mode(0)"); cr_line(b, d); cw.jf = 0; cw.nev = 0; memset(cw.hold_on, 0, 6); return; }
    for (i = 0; i < 6u; i++) if (cw.hold_on[i] && (!sw_groove || !--cw.hold[i])) { cw.hold_on[i] = 0; if (cw.jf) cw_ev(i + 1u, cw.mv[i], 0); }
    if (++cw.tb >= 2u) { cw.tb = 0; cw.used -= cw.used > 0; }
    for (i = j = 0; i < cw.nev; i++) {
        char c[40], *e = c; uint32_t n;
        if (cw.used >= 12u || cr_room() < 96u) { cw.ev[j++] = cw.ev[i]; continue; }
        e = cr_s(e, "ii.jf.play_voice("); *e++ = (char)('0' + cw.ev[i].v); *e++ = ',';
        e = cr_volts(e, cw.ev[i].mv); *e++ = ','; e = cr_volts(e, cw.ev[i].lv); *e++ = ')';
        n = (uint32_t)(e - c);
        if (d != b && (uint32_t)(d - b) + 1u + n > 63u) { cr_line(b, d); d = b; }
        if (d != b) *d++ = ' ';
        memcpy(d, c, n); d += n; cw.used++;
    }
    cw.nev = (uint8_t)j;
    if (d != b) cr_line(b, d);
}
#endif
#if CW_STAGE >= 3
static char *cw_o(char *d, uint32_t o) { d = cr_s(d, "output["); *d++ = (char)('1' + o); return cr_s(d, "]"); }
static void cw_outs(void)
{
    char b[72], *d;
    uint32_t o, top = knob[K_RL_RING] % RL_REELS;
    for (o = 0; o < 4u; o++) {
        uint32_t t = cw_out[o];
        int32_t mv = 0;
        if (cr_room() < 96u) return;
        if (t == CO_OFF) continue;
        if (t == CO_CLOCK || t >= CO_REEL) {
            if (!cw.pend_out[o]) continue;
            cw.pend_out[o] = 0; d = cr_s(cw_o(b, o), "(pulse(0.01,5))"); cr_line(b, d); continue;
        }
        if (t == CO_SWAY) {
            if ((uint16_t)(cw.blk - cw.at[o]) < 12u) continue;
            mv = (int32_t)(5000.0f * E.reels->sway.depth * fm_sinf(6.2831853f * E.reels->sway.ph));
        } else mv = t == CO_PITCH ? cw.mv[top] : cw.hold_on[top] ? 5000 : 0;
        if (cw.osent[o] && mv - cw.omv[o] < 5 && cw.omv[o] - mv < 5) continue;
        d = b;
        if (!cw.osent[o]) { d = cr_s(cw_o(d, o), t == CO_SWAY ? ".slew=0.01 " : ".slew=0 "); }
        d = cr_s(cw_o(d, o), ".volts="); d = cr_volts(d, mv);
        cr_line(b, d); cw.osent[o] = 1; cw.omv[o] = (int16_t)mv; cw.at[o] = cw.blk;
    }
}
static void cw_ins(void)
{
    char b[72], *d;
    uint32_t i;
    for (i = 0; i < 2u; i++) {
        uint32_t t = cw_in[i];
        if (t == cw.in_was[i] || cr_room() < 96u) continue;
        d = cr_s(b, "input["); *d++ = (char)('1' + i);
        d = cr_s(d, t == CI_OFF ? "].mode('none')" : t == CI_SPEED ? "].mode('stream',0.02)" : "].mode('change',1,0.1,'rising')");
        cr_line(b, d); cw.in_was[i] = (uint8_t)t;
    }
}
static void cw_wtape(void)                              /* W/ in tape mode: its speed DECK SPEED's, its transport PLAY's */
{
    char b[72], *d;
    int32_t sp = sw_groove ? (int32_t)(1000.0f * fm_exp2f(((float)sw_kv[K_DK_SPEED] - (float)RL_SPEED0) * (1.0f / 12.0f))) : 0;
    if (!cw_wt || (cw.wsent && sp == cw.wsp) || (uint16_t)(cw.blk - cw.wat) < 12u || cr_room() < 96u) return;
    d = cr_s(b, cw.wsent ? "ii.wtape.speed(" : "ii.pullup(true) ii.wtape.play(1) ii.wtape.speed("); d = cr_volts(d, sp); *d++ = ')';
    cr_line(b, d); cw.wsent = 1; cw.wsp = sp; cw.wat = cw.blk;
}
static int32_t cr_num(const char *p)
{
    int32_t v = 0, neg = *p == '-', f = 100;
    if (neg || *p == '+') p++;
    while (*p >= '0' && *p <= '9') { v = v * 10 + (*p++ - '0'); v = v > 99 ? 99 : v; }
    v *= 1000;
    if (*p == '.') for (p++; *p >= '0' && *p <= '9'; p++, f /= 10) v += (*p - '0') * f;
    if (*p == 'e' || *p == 'E') v = p[1] == '-' ? 0 : 99000;
    return neg ? -v : v;
}
static void cr_parse(const char *l)
{
    static const char *const W[2] = {"^^change(", "^^stream("};
    uint32_t i, ch, st = l[0] && l[1] && l[2] == 's';
    for (i = 0; W[st][i]; i++) if (l[i] != W[st][i]) return;
    ch = (uint32_t)(l[i] - '1');
    if (ch > 1u || l[i + 1] != ',') return;
    if (st) { int32_t v = cr_num(l + i + 2); cw.in_mv[ch] = (int16_t)(v < -10000 ? -10000 : v > 10000 ? 10000 : v); }
    else if (l[i + 2] == '1') cw.act |= (uint8_t)(1u << ch);
}
static void cw_frame(void)                              /* main loop: what the inputs do */
{
    uint32_t i, a = cw.act;
    cw.act = 0;
    for (i = 0; i < 2u; i++) {
        if (cw_in[i] == CI_SPEED) knob[K_DK_SPEED] = (uint8_t)(12 + (cw.in_mv[i] < -5000 ? -12 : cw.in_mv[i] > 5000 ? 12 : cw.in_mv[i] * 12 / 5000));
        else if (a >> i & 1u) rl_move(cw_in[i] == CI_ADD ? MV_ADD : MV_FREEZE, 0);
    }
}
#else
static volatile uint8_t cr_seen;
static void cr_parse(const char *l) { cr_seen = (uint8_t)l[0]; }
static void cw_frame(void) {}
#endif
static void crow_in(const uint8_t *b, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        char c = (char)b[i];
        if (c == '\n' || c == '\r') { if (cr_lnn && cr_lnn < sizeof cr_ln) { cr_ln[cr_lnn] = 0; cr_parse(cr_ln); } cr_lnn = 0; }
        else if (cr_lnn < sizeof cr_ln) cr_ln[cr_lnn++] = c;
    }
}
static void cw_note(uint32_t reel, uint32_t note, float vel, uint32_t blocks)   /* audio: a reel's note */
{
#if CW_STAGE >= 2
    int32_t s = ((int32_t)note - 48) * 2000;
    cw.mv[reel] = (int16_t)((s + (s < 0 ? -12 : 12)) / 24);
    cw.hold[reel] = (uint16_t)(blocks > 65535u ? 65535u : blocks); cw.hold_on[reel] = 1;
    if (cw.jf) cw_ev(reel + 1u, cw.mv[reel], (int32_t)(500.0f * vel) * 10);
#endif
}
static void cw_round(uint32_t reel)                     /* audio: a reel back at its start */
{
#if CW_STAGE >= 3
    uint32_t o;
    for (o = 0; o < 4u; o++) if (cw_out[o] == CO_REEL + reel) cw.pend_out[o] = 1;
#endif
}
static void cw_block(void)                              /* audio: each block */
{
    char b[24], *d;
    cw.blk++;
    if (!uh_crow) { cw.live = 0; return; }
    if (!cw.live) {
        memset(&cw, 0, sizeof cw); cr_qw = cr_qr;
        d = cr_s(b, "crow.reset()"); cr_line(b, d); cw.live = 1; return;
    }
#if CW_STAGE >= 2
    cw_jf_block();
#endif
#if CW_STAGE >= 3
    cw_outs(); cw_ins(); cw_wtape();
#endif
}
