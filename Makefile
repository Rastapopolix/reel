# Reel: host builds and tests. The FM-1 build is ./build.sh (Tessera's platform, the tessera/ submodule).
# The DSP's maths is Tessera's fastmath.h, so the submodule is needed here too (git submodule update --init).
# -ffp-contract=off: the FM-1 has no fused multiply-add, so the PC computes the same samples.

boot-picture: tools/boot_image.c
	@mkdir -p build
	$(CC) -O2 -ffp-contract=off -Itessera/firmware/src -o build/boot_image tools/boot_image.c -lm
	./build/boot_image 2000 0 header > app/boot_picture.h

# the whole firmware on the PC, on a simulated flash chip (needs clang, Pillow)
test: tests/app_host.py tests/presets_test.c app/*.c dsp/*.c
	python3 tests/app_host.py tests/presets_test.c build/presets_test
	./build/presets_test
	$(CC) -O2 -std=gnu11 -ffp-contract=off -Itessera/firmware/src/x0x -o build/level_test tests/level_test.c -lm
	./build/level_test
	python3 tests/app_host.py tests/pages_test.c build/pages_test
	./build/pages_test
	python3 tests/app_host.py tests/tabs_test.c build/tabs_test
	./build/tabs_test
	python3 tests/app_host.py tests/menus_test.c build/menus_test
	./build/menus_test
	python3 tests/app_host.py tests/sim_test.c build/sim_test
	./build/sim_test
	python3 tests/app_host.py tests/brake_test.c build/brake_test
	./build/brake_test
	python3 tests/app_host.py tests/reels_test.c build/reels_test
	./build/reels_test
	python3 tests/app_host.py tests/midiout_test.c build/midiout_test
	./build/midiout_test
	python3 tests/app_host.py tests/crow_test.c build/crow_test
	./build/crow_test
	python3 tests/app_host.py tests/mark_test.c build/mark_test
	./build/mark_test
	python3 tests/app_host.py tests/record_test.c build/record_test
	./build/record_test
	python3 tests/app_host.py tests/drums_test.c build/drums_test
	./build/drums_test
	python3 tests/app_host.py tests/mosaic_test.c build/mosaic_test
	./build/mosaic_test
	python3 tests/app_host.py tests/usbin_test.c build/usbin_test
	./build/usbin_test
	python3 tests/app_host.py tests/keys_test.c build/keys_test
	./build/keys_test
	python3 tests/app_host.py tests/moves_test.c build/moves_test
	./build/moves_test
	python3 tests/app_host.py tests/reverse_test.c build/reverse_test
	./build/reverse_test
	python3 tests/app_host.py tests/quantise_test.c build/quantise_test
	./build/quantise_test
	python3 tests/app_host.py tests/trim_test.c build/trim_test
	./build/trim_test
	python3 tests/app_host.py tests/arp_test.c build/arp_test
	./build/arp_test
	python3 tests/app_host.py tests/layers_test.c build/layers_test
	./build/layers_test
	python3 tests/app_host.py tests/soak_test.c build/soak_test
	./build/soak_test
	python3 tests/app_host.py tests/help_test.c build/help_test
	./build/help_test
	python3 tests/app_host.py tests/keyhelp_test.c build/keyhelp_test
	./build/keyhelp_test
	python3 tests/app_host.py tests/backup_test.c build/backup_test
	./build/backup_test
	python3 tests/app_host.py tests/shed_test.c build/shed_test
	./build/shed_test
	python3 tests/app_host.py tests/phrase_test.c build/phrase_test
	./build/phrase_test
	python3 tests/app_host.py tests/sim_file_test.c build/sim_file_test
	./build/sim_file_test
	python3 tests/app_host.py tests/usbname_test.c build/usbname_test
	./build/usbname_test
	python3 tests/app_host.py tests/sounds_test.c build/sounds_test
	./build/sounds_test
	python3 tests/app_host.py tests/usbhost_test.c build/usbhost_test
	./build/usbhost_test
	python3 tests/app_host.py tests/lights_test.c build/lights_test
	./build/lights_test
	python3 tests/app_host.py tests/dark_test.c build/dark_test
	./build/dark_test
	python3 tests/app_host.py tests/mixer_test.c build/mixer_test
	./build/mixer_test
	python3 tools/gen_manual.py --check
	python3 tools/gen_cheatsheet.py --check
	python3 tools/gen_mark.py --check
	python3 tests/about_qr_test.py
	python3 tests/identity_test.py
	python3 tests/site_test.py

# the guide's screens, from the firmware as it plays (needs clang, Pillow)
screens: tests/app_host.py tests/screens.c app/*.c
	python3 tests/app_host.py tests/screens.c build/screens
	@mkdir -p build/shots
	./build/screens build/shots
	python3 -c "import glob, os; from PIL import Image; [Image.open(f).convert('RGB').save('docs/img/' + os.path.basename(f)[:-3] + 'png') for f in glob.glob('build/shots/screen-*.ppm')]"
	@mkdir -p build/shots-day
	./build/screens build/shots-day day
	python3 -c "import glob, os; from PIL import Image; [Image.open(f).convert('RGB').save('docs/img/' + os.path.basename(f)[:-4] + '-day.png') for f in glob.glob('build/shots-day/screen-*.ppm') if not f.endswith('screen-day.ppm')]"
	python3 tools/gen_hero.py build/shots

clean:
	rm -rf build
.PHONY: boot-picture test screens clean pdf

pdf:                                                    # the manual's and the cheat sheet's PDFs (Playwright, Chromium): CI makes them for the site; not committed
	python3 tools/gen_manual.py
	python3 tools/gen_cheatsheet.py
	python3 tools/gen_pdf.py
