#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
repo="${1:-$(cd .. && pwd)}"
if (( $# > 0 )); then shift; fi
library="$repo/map_tile_library"
game_loop="${GAME_LOOP_CPP:-game_loop.cpp}"
output="${STOCHESIA_WEB_OUTPUT:-stochesia-binary.js}"

"${EMXX:-em++}" -std=c++17 -O2 -fexceptions -sDISABLE_EXCEPTION_CATCHING=0 \
    -sMODULARIZE=1 -sEXPORT_NAME=createStochesia -sENVIRONMENT=web \
    -sEXPORTED_RUNTIME_METHODS=UTF8ToString -sFILESYSTEM=0 -sALLOW_MEMORY_GROWTH=1 -sSINGLE_FILE=1 --no-entry \
    -I. -Icpp -I"$repo/include" -I"$library/include" -I"$library/src" \
    "$game_loop" cpp/web_host.cpp cpp/demo.cpp cpp/presentation.cpp \
    "$library"/src/{entity_animation,occupancy_overlay,logic_render_control,fe8_unit_visuals,fe8_unit_data}.cpp \
    "$repo/src/pathfinder.cpp" "$@" \
    -o "$output"
