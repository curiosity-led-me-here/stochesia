# Map-animation API

These are callable C++ presentation endpoints, not demo commands. They live
entirely in `map_tile_library`. They do not create windows, open menus, choose
targets, run combat/pathfinding, or change gameplay HP, factions, inventories,
locations, occupancy, or terrain. The game supplies approved outcomes.

## Bind once, then trigger

```cpp
#include "entity_animation.h"

fe_tiles::AnimationRenderer renderer;
renderer.load_map(board); // your existing Mapmaker
auto actor_fx = renderer.entity(actor, fe_tiles::UnitVisual::Eirika);
auto target_fx = renderer.entity(target, fe_tiles::UnitVisual::Soldier,
                                 fe_tiles::GuildColor::enemy());
renderer.sync_units({&actor, &target});
```

Entities need positive IDs and `{x,y}` locations. Handles do not own entities:
keep both the entities and renderer alive. Your existing frontend can render
the frame data; `MapMonitor` already paints the effects below.

Each row is a **separate action**, not a sequence to execute simultaneously.

| Action | Endpoint | Caller supplies / presentation behavior |
|---|---|---|
| Hit | `actor_fx.dash(target, hp_after)` | Resolved HP; lunge, impact flash, HP roll, return |
| Critical | `actor_fx.critical(target, hp_after)` | Resolved HP; palette flashes, sprite/background shake |
| Miss | `actor_fx.miss(target)` | Lunge and original MISS growth/fragment frames |
| No attack | `actor_fx.wait(target)` | Facing and pause only |
| Death | `target_fx.death()` | Explicitly start after final combat round; frozen sprite fades |
| Heal | `target_fx.heal(hp_after, fe_tiles::HealStyle::Heal)` | Heal/Mend/Recover original art; visual HP result |
| Warp | `target_fx.warp(from, destination)` | Two `Cell{x,y}` values; disappear/reappear with source FX |
| Rescue | `target_fx.rescue_into(carrier_cell)` | Animate the **carried unit**, then hide it |
| Drop | `target_fx.drop_from(carrier_cell, destination)` | Animate the carried unit outward and leave it visible |
| Give/take | `target_fx.transfer(from_carrier, to_carrier)` | Animate the carried unit between adjacent carriers, then hide |
| Reinforcement / building exit | `target_fx.enter(approved_route)` | Ordered `vector<Cell>`; no spawning or pathfinding |
| Recruitment | `target_fx.recruit(fe_tiles::GuildColor::player())` | Immediate renderer palette switch, not a faction mutation |
| Trade | `actor_fx.trade_with(target)` | Immediate completion; no map FX or trade menu |
| Village destruction | `monitor.animate_village_destruction(destroyed_recipe)` | Crossfade into caller-supplied literal terrain recipe |

Camera zoom is a separate presentation endpoint:

```cpp
monitor.animate_zoom_out(0.5, 24); // zoom out from the current pan centre
// Later, once the game chooses to return to the usual view:
monitor.animate_zoom_reset(24);
```

The map, units, cursor, highlights, and effects scale together; sidebar and
other screen-space UI retain their size. `monitor.is_zooming()` and
`monitor.zoom_scale()` expose progress. An open monitor advances the zoom on
its existing 60 Hz timer. Offscreen callers use `monitor.tick_zoom_animation()`
once per frame and can save frames with `monitor.write_frame_png(path)`. The
focused map view also binds `-` to zoom out and `=` (or shifted `+`) to zoom
in. Each press changes the scale by 0.25 over 12 frames, between 1.0 and 0.25.
Those plain keys are handled before the game's `on_key` callback; other keys
still reach it. The game may also call the endpoints directly.

Rescue/drop/transfer accept an optional `UnitVisual` for the carried sprite,
so the game can request a dismounted visual where appropriate. Each moves one
cardinal tile in eight frames. Reinforcement routes can start one tile outside
the map, then enter and stay inside; routes from a building start inside.
Intermediate route cells must be cardinally adjacent. The game is responsible
for legality, collision, inventory, and rescue-capacity rules.

“Summon” here means the requested reinforcement/building entrance. It is not
FE8's separate magical Summon spell. Trade has no standalone map animation in
FE8, and recruitment changes palette; neither API invents a particle effect.

## Completion and ownership

There is one active unit presentation at a time. Starting another effect while
busy throws `std::logic_error`; invalid routes/coordinates also throw. Poll
`renderer.is_busy()` before dispatch. No queue is hidden inside the API.

Drive `renderer.tick_60hz()` once per game frame. An already-open `MapMonitor`
does this by default; do not tick it a second time. With a different frontend,
draw `unit_poses()`, `health_bars()`, `map_effect()`, `hit_effect()`,
`miss_effect()`, and `death_effects()` as appropriate. Source-sized heal, warp,
and MISS rasterizers are in `src/map_effect_pixels.h`; no Cocoa types are used
in the animation state machines or raster data.

