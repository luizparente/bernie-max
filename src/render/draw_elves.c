/*
 * draw_elves.[ch] - The Elf Workshop's locked-up elves (see draw_elves.h).
 */
#include "render/draw_elves.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/elf_art.h"
#include "render/shape_canvas.h"

#define OUTLINE 0x2a1408
#define RIM     40
#define MID_UP  15              /* the box's middle is this far above the feet */
#define RADIUS  17              /* cage, cap and raised hands, standing or hopping */

enum { GROUP_CRATE, GROUP_ELF };      /* a line parts the elf from the crate round it and behind it, none from the bars in its fists */

static void stamp(const ShapeArt *art, const WreckKey *keys, int x, int up_top, int depth, int group)
{
    shape_art_stamp(art, keys, MID_UP, 1, ELF_ART_X0 + x, up_top, 0.0f, depth, group);
}

/* The crate from back to front with the elf in it; `crack` 0 .. 1 breaks it: the padlock flies, the rail snaps, the roof splinters, the bars go. */
static void stamp_caged(const WreckKey *keys, int shake, float crack)
{
    stamp(&art_elf_crate, keys, shake, ELF_ART_CRATE_UP, 2, GROUP_CRATE);
    stamp(&art_elf_caged, keys, shake, ELF_ART_ELF_UP + 1, 1, GROUP_ELF);             /* standing in the crate, its boots behind the sill */
    stamp(crack > 0.5f ? &art_elf_roof_broken : &art_elf_roof, keys, shake, ELF_ART_CAGE_UP, 0, GROUP_CRATE);
    if (crack <= 0.65f) {
        stamp(&art_elf_bars, keys, shake, ELF_ART_CRATE_UP, 1, GROUP_ELF);
    }
    if (crack <= 0.3f) {
        stamp(&art_elf_rail, keys, shake, ELF_ART_CRATE_UP, 1, GROUP_ELF);
    }
    if (crack < 0.35f) {
        stamp(&art_elf_lock, keys, shake, ELF_ART_CRATE_UP, 1, GROUP_ELF);
    }
    stamp(&art_elf_hands, keys, shake, ELF_ART_ELF_UP + 1, 1, GROUP_ELF);             /* wrapped round the bars */
}

void draw_elf_at(SDL_Renderer *renderer, const Villager *elf, int sx, int sy, float time)
{
    const VillagerPose pose = villager_pose(elf);
    const WreckKey *keys = k_elf_keys[pose.variant % VILLAGER_VARIANTS];
    shape_begin(RADIUS);
    if (pose.state == VILLAGER_FREE) {
        stamp(&art_elf_free, keys, 0, ELF_ART_ELF_UP + (int)floorf(pose.hop + 0.5f), 0, GROUP_ELF);
    } else {
        stamp_caged(keys, pose.state == VILLAGER_CRACKING ? ((int)floorf(time * 50.0f) % 3) - 1 : 0, pose.crack);
    }
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, RIM);
}

void draw_elves(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *elf = &game->villagers.items[i];
        const int sx = origin_x + to_pixel(elf->feet.x);
        if (elf->active && sx > -ELF_REACH_X - 2 && sx < view_w + ELF_REACH_X + 2) {
            draw_elf_at(renderer, elf, sx, to_pixel(elf->feet.y), time);
        }
    }
}
