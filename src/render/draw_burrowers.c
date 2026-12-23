/*
 * draw_burrowers.[ch] - The worms that burst out of the cave floor.
 */
#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_frozen.h"
#include "npc/freeze.h"
#include "render/draw_burrowers.h"

#include <math.h>

#include "render/draw_util.h"
#include "render/draw_worms.h"

#define BURROW_SEGMENTS 5
#define BURROW_RADIUS 4
#define SOIL_DARK 0x2a1a12
#define SOIL_MID  0x4a3426

void draw_burrowers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_BURROWERS; i++) {
        const Burrower *burrower = &game->burrowers.items[i];
        const int x = origin_x + to_pixel(burrower->spot.x);
        if (!burrower->active || burrower->phase == BURROWER_HIDDEN || x < -24 || x > view_w + 24) {
            continue;
        }
        const BurrowerPose pose = burrower_pose(burrower);
        const int floor_y = to_pixel(burrower->spot.y);
        /* The soil: a mound of loose earth that shivers, with a dark crack across it. */
        const int shiver = pose.shake > 0.0f ? (int)floorf(2.0f * sinf(burrower->time * 70.0f)) : 0;
        /* As the worm goes back under, the mound settles with it: it sinks to nothing instead of blinking out. */
        const float whole = burrower->phase == BURROWER_RETREAT ? clampf(2.0f * pose.out / BURROWER_RISE_PX, 0.0f, 1.0f) : 1.0f;
        fill_row(renderer, x - to_pixel(7.0f * whole) + shiver, floor_y - 1, to_pixel(14.0f * whole), SOIL_MID);
        fill_row(renderer, x - to_pixel(4.0f * whole) + shiver, floor_y - 2, to_pixel(8.0f * whole), SOIL_MID);
        fill_row(renderer, x - to_pixel(2.0f * whole), floor_y - 1, to_pixel(4.0f * whole), SOIL_DARK);
        for (int speck = 0; speck < 4 && pose.shake > 0.0f; speck++) {
            const int hop = (int)floorf(3.0f * fabsf(sinf(burrower->time * 24.0f + (float)speck * 1.7f)) * pose.shake);
            fill_square(renderer, SOIL_MID, x - 6 + speck * 4, floor_y - 3 - hop, 1);
        }
        if (pose.out <= 0.0f) {
            continue;
        }
        /* The worm, clipped at the floor so it comes out of the ground. */
        const SDL_Rect clip = { 0, 0, view_w, floor_y };
        SDL_RenderSetClipRect(renderer, &clip);
        const SDL_Rect box = { x - BURROW_RADIUS - 3, floor_y - (int)pose.out - 2, 2 * BURROW_RADIUS + 6, (int)pose.out + 2 };
        if (burrower->frozen > 0.0f) {
            frost_begin(box.x, box.y, freeze_amount(burrower->frozen), (float)game->level_ticks * TICK_DT);
        }
        const int step = BURROW_RADIUS * 3 / 2;
        const int head_y = floor_y - (int)pose.out;
        for (int s = BURROW_SEGMENTS - 1; s >= 0; s--) {
            const float along = (float)s / (float)(BURROW_SEGMENTS - 1);
            const int sx = x + burrower->facing * (int)floorf(pose.lean * (1.0f - along) + 0.5f);
            draw_worm_segment(renderer, sx, head_y + BURROW_RADIUS + s * step, BURROW_RADIUS, s & 1, burrower->colour);
        }
        draw_worm_face(renderer, x + burrower->facing * (int)floorf(pose.lean + 0.5f), head_y + BURROW_RADIUS,
                       BURROW_RADIUS, burrower->facing, pose.jaws_open ? 3 : 0, false, burrower->colour);
        frost_end();
        if (burrower->frozen > 0.0f) {
            draw_frozen(renderer, box, freeze_amount(burrower->frozen), (uint32_t)i, (float)game->level_ticks * TICK_DT);
        }
        SDL_RenderSetClipRect(renderer, NULL);
    }
}
