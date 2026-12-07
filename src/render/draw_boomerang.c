/*
 * draw_boomerang.[ch] - The golden boomerang: lying on its spot, held in his
 *   hand and in flight.
 */
#include "render/draw_boomerang.h"

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"

void draw_boomerang_item(SDL_Renderer *renderer, const SpriteSheet *sheet,
                         const BoomerangPickup *item, int origin_x,
                         int view_w, float time)
{
    if (!item->active) {
        return;
    }
    const int x = origin_x + to_pixel(item->base.x) - BOOMERANG_STAND_BASE_X;
    if (x > view_w || x + BOOMERANG_STAND_W < 0) {
        return;
    }
    const int y = to_pixel(item->base.y) - BOOMERANG_STAND_BASE_Y;
    const int cx = x + BOOMERANG_STAND_BASE_X + (item->flipped ? -5 : 5);
    const int cy = y + 10;
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, cx, cy,
                  (int)(110.0f + 30.0f * sinf(time * 3.0f)));
    draw_sprite(renderer, sheet, sprite_boomerang_stand(item->tilt, item->flipped),
                x, y, item->flipped);

    /* A twinkle every couple of seconds, on the bend of it. */
    const float phase = fmodf(time * 0.6f + item->base.x * 0.013f, 1.0f);
    if (phase < 0.16f) {
        const int arm = phase < 0.05f ? 1 : (phase < 0.11f ? 3 : 2);
        const int tx = x + BOOMERANG_STAND_BASE_X + (item->flipped ? 1 : -1);
        const int ty = y + 8;
        fill_square(renderer, 0xffffff, tx, ty, 1);
        for (int i = 1; i <= arm; i++) {
            fill_square(renderer, i == 1 ? 0xffffff : 0xfff0a0, tx + i, ty, 1);
            fill_square(renderer, i == 1 ? 0xffffff : 0xfff0a0, tx - i, ty, 1);
            fill_square(renderer, i == 1 ? 0xffffff : 0xfff0a0, tx, ty + i, 1);
            fill_square(renderer, i == 1 ? 0xffffff : 0xfff0a0, tx, ty - i, 1);
        }
    }
}

static void draw_boomerang_at(SDL_Renderer *renderer, const SpriteSheet *sheet,
                              float degrees, int cx, int cy, bool flip)
{
    const SpriteId id = sprite_boomerang_spin(degrees);
    const SDL_Rect *src = &sheet->rects[id];
    draw_sprite(renderer, sheet, id, cx - src->w / 2, cy - src->h / 2, flip);
}

void draw_boomerang_flight(SDL_Renderer *renderer, const SpriteSheet *sheet,
                           const Game *game, const Fx *fx, int origin_x)
{
    const Boomerang *boom = &game->player.boomerang;
    if (!boom->flying) {
        return;
    }
    /* The streak: older copies, fainter and turned back a step per tick. */
    static const int k_age[4] = { 2, 4, 6, 8 };
    static const Uint8 k_alpha[4] = { 150, 105, 66, 34 };
    for (int i = 3; i >= 0; i--) {
        Vec2 at;
        if (!fx_boomerang_trail(fx, k_age[i], &at)) {
            continue;
        }
        SDL_SetTextureAlphaMod(sheet->atlas, k_alpha[i]);
        draw_boomerang_at(renderer, sheet,
                          boom->spin - (float)(boom->dir * k_age[i]) *
                              BOOMERANG_SPIN_DEGREES * TICK_DT,
                          origin_x + to_pixel(at.x), to_pixel(at.y), false);
    }
    SDL_SetTextureAlphaMod(sheet->atlas, 255);

    const int cx = origin_x + to_pixel(boom->pos.x);
    const int cy = to_pixel(boom->pos.y);
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, cx, cy, 170);
    draw_boomerang_at(renderer, sheet, boom->spin, cx, cy, false);
}

void draw_held_boomerang(SDL_Renderer *renderer, const SpriteSheet *sheet,
                         const Player *player, const BernieAnim *anim,
                         int origin_x, float time)
{
    Vec2 grip;
    const HeldBoomerang held = bernie_held_boomerang(anim->frame, &grip);
    if (held == HELD_BOOM_NONE || !player_boomerang_in_hand(player)) {
        return;
    }
    const Body *body = &player->body;
    const bool left = player->facing == FACING_LEFT;
    const int cx = origin_x + to_pixel(body->pos.x + body->size.x / 2.0f) +
                   (left ? -1 : 1) * (int)floorf(grip.x + 0.5f);
    const int cy = to_pixel(body->pos.y + body->size.y) - (int)floorf(grip.y + 0.5f);

    float degrees = 30.0f;                  /* resting: one arm forward, one hanging */
    if (held == HELD_BOOM_CHARGE) {
        /* Spinning up in the fist, faster and brighter as he gets to the snap. */
        const float charge = clampf(player->boom_time / PLAYER_BOOM_RELEASE, 0.0f,
                                    1.0f);
        degrees = time * BOOMERANG_SPIN_DEGREES * (0.35f + 0.65f * charge);
        lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, cx, cy,
                      (int)(90.0f + 150.0f * charge));
    } else if (held == HELD_BOOM_COIL) {
        degrees = -50.0f;
    }
    draw_boomerang_at(renderer, sheet, left ? -degrees : degrees, cx, cy, left);
}
