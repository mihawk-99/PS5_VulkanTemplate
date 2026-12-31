#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")/.."
if ! command -v emcmake >/dev/null && [[ -f ../.deps/emsdk/emsdk_env.sh ]]; then
    source ../.deps/emsdk/emsdk_env.sh >/dev/null
fi
command -v emcmake >/dev/null || { echo 'Activate Emscripten first (see website/README.md)' >&2; exit 1; }
kit=$(../ps5/ui/setup-kit.sh)
build=../build/website
mkdir -p "$build" public/runtime
python3 ../ps5/tools/catalogue.py "$build"
emcmake cmake -S native -B "$build" -G Ninja
cmake --build "$build" --parallel "${JOBS:-6}"
cp "$build"/layouts.{mjs,data,wasm} "$kit"/THIRD_PARTY_NOTICES.md public/runtime/
cp "$kit"/assets/fonts/*LICENSE* public/runtime/
