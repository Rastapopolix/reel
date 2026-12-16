# Soft Wax: host builds (the sound prototype). The FM-1 build comes later, on Tessera's platform.
CFLAGS ?= -O2 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -std=c11
SRC = dsp/chord.c dsp/delay.c dsp/space.c dsp/engine.c

build/render: host/render.c $(SRC) dsp/*.h
	@mkdir -p build
	$(CC) $(CFLAGS) -o $@ host/render.c $(SRC) -lm

demos: build/render
	@mkdir -p out
	./build/render out

clean:
	rm -rf build out
.PHONY: demos clean
