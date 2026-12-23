/*
 * draw_fireball.[ch] - The Fire Lantern's fireball and its trail.
 */
#include "render/draw_fireball.h"

#include <math.h>

#include "core/mathutil.h"
#include "items/sunbeam.h"
#include "presentation/fx_fireball.h"
#include "render/draw_reins.h"
#include "render/draw_sunlight_mirror.h"
#include "render/draw_bow.h"
#include "render/draw_harpoon.h"
#include "render/draw_cannon.h"
#include "render/draw_miner_torch.h"
#include "render/draw_util.h"

/* The tail cools as it ages: yellow, orange, red-orange, deep red. */
static uint32_t cooled(int age)
{
    static const uint32_t k_ramp[4] = { 0xffd860, 0xff9a2e, 0xe0501c, 0x8a2410 };
    return k_ramp[age < 3 ? 0 : age < 6 ? 1 : age < 10 ? 2 : 3];
}

void draw_fireball(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx, int origin_x,
                   float time)
{
    const Fireball *ball = &game->fireball;
    if (!fireball_present(ball)) {
        return;
    }
    if (sunbeam_is(ball->kind)) {
        draw_sunbeam_cast(renderer, sheet, ball, origin_x, time);        /* the Sunlight Hand Mirror's own */
        return;
    }
    if (ball->kind == FIREBALL_LASSO) {
        draw_lasso(renderer, sheet, game, origin_x, time);                             /* the Golden Reins' own */
        return;
    }
    if (ball->kind == FIREBALL_HARPOON || ball->kind == FIREBALL_HARPOON_LONG) {
        draw_harpoon_flight(renderer, sheet, game, origin_x, time);              /* the Narwhal Harpoon's own */
        return;
    }
    if (ball->kind == FIREBALL_ARROW) {
        draw_bow_arrow(renderer, sheet, game, fx, origin_x, time);                     /* the Ghost Bow's own */
        return;
    }
    if (draw_torch_fire(renderer, sheet, ball, origin_x, time)) {
        return;                                                            /* the Miner's Torch's own */
    }
    if (ball->kind != FIREBALL_FLAME) {
        draw_cannon_shot(renderer, sheet, game, fx, origin_x, time);       /* the Pop Cannon's own */
        return;
    }
    const int cx = origin_x + to_pixel(ball->pos.x + FIREBALL_SIZE / 2.0f);
    const int cy = to_pixel(ball->pos.y + FIREBALL_SIZE / 2.0f);

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
    if (ball->state == FIREBALL_FLARE) {
        /* A ring of flame growing as it thins. */
        const float t = ball->age / FIREBALL_BURST_TIME;
        const int radius = 3 + (int)(t * 7.0f);
        for (int i = 0; i < 12; i++) {
            const float angle = (float)i * 0.5236f;
            fill_square(renderer, t < 0.5f ? 0xffd860 : 0xe0501c, cx + (int)(cosf(angle) * (float)radius),
                        cy + (int)(sinf(angle) * (float)radius), t < 0.5f ? 2 : 1);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        lighting_glow(renderer, &sheet->lighting, GLOW_FIRE, cx, cy, (int)(220.0f * (1.0f - t)));
        return;
    }

    /* The tail: oldest first, so the young are on top. */
    for (int age = FX_FIRE_TRAIL - 1; age >= 1; age--) {
        Vec2 at;
        if (!fx_fireball_trail(fx, age, &at)) {
            continue;
        }
        /* Each place is one tick (4 px) apart, so blobs at least 4 across run together into one tongue of fire that
         * tapers; the flame wavers up and down along it. */
        const int size = age < 2 ? 7 : age < 5 ? 6 : age < 8 ? 5 : age < 11 ? 4 : 3;
        const int waver = (int)(2.0f * sinf(time * 30.0f + (float)age * 0.9f));
        fill_square(renderer, cooled(age), origin_x + to_pixel(at.x) - size / 2,
                    to_pixel(at.y) - size / 2 + waver, size);
        if (age < 9) {                                      /* a hotter core down the middle of the young tail */
            fill_square(renderer, cooled(age / 2), origin_x + to_pixel(at.x) - size / 4,
                        to_pixel(at.y) - size / 4 + waver, size / 2);
        }
    }
    /* The ball: a sheath of fire flickering between a round and a pointed shape, with a white-hot core. */
    const bool pointed = ((int)(time * 24.0f) & 1) != 0;
    fill_square(renderer, 0xff7a1e, cx - 4, cy - 3, 8);
    fill_square(renderer, 0xff7a1e, cx - 3, cy - 4, 6);
    if (pointed) {
        fill_square(renderer, 0xff9a2e, cx - (ball->dir > 0 ? 6 : -4), cy - 1, 2);   /* a lick of flame behind */
    }
    fill_square(renderer, 0xffc040, cx - 3, cy - 2, 6);
    fill_square(renderer, 0xffe890, cx - 2, cy - 1, 4);
    fill_square(renderer, 0xffffff, cx - 1, cy, 2);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    lighting_glow(renderer, &sheet->lighting, GLOW_FIRE, cx, cy, 230);
}
