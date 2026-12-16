# Soft Wax on Tessera's platform

Soft Wax runs on Tessera's FM-1 platform, through Tessera as a git submodule. Tessera has no separate platform
layer yet: the boot, the audio interrupt, USB MIDI and updates, TRS MIDI, the clock and flash storage are written
into its app. This plan splits them out in Tessera's own repository, in steps that leave Tessera's behaviour
unchanged, so that Tessera becomes the platform's first app and Soft Wax its second.

## The rule that comes first

**Soft Wax must always be replaceable over USB.** The update entry (the M-UPGRADE handshake and the update SysEx,
`ota.c`), the OCT- + OCT+ hold into UBOOT, and the boot stub's recovery stay in the platform, not in an app, so no
app can leave an FM-1 that only ROM recovery can reach.

## What belongs where

| Platform (shared) | App (Tessera, Soft Wax) |
| --- | --- |
| boot (`fm1_cstart`, boot images, stub, loader), crash screen, boot guard | what plays: voices, mix, sequencer, generators |
| dual-core start and fallback, watchdog | its screens, pages, keys, LEDs |
| the audio interrupt, its timing and load meter (`audio.c`) | its project and preset formats |
| USB device: MIDI, CDC, audio class; the update SysEx | its own SysEx (Tessera's web editor) |
| TRS MIDI (`midi_uart.c`), the MIDI clock (`midi_clock.c`) | what MIDI notes and CCs do |
| LCD, `gfx.c`, the Mono 5 x 7 face, the ink settings | its splash and look |
| flash: raw sectors, wear, power-cut safety | which sectors hold what |
| inputs, ADC (battery, charger, master knob) | what the master knob means |

## The app's hooks

The platform calls these, and each app defines them (Tessera's from what `main.c` does today):

```
void app_init(void);                        /* after the hardware, before audio: defaults, tables */
void app_boot(void);                        /* after audio and USB start: the saved project or the template */
void app_audio(int32_t *out, uint32_t n);   /* the audio interrupt: n stereo frames, Q15 */
void app_frame(uint32_t ms);                /* the main loop, ~60 a second: input, UI, LEDs, drawing */
void app_midi(const uint8_t *m, uint32_t n, uint8_t src);   /* MIDI in, from USB or TRS */
int  app_sysex(const uint8_t *m, uint32_t n);               /* SysEx the platform did not take; 1 if handled */
void app_quiet(void);                       /* before an update or UBOOT: stop notes, flush saves */
```

## The steps

Each step is one Tessera PR into `develop`. Each must pass the full suite (boot packages, power cuts, the update
loader, M-UPGRADE entry, the installer) and CI's device build, and report the image size: a step that only moves
code should change it by a few bytes at most.

1. **The build seam** (low risk). `tools/build.py` reads the app's unity source and generators from a small app
   description, defaulting to Tessera's. No firmware change; the image is unchanged.
2. **The main loop** (boot: risky). `main.c` keeps the boot and the platform's duties (watchdog, USB retries,
   UBOOT and update entry, battery and charger, boot guard); Tessera's part moves behind `app_init`, `app_boot` and
   `app_frame` in a new `tessera_app.c`. Tessera's behaviour is unchanged. Before merging: a device test on both
   builds (dual and one core), including an update and a UBOOT entry.
3. **Audio** (moderate). `audio_block` calls `app_audio` instead of `mix_block`; the interrupt's timing, load meter
   and diagnostics stay. USB audio capture stays in the platform, fed what `app_audio` wrote.
4. **MIDI and SysEx** (moderate). Incoming MIDI goes to `app_midi`; the update SysEx stays in the platform; the web
   editor's SysEx moves behind `app_sysex`. The MIDI clock (`midi_clock.c`) becomes a platform service an app reads
   (tempo, running, position), so Soft Wax's follow and lead come with it.
5. **Storage** (update and flash layout: risky). The platform keeps the raw, power-cut-safe sector writes; each
   app gets its own region and format. Tessera's layout does not move.
6. **The platform's sources** get their own include list (`firmware/src/platform_sources.h`), and `build.py`
   accepts an app from outside the tree: `tools/build.py --app ../app` from Soft Wax's repository.

Then, in this repository: Soft Wax's `app/` (its hooks, the DSP from `dsp/`, the record screen in C), a GitHub
workflow that builds it with Tessera's toolchain step, and the identity **FM-1_382**.

## What Soft Wax can do before the split is finished

After step 1, Soft Wax can build an image from its own sources with Tessera's toolchain and packager, to measure
size. After steps 2 to 4, it boots, plays, takes MIDI and clock, and can be updated: enough for a first device test
of the sound and its CPU load. Storage (step 5) is only needed for presets.
