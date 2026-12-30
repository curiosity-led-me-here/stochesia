# THE SAVE FILE STILL KNOWS YOUR NAME
# An original Sonic Pi memory-suite by Codex
#
# Sonic Pi 5.x | ~7:40 | headphones recommended
#
# Emotional map:
#   0:00  the cartridge wakes
#   0:20  sunlight in the old bedroom
#   1:20  bicycles after school
#   2:40  the memory glitches
#   3:20  rain on the car window
#   4:20  all the years at once
#   6:20  credits for a life still in progress
#   7:20  porch light / power down
#
# Everything is generated from Sonic Pi's built-in synths and samples.
# There are no external audio-file dependencies and no borrowed melodies.

use_bpm 96
use_debug false
use_random_seed 2003

# -----------------------------------------------------------------------------
# USER CONTROLS
# -----------------------------------------------------------------------------
# Keep master_amp around 0.70-0.90. The arrangement gets intentionally huge.
set :sftkyn_master_amp, 0.82

# Set this to a section start to audition without waiting:
#   0   boot        8   bedroom      32  bicycle      64  glitch
#   80  rain        104 finale       152 credits      176 afterglow
set :sftkyn_start_bar, 0

# Internal state is namespaced so it will not collide with other buffers.
set :sftkyn_bar, 0
set :sftkyn_scene, :boot
set :sftkyn_scene_bar, 0
set :sftkyn_cursor, get(:sftkyn_start_bar)
set :sftkyn_finished, false

# -----------------------------------------------------------------------------
# FORM, HARMONY, AND VOICE LEADING
# -----------------------------------------------------------------------------

define :sftkyn_scene_at do |bar|
  case bar
  when 0...8
    :boot
  when 8...32
    :bedroom
  when 32...64
    :bicycle
  when 64...80
    :glitch
  when 80...104
    :rain
  when 104...152
    :all_years
  when 152...176
    :credits
  else
    :afterglow
  end
end

define :sftkyn_scene_start do |scene|
  case scene
  when :boot then 0
  when :bedroom then 8
  when :bicycle then 32
  when :glitch then 64
  when :rain then 80
  when :all_years then 104
  when :credits then 152
  else 176
  end
end

define :sftkyn_scene_length do |scene|
  case scene
  when :boot then 8
  when :bedroom then 24
  when :bicycle then 32
  when :glitch then 16
  when :rain then 24
  when :all_years then 48
  when :credits then 24
  else 8
  end
end

define :sftkyn_chord_at do |scene, b|
  case scene
  when :boot
    (ring :bm9, :gmaj7, :dadd9_a, :asus)[b % 4]
  when :bedroom
    (ring :bm9, :gmaj7, :dadd9, :a6,
          :em7, :gmaj7, :d_fs, :a)[b % 8]
  when :bicycle
    if b < 24
      (ring :dmaj9, :a_cs, :bm7, :gmaj7,
            :d_fs, :em7, :gm6, :a7sus)[b % 8]
    else
      (ring :dmaj9, :a_cs, :bm7, :gmaj7,
            :d_fs, :em7, :bbmaj7, :a7sus)[b % 8]
    end
  when :glitch
    (ring :bm9, :bm9, :cmaj7s11, :cmaj7s11,
          :gmaj7, :gmaj7, :fs7b9, :fs7b9)[b % 8]
  when :rain
    (ring :em9, :bm_d, :gmaj7, :d_fs,
          :cmaj7, :g_b, :em9, :fs7sus)[b % 8]
  when :all_years
    if b < 32
      (ring :dmaj9, :a_cs, :bm11, :gmaj9,
            :em9, :gm6, :d_a, :a7sus,
            :bm9, :gmaj9, :d_fs, :a_add9,
            :em9, :gm6, :d_a, :a7b9)[b % 16]
    elsif b < 40
      (ring :bm9, :fsm_a, :gmaj9, :d_fs,
            :em9, :cmaj7s11, :gm6_bb, :a7b9)[b % 8]
    else
      (ring :gmaj7, :a, :fsm7, :bm9,
            :em7, :gm6, :d_a, :a7sus)[b % 8]
    end
  when :credits
    (ring :d6_9, :a_cs, :bm11, :gmaj9,
          :em9, :gm6, :d_a, :a7sus)[b % 8]
  else
    (ring :d6_9, :d6_9, :gm6_d, :gm6_d,
          :dadd9, :dadd9, :d6_9, :d6_9)[b % 8]
  end
end

