/* SPDX-License-Identifier: GPL-3.0-only
 * Reel (from Soft Wax): help. OCT+ held and a knob turned: what that knob does, on the label grown over the deck,
 * its value left alone (as Tessera's help card was, ARP held). Wrapped to the disc, large type: about 100 letters fit
 * (tests/help_test.c checks every one). In K_ order; "" where no knob is. */
static const char *const HELP[K_COUNT] = {
    /* DECK */ "Every reel's speed at once, as the deck's: pitch and time. The keys stay as they are.", "Opens or darkens every reel's TONE.", "How much goes into the echoes, from every reel and the keys.", "How loud the reverb is.",
    /* MIX */ "All six reels' level.", "The pulse's level: the short loop under the reels.", "The level of the notes you play.", "How loud the computer's sound is as it comes in over USB.",
    /* MIX A-D */ "How loud reel A plays, whichever reel is at the top.", "How loud reel B plays.", "How loud reel C plays.", "How loud reel D plays.",
    /* MIX E-F */ "How loud reel E plays.", "How loud reel F plays.", "The pulse's level, as on MIX.", "The level of the notes you play, as on MIX.",
    /* REEL */ "How loud the top reel plays.", "Turns that reel's tape past the head. Stopped: picks the place to write. Playing: slips the loop against the others.", "The note at the head. Turned from NONE: a note there. Back to NONE: gone.", "How long the note at the head is held, in 16ths.",
    /* REEL 2 */ "The top reel's speed, as a tape's: pitch and time together. HALF, an octave down and twice as long; DOUBLE, up and half.", "Runs the reel a little fast, up to 1 %, so it slides against the others.", "The top reel's loop, in beats. Its notes stretch or squeeze with it.", "REVERSE: the reel plays backwards, each note swelling in over its RELEASE and stopping short, as a tape turned round.",
    /* REEL 3 */ "Where the reel sits, left to right.", "How much of the reel goes into the echoes. ECHO on DECK turns them all.", "How much of the reel goes into the reverb.", "Moves the reel's notes to 16ths, 8ths or beats as they play. OFF: as you played them.",
    /* REEL ARP */ "Notes held together on the reel play one at a time, at this rate, for as long as they last there.", "The way it goes: UP, DOWN, both, as PLAYED, or RANDOM.", "", "",
    /* VOICE */ "The top reel's sound, and what the keys play.", "How bright it is.", "How slowly each note comes in.", "How long each note takes to fade.",
    /* LAYERS */ "The reel's notes fade one by one: each comes round this many times, quieter and darker, then is gone. OFF: the reel wears.", "ON: REC again closes the loop and goes on recording over it. Once more ends it.", "", "",
    /* WEAR */ "How fast the top reel ages each pass. OFF: it never wears.", "How worn the reel is now. Turn it back and the tape is newer again.", "FROZEN: the reel stops ageing where it is, and no new loop takes its place.", "Makes every reel sound older than it is. Turned back, they are as they were.",
    /* AGEING */ "How much of the top end age takes, on every reel.", "How much the pitch wavers with age.", "How often worn notes go missing or are cut short.", "How much a worn note is heard faintly a beat early.",
    /* SHED */ "How often a note a worn reel drops sticks to another reel, and plays there from then on. OFF: it is only missing for a pass.", "Where it lands. NEXT: the next reel with a loop. ANY: any of them. Never a FROZEN one.", "", "",
    /* SWAY */ "How long one slow sway takes, from two minutes down to two seconds.", "How far it goes. OFF: still.", "What sways: tone, level, pan, the echoes or the pitch.", "How far apart the reels are in it. 0: all together. Full: one after another.",
    /* MEET */ "A bell as two loops come round at the same moment, higher the more of them do. Their rings light either way.", "", "", "",
    /* ECHO */ "The time between echoes, in step with the tempo.", "How much of each echo goes round again. More: they last longer.", "How bright the echoes are. Each repeat gets darker.", "How much the echoes sway in pitch, as a tape echo's.",
    /* SPACE */ "How long the reverb lasts.", "How big the room is.", "How fast the room's top end dies away. More: darker.", "Widens the reels and keys with a slow chorus.",
    /* TAPE */ "The deck's slow pitch sway, on everything: once a bar, still when stopped.", "The deck's fast pitch shake, on everything.", "Tape hiss under everything.", "Drives the whole mix into the tape: warmer and thicker.",
    /* REC */ "The tempo. The reels, the pulse and the echoes follow it.", "How long an empty reel's loop is. ODD: its own. BEATS: as you play, to the next beat. FREE: just as you play.", "How much faster TWIN's copy runs than its reel.", "Where notes land when you record the pulse. A reel has its own, on REEL 3.",
    /* CLICK */ "A beat to play to. REC: only while you record. ON: whenever PLAY runs. It never goes on a reel.", "How loud the click is.", "", "",
    /* AUTO */ "Reel makes loops by itself while PLAY runs, from SCALE and KEY.", "How often a new loop comes, in bars.", "How many notes each new loop has.", "How many octaves they spread over.",
    /* AUTO 2 */ "RANDOM: notes of the scale. WALK: a line, note to note. REPLY: your last phrase, changed.", "How far WALK steps from note to note, and how much REPLY changes. 0: as you played it.", "", "",
    /* PULSE */ "The pulse's sound.", "How long the pulse is.", "Moves the pulse up or down, in semitones.", "Turn right twice to empty the pulse. UNDO brings it back.",
    /* STEPS */ "Picks the place in the pulse to change.", "The note at this place. All the way left: none. A key sets it too.", "How long the note lasts.", "How hard it is played.",
    /* KEYS */ "SCALE: a white key is a note of the scale. NOTES: the note it is. CHORDS: a chord.", "The scale the keys, SCALE chords and AUTO use.", "The note the scale starts on.", "Moves the keys and MIDI notes, in semitones.",
    /* CHORD */ "The chord a key plays. Turned, the keys play chords (KEYS MODE). SCALE builds it from the scale.", "How far apart the chord's notes are.", "Moves the lowest notes up an octave, one per step.", "How many notes are in a SCALE chord.",
    /* USB IN */ "How much of the computer's sound goes into the echoes.", "How much of it goes into the reverb.", "Keeps its lows out of the echoes and the reverb.", "",
    /* DRUMS */ "The family of drum patterns the groove comes from.", "Moves across the map: from the pattern's bones to its fullest.", "Moves up and down the map, through the family's feels.", "How many drum hits play. Low: only the strongest.",
    /* KIT */ "The kick's sound, soft to hard.", "The snare's sound, wood block to snare.", "The hats, from short and high to long and deep.", "The percussion's sound.",
    /* LEVELS */ "The kick's level.", "The snare's level.", "The hats' level.", "The percussion's level.",
    /* SENDS */ "", "How much of the reel's own echo and reverb sends the snare gets.", "The same for the hats.", "The same for the percussion. The kick stays dry.",
    /* VARY */ "The hats spread evenly: how many in a bar. MAP: the pattern's own.", "The percussion spread evenly, the same way.", "Moves the even hits along the bar, a 16th a step.", "Changes the last beat of every fourth bar. More: bigger changes.",
    /* FEEL */ "The kick's pitch: KEY's root, and semitones from there. OFF: as each kick was made.", "How late every other 16th comes.", "", "",
    /* RING */ "Chooses the reel, as ALGORITHM does from any page. The keys play its sound.", "", "", "",
    /* FADERS */ "One of 32 links from a MIDI controller to a setting.", "The CC that moves this link's setting.", "The setting the CC moves.", "The last CC that came in and its value.",
    /* MIDI */ "ON: Reel's clock goes out, with Start and Stop.", "Sends the notes you play and the pulse to every device, or one.", "The channel those notes go out on.", "Sends the reels' notes out on one channel, or each reel on its own: A on the first, F the sixth.",
    /* CROW */ "What crow's first output sends. With no letter it follows the reel at the top; with one, always that reel.", "What crow's second output sends. PITCH is 1 V an octave, C3 at 0 V.", "What crow's third output sends. GATE holds as long as the note; TRIG is a short pulse at each.", "What crow's fourth output sends. ROUND is a pulse each time the reel comes round to its start.",
    /* JF */ "REELS: every reel has a voice of Just Friends, over crow. TOP, or a letter: that reel alone, chords too.", "Moves what Just Friends plays up or down, in semitones.", "How loud Just Friends plays. Reel's own sound is MIX's.", "HELD: a note lasts as long as the reel holds it. PLUCK: Just Friends lets it fall by itself.",
    /* W/ */ "What W/ plays in its synth mode, over crow: every reel, the one at the top, or one. Four voices.", "Moves what W/ plays up or down, in semitones.", "How loud W/ plays. Reel's own sound is MIX's.", "HELD: a note lasts as long as the reel holds it. PLUCK: W/ lets it fall by itself.",
    /* CROW IN */ "What crow's first input moves, 0 to 5 V its whole range. ADD, FREEZE, TWIN and ERASE at 2.5 V.", "What crow's second input moves, the same way.", "", "",
    /* PRESETS */ "Your seven slots, then ten built in. LOADED: the one you last loaded or saved.", "Turn right to load this preset, its reels too. UNDO brings back what you had.", "Turn right twice to save here. While playing, it is written when you stop.", "What switching on brings: the LAST preset, or INIT."};