For heal, warp, rescue/drop/transfer, entrances, recruitment, and trade:

```cpp
// In your existing frame/update loop, after ticking:
if (auto finished = renderer.take_completed_effect())
{
    // finished->kind, finished->entity_id, finished->destination
    // Commit your already-approved game action if you haven't done so yet.
    // Then renderer.sync_units(your_current_visible_units);
}
```

Consume completion **before starting another effect**: it is one optional
completion record, not a history queue. Recruitment and trade complete
immediately, so poll them even if `is_busy()` never became true.

Finished positional effects retain their last visual pose until synchronization
to avoid snapping back. Rescued/transferred units stay hidden until the next
explicit sync; pass only the units your game wants on the board (not passengers).
The renderer's occupancy is unchanged throughout. After warp/drop/entrance,
the game commits the destination before syncing. After recruitment, the game
commits allegiance and updates its renderer team-color bindings as needed.

Hit/critical/miss/wait/death use the existing `is_busy()` completion contract,
not `take_completed_effect()`. Do not sync HP before starting a resolved hit or
heal: `dash(target, hp_after)`, `critical(...)`, and `heal(...)` stage the visual
HP target at the correct effect frame. The Entity's HP is never written by them.
Death is **not** triggered automatically by a zero-HP hit; queue it after the
last round. Keep the Entity alive in memory until its animation handle is no
longer needed, even if the game has marked it defeated.

Village destruction belongs to the terrain renderer: supply an updated
`maps::MapRecipe` with the same map dimensions, then poll
`monitor.is_presenting_map_change()`. It changes the displayed recipe only;
the game still commits its own terrain data. It preserves the current camera.
The monitor timer advances the crossfade; for offscreen use, call
`monitor.tick_map_animation()` yourself. Do not use both clocks at once.

## Source and fidelity

Traced against local `fireemblem8j` commit `6ad3525d` (its FE8U build), with
the corresponding routines in the README's
[FE8U decompilation](https://github.com/FireEmblemUniverse/fireemblem8u)
as the second reference. [Checklist and routine names](ANIMATION_TODO.md).

| Presentation | Implemented source schedule, at 60 Hz |
|---|---|
| Basic hit | 4-pixel lunge; impact at tick 6; hold for HP; 4-step return and pause |
| MISS | 28-frame OBJ script: 9 growth, 10 hold, three 3-frame fragment steps |
| Critical | Source palette pulses, alternating sprite shake and background shake |
| Death | 32-frame blend, including palette restoration, followed by 15-frame hold |
| Heal/Mend/Recover | 133-frame nominal sequence; extends for slow HP rolls without freezing artwork |
| Warp | 212-frame sequence, including departure and arrival, sprite hiding and palette fades |
| Rescue/drop/transfer | 2 original pixels/frame, 8 frames per adjacent tile |
| Reinforcement | Same 2-pixel motion over the supplied route |
| Village terrain | Original-to-new alpha steps 16 through 0; 17 drawable frames |

Heal, warp, spark, and MISS graphics/palettes are decoded from the existing
user-supplied FE8U ROM, verified against the source checksum
`c25b145e37456171ada4b0d440bf88a19f4d509f`. The generated header ships only the
needed effect data, not a ROM. Normal builds do not need a ROM or Python.
`tools/import_map_effects.py <rom>` regenerates that header reproducibly.

This is **map presentation**, not full-screen battle scenes, every weapon spell,
or a GBA emulator. Sound playback is not added. The game still chooses when to
trigger camera zoom. Timings and artwork were source-traced, deterministic
tests pass, and native output frames were inspected; an emulator frame-by-frame
comparison has not been performed, so this is not a claim of pixel-perfect
hardware equivalence (notably blending/color output).

## Verify without opening a window

From the repository root on macOS:

```sh
bash map_tile_library/tests/run_animation_tests.sh
```

This builds in a fresh `/tmp` directory with AddressSanitizer and
UndefinedBehaviorSanitizer. It runs combat/effect timeline tests, integration
tests, movement/camera regressions, and a public-API test linked to the actual
Cocoa renderer. No game executable, window, or menu is launched.

To save rendered PNG frames as well:

```sh
bash map_tile_library/tests/run_animation_tests.sh /tmp/stochesia-animation-review
```

The optional `tests/make_animation_review.py` combines those frames into a
contact sheet and GIFs; it requires Pillow. Those are review artifacts only.
All effect behavior is reached through the public methods above, without test
entity IDs, fixed routes, or demo command strings in the animation implementation.