# Hand-voiced chords keep common tones hanging in the air between changes.
define :sftkyn_voicing do |name|
  case name
  when :bm9      then [:fs3, :a3, :cs4, :d4, :fs4]
  when :bm7      then [:fs3, :a3, :b3, :d4, :fs4]
  when :bm11     then [:fs3, :a3, :cs4, :e4, :fs4]
  when :gmaj7    then [:fs3, :g3, :b3, :d4, :fs4]
  when :gmaj9    then [:fs3, :a3, :b3, :d4, :g4]
  when :dadd9_a  then [:a2, :d3, :e3, :fs3, :a3]
  when :dadd9    then [:d3, :a3, :d4, :e4, :fs4]
  when :dmaj9    then [:a2, :cs3, :e3, :fs3, :a3]
  when :d6_9     then [:d3, :a3, :b3, :e4, :fs4]
  when :asus     then [:a2, :e3, :a3, :b3, :d4]
  when :a7sus    then [:a2, :e3, :g3, :b3, :d4]
  when :a7b9     then [:a2, :g3, :bb3, :cs4, :e4]
  when :a6       then [:a2, :e3, :fs3, :a3, :cs4]
  when :a_add9   then [:a2, :e3, :a3, :b3, :cs4]
  when :a        then [:a2, :e3, :a3, :cs4, :e4]
  when :a_cs     then [:cs3, :a3, :b3, :e4, :fs4]
  when :em7      then [:e3, :b3, :d4, :e4, :g4]
  when :em9      then [:e3, :b3, :d4, :fs4, :g4]
  when :gm6      then [:g2, :d3, :e3, :g3, :bb3]
  when :gm6_d    then [:d3, :g3, :bb3, :d4, :e4]
  when :gm6_bb   then [:bb2, :d3, :e3, :g3, :bb3]
  when :d_fs     then [:fs2, :a3, :d4, :e4, :fs4]
  when :d_a      then [:a2, :d3, :e3, :fs3, :a3]
  when :bbmaj7   then [:bb2, :f3, :a3, :d4, :f4]
  when :cmaj7    then [:c3, :g3, :b3, :d4, :e4]
  when :cmaj7s11 then [:c3, :g3, :b3, :d4, :fs4]
  when :fs7b9    then [:fs2, :cs3, :e3, :g3, :as3]
  when :fs7sus   then [:fs2, :cs3, :e3, :a3, :b3]
  when :fsm7     then [:fs2, :cs3, :e3, :a3, :cs4]
  when :fsm_a    then [:a2, :cs3, :fs3, :a3, :cs4]
  when :bm_d     then [:d3, :fs3, :a3, :b3, :e4]
  when :g_b      then [:b2, :d3, :g3, :a3, :b3]
  else [:d3, :a3, :d4, :e4, :fs4]
  end
end

define :sftkyn_root do |name|
  case name
  when :bm9, :bm7, :bm11 then :b1
  when :gmaj7, :gmaj9, :gm6 then :g1
  when :dadd9_a, :d_a then :a1
  when :dadd9, :dmaj9, :d6_9, :gm6_d then :d2
  when :asus, :a7sus, :a7b9, :a6, :a_add9, :a then :a1
  when :a_cs then :cs2
  when :em7, :em9 then :e2
  when :d_fs, :fs7b9, :fs7sus, :fsm7 then :fs1
  when :bbmaj7, :gm6_bb then :bb1
  when :cmaj7, :cmaj7s11 then :c2
  when :fsm_a then :a1
  when :bm_d then :d2
  when :g_b then :b1
  else :d2
  end
end

# -----------------------------------------------------------------------------
# MELODIC DNA
# The final E is an unresolved question until the last porch-light reprise.
# -----------------------------------------------------------------------------

define :sftkyn_main_bar do |i, resolve|
  case i % 4
  when 0
    [[:d5, 0.75, 0.90], [:fs5, 0.25, 0.68],
     [:b5, 0.50, 0.88], [:a5, 0.50, 0.72],
     [:e6, 1.00, 1.00], [:cs6, 0.50, 0.68], [:a5, 0.50, 0.76]]
  when 1
    [[:fs5, 1.00, 0.80], [(resolve ? :d5 : :e5), 1.00, 0.92],
     [nil, 2.00, 0.00]]
  when 2
    [[:a4, 0.50, 0.62], [:cs5, 0.50, 0.72], [:e5, 1.00, 0.88],
     [:g5, 0.50, 0.76], [:fs5, 0.50, 0.70], [:d5, 1.00, 0.86]]
  else
    [[:e5, 0.50, 0.66], [:cs5, 1.50, 0.78], [nil, 2.00, 0.00]]
  end
end