static const char *const HELP_P[4] = {"Which macro key to set up.", "Which of that key's four knobs to set.",
    "The setting that knob moves.", "How far it moves it, and which way."};
static const char *const HELP_P_NAME[4] = {"KEY", "KNOB", "SETS", "DEPTH"};
static const char HELP_SAVE[] = "REC: TAP TEMPO\nERASE: INIT\nGLO, OCT+: LOOK\nFREEZE: ALL REELS\nSEL: PAGE TIME\nLFO: LIGHTS\nEDIT: SCREEN OFF\nARP: AUTO\nPLAY: BRAKE\nOCT-: UNDO\nMIDI CC: LEARN\nSEQ: USB HOST\nLOOP: TRIM";   /* (two cards: SELECT turns to the second) */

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
            while (n && n + 1u + w > 19u) { l++; n = 0; }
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
 * without the manual). In the keys' order: the four moves, the five macros, the two mutes */
static const char *const KEY_TITLE[11] = {"OP1: ADD", "OP2: FREEZE", "OP3: TWIN", "OP4: ERASE", "OP5: AGE", "OP6: TAPE",
    "PIT: SPACE", "GLO: SPEED", "MONO: DARK", "POLY: MUTE", "LAST: TWINS"};
static const char *const KEY_HELP[11] = {
    "What you just played becomes a loop, as you played it: on the top reel if empty, else a free one. Lit when there is some. With SAVE held: forgotten, for a new take.",
    "The top reel stops ageing, or ages again. With SAVE held: all of them.",
    "The top reel copied onto a free reel, a little fast, so the two drift apart. With SAVE held: the copy runs backwards.",
    "Takes the tape off the top reel. Its sound stays. UNDO brings it back. With SAVE held: INIT, twice: an empty tape.",
    "", "", "", "", "",                                 /* (the macros: written from their settings, help_key) */
    "Every reel falls silent, or comes back. They run on meanwhile.",
    "The twins alone fall silent, or come back, so the phasing drops in and out."};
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
        w = "Let go: back. FREEZE as well: kept. PERFORM sets them.";
        while (*w) t[n++] = *w++;
        t[n] = 0;
        return help_wrap(t) != 0;
    }
    return help_wrap(KEY_HELP[j]) != 0;
}
static int help_knob(uint32_t k)                        /* knob k (page x 4 + 0 .. 3) on the disc */
{
    const char *t = k / 4u == PG_PERFORM ? HELP_P[k & 3u] : HELP[k];
    str_cpy(REC.h_title, k / 4u == PG_PERFORM ? HELP_P_NAME[k & 3u] : sw_knob_name(k), sizeof REC.h_title);
    return help_wrap(t) && t[0];
}
