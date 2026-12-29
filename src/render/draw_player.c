/*
 * draw_player.[ch] - Bernie: his frame, scarf, and hat or tuft.
 */
#include "render/draw_player.h"

#include "render/draw_hat.h"
#include "render/draw_scarf.h"
#include "render/draw_util.h"

void draw_player(SDL_Renderer *renderer, const SpriteSheet *sheet,
                 const Player *player, const BernieAnim *anim,
                 int origin_x)
{
    const Body *body = &player->body;
    const int x = origin_x + to_pixel(body->pos.x + body->size.x / 2.0f) -
                  SPRITE_PLAYER_SIZE / 2 + anim->shake_x;
    const int y = to_pixel(body->pos.y + body->size.y) - SPRITE_PLAYER_SIZE;

    /* From behind on a ladder he is never mirrored, and the scarf's tail hangs
     * down his back, in front of the drawing and a little shorter. */
    const bool climbing = anim->frame >= PF_CLIMB_0 && anim->frame <= PF_CLIMB_3;
    if (!climbing) {
        draw_scarf(renderer, anim, &sheet->outfit, origin_x, SCARF_NODES);
    }
    const bool flip = !climbing && player->facing == FACING_LEFT;
    draw_sprite(renderer, sheet, (SpriteId)anim->frame, x, y, flip);
    draw_headwear(renderer, sheet, outfit_hat(&sheet->outfit), anim, flip, x, y);
    if (climbing) {
        draw_scarf(renderer, anim, &sheet->outfit, origin_x, CLIMB_SCARF_NODES);
    }
}