define :sftkyn_fast_bar do |i|
  case i % 4
  when 0
    [[:d5, 0.50, 0.82], [:fs5, 0.50, 0.66], [:b5, 0.50, 0.92],
     [:a5, 0.50, 0.70], [:e6, 0.50, 1.00], [:cs6, 0.50, 0.66],
     [:a5, 0.50, 0.74], [:fs5, 0.50, 0.86]]
  when 1
    [[:e5, 0.50, 0.82], [nil, 0.50, 0.00], [:a4, 0.50, 0.62],
     [:cs5, 0.50, 0.74], [:e5, 0.50, 0.86], [:g5, 0.50, 0.78],
     [:fs5, 0.50, 0.72], [:d5, 0.50, 0.88]]
  when 2
    [[:b4, 0.25, 0.58], [:cs5, 0.25, 0.62], [:d5, 0.50, 0.76],
     [:fs5, 0.50, 0.84], [:a5, 0.50, 0.94], [:g5, 0.50, 0.74],
     [:fs5, 0.50, 0.70], [:e5, 0.50, 0.78], [:cs5, 0.50, 0.68]]
  else
    [[:d5, 1.00, 0.90], [nil, 0.50, 0.00], [:a5, 0.50, 0.80],
     [:fs5, 0.50, 0.70], [:e5, 0.50, 0.66], [:d5, 1.00, 0.84]]
  end
end

define :sftkyn_answer_bar do |i|
  case i % 4
  when 0
    [[nil, 1.00, 0.00], [:a4, 0.50, 0.60], [:cs5, 0.50, 0.72],
     [:e5, 1.00, 0.84], [:g5, 1.00, 0.74]]
  when 1
    [[:fs5, 0.50, 0.72], [:d5, 1.00, 0.82], [:e5, 0.50, 0.66],
     [:cs5, 1.50, 0.76], [nil, 0.50, 0.00]]
  when 2
    [[:fs4, 0.50, 0.54], [:a4, 0.50, 0.64], [:d5, 1.00, 0.80],
     [:cs5, 0.50, 0.62], [:b4, 0.50, 0.66], [:a4, 1.00, 0.74]]
  else
    [[nil, 1.00, 0.00], [:e5, 0.50, 0.66], [:fs5, 0.50, 0.72],
     [:a5, 1.00, 0.82], [:cs5, 1.00, 0.68]]
  end
end

define :sftkyn_lead_events do |scene, b|
  case scene
  when :boot
    if b == 2 || b == 6
      [[:d5, 1.00, 0.65], [:fs5, 1.00, 0.72], [:b5, 2.00, 0.84]]
    else
      [[nil, 4.00, 0.00]]
    end
  when :bedroom
    b % 8 < 4 ? sftkyn_main_bar(b, false) : [[nil, 4.00, 0.00]]
  when :bicycle
    sftkyn_fast_bar(b)
  when :glitch
    fragments = [
      [[:d5, 0.25, 0.70], [nil, 0.75, 0.00], [:b5, 0.50, 0.82],
       [nil, 1.50, 0.00], [:fs4, 0.25, 0.58], [nil, 0.75, 0.00]],
      [[nil, 0.50, 0.00], [:e6, 0.25, 0.88], [:cs5, 0.25, 0.60],
       [nil, 1.00, 0.00], [:a5, 0.50, 0.72], [nil, 1.50, 0.00]],
      [[nil, 1.00, 0.00], [:d4, 0.50, 0.55], [:fs5, 0.25, 0.78],
       [:e5, 0.25, 0.66], [nil, 2.00, 0.00]],
      [[:b5, 0.25, 0.82], [:a4, 0.25, 0.56], [nil, 0.50, 0.00],
       [:cs6, 0.25, 0.82], [nil, 2.75, 0.00]]
    ]
    fragments[b % 4]
  when :rain
    rain_notes = (ring :d5, :fs5, :b5, :a5, :e5, :cs5, :a4, :fs4)
    [[rain_notes[b % 8], 2.00, 0.72], [nil, 2.00, 0.00]]
  when :all_years
    if b < 16
      sftkyn_main_bar(b, false)
    elsif b < 40
      sftkyn_fast_bar(b)
    else
      sftkyn_main_bar(b, false)
    end
  when :credits
    if b < 8
      sftkyn_main_bar(b, false)
    elsif b < 16
      b.even? ? sftkyn_main_bar(b, false) : [[nil, 4.00, 0.00]]
    else
      final_notes = (ring :d5, :fs5, :b5, :a5, :e5, :cs5, :e5, :d5)
      [[final_notes[b - 16], 2.00, 0.72], [nil, 2.00, 0.00]]
    end
  else
    porch = (ring :d5, :fs5, :b5, :a5, :e5, :cs5, :e5, :d5)
    [[porch[b % 8], 2.00, (b == 7 ? 0.92 : 0.62)], [nil, 2.00, 0.00]]
  end
