# Reel

<img src="docs/img/hero.png" width="320" alt="Reel's deck on the FM-1's screen: six reels as coloured rings round the centre">

Tape loops for the M-VAVE FM-1. Play a phrase and it becomes a loop that never comes round the same way twice.

Part of **[the Tessera family](https://rastapopolix.github.io/)**, free instruments for the M-VAVE FM-1. Not sure which one? [Pick by what you want to do](https://rastapopolix.github.io/#pick).

**In development: test builds, close to an instrument.**
[Project page](https://rastapopolix.github.io/reel/) · [Install](https://rastapopolix.github.io/reel/install/) ·
[Try it in the browser](https://rastapopolix.github.io/reel/sim/) · [Guide](docs/GUIDE.md)

## What it is

- **Six reels.** Record a phrase onto a reel with REC, or play first and keep it after the fact (ADD), and it plays
  on by itself while you play the next. Or switch AUTO on and Reel makes them itself, a note or two at a time.
- **Never the same.** Each reel runs its own length (13, 17, 19, 23, 29 or 31 beats, or as long as you played), so
  the phrases meet in combinations that don't come round again, the way Brian Eno made *Music for Airports*.
- **A tape's speed.** Each reel can run slower and lower or faster and higher, and drift slowly against the others
  (Steve Reich's phasing; TWIN makes a drifting copy).
- **Wear.** Loops wear as they play: they darken, waver, lose notes and fade until the reel is empty, as in William
  Basinski's *Disintegration Loops*. Freeze one to keep it.
- **A sound of its own per reel** (PAD, SINE, FM, FILTER, ORGAN, BELL or REED, with its tone, attack and release), its
  place in the stereo field and its sends into a tape echo and a reverb. The keys play the reel at the top, and a short
  pulse can run under it all. The reels follow a MIDI clock exactly and can play other gear over MIDI.

Reel's loops are loops of notes, played again through a synth on each pass, with the tape simulated on what comes
out. So a loop can be 30 seconds or a minute long.

## The screen

Six rings under one tape head, a ring a reel, each in its own colour. A longer loop turns slower. The notes are thick
arcs, each playing as it passes the head, and a worn ring goes missing in places. Turn a knob and the rings become strips
of tape.

<img src="docs/img/screen-deck.png" width="200" alt="The deck: six coloured rings under one head"> <img src="docs/img/screen-ring.png" width="200" alt="The REEL page: reel B chosen, its tape large, the other five thin under it"> <img src="docs/img/screen-worn.png" width="200" alt="Worn reels: rings with gaps in them, a clamp on a frozen one">

There are two ways to turn:

- **The reels.** ALGORITHM goes through the six, from any page. The one you choose is the one
  you record onto, edit and shape.
- **The tape.** On ARP's REEL page, KNOB 2 winds the chosen loop past the head to a place; KNOB 3 writes a note there and KNOB 4 sets its
  length. While it plays, the same turn slips the loop against the others: Reich's phasing, by hand.

## State

Everything in the design is in the test builds: the deck, recording (at the reel's own length or as played), ADD,
TWIN, FREEZE and ERASE, speed and drift, wear and how it sounds, layers that fade note by note, notes that come off a worn reel and stick to another, a bell as loops meet, a slow sway round the ring, AUTO, a sound per reel, the
pulse, five performance macros, undo, ten built-in presets, MIDI in and out. It has been
played on an FM-1 with all six reels full, and it held up. [The guide](docs/GUIDE.md) describes it all.

## Where it comes from

Reel is the second of a family of FM-1 firmwares that share one way of playing. It starts from
[Soft Wax](https://github.com/Rastapopolix/soft-wax), the first (its app shell, screen, presets, MIDI, tape and
reverb), built on [Tessera](https://github.com/Rastapopolix/tessera)'s FM-1 platform, itself a fork of
[Melodee](https://github.com/keremimo/melodee).

Inspirations: Eno, Basinski and Reich, and TheGrizard's [Wavers](https://github.com/TheGrizard/Wavers), a generative
tape-loop firmware for the FM-1. Reel takes a different road (loops you play, of notes, long and never lining up). No
code is shared with it.

## Building

- `./build.sh` builds the FM-1 package. It needs the JieLi toolchain and SDK: see `tessera/BUILDING.md`.
- `make test` runs the host tests.
- `make screens` draws the screen pictures.
- `python3 tools/gen_reels_art.py` redraws the site's spools.

GitHub builds every change to `main`.

## By

<img src="docs/img/mark.png" width="120" alt="Theo Dainis: a herder playing a flute on the back of an ox, riding home, the ox made of tape rings in the six reels' colours">

Theo Dainis. Coded by Claude; designed with love and an obsessive attention to detail. GPL-3.0, as Soft Wax and Tessera. M-VAVE and FM-1 are trademarks of their respective owners; this
project is not affiliated with or endorsed by them.
