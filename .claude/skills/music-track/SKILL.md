---
name: music-track
description: Compose, change or verify background music for Bernie Max (the four seamless loops - Winter Magic, the map, the house, the cave - the shared music kit, mixing, fades, crossfades, looping in the mixer). Use for any request about the soundtrack, music volume/fade, or adding another track.
---

# Music tracks

Music is **composed and mixed in code**, rendered once at start-up on an SDL thread (about a second a track) so the game doesn't
wait; `src/platform/audio.c` plays it. **Claude cannot hear it**: verification is by analysis; expect balance/tune/brightness/reverb
tweaks.

## The four tracks (2026-12-09) and the kit

`MusicTrack` (`music_tracks.h`): WINTER ("Winter Magic": menus, the forest, the endless run), MAP ("Over the Snowfields", D major,
24 bars 4/4 at 100 BPM, bouncy overworld), HOUSE ("Sunday Morning", G major, 16 bars at 80 BPM, calm and warm), CAVE ("Beneath the
Embers", D minor with the flat second/fifth, 12 bars at 50 BPM, mysterious and a tad scary). **The house must stay in a major key,
nothing sad or melancholic (the user, 2026-12-09)**; the test asserts that B flat/E flat/A flat/C sharp/F never sound in it. The
shared parts live in `music_kit.[ch]` (`Mix` bus, `mix_place`, `kit_additive_tone`, `kit_noise_tone`, `kit_drum_tone`, `mix_pad_note`,
`mix_reverb` with a `ReverbSpec`, `mix_master` with a `MasterSpec`); a track is `music_<place>.[ch]` with its chord/melody tables, its
instruments (lazy per-pitch tones in a `Library` with a `failed` flag: `lib->failed |= !kit_...(...)`, one line, no extra branch to cover),
`arrange()` and a `music_<place>_render(Music *)`, plus a row in `music_tracks.c`. Seamless extras: a drone as sines of a whole number
of cycles in the loop (`music_cave.c`). Which plays where: `main.c` (`audio_set_music`: the menu WINTER, the map MAP) and each tick
`music_track_for_game` (indoors HOUSE, cave CAVE, else WINTER). Moving `music.c` onto the kit was proven **byte-identical** (a FNV hash of
the rendered samples before and after): do the same for any refactor of the kit.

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
- **Fade-in from silence**: the user tried 1.5 s (disliked) → none → 0.25 s → **0.1 s** (`MUSIC_FADE_IN_SECONDS`). Switching track:
  the new one comes in at the same 0.1 s while the old fades out under it over **0.3 s** (`MUSIC_FADE_OUT_SECONDS`; 1.5 s was tried and the
  user found the cave music slow to start, 2026-12-09); the render thread starts at the first `audio_set_music` and makes the wanted track first
  (a track not rendered yet is waited for in silence); every loop must open at full presence (`test_every_loop_starts_at_once`: no bare drone bar). Don't add other fades or toggles. There are no music keys.
- Music keeps playing in the pause menu.

## Verification (tests/test_music.c + analysis)

Length exactly 60 s; waveform and loudness step across the join compared with other bar lines; wind alone seam; a note ringing over
the end; harmony facts (D# in bar 7, G natural in bar 1); peak < full scale; RMS target; no NaN. `make sounds` writes
`soundtrack.wav` and `soundtrack_two_loops.wav` (join at 60 s) for the user to listen.

## A new track

1. Mood/brief, key/tempo, structure (sections with energy curve), length as whole bars × integer samples.
2. Layers as functions into stereo buffers + reverb send; circular placement; two-pass processing.
3. Register in `music_tracks.[ch]` (enum + row + `music_track_for_game` if a level picks it); tests in `test_music_tracks.c` (length, level,
   seam, determinism, key) and an allocation sweep in `test_alloc.c`; `main.c` chooses it; no user-facing music key.
4. README Sound section; memory file `project-bernie-max-audio.md`.

## Where it goes

| Part | Files |
| --- | --- |
| composition/mix | `include/sound/music.h`, `src/sound/music.c` (Winter Magic); `music_map/house/cave.[ch]`; `music_kit.[ch]`; `music_tracks.[ch]` |
| filters, reverb helpers | `include/sound/dsp.h` |
| thread, loop wrap, volume, fade | `src/platform/audio.c`, `include/platform/audio.h` |
| WAV export | `tools/render_sounds.c` |
| tests | `tests/test_music.c`, `tests/test_music_kit.c`, `tests/test_music_tracks.c`, `tests/test_alloc.c` |

## Coverage (project rule: 100%, new code included)

New code is covered 100% in the same change, and `make coverage` must pass (see `code-quality`, "Code coverage"): every new music branch is run by `test_music.c` (and `music_render_layers` under an allocation sweep).

## Standing rule: every new stage has its own track (2026-12-09)

A new stage always gets **net new background music** (a new `music_<place>` on the shared kit, never a copy of another place's track), registered in `music_tracks.c` and tested (`test_music_tracks.c`). Glimmer Lake's is `Glimmer` (D major, 112 BPM). Heard by nobody: say so in the report.