end

define :sftkyn_perform_line do |events, synth_name, amp_scale, shift, pan_base, tail|
  use_synth synth_name
  events.each_with_index do |event, i|
    n = event[0]
    duration = event[1]
    strength = event[2]
    if n
      stereo = pan_base + (i.even? ? -0.10 : 0.10)
      play note(n) + shift,
        amp: amp_scale * strength,
        pan: stereo,
        attack: 0.01,
        sustain: duration * 0.42,
        release: tail
    end
    sleep duration
  end
end

# -----------------------------------------------------------------------------
# LAYER 1: OLD-PHOTOGRAPH PADS
# -----------------------------------------------------------------------------

live_loop :sftkyn_old_photographs, auto_cue: false do
  sync :sftkyn_bar_cue
  stop if get(:sftkyn_finished)

  scene = get(:sftkyn_scene)
  b = get(:sftkyn_scene_bar)
  name = sftkyn_chord_at(scene, b)
  notes = sftkyn_voicing(name)
  master = get(:sftkyn_master_amp)

  settings = case scene
             when :boot then [:hollow, 68, 0.25, 1.10, 3.10, 2.50]
             when :bedroom then [:blade, 86, 0.34, 0.45, 3.10, 1.80]
             when :bicycle then [:prophet, 104, 0.36, 0.18, 3.20, 1.25]
             when :glitch then [:hollow, 76, 0.30, 0.70, 2.70, 2.20]
             when :rain then [:blade, 78, 0.36, 0.90, 2.80, 2.40]
             when :all_years then [:prophet, 108, 0.46, 0.25, 3.20, 1.70]
             when :credits then [:blade, 88, 0.34, 0.65, 3.00, 2.20]
             else [:hollow, 66, 0.26, 1.20, 2.80, 3.20]
             end

  with_fx :lpf, cutoff: settings[1] do
    with_fx :reverb, room: 0.92, mix: 0.43 do
      use_synth settings[0]
      play_chord notes,
        amp: settings[2] * master,
        attack: settings[3],
        sustain: settings[4],
        release: settings[5]

      # At the peak, a quiet upper choir makes the harmony feel impossibly wide.
      if scene == :all_years && b >= 16
        use_synth :hollow
        play_chord notes.map { |n| note(n) + 12 },
          amp: 0.10 * master,
          attack: 1.10,
          sustain: 2.20,
          release: 2.80
      end
    end
  end
end

# -----------------------------------------------------------------------------
# LAYER 2: THE PIANO IN THE NEXT ROOM
# -----------------------------------------------------------------------------

live_loop :sftkyn_next_room_piano, auto_cue: false do
  sync :sftkyn_bar_cue
  stop if get(:sftkyn_finished)

  scene = get(:sftkyn_scene)
  b = get(:sftkyn_scene_bar)
  chord_notes = sftkyn_voicing(sftkyn_chord_at(scene, b))
  master = get(:sftkyn_master_amp)

  in_thread do
    with_fx :reverb, room: 0.78, mix: (scene == :rain ? 0.52 : 0.28) do
      use_synth :piano

      case scene
      when :boot
        if b >= 4 && b.even?
          play chord_notes[1], amp: 0.25 * master, pan: -0.18
          sleep 0.08
          play chord_notes[3], amp: 0.20 * master, pan: 0.16
        end
      when :bedroom
        chord_notes.each_with_index do |n, i|
          play n, amp: (0.28 + i * 0.022) * master,
            pan: -0.22 + i * 0.11, vel: 0.45 + i * 0.04
          sleep 0.045
        end
        sleep 1.77
        play chord_notes[2], amp: 0.17 * master, pan: 0.16, vel: 0.38
      when :bicycle
        play_chord chord_notes, amp: 0.32 * master, vel: 0.54
        sleep 1.50
        play_chord [chord_notes[1], chord_notes[3]], amp: 0.18 * master, vel: 0.42
        sleep 1.50
        play chord_notes[4], amp: 0.18 * master, pan: 0.20, vel: 0.46
      when :glitch
        if b.even?
          play note(sftkyn_root(sftkyn_chord_at(scene, b))) + 12,
            amp: 0.22 * master, pan: -0.28, vel: 0.32
          sleep 2.50
          play chord_notes[3], amp: 0.14 * master, pan: 0.30, vel: 0.28
        end
      when :rain
        chord_notes.each_with_index do |n, i|
          play n, amp: (0.26 + i * 0.018) * master,
            pan: -0.18 + i * 0.09, vel: 0.36 + i * 0.025
          sleep 0.070
        end
        sleep 2.15
        play chord_notes[4], amp: 0.16 * master, pan: 0.24, vel: 0.30
      when :all_years
        play_chord chord_notes, amp: 0.43 * master, vel: 0.64
        sleep 1.50
        play_chord [chord_notes[1], chord_notes[3], chord_notes[4]],
          amp: 0.21 * master, vel: 0.48
        sleep 1.50
        play_chord [chord_notes[2], chord_notes[4]], amp: 0.18 * master, vel: 0.44
      when :credits
        chord_notes.each_with_index do |n, i|
          play n, amp: (0.25 - b * 0.004 + i * 0.012) * master,
            pan: -0.16 + i * 0.08, vel: 0.38
          sleep 0.060
        end
        sleep 2.10
        play chord_notes[3], amp: 0.12 * master, pan: 0.22, vel: 0.28
      else
        if b == 0 || b == 2 || b == 4 || b == 7
          chord_notes.each_with_index do |n, i|
            play n, amp: (0.18 + i * 0.010) * master,
              pan: -0.12 + i * 0.06, vel: 0.28
            sleep 0.085
          end
        end
      end
    end
  end
