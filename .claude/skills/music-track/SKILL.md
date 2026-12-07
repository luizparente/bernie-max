---
name: music-track
description: Compose, change or verify background music for Bernie Max (the "Winter Magic" 60-second seamless loop, a new level track, mixing, fades, looping in the mixer). Use for any request about the soundtrack, music volume/fade, or adding another track.
---

# Music tracks

Music is **composed and mixed in code** (`src/sound/music.c`, helpers `include/sound/dsp.h`), rendered once at start-up on an SDL
thread (about a second) so the game doesn't wait; `src/platform/audio.c` plays it. **Claude cannot hear it**: verification is by
analysis; expect balance/tune/brightness/reverb tweaks.

## The existing track: "Winter Magic"

Request: Christmassy, wintry, "mysterious Christmas magic", **1-minute loop whose edges meet perfectly, seam not perceived**,
then "Emmy award composer and sound engineer... top notch, elite". Built: 24 bars of 3/4 at 72 BPM in E minor = exactly 60.000 s
(`MUSIC_SAMPLES_PER_BEAT` 36750, `_Static_assert`s). Frost (bars 1–8: celesta lullaby, string pad, bass, sleigh bells, wind, falling stars),
Lift (9–16: G major, choir, cello, frost drum, harp sweep), Hush (17–24: thinner, harp falling, ends on dominant B7 → loops into Em).
Original tune; glass-harmonica lead; dotted-eighth echoes; stereo drift; send-bus reverb (~3.4 s), air shelf, linked compressor, soft limiter,
levelled to `TARGET_RMS` 0.105 (about -20 dBFS) before the limiter, no clipping. Knobs: `GAIN_*`, `REVERB_WET` (0.95 in the code),
`ENERGY[]`, `MELODY[]`.

## Seamless-loop technique (reuse for any loop)

1. Length is an exact whole number of bars **and an integer number of samples**.
2. Place every note, echo, reverb tail and wind gust **circularly** (`wrap()`): what rings past the end is what rings at the start.
3. Run reverb/filters/compressor **two passes** around the loop and keep the second so their state at the end equals the start.
4. Wind/noise from a hash of the sample index with integer-cycle LFOs: periodic by construction. No fades, no crossfade.
5. Harmony ends on the dominant and resolves into the first chord; last melody note steps to the first; last-bar energy ≈ first.
6. Mixer wraps by an **exact frame count** (`music_position`), never by time. (User reported music stopped after ~9 min while SFX
   continued — never reproduced. If it recurs suspect `music_ready/position/gain/data` corruption, integer overflow of positions,
   or the render thread, not a key.)

## Mixing rules

- Each layer is its own function with a `GAIN_*`; mono send to a shared reverb; keep the mid-range clear for SFX (jump/coin
  chirps live at 1–3 kHz); music under SFX (`MUSIC_VOLUME` 0.5).
- **Fade-in at game start**: the user tried 1.5 s (disliked) → none → 0.25 s → **0.1 s** (`MUSIC_FADE_IN_SECONDS`, `music_gain`).
  Don't add other fades or toggles. There are no music keys.
- Music keeps playing in the pause menu.

## Verification (tests/test_music.c + analysis)

Length exactly 60 s; waveform and loudness step across the join compared with other bar lines; wind alone seam; a note ringing over
the end; harmony facts (D# in bar 7, G natural in bar 1); peak < full scale; RMS target; no NaN. `make sounds` writes
`soundtrack.wav` and `soundtrack_two_loops.wav` (join at 60 s) for the user to listen.

## A new track

1. Mood/brief, key/tempo, structure (sections with energy curve), length as whole bars × integer samples.
2. Layers as functions into stereo buffers + reverb send; circular placement; two-pass processing.
3. Register in `include/sound/music.h`; tests mirroring `test_music.c`; selection logic (per level/menu) belongs in `src/main.c` /
   `platform/audio.c` — do not add a user-facing music key.
4. README Sound section; memory file `project-bernie-max-audio.md`.

## Where it goes

| Part | Files |
| --- | --- |
| composition/mix | `include/sound/music.h`, `src/sound/music.c` |
| filters, reverb helpers | `include/sound/dsp.h` |
| thread, loop wrap, volume, fade | `src/platform/audio.c`, `include/platform/audio.h` |
| WAV export | `tools/render_sounds.c` |
| tests | `tests/test_music.c` |

## Coverage (project rule: 100%, new code included)

New code is covered 100% in the same change, and `make coverage` must pass (see `code-quality`, "Code coverage"): every new music branch is run by `test_music.c` (and `music_render_layers` under an allocation sweep).
