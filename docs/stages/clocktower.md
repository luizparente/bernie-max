# `clocktower`: how it was built and what the user said

Read before touching this; add new decisions here, not to CLAUDE.md.

- Stage 14, chained after Arctic Falls (glimpse `draw_clocktower_peek` past the falls' pole); `make stage STAGE=clocktower`. Art approved as first delivered ("clocktower looks good", 2026-12-21).
- The user's decision: climbs stay within one screen; there is no vertical scrolling.
- Code: `world/level_clocktower.c` (the level, laid whole), `world/game_clocktower.c` and `game_{cog_beetles,cuckoos,gargoyles,clock_works,watch}.c` (rules), `world/clock_machines.c`, `music_clocktower.c`, `tools/clocktower_*.py` (voices and art). Tests `test_clock_{works,creatures,game}.c`.
- After playing it (2026-12-21): the watch **stops** time inside its ring (it used to slow it); every cuckoo clock stands on a wooden post; the enemies were asked for better definition (a redraw awaiting approval).
- Judgement calls to confirm: spike drums still hurt while stopped; a new cast moves the ring, a fall ends it; a staggering gargoyle is not stopped; carried to another stage the watch stops only snowballs there.
- Not built: lives and the results tally (no lives in the game; the level ends at the pole beside the bell), gears speeding up.

## Changes

- 2026-12-21: a slain cuckoo's clock stays on its post; the watch stops creatures, shots, traps and platforms of every stage (`world/game_time_stop.h`).
- 2026-12-22: the key lift's shelf has a ladder too (it was out of reach without the key and a double jump).

- **Removed 2026-12-23**: the sleigh runner that fell from the sky after the pole (it was in the stage brief; the user: "that's a glitch, shouldn't happen"). Nothing arrives after the pole.
