# `snow-queens-halls`: how it was built and what the user said

Read before touching this; add new decisions here, not to CLAUDE.md.

- Stage 16, chained after the Hot Springs (glimpse `draw_halls_peek`), the last built stage; `make stage STAGE=snow-queens-halls`. Art approved (2026-12-21).
- Code: `world/level_halls.c` (the plan) and `level_halls_furnish.c`, `world/game_halls*.c`, `game_{courtiers,prism_sprites,glass_sentinels}.c`, `items/sunbeam.c`, `render/draw_halls_*`, `music_halls.c` (two tracks). Tests `test_halls.c`. Knobs: the halls block of `core/tuning.h`.
- Its blocks are crystal caskets, not the forest's presents. Every shelf, balcony and ledge stands on a column or hangs on a chain (`world/halls_supports.c`); the floating crystal platforms of the brief still float.
- Judgement calls to confirm: the extra life is a coin shower and a hidden coin room; no results tally; no glimpse past the throne-room doors.
- Weak point: the level bot finishes only with creatures and hazards cleared and footbridges over the chandelier and crystal gaps (those are ridden in `test_halls.c`).

## Changes

- 2026-12-22: a ladder into the glasshouse and one to a balcony in the mirror alcove: neither needs the bridge of light now (it is a shortcut).

- **Removed 2026-12-23**: the sleigh runner that fell from the sky after the pole (it was in the stage brief; the user: "that's a glitch, shouldn't happen"). Nothing arrives after the pole.

- 2026-12-23, the user: "some vases that were supposed to be on top of something... floating up in the air". Two causes: the crystal coins were drawn with a foot, so a row of them in the air looked like vases with no shelf (the foot is gone, and they hover and bob: `coin_lift`, `draw_halls_props.c`; places, size and money unchanged); and the ledges before the mirrors of the Hall of Mirrors had pillars, but the glass was painted over them (pillars are now drawn before the mirrors, chains behind). Checked: over 60 seeds every other standing prop has a floor under it. The two crystal platforms over a drop still float, as in the brief.
