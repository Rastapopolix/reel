# Reel

<img src="docs/img/logo.svg" width="240" alt="Reel's power-on picture (for now, Soft Wax's record with Reel's name)">

Ambient tape loops for the M-VAVE FM-1. **In development: not ready to play yet.**

You play a phrase on the keys and it becomes a loop on the next free reel, playing on by itself. Each loop has its
own length, lengths that never line up, so the phrases meet in ever-changing combinations (as Brian Eno's *Music for
Airports* was made). Loops slowly wear out as they play, notes dropping away until the reel is empty (as William
Basinski's *Disintegration Loops*), unless you freeze them. A loop can be twinned and run a little faster than its
copy, so the two slide apart and back together (as Steve Reich's *Piano Phase*).

Reel's loops are loops of notes, played again through a synth on each pass, with the tape simulated on what comes
out. So a loop can be 30 seconds or a minute long, and there can be six or eight of them.

## Where it comes from

Reel is the second of a family of FM-1 firmwares that share one way of playing. It starts from
[Soft Wax](https://github.com/Rastapopolix/soft-wax), the first (its app shell, screen, help cards, presets, MIDI, tape
and reverb), built on [Tessera](https://github.com/Rastapopolix/tessera)'s FM-1 platform, itself a fork of
[Melodee](https://github.com/keremimo/melodee). Much of this repo is still Soft Wax's while Reel is built, and the guide
still describes Soft Wax.

Inspirations: Eno, Basinski and Reich, and TheGrizard's [Wavers](https://github.com/TheGrizard/Wavers), a generative
tape-loop firmware for the FM-1. Reel takes a different road (loops you play, of notes, long and never lining up); no
code is shared with it.

## Building

`./build.sh` builds the FM-1 package (needs the JieLi toolchain and SDK: see `tessera/BUILDING.md`); `make test` runs
the host tests; `make screens` draws the screen pictures. GitHub builds every change to `main`.

## Licence

GPL-3.0, as Soft Wax and Tessera. M-VAVE and FM-1 are trademarks of their respective owners; this project is not
affiliated with or endorsed by them.
