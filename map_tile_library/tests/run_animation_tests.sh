#!/bin/bash
set -euo pipefail
library_root="$(cd "$(dirname "$0")/.." && pwd)"
core_root="$(cd "$library_root/.." && pwd)"
animation_build="$(mktemp -d /tmp/stochesia-animation-tests.XXXXXX)"
flags=(-std=c++17 -g -fsanitize=address,undefined -fno-omit-frame-pointer
       -I"$library_root/include" -I"$library_root/src" -I"$core_root/include")

for test in combat_animation map_effects moving_pose; do
  clang++ "${flags[@]}" "$library_root/tests/${test}_test.cpp" \
    "$library_root/src/occupancy_overlay.cpp" "$library_root/src/fe8_unit_visuals.cpp" \
    -o "$animation_build/$test"
  "$animation_build/$test"
done
clang++ "${flags[@]}" "$library_root/tests/effect_integration_test.cpp" \
  "$library_root/src/occupancy_overlay.cpp" "$library_root/src/fe8_unit_visuals.cpp" \
  "$library_root/src/logic_render_control.cpp" -o "$animation_build/integration"
"$animation_build/integration"
clang++ "${flags[@]}" "$library_root/tests/map_camera_test.cpp" -o "$animation_build/camera"
"$animation_build/camera"

# Link the real library frontend; do not run the window-opening monitor main.
clang++ "${flags[@]}" -fobjc-arc \
  "$library_root/tests/animation_api_test.cpp" \
  "$library_root/src/map_monitor.mm" "$library_root/src/map_tile_library.mm" \
  "$library_root/src/fe8_unit_visuals.cpp" "$library_root/src/fe8_unit_data.cpp" \
  "$library_root/src/occupancy_overlay.cpp" "$library_root/src/logic_render_control.cpp" \
  "$library_root/src/entity_animation.cpp" \
  "$core_root/src/maps.cpp" "$core_root/src/game_data.cpp" "$core_root/src/terrain_data.cpp" \
  "$core_root/src/entity_data.cpp" "$core_root/src/entity_registry.cpp" \
  "$core_root/src/general_pathtracing.cpp" "$core_root/src/pathfinder.cpp" \
  "$core_root/src/mechanics.cpp" "$core_root/src/map_ascii.cpp" "$core_root/src/mechanics_ascii.cpp" \
  -framework Cocoa -framework CoreFoundation -framework CoreGraphics -framework ImageIO \
  -o "$animation_build/api"
"$animation_build/api" "${1:-}"
echo "Animation tests passed. Binaries: $animation_build"
