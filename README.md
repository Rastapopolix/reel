# Reel

<img src="docs/img/reels.svg" width="320" alt="Reel: six coloured tape spools round a capstan, each loop a belt of leader tape">

Tape loops for the M-VAVE FM-1. Play a phrase and it becomes a loop that never comes round the same way twice.

**In development: test builds only, not yet an instrument.**
[Project page](https://rastapopolix.github.io/reel/) · [Install](https://rastapopolix.github.io/reel/install/) ·
[Try it in the browser](https://rastapopolix.github.io/reel/sim/)

## What it is

- **Six reels.** Play a phrase on the keys and it is threaded onto the next free reel, playing on by itself while you
  play the next.
- **Never the same.** Each reel runs its own length (13, 17, 19, 23, 29 or 31 beats), so the phrases meet in
  combinations that don't come round again, the way Brian Eno made *Music for Airports*.
- **Wear.** Loops wear as they play. Notes drop away and the tape thins until the reel is empty, as in William
  Basinski's *Disintegration Loops*. Freeze one to keep it.

Reel's loops are loops of notes, played again through a synth on each pass, with the tape simulated on what comes
out. So a loop can be 30 seconds or a minute long.

## The screen

The screen is the tape deck: six spools turning round one capstan, each loop a belt of coloured leader tape. A longer
loop means a bigger spool, turning slower. The notes are white ticks on the tape. (Mock-ups; the firmware doesn't draw
this yet.)

<img src="docs/img/screen-reels.svg" width="200" alt="Six reels round the capstan"> <img src="docs/img/screen-choose.svg" width="200" alt="The ring turned: the green reel under the pointer">

There are two ways to turn:

- **The ring.** KNOB 1 turns the six spools round the capstan to bring a reel to the pointer at the top. That is the
  one you record onto, edit and play.
- **The tape.** KNOB 2 turns the chosen loop on its spool to bring a note under the pointer; KNOB 3 changes its pitch
  and KNOB 4 its length. While it plays, the same turn slips the loop earlier or later against the others: Steve
  Reich's phasing, by hand.

## State

Reel is being built from Soft Wax, and the builds are still Soft Wax underneath. The first test, the **LOAD** page
(SEL's last), measures how many long notes the FM-1 can hold at once. The guide in `docs/GUIDE.md` still describes
Soft Wax.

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
- `python3 tools/gen_reels_art.py` redraws the site's spools and screen mock-ups.

GitHub builds every change to `main`.

## By

<img src="docs/img/mark.png" width="120" alt="Theo Dainis: a herder playing a flute on the back of an ox, riding home, as a screen print">

Theo Dainis. GPL-3.0, as Soft Wax and Tessera. M-VAVE and FM-1 are trademarks of their respective owners; this
project is not affiliated with or endorsed by them.
