# Reel user guide

<p align="center"><img class="pix" src="img/screen-deck.png" width="240" alt="Reel's deck on the FM-1's screen: six reels as coloured rings round the centre"></p>

> [!WARNING]
> **Before you buy a USB hub: the FM-1 can't power your devices.** Its USB-C port was made for plugging into a
> computer, so when it hosts MIDI gear it puts no power on the cable. You need a **USB-C PD hub that does two things:
> it powers its ports from its own supply, and it passes power up to the FM-1 through its upstream port**, as it would
> charge a laptop. The FM-1 needs that power to find the devices. Many USB-C hubs made for laptops do only the second:
> they run their ports from the computer's power, so on the FM-1 the FM-1 charges but the ports stay dead and nothing
> shows up. A hub's box rarely says which kind it is, and a phone that charges from it proves nothing: the only sure
> test is the FM-1 itself.
>
> **Buy a hub known to work,** or from a shop that takes it back. To try one: plug in its power supply, the FM-1 into
> its upstream port (the one meant for a computer), USB HOST on, and a MIDI device into another port. The device should
> show up on the FM-1 within a few seconds. A device with its own power supply can plug straight into the FM-1, but some
> wait for 5 V from the host before they show up, even on batteries.
>
> **Hubs known to work:** Bonelk Vision USB-C to 6in1 Multiport Hub; Connectland AD-USB-C 9EN1-ALU (USB-C 9-in-1,
> 60 W PD); Belkin USB-C Multimedia Hub (F4U092). Found another one that works? Tell us on
> [GitHub](https://github.com/Rastapopolix/tessera/issues) and it goes on the list.

Reel is an ambient tape-loop firmware for the M-VAVE FM-1. It has six reels, each a loop of notes of its own
length, running past one tape head. The lengths share no common measure, so the loops meet in ever-changing
combinations, as Brian Eno's *Music for Airports* was made. The loops wear as they play: they darken, waver, lose
notes and fade, unless you freeze them. Reel can also make loops by itself (AUTO), and a short pulse can run under them.

This guide is for **v0.1-dev**, the test build. Reel is young, and it changes often. Save what you like as a
[preset](#presets): what you haven't saved is gone when you switch off.

**Which build you have:** test builds are numbered, one up at every change. The number is in the corner of the
power-on screen, on the ABOUT page (the last under GLO) and under the list on the PRESETS page, for example `BUILD 51`.
The install page shows the newest one's. Give the number when you report something.

> **In short:** play a phrase and press the first black key (**ADD**): it is a loop. Play another, press ADD again.
> Or hold **SAVE** and press **ARP** (AUTO) and press PLAY for a piece that plays itself. ALGORITHM turns the ring and brings a
> reel to the top, and the pages show and set that one. Tap **SAVE** to keep it all.

Contents: [Install](#install) · [First five minutes](#first-five-minutes) · [The deck](#the-deck) ·
[The keys](#the-keys) · [Making loops](#making-loops) · [Buttons and knobs](#buttons-and-knobs) ·
[The pages](#the-pages) · [Presets](#presets) · [A phrase that travels](#a-phrase-that-travels) · [Performance macros](#performance-macros) · [MIDI](#midi) ·
[Tips](#tips) · [Back to Tessera](#back-to-tessera)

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
4. The FM-1 restarts into Reel. For two seconds the six reels appear as rings of dots under the head, grow into
   dashes and drift apart, each at its own speed; then the main screen comes. You can
   play straight away: touch anything and the power-on ends.

<p align="center"><img src="img/screen-boot.png" width="240" alt="The power-on: the six reels as rings of coloured dashes under the head, drifting apart, REEL and the build in the middle"></p>

The FM-1 can take another firmware over USB at any time, from Reel as from Tessera. If an install was cut off, or Reel
doesn't start, hold **OCT-** alone while you switch on. The update mode starts (three short flashes of the key
lights): connect the USB cable and install again.

Your presets stay when you install a newer Reel.

## First five minutes

1. **Play something and keep it.** The white keys play the notes of a scale. Play a few, slowly, then press the first
   black key (F#, printed OP1): **ADD**. The middle of the screen says `ADD A`. Press **PLAY** and what you played comes round again.
2. **Add another.** Play a second phrase over it and press ADD again. It goes onto the next free reel, `ADD B`, with a
   length of its own, so the two never line up the same way twice.
3. **Or let it play itself.** Hold **SAVE** and press **ARP**: `AUTO ON`. With PLAY running, a loop appears at once and
   another every 8 bars, a note or two each, from the same scale.
4. **Choose a reel.** Turn **ALGORITHM**, on any page: right for A, B, C and on. The reel you
   choose has its letter inverted, and the screen takes its colour. This guide calls it the **reel at the top**. The pages under ARP, EDIT and ENV now show that reel, and the keys play
   its sound. Choosing changes nothing you hear from the reels, and the page you are on stays.
5. **Shape it.** Press **EDIT** for its SOUND, TONE, ATTACK and RELEASE. ARP twice for REEL 2: SPEED plays the reel
   slower and lower or faster and higher, as a tape does, and DRIFT lets it slide slowly against the others.
6. **Let it wear.** Press **ENV**: WEAR ages the reel each pass. It grows darker and less steady, drops notes, and
   fades away. The second black key (**FREEZE**) keeps it as it is.
7. **Keep it all.** Tap **SAVE** for the PRESETS page. Turn KNOB 3 right (`SURE?`), then right again: `SAVED`. A preset
   holds the reels and their notes with everything else.

> **Try this:** the third black key (**TWIN**) copies the reel at the top, running a little fast. The two start
> together, drift apart, and meet again many passes later: Steve Reich's phasing, done for you.

Pressed a key you didn't mean to? Hold **SAVE** and press **OCT-**: UNDO brings back the last thing you changed on the
tape.

## The deck

<p align="center"><img src="img/screen-deck.png" width="240" alt="The main screen: six rings, one inside the other, each in its own colour with its notes as thick arcs, one head from the top to the middle, the chosen reel's letter, sound and the bars played in the centre, a dial in each corner"></p>

The main screen is six rings under one tape head. Each ring is a reel.

| What you see | What it means |
| --- | --- |
| **A ring** | A reel's loop, from its splice (a mark across it) all the way round. A is the outermost, F the innermost, always. Each has its colour: A yellow, B blue, C pink, D green, E lilac, F teal. Every ring is one whole loop, so a long loop turns slowly. |
| **The head** (the line from the top) | Where every reel plays. What is to come is on its right. A reel in REVERSE turns the other way. |
| **Thick arcs** | Notes, as long as they last. A note is thickest while it sounds. On a DRUMS reel they are the hits. |
| **The letters** on the left | Each on its own ring. The one inverted is the **reel at the top**: the one the pages show and set, the one the keys play like, and the one REC records onto. Its ring is a solid line, and the screen's words are in its colour. |
| **The middle** | That reel's letter, its sound (what the keys play), and under it the bars played, or the tempo while stopped. The bars are inverted while Reel follows a MIDI clock. Filled in, with `REC`, while REC is armed. |
| **A word in the middle**, inverted | What just happened, for a moment: `ADD B`, `TWIN C`, `FROZEN`, `ERASED`, `INIT`, `UNDO`, `REDO`. `MUTED` stays while the reels are. `NO LOOPS`: you pressed PLAY and there is nothing on the tape yet. When the audio's load gets high it shows there too, for example `91%` (keep it under 100 %). |
| **The four corners** | The page's four knobs, a dial and its name each: knob 1 top left, 2 top right, 3 bottom left, 4 bottom right. |
| **Twelve faint dots** in place of a ring | An empty reel. |
| **Gaps in a ring** | Wear: the tape going as the reel ages. Many gaps: it will soon be gone. |
| **Bars at a letter**, a clamp at the ring's foot | That reel is FROZEN: it doesn't age. |

**While you turn a knob** on DECK or MIX, its name turns white in its corner, with the value beside the dial, and the rings stay.
Any other page opens for 8 seconds: the four knobs in a row, the one you turned in white with its name inverted, and
its full name at the foot (the button's pages when you change page). A long value is shortened to four letters
(`FWD`, `FILT`); while you turn its knob it is at the foot in full.

<p align="center"><img src="img/screen-reel2.png" width="240" alt="The REEL 2 page: four dials in a row, and under them the six reels as strips of tape running past the head"></p>

Under the knobs the rings are laid out as **tape**, a strip a reel, running past the same head: notes to come are outlines, a sounding note is
solid, and those gone by are dithered. What meets under the head sounds together. On the REEL page the chosen reel is large, its
notes at their pitch, with the other five thin beneath it.

**Longer, or shorter?** Hold **SAVE** and press **SEL** to change how long a page stays (PAGE TIME). It starts at
**8 S**; each press steps on: **STAY**, **2.5 S** (the deck back sooner), and round again; the middle names it for a
moment. With STAY the page's knobs are on the screen all the time. What only passes by (a macro key's four knobs, a
setting moved by a MIDI controller from another page) still goes after 2.5 seconds. The deck comes back by itself while REC
is armed, and for a moment when there is something to say (`ADD B`, `UNDO`). It is kept at power-off, as the look
is; presets and INIT leave it alone.

When PLAY stops, every reel winds back to its start, and PLAY starts them all together again.

**BRAKE:** hold SAVE and press PLAY while it runs, and the motor is cut. Over one beat the reels, the keys and the
echoes slow and sink in pitch, fading, and only the reverb rings on. Press PLAY during the brake to catch it.

<p align="center"><img src="img/screen-day.png" width="240" alt="The deck in the DAY look: the rings in dark inks on paper"> <img src="img/screen-mono.png" width="240" alt="The deck in MONO: reel C's ring in white, the others in grey"> <img src="img/screen-sunset.png" width="240" alt="The deck in SUNSET: the same rings in orange, pinks, lilac and yellow"> <img src="img/screen-ocean.png" width="240" alt="The deck in OCEAN: the same rings in blue, turquoise, greens and lilac"></p>

**Day and night, and the palette:** hold **SAVE** and press **GLO** to change the screen's look: NIGHT (on black) or DAY
(on paper). Hold **SAVE** and press **OCT+** for the next palette. **MOSAIC** is the one at power-on, described here.
**MONO** is the same screen in one ink: the reel at the top in white, the other five in grey. **SUNSET** and **OCEAN**
are the same rings in warmer and in cooler inks. The screen names the look and the palette for a moment. Both are kept at power-off; presets and INIT leave them alone.

## The keys

> **In short:** white keys play the reel at the top. The first four black keys are the moves ADD, FREEZE, TWIN and
> ERASE, the next five are performance macros, the last two mute the reels.

The FM-1's 27 keys run from F to G.

**White keys** play notes, sounding as long as you hold them, in the sound of the reel at the top (its VOICE, level,
pan and sends). What they play is **KEYS MODE** (SEL):

| KEYS MODE | A white key plays |
| --- | --- |
| **SCALE** (at power-on) | A note of the scale: the leftmost key is KEY's note, and there are no wrong ones. |
| **NOTES** | The note it is, F to G. |
| **CHORDS** | A chord on that note, the one on the CHORD page. Every note of it goes onto the tape. |

On the PULSE and STEPS pages (SEQ) the keys play the pulse's sound instead.

**OCT-** and **OCT+** move the keys an octave down or up (their LEDs show it). Held, they are modifiers instead: OCT-
and a knob is FINE, OCT+ and a knob its help. A quick tap (under 0.4 s) moves the octave, so holding OCT- never does.

**Black keys**, left to right, with the label printed on the FM-1 over each. The first four act on the reel at the top:

| Key | Printed | Name | What it does |
| --- | --- | --- | --- |
| 1 (F#) | OP1 | **ADD** | What you just played becomes a loop, sounding as you played it: on the reel at the top if it is empty, else on a free one, which comes to the top. Lit when there is something to add. With **SAVE** held: what it heard is forgotten, for a new take. |
| 2 (G#) | OP2 | **FREEZE** | The reel stops ageing where it is, or ages again. Lit while it is frozen. With **SAVE** held: all of them. |
| 3 (A#) | OP3 | **TWIN** | The reel copied onto a free one, running a little fast (TWIN DRIFT, on REC), so the two drift apart and back. With **SAVE** held: the copy runs the other way ([REVERSE](#reverse)). |
| 4 (C#) | OP4 | **ERASE** | The reel's tape taken off. Its sound, level and pan stay for the next loop. With **SAVE** held: INIT ([below](#buttons-and-knobs)). |
| 5-9 | OP5, OP6, PIT, GLO, MONO | **Macros** | AGE, TAPE, SPACE, SPEED, DARK, in that order. Hold one and turn the knobs ([Performance macros](#performance-macros)). |
| 10 (D#) | POLY | **MUTE** | Every reel falls silent, or comes back. They run on meanwhile, and the keys and the pulse still sound. |
| 11 (F#) | (none, the last) | **TWINS** | The twins alone fall silent, or come back, so the phasing drops in and out. |

ADD and TWIN take an empty reel first, then the most worn one. A **frozen reel is never taken**: with every reel frozen
they say `NO REEL`, and AUTO waits. A DRUMS reel is never taken either. UNDO (SAVE + OCT-) takes back ADD, TWIN, ERASE and a recording.

## Making loops

There are four ways to put a loop on a reel: play it and keep it (ADD), record it (REC), write it a note at a time
(the REEL page), or let Reel make it (AUTO).

**Each reel's own length:** a reel that gets its first note takes its own length in beats, A 13, B 17, C 19, D 23,
E 29 and F 31. They are primes, so no two ever line up, yet they follow the tempo and a MIDI clock. At 70 BPM, 17 beats
is 14.6 seconds and 31 beats 26.6.

All six reels share room for 88 notes. When it is full, a new note is left out and the screen says `FULL`.

### ADD: keep what you just played

Reel always listens. Press ADD and what you played in the last stretch, as long as the reel's own length, becomes a
loop, placed as you played it, starting at your first note. It takes the sound, tone, level and sends you played it with; its
place in the stereo field and its WEAR are the reel's own. Each note is added once: the next ADD is what you play
next. The loop goes on from where the phrase is, so it comes round in
time. To tidy your timing, turn the reel's [QUANTISE](#quantise), before you play or after.

**Didn't like the take?** Nothing goes on the tape until you press ADD, so just play again. But ADD takes all you played
in the reel's length, so the end of the take you didn't want can come along. Hold **SAVE** and press **ADD** first: what
it heard is forgotten (`FORGOT`, and its light goes out), and the next take starts clean. (AUTO's REPLY still answers
your last phrase.)

### REC: record onto the reel at the top

<p align="center"><img src="img/screen-rec.png" width="240" alt="Recording: REC armed onto reel A, the middle filled in its colour, REC under its letter"></p>

**REC** arms the reel at the top, from any page (but PULSE and STEPS, where it records [the pulse](#the-pulse)). Its LED
lights, and the middle of the deck fills in, with the reel's letter and `REC`. PLAY starts if it was stopped. Every note
goes onto the tape where it is at that moment, as you play it, held as long as you hold the key, and
comes back on the next pass (on a grid, if the reel's [QUANTISE](#quantise) is on). Recording onto a reel that has notes adds to them. **REC** again, or stopping PLAY, ends
the take. UNDO takes the whole take back.

What you hear is what the tape gets: record onto a reel at another SPEED and the notes come back at the pitch you
played.

**REC LENGTH** (SEQ, the REC page) is what an empty reel's loop becomes:

- **ODD** (at power-on): its own length, A 13 to F 31 beats.
- **BEATS**: open while you record. It starts at your first note and ends where you press REC again, rounded up to the
  next whole beat.
- **FREE**: the same, just as played. Its ring draws itself as you record.

With [LAYERS](#layers) on, closing the loop doesn't end the take: you go straight on over it.

### Write it a note at a time

<p align="center"><img src="img/screen-head.png" width="240" alt="The REEL page stopped: HEAD at 1:10, a white box on the tape where PITCH writes"></p>

With PLAY stopped, the [REEL page](#arp-reel)'s HEAD winds the tape past the head a 16th a click. PITCH writes a note
in the white box and NOTE LENGTH sets how long it is held.

### AUTO: a piece with no hands

<p align="center"><img src="img/screen-auto.png" width="240" alt="The AUTO page: AUTO ON, ARAT, DENS and ARNG"></p>

AUTO makes loops by itself while PLAY runs: a note or two each, on lengths that don't line up. Turn it on or off from
any page with **SAVE + ARP**, or on its page ([SEQ: AUTO](#seq-auto)).

A loop comes at once, then another every AUTO RATE bars, each on an empty reel, or else in place of the most worn one
(never a frozen one). It takes the reel's own length and sound, long notes (2 to 6 beats) on beats, from the KEYS
page's SCALE and KEY, and a place in the stereo field. If the reel's WEAR is OFF it gets a little, so old loops fade as
new ones come.

Each note is picked by itself, unless [AUTO 2](#seq-auto-2) says otherwise: **WALK** writes a line that moves from note
to note, and **REPLY** answers the last phrase you played with a changed copy of it.

### Wear

<p align="center"><img src="img/screen-worn.png" width="240" alt="Worn reels: rings with gaps in them, F with the bars and the clamp of a frozen reel"></p>

Each pass, a reel ages by its WEAR (ENV): at 100 % it is worn out in about 40 passes, at 5 % in about 800. As it ages,
more and more:

1. **Tone loss:** its notes darken.
2. **Wavering:** each note comes in a little out of tune and sways as it holds, a slow sway with a faster flutter on it.
3. **Dropouts:** notes go missing or are cut short, as oxide flakes off.
4. **Ghosts:** past a quarter of its life, a faint ghost of each note sounds a beat early, as a tape's print-through does.
5. **Gone:** it fades, and when it is worn out the reel is erased and free again. (Not while you record onto it.)

The AGEING page sets how much of each. On the deck its ring goes missing in places. FREEZE stops the ageing, and AGE turned
back makes the tape newer again. The age is kept in a preset.

### Layers

Two tape machines and one long loop: what you play comes round again a little quieter and darker each time, while you play
the next thing over it. It is how Robert Fripp and Brian Eno made *No Pussyfooting*, and Fripp his Frippertronics.

1. Choose an empty reel. On **ENV**, a third time, turn **PASSES** to 12. On SEQ, set **REC LENGTH** to FREE.
2. Press **REC** and play a long note or two. Press **REC** again where the loop should come round: it closes, and you are
   still recording.
3. Keep playing. Each note fades by itself, so the newest is always the clearest. **REC** once more ends the take, and what
   is there goes on fading until the reel is empty.

- Each pass takes the same step down, about 36 dB in all: 3 dB a pass at 12, 9 dB at 4. The top end goes with it, and the
  pitch wavers more; the AGEING page's TONE LOSS and WAVER set how much. Notes never drop out, and there are no ghosts.
- On the ring and on the tapes under the knobs a note thins as it fades, then breaks up.
- **FREEZE** holds every note as it is, and you can still play over them. AGE shows how old the notes are together; turned,
  it ages them all, and back at NEW they are all new again. WEAR does nothing while PASSES is on.
- The six reels share 88 notes. With the tape full, a new note on this reel takes the place of its own most faded one.
- The other reels stay as they were, so a fading reel can drift against a loop that doesn't fade. AUTO and ADD never take
  it for a new loop.
- PASSES back to OFF: the notes that are left play at full level again.
- A preset keeps PASSES, REC STAYS and how far each note has faded. A Reel from before LAYERS plays such a preset as
  ordinary loops, and saving it there loses them.
- A DRUMS reel has no layers.

### The pulse

<p align="center"><img src="img/screen-loop-rec.png" width="240" alt="Recording the pulse: a row of sixteen places, a post for each note with its letter over it, REC inverted at the top and the foot"></p>

The pulse is a short loop of 1, 2 or 4 bars under the long reels, on the beat, with a sound of its own. It is empty at
power-on, and an empty pulse plays nothing.

On the PULSE and STEPS pages (SEQ) the screen shows **all of the pulse**, in white: a row for each bar, sixteen places in each, a dash on
every beat. A note is a post, as high as it is hard. The line along its foot is how long it lasts, and its letter is over it where the note
changes (with 4 bars there is no room for letters). A small pointer under the row shows the place that plays; while you record it is a dotted line.

1. Press **SEQ** until PULSE shows, then **REC**. PLAY starts.
2. Play in time. Each note lands on the nearest QUANTISE place, one note a place, as long as you hold it.
3. Press **REC** again. It plays on.

In CHORDS mode a place plays the CHORD page's chord on its note, so changing CHORD changes the pulse too. PULSE LEVEL
on MIX sets how loud it is, and OFF is its mute. STEPS edits it a place at a time ([SEQ: STEPS](#seq-steps)).

## Buttons and knobs

> **In short:** each button opens its own pages. Press it again for its next page. Hold it to see them all and turn any knob to
> pick one. Hold OCT+ and turn a knob to read what that knob does.

### Help on the FM-1

<p align="center"><img src="img/screen-pages.png" width="240" alt="SEQ held: its pages in a list, REC to STEPS, and beside them the four knobs of the one chosen"> <img src="img/screen-help.png" width="240" alt="OCT+ held and a knob turned: its card, what the setting does"></p>

Nothing you do while holding a page button or OCT+ changes the sound, so it is a safe way to look around.

- **What does this knob do?** Hold **OCT+** and turn the knob. The screen becomes a card that explains it. The
  setting stays as it was. Let go to close it. ALGORITHM and PRESETS have cards too. OCT+ held for help doesn't move
  the octave: a plain tap moves it up as the button comes up.
- **What does this black key do?** Hold **OCT+** and press it. Its card shows, titled with the label printed on the
  key (`OP1: ADD` to `POLY: MUTE`, and `LAST: TWINS` for the unlabelled one), and the key does nothing. A macro key's card names the four settings its knobs move, as PERFORM has them now.
- **What pages are there?** Hold the page's button for a moment. All its pages show in a list,
  with the chosen one's four knobs beside it, as they are set. Turn
  **SELECT** or any knob either way to pick one, and let go.
- **What does SAVE do?** Hold it for half a second to see everything it does with the other controls. Turn **SELECT**
  to read on: there are two cards.
- **More than fits:** when a card says `1/2 >` at the foot, there is more. Keep turning the same knob (SELECT on SAVE's
  card) to read on, and back to go back.
- While you turn a knob, its full name shows at the foot of the screen.

A tap on a button you are already on moves to its next page as you let go.

**ABOUT** is the last page under GLO: the build, the audio's load, how many cores are running, the battery (LOW, 1 to 3
BARS, or ON USB POWER; BATTERY LOW comes up once by itself), and the credits. Turn
KNOB 1 right for MONITOR, then a code that opens this manual on your phone, or left for the maker's mark: the herdboy riding the ox
home, playing his flute.

<p align="center"><img src="img/screen-about.png" width="240" alt="ABOUT: Reel, its build, the load, by Theo Dainis, built on Tessera and Melodee, GPL-3.0"> <img src="img/screen-about-code.png" width="240" alt="ABOUT with KNOB 1 turned further right: a QR code of the manual"> <img src="img/screen-about-mark.png" width="240" alt="ABOUT with KNOB 1 turned left: the maker's mark, a herdboy riding an ox and playing a flute"></p>

**MONITOR** is KNOB 1 one step right of ABOUT's words, or two while USB HOST is on: the last MIDI message in and out
(a note with its velocity, a CC with its value, and the channel; never the clock's pulses), then the last line sent to crow and the
last one from it. Look here first when something is silent: if a note you play shows under MIDI IN, it arrives.

<p align="center"><img src="img/screen-monitor.png" width="240" alt="MONITOR: MIDI IN C3 ON 100 CH1, MIDI OUT C4 ON 96 CH2, and a line to and from crow"></p>

| Control | What it does |
| --- | --- |
| **SELECT** | Steps through the pages of the button you're on, stopping at the first and last. It never jumps to another button's pages. |
| **KNOB 1-4** | The four settings of the page that shows. |
| **ALGORITHM** | Chooses the reel, from any page: right for A, B, C and on to F, then round again. (With the SUNSET and OCEAN palettes the ring of reels turns the way the knob does, and the reel you want comes to the top, under the pointer.) The page stays, and for a moment the foot names the reel and its sound. PRESETS beside it changes that sound. |
| **PRESETS** | The SOUND of the reel at the top, from any page. VOICE's four dials show with it: turn one of KNOBS 1 to 4 while they are up and you are on VOICE. |
| **MASTER** | Volume. |
| **HOME** | DECK, MIX, MIX A-D, MIX E-F: the whole deck, and the levels |
| **ARP** | REEL, REEL 2, REEL 3, REEL ARP: the reel at the top |
| **EDIT** | VOICE: how that reel sounds. On a DRUMS reel, then DRUMS, KIT, LEVELS, SENDS, VARY, FEEL |
| **ENV** | WEAR, AGEING: how it wears; LAYERS: its notes fading one by one (ATTACK and RELEASE are on EDIT) |
| **LFO** | SWAY: slow movement on every reel |
| **FX** | ECHO, SPACE, TAPE: the echoes, the reverb, the whole mix |
| **SEQ** | REC, CLICK, AUTO, AUTO 2, PULSE, STEPS: how loops are made, and the pulse |
| **SEL** | KEYS, CHORD: what the keys play |
| **GLO** | PERFORM, FADERS, USB IN, MIDI, CROW, JF, ABOUT |
| **PLAY** | The reels and the pulse on and off. Lit while they run. |
| **REC** | Records onto the reel at the top ([REC](#rec-record-onto-the-reel-at-the-top)). On PULSE and STEPS: into the pulse. |
| **SAVE** (tapped) | The PRESETS page; tapped again, back to the page before ([Presets](#presets)). Lit while it shows. |

**SAVE held**, and then:

| Press | What it does |
| --- | --- |
| REC | TAP: press in time, a few times, and the tempo follows (40-240 BPM). A MIDI clock overrides it. |
| OCT- | UNDO, and again REDO |
| LFO | LIGHTS: how bright the buttons are that aren't lit. OFF, LOW, MID, HIGH, then the same with the keys glowing too (LIGHTS+KEYS). Kept at power-off |
| EDIT | SCREEN OFF: the screen goes dark after 5, 15, 30 or 60 MIN untouched, or NEVER. The sound, MIDI and crow go on; the first touch only brings the screen back. It stays on while a take records. Kept at power-off |
| ADD (OP1) | Forget what ADD heard: the next take starts clean (`FORGOT`) |
| ERASE (OP4) | INIT; twice: a new, empty tape |
| FREEZE (OP2) | Every reel frozen, or all thawed |
| TWIN (OP3) | A twin running the other way (`RTWIN`, [REVERSE](#reverse)) |
| ARP | AUTO on or off |
| PLAY (while it runs) | BRAKE |
| GLO | The other look: NIGHT or DAY |
| OCT+ | The next palette |
| SEQ | [USB HOST](#usb-host) on or off |
| LOOP LENGTH (KNOB 3 on REEL 2), turned | [Trim](#trim-a-loop): cuts the loop instead of stretching it |
| a MIDI controller, moved | MIDI LEARN |

A button's LED is lit while one of its pages shows. Coming back to a button opens the page it last showed.

- **FINE:** hold **OCT-** and turn KNOB 1-4. Smooth settings (levels, sends, tones, wear, sway, echo, reverb, tape) move
  in eighths of a step. The reel's own settings move in whole steps only. A plain turn moves whole steps again.
- **INIT:** hold SAVE and press ERASE (OP4). Every setting goes back to power-on's. The reels, the pulse, the FADERS
  links and your saved presets stay. Press ERASE again while the screen still says `INIT` and the reels and the pulse are
  emptied too: `NEW TAPE`. UNDO brings it all back.
- **UNDO:** hold SAVE and press OCT-. It takes back the last INIT, preset load, ADD, TWIN, ERASE, recording, CLEAR of the
  pulse, or macro move you kept, whichever came last, even after more playing. Press it again to redo. The screen shows
  `UNDO`, `REDO`, or `NO UNDO` when there is nothing to take back. There is one step only, and it is gone at power-off.
  Undoing a move on the tape puts all six reels back as they were just before it. (A note written with PITCH, or a
  knob turned, isn't a step of its own.)

## The pages

Each page has four knobs, KNOB 1 to KNOB 4 from left to right.

**Whose setting is it?** The pages under ARP, EDIT and ENV's WEAR show and set the **reel at the top**: turn ALGORITHM and they
show the next one's. DECK AGE and every other page are for the whole deck. FREEZE, AGE and the rest of a reel's own
settings are part of the tape, and a preset keeps them with it.

On the screen each setting shows four letters, and no two settings share them.

### HOME: DECK

The deck as a whole, at power-on's page.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | DECK SPEED | Every reel's speed at once, pitch and time together, gliding there as a motor does. HALF to DOUBLE in semitones, NORMAL in the middle. The keys and the pulse stay as they are. |
| 2 | DECK TONE | Opens or darkens everything's TONE together. AS SET in the middle. |
| 3 | ECHO | How much goes into the echoes, over each reel's own ECHO SEND. |
| 4 | REVERB | How loud the reverb is. |

### HOME again: MIX

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | REELS LEVEL | All six reels together. Each one's own is REEL LEVEL. |
| 2 | PULSE LEVEL | The pulse. OFF: its mute. |
| 3 | KEYS LEVEL | What you play. |
| 4 | USB LEVEL | The computer's sound as it comes in ([USB IN](#glo-perform-faders-usb-in-midi-out-crow-crow-in-jf-and-w)). At OFF, only its echoes and reverb. |

### HOME a third time: MIX A-D, and MIX E-F

<p align="center"><img src="img/screen-mixad.png" width="240" alt="The MIX A-D page: the levels of reels A, B, C and D round the deck"></p>

A mixer for the six reels, whichever is at the top: KNOBS 1 to 4 are **A, B, C, D**, and on the next page **E, F**, the
**pulse** and the **keys**. A to F are each reel's own REEL LEVEL; the last two are MIX's PULSE LEVEL and KEYS LEVEL, here
again so that every level is on two pages. A MIDI controller can have a fader for each ([FADERS](#midi)).

### ARP: REEL

<p align="center"><img src="img/screen-ring.png" width="240" alt="The REEL page just after ALGORITHM chose reel B: the dials LVL, HEAD, PTCH and NLEN, B's tape large with its notes at their pitch, the other five thin under it"></p>

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | REEL LEVEL | How loud the reel at the top plays. ALGORITHM picks the reel. |
| 2 | HEAD | Stopped: winds the top reel's tape past the head, a 16th a click (past its end to its start), to the place you write. Playing: slips that loop a 16th a click against the others (`SLIP`), Reich's phasing by hand. |
| 3 | PITCH | The note at the head. Turned up from NONE it writes a note there, at the last pitch you wrote (C4 at first); then it is that note's pitch. Back to NONE: the note is gone. |
| 4 | NOTE LENGTH | How long the note at the head is held, in 16ths. |

### ARP again: REEL 2

<p align="center"><img src="img/screen-reel2.png" width="240" alt="The REEL 2 page: SPD, DRFT, LOOP and DIR"></p>

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | REEL SPEED | The reel's speed, as a tape's: pitch and time together. HALF is an octave down and twice as long, DOUBLE an octave up and half as long, and the steps between are semitones. NORMAL in the middle. A reel at another speed has passes of another length, so it moves against the others. |
| 2 | DRIFT | Runs the reel a little fast, up to 1 %, so it slides slowly against the others. OFF: in step. |
| 3 | LOOP LENGTH | The reel's loop, 1 to 170 beats. Its notes stretch or squeeze with it. On an empty reel: just its length. With **SAVE** held it cuts instead ([below](#trim-a-loop)). |
| 4 | DIRECTION | FORWARD, or REVERSE: the reel plays backwards, as a tape turned round ([below](#reverse)). |

#### Trim a loop

To loop just what you played, without the empty tape after it, hold **SAVE** and turn **LOOP LENGTH** one click left. The
loop ends at the beat where its last note ends, and nothing is stretched. Turn on, a beat a click, to cut more. Turn back
right before you let go of SAVE and what you cut comes back; further right adds empty tape. UNDO takes the whole turn
back. (A DRUMS reel keeps its bars.)

#### REVERSE

A reversed reel plays its loop as a mirror: the last note first, each note's end where its start was. And each note is
turned round as a tape's would be: it swells in over what was its RELEASE (up to 4 seconds, starting that much early)
and stops as quickly as it began, so a bell or a piano comes back as that sucked-in, backwards sound. Its ring turns the
other way on the deck. The keys still play the reel's sound forwards.

- **REC** onto a reversed reel writes each note at the mirror, so it comes back when you played it, swelling in. **ADD**
  puts your phrase on as you played it, and a reversed reel then plays it backwards: play a phrase, ADD it, turn
  DIRECTION to REVERSE.
- DIRECTION belongs to the reel, as its sound does: ERASE keeps it, and a preset saves it.
- **SAVE + TWIN** makes a twin running the other way: the loop and its mirror together, drifting apart and back.

### ARP a third time: REEL 3

<p align="center"><img src="img/screen-reel3.png" width="240" alt="The REEL 3 page: PAN, ESND, RSND and RQNT"></p>

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | REEL PAN | Where it sits, from L10 to MID to R10. |
| 2 | ECHO SEND | How much of it goes into the echoes. |
| 3 | REVERB SEND | How much of it goes into the reverb. |
| 4 | REEL QUANT | OFF, 1/16, 1/8 or 1/4: the reel's notes play on the nearest 16th, 8th or beat of its loop ([below](#quantise)). |

#### QUANTISE

A reel plays what you played, as you played it, until you turn its QUANTISE. Each reel has its own, so one tight loop can
run under five loose ones.

- **After recording:** turn it and the notes move to the grid as they play. The tape keeps them where you played them,
  so OFF is your playing again. With PLAY stopped, the tape shows them as played, where HEAD finds them.
- **Before recording:** set it first, then play. **REC** and **ADD** start the loop on the pulse's own grid, so a first
  note a little early or late doesn't put the whole loop out. You hear each key as you press it; the tape plays it on
  the grid from the next pass. If ADD puts your phrase on another reel, QUANTISE goes with it.
- The grid is the loop's, from its splice. With REEL SPEED at NORMAL, DRIFT off and a loop of whole beats it stays in
  step with the pulse and the other reels. At another speed, or drifting, the loop is even in itself and slides.
- It moves where notes start, not how long they last. Two of the same note on one place sound once. On a REVERSE reel,
  it is each note's end, its loudest, that lands on the grid.
- ERASE keeps it, TWIN copies it, and a preset saves it. It does nothing to a DRUMS reel, which is on the grid already.

### ARP a fourth time: REEL ARP

<p align="center"><img src="img/screen-reelarp.png" width="240" alt="The REEL ARP page: ARP at 1/8 and ORDR on UP"></p>

Notes held together on the reel play one at a time, for as long as they are held on the tape. When a note's length runs
out it leaves the arpeggio, and when the last one ends it stops. The tape isn't changed: OFF, and the chord is back.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | REEL ARP | OFF, or a note every 1/4, 1/8, 1/8T, 1/16, 1/16T or 1/32 (T: triplets). |
| 2 | ARP ORDER | UP, DOWN, UP DOWN, PLAYED (as the notes went on the tape) or RANDOM. |

- Play a long chord, ADD it, then turn REEL ARP. Each reel has its own, so several can run at different rates.
- The steps are the loop's, from its splice, and the reel's SPEED moves them too. The count starts again when a new note
  comes in, so a loop goes the same way every pass (but RANDOM). A very short note still gets one step.
- It suits BELL, FM and SINE. With a slow ATTACK, each note opens in under half a step, so it can be heard. A shorter
  RELEASE keeps the notes apart.
- You hear it from the tape, not from the keys. If you record with it on, it starts on the next pass.
- MIDI, crow, Just Friends and W/ get the arpeggio too. ERASE keeps the setting, TWIN copies it, ADD takes it along to
  another reel, and a preset saves it. It does nothing to a DRUMS reel.

### EDIT: VOICE

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | REEL SOUND | **PAD** (two detuned saws), **SINE**, **FM** (an electric piano), **FILTER** (two saws, each note's filter opening and closing), **ORGAN**, **BELL** or **REED** (a harmonium). They are matched in level, so changing one doesn't jump. Last, **DRUMS**: a groove in place of the reel's notes ([below](#drums-a-groove-on-a-reel)). |
| 2 | TONE | How bright it is. |
| 3 | ATTACK | How slowly each note comes in: 2 ms to 4 s. |
| 4 | RELEASE | How long each note takes to fade: 50 ms to 13 s. |

### DRUMS: a groove on a reel

<p align="center"><img src="img/screen-drums.png" width="240" alt="The DRUMS page: BANK, X, Y and DDEN, and the groove on the tape, a lane each for hats, percussion, snare and kick"></p>

There are no drums in Reel until you ask for them. Turn a reel's SOUND all the way right to **DRUMS** and that reel plays a groove
instead of notes, with its own quiet kit. Turn SOUND back and it is gone, and the reel's notes play again.

The groove isn't recorded: it is worked out as it plays, from a map of patterns (Tessera's ATLAS, after Mutable
Instruments Grids). But the reel is still a tape, so everything you do to a loop, you can do to it:

- **SPEED** plays it slower and lower, or faster and higher. HALF makes a dusty, dragging groove out of any of them.
- **DRIFT** and **TWIN** slide two copies of the groove against each other. Try it with the MINIMAL bank.
- **DIRECTION** at REVERSE plays the bar's hits in the opposite order (the hits themselves aren't turned round).
- **WEAR** and **AGE** take off the top end and lose hits. FREEZE keeps it as it is.
- **TONE**, **LEVEL**, **PAN**, the sends and the mutes work as for any sound. ATTACK and RELEASE do nothing here (`-`).
- **LOOP LENGTH**: an empty reel gets four bars; a loop goes up to the next whole bar. Set another length, 15 beats say,
  and the groove starts again early each time.

With the DRUMS reel at the top, the white keys play its kit: kick, snare, hats, percussion, and so on up. A MIDI
keyboard plays them on General MIDI's notes. REC and ADD don't work on it (they say `DRUMS`). REELS OUT sends
the hits as General MIDI notes (36, 38, 42, 56), and [crow](#crow-just-friends-and-w) can send a trigger for each drum. Just Friends and W/ leave them out.

Press **EDIT** again for the groove's pages. They are there only while a DRUMS reel is at the top. Their settings are shared: two
DRUMS reels play the same groove and kit, each at its own speed and level.

**DRUMS**

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | DRUM BANK | The family of patterns: **AMBIENT** (a pulse, clicks, brushes), **DUB** (one drop to steppers), **AFRO** (rim figures over a shaker), **DOWNTEMPO**, **HALFTIME**, **MINIMAL** (short figures made to slide against a TWIN), **GAMELAN** (a gong, a time-keeper, interlocking parts) or **MOTORIK** (the steady krautrock beat). |
| 2 | DRUM X | From the pattern's bones (left) to its fullest (right). |
| 3 | DRUM Y | Through the bank's five feels, blending from one to the next. |
| 4 | DRUM DENSITY | How many hits play: low, only the strongest; high, the ghost notes too. 0: none. |

**KIT**

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | KICK SOUND | **THUMP** (felt more than heard), **SOFT**, **DUB**, **PUNCH**, **DRIVEN** or **HARD**. |
| 2 | SNARE SOUND | **BLOCK**, **WOOD**, **CLAVE**, **STICK**, **RIM** or **SNARE**. |
| 3 | HATS SOUND | From -10, short and high, to +10, long and deep. |
| 4 | PERC SOUND | **TICK**, **WOOD**, **LOW**, **TOM** or **SHAKER**. |

**LEVELS**: KICK LEVEL, SNARE LEVEL, HATS LEVEL and PERC LEVEL.

**SENDS**: SNARE SEND, HATS SEND and PERC SEND, on KNOB 2 to 4: how much of the reel's own ECHO SEND and REVERB SEND each one
gets. The kick has none, so the low end stays clear.

**VARY**

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | EUCLID HATS | **MAP** (the pattern's hats), or 1 to 16: that many, spread evenly over the bar. 3, 5 or 7 lean across the beat. |
| 2 | EUCLID PERC | The same for the percussion. |
| 3 | EUCLID TURN | Moves the even hits along the bar, a 16th a step. |
| 4 | DRUM FILL | OFF, or 1 to 10: the last beat of every fourth bar changes, a different change each time. Higher: bigger ones. |

**FEEL**

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | KICK TUNE | **KEY**: the kick on KEY's root, under the reels. **KEY-12** to **KEY+12**: semitones from there. **OFF**: the pitch each kick was made at. |
| 2 | SWING | How late every other 16th comes. |

### ENV: WEAR

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | WEAR | How fast the reel ages, each pass ([Wear](#wear)). OFF: it never does. |
| 2 | AGE | How worn it is now, from NEW. Turn it up for an old tape at once, or back for a newer one. |
| 3 | FREEZE | FROZEN: it stops ageing where it is (bars show at its letter), and no new loop takes its place. The same as the FREEZE key. |
| 4 | DECK AGE | Makes **every** reel sound older than it is. Turned back, they are as they were. |

### ENV again: AGEING

How much of each thing age does, on every reel. 50 % at power-on.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | TONE LOSS | How much of the top end goes. |
| 2 | WAVER | How much the pitch wavers. |
| 3 | DROPOUTS | How often notes go missing or are cut short. |
| 4 | GHOST | How much a worn note is heard faintly a beat early. |

### ENV a third time: LAYERS

<p align="center"><img src="img/screen-layers.png" width="240" alt="The LAYERS page: PASS at 12 and STAY ON; on reel A's tape the older notes are thinner, the oldest broken"></p>

The notes of the reel at the top fade one by one, so you can keep playing onto it ([Layers](#layers)).

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | PASSES | How many times each note comes round before it is gone: 2, 3, 4, 6, 8, 12, 16, 24, 32, 48 or 64. **OFF**: the reel wears as a whole, by its WEAR. |
| 2 | REC STAYS | With PASSES on and REC LENGTH at BEATS or FREE. **ON**: REC again closes the loop and goes on recording over it; once more ends the take. **OFF**: closing it ends the take. |

### ENV a fourth time: SHED

A worn reel drops notes. With SHED up, a note it drops can come off its tape for good and stick to another reel, where that
reel's head is. From then on it plays there, at the pitch it had, a little fainter each time it moves. So one loop wears into
another, and a piece moves on as it falls apart.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | SHED | How often a dropped note moves. **OFF**: never, it is only missing for that pass. 100 %: every time. |
| 2 | SHED TO | Where it lands. **NEXT**: the next reel round with a loop on it. **ANY**: any of them. |

- **It needs wear:** WEAR on the reel, or DECK AGE, and some DROPOUTS on AGEING.
- **Notes leave** a reel that wears, but not a FROZEN one, one with PASSES or REEL ARP on, or the one you are recording onto.
- **They land** on a reel with a loop. Never on an empty, a FROZEN or a DRUMS one, or the one you are recording onto.
- No note is lost by it, and the 88 notes are never exceeded. A note with nowhere to go stays where it is.
- When a reel's last note has gone, the reel is empty and free.
- A preset keeps both settings, and the notes where they are.

> **Try this:** a busy phrase on A with WEAR at 60 %, one long note on B and one on C with WEAR OFF. SHED at 100 %, TO ANY. In a
> few minutes A has emptied itself onto the other two, and stays there.

### LFO: SWAY

One very slow movement on all six reels, and the keys.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | SWAY RATE | How long one sway takes, from two minutes to two seconds. |
| 2 | SWAY DEPTH | How far it goes. OFF: still. |
| 3 | SWAY DEST | What sways: **TONE**, **LEVEL**, **PAN**, **ECHO** (how much goes into the echoes) or **PITCH**. |
| 4 | SWAY SPREAD | How far apart the reels are in it. 0 %: all together. 100 %: one after another round the ring, so something is always rising as something falls. |

### LFO again: MEET

<p align="center"><img src="img/screen-meet.png" width="240" alt="The MEET page: BELL, and under it ALL SIX MEET IN 86 822 710 BT, 2.4 YEARS, NEXT A+B 3 MIN"></p>

Loops of different lengths come round to their starts at the same moment now and then. When two or more do, their rings light up
whole for a moment on the deck.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | MEET BELL | How loud a bell sounds as they meet, a note of KEY and SCALE, higher the more of them meet. It goes into the echoes and the reverb, on no reel, and not to MIDI. **OFF** at power-on. |

**The page counts down** to the moment all the reels with a loop come round together: in beats, and in time at this tempo. With all
six at their own lengths (13, 17, 19, 23, 29 and 31 beats) that is 86 822 723 beats, 2.4 years at 70 BPM. Under it is the next
two to meet.

- Loops that always come round together, as two of one length do, don't count as meeting.
- **THEY NEVER ALL MEET** is shown when it is so: a reel with a SPEED or a DRIFT of its own slides against the others, a loop that
  isn't whole beats long goes off the beat, and loops that started part of a beat apart stay so. The page names the reel.
- PLAY starts all the reels together, so stopping and starting begins the count again.

### FX: ECHO

A stereo tape echo: each repeat crosses to the other side and gets a little darker.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | ECHO TIME | The time between echoes, in step with the tempo, from 1/32 to 1 BAR with triplets and dotted values. A time too long for the line is halved until it fits, shown as `/2`. Turned while it echoes, the echoes bend to the new time as a tape's do. |
| 2 | FEEDBACK | How much of each echo goes round again. Even at 100 % the echoes die away in the end. |
| 3 | ECHO TONE | How bright the echoes are. |
| 4 | WOBBLE | How much they sway in pitch. |

### FX again: SPACE

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | DECAY | How long the reverb lasts, 0.5 to 14 s. |
| 2 | SIZE | How big the room is. |
| 3 | DAMP | How fast the room's top end dies away. |
| 4 | CHORUS | A slow, wide chorus on the reels, the keys and the pulse, before the echoes and the reverb. |

### FX a third time: TAPE

The tape the whole mix goes through.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | WARP | A slow pitch sway on everything, once a bar. It stands still when the deck does. |
| 2 | JITTER | A fast, small pitch shake. |
| 3 | HISS | Tape hiss under everything. |
| 4 | SATURATE | Drives the mix into the tape: warmer and thicker. |

### SEQ: REC

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | TEMPO | 40 to 240 BPM. SAVE + REC taps it. A MIDI clock overrides it. |
| 2 | REC LENGTH | ODD, BEATS or FREE: what an empty reel's loop becomes ([REC](#rec-record-onto-the-reel-at-the-top)). |
| 3 | TWIN DRIFT | How much faster TWIN's copy runs than its reel (0.1 % at power-on; IN STEP: not at all). |
| 4 | QUANTISE | 1/16, 1/8 or 1/4: the grid the **pulse** records and plays on. Turned after recording, it moves the pulse; the notes are kept where you played them, so back at 1/16 it is as you played it. Each reel has its own QUANTISE, on [REEL 3](#arp-a-third-time-reel-3). |

### SEQ again: CLICK

A metronome, to play in time to. It sounds on every beat while PLAY runs, higher on the first of each bar.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | CLICK | OFF (at power-on), REC (only while you record, onto a reel or the pulse) or ON (whenever PLAY runs). |
| 2 | CLICK LEVEL | How loud it is. |

It goes straight to the output, past the echoes, the reverb and the tape, and never onto a reel. If you are recording
Reel's sound on a computer, turn it OFF: it is in what comes out.

### SEQ: AUTO

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | AUTO | ON or OFF. SAVE + ARP from any page. |
| 2 | AUTO RATE | A new loop every 32 bars, down to every 2 (8 at power-on). |
| 3 | DENSITY | 1 to 4 notes in each. |
| 4 | AUTO RANGE | How many octaves (1 to 3, up from C3) they spread over. |

### SEQ: AUTO 2

<p align="center"><img src="img/screen-auto2.png" width="240" alt="The AUTO 2 page: WRITE on WALK, and LEAP"></p>

How AUTO writes each new loop.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | WRITE | **RANDOM** (at power-on): any notes of the scale. **WALK**: a line, each note a few scale steps from the one before, 2 to 4 beats apart. **REPLY**: the last phrase you played, changed. |
| 2 | LEAP | In WALK, how far it steps: 0 % to the next note of the scale, 100 % up to seven steps. In REPLY, how much it changes: 0 % as you played it, more: moved along the scale, notes changed or left out, sometimes its notes backwards. |

- WALK and REPLY keep off notes a semitone from those on the other reels, as the loops all meet in the end.
- **REPLY's phrase** is your last one, up to eight notes, back to a gap of four beats, whether you kept it (ADD, REC) or not.
  It keeps your rhythm and note lengths, so DENSITY and AUTO RANGE don't apply. Until you have played, it answers the reel
  at the top; if that is empty, it walks.

### SEQ: PULSE

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | PULSE SOUND | The reels' seven sounds, played short. |
| 2 | BARS | 1, 2 or 4 bars. |
| 3 | PULSE SHIFT | Moves it -12 to +12 semitones. |
| 4 | CLEAR | How many notes it has. Turn right: `SURE?`. Turn right again within 1.5 s: cleared. UNDO brings it back. |

### SEQ: STEPS

<p align="center"><img src="img/screen-steps.png" width="240" alt="The STEPS page: the pulse as a row of posts, PLACE boxed, the dials PLCE, NOTE, LEN and VEL over it"></p>

STEPS edits the pulse a place at a time, as you played it (not moved by QUANTISE). The box is on PLACE, the one you are changing, and it stays there while PLAY
runs on under the pointer. Turn PLACE while stopped, and where it comes to rest the note there plays.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | PLACE | Moves the box a 16th a click, bar:16th. It goes round: past the last place to 1:1, and back. |
| 2 | NOTE | The note here. Fully left: none. Turned up from NONE it starts at the last note you wrote. A white key sets it too, as the keys play it. |
| 3 | LENGTH | How long it lasts: the line along its foot. |
| 4 | VELOCITY | How hard: how high its post is. |

### SEL: KEYS

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | KEYS MODE | CHORDS, SCALE or NOTES ([The keys](#the-keys)). |
| 2 | SCALE | MINOR, DORIAN, PHRYGIAN, MAJOR, MIXOLYDIAN, LYDIAN, HARMONIC MINOR, MINOR and MAJOR PENTATONIC. For the keys in SCALE mode, the SCALE chord, and AUTO. |
| 3 | KEY | The note it starts on. |
| 4 | TRANSPOSE | Moves the keys and MIDI notes, -12 to +12 semitones. |

### SEL again: CHORD

What a key plays in CHORDS mode. Turn one of these while the keys play single notes
and KEYS MODE goes to CHORDS (unless the pulse has chords, which then change).

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | CHORD | **SCALE** builds it from the scale, so every key gives a chord that fits. M7, M9, M11, SUS2, SUS4, QUARTAL, MAJ7 and ADD9 are the same shape on every key. |
| 2 | SPREAD | CLOSE, DROP 2, OPEN or WIDE: how far apart its notes are. |
| 3 | INVERSION | Moves the lowest notes up an octave, one a step. |
| 4 | NOTES | How many notes a SCALE chord has, 1 to 6. Turning it sets CHORD to SCALE. |

### GLO: PERFORM, FADERS, USB IN, MIDI out, CROW, CROW IN, JF and W/

PERFORM sets the macros ([Performance macros](#performance-macros)). FADERS links a MIDI controller ([MIDI](#midi)).
MIDI (GLO a fourth time) sends Reel's clock and notes to other gear: see [MIDI out](#midi-out). CROW, CROW IN, JF and W/, after it, join a eurorack: see [crow, Just Friends and W/](#crow-just-friends-and-w).

**USB IN** (GLO a third time) puts a computer's audio through the echoes, the reverb and the tape. Connected over USB, the FM-1 shows up as a sound
device: play into **Reel In** (a drum loop, a vocal, a whole track) and it comes out of
the FM-1 with them. The computer can also record Reel from **Reel Out**.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | USB SEND | How much goes into the echoes (50 % at power-on). |
| 2 | USB REVERB | How much goes into the reverb. |
| 3 | USB LOW CUT | Keeps the lows out of the echoes and the reverb: OFF, then 31 Hz up to 1.6 kHz. The dry sound keeps them. |

How loud you hear it as it comes in is USB LEVEL, on MIX.

## Presets

<p align="center"><img src="img/screen-presets.png" width="240" alt="The PRESETS page: SLOT, LOAD, SAVE and BOOT as dials, the slots and sounds listed under them"></p>

> **In short:** tap SAVE. KNOB 1 picks a slot, KNOB 2 loads, KNOB 3 saves. After slot 7 come ten built-in ones to start from.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | PRESET | 1 to 7, your own slots: the page lists them, each `USED` or `EMPTY`. Then **A to J**, the built-in ones (below). The one you last loaded or saved reads `LOADED` in the list; a built-in one, under it. |
| 2 | LOAD | Turn right: the preset comes in (`LOADED`), its reels in place of yours. UNDO brings yours back. |
| 3 | SAVE | Turn right: `SURE?`. Turn right again within 1.5 s: `SAVED`. It replaces what the slot held. On a built-in one it reads `LOCKED`: pick a slot of your own to keep a change. While PLAY runs it reads `ON STOP`: the sound is kept as it is at that moment and written to the FM-1's memory 1.5 s after you stop, because writing stops the sound for a moment. It loads straight away meanwhile; switch off before stopping and that save is lost. |
| 4 | POWER ON | **LAST**: the preset you last loaded or saved comes up at power-on. **INIT**: an empty tape does. |

- **The built-in presets:** load one and press PLAY.
  A STILL (slow pads and sines, major pentatonic), B BELLS (lydian, long echoes), C ORGAN (organ and reed in a big
  room), D PHASES (one short figure and its twin drifting apart), E RUINS (tapes already half worn), F HALF (everything
  at a low speed), G REEDS (one octave, swaying), H HEARTH (a slow pulse under the loops), I TIDE (levels swelling in
  turn round the ring), J GLASS (sines and bells, single notes). All but PHASES have AUTO on, so they build up by
  themselves and never repeat. They take none of your slots and can't be overwritten; change one and save it to 1 to 7.
- **Another firmware's work is safe.** Rinse, Strofa, Insular and others keep theirs in the same two places as Reel's presets. If
  a save would write over it, KNOB 3 says whose it is (`RINSE REPLACE?`): turn right again within five seconds to replace it.
  Until you do, nothing there changes, and Reel's own settings (MIDI OUT, the look) aren't kept while the second place is
  another's. Presets 1 to 4 are in the first place, 5 to 7 in the second.
- **What a preset holds:** every page's settings, the tempo, the macros, the pulse, and the tape: the six reels, each
  with its length, sound, settings, age and notes (88 notes in all, shared between the reels as they need).
- **FADERS links** are shared by all seven presets. They are stored whenever you save one, so after changing links, save
  a preset to keep them.
- **Back them up:** the [install page](https://rastapopolix.github.io/reel/install/)'s BACK UP PRESETS saves all seven presets and the FADERS links to a `.syx` file. RESTORE puts a file back, and the simulator's LOAD PRESETS takes the same file. The FM-1 keeps presets 1-4 in one place
  and 5-7 (with the FADERS links) in another, one copy each, so a power cut during a save can lose the presets kept
  beside it: keep a copy. A Soft Wax backup doesn't restore onto Reel, nor Reel's onto Soft Wax. The install page also
  [keeps them by itself](#what-the-install-page-keeps).
- **While you play:** a load is made to leave the sound running. A save stops it for a moment, so save between songs.
- **Safety:** each save is checked after it is written. Don't switch off during a save: a power cut in that moment can lose presets 1-4 or 5-7, whichever half the save
  was in (the other half, and the FM-1, are fine).
- While a MIDI clock is followed, the clock's tempo wins over the preset's.
- **Older builds:** presets saved before Reel had these pages (up to build 206) still load: the reels and their notes,
  the pulse, the tempo and scale. The old chord voice and its delay are gone, so the rest is as at power-on. Builds
  before 2026-12-22 kept presets in another format, which doesn't load.

### What the install page keeps

**Before you install another firmware.** Achuma, Carpincho, Insular, Reel, Rinse and Strofa save in the same place on
the FM-1, so a SAVE in one replaces what another kept there. Before it installs, each one's [install
page](https://rastapopolix.github.io/reel/install/#saves) reads what is saved on the FM-1, whichever of the six it is
from, and keeps it in your browser with the date. When you come back to Reel, the page offers to put your presets
back. It asks first.

The newest three saves of each firmware are in a list on that page, under Kept saves. **PUT BACK** puts one on the
FM-1 at any time, on the page of the firmware it is from.

**Keep a file as well.** The list is only in that browser, on that computer, and clearing the browser's data takes it
away. **FILE** saves one as a `.syx` file. Only what you kept with SAVE is in it. The page can't read what Ferric or
Tessera MIDI saved: back those up yourself before you install.

## A phrase that travels

A phrase can go from one firmware to another. Breed it in [Achuma](https://rastapopolix.github.io/achuma/), wear it out here,
then grow what is left into a song in [Strofa](https://rastapopolix.github.io/strofa/). The FM-1 holds one firmware at a time,
so a [web page](https://rastapopolix.github.io/achuma/phrase/) carries the phrase between them, in Chrome or Edge with the
FM-1 on USB.

- **Into Reel:** press GIVE IT THE PHRASE on that page. It goes onto the reel at the top if that one is empty, or the next
  empty one, and the screen says which: `GOT B`. The loop is as long as the phrase. Undo takes it off again.
- **Out of Reel:** turn the reel you want to the top and press TAKE THE PHRASE. It goes as it sounds now, with its SPEED
  and REVERSE in it. Notes that have worn are fainter, and those that are gone are missing, so each time you take it from a
  worn reel it can come out a little different.
- **It doesn't fit** if all six reels are full, or there isn't room in the 88 notes. While REC is on, stop it first.
- A phrase has 32 notes at most and is just under eight bars long at most. From a longer reel, the start goes.
- **DRUMS** reels don't travel, and sounds don't either: only the notes do.

## Performance macros

> **In short:** hold black key 5-9 (printed OP5, OP6, PIT, GLO, MONO) and turn KNOB 1-4. Each knob pushes a setting. Let go and it glides back; press FREEZE first to keep it.

Each macro moves four settings at once, by up to its own depth. Let go of the key and everything glides back in
about 0.2 seconds. Hold two macro keys and their moves add.

| Key | Macro | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- | --- |
| 5 (OP5) | AGE | DECK AGE up | DROPOUTS up | WAVER up | HISS up |
| 6 (OP6) | TAPE | WARP up | JITTER up | WOBBLE up | SATURATE up |
| 7 (PIT) | SPACE | REVERB up | DECAY up | ECHO up | FEEDBACK up |
| 8 (GLO) | SPEED | DECK SPEED down, to an octave | DECK SPEED up, to an octave | SWAY DEPTH up | SWAY RATE up |
| 9 (MONO) | DARK | DECK TONE down | ECHO TONE down | REVERB up | PULSE LEVEL down |

**Keep a move:** while a macro key is held, press **FREEZE** (OP2): the foot says `FREEZE: KEEP` as a reminder, then `KEPT`. (It doesn't freeze the reel then.) When you let go, its moves stay as the knobs' new values. Without it, everything glides back, so a move you didn't mean costs nothing. Kept one you regret? UNDO (hold SAVE, press OCT-) puts the four settings back.

<p align="center"><img src="img/screen-perform.png" width="240" alt="The PERFORM page: its four dials, and under them the macro's four moves, each a bar left or right of the middle"></p>

**Change a macro:** open **PERFORM** (GLO). Under the dials are the macro's four moves, each a bar as long as it pushes, to the left (down) or the right (up). KNOB 1 picks the
key, KNOB 2 which of its four knobs (inverted in the list), KNOB 3 the setting it moves, KNOB 4 its depth (-100 % to
+100 %). FADERS and PRESETS list their slots under the dials too.

A reel's own settings can't be a macro's target: they belong to the tape.

> **Try this:** hold SPEED and turn KNOB 1 slowly to the end while the reels play, then let go. The whole deck sinks an
> octave and climbs back.

## MIDI

> **In short:** Reel follows a MIDI clock, plays MIDI notes, and takes CCs, over USB or the TRS MIDI
> input. It can also lead: MIDI OUT sends its clock and notes to the computer, or to up to four devices on a hub.

The FM-1's USB port is a USB device here: plug it into a computer. Other gear (a 16n, a keyboard, a sequencer) goes
into the **TRS MIDI input**.

- **Clock:** Reel follows a MIDI clock's tempo. Start plays from the top, Continue from where it is, Stop stops,
  and Song Position is followed. The reels move a tick (1/24 beat) with each of the clock's pulses, so they stay in
  step with it however long they run, and a reel's SPEED and DRIFT move against it by their exact ratios. Start puts
  every reel at its start; Song Position puts each where it would be by then. The bars in the middle of the deck are inverted while a clock is followed.
- **Notes**, any channel: as the white keys, in the sound of the reel at the top, each at the pitch it is (moved by
  TRANSPOSE and the octave) and as hard as you play it. ADD and REC take them as they take the keys. In CHORDS mode each
  plays a chord. The sustain pedal (CC 64) holds them.
- **Fixed CCs**, any channel:

| CC | Setting | CC | Setting |
| --- | --- | --- | --- |
| 12 | FEEDBACK | 20 | ADD (64 and up) |
| 13 | ECHO | 21 | FREEZE (64 and up) |
| 14 | ECHO TONE | 22 | TWIN (64 and up) |
| 15 | ECHO TIME | 23 | ERASE (64 and up) |
| 16 | CHORD | 64 | sustain pedal |
| 17 | REEL SOUND | 76 | SWAY RATE |
| 18 | SPREAD | 77 | SWAY DEPTH |
| 19 | INVERSION | 91 | REVERB |
| 72 | RELEASE | 93 | CHORUS |
| 73 | ATTACK | 94 | SATURATE |
| 74 | TONE | 123 | all notes off |

REEL SOUND, TONE, ATTACK and RELEASE are the reel at the top's, as are CC 20-23.

**FADERS** (GLO, pressed twice) has 32 slots, each linking a CC to a setting. At power-on, CCs 32-47 (a 16n's
faders) are on REELS LEVEL, PULSE LEVEL, KEYS LEVEL, ECHO, REVERB, FEEDBACK, ECHO TONE, DECK TONE, DECK SPEED, DECK AGE,
SWAY DEPTH, SWAY RATE, WARP, HISS, DECAY and CHORUS. KNOB 1 picks the slot, KNOB 2 its CC, KNOB 3 the setting. IN shows the last CC
received. A FADERS link wins over a fixed CC. Its SETS list also has `RING`, which reel is at
the top (ALGORITHM), so a controller can pick the reel.

**What a CC moves:** while your hand is on a knob the screen stays with it. Otherwise, when a CC moves a setting that isn't on the page showing, the screen shows that setting's page for a
moment: its four dials, the one moved marked, its whole name at the foot. Then the page you were on comes back. So with
a faderbank you see what each fader sets as you move it.

**MIDI LEARN:** turn the knob you want, then hold **SAVE** and move the controller. Its CC now moves that setting.

### MIDI out

<p align="center"><img src="img/screen-midiout.png" width="240" alt="MIDI: CLOCK OUT ON, KEYS OUT ALL, KEYS CH 1, REELS OUT OFF"></p>

MIDI out lets Reel lead: a DAW, gear the computer passes MIDI on to, or up to four devices on a hub (with
[USB HOST](#usb-host) on), follow its tempo and play what you play and what its reels play. It goes out over USB only: the FM-1's TRS jack is an
input. Nothing goes out at power-on.

**MIDI** (GLO, pressed four times):

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | CLOCK OUT | **ON**: MIDI clock (24 a quarter note) at Reel's tempo, to every device, all the time, so the other side keeps in step even when stopped. PLAY sends Start on the bar's first beat, and stopping sends Stop. While Reel follows a clock it sends none of its own. |
| 2 | KEYS OUT | **OFF**; **ALL** (the computer, or every device); or one device. What the keys, MIDI in and the pulse play goes out; Reel plays it as well. |
| 3 | KEYS CH | Their channel, 1-16. |
| 4 | REELS OUT | **OFF**; a channel (**CH 1** to **CH 16**): every reel's notes go out on it; or each reel on its own channel (**A-F 1-6** to **A-F 11-16**: reel A on the first, B on the next, up to F), for six voices of a modular or six tracks in a DAW. The notes go out each held as long as it sounds (SPEED's pitch included; wear's dropouts drop them too), to where KEYS OUT sends, or to every device while KEYS OUT is OFF. STOP sends every note's off. |

A device shows by its name (**RYTM**, **DIGITONE**, **USB MIDI**) while it is plugged in, else as **DEV 1** to **DEV
4**. A device keeps its number: it gets the one it had, even after power-off and in another port of the hub. Every
note on gets its note off.

These belong to the FM-1, not to a sound: presets and INIT leave them, and they are kept at power-off once they have
been left alone for a moment. With KEYS OUT on, a DAW that echoes its MIDI input back to Reel plays every note
twice: turn off the track's MIDI thru (or input monitoring) for Reel.

**Gear on the hub:** give each device a channel it plays on. An Elektron machine also has to take notes from USB (its
MIDI CONFIG > PORT CONFIG). Its own clock and notes come back to Reel too: set its clock send off, or Reel follows it.

### USB HOST

Hold **SAVE** and press **SEQ**: the USB-C port becomes the host of a USB MIDI device (a synth, a drum machine, a
USB-to-MIDI cable into DIN or TRS gear), as Tessera's USB HOST does. MIDI OUT's clock and notes then go to that
device instead of a computer, so Reel is the clock master; the device's own MIDI (notes, a clock) comes in as from a
computer. Up to four devices, on a powered hub: KEYS OUT names the one the notes go to. The screen says what the port found: `HOST ON`, `MIDI OK` (a device found), `NO MIDI` (it isn't a USB MIDI
device), `LOW SPD` (too old a device: not supported) or `LOST`, and the foot reads `USB HOST` while one is connected
(`HOST: NONE` before). **SAVE + SEQ** again: `NO HOST`, back to the computer.

- **Power:** the FM-1 doesn't power the device. Give it its own supply or batteries, or use a powered USB hub: the FM-1
  into the hub's upstream port, the devices into the others, the hub's supply charging the FM-1 too. Up to four
  devices, behind up to two hubs.
- **Is it connected?** On ABOUT, KNOB 1 one step right while the host is on: the devices by name, then what the port
  found, hub port by hub port. KNOB 2 scrolls. If a device won't show up, a photo of this page says why.
- **Never kept:** every start is a device again, so the computer, the install page and updates always find the FM-1.
- **No computer meanwhile:** USB IN, Reel Out and USB CLOCK need the computer and are off while the port is a host.
  A computer is a host too: with USB HOST on, don't plug the FM-1 into one.

### crow, Just Friends and W/

<p align="center"><img src="img/screen-crow.png" width="240" alt="CROW: OUT1 PITCH, OUT2 GATE, OUT3 ROUND A, OUT4 SWAY"> <img src="img/screen-jf.png" width="240" alt="JF: REELS, no transpose, level 20, HELD"></p>

With a monome **crow** in your modular, Reel sends control voltages from its reels, plays **Just Friends** and **W/**
over crow's ii bus, and lets crow's two inputs move its settings. It is new, and not yet tried with every setup.

1. Patch nothing yet. Connect the FM-1 to a **powered** USB hub's upstream port, and crow's USB to the hub.
2. For Just Friends and W/, join them to crow with ii cables (check which side is ground on each). Set Just Friends' switch
   to **sound**, not shape: on shape the same command starts another mode. Listen at MIX. W/ plays its synth.
3. Hold **SAVE** and press **SEQ** for USB HOST. The screen says `CROW OK`.
4. Press **GLO** until **CROW**, **CROW IN**, **JF** or **W/** shows. The foot reads `CROW FOUND`, or `NO CROW`, or `USB HOST OFF`.

Setting the first of these takes crow over: its own script stops until crow is powered off and on. While all of them are
OFF, Reel sends crow nothing.

**CROW**: KNOB 1-4 are crow's outputs 1-4, each one of these:

| Setting | What the output sends |
| --- | --- |
| OFF | Nothing (0 V). |
| SWAY | SWAY's slow wave, -5 to 5 V with SWAY DEPTH all the way up. |
| CLOCK, BEAT | A 5 V pulse each 16th, or each beat, while PLAY runs. |
| START | One pulse when PLAY starts, to reset a sequencer. |
| PITCH | The reel's latest note at 1 V an octave, C3 (MIDI note 48) at 0 V, with the reel's SPEED and a worn tape's waver. |
| GATE | 5 V while a note of the reel sounds. Notes that overlap hold it up: use TRIG to hear each. |
| TRIG | A short pulse at each note. |
| ROUND | A short pulse each time the reel comes round to its start. Six reels of different lengths make six clocks that drift against each other. |
| KICK, SNARE, HATS, PERC | A short pulse at each hit of that drum, from any DRUMS reel. These have no letter. |

PITCH, GATE, TRIG and ROUND alone follow the reel at the top, so ALGORITHM changes which reel your patch hears. With a
letter (**PITCH A** to **PITCH F**, and so on) they stay with that reel.

**CROW IN**: KNOB 1 and 2 are what crow's inputs 1 and 2 move: OFF, most of Reel's settings (0 to 5 V is a setting's
whole range), or **ADD**, **FREEZE**, **TWIN** and **ERASE** (a gate of 2.5 V or more presses the key). The reel's own
settings are the reel at the top's. The screen stays where it is while a voltage moves something.

**JF** plays the reels on Just Friends, **W/** on W/'s synth. They can play different reels.

| Knob | Setting | What it does |
| --- | --- | --- |
| 1 | JUST FRIENDS, W/ SYNTH | **REELS**: every reel. **TOP**: the reel at the top. **REEL A** to **REEL F**: that one. Any of them puts Just Friends in its synth mode; **OFF** gives it back. |
| 2 | JF TRANSPOSE, W/ TRANSPOSE | Up to two octaves down or up, in semitones. |
| 3 | JF LEVEL, W/ LEVEL | How loud it plays, OFF to 20. |
| 4 | JF NOTES, W/ NOTES | **HELD**: each note is let go when the reel lets it go. **PLUCK**: it only strikes, and the module lets the note fall. |

- **REELS on Just Friends is one voice a reel**, A on its first (IDENTITY), F on its sixth: when a reel plays two notes at
  once, the last one sounds.
- **Chords:** with TOP or one reel, each note has a voice of its own, so a chord is whole: six voices on Just Friends, four
  on W/. W/ shares its four on REELS too. When they run out, the note nearest its end gives way.
- **Only the modular:** turn REELS LEVEL down on MIX. What the modules get doesn't change.
- A dropout on a worn tape drops the note for crow, Just Friends and W/ too, and STOP and the mutes let everything go. A note
  that is already sounding doesn't follow DECK SPEED; the next one does.
- The keys and the pulse go to none of them. They have [MIDI out](#midi-out).
- These settings belong to the FM-1, as MIDI's do: kept at power-off, in no preset.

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

- **Ambient from nothing:** SAVE + ARP, PLAY, DENSITY 1 or 2, one reel on SINE and one on BELL, REVERB up. Leave it
  running.
- **Six sounds:** set each reel's SOUND, TONE and PAN once (turn ALGORITHM, then EDIT and REEL 3). They stay with the reel
  when its loop is erased or AUTO replaces it, so a piece keeps its colours.
- **Plucks and pads:** a note sounds as long as it is held, then fades by RELEASE. For plucks: BELL or FM, ATTACK all the way
  down, RELEASE around 0.5 to 1 s, and *tap* the keys as you record (or set NOTE LENGTH on REEL to a 16th). For pads: PAD or
  FILTER, ATTACK 0.3 s or more, RELEASE 4 s or more, long notes. AUTO's RANDOM and WALK write long notes, so for plucks
  play the loop yourself; REPLY keeps the lengths you played.
- **Phasing:** play a short phrase, ADD, then TWIN. The last black key drops the twin out and back in. Or slip a loop by
  hand with HEAD while it plays.
- **Play over what is there:** the keys play as the reel at the top sounds. Turn ALGORITHM to an empty reel to give your
  line a sound of its own.
- **Long, slow layers:** one reel, PASSES at 12, REC LENGTH FREE, a loop of 8 bars or so, SINE or PAD with a slow ATTACK
  ([Layers](#layers)). Then TWIN it.
- **Let a piece age:** WEAR on every reel, FREEZE the one you want to keep. The others thin out and fall away.
- **An old tape:** hold the AGE macro and turn all four knobs a little. FREEZE keeps it.
- **Varispeed:** DECK SPEED a few semitones down and the piece is slower, lower and darker at once. What you play stays at
  its own pitch, so play in the new key by ear, or record: the tape plays back what you heard.
- **Watch the load.** ABOUT shows the audio's load, and so does the middle of the deck once it is high. FM, BELL and ORGAN
  cost about twice the others. At most 28 notes are held at once, tails included. If the load gets too high Reel lets
  the quietest go early, and takes them back when it is calm.
- **Start a new piece:** hold SAVE and press ERASE twice: power-on's settings and an empty tape. Your saved presets aren't
  touched, and UNDO (SAVE + OCT-) brings back what you had.

## Back to Tessera

Open Tessera's [web installer](https://rastapopolix.github.io/tessera/webapp/installer/) and install Tessera as
usual. Reel and Tessera share the FM-1's platform, so either can replace the other over USB. Reel keeps its presets
in a part of the memory that Tessera Synth and Soft Wax don't use, so they wait for you when you come back. Tessera
MIDI keeps the spare copy of its fourth project there: going between Tessera MIDI and Reel, each replaces the other's
(Tessera MIDI's fourth project falls back to its other copy, which can be one save older; Reel's presets are lost,
so back them up first).

---

Reel is made by Theo Dainis, GPL-3.0, the second edition after Soft Wax, whose screen, presets, reverb and MIDI it
shares. Its tape loops follow Brian Eno's *Music for
Airports*, William Basinski's *Disintegration Loops* (the wear) and Steve Reich's phasing (DRIFT), with no connection
to any of them. Built on [Tessera](https://github.com/Rastapopolix/tessera).
