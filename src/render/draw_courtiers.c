/*
 * draw_courtiers.[ch] - The Frost Courtiers (see draw_courtiers.h).
 */
#include "render/draw_courtiers.h"

#include "core/config.h"
#include "render/courtier_art.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"

#define OUTLINE   0x1c1640
#define MID_UP    33            /* the box's middle is this far above the feet */

void draw_courtier_at(SDL_Renderer *renderer, const Courtier *courtier, int sx, int sy)
{
    const SDL_Rect box = { sx - COURTIER_RADIUS, sy - MID_UP - COURTIER_RADIUS, 2 * COURTIER_RADIUS + 1, 2 * COURTIER_RADIUS + 1 };
    const int variant = courtier->variant >= 0 && courtier->variant < COURTIER_ART_VARIANTS ? courtier->variant : 0;
    if (courtier->frozen > 0.0f) {
        frost_begin(box.x, box.y, courtier->frozen, courtier->walk_distance);
    }
    shape_begin(COURTIER_RADIUS);
    shape_art_stamp(&art_courtier[courtier_frame(courtier)], k_courtier_keys[variant], MID_UP, courtier->facing, -COURTIER_ART_MID, COURTIER_ART_H, 0.0f, 0, 0);
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 24);
    if (courtier->frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, courtier->frozen, 11u, courtier->walk_distance);
    }
}

void draw_courtiers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_COURTIERS; i++) {
        const Courtier *c = &game->halls.courtiers.items[i];
        if (!c->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(c->body.pos.x + c->body.size.x / 2.0f);
        if (sx < -COURTIER_RADIUS - 2 || sx > view_w + COURTIER_RADIUS + 2) {
            continue;
        }
        if (c->state == COURTIER_FLUNG) {
            tumble_begin(sx, to_pixel(c->body.pos.y + c->body.size.y / 2.0f), tumble_quarters(c->timer, c->body.vel.x));
        }
        draw_courtier_at(renderer, c, sx, to_pixel(c->body.pos.y + c->body.size.y));
        tumble_end();
    }
}