end

# -----------------------------------------------------------------------------
# LAYER 3: THE MEMORY MOTIF
# -----------------------------------------------------------------------------

live_loop :sftkyn_memory_motif, auto_cue: false do
  sync :sftkyn_bar_cue
  stop if get(:sftkyn_finished)

  scene = get(:sftkyn_scene)
  b = get(:sftkyn_scene_bar)
  events = sftkyn_lead_events(scene, b)
  master = get(:sftkyn_master_amp)

  synth_name = case scene
               when :boot, :bedroom then :pretty_bell
               when :bicycle then :chiplead
               when :glitch then :beep
               when :rain then :pretty_bell
               when :all_years then (b < 16 ? :pretty_bell : :chiplead)
               when :credits then :pretty_bell
               else :pretty_bell
               end

  lead_amp = case scene
             when :boot then 0.38
             when :bedroom then 0.52
             when :bicycle then 0.46
             when :glitch then 0.34
             when :rain then 0.38
             when :all_years then 0.58
             when :credits then 0.42 - b * 0.006
             else 0.34
             end

  shift = (scene == :all_years && b >= 16 && b < 32) ? 12 : 0
  tail = (scene == :rain || scene == :credits || scene == :afterglow) ? 1.60 : 0.70

  in_thread do
    with_fx :reverb, room: 0.88, mix: 0.38 do
      with_fx :echo, phase: 0.75, decay: 3.2, mix: 0.15 do
        if scene == :glitch
          with_fx :bitcrusher, bits: 7, sample_rate: 7000, cutoff: 102, mix: 0.48 do
            sftkyn_perform_line(events, synth_name, lead_amp * master, shift, -0.10, tail)
          end
        else
          sftkyn_perform_line(events, synth_name, lead_amp * master, shift, -0.10, tail)
        end
      end
    end
  end
end

# -----------------------------------------------------------------------------
# LAYER 4: THE ANSWER / DISTANT FRIEND
# -----------------------------------------------------------------------------

live_loop :sftkyn_distant_friend, auto_cue: false do
  sync :sftkyn_bar_cue
  stop if get(:sftkyn_finished)

  scene = get(:sftkyn_scene)
  b = get(:sftkyn_scene_bar)
  master = get(:sftkyn_master_amp)
  active = false
  events = [[nil, 4.00, 0.00]]
  shift = 0
  amp = 0.0
  voice = :sine

  if scene == :bedroom && b >= 12 && b % 8 >= 4
    active = true
    events = sftkyn_answer_bar(b)
    amp = 0.22
    voice = :sine
  elsif scene == :bicycle && b >= 8
    active = true
    events = sftkyn_answer_bar(b)
    amp = 0.23
    voice = :pulse
    shift = (b >= 24 ? 12 : 0)
  elsif scene == :rain && b >= 16
    active = true
    events = sftkyn_answer_bar(b)
    amp = 0.14
    voice = :hollow
  elsif scene == :all_years && b >= 8
    active = true
    events = sftkyn_answer_bar(b)
    amp = (b >= 32 ? 0.30 : 0.23)
    voice = (b >= 16 ? :pulse : :sine)
    shift = (b >= 32 ? 12 : 0)
  elsif scene == :credits && b < 8
    active = true
    events = sftkyn_answer_bar(b)
    amp = 0.16
    voice = :sine
  end

  if active
    in_thread do
      with_fx :reverb, room: 0.96, mix: 0.54 do
        with_fx :echo, phase: 1.50, decay: 5.0, mix: 0.25 do
          sftkyn_perform_line(events, voice, amp * master, shift, 0.28, 1.35)
        end
      end
    end
  end
