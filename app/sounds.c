/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: the built-in sounds, A .. J after the seven slots on PRESETS. Each is INIT (the power-on sound) and then
 * only what makes it: the engine's VOICE four and DRIVE, then (setting, value) pairs, in the knobs' own steps (see
 * sw_apply: CUTOFF and ECHO CUTOFF 2^(k/8), FEEDBACK 2 % a step, times 2^(k/4) ms, TEMPO the BPM - 40). Only read:
 * they take none of the slots, and SAVE never writes here. A sound's ROUTE brings its own line times. */
#define SND_END 0xFFu
typedef struct {
    char name[9];
    uint8_t eng, v[4], drive;
    uint8_t k[34][2];
} Sound;
static const Sound SOUNDS[] = {
    {"DUB STAB", ENG_VA, {W_SAW, 9, 4, 9}, 10, {
        {K_CHORD, CH_M7}, {K_CUTOFF, 25}, {K_RESO, 7}, {K_ENV_AMT, 14}, {K_FDECAY, 22},
        {K_DECAY, 25}, {K_SUSTAIN, 0}, {K_RELEASE, 18},
        {K_FEEDBACK, 32}, {K_ECHO_TONE, 21}, {K_SEND, 30}, {K_ROUTE, DM_MULTI}, {K_CHARACTER, DC_TAPE},
        {K_PATTERN, PAT_SKANK}, {K_TEMPO, 118 - 40}, {K_REVERB, 10}, {SND_END, 0}}},
    {"DEEP", ENG_VA, {W_SAW, 14, 8, 9}, 12, {
        {K_CHORD, CH_M9}, {K_CUTOFF, 15}, {K_RESO, 9}, {K_ENV_AMT, 18}, {K_FDECAY, 26},
        {K_DECAY, 28}, {K_SUSTAIN, 2}, {K_RELEASE, 26}, {K_CHORUS, 10}, {K_GRIT, 3},
        {K_FEEDBACK, 38}, {K_ECHO_TONE, 17}, {K_FB_RESO, 6}, {K_SEND, 34}, {K_ROUTE, DM_CASCADE},
        {K_PATTERN, PAT_SKANK}, {K_TEMPO, 122 - 40}, {K_REVERB, 14}, {K_REV_DECAY, 34}, {SND_END, 0}}},
    {"GLASS", ENG_FM, {4, 12, 22, 2}, 6, {
        {K_CHORD, CH_M11}, {K_CUTOFF, 40}, {K_RESO, 3}, {K_ENV_AMT, 6},
        {K_DECAY, 34}, {K_SUSTAIN, 0}, {K_RELEASE, 30},
        {K_FEEDBACK, 30}, {K_ECHO_TONE, 26}, {K_SEND, 28}, {K_ROUTE, 4}, {K_CHARACTER, DC_TAPE},
        {K_PATTERN, PAT_SPARSE}, {K_TEMPO, 112 - 40}, {K_REVERB, 16}, {K_REV_DECAY, 36}, {SND_END, 0}}},
    {"SKANK", ENG_ORGAN, {8, 6, 2, 5}, 4, {
        {K_CHORD, CH_M7}, {K_CUTOFF, 34}, {K_RESO, 4}, {K_ENV_AMT, 8},
        {K_DECAY, 18}, {K_SUSTAIN, 0}, {K_RELEASE, 12}, {K_GATE, 0},
        {K_FEEDBACK, 24}, {K_ECHO_TONE, 20}, {K_SEND, 24}, {K_ROUTE, 4},
        {K_PATTERN, PAT_SKANK}, {K_TEMPO, 76 - 40}, {K_REVERB, 8},
        {K_DR_BANK, 2}, {K_DR_DENS, 12}, {K_KICK, KK_DUB}, {K_SNARE, SN_RIM},
        {K_BS_LEVEL, 12}, {K_BS_MOVE, 6}, {SND_END, 0}}},
    {"VOCAL", ENG_PHASE, {PD_RESO, 12, 28, 10}, 6, {
        {K_CHORD, CH_M9}, {K_CUTOFF, 30}, {K_RESO, 5}, {K_ENV_AMT, 10},
        {K_ATTACK, 4}, {K_DECAY, 30}, {K_SUSTAIN, 6}, {K_RELEASE, 28},
        {K_LFO_RATE, 6}, {K_LFO_DEPTH, 5}, {K_LFO_DEST, LD_CUTOFF},
        {K_FEEDBACK, 36}, {K_ECHO_TONE, 19}, {K_SEND, 30}, {K_ROUTE, DM_CROSS}, {K_HALO, 8},
        {K_PATTERN, PAT_SPARSE}, {K_TEMPO, 116 - 40}, {K_REVERB, 12}, {SND_END, 0}}},
    {"MALLETS", ENG_RESON, {20, 12, 20, 8}, 2, {
        {K_CHORD, CH_QUARTAL}, {K_CUTOFF, 44}, {K_RESO, 0}, {K_ENV_AMT, 0},
        {K_FEEDBACK, 28}, {K_ECHO_TONE, 24}, {K_SEND, 30}, {K_ROUTE, DM_DUAL},
        {K_PATTERN, PAT_SKANK}, {K_TEMPO, 120 - 40}, {K_REVERB, 12}, {SND_END, 0}}},
    {"WORN", ENG_VA, {W_SQUARE, 8, 6, 12}, 14, {
        {K_CHORD, CH_M7}, {K_CUTOFF, 28}, {K_RESO, 8}, {K_ENV_AMT, 12},
        {K_DECAY, 27}, {K_SUSTAIN, 0}, {K_RELEASE, 20}, {K_GRIT, 6},
        {K_FEEDBACK, 42}, {K_ECHO_TONE, 16}, {K_FB_DRIVE, 12}, {K_SEND, 32}, {K_CHARACTER, DC_TAPE},
        {K_WOBBLE, 16}, {K_FLUTTER, 14}, {K_AGE, 12}, {K_DROPOUT, 6},
        {K_PATTERN, PAT_SKANK}, {K_TEMPO, 108 - 40}, {K_REVERB, 9}, {SND_END, 0}}},
    {"STEPPERS", ENG_VA, {W_SAW, 10, 4, 9}, 10, {
        {K_CHORD, CH_M7}, {K_CUTOFF, 23}, {K_RESO, 8}, {K_ENV_AMT, 14},
        {K_DECAY, 20}, {K_SUSTAIN, 0}, {K_RELEASE, 16},
        {K_FEEDBACK, 30}, {K_ECHO_TONE, 20}, {K_SEND, 28},
        {K_PATTERN, PAT_SKANK}, {K_TEMPO, 124 - 40}, {K_REVERB, 10},
        {K_DR_BANK, 3}, {K_DR_DENS, 13}, {K_KICK, KK_PUNCH}, {K_HATS, 9}, {K_KICK_LVL, 13},
        {K_BS_LEVEL, 10}, {K_BS_MOVE, 8}, {SND_END, 0}}},
    {"WASH", ENG_VA, {W_SAW, 16, 6, 9}, 6, {
        {K_CHORD, CH_SUS2}, {K_CUTOFF, 26}, {K_RESO, 4}, {K_ENV_AMT, 6},
        {K_ATTACK, 18}, {K_DECAY, 32}, {K_SUSTAIN, 14}, {K_RELEASE, 34}, {K_CHORUS, 12},
        {K_FEEDBACK, 36}, {K_ECHO_TONE, 30}, {K_SEND, 30}, {K_SHIMMER, 1}, {K_HALO, 10},
        {K_PATTERN, PAT_SPARSE}, {K_TEMPO, 100 - 40}, {K_REVERB, 18}, {K_REV_DECAY, 40}, {SND_END, 0}}},
    {"ADRIFT", ENG_PHASE, {PD_SAW, 8, 24, 14}, 10, {
        {K_CHORD, CH_M11}, {K_CUTOFF, 29}, {K_RESO, 10}, {K_ENV_AMT, 16},
        {K_DECAY, 28}, {K_SUSTAIN, 0}, {K_RELEASE, 24},
        {K_FEEDBACK, 40}, {K_ECHO_TONE, 18}, {K_FB_RESO, 10}, {K_FB_DRIVE, 12}, {K_SEND, 32}, {K_ROUTE, 5},
        {K_PATTERN, PAT_SPARSE}, {K_TEMPO, 100 - 40}, {K_REVERB, 12}, {SND_END, 0}}},
};
#define SOUNDS_N (sizeof SOUNDS / sizeof SOUNDS[0])
static void sw_init(void);
static void snd_load(uint32_t n)                         /* built-in sound n: INIT, then its own settings */
{
    const Sound *s = &SOUNDS[n % SOUNDS_N];
    uint32_t i;
    sw_init();
    knob[K_ENGINE] = s->eng;
    for (i = 0; i < 4u; i++) vknob[s->eng][i] = s->v[i];
    edrive[s->eng] = s->drive;
    for (i = 0; i < 34u && s->k[i][0] != SND_END; i++) knob[s->k[i][0]] = s->k[i][1] > K_MAX[s->k[i][0]] ? K_MAX[s->k[i][0]] : s->k[i][1];
    sw_init_ms = 0;                                      /* (not "INIT" in the corner) */
}
