---
name: sound-fx
description: Design, add and verify sound effects for Bernie Max (procedural chip-style synth, the sfx observer, mixer). Use whenever any gameplay event, item, creature or UI action is added or changed, and for any request about sounds ("add a sound for X", "I didn't like the sound").
---

# Sound effects

No audio files. `src/sound/synth.c` renders each effect at start-up from the `specs[]` table; each sound is its own `voice_<name>.c`
built from the `chip.c` blocks (pulse/triangle/noise/bells in the style of 80's chips). `src/sound/sfx.c` sequences the observers, one
`sfx_<thing>.c` each, which watch the game and report which sound to play (SDL-free, read-only, deterministic, unit-tested),
`src/platform/audio.c` mixes (16 voices, pan, pitch, loops that follow something, 0.7 master).
**Claude cannot hear.** Verify numerically and say so; expect the user to ask for tweaks.

## Lessons (the user's reactions)

- **Forgot sounds twice** ("FORGOT TO ADD A SOUND"): every new gameplay verb gets its sound *in the same change*. Audit list for
  anything new: start, hit, miss, break, pick up, throw, scoop, land/impact, catch, wake, hurt, banish, countdown, loop while airborne.
- A **generic pickup chime serves all items** (`sfx_observe_pickups` in `sfx_pickups.c`); each new item adds only its "was there, now taken" line there.
- First snowball sounds (soft "fwoomp", heavy grunt) were **disliked**: frequent sounds are **mild**; throws are **arcade-y** and
  *different from every other sound*; **Bernie and the snowmen share one throw sound**.
- References the user used: jump like **Super Mario Bros**, punch like **Alex Kidd**, coin like **Sonic's rings**, "be creative" for snowman awake.
- First jump seemed silent: output hardware fades in after pure digital silence → `audio.c` mixes -86 dBFS (RMS) TPDF dither
  (`KEEP_ALIVE_LSB`). **Keep it.**
- Music/mute keys were removed: **no sound keys**, sound is always on.
- Mild impact sound for snowballs hitting anything was the last "missing" one the user named.

## Existing sounds (`SoundId` in `include/sound/synth.h`)

JUMP, PUNCH, SNOWMAN_AWAKE, PRESENT_BREAK, CANE_BREAK, PICKUP, HURT, CANE_THROW, PENGUIN_HIT, SNOW_SCOOP, SNOWBALL_THROW, SNOWBALL_HIT,
PENGUIN_BANISH, BOOMERANG_THROW / CATCH / WHIRR (loop), COUNTDOWN, COIN. Table with descriptions in README "Sound".

## Procedure: a new effect

1. Describe it in one sentence (feel, reference, duration 0.1–1.0 s, loudness class: mild / normal / big).
2. Add `SOUND_<NAME>` before `SOUND_COUNT` in `include/sound/synth.h` with a one-line comment; implement
   `float voice_<name>(Chip *chip, float t)` in its **own** `src/sound/voice_<name>.c` + `include/sound/voice_<name>.h`
   (a part two sounds share, like `voice_bell` or `voice_squawk`, is its own file too), include the header in `synth.c`
   and add a row to the `specs[]` table there:
   `{ seconds, peak (0..1, the level it is normalised to), noise seed (unique), voice, loops }`. Build from pulse waves with
   stepped pitch slides (`stepped(t)`), noise bursts, additive bells.
3. Rules inside synth: head/tail fades are applied per sample and the result is then levelled to `spec->peak` (so a
   silent/NaN wave stays silent: a `powf` of a tiny negative once silenced a sound — there is no NaN guard in the code, only
   `test_synth.c`'s "peak > 8000" check to catch it, so write voices that cannot produce NaN); end at 0 (no click); peak
   between 8000 and 32767 in the tests, never clipped; keep frequent sounds quieter (scoop 0.35, snowball hit 0.38, countdown 0.40).
4. **Loops** (`synth_is_loop`): not faded, whole cycles long, render twice and keep the second pass so the seam is steady;
   played with `audio_set_loop` (gain/pan/pitch set every tick from `Sfx.loop`, e.g. Doppler).
5. **Trigger in its own `src/sound/sfx_<thing>.c`** (`sfx_observe_<thing>`, called from `sfx_update` in `sfx.c`; queue with `sfx_emit`): detect an **edge** in Game state (flag rising, state transition, slot freed, event bit), not a
   level. Use a per-slot memory when pools reuse slots. Pan/gain from where it happens (`sfx_place`: camera-relative, fades off
   screen); small random pitch spread for repeated sounds (break, punch). Resync memory on `deaths`/`levels_completed` so a new level
   isn't a flood of events. Avoid double triggers (a snowman digs every 4 ticks → one scoop per 8-tick gap).
6. Tests: `tests/test_synth.c` (peak, ends at 0, duration, determinism, loop seam), `tests/test_sfx.c` (fires once on the edge, not on
   resync, correct pan/gain, silent when it should be).
7. `make sounds` writes WAVs to `build/sounds/` for the user to audition. README sound table row.
8. Overlap check: does it mask or double another sound at the same moment (hurt + fall, hit + break)? Layering is fine; harshness isn't.
9. Report honestly: "checked peak/envelope/pitch numerically; not heard".

## Design cheat-sheet

| Feel | Recipe |
| --- | --- |
| arcade jump/throw | pulse wave, stepped pitch slide up (octave+), PWM sweep, short echo |
| punch/impact | noise crack + falling blip + low thump |
| break | crunch/snap noise, pop, sparkle arpeggio of 5–8 glassy notes |
| pickup/coin/catch | 2–3 rising bright notes (G6→D7), detuned twin, high tinkle |
| hurt | crunch + wobbling square sagging down |
| penguin hit | hollow bonk + squawk; banish = whack, higher yell, sailing whistle, twinkle |
| snow scoop | band-passed grainy noise, swell/fade 0.2 s, mild |
| evil/magic | zaps, cracked bell (two clashing rings), growl |

## Where it goes

| Part | Files |
| --- | --- |
| id + table row | `include/sound/synth.h`, `src/sound/synth.c` (`specs[]`) |
| WAV name for `make sounds` | the name table in `tools/render_sounds.c` (a missing name prints `(null).wav`) |
| the voice | `src/sound/voice_<name>.c` (+ header); building blocks `src/sound/chip.c` |
| trigger/pan/gain | `src/sound/sfx_<thing>.c` (`sfx_observe_<thing>`), `sfx_emit.c`, sequence + `sfx_place` in `src/sound/sfx.c`, API `include/sound/sfx.h` |
| mixer/device/loops | `include/platform/audio.h`, `src/platform/audio.c` |
| shared DSP | `include/sound/dsp.h` |
| WAV export | `tools/render_sounds.c` |
| tests | `tests/test_synth.c`, `tests/test_sfx.c` |

## Coverage (project rule: 100%, new code included)

New code is covered 100% in the same change, and `make coverage` must pass (see `code-quality`, "Code coverage"): every new voice/observer branch is run by `test_synth.c`/`test_sfx.c`; audio-mixer paths by `tests/sdl`.

## Sounds added with the cave (2026-12-09)

Lantern pickup, fireball throw / hit, lava plunge / bubble, bat wake / screech / flap / hit, worm hit / burst: each a `voice_<sound>.c` + a `specs[]` row, heard
through `sfx_fireball`, `sfx_lava`, `sfx_bats`, `sfx_burrowers`, `sfx_pickups` and `sfx_penguins` (by species). One-tick `events` bits on the thing
(`Fireball.events`, `Bat.events`, `Burrower.events`) are the cues, so the observer needs no memory. Every voice needs a peak above 8000 (`test_synth`).
Add the name to `tools/render_sounds.c` or `make sounds` writes `(null).wav`.

## Standing rule: every new stage, enemy and item gets its own sounds (2026-12-09)

A new stage means **net new sound effects for each enemy** (every verb) and **net new sound effects for its new item or weapon** (pickup, swing/use, what it does to a foe), plus a new music track (`music-track`). The user checks for this; do it in the same change and list the new `SOUND_*` ids in the report. Glimmer Lake: 4 gull voices, 4 sealion voices + the ice groan and breakthrough crash, water splash, ice crack/break, freeze/thaw, and the Icy Sword's pickup and swing.
