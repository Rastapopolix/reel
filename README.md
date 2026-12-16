# Chordant

Dub chords and a four-line delay for the M-VAVE FM-1.

Chordant is a single-purpose firmware: one chord voice, made for the offbeat stab, and a delay that is the instrument.
The delay has four lines, after the idea of Xaoc Devices' Samarkanda: four independent delays that can be routed into
one another. Around them sit a reverb, a chorus and a tape stage.

**Status:** a sound prototype on the PC. Nothing runs on the FM-1 yet. The firmware will be built on Tessera's
platform ([Tessera](https://github.com/Rastapopolix/tessera)), as a separate firmware with its own identity.

## The sound

| | |
| --- | --- |
| **Chord** | m7, m9, m11, sus2, sus4, quartal, maj7, add9; close, drop-2 or open voicing; inversions |
| **Tone** | saw, pulse, organ (three drawbars) or a soft two-operator FM; detune, noise, a sub octave |
| **Amp, filter** | ADSR; a 12 or 24 dB low-pass with resonance, keytracking and its own ADSR |
| **LFO** | sine, triangle or sample-and-hold, to the cutoff, pitch, pan or level |
| **Delay** | four lines, A to D, each with time, feedback, level and pan, HOLD and REVERSE |
| **Routing** | MULTI: four parallel taps. DUAL: two ping-pong pairs. CASCADE: A into B into C into D. CROSS: every line feeds all four, a feedback network |
| **Character** | how a time change sounds. RESAMPLE: the read head glides and the echoes bend in pitch. TAPE: as RESAMPLE, with wow, flutter and more saturation. DIGITAL: the new time crossfades in |
| **Feedback path** | high-pass, 12 dB low-pass and drive in the loop, so each repeat gets thinner and darker; a soft limit lets feedback past 100 % swell without running away |
| **Moves** | THROW: the next stab goes into the delay at full send. PURGE: the delay fades out and empties |
| **Space** | reverb (ROOM, PLATE, HALL), stereo chorus, tape wow, flutter, saturation and hiss, a limiter |

The delay runs at 22.05 kHz from one pool of 16-bit memory, as it would on the FM-1. The pool is 300 KiB: about
7 seconds shared by the four lines, each given what its longest time needs.

## Building the demos

```
make demos        # build/render, then out/*.wav: eight scenes at 110 BPM in C minor
```

| Scene | What it shows |
| --- | --- |
| 00_voice_timbres | the chord voice alone: SAW, PULSE, ORGAN, FM, four bars each |
| 01_multi_tape | MULTI, TAPE: taps at 3/16 left, 1/4 right, 1/2 and 3/8; the filter breathing slowly |
| 02_dual_pingpong | DUAL: a quick bright ping-pong and a slow dark one |
| 03_cascade | CASCADE: one stab a bar, each echo echoed again |
| 04_cross_wash | CROSS: the lines feed each other into a wash |
| 05_throws_swell_purge | a dry groove with throws; a RESAMPLE glide (bars 7-8); feedback past 100 % (bars 11-13); PURGE |
| 06_digital_vs_tape | the same time jumps in DIGITAL (bars 1-8), then TAPE (9-16) |
| 07_hold_reverse | HOLD (bars 5-8) keeps A's loop with the stabs stopped; REVERSE (9-12) plays B backwards |

`build/render` prints each file's peak and RMS, NaN and clip counts, and the memory each part takes.

## Layout

| | |
| --- | --- |
| `dsp/chord.c` | the chord voice: notes, oscillators, filter, envelopes, LFO |
| `dsp/delay.c` | the four-line delay |
| `dsp/space.c` | reverb, chorus, tape stage, limiter |
| `dsp/engine.c` | the signal path, a block of 32 samples at a time |
| `host/render.c` | the demo scenes, rendered to WAV |

## License

GPL-3.0-only (`LICENSE`). Samarkanda is Xaoc Devices' module: Chordant borrows its idea of four routable delay lines,
not its design or code.
