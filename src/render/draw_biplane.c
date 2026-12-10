/*
 * draw_biplane.[ch] - The red biplane at the end of the lake (see draw_biplane.h).
 */
#include "render/draw_biplane.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/sprite_biplane.h"
#include "world/game_stage_clear.h"

#define PROP_HALF      11          /* a blade's reach from the hub, px */
#define PROP_BLADE     0xc4ccda
#define PROP_TIP       0xffd23f    /* the yellow warning tips */
#define PROP_BLUR      0xdfe6f2
#define PROP_IDLE_TURN 1.1f        /* turns per second at idle */
#define PROP_RUN_FLICKER 30.0f     /* dither phases per second once it runs */

static void draw_propeller(SDL_Renderer *renderer, int hub_x, int hub_y, bool running, float time)
{
    if (running) {                                               /* a blur: a dithered disc, the pattern shifting, with the tips as two yellow arcs */
        const int phase = (int)(time * PROP_RUN_FLICKER);
        for (int dy = -PROP_HALF; dy <= PROP_HALF; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                const int reach = abs(dy);
                const int density = reach < 3 ? 16 : (reach > PROP_HALF - 3 ? 9 : 12);
                if (bayer4(dx + phase, dy + 2 * phase) < density - 3 * abs(dx)) {
                    fill_square(renderer, reach > PROP_HALF - 2 ? PROP_TIP : PROP_BLUR, hub_x + dx, hub_y + dy, 1);
                }
            }
        }
        return;
    }
    const float turn = time * PROP_IDLE_TURN * 6.2832f;
    const int span = (int)floorf(fabsf(cosf(turn)) * (float)PROP_HALF + 0.5f);
    const int sign = cosf(turn) >= 0.0f ? 1 : -1;
    for (int k = -span; k <= span; k++) {                        /* the blade seen edge-on as it turns: it grows and shrinks along the hub */
        fill_square(renderer, k * sign >= span - 1 || k * sign <= -span + 1 ? PROP_TIP : PROP_BLADE, hub_x, hub_y + k, 1);
        fill_square(renderer, PROP_BLADE, hub_x + 1, hub_y + k, 1);
    }
}

void draw_biplane(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time)
{
    const int left = origin_x + game->goal_col * TILE_SIZE + TILE_SIZE / 2 - BIPLANE_TAIL_BEHIND_PX;
    const int top = game->goal_row * TILE_SIZE - BIPLANE_WHEEL_BOTTOM;
    draw_sprite(renderer, sheet, SPRITE_BIPLANE, left, top, false);
    draw_propeller(renderer, left + BIPLANE_PROP_X + 3, top + BIPLANE_PROP_Y, game_stage_cleared(game), time);
}
