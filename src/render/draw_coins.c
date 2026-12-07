/*
 * draw_coins.[ch] - Coins popping out of presents and falling, with their
 *   shadows.
 */
#include "render/draw_coins.h"

#include "core/config.h"
#include "render/draw_util.h"

/*
 * ---- Gold coins and the money counter ---------------------------------------
 * A coin is a little solid thing: a warm glow round it, a shadow on whatever it
 * will land on (smaller and fainter the higher it is, which is what makes the
 * bounce read as depth), its spin drawn as the cylinder turning (see
 * sprites.c), and a twinkle on its face each time it comes round. Blinking, it
 * goes on and off ever quicker.
 */
static void draw_coin_shadow(SDL_Renderer *renderer, const TileMap *map, float x,
                             float feet_y, int origin_x)
{
    const int col = (int)floorf(x / (float)TILE_SIZE);
    int row = (int)floorf(feet_y / (float)TILE_SIZE);
    while (row < map->rows && !tilemap_is_solid(map, col, row)) {
        row++;
    }
    const float height = (float)(row * TILE_SIZE) - feet_y;
    if (row >= map->rows || height < -1.0f || height > 70.0f) {
        return;
    }
    const int alpha = 120 - (int)(height * 1.4f);
    const int half = 5 - (int)(height / 22.0f);
    if (alpha <= 8 || half < 2) {
        return;
    }
    const int cx = origin_x + to_pixel(x);
    const int ground = row * TILE_SIZE;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 10, 12, 40, (Uint8)alpha);
    const SDL_Rect wide = { cx - half, ground - 1, 2 * half, 1 };
    const SDL_Rect narrow = { cx - half + 1, ground - 2, 2 * half - 2, 1 };
    SDL_RenderFillRect(renderer, &wide);
    SDL_RenderFillRect(renderer, &narrow);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void draw_coins(SDL_Renderer *renderer, const SpriteSheet *sheet,
                const Game *game, const Fx *fx, int origin_x, int view_w)
{
    for (int i = 0; i < MAX_COINS; i++) {
        const Coin *coin = &game->coins.items[i];
        if (!coin->active || coin->taken) {
            continue;
        }
        const int cx = origin_x + to_pixel(coin->body.pos.x + coin->body.size.x / 2.0f);
        if (cx < -16 || cx > view_w + 16) {
            continue;
        }
        draw_coin_shadow(renderer, &game->map,
                         coin->body.pos.x + coin->body.size.x / 2.0f,
                         coin->body.pos.y + coin->body.size.y, origin_x);
        if (!coin_is_shown(coin)) {
            continue;
        }
        const int cy = to_pixel(coin->body.pos.y + coin->body.size.y / 2.0f);
        const float shine = 0.5f + 0.5f * sinf(fx->time * 5.0f + (float)i * 1.7f);
        lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, cx, cy,
                      (int)(52.0f + 22.0f * shine));
        const float turn = coin_turn(coin);
        draw_sprite(renderer, sheet, sprite_coin(turn),
                    cx - COIN_SPRITE_SIZE / 2, cy - COIN_SPRITE_SIZE / 2, false);

        /* A four-point twinkle on it as its face comes round to the light. */
        const int step = (int)floorf(turn * (float)COIN_SPIN_FRAMES);
        if (step == COIN_SPIN_FRAMES - 1 || step == 0 ||
            step == COIN_SPIN_FRAMES / 2 - 1 || step == COIN_SPIN_FRAMES / 2) {
            const int sx = cx - 3;
            const int sy = cy - 4;
            const int arm = (step == 0 || step == COIN_SPIN_FRAMES / 2) ? 2 : 1;
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
            SDL_SetRenderDrawColor(renderer, 255, 250, 210, 230);
            put_dot(renderer, sx, sy, 1);
            for (int a = 1; a <= arm; a++) {
                put_dot(renderer, sx - a, sy, 1);
                put_dot(renderer, sx + a, sy, 1);
                put_dot(renderer, sx, sy - a, 1);
                put_dot(renderer, sx, sy + a, 1);
            }
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        }
    }
}
