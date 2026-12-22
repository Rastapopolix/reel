# Reel user guide

<p align="center"><img src="img/reels.svg" width="240" alt="Reel: six coloured tape spools round a capstan"></p>

Reel is an ambient tape-loop firmware for the M-VAVE FM-1. It has six reels, each a loop of notes of its own
length, turning round one capstan. The lengths share no common measure, so the loops meet in ever-changing
combinations, as Brian Eno's *Music for Airports* was made. The loops wear as they play: they darken, waver, lose
notes and fade, unless you freeze them. Reel can also make loops by itself (AUTO). Under the reels is the chord voice
and four-line delay Reel grew from (Soft Wax's), played from the keys.

This guide is for **v0.1-dev**, the test build. Reel is young, and it changes often. Save what you like as a
[preset](#presets): what you haven't saved is gone when you switch off.

**Which build you have:** test builds are numbered, one up at every change. The number is in the corner of the
power-on screen, on the ABOUT page (the last under GLO) and at the foot of the PRESETS label, for example `BUILD 51`.
The install page shows the newest one's. Give the number when you report something.

> **In short:** press **ARP** for the REEL pages. Turn on AUTO (ARP's fourth page) and press PLAY for a piece that
> plays itself, or arm **REC** on a REEL page and play the white keys to record a loop onto the reel at the top.
> RING (KNOB 1 on REEL) brings a reel to the top. Tap **SAVE** to keep it all.

Contents: [Install](#install) · [First five minutes](#first-five-minutes) · [The deck](#the-deck) ·
[The reels](#the-reels) · [The keys](#the-keys) · [Buttons and knobs](#buttons-and-knobs) · [The pages](#the-pages) ·
[Presets](#presets) · [Performance macros](#performance-macros) · [Loops](#loops) · [MIDI](#midi) · [Tips](#tips) ·
[Back to Tessera](#back-to-tessera)

---

## Install

> **In short:** connect the FM-1 by USB, open the [install page](https://rastapopolix.github.io/reel/install/)
> in Chrome or Edge and press Install.

1. Connect the FM-1 to your computer by USB and switch it on.
2. Open the [install page](https://rastapopolix.github.io/reel/install/) in Chrome or Edge. Allow MIDI when the
   browser asks.
3. Press **INSTALL REEL**. It installs the newest build, which is replaced every time a change goes in. To install a
   file you downloaded (for example [reel.fwsc](https://github.com/Rastapopolix/reel/releases/download/dev/reel.fwsc)),
   pick it under **A file from this computer**. Tessera's
   [web installer](https://rastapopolix.github.io/tessera/webapp/installer/) takes the same file as a local file.
4. The FM-1 restarts into Reel. A reel-to-reel deck winds on for two seconds, then the main screen comes. You can
   play straight away: touch anything and the power-on ends.

<p align="center"><img src="img/screen-boot.png" width="240" alt="The power-on: a reel-to-reel deck with two reels of brown tape, the head with its ERASE, REC and PLAY lamps, two VU meters, REEL"></p>

The FM-1 can take another firmware over USB at any time, from Reel as from Tessera. If an install was cut off, or Reel
doesn't start, hold **OCT-** alone while you switch on. The update mode starts (three short flashes of the key
lights): connect the USB cable and install again.

Your presets stay when you install a newer Reel.

## First five minutes

1. **Let it play itself.** Press **ARP** four times for the AUTO page and turn KNOB 1 to **ON**. Press **PLAY**. A
   loop appears on a reel at once, and another every 20 bars: a note or two from the scale, each reel its own length.
   Turn AUTO RATE (KNOB 2) up for loops to come sooner.
2. **Choose a reel.** Press **ARP** for the REEL page. Turn KNOB 1 (RING): the ring swings round and the reel you
   choose comes to the top, under the head. The others dim while it turns. It changes nothing in the sound.
3. **Shape it.** ARP again for REEL 2: SPEED plays the reel slower and lower or faster and higher, as a tape does;
   DRIFT lets it slide slowly against the others. REEL 3 has its LEVEL and PAN, and the length of its loop.
4. **Record one.** On the REEL page, turn RING to an empty reel (a small spool with no tape) and press **REC**. PLAY
   starts and the reel gets its own length. Play a few white keys: each note goes onto the tape where it is, as long
   as you hold it, and comes round again on the next pass. **REC** again to stop recording.
5. **Let them wear.** REEL 2's WEAR ages a reel each pass: it grows darker and less steady, drops notes, and fades
   away. FREEZE (REEL 3, KNOB 4) keeps it as it is.
6. **Keep it.** Tap **SAVE** for the PRESETS page. Turn KNOB 3 right (`SURE?`), then right again: `SAVED`. A preset
   holds the reels and their notes with the sound.

> **Try this:** two reels with the same note, one with DRIFT. They start together and drift apart, then back
> together many passes later: Steve Reich's phasing, done for you.

## The deck

<p align="center"><img src="img/screen-deck.png" width="240" alt="The main screen: six spools round a capstan, each with a coloured belt round its own roller, white ticks for notes, a counter in the capstan, the page and engine in the corners"></p>

The main screen is a tape deck seen from above: six spools in a ring round one capstan.

| What you see | What it means |
| --- | --- |
| **The pointer** (top) | The head. The reel under it is the one the REEL pages set, and the one REC records onto. |
| **A spool** | A reel. The longer its loop, the bigger the spool. It turns once a pass, so a long loop turns slowly. A small spool with no belt is an empty reel. |
| **Its belt** | Its loop of leader tape, round the spool and its own roller by the capstan, in the reel's colour (in the LEADER palette: A amber, B red-orange, C green, D blue, E cream, F violet). |
| **White ticks** round a spool | Its notes. A note plays as its tick reaches the top of its spool. |
| **Gaps in a belt** | Wear: the tape fraying as the reel ages. Many gaps: it will soon be gone. |
| **A brake** against a spool | That reel is FROZEN: it doesn't age. |
| **The capstan** | The counter (bars played) and the tempo. Each reel's roller lights for a moment as the reel plays a note; the reel at the top has its spoke lit, and a red lamp under it while REC is armed. |
| **Top left** | The page the knobs are on. When the audio's load gets high it shows that instead, for example `91%` over `LOAD` (keep it under 100 %). |
| **Top right** | The chord voice's engine (VA, FM, ORGAN, PHASE, RESON, WAVE) and the delay's route. |
| **Bottom left** | The tempo, upright. |
| **Bottom right** | `PLAY`, `REC` (inverted), `PURGE`, `INIT`, `DICE`, `UNDO` or `REDO`; `USB CLOCK` or `TRS CLOCK` when a MIDI clock is followed. |
| **The knob map** (small, inside each corner) | What the page's four knobs do and where they are, always: knob 1 top left, 2 top right, 3 bottom left, 4 bottom right. Turning one shows the big dials instead for a moment. |

**While you turn a knob**, its page shows for 2.5 seconds: the four knobs in the screen's corners, each a brush
stroke that goes further round as you turn it up (the one you turned has its name inverted), and its page and full
name at the foot (the button's pages as tabs when you change page). The deck keeps turning behind them.

When PLAY stops, every reel winds back to its start, and PLAY starts them all together again.

**BRAKE:** hold SAVE and press PLAY while it runs, and the motor is cut. Over one beat the echoes slow to a
standstill, falling in pitch as a tape echo's do when its motor stops, and are then emptied. Press PLAY during the
brake to catch it.

<p align="center"><img src="img/screen-day.png" width="240" alt="The deck in the DAY look: the spools and belts on paper"></p>

**Day and night, and the palette:** hold **SAVE** and press **GLO** to change the screen's look: NIGHT (on black) or DAY
(on paper). Hold **SAVE** and press **OCT+** for the next palette, the reels' tape colours: LEADER (bright), FADED (soft),
OXIDE (tape browns and greens) or SIGNAL (strong, for bright rooms). Each palette has its own colours for NIGHT and for
DAY, and each reel keeps its place in it: reel 1 is always the yellow one, reel 2 the red one, and so on. The corner names
the look and the palette for a moment. Both are kept at power-off; presets and INIT leave them alone.

## The reels

The reels have **ARP**'s pages: REEL, REEL 2, REEL 3, REC, AUTO, then LOAD. REEL, REEL 2 and REEL 3 always show and set
the reel at the top. Turn RING and they show the next one's. None of their knobs is a setting of its own: they
show the tape, and the tape is what a preset keeps.

### REEL: choose, and write notes

<p align="center"><img src="img/screen-ring.png" width="240" alt="The REEL page while RING turns: the chosen reel swinging to the top, the others dimmed, the dials RING, HEAD, PTCH and NLEN in the corners"></p>

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | RING | Turns the ring the way you turn the knob (left: anticlockwise): the reel you want (A to F) comes to the top, under the head. It never changes the sound. |
| 2 | HEAD | Stopped: winds the top reel's tape past the head, a 16th a click (past its end to its start), to the place you write. Playing: slips that loop a 16th a click against the others (`SLIP`), Reich's phasing by hand. |
| 3 | PITCH | The note at the head. Turned up from NONE it writes a note there, at the last pitch you wrote (C4 at first); then it is that note's pitch. Back to NONE: the note is gone. On an empty reel it first gives the reel its own length (below). |
| 4 | NOTE LENGTH | How long the note at the head is held, in 16ths. |

<p align="center"><img src="img/screen-head.png" width="240" alt="The REEL page stopped: HEAD at 1:10, the reel at the top wound to that place"></p>

**Each reel's own length:** a reel that gets its first note takes its own length in beats, A 13, B 17, C 19, D 23,
E 29 and F 31. They are primes, so no two ever line up, yet they follow the tempo and a MIDI clock. At 70 BPM, 17 beats
is 14.6 seconds and 31 beats 26.6.

### Recording onto a reel

<p align="center"><img src="img/screen-rec.png" width="240" alt="Recording: REC armed onto the reel at the top, its lamp on the capstan"></p>

On REEL, REEL 2 or REEL 3, **REC** arms the reel at the top. Its LED lights, the corner reads `REC` and a lamp shows
on the capstan. If the reel is empty it takes its own length (or, with REC LENGTH on BEATS or FREE, the length you record: [REC](#rec-how-long-a-new-loop-is)), and PLAY starts if it was stopped. Now every white key
you play goes onto the tape where it is at that moment, as you play it, with no grid, held as long as you hold the
key. It comes back on the next pass. Recording onto a reel that has notes adds to them. **REC** again stops
recording (from any page). The keys play the chord voice as ever while you record.

On every other page, REC records into the LOOP as before ([Loops](#loops)).

### REC: how long a new loop is

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | REC LENGTH | What an empty reel's loop becomes when REC records onto it. **ODD**: its own length (A 13 … F 31 beats), as at power-on. **BEATS**: the loop is open while you record; it starts at your first note and ends where you press REC again, rounded up to the next whole beat. **FREE**: the same, just as played. Its spool grows as you record. |
| 2 | TWIN DRIFT | How fast TWIN's copy runs against the reel it copies (0.1 % at power-on; IN STEP: not at all). |

The other two places are free. Both are kept in a preset.

### REEL 2: speed, drift, wear, sound

<p align="center"><img src="img/screen-reel2.png" width="240" alt="The REEL 2 page: SPD, DRFT, WEAR and SND"></p>

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | REEL SPEED | The reel's speed, as a tape's: pitch and time together. HALF is an octave down and twice as long, DOUBLE an octave up and half as long, and the steps between are semitones. AS PLAYED in the middle. A reel at another speed has passes of another length, so it moves against the others. |
| 2 | DRIFT | Runs the reel a little fast, up to 1 %, so it slides slowly against the others. OFF: in step. |
| 3 | WEAR | How fast the reel ages, each pass (below). OFF: it never wears. |
| 4 | REEL SOUND | The voice the reel plays its notes in: **PAD** (two detuned saws, softened), **SINE**, **FM** (a bell or electric piano) or **FILTER** (PAD's saws, each note through its own filter). |

### REEL 3: loop, level, pan, freeze

<p align="center"><img src="img/screen-reel3.png" width="240" alt="The REEL 3 page: LOOP, LVL, PAN and FRZ"></p>

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | LOOP LENGTH | The reel's loop, 1 to 170 beats. Its notes stretch or squeeze with it. On an empty reel: just its length. |
| 2 | REEL LEVEL | How loud the reel plays. |
| 3 | REEL PAN | Where it sits, from L10 to MID to R10. |
| 4 | FREEZE | FROZEN: the reel stops ageing where it is (a brake shows against its spool). |

### Wear

<p align="center"><img src="img/screen-worn.png" width="240" alt="Worn reels: belts frayed into gaps, one spool with a brake"></p>

Each pass, a reel ages by its WEAR: at 100 % it is worn out in about 40 passes, at 5 % in about 800. As it ages, in
this order more and more:

1. **Tone loss:** its notes darken. FM's bell dulls, FILTER's filter closes, PAD's saws soften towards a sine.
2. **Wow and flutter:** each note comes in a little out of tune and wavers as it holds, a slow sway with a faster
   flutter on it, more as it ages.
3. **Dropouts:** notes go missing or are cut short, as oxide flakes off.
4. **Print-through:** past a quarter of its life, a faint ghost of each note sounds a beat early.
5. **Gone:** it fades, and when it is worn out the reel is erased and free again.

On the deck its belt frays into gaps. FREEZE stops the ageing. The age is kept in a preset.

### AUTO: a piece with no hands

<p align="center"><img src="img/screen-auto.png" width="240" alt="The AUTO page: AUTO ON, ARAT EVERY 4, DENS 3 NOTES, ARNG 2 OCTS"></p>

AUTO makes loops by itself while PLAY runs, as *Music for Airports* was made: a note or two each, on lengths that
don't line up. It is off at power-on, and off does nothing.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | AUTO | ON: a loop comes at once, then another every AUTO RATE bars. From any page: hold SAVE and press ARP. |
| 2 | AUTO RATE | How often: every 32 bars, down to every 2. |
| 3 | DENSITY | 1 to 4 notes each new loop. |
| 4 | AUTO RANGE | How many octaves (1 to 3, up from C3) the notes spread over. |

Each new loop goes onto an empty reel, or else replaces the most worn one. It takes the reel's own length, long notes
(2 to 6 beats) on beats from the SCALE page's scale and key, a place in the stereo field, and a little WEAR, so old
loops fade as new ones come. The four settings are kept in a preset.

### LOAD: the voice-load test

ARP's last page plays test reels to see how many notes the FM-1 can hold. REELS (OFF, 1 to 6) writes that many test
reels onto the tape, each its own length, with STACK notes each; SOUND sets their voice; VOICES caps how many notes
sound at once (8 to 48; 32 is a comfortable most). The foot shows the load and the notes sounding. REELS OFF leaves
the tape as it is. Not kept in a preset.

## The keys

> **In short:** white keys play chords (and are recorded onto a reel while REC is armed on a REEL page). The first
> four black keys are the dub moves, the next five are performance macros, the last two the reels' TWIN and FREEZE.

The FM-1's 27 keys run from F to G.

**White keys** play a chord on that root in the chord voice, sounding while you hold the key: with PLAY off, and with
PLAY on while PATTERN (SEQ) is HAND, as at power-on. With PATTERN on LOOP, the key moves the loop. While REC is armed
on a REEL page, each key's note also goes onto the reel at the top ([Recording onto a reel](#recording-onto-a-reel)).
**OCT-** and **OCT+** move the chords an octave down or up as the button comes up, the chord already sounding
included (their LEDs show it). Held, they are modifiers instead: OCT- and a knob is FINE, OCT+ and a knob its help.
OCT- moves the octave only for a quick tap (under 0.4 s), so holding it never drops the octave.

**NOTES mode** (KEYS page, KEYS MODE): the white keys are the SCALE's notes instead, the leftmost F being KEY's tonic.
Hold several together and that is your chord, exactly as you hold it. Up to as many notes as the engine's NOTES allows.

**Black keys**, left to right, with the label printed on the FM-1 over each:

| Key | Printed | Name | What it does |
| --- | --- | --- | --- |
| 1 (F#) | OP1 | **THROW** | The next chord goes into the delay at full send. Lit until it is taken. |
| 2 (G#) | OP2 | **HOLD** | Tap: all four lines loop what they have, forever, and take no new sound. Tap again: all let go, as the key comes up. Keep it down and turn KNOB 1-4 to hold or let go one line at a time; kept down, it opens TIME, to set a held line's SPEED ([Holding lines](#holding-lines)). Lit while any line is held. While PLAY runs (or a clock is followed), HOLD catches and lets go on the next beat, its key blinking while it waits; keep SAVE down to catch or let go at once. |
| 3 (A#) | OP3 | **REVERSE** | All four lines play backwards. Press again to stop. Lit while on. |
| 4 (C#) | OP4 | **PURGE** | The delay fades out and empties. With **SAVE** held: INIT (see below). |
| 5-9 | OP5, OP6, PIT, GLO, MONO | **Macros** | SPIRAL, FILTER, SPACE, DIRT, DARK, in that order. Hold one and turn the knobs ([Performance macros](#performance-macros)). |
| 10 (D#) | POLY | **TWIN** | The reel at the top copied onto a free reel (or the most worn), running a little fast (TWIN DRIFT, on REC), so the two drift apart and back: Reich's phasing. With **SAVE** held: **ADD**, what you just played (the last stretch as long as the reel's own length) becomes a loop, on the reel at the top if it is empty, else on a free one, placed as you played it. Reel always listens, armed or not. |
| 11 (F#) | (none, the last) | **FREEZE** | The reel at the top stops ageing, or ages again. Lit while it is frozen. With **SAVE** held: **ERASE**, the reel at the top emptied. |

## Buttons and knobs

> **In short:** each button opens its own pages. Press it again for its next page. Hold it to see them all and turn any knob to
> pick one. Hold OCT+ and turn a knob to read what that knob does.

### Help on the FM-1

<p align="center"><img src="img/screen-pages.png" width="240" alt="FX held: the label turns dark and lists five of its pages, ECHO to COLOUR, TIME highlighted"> <img src="img/screen-help.png" width="240" alt="OCT+ held and KNOB 1 turned: FEEDBACK, how much of each echo goes round again. More: the echoes last longer."></p>

Nothing you do while holding a page button or OCT+ changes the sound, so it is a safe way to look around.

- **What does this knob do?** Hold **OCT+** and turn the knob. The screen becomes a card that explains it. The
  setting stays as it was. Let go to close it. ALGORITHM and PRESETS have cards too. OCT+ held for help doesn't move
  the octave: a plain tap moves it up as the button comes up.
- **What does this black key do?** Hold **OCT+** and press it. Its card shows, titled with the label printed on the
  key (`OP1: THROW` to `POLY: TWIN`, and `LAST: FREEZE` for the unlabelled one), and the key does nothing: no THROW. A macro key's card names the four settings its knobs move, as PERFORM has them now.
- **What pages are there?** Hold the page's button for a moment. The label turns dark and lists its pages, up to five at once (FX's seven scroll). Turn
  **SELECT** or any knob either way to pick one, and let go. (PERFORM, FADERS and PRESETS have lists of their own on a
  paper label: dark is always the page menu.)
- **What does SAVE do?** Hold it for half a second to see everything it does with the other controls. Turn **SELECT**
  to read on: there are two cards.
- **More than fits:** when a card says `1/2 >` at the foot, there is more. Keep turning the same knob (SELECT on SAVE's
  card) to read on, and back to go back.
- While you turn a knob, its full name shows at the foot of the screen.

A tap on a button you are already on moves to its next page as you let go.

**ABOUT** is the last page under GLO: the build, the audio's load, how many cores are running, and the credits. Turn
KNOB 1 right for a code that opens this manual on your phone, or left for the maker's mark: the herdboy riding the ox
home, playing his flute.

<p align="center"><img src="img/screen-about.png" width="240" alt="ABOUT: Reel, its build, the load, by Theo Dainis, built on Tessera and Melodee, GPL-3.0"> <img src="img/screen-about-code.png" width="240" alt="ABOUT with KNOB 1 turned right: a QR code of the manual"> <img src="img/screen-about-mark.png" width="240" alt="ABOUT with KNOB 1 turned left: the maker's mark, a herdboy riding an ox and playing a flute"></p>

| Control | What it does |
| --- | --- |
| **SELECT** | Steps through the pages of the button you're on (FX's seven, ARP's five ..), stopping at the first and last. It never jumps to another button's pages. |
| **KNOB 1-4** | The four settings of the page that shows. |
| **ALGORITHM** | CHORD, from any page. |
| **PRESETS** | ENGINE, from any page. |
| **MASTER** | Volume. |
| **HOME** | DUB, the riding page (at power-on), then MIXER |
| **FX** | ECHO, TIME, LINES, TAPE, COLOUR, SPACE, SURFACE: the echoes and the whole mix |
| **EDIT** | VOICE, FILTER, DIRT: the chord's own sound |
| **SEL** | CHORD, SCALE, KEYS: the chord voice's notes |
| **ARP** | REEL, REEL 2, REEL 3, REC, AUTO, LOAD: the reels ([The reels](#the-reels)) |
| **ENV** | SHAPE, F.ENV: the chord voice's envelopes |
| **LFO** | LFO, LFO 2: the chord voice's movement |
| **GLO** | PERFORM, FADERS, USB IN, MIDI, ABOUT |
| **SEQ** | GROOVE, LOOP, STEPS: the groove and the loop |
| **PLAY** | The reels and the groove on and off. Lit while they run. |
| **REC** | On a REEL page: arms recording onto the reel at the top ([Recording onto a reel](#recording-onto-a-reel)). Elsewhere: arms loop recording ([Loops](#loops)). |
| **SAVE** (tapped) | The PRESETS page; tapped again, back to the page before ([Presets](#presets)). Lit while it shows. |
| **SAVE** (held) | Press REC: TAP tempo. Press GLO: the other look (NIGHT, DAY). Press OCT+: the next palette. Move a MIDI controller: MIDI LEARN. Press PURGE: INIT. Press OCT-: UNDO. Press THROW or REVERSE: DICE. Press SEQ: [USB HOST](#usb-host) on or off. Press ARP: AUTO on or off. Press POLY: ADD. Press the last key: ERASE. Press PLAY while it runs: BRAKE. |

A button's LED is lit while one of its pages shows. Coming back to a button opens the page it last showed.

- **FINE:** hold **OCT-** and turn KNOB 1-4. Smooth settings (feedback, send, tones, filters, envelope, LFO, drive,
  space, organ drawbars) move in eighths of a step. A plain turn moves whole steps again.
- **TAP:** hold SAVE and press REC in time, a few times. The tempo follows (40-240 BPM). A MIDI clock overrides it.
- **INIT:** hold SAVE and press PURGE. Every setting goes back to the built-in power-on sound. FADERS links, a
  recorded loop, the reels and your saved presets stay.
- **DICE:** hold SAVE and press a black key for a new sound to start from. The corner shows `DICE`, and UNDO takes it
  back, so roll as often as you like.
  - **THROW: the echo times.** Each of the four lines gets a new time, always in time with the tempo: line A a value
    from 1/8 to 1/2 (straight, dotted or triplet), lines B, C and D any division from 1/16 to 1 BAR, or now and then
    a ratio of line A (1:2, 2:3, 3:2, 2:1 or 3:1). The lines come out different from each other. Everything else stays.
  - **REVERSE: the synth.** A new ENGINE with its own VOICE settings and DRIVE, and new FILTER, F.ENV and SHAPE
    settings. Each stays where a stab still sounds: the filter never shuts (LP 24 or LP 12), RESO stays below
    ringing, notes start quickly. CHORD, SCALE, KEY, the delay and its colour, the loop and your presets stay. Each
    roll comes out about as loud as the power-on sound: Reel sets the synth's level to match, and a preset you
    save keeps it. INIT goes back to the usual level.
- **UNDO:** hold SAVE and press OCT-. It takes back the last INIT, DICE, CLEAR of the loop, or
  macro move kept with HOLD, whichever came last, even after more playing. After INIT or DICE, the sound comes back as a
  preset load would bring it (held lines are let go) and the loop stays as it is now; after a CLEAR, the loop or the
  steps come back and the sound stays as it is; after a kept macro, its four settings go back to where they were. Press it again to
  redo. The corner shows `UNDO`, `REDO`, or `NO UNDO` when there is nothing to take back. There is one step only,
  and it is gone at power-off.

## The pages

Each page has four knobs, KNOB 1 to KNOB 4 from left to right.

**The names:** a setting's name says which part it belongs to: **ECHO** for the delay (ECHO SEND, ECHO CUTOFF, ECHO
RESO, ECHO DRIVE, ECHO TYPE), and likewise **REEL**, **AUTO**, **LOAD**, **LFO 2**, **USB**. A name without a part
acts on the chord voice itself (CUTOFF, RESO, DRIVE, ATTACK ..). That holds wherever the name shows: PERFORM's
SETTING, FADERS' SETS, the help cards. **ECHO SEND** is how much of the chord goes into the delay; **FEEDBACK** is how
much of each echo goes round again, so how long they last.

On the screen each setting shows four letters, and no two settings share them: the delay's start with **E** (ECUT,
ERES, EDRV, ESND, ETYP), LFO 2's end in **2** (RAT2, DPT2, DST2, SHP2), AUTO's start with **A** (ARAT, ARNG).

### HOME: DUB (the riding page)

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | FEEDBACK | How much of each echo goes round again: how long the echoes go on. Nothing to do with how much goes in (that is ECHO SEND). With ECHO RESO high, past about 90 % they ring on by themselves. Reel holds such a tail near the groove's level; PURGE ends it. |
| 2 | ECHO CUTOFF | The cutoff of the filter in the delay's loop (its type: ECHO TYPE): each repeat gets darker (or thinner). The chord's own filter is CUTOFF on EDIT. |
| 3 | ECHO RESO | Resonance in the loop. High, the echoes ring at the cutoff. |
| 4 | ECHO DRIVE | Saturation in the loop: each repeat gets dirtier. |

### HOME again: MIXER

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | STAB LEVEL | The chord voice, its echoes and reverb with it. 16: as ever; 0: silent; 20: about +4 dB. FINE turns it in eighths. |

Its other three places are free: the reels' levels are on REEL 3. Kept in a preset.

### FX: ECHO (set and left)

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | ECHO SEND | How much of the chord goes into the delay. What goes in then repeats as FEEDBACK says. |
| 2 | ROUTE | **MULTI**: four parallel taps. **DUAL**: two ping-pong pairs. **CASCADE**: A into B into C into D. **CROSS**: every line feeds all four, a feedback network. **PING**: one ping-pong pair, A left and B right. **ADRIFT**: a ring, the sound into A alone, A feeding B, B feeding C, C feeding D and D back into A, so each echo drifts round the lines and across the stereo field, every hop at its own time. Turning to a route sets the lines' times to its own. |
| 3 | ECHO TYPE | The type of the filter in the delay's loop: LP, BP or HP. |
| 4 | CHARACTER | How a time change sounds. **RESAMP**: the echoes bend in pitch. **TAPE**: the same, darker and saturated. **DIGITAL**: the new time crossfades in. WOBBLE and FLUTTER (FX: TAPE) sway every character; turn them to 0 for steady echoes. |

### FX: TIME

<p align="center"><img src="img/screen-time.png" width="240" alt="The TIME page: a label grown over the deck into a list of the four lines, A 1/8D, B A 2:3 highlighted, C HOLD +7 and D 830MS"></p>

A label grows over the deck and lists all four lines' times. KNOB 1 moves the highlight; the other knobs set that line.
`B A 2:3` is line B at two thirds of A's time, `R` a reversed line, `HOLD +7` a held line and its SPEED (`H+R` when
reversed too; plain `H` or `HR` on DIGITAL). The label covers the deck until the page goes, 2.5 seconds
after the last turn.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | LINE | Which line (A-D) the other three knobs set. Each line keeps its own. |
| 2 | TIME | SYNCED: 1/32 to 1 BAR, with triplets and dotted values. FREE: 20 ms up to about 1.3 s. LINE A: a ratio of line A's time, from `A 1:8` (an eighth of it) through `A 1:1` to `A 8:1` (eight times). A time too long for the line is halved until it fits, shown as `/2`. On a held line with CHARACTER on TAPE or RESAMP, this knob is **SPEED** instead (see below). |
| 3 | SYNC | SYNCED to the tempo, FREE in milliseconds, or (lines B, C and D) **LINE A**: the line follows A's time by a ratio, as on a Samarkanda. Turning to LINE A starts at the ratio nearest the line's present time. Only the time follows A: feedback, level, HOLD and REVERSE stay the line's own. |
| 4 | HOLD/REV | **NORMAL**, **REVERSE** (this line plays backwards), **HOLD** (this line loops what it has), **HOLD+R** (both), **BURN** (held, and worn a little more each pass: see below) or **BURN+R**. |

#### Holding lines

<p align="center"><img src="img/screen-hold.png" width="240" alt="The TIME page with all four lines held, each listed with its speed: A HOLD 0, B HOLD +7, C HOLD -12, D HOLD 0"></p>

Each line can be held on its own, while the others go on taking new sound.

- **Tap HOLD:** with nothing held, all four lines are caught at once. With anything held, all are let go as the key
  comes up.
- **Keep HOLD down and turn KNOB 1-4:** turning right holds that line (A-D), turning left lets it go. If nothing was
  held, turning left first holds all but that line.
- **Keep HOLD down a moment** (a third of a second, or turn a knob with it): the TIME page opens, wherever you were, so
  you see the four lines and which are held. Let go and TIME stays, with LINE on the last line you held or let go, so
  KNOB 2 sets that line's SPEED straight away (KNOB 1 picks another; a page button takes you back). A quick tap stays
  where you are.
- **HOLD/REV** on the TIME page does the same for the line KNOB 1 points at.
- MIDI CCs 24-27 hold lines A-D, CC 21 all four ([MIDI](#midi)).

**SPEED.** On a held line, with CHARACTER (FX: ECHO) on **TAPE** or **RESAMP**, TIME becomes SPEED: the loop plays
faster or slower, and higher or lower (the dial reads SPD), in steps that fit the music: -24, -19, -17, -12, -7, -5, 0, +5, +7, +12, +17,
+19 and +24 semitones (octaves, fifths and fourths). Each line has its own, so four held lines can play one loop at
four pitches. At 0 ST the loop slides back into step with the beat. REVERSE works with it. Letting the line go brings
back its old time and resets its speed. On **DIGITAL**, TIME still sets a held loop's length, with no pitch change.

The join of a held loop is faded over 10 ms, so it doesn't click. A held loop on TAPE or RESAMP keeps its length when
the tempo changes. The HOLD key is lit while any line is held; TIME lists which.

**Held loops go through the feedback path.** You hear a held line through ECHO CUTOFF, ECHO RESO, ECHO DRIVE, ECHO TYPE and
AGE, as you hear its echoes, so a loop sounds the same the moment it is caught. The loop itself isn't changed: sweep
ECHO CUTOFF down over it and back up, and it comes back whole.

**BURN** (HOLD/REV on the TIME page) goes further: each pass, the loop is written back through the feedback path at
the line's FEEDBACK, so it wears like a tape loop played to death. ECHO CUTOFF darkens it a little more every turn,
ECHO DRIVE grinds it, ECHO RESO rings into it, AGE dulls it and DROPOUT punches holes in it. On TAPE it is read through
the wobbling head, so WOBBLE and FLUTTER build up in it too. FEEDBACK sets how much of each pass survives: at 100 % it
lasts and only changes colour, lower and it fades away (BURN's feedback stops at 100 %). There is no undo. SPEED only
changes how it plays back, not what is written. Letting go ends BURN; the next
HOLD is a plain one.

### FX: LINES

| Knob | Setting | What it does |
| --- | --- | --- |
| 1-4 | LINE A-D | Each line heard or muted. A muted line's loop runs on, as on a dub mixer, so you can bring it back in. |

### FX: TAPE

The delay's tape. Each setting changes every echo and, with BURN, every pass of a held loop.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | WOBBLE | Wow: the slow drift of the read heads, so the echoes sway in pitch. Every CHARACTER. |
| 2 | FLUTTER | The quick one, a shake in the pitch. Every CHARACTER. |
| 3 | AGE | Each pass through the feedback path loses a little top and a little level, so later echoes are older and duller. Every CHARACTER. |
| 4 | DROPOUT | Now and then a pass dips for a moment (5-40 ms), as worn tape leaving the head. Up to about three a second. Every CHARACTER. |

WOBBLE and FLUTTER start at 60 %, as TAPE has always sounded; AGE and DROPOUT start at 0.

### FX: COLOUR

Three colours for the feedback path, and a spring. CRUSH, FOLD and HALO go into the delay, so they build up repeat
after repeat; they start off. SPRING sets the size of a spring splash on the snare.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | CRUSH | Fewer bits and a lower sample rate, a little more each pass: from 16 bits at 22 kHz down to 4 bits at about 1.4 kHz. |
| 2 | FOLD | A wavefolder: the echoes are pushed past full and folded back, for a hollow, metallic edge. |
| 3 | HALO | Two diffusers in each line: the repeats smear into a wash. (A BURN loop is written without it, but heard through it.) |
| 4 | SPRING | How big the spring splash is: set **THROW TO** (SENDS, under ARP) to **SPRING**, press THROW, and the next snare hit goes into a small spring tank, coming back with a spring's chirp and drip (and a little into the reverb). One press, one hit: the hits after it stay dry. It rings a little longer than REVERB DECAY (1.25 times, 1 to 8 s). **14** at power-on; **0**: no splash. FINE for small steps. |

### FX: SPACE

The whole mix's finish: the reverb, the chorus and the tape at the very end.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | REVERB | How much reverb. |
| 2 | REVERB DECAY | How long it lasts: **500 MS** to **8.0 S**, each click about 7 % longer. |
| 3 | CHORUS | Stereo chorus. |
| 4 | SATURATE | The whole mix through tape at the very end, before the limiter: 50 % at power-on; more is warmer and thicker, less is cleaner. |

### SEL: CHORD

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | ENGINE | **VA**: two detuned oscillators with a sub. **FM**: an electric-piano-like stab. **ORGAN**: three drawbars with percussion. **PHASE**: hollow, glassy stabs by phase distortion. **RESON**: struck strings, bars and bells that ring. **WAVE**: a wavetable, each stab moving through it. Also on PRESETS. |
| 2 | CHORD | M7, M9, M11, SUS2, SUS4, QUARTAL, MAJ7, ADD9, or **SCALE** (built from the SCALE page). Also on ALGORITHM. |
| 3 | SPREAD | CLOSE, DROP 2, OPEN or WIDE (over three octaves). |
| 4 | INVERSION | The lowest notes go up an octave, one per step. |

Turning any chord setting while a chord sounds slides its notes to the new ones in about 30 ms. The echoes keep the
old notes.

### SEL again: SCALE

These build the chord from a scale. Turning any of them sets CHORD to **SCALE**, so you hear it at once; ALGORITHM takes you
back to the other chords.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | SCALE | MINOR, DORIAN, PHRYGIAN, MAJOR, MIXOLYDIAN, LYDIAN, HARMONIC MINOR, PENTATONIC MINOR, PENTATONIC MAJOR. |
| 2 | KEY | The scale's key, C to B. |
| 3 | NOTES | How many notes in the chord: up to 7 on VA, 6 on FM, PHASE, RESON and WAVE, 8 on ORGAN. |
| 4 | STACK | Stacked in 3RDS, 4THS or 5THS along the scale. |

### SEL again: KEYS

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | TRANSPOSE | Every note, -12 to +12 semitones: the keys, the LOOP, the groove and MIDI notes in (the reels keep their own notes). The chord already sounding glides to it. |
| 2 | KEYS MODE | CHORDS: a white key is a chord's root, built by the CHORD and SCALE pages. NOTES: the white keys are the scale's notes and the keys you hold are the chord (see The keys). |
| 3 | GLIDE | How fast a sounding chord moves to new notes (TRANSPOSE, OCT-/OCT+, SCALE, KEY, CHORD...): 5 ms to 320 ms. |
| 4 | CHOKE | ON: a new stab fades out the last chord's tails at once. OFF: they ring on under it as RELEASE sets. OFF uses more voices: when the FM-1 runs short of time, the oldest fading notes go first. |

### EDIT: VOICE

The four knobs belong to the engine. Each engine keeps its own settings, and its own DRIVE.

| Engine | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| VA | WAVE (saw, square, triangle) | DETUNE | SUB | PW (pulse width) |
| FM | RATIO | INDEX | I DECAY (the tine's attack) | FM FB |
| ORGAN | 8' | 4' | 2 2/3' | PERC |
| PHASE | WAVE (saw, square, pulse, double, reso, reso 2) | BEND (how bright each stab starts) | B DECAY (how fast it falls back) | DETUNE |
| RESON | MATERIAL (string, wire, bar, bell, and anything between) | BRIGHT (how hard and bright the blow) | RING (0.2 to 12 seconds) | STRIKE (from the end to the middle) |
| WAVE | TABLE (vocal, glass, reed, hollow, metal, worn, chord, SID) | POSITION (where each stab starts) | MOTION (how far it moves on) | DETUNE |

PHASE is phase distortion: it starts from a sine and bends it into brighter shapes, so each stab opens and closes without
the filter. RESO and RESO 2 whistle like a resonant filter being swept. LFO DEST INDEX or PW moves the bend.

RESON strikes a chord of strings, bars or bells and lets them ring. It rings by itself, held or not, so on SHAPE only
ATTACK acts on it; DECAY, SUSTAIN and RELEASE show `-`. The filter closes over the ring at first: turn CUTOFF up to hear the
metal. MATERIAL can be turned while it rings, and LFO DEST INDEX or PW moves it. The next chord damps the last one; its
echoes go on.

WAVE plays through a table of eight cycles. POSITION picks where each stab starts and MOTION how far the filter envelope
carries it on (FILTER's ATTACK and DECAY set how fast), so a stab can open from one sound into another. With either LFO
on INDEX (shown `WT POS` on WAVE), the position moves slowly by itself. The tables: VOCAL (vowels from oo to ee),
GLASS (far apart partials climbing), REED (hollow, then brighter), HOLLOW (a square thinning to a pulse), METAL (a ring
modulator's comb), WORN (a soft saw, darker and worn along), CHORD (a minor 7th in the harmonics) and SID (the C64
chip's waves and their mixes). They are made from sums of harmonics, with no samples.

### EDIT: FILTER

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | CUTOFF | The chord's filter. |
| 2 | RESO | Its resonance. |
| 3 | ENV AMOUNT | How far the filter envelope (F.ENV, on ENV) opens it, in octaves. |
| 4 | FILTER TYPE | LP 24, LP 12, BP or HP. |

### EDIT again: DIRT

The chord's own dirt (the echoes have theirs: ECHO DRIVE). The DIRT macro moves both of these. (KNOBS 3 and 4 are free.)

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | DRIVE | Saturation before the filter, for weight. Each engine keeps its own. |
| 2 | GRIT | An old sampler's lower rate and fewer bits, on the chord. |

### ENV: SHAPE

ATTACK, DECAY, SUSTAIN and RELEASE of the chord.

### ENV again: F.ENV

The filter's own envelope. ENV AMOUNT on FILTER sets how far it opens the filter. At power-on it is a quick pluck:
1 ms, about 90 ms, nothing held, about 75 ms.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | F ATTACK | How fast the filter opens, 1 ms to 4 s. Slow it for swells. |
| 2 | F DECAY | How fast it falls back to F SUSTAIN. |
| 3 | F SUSTAIN | Where it stays while the chord is held. |
| 4 | F RELEASE | How fast it closes after the chord ends. |

### LFO: LFO

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | LFO RATE | 0.05 Hz to 12.8 Hz, then on into synced values: 1/16 to 8 BARS, locked to the bar. |
| 2 | LFO DEPTH | How much. |
| 3 | LFO DEST | The synth's CUTOFF, PITCH, PAN, AMP, PW or INDEX; or the echoes: **E SEND** (ECHO SEND), **E FDBK** (FEEDBACK, never past its knob's top), **E CUT** (ECHO CUTOFF, +-2 octaves), **E RESO** (ECHO RESO); **REVERB** (its level); **RESO** (the synth filter's); **ATTACK** and **RELEASE** (the amp envelope's times, a quarter to four times as long at full depth: stabs that swell in and out, or tails that breathe); **ENV AMT** (the filter envelope's amount, +-2.5 octaves at full depth, so the stabs' filter snap opens and closes with the bar; it moves even from ENV AMT 0). Synced to bars, the echo ones make slow throws and sweeps by themselves. |
| 4 | LFO SHAPE | SINE (power-on, as it always was), TRI or S+H (sample and hold). |

### LFO again: LFO 2

A second LFO, for example the cutoff on LFO and the pan here. Two LFOs on the same destination add up.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | LFO 2 RATE | As LFO RATE: free, then synced to the bar. |
| 2 | LFO 2 DEPTH | How much (0 at power-on). |
| 3 | LFO 2 DEST | The same list as LFO DEST (PAN at power-on). Both LFOs on one destination add up. |
| 4 | LFO 2 SHAPE | SINE, TRI or S+H (sample and hold). |

### FX: SURFACE

Noise and movement under everything: vinyl crackle and tape hiss, recorded from real records and tape, and the deck's own pitch movement, over the whole mix
after the echoes and the reverb. SURFACE belongs to the FM-1, not to a sound: presets and INIT leave it, and it is
kept at power-off once it has been left alone for a moment.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | CRACKLE | Vinyl crackle: real records' dust and pops, from three recordings, never the same stretch twice. It plays while PLAY runs, fades as it stops, and is silent when stopped. Off at power-on. |
| 2 | HISS | Tape hiss, from a recording, softly under everything. Off at power-on. |
| 3 | WARP | A slow pitch sway, as a stretched tape: once a bar with PLAY, slowing as it stops and still when stopped (40 % at power-on). |
| 4 | JITTER | A fast pitch shake, as a worn deck's flutter (30 % at power-on). TAPE's WOBBLE and FLUTTER do the same to the echoes alone. |

### SEQ: GROOVE

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | TEMPO | 40-240 BPM (not while a MIDI clock is followed). The reels follow it. |
| 2 | PATTERN | What PLAY does with the chord voice: **HAND** (nothing of its own: each key or MIDI chord you play sounds, held as you hold it; at power-on) or **LOOP** (the loop you record with REC or write on STEPS, [Loops](#loops)). |
| 3 | SWING | 50 % to 74 % (the LOOP's). |

SEQ's other pages, LOOP and STEPS, are under [Loops](#loops).

### GLO: PERFORM, FADERS, USB IN and MIDI out

PERFORM sets the macros ([Performance macros](#performance-macros)). FADERS links a MIDI controller ([MIDI](#midi)).
MIDI (GLO a fourth time) sends Reel's clock and chords to other gear: see [MIDI out](#midi-out).

**USB IN** (GLO a third time) puts a computer's audio into the dub. Connected over USB, the FM-1 shows up as a sound
device: play into **Reel In** (a drum loop, a vocal, a whole track) and it goes through the four lines and the
reverb as the stab does. The computer can also record Reel from **Reel Out**.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | USB SEND | How much goes into the echoes (50 % at power-on). |
| 2 | USB REVERB | How much goes into the reverb. |
| 3 | USB DRY | How much you hear as it comes in (100 % at power-on). At 0, only its echoes. |
| 4 | USB LOW CUT | Keeps the lows out of the echoes and the reverb: OFF, then 31 Hz up to 1.6 kHz. The dry sound keeps them. |

## Presets

<p align="center"><img src="img/screen-presets.png" width="240" alt="The PRESETS page: SLOT, LOAD, SAVE and BOOT in the corners, the list on a label over the deck"></p>

> **In short:** tap SAVE. KNOB 1 picks a slot, KNOB 2 loads, KNOB 3 saves. After slot 7 come ten built-in sounds to start from.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | PRESET | 1 to 7, your own slots: the label lists them, each `USED` or `EMPTY`. Then **A to J**, the built-in sounds (below). |
| 2 | LOAD | Turn right: the slot's preset comes in (`LOADED`). |
| 3 | SAVE | Turn right: `SURE?`. Turn right again within 1.5 s: `SAVED`. It replaces what the slot held. On a built-in sound it reads `LOCKED`: pick a slot of your own to keep a change. While PLAY runs it reads `ON STOP`: the sound is kept as it is at that moment and written to the FM-1's memory 1.5 s after you stop, because writing stops the sound for a moment. It loads straight away meanwhile; switch off before stopping and that save is lost. |
| 4 | POWER ON | **LAST**: the preset you last loaded or saved comes up at power-on. **INIT**: the built-in sound does. |

- **The built-in sounds:** A DUB STAB (the classic, on TAPE), B DEEP (m9, darker, CASCADE), C GLASS (FM, the PING
  route), D SKANK (ORGAN), E VOCAL (PHASE, a slow filter sway), F MALLETS (RESON in 4ths),
  G WORN (old tape: WOBBLE, AGE, DROPOUT), H STEPPERS (VA, techno chords), I WASH (slow, HALO),
  J ADRIFT (the ADRIFT route, a resonant loop). Each starts from INIT, so the pages a sound doesn't use are as at
  power-on. They take none of your slots and can't be overwritten; change one and save it to 1 to 7.
- **What a preset holds:** every page's settings, the tempo, each engine's VOICE knobs, the delay lines' times and
  SYNC (with a LINE A ratio), the macros and the loop, and the tape: the six reels, each with its length, settings and notes (88 notes in all, shared
  between the reels as they need). Which lines are held, and their SPEED, aren't kept. Loading a preset replaces the loop
  and the reels you have now.
- **FADERS links** are shared by all seven presets. They are stored whenever you save one, so after changing links, save
  a preset to keep them.
- **Back them up:** the [install page](https://rastapopolix.github.io/reel/install/)'s BACK UP PRESETS saves all seven presets and the FADERS links to a `.syx` file. RESTORE puts a file back, and the simulator's LOAD PRESETS takes the same file. The FM-1 keeps presets 1-4 in one place
  and 5-7 (with the FADERS links) in another, one copy each, so a power cut during a save can lose the presets kept
  beside it: keep a copy. A Reel backup doesn't restore onto Reel, nor Reel's onto Reel.
- **While you play:** a load is made to leave the sound running. A save stops it for a moment, so save between songs.
- **Safety:** each save is checked after it is written. Don't switch off during a save: a power cut in that moment can lose presets 1-4 or 5-7, whichever half the save
  was in (the other half, and the FM-1, are fine).
- While a MIDI clock is followed, the clock's tempo wins over the preset's.
- **Older builds:** Reel's presets have their own format and place in memory since 2026-12-22 (the reels' notes in
  them). Presets saved by Reel builds before that, and Reel's, don't load here, and builds before it don't see these.

## Performance macros

> **In short:** hold black key 5-9 (printed OP5, OP6, PIT, GLO, MONO) and turn KNOB 1-4. Each knob pushes a setting. Let go and it glides back; press HOLD first to keep it.

Each macro moves four settings at once, by up to its own depth. Let go of the key and everything glides back in
about 0.2 seconds. Hold two macro keys and their moves add.

| Key | Macro | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- | --- |
| 5 (OP5) | SPIRAL | FEEDBACK up | ECHO CUTOFF down | ECHO SEND up | ECHO RESO up |
| 6 (OP6) | FILTER | CUTOFF | RESO | ENV AMOUNT | LFO DEPTH |
| 7 (PIT) | SPACE | REVERB | REVERB DECAY | CHORUS | ECHO SEND |
| 8 (GLO) | DIRT | DRIVE | GRIT | ECHO DRIVE | ECHO RESO |
| 9 (MONO) | DARK | CUTOFF down | ECHO CUTOFF down | RELEASE up | REVERB up |

**Keep a move:** while a macro key is held, press **HOLD** (OP2): the foot says `HOLD: KEEP` as a reminder, then `KEPT`. When you let go, its moves stay as the knobs' new values. Without it, everything glides back, so a move you didn't mean costs nothing. Kept one you regret? UNDO (hold SAVE, press OCT-) puts the four settings back.

<p align="center"><img src="img/screen-perform.png" width="240" alt="The PERFORM page: a label over the deck, with the macro DARK's four moves listed on it"></p>

**Change a macro:** open **PERFORM** (GLO). A label grows over the deck and lists the macro's four moves. KNOB 1 picks the
key, KNOB 2 which of its four knobs (marked on the label), KNOB 3 the setting it moves, KNOB 4 its depth (-100 % to
+100 %). FADERS and PRESETS list their slots on the label in the same way.

> **Try this:** hold SPIRAL and turn KNOB 1 all the way while the groove plays, then let go. The echoes run away
> and come back.

## Loops

<p align="center"><img src="img/screen-loop-rec.png" width="240" alt="Recording a loop: the loop wheel over the deck, amber notches where it stabs, the roots C, G and F beside them, REC inverted in the corner"></p>

> **In short:** press REC, play roots in time, press REC again. PATTERN LOOP plays it back: a short rhythmic loop of
> the chord voice under the long reels.

On LOOP and STEPS the screen is the **loop wheel**: the bar on a dark disc over the deck, turning once a bar under the
head. Its 16 places are round the rim, with an amber notch where the loop stabs and the root's letter where it changes.

1. Press **REC** (its LED lights). PATTERN goes to LOOP, PLAY starts and the LOOP page shows.
2. Play white keys in time. Each root is heard and cut into the loop on the nearest QUANTISE place, as long as you
   hold it. The hits show as amber notches on the wheel.
3. Press **REC** again to stop recording. The loop plays on.

A key played over a playing loop moves the whole loop to that root.

**In NOTES mode** (KEYS page, KEYS MODE) the loop records each hand you play as well as its lowest note: played back, every
place sounds with the voicing it was recorded with, and LOOP SHIFT moves the voicing too. A loop keeps up to three
voicings; a fourth replaces the one used least. Playing over a running loop (not recording) changes the voicing only
until the next place that has its own. Places recorded in CHORDS mode keep the held voicing. A key on the STEPS page
gives that place the hand's voicing too.

**SEQ: LOOP**

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | BARS | 1, 2 or 4 bars. |
| 2 | QUANTISE | 1/16, 1/8 or 1/4: where a recorded key lands, and the grid the loop plays on. Turned after recording, it moves the loop: each place on the grid plays the note nearest it (two together: the nearer, then the earlier). The notes are kept where you played them, so back at 1/16 the loop is as you played it. |
| 3 | LOOP SHIFT | Moves the loop -12 to +12 semitones (KEYS' TRANSPOSE moves every note, the loop too). |
| 4 | CLEAR | Turn right: `SURE?`. Turn right again within 1.5 s: cleared. UNDO (hold SAVE, press OCT-) brings it back. |

<p align="center"><img src="img/screen-steps.png" width="240" alt="The STEPS page: the loop wheel stopped with one place boxed under the head and its length as dots along the edge"></p>

**SEQ: STEPS** edits the loop a place at a time, as you played it (not moved by QUANTISE). Stopped, the wheel stops
with the place under the head, boxed. With PLAY on it turns with the loop, the bar playing's places going round; turn a
knob or press a key and it stops at PLACE for 2 seconds, so you see the place you're changing, then turns on.
Turning PLACE stopped, the head ticks over each place it passes, and where it comes to rest the place's stab plays
briefly. A quick turn plays only where it stops.

Placing a stab here sets PATTERN (GROOVE) to LOOP, so PLAY plays what you placed.

The place's start is under the head. A stab sounds as its notch reaches the head. The line across the edge is where
the bar starts; the place's length shows as amber dots along the edge.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | PLACE | Turns the wheel a 16th a click. It goes round: past the loop's last place to 1:1, and back. The line across the edge marks where the bar starts: under the head at 1:1. |
| 2 | ROOT | The place's root. Turn fully left for none. A white key sets it too. Stopped, the chord plays when you stop turning, so you hear the new pitch. |
| 3 | LENGTH | How long the stab lasts. |
| 4 | VELOCITY | How hard. |

## MIDI

> **In short:** Reel follows a MIDI clock, plays MIDI notes as chords, and takes CCs, over USB or the TRS MIDI
> input. It can also lead: MIDI OUT sends its clock and chords to the computer, or to up to four devices on a hub.

The FM-1's USB port is a USB device here: plug it into a computer. Other gear (a 16n, a keyboard, a sequencer) goes
into the **TRS MIDI input**.

- **Clock:** Reel follows a MIDI clock's tempo. Start plays from the top, Continue from where it is, Stop stops,
  and Song Position is followed. The reels move a tick (1/24 beat) with each of the clock's pulses, so they stay in
  step with it however long they run, and a reel's SPEED and DRIFT move against it by their exact ratios. Start puts
  every reel at its start; Song Position puts each where it would be by then. The corner shows `USB CLOCK` or `TRS CLOCK`.
- **Notes**, any channel: a chord you play sounds in the chord voice, and its lowest note is the root. With PLAY on and a pattern other
  than HAND, the notes set the groove's root instead, as the keys do.
- **Fixed CCs**, any channel:

| CC | Setting | CC | Setting |
| --- | --- | --- | --- |
| 12 | FEEDBACK | 71 | RESO |
| 13 | ECHO SEND | 72 | RELEASE |
| 14 | ECHO CUTOFF | 73 | ATTACK |
| 15 | ROUTE | 74 | CUTOFF |
| 16 | CHORD | 75 | DECAY |
| 17 | ENGINE | 76 | LFO RATE |
| 18 | SPREAD | 77 | LFO DEPTH |
| 19 | INVERSION | 91 | REVERB |
| 20 | THROW (64 and up; what it catches: SENDS) | 93 | CHORUS |
| 21 | HOLD, all four lines (on at 64 and up) | 94 | DRIVE |
| 22 | REVERSE (on at 64 and up) | 95 | GRIT |
| 23 | PURGE (64 and up) | 123 | all notes off |
| 24-27 | HOLD line A, B, C or D (on at 64 and up) | 28, 29 | (free) |

**FADERS** (GLO, pressed twice) has 32 slots, each linking a CC to a setting. At power-on, CCs 32-47 (a 16n's
faders) are on FEEDBACK, ECHO SEND, ECHO CUTOFF, ECHO RESO, ECHO DRIVE, CUTOFF, RESO, ENV AMOUNT, DRIVE, GRIT, ATTACK, RELEASE,
LFO DEPTH, REVERB, CHORUS and SWING. KNOB 1 picks the slot, KNOB 2 its CC, KNOB 3 the setting. IN shows the last CC
received. A FADERS link wins over a fixed CC.

**MIDI LEARN:** turn the knob you want, then hold **SAVE** and move the controller. Its CC now moves that setting.

### MIDI out

<p align="center"><img src="img/screen-midiout.png" width="240" alt="MIDI: CLOCK OUT ON, CHORDS OUT ALL, CHORD CH 1, REELS OUT OFF"></p>

MIDI out lets Reel lead: a DAW, gear the computer passes MIDI on to, or up to four devices on a hub (with
[USB HOST](#usb-host) on), follow its tempo and play its chords and its reels. It goes out over USB only: the FM-1's TRS jack is an
input. Nothing goes out at power-on.

**MIDI** (GLO, pressed four times):

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | CLOCK OUT | **ON**: MIDI clock (24 a quarter note) at Reel's tempo, to every device, all the time, so the other side keeps in step even when stopped. PLAY sends Start on the bar's first beat, and stopping sends Stop. While Reel follows a clock it sends none of its own. |
| 2 | CHORDS OUT | **OFF**; **ALL** (the computer, or every device); or one device. The chord voice's notes (from the keys, the loop and MIDI in) as notes; Reel plays them as well. |
| 3 | CHORD CH | Their channel, 1-16. |
| 4 | REELS OUT | **OFF**; a channel (**CH 1** to **CH 16**): every reel's notes go out on it; or each reel on its own channel (**A-F 1-6** to **A-F 11-16**: reel A on the first, B on the next, up to F), for six voices of a modular or six tracks in a DAW. The notes go out each held as long as it sounds (SPEED's pitch included; wear's dropouts drop them too), to where CHORDS OUT sends, or to every device while CHORDS OUT is OFF. STOP sends every note's off. |

A device shows by its name (**RYTM**, **DIGITONE**, **USB MIDI**) while it is plugged in, else as **DEV 1** to **DEV
4**. A device keeps its number: it gets the one it had, even after power-off and in another port of the hub. Every
note on gets its note off.

These belong to the FM-1, not to a sound: presets and INIT leave them, and they are kept at power-off once they have
been left alone for a moment. With CHORDS OUT on, a DAW that echoes its MIDI input back to Reel plays every chord
twice: turn off the track's MIDI thru (or input monitoring) for Reel.

**Gear on the hub:** give each device a channel it plays on. An Elektron machine also has to take notes from USB (its
MIDI CONFIG > PORT CONFIG). Its own clock and notes come back to Reel too: set its clock send off, or Reel follows it.

### USB HOST

Hold **SAVE** and press **SEQ**: the USB-C port becomes the host of a USB MIDI device (a synth, a drum machine, a
USB-to-MIDI cable into DIN or TRS gear), as Tessera's USB HOST does. MIDI OUT's clock and notes then go to that
device instead of a computer, so Reel is the clock master; the device's own MIDI (notes, a clock) comes in as from a
computer. Up to four devices, on a powered hub: CHORDS OUT names the one the chords go to. The corner says what the port found: `HOST ON`, `MIDI OK` (a device found), `NO MIDI` (it isn't a USB MIDI
device), `LOW SPD` (too old a device: not supported) or `LOST`, and the foot reads `USB HOST` while one is connected
(`HOST: NONE` before). **SAVE + SEQ** again: `NO HOST`, back to the computer.

- **Power:** the FM-1 doesn't power the device. Give it its own supply or batteries, or use a powered USB hub: the FM-1
  into the hub's upstream port, the devices into the others, the hub's supply charging the FM-1 too. Up to four
  devices, behind up to two hubs.
- **Never kept:** every start is a device again, so the computer, the install page and updates always find the FM-1.
- **No computer meanwhile:** USB IN, Reel Out and USB CLOCK need the computer and are off while the port is a host.
  A computer is a host too: with USB HOST on, don't plug the FM-1 into one.

## Filming it: the simulator and your FM-1

The [simulator](https://rastapopolix.github.io/reel/sim/) runs the whole of Reel in the browser, and your FM-1 can
play it. Plug the FM-1 into the computer, switch the simulator on and tick **AN FM-1 ON USB**: its knobs, buttons and
keys play the page as well as the FM-1 itself (PANEL, Tessera's platform; the page asks once a second and the FM-1
answers).

- **ONLY THE SIMULATOR** (SIM CONTROL): the FM-1 stops and plays only the page. Its screen says so. To take it back,
  hold FX + GLO for a second and let go; closing the page or unplugging does it too. Never kept: every start without it.
- **RECORD** films the page: the screen at four times its size, pixel for pixel, and the sound, as a video file. Beside it
  comes a **take** (`.take.gz`, under a MB): the simulator exactly as it was when you pressed RECORD, and everything
  played since, from the FM-1, the page or MIDI IN. `node tools/replay.mjs TAKE.take.gz OUT.mp4` (in this repository)
  plays it again through the same code: the same screens and sound, to the bit, at any size or frame rate. Send the
  take, not the video.

The sound is the simulator's (Reel's own code, in the browser), not the FM-1's output.

**Presets** move both ways. The simulator keeps its presets in the browser, like the FM-1's flash: a reload or a new
simulator keeps them, but clearing the site's data, a private window or another browser doesn't have them.
**SAVE PRESETS** downloads all seven and the FADERS links as a `.syx` file, the same file as the install page's
BACK UP PRESETS, so its RESTORE puts them on the FM-1. **LOAD PRESETS** takes a file from either, after asking, and
replaces all seven in the simulator. A damaged file changes nothing.

## Tips

- **Ambient from nothing:** AUTO on, RATE low, DENSITY 1 or 2, the reels on PAD and SINE with a little DRIFT, the
  delay's FEEDBACK about 60 % and REVERB up. Leave it running.
- **Phasing:** record one short phrase on two reels (REC on each), then give one a DRIFT of 0.1 %. Or slip one by hand
  with HEAD while it plays.
- **Let a piece age:** WEAR on every reel, FREEZE the one you want to keep. The others thin out and fall away.
- **Watch the load.** ABOUT shows the audio's load, and so does the top left corner once it is high. The FM engine with many notes is the heaviest. If it
  gets too high, the oldest fading notes are cut short to make room. Held notes never are, so past 100 % with nothing
  left to cut, use fewer NOTES or another engine.
- **Dub mixing:** mute lines on LINES and bring them back. The loops keep running underneath.
- **TAPE and time changes:** with CHARACTER on TAPE, turn a line's TIME while it repeats. The echoes bend like a
  tape delay being pushed.
- **Long tails:** FEEDBACK high, HOLD on, then play over the frozen loop.
- **An old tape:** SURFACE's HISS about a third, WARP up a touch, JITTER a little. Everything, the echoes too, sounds
  as if it comes off a tape left in a drawer for years.
- **A loop that wears out:** CHARACTER on TAPE, AGE and WOBBLE up a little, FEEDBACK about 90 %. Hold a line with
  BURN and leave it: a minute later it is a smear of what it was.
- **One loop, four pitches:** CHARACTER on TAPE, set B, C and D to SYNC LINE A at 1:1, tap HOLD, then give each line
  its own SPEED on the TIME page: -12, +7, +12. Let go of one line (HOLD down, turn its knob left) to bring fresh
  sound into it while the others keep playing.
- **Start from a clean slate:** hold SAVE and press PURGE (INIT). Your saved presets aren't touched, and UNDO (SAVE + OCT-)
  brings back what you had.

## Back to Tessera

Open Tessera's [web installer](https://rastapopolix.github.io/tessera/webapp/installer/) and install Tessera as
usual. Reel and Tessera share the FM-1's platform, so either can replace the other over USB. Reel keeps its presets
in a part of the memory that Tessera Synth and Soft Wax don't use, so they wait for you when you come back. Tessera
MIDI keeps the spare copy of its fourth project there: going between Tessera MIDI and Reel, each replaces the other's
(Tessera MIDI's fourth project falls back to its other copy, which can be one save older; Reel's presets are lost,
so back them up first).

---

Reel is made by Theo Dainis, GPL-3.0, the second edition after Soft Wax, whose chord voice and four routable delay
lines it keeps (the lines borrow the idea of Xaoc Devices' Samarkanda). Its tape loops follow Brian Eno's *Music for
Airports*, William Basinski's *Disintegration Loops* (the wear) and Steve Reich's phasing (DRIFT), with no connection
to any of them. Built on [Tessera](https://github.com/Rastapopolix/tessera).
