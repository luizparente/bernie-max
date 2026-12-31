/*
 * draw_barney.[ch] - Barney (see draw_barney.h).
 */
#include "render/draw_barney.h"

#include "presentation/barney_anim.h"
#include "render/draw_pups.h"
#include "render/draw_util.h"
#include "world/game_flight.h"
#include "world/game_slide.h"

#define SIT_SHIFT 5         /* sitting, his head reaches well ahead of his paws: he is set back this far in his cell so that no bar crosses his face */
#define CELL_HALF 15        /* his cell is a little wider than a pup's (11): the whole of his face shows between the bars */

void draw_barney_frame(SDL_Renderer *renderer, const SpriteSheet *sheet, BarneyFrame frame, int sx, int sy, bool left)
{
    draw_sprite(renderer, sheet, (SpriteId)(SPRITE_BARNEY_0 + (int)frame), sx - BARNEY_CELL_W / 2, sy - BARNEY_CELL_H, left);
}

void draw_barney_captive_at(SDL_Renderer *renderer, const SpriteSheet *sheet, int sx, int sy, float crack, float time)
{
    draw_pup_cell_back(renderer, CELL_HALF, sx, sy);
    draw_barney_frame(renderer, sheet, BARNEY_SIT_SAD, sx - SIT_SHIFT, sy, false);
    draw_pup_cell_front(renderer, CELL_HALF, sx, sy, crack, time);
}

void draw_barney(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time)
{
    const Barney *barney = &game->barney;
    if (barney->present && !game_flying(game) && !game_sliding(game)) {
        draw_barney_frame(renderer, sheet, barney_frame_of(game, time), origin_x + to_pixel(barney->feet.x), to_pixel(barney->feet.y), barney->facing == FACING_LEFT);
    }
}