end

# -----------------------------------------------------------------------------
# LAYER 5: STREETLIGHT ARPEGGIATOR
# Each bar ends .01 beat early so it is already waiting for the next cue.
# -----------------------------------------------------------------------------

live_loop :sftkyn_streetlights, auto_cue: false do
  sync :sftkyn_bar_cue
  stop if get(:sftkyn_finished)

  scene = get(:sftkyn_scene)
  b = get(:sftkyn_scene_bar)
  absolute_bar = get(:sftkyn_bar)
  notes = sftkyn_voicing(sftkyn_chord_at(scene, b))
  master = get(:sftkyn_master_amp)

  steps = case scene
          when :boot then (b < 4 ? 0 : 4)
          when :bedroom then 8
          when :bicycle then 16
          when :glitch then 8
          when :rain then 4
          when :all_years then (b < 8 ? 8 : 16)
          when :credits then 8
          else 4
          end

  if steps == 0
    sleep 3.99
  else
    interval = 4.0 / steps
    order = (scene == :glitch ? [0, 3, 1, 4, 2, 1, 3] : [0, 2, 1, 3, 2, 4, 1, 3])
    amp = case scene
          when :boot then 0.12
          when :bedroom then 0.15
          when :bicycle then 0.17
          when :glitch then 0.13
          when :rain then 0.11
          when :all_years then 0.19
          when :credits then 0.12 - b * 0.002
          else 0.07
          end

    with_fx :echo, phase: 0.375, decay: 2.5, mix: 0.16 do
      with_fx :reverb, room: 0.72, mix: 0.23 do
        steps.times do |i|
          phase_offset = scene == :glitch ? absolute_bar * 8 : 0
          degree = order[(i + phase_offset) % order.length]
          octave = (scene == :bicycle && i % 8 == 7) ? 12 : 0
          stereo = (i.even? ? -0.48 : 0.48)
          synth :pluck,
            note: note(notes[degree % notes.length]) + octave,
            amp: amp * master * (i % 4 == 0 ? 1.15 : 0.82),
            pan: stereo,
            attack: 0.002,
            release: interval * 0.78
          sleep(i == steps - 1 ? interval - 0.01 : interval)
        end
      end
    end
  end
end

# -----------------------------------------------------------------------------
# LAYER 6: BASS / HEARTBEAT
# -----------------------------------------------------------------------------

live_loop :sftkyn_heartbeat, auto_cue: false do
  sync :sftkyn_bar_cue
  stop if get(:sftkyn_finished)

  scene = get(:sftkyn_scene)
  b = get(:sftkyn_scene_bar)
  chord_name = sftkyn_chord_at(scene, b)
  root_note = note(sftkyn_root(chord_name))
  master = get(:sftkyn_master_amp)

  hits = case scene
         when :boot then [false, false, false, false, false, false, false, false]
         when :bedroom then [true, false, false, false, true, false, false, b >= 16]
         when :bicycle then [true, false, true, false, true, false, true, true]
         when :glitch then [true, false, false, true, false, false, true, false]
         when :rain then [true, false, false, false, true, false, false, false]
         when :all_years then [true, false, true, false, true, true, false, true]
         when :credits then [true, false, false, false, true, false, false, false]
         else [false, false, false, false, false, false, false, false]
         end

  bass_voice = (scene == :bicycle || scene == :all_years) ? :chipbass : :subpulse
  bass_amp = case scene
             when :bedroom then 0.28
             when :bicycle then 0.36
             when :glitch then 0.24
             when :rain then 0.25
             when :all_years then 0.42
             when :credits then 0.27 - b * 0.004
             else 0.0
             end

  with_fx :lpf, cutoff: (scene == :glitch ? 72 : 92) do
    8.times do |i|
      if hits[i]
        pickup = (i == 7 ? 12 : 0)
        synth bass_voice,
          note: root_note + pickup,
          amp: bass_amp * master * (i == 0 ? 1.12 : 0.80),
          attack: 0.01,
          sustain: 0.18,
          release: (scene == :rain ? 0.75 : 0.32)
      end
      sleep(i == 7 ? 0.49 : 0.50)
    end
  end
end

# -----------------------------------------------------------------------------
# LAYER 7: DRUMS — BEDROOM HEARTBEAT TO SUMMER BREAKBEAT
# -----------------------------------------------------------------------------

