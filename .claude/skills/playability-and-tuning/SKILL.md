---
name: playability-and-tuning
description: Game feel, controls, difficulty, fairness and tuning knobs for Bernie Max (jump, speeds, rates, level length, respawn, key bindings). Use when judging or changing how the game plays, adding controls, or retuning numbers.
---

# Playability and tuning

The reference is **Super Mario Bros / Alex Kidd feel**: responsive, forgiving, readable. The user plays every change live, so
feel problems surface immediately ("jump a bit too high", "firing speed", "too much").

## Established feel (all in `include/core/tuning.h`)

- Speeds: max 100 px/s, duck 50, ground accel 650, friction 750, turn brake 1100, air accel 480, no air drag.
- Jump: 50.4 px high (30% lower than the first build, ~3 tiles), apex 0.35 s, cut speed 140 on release, fall cap 380, coyote 0.08 s, buffer 0.10 s.
- Punch 0.30 s (fist 0.08–0.22); snowball rate: one per ~1.16 s held; boomerang/cane throw cycles `PLAYER_BOOM_*`.
- Fullscreen always; integer scale; logical width fills the display (480x224 at 1080p).
- **Controls (do not add keys unprompted)**: Left/Right/A/D move; Down/S duck + take/swap item; Z/Space/Up/W jump (second
  press in air = double jump + somersault (+50% of a jump: 1.5x overall); Up/W climb on ladders); X/J/Ctrl/Alt punch; Shift scoop/throw; F1 debug overlay; Esc pause;
  in menus Up/Down (W/S) move and Enter, the jump keys Z/Space (not Up/W) or the punch keys X/J/Ctrl/Alt choose
  (`menu_input_chooses`); keys are data in `src/platform/keymap.c`. There are **no sound/mute/music keys** (the user removed N and M) and no C/K throws.
- Fairness: shove has a grace period and no damage; pit fall = countdown 5 s and drop back in flashing 2.5 s; no lives/game over;
  money persists across levels.

## Level pacing

850 tiles long always (half of the 1700 it was, 2026-12-10, the user: every stage but the house and Aurora Ridge 50% shorter, new stages too; `LEVEL_LENGTH_COLS`); target 2–3.5 min of play (a bot that never stops takes ~2.3 min); difficulty 0..1 changes hazard weights
and sizes via `level_params_for_difficulty`; **every size is clamped to what the jump can physically clear** (`level_limit_*`);
the bot test proves solvability at all difficulties. Rare items must be discoverable (boomerang guaranteed beside a snowman).

## Procedure when tuning or adding a mechanic

1. **Quantify the feel** in numbers (tiles of jump, seconds of wind-up, px of reach, ticks of grace). Compare with Mario/Alex Kidd.
2. Change the constant, not the logic. Keep derived values derived (gravity from height/time; snow rest from the rate).
3. Re-check dependent limits: level generator limits, bot test, animation timing keys (sword blade vs fist hit).
4. Consider **interactions**: Shift does three things (snow / cane / boomerang), Up does two (jump / climb), Down does three
   (duck / take / swap). A new use must not steal an existing press; if unavoidable, define priority and test it.
5. Add input-transition tests (hold two keys across ladder top, landing, pickup).
6. Think of the **frustration cases**: death with no recovery, unwinnable gaps, penguins you can't escape, items you can't find,
   sounds that grate when repeated, effects that hide Bernie.
7. Expose knobs: any probability, range, duration or size the user might want to change is a named constant or `LevelParams`
   field with a comment giving units and feel.
8. Report the numbers and the knob names so the user can ask "cut that by 30%".

## Judgement calls to flag (unconfirmed by the user)

Sword reach 16 px; only swings that smash something use a hit; penguin stun window 1.8 s; no extra bounce after a somersault landing
smash; tree in front hides Bernie fully; coin pickup delay 0.35 s. Mention new ones in the report and memory.

## Where it goes

| Change | Files |
| --- | --- |
| feel constants | `include/core/tuning.h` |
| level difficulty/pacing | `include/world/levelgen.h`, `src/world/level_params.c`, `src/world/level_limits.c` |
| key bindings | `src/platform/keymap.c`, `include/core/input.h` |
| respawn/fairness | `src/world/game.c`, `src/world/game_fall.c` |
| bot/solvability tests | `tests/test_levelgen.c`, `tests/test_game.c` |

## Coverage (project rule: 100%, new code included)

New code is covered 100% in the same change, and `make coverage` must pass (see `code-quality`, "Code coverage"): retuning must not leave a branch unrun: a knob that makes a path unreachable means that path is dead code and is removed.

## Fairness rules the user set for the cave (2026-12-09)

- A clocked hazard keeps a **window**: fire never spits twice within 1 s anywhere on screen (`LAVA_SPIT_MIN_GAP`).
- A hazard that takes his item gives it back **close to where he can reach it**: the Lantern lands on the nearest bank beside the lava pit he fell in.
- A jump he must make is never longer than `level_limit_pit_cols()`, a stone he must land on is a double and a gap he must clear is two or more columns (`LAVA_STONE_COLS`, `LAVA_GAP_FLOOR_COLS`).
- Difficulty rises **within a stage** as well as between stages: the crowd thickens linearly to +50% at the end of every level and starts over in the next (`ENEMY_END_GAIN`).
- Numbers are reported with their knob names and measured counts, never "about".
