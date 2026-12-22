/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the presets. Seven slots, each the whole sound (every setting, each engine's VOICE knobs and drive, the delay
 * lines' times, the macros' targets and depths, the LOOP) and the tape (the six reels: their settings and notes,
 * tape.c); with them, once for all slots, the FADERS' links, POWER ON, the look, MIDI OUT, SURFACE and the devices.
 *
 * Reel's own format, "RLP1" (2026-12-22; Soft Wax's SWP1 is not read: Reel had no release before it). Two flash
 * sectors of its own, so a save erases one and a power cut in it loses at most that one's slots:
 *   PR_LOW  (0xF8000): a 16 B header, then slots 1 .. 4
 *   PR_MAIN (0xF9000): the header (the device's settings), slots 5 .. 7, the load log
 * Both are free in Tessera Synth and in Soft Wax (0xFB000). Tessera MIDI keeps its fourth project's second copy there:
 * Reel's presets and that copy replace each other (the other's sectors read as damaged, so as empty).
 * There is no second copy: the only other room was the app area's end, and the FM-1's bootloader checks app.bin's
 * CRC-16 over the whole app area (a backup at 0x8F000 made it refuse the app at the next power-on, "app incomplete").
 * A save is verified; a power cut during its erase (0.05 - 0.3 s) can lose that sector's presets.
 *
 * Each image is PR_LEN bytes: a sector's last 256 stay erased (the update loader reads them as an update record).
 *   both    0  "RLP1", a count of saves, the CRC-32 of 0 .. its end (its own field as 0), 15: which (0 LOW, 1 MAIN)
 *   MAIN   12  POWER ON, the last slot, the look (DAY | PALETTE << 1; before Reel's palettes, Soft Wax's VINYL)
 *          16  FADERS: 32 CCs, then 32 setting keys (u16)
 *         112  MIDI OUT's four, 116 SURFACE's four (each the value + 1; 0: power-on's), 120 DEV 1 .. 4's devices
 *         128  slots 5 .. 7 (PR_SLOT_LEN each)
 *        3712  the load log: a byte a load (0x0s: slot s) or a turn of POWER ON (0x1m) or of the look (0x2t, 0x3v),
 *              SURFACE (0x80 | which << 5 | value) or MIDI OUT and the devices (0x22 + which, then two nibbles 0x7n),
 *              programmed without an erase, so a load doesn't cut the sound. The last one counts. A save of a slot
 *              here clears it, a power-on finding it half full too
 *   LOW    16  slots 1 .. 4
 *
 * A slot (PR_SLOT_LEN): the sound (PR_SND_LEN, pr_pack: what INIT and UNDO swap), then the tape (pr_pack_tape):
 *     0  PS_TAG, how many settings (RL_ORDER's first n), ENG_TYPES, the synth's level (0 none, else 128 + half dB)
 *     4  each engine's VOICE four and DRIVE (5 B; room for six)
 *    34  the lines: DIV, TIME, SYNC (LINE A: the ratio + 1 << 4), REVERSE (4 each)
 *    50  the macros' targets (K_ID), 78 their depths (int8)
 *   106  LOOP: 64 places of 18 bits (root 7, length - 1 4, velocity 0 .. 20 5, voicing 2), 250: the three voicings (u16)
 *   256  the settings: a byte each, in RL_ORDER's order (room for PS_N)
 *   384  their eighths: 3 bits each, RL_FINE's in its order (room for PS_FINE)
 *   432  the six reels: length, age (u16 each), notes, LEVEL, PAN, SPEED, DRIFT, WEAR, SOUND, flags (12 B each)
 *   504  the notes, reel 1's first: RL_NOTES of 40 bits (start 12, length 12, note 7, velocity 5, 4 spare)
 * A setting is kept by its ID (K_ID) at a fixed place (RL_ORDER): moving or adding settings doesn't disturb the
 * presets. FIXED from the first release: only append to RL_ORDER and RL_FINE, never reorder or remove; a setting
 * retired keeps its place (written as 0, read as nothing). A list's values are kept by number: add new ones at the end. */
#define PR_LEN 3840u
#define PR_LOG 3712u                                    /* MAIN: the CRC's end and the log's start */
#define PR_LOG_N (PR_LEN - PR_LOG)
#define PR_LOW_END 3824u                                /* LOW: the CRC's end */
#define PR_MAGIC 0x31504C52u                            /* "RLP1" */
#define PR_SLOT_LEN 952u
#define PR_LOW_N 4u                                     /* slots 1 .. 4 in PR_LOW */
#define PR_LOW0 16u
#define PR_SLOT0 128u                                   /* MAIN's first slot (slot 5) */
_Static_assert(PR_LOW0 + PR_LOW_N * PR_SLOT_LEN <= PR_LOW_END && PR_LOW_END <= PR_LEN, "LOW's four slots fit");
_Static_assert(PR_SLOT0 + (PR_SLOTS - PR_LOW_N) * PR_SLOT_LEN <= PR_LOG, "MAIN's slots end before the log");
#define PS_TAG 0x52u                                    /* 'R' */
#define PS_V 4u                                         /* VOICE four and DRIVE, an engine each */
#define PS_LN 34u
#define PS_MCT 50u
#define PS_MCD 78u
#define PS_LP 106u
#define PS_VOX 250u
#define PS_KNOB 256u
#define PS_N 128u                                       /* the settings a slot has room for */
#define PS_FINE_AT (PS_KNOB + PS_N)
#define PS_FINE 128u                                    /* the FINE settings it keeps the eighths of */
#define PR_SND_LEN (PS_FINE_AT + 48u)               /* the sound: 432 (PS_FINE's 3 bits each) */
_Static_assert(48u * 8u == 3u * PS_FINE, "room for the eighths");
#define PS_REEL PR_SND_LEN
#define PS_REEL_LEN 12u
#define PS_NOTE (PS_REEL + RL_REELS * PS_REEL_LEN)
#define PS_NOTE_LEN 5u
_Static_assert(ENG_TYPES <= 6u && PS_V + 5u * 6u <= PS_LN, "a slot's engines (room for six)");
_Static_assert(PS_LN + 16u == PS_MCT && PS_MCT + MC_SLOTS * 4u == PS_MCD && PS_MCD + MC_SLOTS * 4u == PS_LP, "a slot's lines and macros");
_Static_assert(PS_LP + LP_MAX * 18u / 8u == PS_VOX && PS_VOX + 6u <= PS_KNOB, "a slot's LOOP");
_Static_assert(PS_NOTE + RL_NOTES * PS_NOTE_LEN <= PR_SLOT_LEN, "a slot's tape");

/* each setting's place in a slot: its ID. FIXED (above): append only */
static const uint8_t RL_ORDER[] = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 27, 28, 33, 34, 35, 36,
    37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65,
    67, 69, 70, 71, 72, 74, 75, 76, 98, 99, 100, 101, 106, 117, 118, 131, 134, 143, 144, 145, 146, 147, 148};
_Static_assert(sizeof RL_ORDER <= PS_N, "the settings fit a slot");
/* FIXED as RL_ORDER: the IDs whose eighths a slot keeps (a new FINE setting: append its ID; VOICE 1 is FINE on ORGAN
 * and RESON) */
static const uint8_t RL_FINE[] = {
    1, 2, 3, 4, 13, 34, 35, 36, 37, 38, 39, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 52, 53, 54, 57, 58, 59, 60, 61, 62,
    63, 64, 74, 75, 76, 118, 98, 99, 100, 33, 131};
_Static_assert(sizeof RL_FINE <= PS_FINE, "the FINE settings fit a slot");
static uint32_t pr_fine_at(uint32_t id) { uint32_t i; for (i = 0; i < sizeof RL_FINE; i++) if (RL_FINE[i] == id) return i; return PS_FINE; }
_Static_assert(16u + 3u * FD_SLOTS <= 112u, "the FADERS' links fit");
#define PR_MO 112u                                      /* MIDI OUT's four */
#define PR_SF 116u                                      /* SURFACE's four */
#define PR_DH 120u                                      /* DEV 1 .. 4's devices: a hash of each VID:PID (1 .. 255; 0: none) */
_Static_assert(PR_DH + 4u <= PR_SLOT0 && K_SF_CRACKLE == K_MO_REELS + 1u, "the device's settings fit the header");
#define PR_MKN 4u
static const uint8_t PR_MK[PR_MKN] = {K_MO_CLOCK, K_MO_CHORDS, K_MO_CH, K_MO_REELS};
static uint8_t pr_mk[PR_MKN], pr_dh[4];                 /* MIDI OUT and the devices as kept */
static uint32_t pr_mo_ms;
static uint8_t pr_sf[4] = {0, 0, 8, 6};                 /* SURFACE as kept; power-on: knob's */
static uint32_t pr_sf_ms;

static int st_read(uint32_t off, void *dst, uint32_t n);    /* storage_hw.c */
static uint8_t flash_ok;
static int pr_erase(uint32_t off);                      /* app.c, after the flash driver */
static int pr_prog(uint32_t off, const void *src, uint32_t n);
static void sw_init(void);

static uint32_t pr_at;                                  /* PR_MAIN once it holds an image; 0: nothing yet */
static uint32_t pr_log_n;                               /* the log's bytes used */

static uint32_t pr_r16(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }
static void pr_w16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static uint32_t pr_r32(const uint8_t *p) { return pr_r16(p) | pr_r16(p + 2) << 16; }
static void pr_w32(uint8_t *p, uint32_t v) { pr_w16(p, v); pr_w16(p + 2, v >> 16); }
static uint32_t pr_crc(const uint8_t *p, uint32_t n)    /* zlib's CRC-32; bytes 8 .. 11 (its field) as 0 */
{
    uint32_t c = 0xFFFFFFFFu, i, j;
    for (i = 0; i < n; i++) {
        c ^= i >= 8u && i < 12u ? 0u : p[i];
        for (j = 0; j < 8u; j++) c = c & 1u ? (c >> 1) ^ 0xEDB88320u : c >> 1;
    }
    return ~c;
}
static void pr_keys(uint16_t *key)                      /* each setting's: 13 bits of FNV-1a over its (frozen) name and, for a */
{                                                       /* name used again (VOICE's are empty), which one it is */
    uint32_t i, j, n;
    for (i = 0; i < K_FD_SLOT; i++) {
        uint32_t h = 2166136261u;
        for (n = 0; PR_KEY_NAME[i][n]; n++) h = (h ^ (uint8_t)PR_KEY_NAME[i][n]) * 16777619u;
        for (n = 0, j = 0; j < i; j++) {
            const char *a = PR_KEY_NAME[j], *b = PR_KEY_NAME[i];
            while (*a && *a == *b) { a++; b++; }
            n += *a == *b;
        }
        h = (h ^ n) * 16777619u;
        key[i] = (uint16_t)((h ^ h >> 13 ^ h >> 26) & 0x1FFFu);
    }
}
static uint32_t pr_knob_of(const uint16_t *key, uint32_t k)     /* K_COUNT: no such setting (any more) */
{
    uint32_t i;
    for (i = 0; i < K_FD_SLOT; i++) if (key[i] == k) return i;
    return K_COUNT;
}

/* ---- a slot from the settings, and back ---- */

/* each setting's ID. FIXED: an ID is never changed or used again. A new setting takes the next unused ID (and a line
 * here, and its ID appended to RL_ORDER); 0: not kept (CLEAR, the STEPS place's ROOT, LENGTH and VELOCITY, LOAD TEST,
 * FADERS, PRESETS). Next free: 149. Soft Wax's, kept for the settings Reel took from it, so the macros' targets read
 * the same; IDs of settings Soft Wax has and Reel hasn't (the pad, the bass, the drums, ANSWER, the spring) are not
 * used again */
static const uint8_t K_ID[K_COUNT] = {
    [K_FEEDBACK] = 1, [K_ECHO_TONE] = 2, [K_FB_RESO] = 3, [K_FB_DRIVE] = 4,
    [K_MX_STAB] = 131,
    [K_LINE] = 5, [K_LTIME] = 6, [K_LSYNC] = 7, [K_LREV] = 8,
    [K_LON_A] = 9, [K_LON_B] = 10, [K_LON_C] = 11, [K_LON_D] = 12,
    [K_SEND] = 13, [K_ROUTE] = 14, [K_FB_FILTER] = 15, [K_CHARACTER] = 16,
    [K_ENGINE] = 17, [K_CHORD] = 18, [K_SPREAD] = 19, [K_INVERSION] = 20,
    [K_SCALE] = 21, [K_KEY] = 22, [K_NOTES] = 23, [K_STACK] = 24,
    [K_TRANSPOSE] = 25, [K_KMODE] = 106, [K_GLIDE] = 27, [K_CHOKE] = 28,
    [K_V1] = 33, [K_V2] = 34, [K_V3] = 35, [K_V4] = 36,
    [K_CUTOFF] = 37, [K_RESO] = 38, [K_ENV_AMT] = 39, [K_FTYPE] = 40,
    [K_FATTACK] = 41, [K_FDECAY] = 42, [K_FSUSTAIN] = 43, [K_FRELEASE] = 44,
    [K_ATTACK] = 45, [K_DECAY] = 46, [K_SUSTAIN] = 47, [K_RELEASE] = 48,
    [K_LFO_RATE] = 49, [K_LFO_DEPTH] = 50, [K_LFO_DEST] = 51, [K_DRIVE] = 52,
    [K_L2_RATE] = 53, [K_L2_DEPTH] = 54, [K_L2_DEST] = 55, [K_L2_SHAPE] = 56,
    [K_REVERB] = 57, [K_REV_DECAY] = 58, [K_CHORUS] = 59, [K_GRIT] = 60,
    [K_WOBBLE] = 61, [K_FLUTTER] = 62, [K_AGE] = 63, [K_DROPOUT] = 64,
    [K_CRUSH] = 74, [K_FOLD] = 75, [K_HALO] = 76, [K_SATURATE] = 118,
    [K_TEMPO] = 65, [K_PATTERN] = 117, [K_SWING] = 67, [K_LP_BARS] = 69, [K_LP_QUANT] = 70, [K_LP_SHIFT] = 71,
    [K_ST_STEP] = 72,
    [K_IN_SEND] = 98, [K_IN_REV] = 99, [K_IN_DRY] = 100, [K_IN_CUT] = 101,
    [K_LFO_SHAPE] = 134,
    [K_AU_ON] = 143, [K_AU_RATE] = 144, [K_AU_DENS] = 145, [K_AU_RANGE] = 146,   /* (Reel, 2026-12-22: AUTO) */
    [K_RC_LEN] = 147, [K_RC_TWIN] = 148,                /* (Reel, 2026-12-22: REC) */
};
static uint32_t pr_knob_id(uint32_t id)                 /* the setting with this ID; K_COUNT: none (any more) */
{
    uint32_t i;
    for (i = 0; id && i < K_COUNT; i++) if (K_ID[i] == id) return i;
    return K_COUNT;
}

static void pr_pack(uint8_t *s)                         /* the sound: s[0 .. PR_SND_LEN) */
{
    uint32_t i, j, k, acc = 0, bits = 0;
    uint8_t *q = s + PS_LP;
    memset(s, 0, PR_SND_LEN);
    s[0] = PS_TAG; s[1] = (uint8_t)sizeof RL_ORDER; s[2] = ENG_TYPES;
    s[3] = sw_trim ? (uint8_t)(128 + sw_trim) : 0u;
    for (i = 0; i < ENG_TYPES; i++) {
        for (j = 0; j < 4u; j++) s[PS_V + 5u * i + j] = vknob[i][j];
        s[PS_V + 5u * i + 4u] = edrive[i];
    }
    for (i = 0; i < 4u; i++) {
        s[PS_LN + i] = ln_div[i]; s[PS_LN + 4u + i] = ln_ms[i];
        s[PS_LN + 8u + i] = ln_sync[i] == LS_A ? (uint8_t)(LS_A | (ln_ratio[i] + 1u) << 4) : ln_sync[i]; s[PS_LN + 12u + i] = ln_rev[i];
    }
    for (i = 0; i < MC_SLOTS * 4u; i++) {
        s[PS_MCT + i] = K_ID[mc_dest[i / 4u][i & 3u]];
        s[PS_MCD + i] = (uint8_t)mc_depth[i / 4u][i & 3u];
    }
    for (i = 0; i < LP_MAX; i++) {
        uint32_t len = lp_len[i] ? lp_len[i] - 1u : 0u, vel = (lp_vel[i] * 20u + 63u) / 127u;
        acc |= ((lp_root[i] & 127u) | (len & 15u) << 7 | (vel & 31u) << 11 | (lp_vox[i] & 3u) << 16) << bits;
        for (bits += 18u; bits >= 8u; bits -= 8u) { *q++ = (uint8_t)acc; acc >>= 8; }
    }
    for (i = 0; i < 3u; i++) pr_w16(s + PS_VOX + 2u * i, lp_vmask[i]);
    for (i = 0; i < sizeof RL_ORDER; i++) {
        k = pr_knob_id(RL_ORDER[i]);
        if (k >= K_COUNT) continue;                     /* (retired: 0) */
        s[PS_KNOB + i] = knob[k];
        j = pr_fine_at(RL_ORDER[i]);
        if (j < PS_FINE) { uint32_t b = 3u * j; pr_w16(s + PS_FINE_AT + b / 8u, pr_r16(s + PS_FINE_AT + b / 8u) | (uint32_t)(knob_f[k] & 7u) << (b & 7u)); }
    }
}
static void pr_pack_tape(uint8_t *s)                    /* the tape: s[PR_SND_LEN .. PR_SLOT_LEN) */
{
    uint32_t i, n = 0, total = rl_count();
    memset(s + PS_REEL, 0, PR_SLOT_LEN - PS_REEL);
    for (i = 0; i < RL_REELS; i++) {
        const RlReel *r = &rl_reel[i];
        uint8_t *h = s + PS_REEL + PS_REEL_LEN * i;
        uint32_t m = r->n;
        if (n + m > RL_NOTES) m = RL_NOTES - n;         /* (never: rl_add keeps the store to RL_NOTES) */
        pr_w16(h, r->len); pr_w16(h + 2, r->age);
        h[4] = (uint8_t)m; h[5] = r->level; h[6] = r->pan; h[7] = r->speed; h[8] = r->drift; h[9] = r->wear; h[10] = r->sound; h[11] = r->flags;
        n += m;
    }
    for (i = 0; i < n && i < total; i++) {
        const RlNote *e = &rl_note[i];
        uint8_t *q = s + PS_NOTE + PS_NOTE_LEN * i;
        uint32_t lo = (uint32_t)(e->at & 0xFFFu) | (uint32_t)(e->len & 0xFFFu) << 12 | (uint32_t)(e->note & 0x7Fu) << 24 | (uint32_t)(e->vel & 1u) << 31;
        pr_w32(q, lo); q[4] = (uint8_t)(e->vel >> 1 & 15u);
    }
}
static void pr_knob_in(uint32_t k, uint32_t v, uint32_t f)
{
    if (k >= K_COUNT || k == K_LP_CLEAR) return;
    if (k == K_NOTES) v = v > 8u ? 8u : v;              /* (its top is the engine's: sw_apply) */
    else if (v > K_MAX[k]) v = K_MAX[k];                /* (VOICE's, DRIVE and TIME's show the arrays below) */
    knob[k] = (uint8_t)v; knob_f[k] = (uint8_t)(f & 7u);
}
static void pr_unpack(const uint8_t *s, const uint16_t *key)    /* the sound, over the power-on values: what a slot lacks stays so */
{
    uint32_t i, j, n, acc = 0, bits = 0;
    const uint8_t *q;
    (void)key;
    sw_init();
    if (s[3]) { int32_t t = (int32_t)s[3] - 128; sw_trim = (int8_t)(t < -24 ? -24 : t > 24 ? 24 : t); }
    n = s[1] > sizeof RL_ORDER ? sizeof RL_ORDER : s[1];   /* (a slot from a build with fewer: the rest power-on) */
    for (i = 0; i < n; i++) {
        uint32_t id = RL_ORDER[i], fa = pr_fine_at(id), f = 0;
        if (fa < PS_FINE) f = pr_r16(s + PS_FINE_AT + 3u * fa / 8u) >> (3u * fa & 7u) & 7u;
        pr_knob_in(pr_knob_id(id), s[PS_KNOB + i], f);
    }
    for (i = 0; i < ENG_TYPES && i < s[2]; i++) {      /* (an engine newer than the preset: as at power-on) */
        for (j = 0; j < 4u; j++) { uint8_t v = s[PS_V + 5u * i + j]; vknob[i][j] = v > V_MAX[i][j] ? V_MAX[i][j] : v; }
        edrive[i] = s[PS_V + 5u * i + 4u] > K_MAX[K_DRIVE] ? K_MAX[K_DRIVE] : s[PS_V + 5u * i + 4u];
    }
    for (i = 0; i < 4u; i++) {
        uint8_t top = ln_ms_max(i), d = s[PS_LN + i], m = s[PS_LN + 4u + i];
        ln_div[i] = d < DIVS ? d : (uint8_t)(DIVS - 1); ln_ms[i] = m > top ? top : m;
        {
            uint32_t y = s[PS_LN + 8u + i], r = y >> 4;     /* (LINE A: the ratio + 1 in the upper four bits) */
            ln_sync[i] = (y & 15u) == LS_A && i && r ? LS_A : y != 0;
            ln_ratio[i] = (uint8_t)(r && r <= RATIOS ? r - 1u : RATIO_1);
        }
        ln_rev[i] = s[PS_LN + 12u + i] != 0;
    }
    if (!sw_sync) sw_f16 = 169344000u / (knob[K_TEMPO] + 40u);   /* (a clock followed keeps its tempo) */
    route_shown = knob[K_ROUTE];                        /* (a ROUTE turned to would set the lines' times to its own) */
    for (i = 0; i < MC_SLOTS * 4u; i++) {
        uint32_t k = pr_knob_id(s[PS_MCT + i]);
        int32_t d = (int8_t)s[PS_MCD + i];
        if (k >= K_COUNT || sw_no_macro(k)) continue;
        mc_dest[i / 4u][i & 3u] = (uint8_t)k;
        mc_depth[i / 4u][i & 3u] = (int8_t)(d < -100 ? -100 : d > 100 ? 100 : d);
    }
    q = s + PS_LP;
    for (i = 0; i < LP_MAX; i++) {
        uint32_t r, v;
        for (; bits < 18u; bits += 8u) acc |= (uint32_t)*q++ << bits;
        r = acc & 127u; v = acc >> 11 & 31u;
        lp_len[i] = (uint8_t)((acc >> 7 & 15u) + 1u);
        lp_vel[i] = (uint8_t)((v > 20u ? 20u : v) * 127u / 20u); lp_vox[i] = (uint8_t)(acc >> 16 & 3u);
        lp_root[i] = (uint8_t)(r >= 24u && r <= 96u ? r : 0u);
        acc >>= 18; bits -= 18u;
    }
    for (i = 0; i < 3u; i++) lp_vmask[i] = pr_r16(s + PS_VOX + 2u * i);
    lp_arm = 0; lp_live = 0; lp_skip = 0xFFu; rec_key_at = LP_MAX;
    sw_init_ms = 0;                                     /* (not "INIT" in the corner) */
}
static void pr_unpack_tape(const uint8_t *s)            /* the tape, every value checked (a slot is never trusted) */
{
    uint32_t i, k, n = 0;
    rl_clear();
    for (i = 0; i < RL_REELS; i++) {
        const uint8_t *h = s + PS_REEL + PS_REEL_LEN * i;
        RlReel *r = &rl_reel[i];
        uint32_t len = pr_r16(h), m = h[4];
        r->len = (uint16_t)(len > RL_TICKS ? RL_TICKS : len); r->age = (uint16_t)pr_r16(h + 2);
        r->level = h[5] > 20u ? 20u : h[5]; r->pan = h[6] > 20u ? 20u : h[6];
        r->speed = h[7] < RL_SPEEDS ? h[7] : RL_SPEED0; r->drift = h[8] > 20u ? 20u : h[8];
        r->wear = h[9] > 20u ? 20u : h[9]; r->sound = h[10] < RS_COUNT ? h[10] : RS_PAD; r->flags = h[11] & RLF_ALL;
        for (k = 0; k < m && n < RL_NOTES; k++, n++) {  /* (its notes: read in order, any out of the loop left out) */
            const uint8_t *q = s + PS_NOTE + PS_NOTE_LEN * n;
            uint32_t lo = pr_r32(q), at = lo & 0xFFFu, nl = lo >> 12 & 0xFFFu;
            (void)rl_add(i, at, nl, lo >> 24 & 0x7Fu, (lo >> 31) | (uint32_t)(q[4] & 15u) << 1);
        }
    }
}

/* ---- the sectors ---- */

static uint32_t pr_end(uint32_t which) { return which ? PR_LOG : PR_LOW_END; }   /* the CRC's end */
static int pr_check(const uint8_t *im, uint32_t which)  /* 1: a whole image of that sector */
{
    return pr_r32(im) == PR_MAGIC && im[15] == which && pr_r32(im + 8) == pr_crc(im, pr_end(which));
}
static int pr_read(uint32_t off, uint8_t *im)           /* 1: a whole image there, now in im */
{
    return !st_read(off, im, PR_LEN) && pr_check(im, off == PR_MAIN);
}
static int pr_put(uint32_t off, const uint8_t *im)      /* im into a sector, read back; 1: right */
{
    uint8_t b[128];
    uint32_t tries, i, j;
    for (tries = 0; tries < 2u; tries++) {
        fm1_wdt_feed();
        if (pr_erase(off) || pr_prog(off, im, PR_LEN)) continue;
        for (i = 0; i < PR_LEN; i += sizeof b) {
            if (st_read(off + i, b, sizeof b)) break;
            for (j = 0; j < sizeof b && b[j] == im[i + j]; j++) {}
            if (j < sizeof b) break;
        }
        if (i >= PR_LEN) return 1;
    }
    return 0;
}
static int pr_write(uint8_t *im)                        /* MAIN, verified; 1: it is right */
{
    int ok = pr_put(PR_MAIN, im);
    pr_log_n = 0;
    pr_at = ok ? PR_MAIN : 0u;
    return ok;
}
static void pr_seal_low(uint8_t *im)
{
    pr_w32(im, PR_MAGIC); pr_w32(im + 4, pr_r32(im + 4) + 1u);
    im[12] = im[13] = im[14] = 0; im[15] = 0;
    memset(im + PR_LOW_END, 0xFF, PR_LEN - PR_LOW_END);
    pr_w32(im + 8, pr_crc(im, PR_LOW_END));
}
static void pr_seal(uint8_t *im)                        /* MAIN's header and log, for a write */
{
    uint32_t i;
    pr_w32(im, PR_MAGIC); pr_w32(im + 4, pr_r32(im + 4) + 1u);
    im[12] = pr_start; im[13] = pr_last; im[14] = (uint8_t)(sw_day | sw_pal << 1); im[15] = 1;
    for (i = 0; i < PR_MKN; i++) { im[PR_MO + i] = (uint8_t)(knob[PR_MK[i]] + 1u); pr_mk[i] = knob[PR_MK[i]]; }
    for (i = 0; i < 4u; i++) im[PR_SF + i] = (uint8_t)(knob[K_SF_CRACKLE + i] + 1u);
    memcpy(pr_sf, knob + K_SF_CRACKLE, 4);
    memcpy(im + PR_DH, sw_dev_hash, 4); memcpy(pr_dh, sw_dev_hash, 4);
    memset(im + PR_DH + 4u, 0, PR_SLOT0 - PR_DH - 4u);
    memset(im + PR_LOG, 0xFF, PR_LOG_N);
    pr_w32(im + 8, pr_crc(im, PR_LOG));
}
static void pr_links(uint8_t *im, const uint16_t *key)  /* the FADERS' links into the image */
{
    uint32_t i;
    for (i = 0; i < FD_SLOTS; i++) { im[16u + i] = fd_cc[i]; pr_w16(im + 48u + 2u * i, key[fd_tgt[i] < K_FD_SLOT ? fd_tgt[i] : 0u]); }
}
static uint32_t pr_slot_off(uint32_t slot)              /* where a slot sits in its sector's image */
{
    return slot < PR_LOW_N ? PR_LOW0 + slot * PR_SLOT_LEN : PR_SLOT0 + (slot - PR_LOW_N) * PR_SLOT_LEN;
}
static uint32_t pr_sector(uint32_t slot) { return slot < PR_LOW_N ? PR_LOW : PR_MAIN; }
static int pr_main_new(void)                            /* MAIN written over (or made): the device's settings now, slots kept */
{
    uint8_t *im = cv_work();
    uint16_t key[K_FD_SLOT];
    if (pr_at) { if (!pr_read(pr_at, im)) return 0; }   /* (never over slots that can't be read now) */
    else memset(im, 0, PR_LEN);
    pr_keys(key);
    pr_links(im, key);
    pr_seal(im);
    return pr_write(im);
}
static void pr_note(uint32_t v)                         /* a byte into the log (full: no more till it is cleared) */
{
    uint8_t b = (uint8_t)v;
    if (!pr_at && flash_ok) { (void)pr_main_new(); return; }   /* nothing saved yet: an image without presets, this in it */
    if (!pr_at || pr_log_n >= PR_LOG_N) return;
    (void)pr_prog(pr_at + PR_LOG + pr_log_n, &b, 1u);
    pr_log_n++;
}
static void pr_rec(uint32_t which, uint32_t v)          /* MIDI OUT or a device into the log (no room: kept at the next save) */
{
    if (!pr_at) { pr_note(0x22u + which); return; }      /* (nothing saved yet: pr_note writes the whole image, this in it) */
    if (pr_log_n + 3u > PR_LOG_N) return;
    pr_note(0x22u + which); pr_note(0x70u | (v >> 4 & 15u)); pr_note(0x70u | (v & 15u));
}

/* power-on, before the audio: what the sectors hold. Only read: nothing is written at power-on but a log half full */
static void pr_boot(void)
{
    uint8_t *im = cv_work();                            /* (the screen's canvas, free between two drawings) */
    uint16_t key[K_FD_SLOT];
    int16_t rec[PR_MKN + 4u];                           /* the log's records: the last value of each (-1: none) */
    uint32_t i;
    for (i = 0; i < PR_MKN; i++) pr_mk[i] = knob[PR_MK[i]];   /* (as kept: power-on's, till the sector says otherwise) */
    memcpy(pr_dh, sw_dev_hash, 4);
    if (!flash_ok) return;
    if (pr_read(PR_LOW, im))                            /* slots 1 .. 4, whatever MAIN holds */
        for (i = 0; i < PR_LOW_N; i++) if (im[pr_slot_off(i)] == PS_TAG) pr_used |= 1u << i;
    if (!pr_read(PR_MAIN, im)) return;                  /* nothing saved yet (or torn) */
    pr_at = PR_MAIN;
    for (i = PR_LOW_N; i < PR_SLOTS; i++) if (im[pr_slot_off(i)] == PS_TAG) pr_used |= 1u << i;
    sw_day = im[14] & 1u; sw_pal = (uint8_t)((im[14] >> 1) % DK_PALS);
    pr_start = im[12] != 0; pr_last = im[13] < PR_SLOTS ? im[13] : 0u;
    for (i = 0; i < PR_MKN + 4u; i++) rec[i] = -1;
    for (i = 0; i < PR_LOG_N && im[PR_LOG + i] != 0xFFu; i++) {
        uint32_t v = im[PR_LOG + i];
        if (v >= 0x22u && v < 0x22u + PR_MKN + 4u) {    /* a record: which, then two nibbles */
            if (i + 2u < PR_LOG_N && (im[PR_LOG + i + 1u] & 0xF0u) == 0x70u && (im[PR_LOG + i + 2u] & 0xF0u) == 0x70u)
                rec[v - 0x22u] = (int16_t)((im[PR_LOG + i + 1u] & 15u) << 4 | (im[PR_LOG + i + 2u] & 15u));
            i += 2u;
            continue;
        }
        if (v < PR_SLOTS) pr_last = (uint8_t)v;
        else if ((v & 0xFEu) == 0x10u) pr_start = (uint8_t)(v & 1u);
        else if ((v & 0xFEu) == 0x20u) sw_day = (uint8_t)(v & 1u);
        else if ((v & 0xFCu) == 0x30u) sw_pal = (uint8_t)((v & 3u) % DK_PALS);
        else if (v >= 0x80u) im[PR_SF + ((v - 0x80u) >> 5)] = (uint8_t)((v & 31u) + 1u);   /* SURFACE */
    }
    pr_log_n = i > PR_LOG_N ? PR_LOG_N : i;
    for (i = 0; i < PR_MKN; i++) {
        uint32_t k = PR_MK[i], v = rec[i] >= 0 ? (uint32_t)rec[i] : im[PR_MO + i] ? im[PR_MO + i] - 1u : knob[k];
        knob[k] = (uint8_t)(v > K_MAX[k] ? K_MAX[k] : v);
        pr_mk[i] = knob[k];
    }
    for (i = 0; i < 4u; i++) sw_dev_hash[i] = rec[PR_MKN + i] >= 0 ? (uint8_t)rec[PR_MKN + i] : im[PR_DH + i];
    memcpy(pr_dh, sw_dev_hash, 4);
    for (i = 0; i < 4u; i++)
        if (im[PR_SF + i]) knob[K_SF_CRACKLE + i] = (uint8_t)(im[PR_SF + i] - 1u > K_MAX[K_SF_CRACKLE + i] ? K_MAX[K_SF_CRACKLE + i] : im[PR_SF + i] - 1u);
    memcpy(pr_sf, knob + K_SF_CRACKLE, 4);
    sw_theme();
    pr_keys(key);
    for (i = 0; i < FD_SLOTS; i++) {
        uint32_t k = pr_knob_of(key, pr_r16(im + 48u + 2u * i));
        fd_cc[i] = k < K_COUNT && im[16u + i] < 128u ? im[16u + i] : 0xFFu;
        fd_tgt[i] = (uint8_t)(k < K_COUNT ? k : 0u);
    }
    knob[K_PR_SLOT] = pr_last; knob[K_PR_START] = pr_start;
    pr_wait = pr_start && (pr_used >> pr_last & 1u);    /* loaded at the first frame (the engine is not up yet) */
    if (pr_log_n >= PR_LOG_N / 2u) {                    /* the log half full: written again, it cleared */
        pr_seal(im);
        (void)pr_write(im);
    }
}

static uint8_t pr_pend_s[PR_SLOT_LEN] REC_POOL;         /* a save made while playing (pr_save, below) */
static int32_t pr_pend = -1;                            /* the slot waiting, or -1 */
static int pr_load(uint32_t slot)
{
    uint8_t *im = cv_work();
    uint16_t key[K_FD_SLOT];
    const uint8_t *s = im + pr_slot_off(slot);
    if (slot < PR_SLOTS && pr_pend == (int32_t)slot) s = pr_pend_s;   /* (saved while playing, not yet written) */
    else if (slot >= PR_SLOTS || !pr_read(pr_sector(slot), im) || s[0] != PS_TAG) return 0;
    pr_keys(key);
    pr_unpack(s, key);
    pr_unpack_tape(s);
    if (slot != pr_last) { pr_last = (uint8_t)slot; pr_note(slot); }
    return 1;
}
/* SAVE while the music plays: the erase stops the sound for 0.05 - 0.3 s (the flash can't be read meanwhile), so the
 * slot is packed now, as it sounds now, and written once PLAY has been stopped 1.5 s (Theo: a glitch on each save).
 * One waits at a time: a second slot saved meanwhile writes the first at once. A load of it reads the waiting copy */
static uint32_t pr_quiet_ms;                            /* PLAY stopped at (0: playing) */
static uint32_t pr_playing(void) { return sw_groove || sw_sync; }
static void pr_pack_slot(uint8_t *s) { pr_pack(s); pr_pack_tape(s); }
static int pr_put_slot(uint32_t slot, const uint8_t *packed)   /* the sector with this slot, written now */
{
    uint8_t *im = cv_work();
    if (slot >= PR_LOW_N) {                             /* MAIN: the device's settings with it, the log cleared */
        uint16_t key[K_FD_SLOT];
        if (pr_at) { if (!pr_read(pr_at, im)) return 0; }
        else memset(im, 0, PR_LEN);
        pr_keys(key);
        pr_links(im, key);
        if (packed) memcpy(im + pr_slot_off(slot), packed, PR_SLOT_LEN);
        else pr_pack_slot(im + pr_slot_off(slot));
        pr_seal(im);
        return pr_write(im);
    }
    if (st_read(PR_LOW, im, PR_LEN)) return 0;
    if (!pr_check(im, 0)) memset(im, 0, PR_LEN);        /* (none yet, or torn: its slots are lost already) */
    if (packed) memcpy(im + pr_slot_off(slot), packed, PR_SLOT_LEN);
    else pr_pack_slot(im + pr_slot_off(slot));
    pr_seal_low(im);
    if (!pr_put(PR_LOW, im)) return 0;
    {   /* the FADERS' links are MAIN's: written again only if they changed since (or there is no MAIN yet) */
        uint16_t key[K_FD_SLOT];
        uint8_t now[112];
        if (pr_at && !pr_read(pr_at, im)) return 1;     /* (the slot is safe; MAIN unreadable now: left as it is) */
        pr_keys(key);
        memcpy(now, im, sizeof now);
        pr_links(now, key);
        if (pr_at && !memcmp(now + 16, im + 16, sizeof now - 16u)) return 1;
        (void)pr_main_new();                            /* (the slot is safe either way) */
        return 1;
    }
}
static int pr_save(uint32_t slot)
{
    if (slot >= PR_SLOTS || !flash_ok) return 0;
    if (pr_pend >= 0 && (uint32_t)pr_pend != slot) {    /* another waits: it goes first (the sound stops for it) */
        uint32_t was = (uint32_t)pr_pend;
        pr_pend = -1;
        if (!pr_put_slot(was, pr_pend_s)) return 0;
    }
    pr_last = (uint8_t)slot;
    if (pr_playing()) {                                 /* kept as it sounds now, written on stop */
        pr_pack_slot(pr_pend_s);
        pr_pend = (int32_t)slot;
        pr_used |= 1u << slot;
        return 2;
    }
    pr_pend = -1;
    if (!pr_put_slot(slot, 0)) return 0;
    if (slot < PR_LOW_N) pr_note(slot);                 /* (LAST: MAIN's; a save there wrote it in the header) */
    pr_used |= 1u << slot;
    return 1;
}
static void pr_pend_frame(void)                         /* each frame: a save waiting goes in 1.5 s after a stop */
{
    if (pr_playing()) { pr_quiet_ms = 0; return; }
    if (!pr_quiet_ms) pr_quiet_ms = fm1_ms ? fm1_ms : 1u;
    if (pr_pend >= 0 && fm1_ms - pr_quiet_ms >= 1500u) {
        uint32_t slot = (uint32_t)pr_pend;
        pr_pend = -1;
        if (!pr_put_slot(slot, pr_pend_s)) { pr_msg = PM_FAILED; pr_msg_ms = fm1_ms; }
        else if (slot < PR_LOW_N && slot == pr_last) pr_note(slot);
    }
}

/* ---- the backup (the install page, the simulator; any SysEx tool): F0 7D 'R' 'L' cmd .. F7, 7 bits a byte ----
 * Reel's own header (Soft Wax's is 'S' 'W'), so neither takes the other's file. The page asks, the FM-1 answers, one
 * message at a time; a chunk's number and a count are two bytes, the high seven bits first:
 *   01                  both sectors, please  -> 10 nh nl (n chunks follow; 0: nothing saved yet), then 11 ih il data each
 *   02 ih il data       chunk i of an image to restore  -> 12 ih il
 *   03                  written, if it is whole and sound -> 13 r (0 written; 1 not whole or not sound, nothing written;
 *                       2 the flash refused it, 3 no flash)
 * The image: LOW's PR_LEN bytes, then MAIN's (a sector with nothing saved: zeros). A chunk: 56 bytes of it, packed 7
 * bits a byte, the lowest first (pack7 in the page's fm1ota.js): 64 bytes. A backup file is the restore's own messages
 * (02 .. 02, 03), so any SysEx tool can send it back. Written whole or not at all: each half's CRC checked first (a half
 * of zeros: that sector had nothing, and is emptied); then each sector as a save writes it, verified */
#define PR_BK 56u
#define PR_BK_LEN (2u * PR_LEN)
#define PR_BK_N 138u                                  /* the chunks: PR_BK_LEN in PR_BK's */
_Static_assert(PR_BK_N * PR_BK >= PR_BK_LEN && (PR_BK_N - 1u) * PR_BK < PR_BK_LEN, "PR_BK_N chunks hold the image");
_Static_assert(PR_BK_N < 128u * 128u, "a chunk's number in two bytes");
static uint8_t pr_bk[PR_BK_N * PR_BK] REC_POOL;        /* the image on its way out or in */
static uint8_t pr_bk_got[(PR_BK_N + 7u) / 8u];          /* restore: the chunks in */
static uint32_t pr_bk_out = PR_BK_N;                     /* backup: the next chunk to send (PR_BK_N: none) */
static uint32_t pr_restored;                             /* (the tests) */
static void pr_sx_send(uint32_t cmd, const uint8_t *d, uint32_t n)   /* F0 7D 'R' 'L' cmd d.. F7 */
{
    uint8_t m[80];
    uint32_t i, k = 5;
    m[0] = 0xF0; m[1] = 0x7D; m[2] = 'R'; m[3] = 'L'; m[4] = (uint8_t)cmd;
    for (i = 0; i < n && k < sizeof m - 1u; i++) m[k++] = d[i] & 0x7Fu;
    m[k++] = 0xF7;
    (void)ota_wire_send(m, k);
}
static void pr_chunk_out(uint32_t c)
{
    uint8_t d[2u + 64u];
    uint32_t i, acc = 0, nb = 0, k = 2;
    d[0] = (uint8_t)(c >> 7); d[1] = (uint8_t)(c & 0x7Fu);
    for (i = 0; i < PR_BK; i++) {
        acc |= (uint32_t)pr_bk[c * PR_BK + i] << nb; nb += 8u;
        while (nb >= 7u) { d[k++] = (uint8_t)(acc & 0x7Fu); acc >>= 7; nb -= 7u; }
    }
    if (nb) d[k++] = (uint8_t)(acc & 0x7Fu);
    pr_sx_send(0x11u, d, k);
}
static int pr_half_ok(const uint8_t *h, uint32_t which, uint32_t *full)   /* a restore's half: sound, or all zeros */
{
    uint32_t i;
    *full = pr_r32(h) == PR_MAGIC;
    if (*full) return pr_check(h, which);
    for (i = 0; i < PR_LEN; i++) if (h[i]) return 0;
    return 1;
}
static void pr_sysex(void)                               /* main loop (pr_frame): a message waiting, the backup going out */
{
    uint32_t n = sw_sx_n, i;
    if (n) {
        const uint8_t *m = sw_sx + 3;                    /* (after 7D 'R' 'L') */
        uint32_t cmd = n > 3u ? m[0] : 0u;
        if (cmd == 0x01u) {
            uint8_t r[2] = {0, 0};
            uint32_t low = 0, main = 0;
            pr_bk_out = PR_BK_N;
            memset(pr_bk, 0, sizeof pr_bk);
            if (flash_ok) {
                low = pr_read(PR_LOW, pr_bk);
                if (!low) memset(pr_bk, 0, PR_LEN);
                main = pr_at && pr_read(pr_at, pr_bk + PR_LEN);
                if (!main) memset(pr_bk + PR_LEN, 0, PR_LEN);
            }
            if (low || main) { r[0] = (uint8_t)(PR_BK_N >> 7); r[1] = (uint8_t)(PR_BK_N & 0x7Fu); pr_bk_out = 0; }
            pr_sx_send(0x10u, r, 2);
        } else if (cmd == 0x02u && n == 3u + 3u + 64u && ((uint32_t)m[1] << 7 | m[2]) < PR_BK_N) {
            uint32_t c = (uint32_t)m[1] << 7 | m[2], acc = 0, nb = 0, k = 0;
            if (!c) memset(pr_bk_got, 0, sizeof pr_bk_got);
            pr_bk_out = PR_BK_N;                         /* (a backup going out stops) */
            for (i = 0; i < 64u && k < PR_BK; i++) {
                acc |= (uint32_t)(m[3 + i] & 0x7Fu) << nb; nb += 7u;
                if (nb >= 8u) { pr_bk[c * PR_BK + k++] = (uint8_t)acc; acc >>= 8; nb -= 8u; }
            }
            pr_bk_got[c >> 3] |= (uint8_t)(1u << (c & 7u));
            { uint8_t a[2] = {m[1], m[2]}; pr_sx_send(0x12u, a, 2); }
        } else if (cmd == 0x03u) {
            uint8_t r = flash_ok ? 0u : 3u;
            uint32_t low = 0, main = 0;
            for (i = 0; !r && i < PR_BK_N; i++) if (!(pr_bk_got[i >> 3] >> (i & 7u) & 1u)) r = 1;
            if (!r && (!pr_half_ok(pr_bk, 0, &low) || !pr_half_ok(pr_bk + PR_LEN, 1, &main) || (!low && !main))) r = 1;
            if (!r) {
                if (low ? !pr_put(PR_LOW, pr_bk) : pr_erase(PR_LOW) != 0) r = 2;
                else if (main ? !pr_write(pr_bk + PR_LEN) : pr_erase(PR_MAIN) != 0) r = 2;
                if (!main) { pr_at = 0; pr_log_n = 0; }
                if (!r) { pr_used = 0; pr_boot(); pr_wait = 0; pr_restored++; }   /* (the sound playing stays, the tape too) */
            }
            memset(pr_bk_got, 0, sizeof pr_bk_got);
            pr_sx_send(0x13u, &r, 1);
        }
        RING_PUBLISH();
        sw_sx_n = 0;
    }
    while (pr_bk_out < PR_BK_N && so_w - so_r + 24u <= SXQ) pr_chunk_out(pr_bk_out++);   /* (24 packets a chunk: as there is room, never waiting) */
}

/* the PRESETS page (main loop, before the knobs are read): LOAD and SAVE turned right, POWER ON turned */
static void pr_frame(void)
{
    static uint32_t turn_ms;                            /* (one turn's detents, up to 0.25 s apart, count once) */
    uint32_t now = fm1_ms, slot = knob[K_PR_SLOT], own = slot < PR_SLOTS;   /* (else a built-in sound: sounds.c) */
    if (pr_wait) { pr_wait = 0; (void)pr_load(slot); }  /* POWER ON: LAST */
    pr_pend_frame();
    pr_sysex();
    if (slot != pr_shown) { pr_shown = slot; pr_msg = 0; }
    if (knob[K_PR_LOAD]) {
        uint32_t again = now - turn_ms < 250u;
        knob[K_PR_LOAD] = 0; turn_ms = now;
        if (!again && (!own || (pr_used >> slot & 1u))) {
            if (own) pr_msg = pr_load(slot) ? PM_LOADED : PM_NOLOAD;
            else { snd_load(slot - PR_SLOTS); pr_msg = PM_LOADED; }
            pr_msg_ms = fm1_ms;
            sw_turned = K_PR_LOAD + 1u; sw_turned_ms = fm1_ms;
        }
    }
    if (knob[K_PR_SAVE]) {                              /* "SURE?"; again within 1.5 s: saved */
        uint32_t again = now - turn_ms < 250u;
        knob[K_PR_SAVE] = 0; turn_ms = now;
        if (!again && own) {
            if (pr_msg == PM_SURE && now - pr_msg_ms < 1500u) { int r = pr_save(slot); pr_msg = r == 2 ? PM_LATER : r ? PM_SAVED : PM_FAILED; }
            else pr_msg = PM_SURE;
            pr_msg_ms = fm1_ms;
            sw_turned = K_PR_SAVE + 1u; sw_turned_ms = fm1_ms;
            turn_ms = fm1_ms;
        }
    }
    if (knob[K_PR_START] != pr_start) { pr_start = knob[K_PR_START]; pr_note(0x10u | pr_start); }
    {   /* MIDI OUT: kept once a change has rested 1.5 s (a channel turned through: one record, not sixteen); the
         * devices' numbers at once */
        static uint8_t seen[PR_MKN] = {0xFF, 0xFF, 0xFF, 0xFF};
        uint8_t cur[PR_MKN];
        uint32_t i;
        for (i = 0; i < PR_MKN; i++) cur[i] = knob[PR_MK[i]];
        if (memcmp(seen, cur, PR_MKN)) { memcpy(seen, cur, PR_MKN); pr_mo_ms = fm1_ms; }
        else if (memcmp(pr_mk, seen, PR_MKN) && fm1_ms - pr_mo_ms >= 1500u)
            for (i = 0; i < PR_MKN; i++) if (pr_mk[i] != seen[i]) { pr_mk[i] = seen[i]; pr_rec(i, seen[i]); }
        for (i = 0; i < 4u; i++) if (pr_dh[i] != sw_dev_hash[i]) { pr_dh[i] = sw_dev_hash[i]; pr_rec(PR_MKN + i, sw_dev_hash[i]); }
    }
    {   /* SURFACE: the same, 0x80 + 32 a knob | its value */
        static uint8_t seen[4] = {0xFF, 0xFF, 0xFF, 0xFF};
        uint32_t i;
        if (memcmp(seen, knob + K_SF_CRACKLE, 4)) { memcpy(seen, knob + K_SF_CRACKLE, 4); pr_sf_ms = fm1_ms; }
        else if (memcmp(pr_sf, seen, 4) && fm1_ms - pr_sf_ms >= 1500u)
            for (i = 0; i < 4u; i++) if (pr_sf[i] != seen[i]) { pr_sf[i] = seen[i]; pr_note(0x80u + 32u * i + seen[i]); }
    }
}
