# Soft Wax user guide

**Reel is being built from Soft Wax.** Until its own pages are written, this guide still describes Soft Wax, whose
controls the test builds still mostly have.

<p align="center"><img src="img/reels.svg" width="240" alt="Reel: six coloured tape spools round a capstan"></p>

Soft Wax is a dub chord firmware for the M-VAVE FM-1. It plays one chord voice, made for the offbeat stab, into a
four-line delay that you play like an instrument. The screen is a record. It turns once a bar, and the echoes cut
marks into its grooves.

This guide is for **v0.1-dev**, the test build. Soft Wax is young, and it changes often. Save a sound you like as a
[preset](#presets): settings you haven't saved are gone when you switch off.

**Which build you have:** test builds are numbered, one up at every change. The number is in the corner of the
power-on screen, on the ABOUT page (the last under GLO) and at the foot of the PRESETS label, for example `BUILD 51`. The install page shows the
newest one's. Give the number when you report something.

> **In short:** press a white key for a chord, press PLAY and play in time (PATTERN on SEQ for a groove of its own), then ride FEEDBACK and ECHO CUTOFF on the FX
> page. The four black keys on the left (OP1 to OP4) are THROW, HOLD, REVERSE and PURGE. Tap SAVE to keep the sound.

Contents: [Install](#install) · [First five minutes](#first-five-minutes) · [The record](#the-record) ·
[The keys](#the-keys) · [Buttons and knobs](#buttons-and-knobs) · [The pages](#the-pages) ·
[Presets](#presets) · [Performance macros](#performance-macros) · [Loops](#loops) · [MIDI](#midi) · [Tips](#tips) ·
[Back to Tessera](#back-to-tessera)

---

## Install

> **In short:** connect the FM-1 by USB, open the [install page](https://rastapopolix.github.io/soft-wax/install/)
> in Chrome or Edge and press Install.

1. Connect the FM-1 to your computer by USB and switch it on.
2. Open the [install page](https://rastapopolix.github.io/soft-wax/install/) in Chrome or Edge. Allow MIDI when the
   browser asks.
3. Press **INSTALL SOFT WAX**. It installs the newest build, which is replaced every time a change goes in. To install
   a file you downloaded (for example [softwax.fwsc](https://github.com/Rastapopolix/soft-wax/releases/download/dev/softwax.fwsc)),
   pick it under **A file from this computer**. Tessera's
   [web installer](https://rastapopolix.github.io/tessera/webapp/installer/) takes the same file as a local file.
4. The FM-1 restarts into Soft Wax. A record is drawn in one brush stroke, then the main screen comes. You can play
   straight away: touch anything and the drawing ends.

The FM-1 can take another firmware over USB at any time, from Soft Wax as from Tessera. If an install was cut off, or
Soft Wax doesn't start, hold **OCT-** alone while you switch on. The update mode starts (three short flashes of the key
lights): connect the USB cable and install again.

Your presets stay when you install a newer Soft Wax.

## First five minutes

1. **Play a chord.** Press any white key. You hear a dark minor 7th (VA engine) and its echoes. The chord's name is
   printed on the record's label.
2. **Start the groove.** Press **PLAY**. The record turns at 110 BPM, but nothing plays by itself: at power-on the
   groove's PATTERN is **HAND**, so each white key you press is a stab, in time with the bar. For a groove that plays
   itself, press **SEQ** and turn KNOB 2 (PATTERN) to **SKANK**: Soft Wax stabs the last chord you played on the
   offbeat, and another white key moves it.
3. **Ride the delay.** At power-on the four knobs are the DUB page: FEEDBACK, ECHO CUTOFF, ECHO RESO and ECHO DRIVE. Turn FEEDBACK
   up and ECHO CUTOFF down: each repeat gets darker, and there are more of them. From other pages, **HOME** brings you back.
4. **Throw.** Press the first black key (**THROW**, printed OP1): the next stab goes into the delay at full send.
5. **Clear it.** Press the fourth black key (**PURGE**, printed OP4): the echoes fade away and the delay empties.
6. **Keep it.** Tap **SAVE** for the PRESETS page. Turn KNOB 3 right (`SURE?`), then right again: `SAVED`. It comes back
   the next time you switch on.

> **Try this:** with FEEDBACK past about 80 %, turn ECHO RESO up and sweep ECHO CUTOFF slowly. The echoes ring at the
> cutoff, like a dub mixer's filter being ridden.

## The record

<p align="center"><img src="img/screen-record.png" width="240" alt="The main screen: a record with four rings of echo marks, a needle at the top, the chord name on the label, the page, engine, tempo and PLAY in the corners"></p>

The whole screen is one record, in one ink.

| What you see | What it means |
| --- | --- |
| **The needle** (top) | Now. The record turns under it once a bar. |
| **The rim** | The bar's 16 steps. A stab leaves a mark on its step. |
| **Four grooves**, A outermost, D innermost | The four delay lines. Each echo cuts a mark where it sounds, as bright as it is loud. Marks wear away over about a bar. A held line's groove stops wearing, and its letter gets an **H** (**R** when reversed). PURGE wipes the record. |
| **The label** | The chord (for example `Cm7`) and the tempo. It turns with the record. |
| **Top left** | The page the knobs are on. When the audio's load gets high it shows that instead, for example `91%` over `LOAD` (keep it under 100 %). |
| **Top right** | The engine (VA, FM, ORGAN, PHASE, RESON, WAVE) and the delay's route. |
| **Bottom left** | The tempo, upright. |
| **Bottom right** | `PLAY`, `REC` (inverted), `PURGE`, `INIT`, `DICE`, `UNDO` or `REDO`; `USB CLOCK` or `TRS CLOCK` when a MIDI clock is followed. |
| **The knob map** (small, inside each corner) | What the page's four knobs do and where they are, always: knob 1 top left, 2 top right, 3 bottom left, 4 bottom right (for example `FDBK 54%`). Turning one shows the big dials instead for a moment. |

When PLAY stops, the record slows down and comes to rest at the bar line, label upright. PLAY starts the bar from
there.

**BRAKE:** hold SAVE and press PLAY while it runs, and the record's motor is cut. Over one beat the echoes slow to a
standstill, falling in pitch as a tape echo's do when its motor stops. The stabs, drums, bass and pad fade with them, and
the record stops wherever the beat leaves it. Then the echoes are emptied. With CHARACTER on DIGITAL, which has no tape
speed, the echoes fade instead. Press PLAY during the brake to catch it: the motor comes back and the echoes speed up
again. After a brake, the next stab, key or PLAY brings the sound back.

<p align="center"><img src="img/screen-knobs.png" width="240" alt="The DUB page shown while a knob turns: four dials in the corners, labelled FDBK, ECUT, ERES and EDRV, with the FX pages as tabs at the foot"></p>

**While you turn a knob**, its page shows for 2.5 seconds: the four knobs in the screen's corners, each a brush
stroke that goes further round as you turn it up (the one you turned has its name inverted), and its page and full name at the foot (the button's pages as tabs when you change page). The record keeps turning behind them.

<p align="center"><img src="img/screen-day.png" width="240" alt="The main screen in the DAY theme: black on paper"></p>

**Day, night and vinyl:** hold **SAVE** and press **GLO** to change the screen's look. Each press steps on: NIGHT (off-white on black), DAY (black on paper), then three coloured pressings of the night record, OXBLOOD, BOTTLE and DUB BLUE, and back to NIGHT. On a pressing only the vinyl takes the colour; the label, the needle and every word stay paper-white. The corner names the look for a moment. It is kept at power-off; presets and INIT leave it alone.

![The record pressed in OXBLOOD](img/screen-vinyl.png)
The FM-1 remembers it.

## The keys

> **In short:** white keys are chords. The first four black keys are the dub moves, the next five are performance
> macros, and the last two mute the drums and the bass.

The FM-1's 27 keys run from F to G.

**White keys** play a chord on that root, sounding while you hold the key: with PLAY off, and with PLAY on while
PATTERN is HAND (as at power-on). With PLAY on and any other pattern, the key sets the groove's chord and the groove
stabs it. **OCT-** and **OCT+** move the stabs an octave down or up as the button comes up, the chord already sounding
included (their LEDs show it). The pad stays where it is: PAD OCTAVE moves it. Held, they are modifiers instead: OCT- and a knob is FINE, OCT+ and a knob its help. OCT- moves the octave only for a quick tap (under 0.4 s), so holding it never drops the octave.

**NOTES mode** (KEYS page, KEYS MODE): the white keys are the SCALE's notes instead, the leftmost F being KEY's tonic. Hold
several together and that is your chord, exactly as you hold it. Let go and the voicing stays: with PLAY on (any pattern but
HAND), the groove keeps stabbing it until you play a new hand. The lowest note is the root the bass, ANSWER and the loop follow. Up to as
many notes as the engine's NOTES allows.

**Black keys**, left to right, with the label printed on the FM-1 over each:

| Key | Printed | Name | What it does |
| --- | --- | --- | --- |
| 1 (F#) | OP1 | **THROW** | The next stab goes into the delay at full send. Lit until it is taken. THROW TO on SENDS (ARP) can make it the next snare instead, or both. |
| 2 (G#) | OP2 | **HOLD** | Tap: all four lines loop what they have, forever, and take no new sound. Tap again: all let go, as the key comes up. Keep it down and turn KNOB 1-4 to hold or let go one line at a time; kept down, it opens TIME, to set a held line's SPEED ([Holding lines](#holding-lines)). Lit while any line is held. While PLAY runs (or a clock is followed), HOLD catches and lets go on the next beat, its key blinking while it waits; keep SAVE down to catch or let go at once. |
| 3 (A#) | OP3 | **REVERSE** | All four lines play backwards. Press again to stop. Lit while on. |
| 4 (C#) | OP4 | **PURGE** | The delay fades out and empties. With **SAVE** held: INIT (see below). |
| 5-9 | OP5, OP6, PIT, GLO, MONO | **Macros** | SPIRAL, FILTER, SPACE, DIRT, DARK, in that order. Hold one and turn the knobs ([Performance macros](#performance-macros)). |
| 10 (D#) | POLY | **DRUMS** | Mutes the drums, or brings them back. While PLAY runs (or a clock is followed), the change comes on the next bar line, the key blinking while it waits; tap again before then and nothing changes. Keep SAVE down to do it at once. Lit while muted. |
| 11 (F#) | (none, the last) | **BASS** | The same for the bass. |

**Mutes** leave DRUM BANK and BASS LEVEL as they are, so the part comes back exactly as it was. A note already sounding
rings out. Presets don't keep them, and INIT clears them. MIDI CCs 28 and 29 mute the drums and the bass at once
([MIDI](#midi)).

## Buttons and knobs

> **In short:** each button opens its own pages. Press it again for its next page. Hold it to see them all and turn any knob to
> pick one. Hold OCT+ and turn a knob to read what that knob does.

### Help on the FM-1

<p align="center"><img src="img/screen-pages.png" width="240" alt="FX held: the label turns dark and lists five of its pages, ECHO to COLOUR, TIME highlighted"> <img src="img/screen-help.png" width="240" alt="OCT+ held and KNOB 1 turned: FEEDBACK, how much of each echo goes round again. More: the echoes last longer."></p>

Nothing you do while holding a page button or OCT+ changes the sound, so it is a safe way to look around.

- **What does this knob do?** Hold **OCT+** and turn the knob. The whole record becomes a card that explains it. The
  setting stays as it was. Let go to close it. ALGORITHM and PRESETS have cards too. OCT+ held for help doesn't move
  the octave: a plain tap moves it up as the button comes up.
- **What does this black key do?** Hold **OCT+** and press it. Its card shows, titled with the label printed on the
  key (`OP1: THROW` to `POLY: DRUMS`, and `LAST: BASS` for the unlabelled one), and the key does nothing: no THROW,
  no mute. A macro key's card names the four settings its knobs move, as PERFORM has them now.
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
home, playing his flute. It is the same mark the label turns into at power-on, after SOFT WAX.

<p align="center"><img src="img/screen-about.png" width="240" alt="ABOUT: Soft Wax, its build, the load, by Theo Dainis, built on Tessera and Melodee, GPL-3.0"> <img src="img/screen-about-code.png" width="240" alt="ABOUT with KNOB 1 turned right: a QR code of the manual"> <img src="img/screen-about-mark.png" width="240" alt="ABOUT with KNOB 1 turned left: the maker's mark, a herdboy riding an ox and playing a flute"></p>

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
| **SEL** | CHORD, SCALE, KEYS, ANSWER, PAD, PAD 2: the notes |
| **ARP** | DRUMS, KIT, MIX, SENDS, VARY: the drums |
| **ENV** | SHAPE, F.ENV, LFO, LFO 2: the envelopes and the LFOs, all the chord's movement |
| **LFO** | BASS, BASS 2, BASS 3, BSTEP: the bass |
| **GLO** | PERFORM, FADERS, USB IN, MIDI, PART, LANE, ABOUT |
| **SEQ** | GROOVE, LOOP, STEPS: the groove and the loop |
| **PLAY** | The groove on and off. Lit while it runs. |
| **REC** | Arms loop recording ([Loops](#loops)). On a BASS page, it records the bass instead ([LFO again: BSTEP](#lfo-again-bstep)). |
| **SAVE** (tapped) | The PRESETS page; tapped again, back to the page before ([Presets](#presets)). Lit while it shows. |
| **SAVE** (held) | Press REC: TAP tempo. Press GLO: the next look (NIGHT, DAY, OXBLOOD, BOTTLE, DUB BLUE). Move a MIDI controller: MIDI LEARN. Press PURGE: INIT. Press OCT-: UNDO. Press THROW or REVERSE: DICE. Press SEQ: [USB HOST](#usb-host) on or off. Press PLAY while it runs: BRAKE. |

A button's LED is lit while one of its pages shows. Coming back to a button opens the page it last showed.

- **FINE:** hold **OCT-** and turn KNOB 1-4. Smooth settings (feedback, send, tones, filters, envelope, LFO, drive,
  space, organ drawbars) move in eighths of a step. A plain turn moves whole steps again.
- **TAP:** hold SAVE and press REC in time, a few times. The tempo follows (40-240 BPM). A MIDI clock overrides it.
- **INIT:** hold SAVE and press PURGE. Every setting goes back to the built-in power-on sound. FADERS links, a
  recorded loop and your saved presets stay.
- **DICE:** hold SAVE and press a black key for a new sound to start from. The corner shows `DICE`, and UNDO takes it
  back, so roll as often as you like.
  - **THROW: the echo times.** Each of the four lines gets a new time, always in time with the tempo: line A a value
    from 1/8 to 1/2 (straight, dotted or triplet), lines B, C and D any division from 1/16 to 1 BAR, or now and then
    a ratio of line A (1:2, 2:3, 3:2, 2:1 or 3:1). The lines come out different from each other. Everything else stays.
  - **REVERSE: the synth.** A new ENGINE with its own VOICE settings and DRIVE, and new FILTER, F.ENV and SHAPE
    settings. Each stays where a stab still sounds: the filter never shuts (LP 24 or LP 12), RESO stays below
    ringing, notes start quickly. CHORD, SCALE, KEY, the delay and its colour, the loop and your presets stay. Each
    roll comes out about as loud as the power-on sound: Soft Wax sets the synth's level to match, and a preset you
    save keeps it. INIT goes back to the usual level.
- **UNDO:** hold SAVE and press OCT-. It takes back the last INIT, DICE, CLEAR of the loop, CLEAR of the bass steps, or
  macro move kept with HOLD, whichever came last, even after more playing. After INIT or DICE, the sound comes back as a
  preset load would bring it (held lines are let go) and the loop stays as it is now; after a CLEAR, the loop or the
  steps come back and the sound stays as it is; after a kept macro, its four settings go back to where they were. Press it again to
  redo. The corner shows `UNDO`, `REDO`, or `NO UNDO` when there is nothing to take back. There is one step only,
  and it is gone at power-off.

## The pages

Each page has four knobs, KNOB 1 to KNOB 4 from left to right.

**The names:** a setting's name says which part it belongs to: **ECHO** for the delay (ECHO SEND, ECHO CUTOFF, ECHO
RESO, ECHO DRIVE, ECHO TYPE), and likewise **BASS**, **PAD**, **DRUM**, **LFO 2**, **USB**. A name without a part acts
on the chord itself (CUTOFF, RESO, DRIVE, ATTACK ..). That holds wherever the name shows: PERFORM's SETTING, FADERS'
SETS, the help cards. **ECHO SEND** is how much of the chord goes into the delay; **FEEDBACK** is how much of each
echo goes round again, so how long they last.

On the screen each setting shows four letters, and no two settings share them: the delay's start with **E** (ECUT,
ERES, EDRV, ESND, ETYP), LFO 2's end in **2** (RAT2, DPT2, DST2, SHP2), BASS DENSITY is BDNS, and PAD's start with **P** (POCT, PTCH, PTON, PMOV, PSWL).

### HOME: DUB (the riding page)

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | FEEDBACK | How much of each echo goes round again: how long the echoes go on. Nothing to do with how much goes in (that is ECHO SEND). With ECHO RESO high, past about 90 % they ring on by themselves. Soft Wax holds such a tail near the groove's level; PURGE ends it. |
| 2 | ECHO CUTOFF | The cutoff of the filter in the delay's loop (its type: ECHO TYPE): each repeat gets darker (or thinner). The chord's own filter is CUTOFF on EDIT. |
| 3 | ECHO RESO | Resonance in the loop. High, the echoes ring at the cutoff. |
| 4 | ECHO DRIVE | Saturation in the loop: each repeat gets dirtier. |

### HOME again: MIXER

The four parts' levels on one page, to balance them as they play. It is the one place for them: the BASS and PAD pages
have none.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | STAB LEVEL | The chord stabs, their echoes and reverb with them. 16: as Soft Wax has always been; 0: silent; 20: about +4 dB. FINE turns it in eighths. |
| 2 | DRUM LEVEL | The whole kit, its sends into the echoes with it, under MIX's four levels. 16: as ever. |
| 3 | BASS LEVEL | The bass, off to loud. 0: off. |
| 4 | PAD LEVEL | The pad, the chord held under the stabs. 0: off. FINE for small steps. |

All four are kept in a preset.

### FX: ECHO (set and left)

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | ECHO SEND | How much of the chord goes into the delay. What goes in then repeats as FEEDBACK says. |
| 2 | ROUTE | **MULTI**: four parallel taps. **DUAL**: two ping-pong pairs. **CASCADE**: A into B into C into D. **CROSS**: every line feeds all four, a feedback network. **PING**: one ping-pong pair, A left and B right. **ADRIFT**: a ring, the sound into A alone, A feeding B, B feeding C, C feeding D and D back into A, so each echo drifts round the lines and across the stereo field, every hop at its own time. Turning to a route sets the lines' times to its own. |
| 3 | ECHO TYPE | The type of the filter in the delay's loop: LP, BP or HP. |
| 4 | CHARACTER | How a time change sounds. **RESAMP**: the echoes bend in pitch. **TAPE**: the same, darker and saturated. **DIGITAL**: the new time crossfades in. WOBBLE and FLUTTER (FX: TAPE) sway every character; turn them to 0 for steady echoes. |

### FX: TIME

<p align="center"><img src="img/screen-time.png" width="240" alt="The TIME page: the record's label grown into a list of the four lines, A 1/8D, B A 2:3 highlighted, C HOLD +7 and D 830MS"></p>

The record's label grows and lists all four lines' times. KNOB 1 moves the highlight; the other knobs set that line.
`B A 2:3` is line B at two thirds of A's time, `R` a reversed line, `HOLD +7` a held line and its SPEED (`H+R` when
reversed too; plain `H` or `HR` on DIGITAL). The label covers the inner two grooves until the page goes, 2.5 seconds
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
the tempo changes. On the record, held lines show **H** (and **R** when reversed) beside their letters, and only their
grooves stop wearing.

**Held loops go through the feedback path.** You hear a held line through ECHO CUTOFF, ECHO RESO, ECHO DRIVE, ECHO TYPE and
AGE, as you hear its echoes, so a loop sounds the same the moment it is caught. The loop itself isn't changed: sweep
ECHO CUTOFF down over it and back up, and it comes back whole.

**BURN** (HOLD/REV on the TIME page) goes further: each pass, the loop is written back through the feedback path at
the line's FEEDBACK, so it wears like a tape loop played to death. ECHO CUTOFF darkens it a little more every turn,
ECHO DRIVE grinds it, ECHO RESO rings into it, AGE dulls it and DROPOUT punches holes in it. On TAPE it is read through
the wobbling head, so WOBBLE and FLUTTER build up in it too. FEEDBACK sets how much of each pass survives: at 100 % it
lasts and only changes colour, lower and it fades away (BURN's feedback stops at 100 %). There is no undo. SPEED only
changes how it plays back, not what is written. Its letter on the record is **B**. Letting go ends BURN; the next
HOLD is a plain one.

### FX: LINES

| Knob | Setting | What it does |
| --- | --- | --- |
| 1-4 | LINE A-D | Each line heard or muted. A muted line's loop runs on, as on a dub mixer, so you can bring it back in. Its letter fades on the record. |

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
| 4 | SATURATE | The whole mix through tape at the very end, before the limiter: 50 % at power-on, as Soft Wax has always sounded; more is warmer and thicker, less is cleaner. |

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
back to the other chords. ANSWER always follows them.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | SCALE | MINOR, DORIAN, PHRYGIAN, MAJOR, MIXOLYDIAN, LYDIAN, HARMONIC MINOR, PENTATONIC MINOR, PENTATONIC MAJOR. |
| 2 | KEY | The scale's key, C to B. |
| 3 | NOTES | How many notes in the chord: up to 7 on VA, 6 on FM, PHASE, RESON and WAVE, 8 on ORGAN. |
| 4 | STACK | Stacked in 3RDS, 4THS or 5THS along the scale. |

### SEL again: KEYS

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | TRANSPOSE | Every note, -12 to +12 semitones: the keys, the LOOP, the groove, ANSWER and MIDI notes in. The chord already sounding glides to it. |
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

### ENV again: LFO

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | LFO RATE | 0.05 Hz to 12.8 Hz, then on into synced values: 1/16 to 8 BARS, locked to the bar. |
| 2 | LFO DEPTH | How much. |
| 3 | LFO DEST | The synth's CUTOFF, PITCH, PAN, AMP, PW or INDEX; or the echoes: **E SEND** (ECHO SEND), **E FDBK** (FEEDBACK, never past its knob's top), **E CUT** (ECHO CUTOFF, +-2 octaves), **E RESO** (ECHO RESO); **REVERB** (its level); **RESO** (the synth filter's); **ATTACK** and **RELEASE** (the amp envelope's times, a quarter to four times as long at full depth: stabs that swell in and out, or tails that breathe); **ENV AMT** (the filter envelope's amount, +-2.5 octaves at full depth, so the stabs' filter snap opens and closes with the bar; it moves even from ENV AMT 0). Synced to bars, the echo ones make slow throws and sweeps by themselves. |
| 4 | LFO SHAPE | SINE (power-on, as it always was), TRI or S+H (sample and hold). |

### ENV again: LFO 2

A second LFO, for example the cutoff on LFO and the pan here. Two LFOs on the same destination add up.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | LFO 2 RATE | As LFO RATE: free, then synced to the bar. |
| 2 | LFO 2 DEPTH | How much (0 at power-on). |
| 3 | LFO 2 DEST | The same list as LFO DEST (PAN at power-on). Both LFOs on one destination add up. |
| 4 | LFO 2 SHAPE | SINE, TRI or S+H (sample and hold). |

### FX: SURFACE

The record player under everything: vinyl crackle and tape hiss, recorded from real records and tape, and the deck's own pitch movement, over the whole mix
after the echoes and the reverb. SURFACE belongs to the FM-1, not to a sound: presets and INIT leave it, and it is
kept at power-off once it has been left alone for a moment.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | CRACKLE | Vinyl crackle: real records' dust and pops, from three recordings, never the same stretch twice. It's the needle in the groove, so it plays while the record turns, fades as it slows, and stops when it stands. Off at power-on. |
| 2 | HISS | Tape hiss, from a recording, softly under everything. Off at power-on. |
| 3 | WARP | A slow pitch sway, as a warped record: once a turn of the record, so once a bar with PLAY, slowing as the record slows and still when it stands (40 % at power-on). |
| 4 | JITTER | A fast pitch shake, as a worn deck's flutter (30 % at power-on). TAPE's WOBBLE and FLUTTER do the same to the echoes alone. |

### SEL: ANSWER

A delay for the notes. Each stab, from the keys, MIDI, the groove or the loop, comes back a few times, in time with
the tempo, as a stab of its own: the synth plays it again before the echoes take it, so the repeats can climb the
scale, jump an octave or drift while the audio echoes trail behind. Repeats are never repeated themselves, so it can't
run away. Off at power-on.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | ANSWER | How far apart the repeats are: **OFF**, 1/16, 1/8, **3/16** (the dotted eighth, dub techno's), 1/4, 3/8, 1/2, 3/4 or 1 BAR. |
| 2 | REPEATS | How many times each stab comes back: 1 X to 8 X (3 X at power-on). |
| 3 | CHANGE | What each repeat does: **SAME**, **5TH** (up a fifth and back, I - V - I: the classic dub answer), **4TH** (up a fourth and back, I - IV - I), **OCTAVE** (up an octave, back, up) or **DRIFT** (wandering a step at a time). |
| 4 | FADE | How much softer each repeat is. At 0 they don't fade; at the top, only a repeat or two is heard. |

A repeat lasts as long as you held the stab (up to the time between repeats); the groove's last their GATE. Presets
from older builds, with the old call-and-response ANSWER, load with ANSWER OFF.

> **Try this:** PATTERN ONE, ANSWER 3/16, REPEATS 4 X, CHANGE SAME, FADE about a third, and an echo on 3/16 too: one
> chord a bar rolls into a dotted pulse, the synth's repeats and the echoes trading places.

### SEL: PAD

A held chord under the stabs. The pad takes the chord you play (up to four of its notes, see PAD NOTES) and holds it, each note
two slightly detuned saws through one gentle low-pass, swelling in over about a second (PAD SWELL, on PAD 2). When the next chord comes, the
notes it shares go on sounding, the others fade and the new ones swell in. It follows the chords you play, from the
keys, the groove, the LOOP or MIDI in, but not ANSWER's repeats. Two bars after the last stab (or after you let go of a
held key) it swells out. It is dry with a little reverb, and stays out of the echoes, so they stay the stab's. It is
off at power-on: turn PAD LEVEL (on MIXER) to start it.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | PAD OCTAVE | **-2** to **+2** octaves from the chord. **-1** at power-on: an octave under the stabs. |
| 2 | PAD PITCH | Musical intervals along SCALE: **5TH DN**, **4TH DN**, **3RD DN**, **0** (at power-on), **3RD UP**, **4TH UP**, **5TH UP**. Each pad note moves that many steps of the scale, so the pad stays in key: in C minor, a C minor chord a third up is Eb, G, Bb (Eb major), the third chosen by the scale, not fixed. Presets from the earlier PITCH load as the same interval. |
| 3 | PAD TONE | Dark (the low-pass at 250 Hz) to open (4 kHz). |
| 4 | PAD NOTES | How many of the chord's notes it holds: **1** (the root), **2** (the root and its fifth, the classic dub bed), **3** or **4** (at power-on: then the next lowest). If the chord has no fifth, 2 is the root and the next note up. |

PAD LEVEL is on MIXER (HOME), with the other parts' levels. Its top sits just under the stabs at their power-on level
(about 5.5 dB quieter than before PAD 2 came, so a preset saved with a loud pad comes back quieter).

### SEL: PAD 2

Movement for the pad, all off at power-on.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | PAD MOVE | Sweeps PAD TONE open and back in one smooth cycle, from wherever TONE is set. **0** at power-on: still. **20**: all the way open. FINE for small steps. |
| 2 | MOVE RATE | How long one sweep takes: **1 BAR**, **2 BARS** (at power-on), **4 BARS** or **8 BARS**. While the groove plays it starts closed at the bar line; stopped, it keeps going at the tempo. |
| 3 | PAD SWELL | How slowly the pad fades in and out: **100 MS** to **6.4 S**. **1.2 S** at power-on, as it always was. |
| 4 | PAD DUCK | The pad dips each time the kick hits and swells back, the pumping of a sidechained pad. **0** at power-on. Needs the drums playing. |

**What it costs, and when it thins.** Each pad note is two saws, so four pad notes cost about as much as the drums.
With drums, bass, a full stab and long echoes all going, the FM-1 can run out of time. When it does (the load over
92 %), Soft Wax takes notes away rather than let the sound break up: the pad's first, from the top of its list down
to the root, then the stab's extra notes, then the pad's root. A note comes back after about a second under 88 %; if
it is taken again straight away, the next one waits longer (up to 8 s) so the pad doesn't flicker in and out. So if
the pad thins or fades while everything plays:

- Turn **PAD NOTES** to **2**. Root and fifth cost half as much and almost always stay with drums and bass. You choose
  the trade-off rather than leaving it to the guard.
- Fewer stab notes (a smaller CHORD type), a shorter ECHO TIME or less FEEDBACK also make room.
- When the load runs high the top left of the screen shows it (for example `91%` over `LOAD`): under about 85 % with everything playing, the pad keeps its notes.

OCTAVE moves the whole pad, gliding, even while it holds a chord; PITCH moves it to the new notes as a new chord would. The OCT- and OCT+ buttons leave it alone, so a quick octave jump on the stabs doesn't move the bed; TRANSPOSE does move it, with the key. If the FM-1 runs short of time, the pad's
notes are the first to go, down to one, then a stab note, then the pad's last; each comes back after a second with
time to spare, the pad's notes sounding again at once if its chord still holds.

> **Try this:** PATTERN SKANK, PAD LEVEL (MIXER) about half, PAD OCTAVE -1, PAD TONE dark: the offbeat stabs sit on a low, still bed,
> and the echoes stay clear above it. Then on PAD 2, PAD MOVE about 8 at 4 BARS and a little PAD DUCK: the bed breathes
> with the bar and the kick.

### LFO: BASS

> **In short:** the bass has its own button, LFO. BASS says what the line is (made for you, or your own steps), BASS 2
> shapes the made line, BASS 3 how either sounds, BSTEP is your own steps.

A sub-bass under the stab: a low, round line that walks from the chord's root and comes home. It plays with PLAY's
groove, louder on the one, and stays out of the echoes and the reverb. It is off at power-on: turn BASS LEVEL (on
MIXER) to start it.

When the drums play a kick, the bass dips under it by itself, as a sidechain compressor keyed by the kick would: down
about 8 dB at once, back over about a tenth of a second. The two don't fight over the low end, so BASS LEVEL can go higher.
With no kick (DRUM BANK OFF, the drums muted, or KICK LEVEL at 0), nothing dips.

Each bar starts on the root. The rest of the phrase is drawn once and then repeats exactly, so it locks with the
groove. Turning BASS WANDER, BASS DENSITY or BASS PHRASE draws a new phrase; a new root (a key, the LOOP, MIDI in) moves the
same phrase to it.

While the BASS page shows, the record clears a band inside its grooves and draws the bar's notes as arcs turning with
it: each arc starts with a tick where the note starts and runs as long as it is held. The root sits nearest the label;
the further out, the further from home (fifth, octave, colour notes). The main record never shows them.

![The BASS page: the bar's notes as arcs](img/screen-bass.png)

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | BASS MODE | **GEN** (power-on): the line made from BASS 2's knobs. **STEPS**: your own line, from BSTEP. Turned to STEPS with nothing placed yet, the made line's first bar is copied in to start from, and BASS PHRASE goes to 1 BAR (build the bar, then turn PHRASE up to copy it on); back to GEN, your steps are kept for later. Turn on past STEPS to **CLEAR**: it asks `CLEAR?`, and turned on again within 1.5 s your steps are emptied (`CLEARED`; UNDO, SAVE held + OCT-, brings them back). It stays on STEPS; turn to GEN and back to STEPS to copy the made line in again. |
| 2 | BASS PHRASE | 1 BAR, 2 BARS or 4 BARS before it repeats, both lines. In STEPS, turning it up copies the bars you have into the new ones ([BSTEP](#lfo-again-bstep)). |
| 3 | BASS FOLLOW | Where the line is at home: **ROOT**: built on each chord's root, moving with every stab. **PEDAL**: on one held note instead (BASS PEDAL, beside it), whatever the chord, so the chords move over a still bass. **BAR**: on the root of the bar's first stab, kept for the whole bar, so stabs of other pitches later in the bar don't drag the bass about; a stab just before the one counts for the new bar, and a bar with no stab keeps the last root. |
| 4 | BASS PEDAL | The note FOLLOW's PEDAL stays on. **KEY** (power-on): the KEY's tonic. Or any note, C to B. |

BASS LEVEL is on MIXER (HOME): OFF, then up; from 10 it climbs a little faster, to its loudest at 20. FINE (hold
OCT- and turn) for small steps.

### LFO again: BASS 2

The made line (GEN): how it walks and where its notes fall. On STEPS these four do nothing, and say `GEN ONLY`. The arcs
show here too.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | BASS WANDER | How far the line wanders: at 0 (**1 NOTE**) a one-note line, the chord's root alone in BASS DENSITY's rhythm; higher it reaches for the fifth, the octave, then a third, a seventh or a fourth, always back home soon. |
| 2 | BASS DENSITY | How many notes: low, the one and a few strong places; high, a busier line. |
| 3 | BASS GRID | **1/16**, **1/8** or **1/4**: where notes may fall. Coarser, the line steadier (a new phrase is drawn). |
| 4 | BASS LENGTH | How long each note holds, as a share of the grid's step: short and plucked at the left, half at power-on; at the top **LEGATO**, each note held to the next. (Your own steps each have their own, on BSTEP.) |

### LFO again: BASS 3

How the bass sounds, whichever line plays. The arcs show here too.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | BASS ACCENT | How much softer the other notes are than each bar's one: none at the left, the power-on middle as before, deeper to the right. |
| 2 | BASS SLIDE | How long each note glides into the next: 12 ms (a quick slur) to about 300 ms. |
| 3 | BASS OCTAVE | **-1**, **0** or **+1**: the whole line. +1 helps on small speakers. |
| 4 | BASS TONE | Dark (a low-pass at 200 Hz, little octave) to bright (1.2 kHz, more of the octave above). |

### LFO again: BSTEP

Your own bass line, a 16th at a time: BASS STEPS. It plays when BASS MODE (BASS) is on STEPS, and placing a note
here turns it to STEPS. Stopped, the record stops with the place under the needle, and shows that bar's notes as arcs.
Turning BASS PLACE stopped, the needle ticks over each place it passes, and where it comes to rest the place's note plays
briefly (the needle drop), so you hear what is there.
With PLAY on it turns with the bass, the bar playing's notes going round; turn a knob or press a key and it stops at
BASS PLACE for 2 seconds, so you see the place you're changing, then turns on.

Each note is kept as an interval from the bass's root, so the line follows the chords as the made line does: BASS
FOLLOW's ROOT, BAR and PEDAL work the same. BASS PHRASE sets its length (1, 2 or 4 bars), BASS OCTAVE moves it all,
and BASS LEVEL, TONE, SLIDE and ACCENT shape it as before.

**Copying a bar on.** Build one bar, then turn BASS PHRASE up (on BASS): the new bars start as copies. 1 BAR to 2 BARS
copies bar 1 into bar 2; 2 BARS to 4 BARS copies bars 1 and 2 into 3 and 4. Then change only what should differ. A bar
that already has notes (left there from a longer PHRASE) is kept as it is, and a preset loading never copies. The
copies count towards the 32 notes a line can hold.

- **A white key** puts its note at BASS PLACE: the key's own note (CHORDS), or the scale's (NOTES), where it is on the keys.
  The root's key in the lowest octave of keys is the root; keys to its left go in below it, keys to its right above.
  With a C chord, the low C is the root, the F to B below it are a fifth to a semitone under, and the next C is an
  octave up. The chord's root doesn't change, and when stopped you hear the note.
- **The same key again** takes the note off. Another key on a placed note replaces it.
- **BASS NOTE** moves it chromatically, an octave below the root to two above; fully left, none.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | BASS PLACE | The place, a 16th a click: bar and 16th (1:1 to 4:16). It goes round: past the phrase's last place to 1:1, and back. A bar across the record's edge marks where the bar starts: under the needle at 1:1. |
| 2 | BASS NOTE | The place's note, as it plays now. Fully left: none. |
| 3 | NOTE LENGTH | How long it lasts, 1 to 16 16ths. |
| 4 | FEEL | **PLAIN**; **ACCENT**: as loud as the bar's one; **SLIDE**: glides in from the note before (BASS SLIDE's time), where a plain note starts on its own pitch; **BOTH**. |

**Recording the bass:** on any BASS page, press **REC**. PLAY starts, and BASS MODE goes to STEPS. The keys now play
bass notes, cut in at the nearest QUANTISE place (LOOP page), as long as you hold them, and you hear each one as you
play it, placed on the keys as on BSTEP. The chord's root and the loop stay as they are. On BSTEP the record turns
while you record, with the notes already placed going round on it, bar by bar.
Press REC again to stop. Elsewhere REC records the loop.

A preset keeps up to 32 placed notes. BSTEP takes no more once 32 are placed. INIT leaves your steps, as it leaves the
loop; BASS MODE goes back to GEN.

### SEQ: GROOVE

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | TEMPO | 40-240 BPM (not while a MIDI clock is followed). |
| 2 | PATTERN | Your own rhythm first: **HAND** (no stabs of its own: each key or MIDI chord you play is one, held as you hold it; at power-on) and **LOOP** (the loop you record with REC or write on STEPS). Then three to start from: **SKANK** (the offbeat), **SPARSE** (the and of 4) and **ONE** (the bar's one, held long). Presets from older builds with patterns since retired load the nearest of these: 1 DROP, DOUBLE, BUBBLE, DOTTED and PUSH as SKANK, HALF as SPARSE. |
| 3 | SWING | 50 % to 74 %. |
| 4 | GATE | How long each stab lasts: 1/16 to 1/4. On ONE, four times as long: 1/4 to a whole bar, so the chord swells into the echoes. HAND's stabs last as long as you hold them. |

SEQ's other pages, LOOP and STEPS, are under [Loops](#loops). The bass has its own button, LFO: [LFO: BASS](#lfo-bass).

### ARP: DRUMS, KIT, MIX, SENDS and VARY

A light drum kit, there to frame the stab: a glorified metronome rather than a drum machine. It plays with PLAY's groove
(TEMPO, SWING, a MIDI clock), from Tessera's ATLAS maps. At power-on it stays out of the echoes and the reverb, so
the delay belongs to the chords; SENDS lets the snare, hats and percussion in. It is off at power-on: turn DRUM BANK to start it.

While a drum page shows, the record clears a band inside its grooves and draws the bar's hits as spokes turning with
it: KICK the long ones, SNARE further out, HATS short ticks at the edge, PERC near the label. A solid spoke is an
accent, a dotted one a plain hit. The main record never shows them.

![The DRUMS page: the bar's hits as spokes](img/screen-drums.png)

**DRUMS**

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | DRUM BANK | **OFF**, **TECHNO**, **DUB** or **REGGAE**: the family of patterns. |
| 2 | DRUM X | Where on the bank's map: each place is a pattern, and in between they blend. |
| 3 | DRUM Y | The map's other direction. |
| 4 | DRUM DENSITY | How busy: low, only the strongest hits; high, the ghost notes too. PERC plays where KICK or SNARE nearly hit. |

**KIT**: KICK, SNARE, HATS, PERC. KICK picks its sound, soft to hard: **THUMP** (low-passed, felt more than heard),
**SOFT**, **DUB** (the first kick; at power-on), **PUNCH**, **DRIVEN** and **HARD** (driven hard and long, for dub
techno). PERC picks its sound: **TICK**, **WOOD** (at power-on), **LOW**, **TOM** or **SHAKER**. HATS goes from tight
(left: higher, shorter) to deep (right: lower, longer); 0 is the sound as made. SNARE picks its sound, all short and clicky: **BLOCK** (a high wood block),
**WOOD** (a low one), **CLAVE**, **STICK** (a cross-stick), **RIM** (a rimshot; at power-on) or **SNARE** (a tight,
snappy snare).

**MIX**: KICK LEVEL, SNARE LEVEL, HATS LEVEL, PERC LEVEL.

![SENDS: THROW on +SNARE, the snare and percussion into the echoes, while the drums play](img/screen-sends.png)

**SENDS** puts the drums into the echoes, as a dub engineer sends the rim shot into the tape delay. Each knob sits under
its part's level on MIX. The kick has none: it stays dry and keeps the low end clear. All off at power-on.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | THROW TO | What the THROW key (and CC 20) catches: **STAB**, the next stab, as at power-on; **+SNARE**, the next stab and the next snare hit; **SNARE**, only the next snare hit; **SPRING**, the next snare hit into a spring tank instead of the echoes (its size: SPRING, on COLOUR). A thrown snare goes into the echoes at full send, that one hit alone. With no drums playing (BANK OFF or the DRUMS key muted), THROW takes the stab. |
| 2 | SNARE SEND | How much of every snare hit goes into the echoes. |
| 3 | HATS SEND | How much of the hats. |
| 4 | PERC SEND | How much of the percussion. |

The drums' echoes go through everything the stab's do: the four lines, the feedback path, TAPE and COLOUR. The echoes
ring on when the drums are muted (the DRUMS key), so a mute leaves the snare's tail hanging.

**VARY** (ARP's fifth page) loosens the loop. All off at power-on, so the map plays as it is.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | EUCLID HATS | **MAP** (the map's hats), or **1/16** to **16/16**: that many hats spread as evenly as the bar allows (Euclidean). 4 gives the offbeats; 3, 5 or 7 lean across the beat. |
| 2 | EUCLID PERC | The same for the percussion: **MAP**, or 1 to 16 even hits. |
| 3 | EUCLID TURN | Moves the even hits along the bar, a 16th a step (0 to 15). The hats sit an eighth after the percussion. |
| 4 | DRUM FILL | **OFF**, or 1 to 10: every fourth bar, its last beat changes, a different change each time. Low: an extra kick or a snare on the last 16th. Higher, bigger ones too: kick and snare, a flam, a short snare roll, a drop to a lone snare, falling toms. |

DRUM FILL counts bars from PLAY, so the change always lands just before bar 5, 9, 13 and so on. Odd EUCLID HATS numbers against
the map's kick (5/16, 7/16) are the quickest way out of the loop's straight feel.

### GLO: PERFORM, FADERS, USB IN and MIDI out

PERFORM sets the macros ([Performance macros](#performance-macros)). FADERS links a MIDI controller ([MIDI](#midi)).
MIDI, PART and LANE (GLO a fourth, fifth and sixth time) send Soft Wax's clock and parts to other gear: see
[MIDI out](#midi-out).

**USB IN** (GLO a third time) puts a computer's audio into the dub. Connected over USB, the FM-1 shows up as a sound
device: play into **Soft Wax In** (a drum loop, a vocal, a whole track) and it goes through the four lines and the
reverb as the stab does. The computer can also record Soft Wax from **Soft Wax Out**.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | USB SEND | How much goes into the echoes (50 % at power-on). |
| 2 | USB REVERB | How much goes into the reverb. |
| 3 | USB DRY | How much you hear as it comes in (100 % at power-on). At 0, only its echoes. |
| 4 | USB LOW CUT | Keeps the lows out of the echoes and the reverb: OFF, then 31 Hz up to 1.6 kHz. The dry sound keeps them. |

## Presets

<p align="center"><img src="img/screen-presets.png" width="240" alt="The PRESETS page: SLOT, LOAD, SAVE and BOOT in the corners of the record"></p>

> **In short:** tap SAVE. KNOB 1 picks a slot, KNOB 2 loads, KNOB 3 saves. After slot 7 come ten built-in sounds to start from.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | PRESET | 1 to 7, your own slots: the label lists them, each `USED` or `EMPTY`. Then **A to J**, the built-in sounds (below). |
| 2 | LOAD | Turn right: the slot's preset comes in (`LOADED`). |
| 3 | SAVE | Turn right: `SURE?`. Turn right again within 1.5 s: `SAVED`. It replaces what the slot held. On a built-in sound it reads `LOCKED`: pick a slot of your own to keep a change. While PLAY runs it reads `ON STOP`: the sound is kept as it is at that moment and written to the FM-1's memory 1.5 s after you stop, because writing stops the sound for a moment. It loads straight away meanwhile; switch off before stopping and that save is lost. |
| 4 | POWER ON | **LAST**: the preset you last loaded or saved comes up at power-on. **INIT**: the built-in sound does. |

- **The built-in sounds:** A DUB STAB (the classic, on TAPE), B DEEP (m9, darker, CASCADE), C GLASS (FM, the PING
  route), D SKANK (ORGAN with REGGAE drums and the bass), E VOCAL (PHASE, a slow filter sway), F MALLETS (RESON in 4ths),
  G WORN (old tape: WOBBLE, AGE, DROPOUT), H STEPPERS (TECHNO drums and the bass), I WASH (slow, HALO),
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
  beside it: keep a copy. A Soft Wax backup doesn't restore onto Reel, nor Reel's onto Soft Wax.
- **While you play:** a load is made to leave the sound running. A save stops it for a moment, so save between songs.
- **Safety:** each save is checked after it is written. Don't switch off during a save: a power cut in that moment can lose presets 1-4 or 5-7, whichever half the save
  was in (the other half, and the FM-1, are fine).
- While a MIDI clock is followed, the clock's tempo wins over the preset's.
- **Older builds:** Reel's presets have their own format and place in memory since 2026-12-22 (the reels' notes in
  them). Presets saved by Reel builds before that, and Soft Wax's, don't load here, and builds before it don't see these.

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

<p align="center"><img src="img/screen-perform.png" width="240" alt="The PERFORM page: the record's label grown, with the macro DARK's four moves listed on it"></p>

**Change a macro:** open **PERFORM** (GLO). The record's label grows and lists the macro's four moves. KNOB 1 picks the
key, KNOB 2 which of its four knobs (marked on the label), KNOB 3 the setting it moves, KNOB 4 its depth (-100 % to
+100 %). FADERS and PRESETS list their slots on the label in the same way.

> **Try this:** hold SPIRAL and turn KNOB 1 all the way while the groove plays, then let go. The echoes run away
> and come back.

## Loops

<p align="center"><img src="img/screen-loop-rec.png" width="240" alt="Recording a loop: hits cut into the record's rim with the root letters C, F and G beside them, REC inverted in the corner"></p>

> **In short:** press REC, play roots in time, press REC again. PATTERN LOOP plays it back.

1. Press **REC** (its LED lights). PATTERN goes to LOOP, PLAY starts and the LOOP page shows.
2. Play white keys in time. Each root is heard and cut into the loop on the nearest QUANTISE place, as long as you
   hold it. The hits show as notches on the record's rim, with the root's letter where it changes.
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

<p align="center"><img src="img/screen-steps.png" width="240" alt="The STEPS page: the record stopped with one place under the needle and its length drawn along the edge"></p>

**SEQ: STEPS** edits the loop a place at a time, as you played it (not moved by QUANTISE). Stopped, the record stops
with the place under the needle. With PLAY on it turns with the loop, the bar playing's places going round; turn a
knob or press a key and it stops at PLACE for 2 seconds, so you see the place you're changing, then turns on.
Turning PLACE stopped, the needle ticks over each place it passes, and where it comes to rest the place's stab plays
briefly (the needle drop). A quick turn plays only where it stops.

Placing a stab here sets PATTERN (GROOVE) to LOOP, so PLAY plays what you placed.

The place's start is under the needle, so at 1:1 the label is upright. A stab sounds as its notch reaches the needle.
The bar across the edge, in white on coloured vinyl and dark on plain, is where the bar starts.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | PLACE | Turns the record a 16th a click, like scratching it. It goes round: past the loop's last place to 1:1, and back. A bar across the record's edge marks where the bar starts: under the needle at 1:1. |
| 2 | ROOT | The place's root. Turn fully left for none. A white key sets it too. Stopped, the chord plays when you stop turning, so you hear the new pitch. |
| 3 | LENGTH | How long the stab lasts. |
| 4 | VELOCITY | How hard. |

## MIDI

> **In short:** Soft Wax follows a MIDI clock, plays MIDI notes as chords, and takes CCs, over USB or the TRS MIDI
> input. It can also lead: MIDI OUT sends its clock and parts to the computer, or to up to four devices on a hub.

The FM-1's USB port is a USB device here: plug it into a computer. Other gear (a 16n, a keyboard, a sequencer) goes
into the **TRS MIDI input**.

- **Clock:** Soft Wax follows a MIDI clock's tempo. Start plays from the top, Continue from where it is, Stop stops,
  and Song Position is followed. The corner shows `USB CLOCK` or `TRS CLOCK`.
- **Notes**, any channel: a chord you play is a stab, and its lowest note is the root. With PLAY on and a pattern other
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
| 24-27 | HOLD line A, B, C or D (on at 64 and up) | 28 | MUTE DRUMS (on at 64 and up, at once) |
| | | 29 | MUTE BASS (on at 64 and up, at once) |

**FADERS** (GLO, pressed twice) has 32 slots, each linking a CC to a setting. At power-on, CCs 32-47 (a 16n's
faders) are on FEEDBACK, ECHO SEND, ECHO CUTOFF, ECHO RESO, ECHO DRIVE, CUTOFF, RESO, ENV AMOUNT, DRIVE, GRIT, ATTACK, RELEASE,
LFO DEPTH, REVERB, CHORUS and SWING. KNOB 1 picks the slot, KNOB 2 its CC, KNOB 3 the setting. IN shows the last CC
received. A FADERS link wins over a fixed CC.

**MIDI LEARN:** turn the knob you want, then hold **SAVE** and move the controller. Its CC now moves that setting.

### MIDI out

<p align="center"><img src="img/screen-midiout.png" width="240" alt="MIDI: CLOCK OUT ON, CHORDS OUT ALL, CHORD CH 1, LEVEL CC 7"></p>

MIDI out lets Soft Wax lead: a DAW, gear the computer passes MIDI on to, or up to four devices on a hub (with
[USB HOST](#usb-host) on), follow its tempo and play its parts. The stabs stay Soft Wax's, played into its echoes; the
bass, the pad and the drums can each go out on their own, to their own device and channel, with or instead of Soft
Wax's own sound. It goes out over USB only: the FM-1's TRS jack is an input. Everything is Soft Wax's at power-on: nothing goes out.

**MIDI** (GLO, pressed four times):

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | CLOCK OUT | **ON**: MIDI clock (24 a quarter note) at Soft Wax's tempo, to every device, all the time, so the other side keeps in step even when stopped. PLAY sends Start on the bar's first beat, and stopping sends Stop. While Soft Wax follows a clock it sends none of its own. |
| 2 | CHORDS OUT | **OFF**; **ALL** (the computer, or every device); or one device. Each stab's notes (from the keys, the groove, the loop, ANSWER's repeats and MIDI in) as notes; Soft Wax plays them as well. |
| 3 | CHORD CH | The stabs' channel, 1-16. |
| 4 | LEVEL CC | **OFF**, or the CC that MIXER's BASS, PAD and DRUMS levels send to a part that goes out (7 at power-on, MIDI's volume; **95** is an Elektron machine's track level). Sent when the level moves and when a part is first sent out, so the device starts where the mixer is. |

**PART** (GLO a fifth time) and **LANE** (a sixth):

| Knob | Setting | What it does |
| --- | --- | --- |
| PART 1 | BASS OUT | **SOFT WAX** (power-on: its own sound only); **MIDI** to ALL or one device, Soft Wax's bass silent; or **+** a device (**+ALL**, **+DIGITONE**): MIDI and Soft Wax's sound both. |
| PART 2 | BASS CH | The bass's channel (2 at power-on). |
| PART 3 | PAD OUT | The pad, the same. The pad's held chord goes out as notes: a note when the chord moves to it, held while the next chord keeps it, off when the chord leaves it; OCTAVE, PITCH and PAD NOTES included. With MIDI alone, or PAD LEVEL at OFF, Soft Wax's pad is silent and still follows the chords; it lets go two bars after the last stab. |
| PART 4 | PAD CH | The pad's channel (3 at power-on). |
| LANE 1 | DRUMS OUT | The drums, the same. |
| LANE 2 | DRUM LANES | **GM CH n**: every drum on one channel with General MIDI's notes (kick 36, hats 42, the snare and percussion by their sound; GM CH 10 at power-on). **CH n-n+3**: a lane each, on note 60: kick on n, snare on n + 1, hats on n + 2, percussion on n + 3, for a drum machine whose tracks each have a channel (set an Analog Rytm's BD, SD, CH and a percussion track to four channels in a row). |

A device shows by its name (**RYTM**, **DIGITONE**, **USB MIDI**) while it is plugged in, else as **DEV 1** to **DEV
4**. A device keeps its number: it gets the one it had, even after power-off and in another port of the hub. Every
note on gets its note off: a stab's when it ends or the next comes, a drum's after 50 ms. Muted parts send nothing.

These belong to the FM-1, not to a sound: presets and INIT leave them, and they are kept at power-off once they have
been left alone for a moment. With CHORDS OUT on, a DAW that echoes its MIDI input back to Soft Wax plays every stab
twice: turn off the track's MIDI thru (or input monitoring) for Soft Wax.

**Gear on the hub:** each device listens on its own channels, so give each part a device and a channel the device
plays on. An Elektron machine also has to take notes from USB (its MIDI CONFIG > PORT CONFIG). Its own clock and
notes come back to Soft Wax too: set its clock send off, or Soft Wax follows it.

### USB HOST

Hold **SAVE** and press **SEQ**: the USB-C port becomes the host of a USB MIDI device (a synth, a drum machine, a
USB-to-MIDI cable into DIN or TRS gear), as Tessera's USB HOST does. MIDI OUT's clock and notes then go to that
device instead of a computer, so Soft Wax is the clock master; the device's own MIDI (notes, a clock) comes in as from a
computer. Up to four devices, on a powered hub: each part goes to the one MIDI, PART and LANE name. The corner says what the port found: `HOST ON`, `MIDI OK` (a device found), `NO MIDI` (it isn't a USB MIDI
device), `LOW SPD` (too old a device: not supported) or `LOST`, and the foot reads `USB HOST` while one is connected
(`HOST: NONE` before). **SAVE + SEQ** again: `NO HOST`, back to the computer.

- **Power:** the FM-1 doesn't power the device. Give it its own supply or batteries, or use a powered USB hub: the FM-1
  into the hub's upstream port, the devices into the others, the hub's supply charging the FM-1 too. Up to four
  devices, behind up to two hubs.
- **Never kept:** every start is a device again, so the computer, the install page and updates always find the FM-1.
- **No computer meanwhile:** USB IN, Soft Wax Out and USB CLOCK need the computer and are off while the port is a host.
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

- **Watch the load.** ABOUT shows the audio's load, and so does the top left corner once it is high. The FM engine with many notes is the heaviest. If it
  gets too high, the oldest fading notes are cut short to make room. Held notes never are, so past 100 % with nothing
  left to cut, use fewer NOTES or another engine.
- **Dub mixing:** mute lines on LINES and bring them back. The loops keep running underneath.
- **TAPE and time changes:** with CHARACTER on TAPE, turn a line's TIME while it repeats. The echoes bend like a
  tape delay being pushed.
- **Long tails:** FEEDBACK high, HOLD on, then play over the frozen loop.
- **A worn record:** SURFACE's CRACKLE about a third, HISS a little, WARP up a touch. Everything, the echoes too, sounds
  as if it comes off an old pressing.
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

Soft Wax is made by Theo Dainis, GPL-3.0. Its four routable delay lines borrow the idea of Xaoc Devices' Samarkanda. The name is a nod to
Hard Wax in Berlin, with no connection to it; the *soft* is for software. Built on [Tessera](https://github.com/Rastapopolix/tessera).
