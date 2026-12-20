/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: help. OCT+ held and a knob turned: what that knob does, on the label grown over the whole record,
 * its value left alone (as Tessera's help card was, ARP held). Wrapped to the disc, large type: about 100 letters fit
 * (tests/help_test.c checks every one). In K_ order; "" where VOICE's or no knob is. */
static const char *const HELP[K_COUNT] = {
    /* DUB */ "How much of each echo goes round again. More: the echoes last longer.", "Darkens each repeat. The filter inside the echoes, not the chord's.", "Makes the echoes ring at ECHO CUTOFF. Sweep the two together.", "Dirt in the echoes. Each repeat gets rougher.",
    /* MIXER */ "The chord stabs' level, their echoes and reverb with them. 16: as ever.", "The drums' level, their sends with them. 16: as ever.", "The bass, off to loud.", "The pad: the chord held under the stabs, off to loud.",
    /* TIME */ "Which echo line, A to D, the other three knobs set.", "This line's echo time. On a held line: how fast its loop plays.", "The line's time follows the tempo, runs free in ms, or follows line A.", "Play this line backwards, hold it as a loop, or BURN the loop so it wears.",
    /* LINES */ "Line A heard or muted. Muted, it runs on in silence.", "Line B heard or muted. Muted, it runs on in silence.", "Line C heard or muted. Muted, it runs on in silence.", "Line D heard or muted. Muted, it runs on in silence.",
    /* ECHO */ "How much of the chord goes into the echoes.", "How the four lines feed each other. It also sets their times.", "The echo filter: low pass, band pass or high pass.", "How time changes sound. RESAMP and TAPE bend the pitch, DIGITAL fades.",
    /* CHORD */ "The sound that plays the chord.", "The chord a white key plays. SCALE builds it on the SCALE page.", "How far apart the chord's notes are.", "Moves the lowest notes up an octave, one per step.",
    /* SCALE */ "The scale that SCALE chords, NOTES keys and ANSWER use.", "The note the scale starts on.", "How many notes are in a SCALE chord.", "Build the chord in thirds, fourths or fifths along the scale.",
    /* KEYS */ "Moves every note up or down, in semitones.", "CHORDS: a key plays a chord. NOTES: the keys you hold are the chord.", "How slowly a sounding chord slides to new notes.", "ON: a new chord cuts the last one off. OFF: they ring together.",
    /* ANSWER */ "A delay for the notes: each stab comes back this far apart, in time. OFF: none.", "How many times each stab comes back.", "Each repeat: the same, up a fifth or a fourth and back, an octave, or drifting.", "How much softer each repeat. At 0 they don't fade.",
    /* PAD */ "The pad down or up, in octaves.", "The pad moved a third, fourth or fifth down or up along SCALE, so it stays in key. 0: as played.", "The pad from dark to open.", "How many notes: 1 the root, 2 root and fifth, up to 4. Fewer: lighter, and kept with drums and bass.",
    /* PAD 2 */ "TONE swept open and back, once each MOVE RATE. 0: still.", "How long one sweep takes: 1 to 8 bars, from the bar line while it plays.", "How slowly the pad fades in and out.", "The pad dips each time the kick hits, and swells back.",
    /* LOAD */ "LOAD TEST: how many reels play on PLAY, each its own length. OFF: none.", "How many notes each reel plays at once.", "The reels' sound: PAD, SINE, FM or FILTER (the dearest).", "How many notes may sound at once. One more takes the quietest.",
    /* BASS */ "GEN: the line made for you. STEPS: your own, on BSTEP.", "How many bars before the bass line repeats.", "ROOT: each chord's. PEDAL: one note. BAR: the bar's first chord, kept.", "The note PEDAL stays on. KEY uses the scale's.",
    /* BASS 2 */ "How far the bass wanders from its home note. At 0 it stays there.", "How many notes the bass plays.", "Where bass notes may fall. Coarser is steadier.", "How long each bass note lasts.",
    /* BASS 3 */ "How much louder the first note of the bar is.", "How slowly one bass note slides to the next.", "The whole bass line down or up an octave.", "The bass from dark to bright.",
    /* BSTEP */ "Turns the record a 16th a click; stopped, the note plays where it rests. A key puts a bass note here; the same key again takes it off.", "The note, from the chord's root. Fully left: none.", "How long the note lasts, in 16ths.", "ACCENT: louder. SLIDE: glides in from the note before.",
    /* VOICE */ "", "", "", "",
    /* FILTER */ "How bright the chord is. The echoes have their own, ECHO CUTOFF.", "Makes the chord ring at CUTOFF.", "How far each stab opens the filter.", "Low pass (two slopes), band pass or high pass.",
    /* DIRT */ "Dirt on the chord itself, before its filter.", "An old sampler's rough, low quality sound.", "", "",
    /* F.ENV */ "How slowly the filter opens.", "How slowly the filter falls back.", "Where the filter stays while the chord is held.", "How slowly the filter closes after the chord.",
    /* SHAPE */ "How slowly the chord fades in.", "How slowly it falls to SUSTAIN.", "How loud it stays while held.", "How long it rings after you let go.",
    /* LFO */ "How fast the LFO moves. Far right, it locks to the bar.", "How much the LFO moves its DEST.", "What the LFO moves. E: something in the echoes.", "Smooth, straight or random steps.",
    /* LFO 2 */ "How fast the second LFO moves. Far right, it locks to the bar.", "How much the second LFO moves its DEST.", "What the second LFO moves. E: something in the echoes.", "Smooth, straight or random steps.",
    /* SPACE */ "How much reverb.", "How long the reverb lasts.", "Widens the sound with a slow shimmer.", "The whole mix through tape: more pushes it warmer and thicker.",
    /* TAPE */ "Slow pitch drift in the echoes.", "Fast pitch shake in the echoes.", "Each repeat loses a little top and a little level.", "Short dips, as on worn tape.",
    /* COLOUR */ "Each repeat gets coarser, like an old sampler.", "Folds the echoes over: hollow and metallic.", "Smears the echoes into a wash.", "How big the spring splash is when THROW TO (SENDS) is SPRING: THROW, and the next snare hit goes into the spring.",
    /* GROOVE */ "The speed, in beats a minute. A MIDI clock overrides it.", "When PLAY stabs the chord. LOOP plays what you recorded.", "Delays every other 16th for a looser feel.", "How long each stab lasts.",
    /* LOOP */ "How many bars the loop has.", "The loop's grid: where a key you record lands, and the loop played on it. 1/16 puts it back as played.", "Moves the loop up or down, in semitones.", "Turn right twice to empty the loop.",
    /* STEPS */ "Turns the record to a place in the loop. Stopped, the place's stab plays where it rests.", "The note at this place. Far left: none. Stopped: heard when you stop turning.", "How long this place's stab lasts.", "How hard this place's stab plays.",
    /* DRUMS */ "The family of drum patterns, or OFF.", "Moves across the map of patterns.", "Moves up and down the map of patterns.", "How many drum hits play.",
    /* KIT */ "The kick's sound, soft to hard.", "The snare's sound, wood block to snare.", "The hats, from short and high to long and deep.", "The percussion's sound.",
    /* MIX */ "How loud the kick is.", "How loud the snare is.", "How loud the hats are.", "How loud the percussion is.",
    /* SENDS */ "What THROW catches: the next stab, the next stab and snare, or the snare.", "How much of the snare goes into the echoes. The kick stays dry.", "How much of the hats go into the echoes.", "How much of the percussion goes into the echoes.",
    /* VARY */ "The hats spread evenly: how many hits a bar. MAP: the map's.", "The percussion spread evenly: how many hits a bar. MAP: the map's.", "Turns the even hits along the bar.", "Every fourth bar, a change at its end: more, the bigger.",
    /* USB IN */ "How much of the computer's sound goes into the echoes.", "How much of the computer's sound goes into the reverb.", "How much of the computer's sound you hear as it is.", "Keeps the computer's low end out of the echoes and reverb.",
    /* FADERS */ "Which of the 32 links the next two knobs set.", "The MIDI CC this link listens to.", "The setting this link moves.", "Shows the last MIDI CC that came in.",
    /* MIDI OUT */ "Sends MIDI clock, start and stop, so other gear follows the tempo.", "Where the stabs go as notes: OFF, every device, or one. Soft Wax plays them too.", "The MIDI channel the stabs' notes go out on.", "The CC the mixer's BASS, PAD and DRUMS levels send to parts that go out. 95: Elektron's track level.",
    /* SURFACE */ "Vinyl crackle: dust and pops, while the record turns.", "Tape hiss under everything, softly.", "A slow pitch sway, once a turn of the record.", "A fast pitch shake, as a worn deck.",
    /* PARTS */ "The bass: Soft Wax's sound, MIDI to a device instead, or both (+).", "The MIDI channel the bass notes go out on.", "The pad: Soft Wax's sound, MIDI to a device instead, or both (+).", "The MIDI channel the pad's notes go out on.",
    /* LANES */ "The drums: Soft Wax's sound, MIDI to a device instead, or both (+).", "GM: one channel, General MIDI's notes. CH n-n+3: kick, snare, hats, perc on four channels, note 60.", "", "",
    /* PRESETS */ "Which of the seven presets LOAD and SAVE use.", "Turn right to load it. What you have now is replaced.", "Turn right twice to save over this preset.", "What comes up at power-on: the last preset, or the built-in sound."};
static const char *const HELP_V[ENG_TYPES][4] = {
    {"The wave: saw, square or triangle.", "How far apart the two oscillators are tuned.", "A note an octave below.",
     "How thin the SQUARE wave is."},
    {"The pitch of the modulator: how bell-like it is.", "How bright the chord is.", "How fast the bright attack falls away.",
     "Feedback: adds an edge, then noise."},
    {"The organ's main bar.", "The bar an octave up.", "The bar an octave and a fifth up.", "The click and ping at the start."},
    {"The shape the sine is bent into.", "How bright each stab starts.", "How fast the brightness falls back.",
     "Thickens it with a second, detuned line."},
    {"What is struck: string, wire, bar or bell.", "How hard and bright the blow is.", "How long it rings.",
     "Where it is struck: the end or the middle."},
    {"The table: vocal, glass, reed, hollow, metal, worn, chord or SID.", "Where in the table each stab starts.",
     "How far each stab moves through the table, with the filter envelope.", "Thickens it with a second, detuned line."}};
static const char *const HELP_P[4] = {"Which macro key to set up.", "Which of that key's four knobs to set.",
    "The setting that knob moves.", "How far it moves it, and which way."};
static const char *const HELP_P_NAME[4] = {"KEY", "KNOB", "SETS", "DEPTH"};
static const char HELP_SAVE[] = "REC: TAP TEMPO\nPURGE: INIT\nOCT-: UNDO\nGLO: THE LOOK\nMIDI CC: LEARN\nHOLD: INSTANT\nPLAY: BRAKE\nSEQ: USB HOST\n"
                                "DICE:\nTHROW: THE TIMES\nREVERSE: SYNTH";   /* (two cards: SELECT turns to the second) */

/* a text over the disc's lines, a card of HELP_LINES at a time: card hp_card shown (past the last: the last). Returns
 * how many cards it takes, 0 if a word is wider than its line. Turning on (the same knob, or SELECT on SAVE's card)
 * moves through the cards; the foot says where: 1/2 > */
static uint32_t hp_card, hp_cards;
static uint32_t help_wrap(const char *s)
{
    static const uint8_t W[HELP_LINES] = {15, 16, 17, 17, 16, 15, 13};
    uint32_t l = 0, n = 0, w, j, c, want;
    for (c = 0; ; c++) {                                /* (twice at most: count the cards, then lay out the one shown) */
        const char *t = s;
        l = 0; n = 0;
        want = c ? (hp_card < hp_cards ? hp_card : hp_cards - 1u) : 0xFFFFFFFFu;
        for (j = 0; j < HELP_LINES; j++) REC.h_line[j][0] = 0;
        while (*t) {
            uint32_t row;
            for (w = 0; t[w] && t[w] != ' ' && t[w] != '\n'; w++) {}
            while (n && n + 1u + w > W[l % HELP_LINES]) { l++; n = 0; }
            row = l % HELP_LINES;
            if (w > W[row]) return 0;
            if (l / HELP_LINES == want) {
                if (n) REC.h_line[row][n] = ' ';
                for (j = 0; j < w; j++) REC.h_line[row][n + (n ? 1u : 0u) + j] = t[j];
                REC.h_line[row][n + (n ? 1u : 0u) + w] = 0;
            }
            n += (n ? 1u : 0u) + w;
            t += w;
            if (*t == '\n') { l++; n = 0; }
            if (*t) t++;
        }
        if (c) break;
        hp_cards = (n ? l : l ? l - 1u : 0u) / HELP_LINES + 1u;
    }
    if (hp_cards > 1u) {                                /* the foot: which card, and that there is more */
        uint32_t at = (hp_card < hp_cards ? hp_card : hp_cards - 1u) + 1u;
        REC.h_foot[0] = (char)(at > 9u ? '9' : '0' + at); REC.h_foot[1] = '/'; REC.h_foot[2] = (char)(hp_cards > 9u ? '9' : '0' + hp_cards);
        REC.h_foot[3] = at < hp_cards ? ' ' : 0; REC.h_foot[4] = '>'; REC.h_foot[5] = 0;
    }
    return hp_cards;
}
/* OCT+ held and a black key pressed: what that key does, under the label printed on the FM-1 (Theo: find a key
 * without the manual). In the keys' order: THROW HOLD REVERSE PURGE, the five macros, DRUMS, BASS */
static const char *const KEY_TITLE[11] = {"OP1: THROW", "OP2: HOLD", "OP3: REVERSE", "OP4: PURGE", "OP5: SPIRAL", "OP6: FILTER",
    "PIT: SPACE", "GLO: DIRT", "MONO: DARK", "POLY: DRUMS", "LAST: BASS"};
static const char *const KEY_HELP[11] = {
    "The next stab goes into the echoes at full send. With SAVE held: DICE, new line times.",
    "Tap: all four lines loop what they have. Tap again: let go. Held, KNOB 1-4: one line each.",
    "All four lines play backwards. Again: forwards. With SAVE held: DICE, a new synth sound.",
    "The echoes fade out and the delay empties. With SAVE held: INIT, the power-on sound.",
    "", "", "", "", "",                                 /* (the macros: written from their settings, help_key) */
    "Mutes the drums, or brings them back.",
    "Mutes the bass, or brings it back."};
static int help_key(uint32_t j)                         /* black key j (0 .. 10) on the disc */
{
    static char t[160];                                 /* a macro's: its four settings, as PERFORM has them now */
    j %= 11u;
    str_cpy(REC.h_title, KEY_TITLE[j], sizeof REC.h_title);
    if (j >= MV_COUNT && j < MV_COUNT + MACROS) {
        uint32_t n = 0, q;
        const char *w = "Held, KNOB 1-4 move ";
        while (*w) t[n++] = *w++;
        for (q = 0; q < 4u; q++) {
            w = sw_knob_name(mc_dest[j - MV_COUNT][q]);
            while (*w && n < sizeof t - 60u) t[n++] = *w++;
            t[n++] = q < 3u ? ',' : '.'; t[n++] = ' ';
        }
        w = "Let go: back. HOLD as well: kept. PERFORM sets them.";
        while (*w) t[n++] = *w++;
        t[n] = 0;
        return help_wrap(t) != 0;
    }
    return help_wrap(KEY_HELP[j]) != 0;
}
static int help_knob(uint32_t k)                        /* knob k (page x 4 + 0 .. 3) on the disc */
{
    const char *t = k / 4u == PG_PERFORM ? HELP_P[k & 3u] : k >= K_V1 && k <= K_V4 ? HELP_V[knob[K_ENGINE]][k - K_V1] : HELP[k];
    str_cpy(REC.h_title, k / 4u == PG_PERFORM ? HELP_P_NAME[k & 3u] : sw_knob_name(k), sizeof REC.h_title);
    return help_wrap(t) && t[0];
}
