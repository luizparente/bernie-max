/*
 * draw_claire.[ch] - Claire (see draw_claire.h).
 */
#include "render/draw_claire.h"

#include "render/draw_util.h"
#include "render/sprite_claire.h"
#include "world/game_flight.h"
#include "world/game_slide.h"

void draw_claire(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const BernieAnim *anim, int origin_x)
{
    if (!game->claire.present || game_flying(game) || game_sliding(game)) {           /* (in the sky there is no ground for her: the plane has one seat) */
        return;
    }
    const Body *body = &game->claire.player.body;
    const int x = origin_x + to_pixel(body->pos.x + body->size.x / 2.0f) - SPRITE_PLAYER_SIZE / 2 + anim->shake_x;
    const int y = to_pixel(body->pos.y + body->size.y) - SPRITE_PLAYER_SIZE;
    draw_sprite(renderer, sheet, claire_sprite_for(anim->frame), x, y, game->claire.player.facing == FACING_LEFT);
}
