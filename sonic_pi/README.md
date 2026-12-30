# The Save File Still Knows Your Name

An original, self-contained Sonic Pi memory-suite: old game menus, a sunlit
bedroom, bicycles after school, rain against a car window, a first computer at
midnight, and the strange ache of seeing an old save file years later.

## Play it

1. Open Sonic Pi 5.x.
2. Copy the complete contents of
   `the_save_file_still_knows_your_name.rb` into an empty buffer.
3. Put on headphones and press **Run**.

The full form is approximately **7 minutes 40 seconds** at 96 BPM. The writing
creates half-time and double-time illusions, so sections feel like 48, 96, and
192 BPM without risking sync drift.

## Audition a section

At the top of the score, change `:sftkyn_start_bar` from `0` to one of these
values before pressing Run:

| Bar | Section |
| ---: | --- |
| 0 | The cartridge wakes |
| 8 | Sunlight in the old bedroom |
| 32 | Bicycles after school |
| 64 | The memory glitches |
| 80 | Rain on the car window |
| 104 | All the years at once |
| 152 | Credits for a life still in progress |
| 176 | Porch light / power down |

The other useful control is `:sftkyn_master_amp`. The default `0.82` leaves
headroom for the climax; lower it if your speakers distort.

## What is happening musically

- Ten cue-synchronized layers share a 184-bar conductor, so dense patterns do
  not drift.
- A recurring D-major/B-minor melody ends on E—an unanswered question—until
  the final reprise resolves it to D.
- The G-minor-six chord is the emotional hinge: home is recognizable, but it
  is no longer exactly the place you remember.
- Hand-voiced extended harmony, evolving orchestration, a seven-step glitch
  phase, breakbeat ghosts, a delayed canon, chiptune particles, music-box lead,
  room noise, tape hiss, and a final eight-beat noise tail create the memory arc.
- Every sound is built into Sonic Pi. No sample paths or other dependencies are
  required.

