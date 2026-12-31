# Barney, his jack russell

(Read before touching this; add new decisions here, not to CLAUDE.md.)

- **Asked for on 2026-12-31 (the user)**: Bernie finds him in the Snow Fort, one of the captive dogs, who looks different from the pups. Freed, Bernie says "Barney! I can't believe I've found you! Come here, boy!" and Barney "Woof, woof!" (`world/game_barney_talk`, the same black box as Claire's meeting: these words exactly). The CPU plays him like Claire, but he is far more eager for coins: "he goes after them wherever they are, and goes as far as he needs to catch them". The game remembers him as it does Claire (`Carry.barney`, `"barney": true` in the save file, written once the talk is over).
- **Art approved the same day**, after one correction (sitting, his head came forward over his paws). `render/sprite_barney.c`; the frames are `npc/barney_frame.h`, picked by `presentation/barney_anim.c`.
- **Always one layer in front of Bernie and Claire (the user, 2026-12-31)**, and of what Bernie holds: drawn after them in `render.c`, in the halls' reflection and in the sleigh. The one exception is a fall (`BARNEY_DROP`), when he goes under the water like anyone. Shot `b11b`, `tests/sdl/test_barney_draw.c`.
- **His cell**: one of the fort's five (`Fort.barney_cell`, the one nearest the maze's middle with no lamp post before it), so there are still five to free. Once he is found that cell holds an ordinary pup.
- **What he does** (`npc/barney.c`): looks for a way over the tiles with `npc/dog_path.c` (walk, ladder, leaps up to `BARNEY_LEAP_COLS` 12 across and `BARNEY_LEAP_ROWS` 8 up) to the coin he can be at soonest, off the screen too, among those he can reach before they go; then runs back. With no coin he keeps beside Bernie, never right behind him (`BARNEY_CLEAR_PX`). No way to Bernie for `BARNEY_LOST_TIME`: he runs in from the edge of the screen, or hops in beside him.
- **Shared with Claire**: `npc/companion.c` (off the screen, where to run in from), taken out of `claire.c`.
- **Sounds**: `barney_bark` (freed, and his line), `barney_yip` (off after a coin, at most every `BARNEY_YIP_GAP`), `barney_hop`.

Judgement calls to confirm: he cannot be hurt, does not fight, and creatures ignore him; he is not seen in the biplane or on the Glacier Slide's sledge; he rides at the back of Santa's sleigh; coins in sealed rooms, down pits, or gone before he could get there are lost; leaving in the middle of the talk leaves him in his cell for next time. Knobs `BARNEY_*` in `tuning.h`. Shots: `build/render-shots DIR barney`.
