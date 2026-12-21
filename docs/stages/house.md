# The house

(Moved from CLAUDE.md on 2026-12-21.)

## The house: the living room and five more rooms (2026-12-07, design in progress)

The first stage actually begins in a living room (the user's own, from two photos in `~/Downloads/IMG_4727.jpeg` and `IMG_4728.jpeg`, one the
continuation of the other, joined into one wider room): a **flat, classic platformer view**, never realistic or isometric, a brand new
recreation in the game's own style. It is one room of the house (`make stage STAGE=house`); there is no way to start a room alone any more (the room
keys stay for `render-shots DIR room KEY`).
Iterate on the *design* first: tweak a `room_<thing>.c`, `SDL_VIDEODRIVER=dummy ./build/render-shots build/room room`, convert `35_room_*.bmp`
and look (`verify-visuals`). The plan (what stands where) is `k_pieces` in `src/world/livingroom.c`; the solid blocks (what he can stand on) are its
ASCII; a piece painted where it is not solid, or solid where nothing is painted, is a bug (`tests/test_livingroom.c`). Bernie is a toy in it
(22 px in a room 224 px tall): furniture is platforms, tile-aligned heights (2 tiles = a jump). New decor = a new `RoomPieceKind`, a painter file, a row in
`k_painters[]` and a piece in `k_pieces`, plus the same 100% coverage as everything else (`tests/sdl/test_room_draw.c`, `tools/render_shots.c`).

The first stage will be the whole home: besides the living room there are the **staircase** (entrance hall), **upper-staircase**, **bedroom**, **playroom** and **kitchen**
(photos `IMG_4734`..`IMG_4740` in `~/Downloads`), each recreated flat at the *same scale* as the living room and **tidied** (the user: "some of these rooms are a mess"), each
linked into one house (`make stage STAGE=house`; before 2026-12-08 each was playable alone with `--room KEY`, now gone: the user wanted stage identifiers, `house` and the stages' keys, not room ones). A room is DATA in its own
`world/room_<name>.c` (ASCII solids ('B' furniture, '=' a one-way platform he can jump up through and stand on) + `RoomPiece`s, exported through a small accessor function `room_<name>()`, because gcov cannot measure a file that only holds tables), its kinds
of piece are `ROOM_KIND_<NAME>` + n (`roompiece.h`: shared kinds below 100, then a range of 100 per room), its painters `render/room_<name>_<thing>.c` in the table of `room_<name>_art.c`
(`room_<name>_painters()`), its views for screenshots `tools/room_views_<name>.h` (`render-shots DIR room KEY`). `tests/test_house.c` and `tests/sdl/test_room_draw.c` check every room the same
way (a room may be narrower than the screen, >= 256 px: it is centred, black beside; a piece with `front` set, `ROOM_FRONT`, is drawn in front of Bernie); the rooms are fixed scenes, **no randomness**; `--stage house` (`world/housewalk.c`) links them with a dithered fade (`render/draw_transition.c`); each room has its own `tests/test_room_<name>.c` (solid where painted, a bot that only runs and jumps reaches the exit) and `tests/sdl/test_room_<name>_draw.c`.

`scripts/` (not C, not measured by the gate): `install/install.{sh,ps1}`, `uninstall/uninstall.{sh,ps1}` and `update/update.{sh,ps1}` (2026-12-13: sets the old executable aside, runs the latest install script of the same repo and branch, keeps the save, puts the old one back if the install fails; the README's "Easy Install & update" holds the one-liners), the player's one-click build of ONE executable (see README "One-click build"): it leaves only that file (no links, launchers, PATH edits or kept toolchains), builds in a temporary folder that is always deleted, shows a progress bar, and runs `make build/bernie-max`, never the plain `make` (that is the developers' gate); uninstall keeps the save unless `--purge`. Bernie is its icon (`render/draw_icon`, `tools/make_icon.c`).

