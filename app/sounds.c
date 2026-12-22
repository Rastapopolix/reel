/* SPDX-License-Identifier: GPL-3.0-only
 * Reel: the built-in presets, A .. J after the seven slots on PRESETS. Each is a small piece ready to go: INIT, then the
 * settings that make it, and six reels with their voices. Most have AUTO on, so PLAY starts them; some have their loops
 * wound on already. Only read: they take none of the slots, and SAVE never writes here. UNDO brings back what was there. */
#define SND_END 0xFFu
typedef struct { uint8_t sound, tone, att, rel, pan, echo, rev, wear; int8_t speed; } SndReel;   /* speed: semitones */
typedef struct { uint8_t reel, len; struct { uint8_t at, len, note; } n[6]; } SndLoop;   /* beats; at and len in half beats (note 0: ends) */
typedef struct {
    char name[9];
    uint8_t k[16][2];
    SndReel r[2];                                       /* the voices: reels A, C, E the first, B, D, F the second */
    SndLoop l[2];                                       /* loops already on (len 0: none) */
    uint8_t twin;                                       /* the first loop's twin, onto the next reel: DRIFT (0: none) */
} Sound;
static const Sound SOUNDS[] = {
    {"STILL", {{K_AU_ON, 1}, {K_AU_RATE, 18}, {K_SCALE, SC_PENT_MAJ}, {K_KEY, 5}, {K_TEMPO, 64 - 40}, {K_REVERB, 13}, {K_REV_DECAY, 34}, {SND_END, 0}},
        {{RS_PAD, 7, 16, 16, 10, 6, 13, 5, 0}, {RS_SINE, 9, 14, 16, 10, 8, 14, 5, 0}}},
    {"BELLS", {{K_AU_ON, 1}, {K_AU_RATE, 19}, {K_AU_RANGE, 2}, {K_SCALE, SC_LYDIAN}, {K_KEY, 2}, {K_TEMPO, 70 - 40}, {K_ECHO, 16}, {K_FEEDBACK, 32}, {K_REV_DECAY, 34}, {SND_END, 0}},
        {{RS_BELL, 8, 2, 15, 10, 10, 13, 6, 0}, {RS_PAD, 5, 16, 16, 10, 4, 12, 5, 0}}},
    {"ORGAN", {{K_AU_ON, 1}, {K_AU_RATE, 18}, {K_AU_DENS, 2}, {K_SCALE, SC_DORIAN}, {K_KEY, 9}, {K_TEMPO, 60 - 40}, {K_CHORUS, 8}, {K_REVERB, 14}, {K_REV_DECAY, 36}, {SND_END, 0}},
        {{RS_ORGAN, 8, 13, 12, 10, 4, 14, 4, 0}, {RS_REED, 6, 15, 13, 10, 5, 13, 4, 0}}},
    {"PHASES", {{K_SCALE, SC_DORIAN}, {K_KEY, 4}, {K_TEMPO, 104 - 40}, {K_ECHO, 6}, {K_REVERB, 7}, {K_REV_DECAY, 24}, {SND_END, 0}},
        {{RS_FM, 12, 1, 8, 6, 2, 8, 0, 0}, {RS_FM, 12, 1, 8, 14, 2, 8, 0, 0}},
        {{0, 6, {{0, 1, 64}, {2, 1, 66}, {3, 1, 71}, {5, 1, 73}, {8, 1, 74}, {10, 1, 69}}}}, 3},
    {"RUINS", {{K_AU_ON, 1}, {K_AU_RATE, 18}, {K_AU_DENS, 3}, {K_SCALE, SC_MINOR}, {K_KEY, 0}, {K_TEMPO, 58 - 40}, {K_DK_AGE, 4}, {K_AG_DROP, 13}, {K_AG_WAVER, 13}, {K_MX_REELS, 20}, {K_HISS, 5}, {K_WARP, 9}, {K_REV_DECAY, 34}, {SND_END, 0}},
        {{RS_FILTER, 12, 13, 14, 10, 5, 11, 9, 0}, {RS_PAD, 9, 15, 14, 10, 6, 12, 9, 0}}},
    {"HALF", {{K_AU_ON, 1}, {K_AU_RATE, 18}, {K_AU_RANGE, 2}, {K_SCALE, SC_PENT_MIN}, {K_KEY, 7}, {K_TEMPO, 66 - 40}, {K_DK_SPEED, 5}, {K_WARP, 9}, {K_REVERB, 13}, {K_REV_DECAY, 36}, {SND_END, 0}},
        {{RS_FM, 9, 8, 15, 10, 8, 13, 6, 0}, {RS_FILTER, 8, 15, 15, 10, 6, 12, 6, 0}}},
    {"REEDS", {{K_AU_ON, 1}, {K_AU_RATE, 18}, {K_AU_RANGE, 0}, {K_SCALE, SC_MIXOLYDIAN}, {K_KEY, 2}, {K_TEMPO, 72 - 40}, {K_SW_DEPTH, 9}, {K_SW_RATE, 9}, {K_REV_DECAY, 30}, {SND_END, 0}},
        {{RS_REED, 7, 15, 13, 10, 5, 12, 5, 0}, {RS_ORGAN, 6, 14, 13, 10, 5, 12, 5, 0}}},
    {"HEARTH", {{K_AU_ON, 1}, {K_AU_RATE, 18}, {K_SCALE, SC_MINOR}, {K_KEY, 5}, {K_TEMPO, 84 - 40}, {K_PU_SOUND, RS_FM}, {K_MX_PULSE, 11}, {K_LP_BARS, 1}, {K_EC_TIME, 7}, {K_REV_DECAY, 28}, {SND_END, 0}},
        {{RS_PAD, 7, 15, 14, 10, 5, 12, 6, 0}, {RS_SINE, 9, 13, 14, 10, 8, 12, 6, 0}}},
    {"TIDE", {{K_AU_ON, 1}, {K_AU_RATE, 18}, {K_SCALE, SC_MAJOR}, {K_KEY, 10}, {K_TEMPO, 62 - 40}, {K_SW_DEPTH, 15}, {K_SW_RATE, 7}, {K_SW_DEST, SW_LEVEL}, {K_CHORUS, 9}, {K_REVERB, 13}, {K_REV_DECAY, 36}, {SND_END, 0}},
        {{RS_PAD, 9, 17, 17, 10, 6, 13, 4, 0}, {RS_FILTER, 9, 16, 16, 10, 6, 13, 4, 0}}},
    {"GLASS", {{K_AU_ON, 1}, {K_AU_RATE, 19}, {K_AU_RANGE, 2}, {K_AU_DENS, 0}, {K_SCALE, SC_PENT_MAJ}, {K_KEY, 9}, {K_TEMPO, 76 - 40}, {K_ECHO, 17}, {K_FEEDBACK, 36}, {K_ECHO_TONE, 32}, {K_REV_DECAY, 34}, {SND_END, 0}},
        {{RS_SINE, 11, 4, 14, 10, 12, 13, 5, 0}, {RS_BELL, 9, 1, 14, 10, 11, 13, 5, 0}}},
};
#define SOUNDS_N (sizeof SOUNDS / sizeof SOUNDS[0])
static void snd_load(uint32_t n)                         /* built-in preset n (UNDO: un_load, before this) */
{
    const Sound *s = &SOUNDS[n % SOUNDS_N];
    uint32_t i, j;
    sw_init();
    rl_arm = 0; rl_open_on = 0; lp_arm = 0;
    rl_clear();
    for (i = 0; i < LP_MAX; i++) lp_root[i] = 0;
    for (i = 0; i < 16u && s->k[i][0] != SND_END; i++) knob[s->k[i][0]] = s->k[i][1] > K_MAX[s->k[i][0]] ? K_MAX[s->k[i][0]] : s->k[i][1];
    if (!sw_sync) sw_f16 = 169344000u / (knob[K_TEMPO] + 40u);
    for (i = 0; i < RL_REELS; i++) {
        const SndReel *v = &s->r[i & 1u];
        RlReel *r = &rl_reel[i];
        r->sound = v->sound; r->tone = v->tone; r->att = v->att; r->rel = v->rel; r->pan = v->pan; r->echo = v->echo; r->rev = v->rev; r->wear = v->wear;
        r->speed = (uint8_t)((int)RL_SPEED0 + v->speed);
    }
    for (i = 0; i < 2u; i++) if (s->l[i].len) {
        const SndLoop *l = &s->l[i];
        rl_reel[l->reel].len = (uint16_t)(l->len * RL_TPB);
        for (j = 0; j < 6u && l->n[j].note; j++) (void)rl_add(l->reel, l->n[j].at * (RL_TPB / 2u), l->n[j].len * (RL_TPB / 2u), l->n[j].note, 22u);
    }
    if (s->twin) { uint32_t p = rl_reel[1].pan; rl_twin(0, 1, s->twin); rl_reel[1].pan = (uint8_t)p; }
    if (s->k[6][0] == K_MX_PULSE) for (i = 0; i < 4u; i++) {   /* (HEARTH: a slow pulse, KEY's tonic and fifth) */
        static const uint8_t AT[4] = {0, 6, 16, 26}, IV[4] = {0, 7, 0, 3};
        lp_root[AT[i]] = (uint8_t)(48u + knob[K_KEY] % 12u + IV[i]); lp_len[AT[i]] = 2; lp_vel[AT[i]] = i & 1u ? 70 : 100; lp_chord[AT[i]] = 0;
    }
    knob[K_RL_RING] = 0; st_shown = 999u; rl_seek = 0;   /* (playing: from its start) */
    sw_init_ms = 0;                                      /* (not "INIT" in the corner) */
}
