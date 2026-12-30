# FE8 map animation convergence

Scope: animation code and its tests/assets inside `map_tile_library` only.
No new windows, menus, gameplay mechanics, or edits to the parent game's code.

References named by the project's README:
- https://github.com/laqieer/fireemblem8j
- https://github.com/FireEmblemUniverse/fireemblem8u
- https://github.com/FEBuilderGBA/FEBuilderGBA (asset/reference tooling)

Local source currently being traced: `/Users/ashu/FE8` at `6ad3525d`.
Record exact routines and any remaining fidelity limits as each item is done.

## Ordered work

- [x] 1. Battle and death: lunge schedule, hit/critical palette changes,
  sprite shake, death blend and completion timing.
- [x] 2. Heal: source artwork and timeline, with caller-supplied HP result.
- [x] 3. Warp: departure/arrival effects and visibility handoff.
- [x] 4. Village destruction: source effect and caller-owned terrain change.
- [x] 5. Rescue/drop/transfer: unit motion and visibility.
- [x] 6. Trade: verify what FE8 actually animates outside its trade menu.
- [x] 7. Reinforcement/summon: entrance routes from an edge or building;
  distinguish those from FE8's magical summon effect.
- [x] 8. Recruitment: source behavior for faction/palette change.
- [x] 9. Build, deterministic animation checks, and visual frame inspection.
- [x] 10. Add a presentation-only zoom-out/reset endpoint for the current
  camera pan, with `-`/`=` map-view bindings and no window changes.

Existing frontend work and gameplay ownership must be preserved. Completion
means a usable presentation API, not a new implementation of game rules.

## Implementation record

1. `mapanim_spellassoc.c: ProcScr_MapAnimDefaultItemEffect`, `mu.c:
   ProcScr_MuHitFlash / ProcScr_MuCritFlash / MU_StartDeathFade`, and `ap.c`:
   source lunge, HP gate, accelerated frame carry, palette/shake and death
   timing. Also decoded `Obj_MapAnimMISS` and `Img_MapAnimMISS` from
   `data_9A31F8.s`, replacing the old invented zoom/fade with original frames.
2. `mapanim_spellassoc.c` heal sequence and `mapanim_staffeffect.c:
   MapAnimEffectAnimator`: original Heal/Mend/Recover pixels, rotating palette,
   blend coefficients, HP release and completion gate.
3. `ProcScr_SpellAssocWarp`, `mapanim_spellassocfx.c` star effects,
   `mu.c: StartMuFadeIntoFlash / StartMuFadeFromFlash`: original TSA frames,
   sine table, spark motion, departure/arrival poses and hidden interval.
4. `cp_perform.c: AiPillageAction`, `eventscr_utils.c: TriggerMapChanges`,
   `bmxfade.c`: terrain crossfade. Caller supplies destroyed-village tiles;
   no popup/window is added, and no gameplay terrain is changed.
5. `koido.c` rescue/drop/give/take plus MU default movement: carried-unit
   motion and visibility; optional caller-selected dismounted visual.
6. `bmmenu.c` trade starts a menu and sets gameplay action state. No independent
   map trade FX exists there: API provides immediate completion, no menu.
7. MU/event REDA movement: arbitrary caller-approved cardinal entrance routes
   from one tile off-map or an on-map building. No spawn mechanics are implied.
8. `bmunit.c: UnitChangeFaction` and event sprite refresh: immediate rendered
   allegiance palette switch; game-owned faction is untouched.
9. AddressSanitizer + UndefinedBehaviorSanitizer tests cover the state machines,
   public endpoints, rendering integration, movement/camera regressions, and
   gameplay immutability. Native frames were rendered offscreen and inspected
   for death, heal, warp, MISS, and terrain transitions. No window was opened.
10. `MapMonitor` now scales terrain, units, effects, highlights and cursor
    together about the current camera view. The sidebar keeps its size. The
    public zoom-out/reset calls use the existing timer or manual offscreen ticks.
    The focused view reserves `-`/`=` for 0.25-scale keyboard steps; offscreen
    frames and deterministic scale/key tests cover both directions.

## Fidelity boundary

- Complete for the requested **map-animation API pass**, not all FE8 graphics.
- No sound playback, menus, full-screen battle scenes, magical Summon spell,
  or automatic game rules. Reinforcement entrance is the requested summon form.
- No emulator side-by-side frame comparison yet; native blending/color output
  and frontend camera choreography are not claimed hardware-identical.
- Trade and recruitment intentionally do not fabricate nonexistent map FX.
- Public usage and lifecycle: [ANIMATION_API.md](ANIMATION_API.md).
