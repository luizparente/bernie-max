/*
 * draw_cog_beetles.[ch] - The Cog Beetles: a brass beetle whose shell is a turning cogwheel, on ticking spring legs (see draw_cog_beetles.h).
 */
#include "render/draw_cog_beetles.h"

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/clock_beetle_art.h"
#include "render/draw_frozen.h"
#include "render/frost.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"

static const WreckKey *const k_beetle[COG_BEETLE_VARIANTS] = { k_beetle_keys_0, k_beetle_keys_1, k_beetle_keys_2 };

#define STRIDE_PX      3.0f    /* px walked per frame of the crawl */
#define REAR_SECONDS   0.2f    /* half up, then right up */
#define TICK_RATE      5.0f    /* idle frames a second */
#define TUMBLE_RATE    8.0f

static const ClockFrame *frame_of(const CogBeetle *beetle)
{
    switch (beetle->state) {
    case BEETLE_RIDING: return &art_beetle_ride[(int)(beetle->walk_distance / STRIDE_PX) % 4];
    case BEETLE_IDLING: return &art_beetle_idle[(int)(beetle->timer * TICK_RATE) % 3];
    case BEETLE_REARING: return &art_beetle_rear[beetle->timer < REAR_SECONDS ? 0 : 1];
    case BEETLE_NIPPING: return &art_beetle_nip;
    case BEETLE_FLUNG: return &art_beetle_hit[(int)(beetle->timer * TUMBLE_RATE) % 2];
    default: return &art_beetle_crawl[(int)(beetle->walk_distance / STRIDE_PX) % 6];
    }
}

void draw_cog_beetle_at(SDL_Renderer *renderer, const CogBeetle *beetle, int sx, int sy)
{
    const int mid_y = sy - BEETLE_MID_UP;
    const SDL_Rect box = { sx - BEETLE_RADIUS, mid_y - BEETLE_RADIUS, 2 * BEETLE_RADIUS + 1, 2 * BEETLE_RADIUS + 1 };
    if (beetle->frozen > 0.0f) {
        frost_begin(box.x, box.y, beetle->frozen, beetle->walk_distance);
    }
    shape_begin(BEETLE_RADIUS);
    clock_art_stamp(frame_of(beetle), k_beetle[beetle->variant % COG_BEETLE_VARIANTS], BEETLE_ART_MID, BEETLE_ART_UP, BEETLE_MID_UP, beetle->facing);
    shape_end(renderer, sx, mid_y, CLOCK_INK, CLOCK_RIM);
    if (beetle->frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, beetle->frozen, (uint32_t)beetle->facing, beetle->walk_distance);
    }
}

void draw_cog_beetles(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_COG_BEETLES; i++) {
        const CogBeetle *beetle = &game->clocktower.beetles.items[i];
        if (!beetle->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(beetle->body.pos.x + beetle->body.size.x / 2.0f);
        if (sx < -BEETLE_RADIUS - 2 || sx > view_w + BEETLE_RADIUS + 2) {
            continue;
        }
        if (beetle->state == BEETLE_FLUNG) {
            tumble_begin(sx, to_pixel(beetle->body.pos.y + beetle->body.size.y / 2.0f), tumble_quarters(beetle->timer, beetle->body.vel.x));
        }
        draw_cog_beetle_at(renderer, beetle, sx, to_pixel(beetle->body.pos.y + beetle->body.size.y));
        tumble_end();
    }
}
