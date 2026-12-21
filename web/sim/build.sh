#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The web simulator: the whole firmware to WebAssembly (tests/app_host.py --wasm with web/sim/sim.c) and the page
# into build/sim/ (index.html, worklet.js, reel.wasm). Served from the project page's /sim/ (build.yml's pages job).
#   web/sim/build.sh            (needs clang and Emscripten's emcc: on the PATH, or emsdk in ~/emsdk or $EMSDK)
# Then: python3 -m http.server -d build and open http://localhost:8000/sim/ (AudioWorklet needs a server). The page's
# links to ../img/ and ../tessera-mono.woff find the project page's files when build/sim/ sits beside them (the site).
set -e
cd "$(dirname "$0")/../.."
command -v emcc >/dev/null 2>&1 || PATH="${EMSDK:-$HOME/emsdk}/upstream/emscripten:$PATH"   # emsdk, not activated
command -v emcc >/dev/null 2>&1 || { echo "emcc not found: install Emscripten (emsdk)"; exit 1; }
OUT=build/sim
mkdir -p "$OUT"
python3 tests/app_host.py --wasm web/sim/sim.c "$OUT/reel.wasm"
cp web/sim/index.html web/sim/worklet.js web/sim/panel.js "$OUT/"
echo "sim      $OUT/reel.wasm  $(wc -c < "$OUT/reel.wasm") B"
