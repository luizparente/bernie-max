/*
 * draw_goal.[ch] - The goal pole and the glow over it.
 */
#include "render/draw_goal.h"

#include "core/config.h"
#include "render/draw_biplane.h"
#include "render/draw_util.h"
#include "world/game_takeoff.h"

void draw_goal(SDL_Renderer *renderer, const SpriteSheet *sheet,
               const Game *game, int origin_x, float time)
{
    if (game->params.theme == LEVEL_THEME_LAKE) {
        if (!game_takeoff_aboard(game)) {              /* (once he is in it, the plane is drawn with him: draw_flight) */
            draw_biplane(renderer, sheet, game, origin_x, time);       /* the lake ends at a red biplane, not a pole */
        }
        return;
    }
    const int x = origin_x + game->goal_col * TILE_SIZE;
    const int top_row = game->goal_row - LEVEL_GOAL_POLE_ROWS;

    draw_sprite(renderer, sheet, SPRITE_GOAL_TOP, x, top_row * TILE_SIZE,
                false);
    for (int row = top_row + 1; row < game->goal_row; row++) {
        draw_sprite(renderer, sheet, SPRITE_GOAL_POLE, x, row * TILE_SIZE,
                    false);
    }

    /* The flag ripples through its frames, out and back. */
    static const int k_ripple[4] = { 0, 1, 2, 1 };
    const int frame = k_ripple[(int)(time * 6.0f) & 3];
    draw_sprite(renderer, sheet, SPRITE_GOAL_FLAG_0 + frame, x + 10,
                top_row * TILE_SIZE + 8, false);
}

void draw_goal_glow(SDL_Renderer *renderer, const SpriteSheet *sheet,
                    const Game *game, int origin_x, float time)
{
    if (game->params.theme == LEVEL_THEME_LAKE) {
        return;                                                    /* no star over the plane */
    }
    const int x = origin_x + game->goal_col * TILE_SIZE + TILE_SIZE / 2;
    const int y = (game->goal_row - LEVEL_GOAL_POLE_ROWS) * TILE_SIZE + 5;
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, x, y,
                  (int)(150.0f + 40.0f * sinf(time * 3.2f)));
}
