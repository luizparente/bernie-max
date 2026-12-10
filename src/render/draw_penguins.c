/*
 * draw_penguins.[ch] - The evil penguins: their frame, the stars of a dazed
 *   one, riding a present.
 */
#include "core/config.h"
#include "render/draw_frozen.h"
#include "npc/freeze.h"
#include "render/draw_penguins.h"

#include "render/draw_shadow.h"
#include "render/draw_util.h"

/* Which frame a penguin shows: a waddle while it walks, wide eyes when hit. */
static PenguinFrame penguin_frame(const Penguin *penguin)
{
    if (penguin->state != PENGUIN_WALKING) {
        return PENGUIN_HURT;
    }
    if (fabsf(penguin->body.vel.x) < 6.0f) {
        return PENGUIN_STAND;
    }
    const int phase = (int)(penguin->walk_distance / 4.0f) & 3;
    return phase == 0 ? PENGUIN_STEP_A : (phase == 2 ? PENGUIN_STEP_B
                                                      : PENGUIN_STAND);
}

/* Three little stars circling a dazed penguin's head. */
void draw_penguin_daze_stars(SDL_Renderer *renderer, const Penguin *penguin, int origin_x)
{
    const float spun = (PENGUIN_DAZE_TIME - penguin->timer) * 9.0f;
    const int cx = origin_x + to_pixel(penguin->body.pos.x + penguin->body.size.x / 2.0f);
    const int top = to_pixel(penguin->body.pos.y) - 4;
    for (int i = 0; i < 3; i++) {
        const float angle = spun + (float)i * 2.0944f;
        const int x = cx + (int)floorf(cosf(angle) * (penguin->body.size.x * 0.5f + 3.0f));
        const int y = top + (int)floorf(sinf(angle) * 3.0f);
        const bool front = sinf(angle) > 0.0f;
        if (front) {                                /* a plus-shaped star */
            fill_square(renderer, 0xffe27a, x - 1, y, 3);
            fill_square(renderer, 0xffe27a, x, y - 1, 1);
            fill_square(renderer, 0xffe27a, x, y + 3, 1);
            fill_square(renderer, 0xfff6c8, x, y + 1, 1);
        } else {
            fill_square(renderer, 0xc9a63c, x, y, 2);
        }
    }
}

void draw_penguins(SDL_Renderer *renderer, const SpriteSheet *sheet,
                   const Game *game, const Fx *fx, int origin_x,
                   int view_w)
{
    for (int i = 0; i < MAX_PENGUINS; i++) {
        const Penguin *penguin = &game->penguins.items[i];
        const Body *body = &penguin->body;
        if (!penguin->active || penguin->species != SPECIES_PENGUIN || origin_x + to_pixel(body->pos.x) > view_w + 40 ||
            origin_x + to_pixel(body->pos.x + body->size.x) < -40) {
            continue;
        }
        draw_shadow_under(renderer, sheet, &game->map,
                          body->pos.x + body->size.x / 2.0f,
                          body->pos.y + body->size.y, origin_x);

        const SDL_Rect *src = &sheet->rects[sprite_penguin(penguin->size,
                                                           penguin_frame(penguin))];
        const bool flip = penguin->facing == FACING_LEFT;
        if (penguin->state == PENGUIN_FLYING) {
            /* Tumbling end over end, a quarter turn at a time. */
            const int quarter = (int)(penguin->timer * (penguin->banished ? 20.0f : 13.0f)) % 4;
            const SDL_Rect dst = {
                origin_x + to_pixel(body->pos.x + body->size.x / 2.0f) - src->w / 2,
                to_pixel(body->pos.y + body->size.y / 2.0f) - src->h / 2,
                src->w, src->h };
            SDL_RenderCopyEx(renderer, sheet->atlas, src, &dst,
                             (double)((float)penguin->thrown_dir * 90.0f * (float)quarter),
                             NULL, flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
            continue;
        }
        const int ride = to_pixel(fx_support_lift(fx, &game->map,
                                                  body_rect(body)));
        lift_begin(renderer, ride, view_w);
        const bool ice = penguin->frozen > 0.0f && (freeze_amount(penguin->frozen) > 0.2f || (penguin->frozen * 12.0f - floorf(penguin->frozen * 12.0f)) < 0.5f);
        draw_sprite(renderer, sheet,
                    ice ? sprite_penguin_frozen(penguin->size, penguin_frame(penguin))
                        : sprite_penguin(penguin->size, penguin_frame(penguin)),
                    origin_x + to_pixel(body->pos.x) - PENGUIN_PAD_X,
                    to_pixel(body->pos.y) - PENGUIN_PAD_Y, flip);
        if (penguin->state == PENGUIN_DAZED) {
            draw_penguin_daze_stars(renderer, penguin, origin_x);
        }
        if (penguin->frozen > 0.0f) {
            const SDL_Rect box = { origin_x + to_pixel(body->pos.x) - 2, to_pixel(body->pos.y) - 2,
                                   to_pixel(body->size.x) + 4, to_pixel(body->size.y) + 3 };
            draw_frozen(renderer, box, freeze_amount(penguin->frozen), (uint32_t)i, (float)game->level_ticks * TICK_DT);
        }
        lift_end(renderer, ride);
    }
}