live_loop :sftkyn_cardboard_drumkit, auto_cue: false do
  sync :sftkyn_bar_cue
  stop if get(:sftkyn_finished)

  scene = get(:sftkyn_scene)
  b = get(:sftkyn_scene_bar)
  master = get(:sftkyn_master_amp)

  kick = case scene
         when :bedroom then [0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0]
         when :bicycle then [1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 0, 0, 1, 0, 0]
         when :glitch then [1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0]
         when :rain then [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]
         when :all_years then [1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 0]
         when :credits then [1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0]
         else [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]
         end

  snare = case scene
          when :bedroom then [0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0]
          when :bicycle then [0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1]
          when :glitch then [0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0]
          when :rain then [0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0]
          when :all_years then [0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1]
          when :credits then [0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0]
          else [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]
          end

  drum_amp = case scene
             when :bedroom then 0.42
             when :bicycle then 0.62
             when :glitch then 0.34
             when :rain then 0.24
             when :all_years then 0.76
             when :credits then 0.38 - b * 0.008
             else 0.0
             end

  with_fx :compressor, threshold: 0.35, slope_above: 0.5, relax_time: 0.08 do
    16.times do |step|
      # One beat of impossible silence before the final credits resolution.
      climax_silence = scene == :all_years && b == 47 && step >= 12

      unless climax_silence
        if kick[step] == 1
          sample (scene == :all_years ? :bd_haus : :drum_bass_soft),
            amp: drum_amp * master * (step == 0 ? 1.08 : 0.82)
        end

        if snare[step] == 1
          sn = (scene == :bicycle || scene == :all_years) ? :sn_dolf : :drum_snare_soft
          sample sn,
            amp: drum_amp * master * (step == 4 || step == 12 ? 0.92 : 0.38),
            pan: 0.06
        end

        hats_on = case scene
                  when :bedroom then step.even? && b >= 8
                  when :bicycle then true
                  when :glitch then [0, 3, 6, 9, 12, 15].include?(step)
                  when :rain then step % 4 == 2
                  when :all_years then true
                  when :credits then step.even? && b < 16
                  else false
                  end

        if hats_on
          hat_amp = drum_amp * master * (step % 4 == 0 ? 0.30 : 0.16)
          sample :drum_cymbal_closed,
            amp: hat_amp,
            rate: (step.odd? ? 1.18 : 1.0),
            pan: (step.even? ? -0.20 : 0.20)
        end

        if (scene == :bicycle || scene == :all_years) && step == 14 && b % 4 == 3
          sample :drum_cymbal_open, amp: 0.14 * master, rate: 1.08
        end

        if scene == :rain && step == 8 && b >= 16
          sample :drum_tom_lo_soft, amp: 0.16 * master, rate: 0.82
        end
      end

      sleep(step == 15 ? 0.24 : 0.25)
    end
  end
end

# -----------------------------------------------------------------------------
# LAYER 8: BREAKBEAT GHOSTS
# Kept quiet: heard as an old memory underneath the hand-built drums.
# -----------------------------------------------------------------------------

live_loop :sftkyn_breakbeat_ghost, auto_cue: false do
  sync :sftkyn_bar_cue
  stop if get(:sftkyn_finished)

  scene = get(:sftkyn_scene)
  b = get(:sftkyn_scene_bar)
  master = get(:sftkyn_master_amp)

  if scene == :bicycle && b >= 16 && b % 2 == 0
    with_fx :hpf, cutoff: 72 do
      sample :loop_breakbeat, beat_stretch: 4,
        amp: 0.14 * master, pan: (b % 4 == 0 ? -0.18 : 0.18)
    end
  elsif scene == :all_years && b >= 16 && b < 40 && b % 2 == 0
    with_fx :hpf, cutoff: 68 do
      sample :loop_amen, beat_stretch: 4,
        amp: 0.11 * master, pan: (b % 4 == 0 ? 0.16 : -0.16)
    end
  end
end

# -----------------------------------------------------------------------------
# LAYER 9: OLD COMPUTER / FRAGMENT PARTICLES
# -----------------------------------------------------------------------------

live_loop :sftkyn_crt_particles, auto_cue: false do
  sync :sftkyn_bar_cue
  stop if get(:sftkyn_finished)

  scene = get(:sftkyn_scene)
  b = get(:sftkyn_scene_bar)
  absolute_bar = get(:sftkyn_bar)
  master = get(:sftkyn_master_amp)

  if scene == :glitch
    pattern = [1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0]
    with_fx :bitcrusher, bits: 6, sample_rate: 5200, cutoff: 108, mix: 0.70 do
      16.times do |i|
        if pattern[(i + absolute_bar) % 16] == 1
          blip = (i % 3 == 0 ? :elec_blip2 : (i.even? ? :elec_twip : :glitch_perc2))
          sample blip,
            amp: 0.16 * master * (i % 4 == 0 ? 1.30 : 0.72),
            rate: 0.75 + (i % 5) * 0.12,
            pan: -0.70 + (i % 7) * 0.22
        end
        sleep(i == 15 ? 0.24 : 0.25)
      end
    end
  elsif scene == :bicycle || (scene == :all_years && b >= 16)
    with_fx :echo, phase: 0.25, decay: 1.5, mix: 0.20 do
      8.times do |i|
        if i == 1 || i == 5 || (scene == :all_years && i == 7)
          synth :beep,
            note: (ring :d6, :a5, :fs6, :e6)[(i + b) % 4],
            amp: (scene == :all_years ? 0.11 : 0.08) * master,
            pan: (i < 4 ? -0.62 : 0.62),
            release: 0.10
        end
        sleep(i == 7 ? 0.49 : 0.50)
      end
    end
  else
    sleep 3.99
  end
end

# -----------------------------------------------------------------------------
# LAYER 10: TAPE, ROOM TONE, AND SECTION TRANSITIONS
# -----------------------------------------------------------------------------

live_loop :sftkyn_room_tone, auto_cue: false do
  sync :sftkyn_bar_cue
  stop if get(:sftkyn_finished)

  scene = get(:sftkyn_scene)
  b = get(:sftkyn_scene_bar)
  master = get(:sftkyn_master_amp)

  hiss_amp = case scene
             when :boot then 0.095
             when :glitch then 0.070
             when :rain then 0.080
             when :afterglow then 0.105
             else 0.045
             end

  with_fx :lpf, cutoff: (scene == :boot || scene == :afterglow ? 82 : 105) do
    sample :vinyl_hiss, beat_stretch: 4, amp: hiss_amp * master
  end

  if scene == :boot && b % 4 == 0
    sample :ambi_soft_buzz, amp: 0.10 * master, rate: 0.45, pan: -0.22
  elsif scene == :rain && b % 8 == 0
    sample :ambi_glass_hum, amp: 0.14 * master, rate: 0.58, pan: 0.18
  elsif scene == :all_years && b % 8 == 0
    sample :ambi_choir, amp: 0.10 * master, rate: 0.70, pan: -0.12
  elsif scene == :afterglow && b == 0
    sample :ambi_lunar_land, amp: 0.075 * master, rate: 0.50
  end

  # Tiny three-note "save complete" chime at each new chapter.
  if b == 0
    in_thread do
      sleep(scene == :boot ? 1.50 : 0.00)
      with_fx :reverb, room: 1.0, mix: 0.68 do
        with_fx :echo, phase: 0.375, decay: 3.0, mix: 0.18 do
          shift = scene == :all_years ? 2 : 0
          [:b5, :d6, :fs6].each_with_index do |n, i|
            synth :pretty_bell,
              note: note(n) + shift,
              amp: (0.22 + i * 0.05) * master,
              pan: -0.25 + i * 0.25,
              release: 1.50
            sleep 0.20
          end
        end
      end
    end
  end

  # A reversed-feeling breath before every section boundary.
  if b == sftkyn_scene_length(scene) - 1 && scene != :afterglow
    sample :ambi_swoosh, amp: 0.12 * master, rate: 0.62, pan: 0.12
  end

  if scene == :glitch && b == 0
    sample :vinyl_scratch, amp: 0.12 * master, rate: 0.65
  elsif scene == :rain && b == 0
    sample :perc_door, amp: 0.075 * master, rate: 0.72, pan: -0.45
  end
end

# The last hiss survives after every musical live_loop has stopped.
in_thread(name: :sftkyn_tape_tail) do
  sync :sftkyn_end_cue
  master = get(:sftkyn_master_amp)
  with_fx :lpf, cutoff: 68 do
    sample :vinyl_hiss, beat_stretch: 8, amp: 0.09 * master
  end
  sleep 8
end

# -----------------------------------------------------------------------------
# CONDUCTOR
# Defined last so every performer is already waiting before the first cue.
# -----------------------------------------------------------------------------

live_loop :sftkyn_conductor, auto_cue: false do
  bar = get(:sftkyn_cursor)

  if bar >= 184
    set :sftkyn_finished, true
    cue :sftkyn_bar_cue
    cue :sftkyn_end_cue
    stop
  end

  scene = sftkyn_scene_at(bar)
  local_bar = bar - sftkyn_scene_start(scene)

  set :sftkyn_bar, bar
  set :sftkyn_scene, scene
  set :sftkyn_scene_bar, local_bar
  set :sftkyn_cursor, bar + 1

  cue :sftkyn_bar_cue
  sleep 4
end

