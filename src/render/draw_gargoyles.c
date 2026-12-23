/*
 * draw_gargoyles.[ch] - The Chime Gargoyles: weathered stone with chipped wings, a dented brass bell on its back and a clapper-hammer (see draw_gargoyles.h).
 */
#include "render/draw_gargoyles.h"

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/clock_gargoyle_art.h"
#include "render/draw_frozen.h"
#include "render/frost.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"

#define BREATH_RATE    2.0f    /* perched: frames a second */
#define REAR_FRAME     0.175f  /* the 0.7 s warning in four drawings */
#define SLAM_FRAME     0.09f
#define TUMBLE_RATE    6.0f

static const ClockFrame *frame_of(const Gargoyle *gargoyle)
{
    switch (gargoyle->state) {
    case GARGOYLE_REARING: return &art_gargoyle_rear[clampi((int)(gargoyle->timer / REAR_FRAME), 0, 3)];
    case GARGOYLE_SLAMMING: return &art_gargoyle_slam[clampi((int)(gargoyle->timer / SLAM_FRAME), 0, 4)];
    case GARGOYLE_RECOVERING: return &art_gargoyle_recover[(int)(gargoyle->timer * BREATH_RATE) % 2];
    case GARGOYLE_STAGGERED:
    case GARGOYLE_FLUNG: return &art_gargoyle_hit[(int)(gargoyle->timer * TUMBLE_RATE) % 2];
    default: return &art_gargoyle_idle[(int)(gargoyle->timer * BREATH_RATE) % 3];
    }
}

void draw_gargoyle_at(SDL_Renderer *renderer, const Gargoyle *gargoyle, int sx, int sy)
{
    const int mid_y = sy - GARGOYLE_MID_UP;
    const SDL_Rect box = { sx - GARGOYLE_RADIUS, mid_y - GARGOYLE_RADIUS, 2 * GARGOYLE_RADIUS + 1, 2 * GARGOYLE_RADIUS + 1 };
    if (gargoyle->frozen > 0.0f) {
        frost_begin(box.x, box.y, gargoyle->frozen, gargoyle->walk_distance);
    }
    shape_begin(GARGOYLE_RADIUS);
    clock_art_stamp(frame_of(gargoyle), k_gargoyle_keys, GARGOYLE_ART_MID, GARGOYLE_ART_UP, GARGOYLE_MID_UP, gargoyle->facing);
    shape_end(renderer, sx, mid_y, CLOCK_INK, CLOCK_RIM);
    if (gargoyle->frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, gargoyle->frozen, (uint32_t)gargoyle->facing, gargoyle->walk_distance);
    }
}

void draw_gargoyles(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_GARGOYLES; i++) {
        const Gargoyle *gargoyle = &game->clocktower.gargoyles.items[i];
        if (!gargoyle->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(gargoyle->body.pos.x + gargoyle->body.size.x / 2.0f);
        if (sx < -GARGOYLE_RADIUS - 2 || sx > view_w + GARGOYLE_RADIUS + 2) {
            continue;
        }
        if (gargoyle->state == GARGOYLE_FLUNG) {
            tumble_begin(sx, to_pixel(gargoyle->body.pos.y + gargoyle->body.size.y / 2.0f), tumble_quarters(gargoyle->timer, gargoyle->body.vel.x));
        }
        draw_gargoyle_at(renderer, gargoyle, sx, to_pixel(gargoyle->body.pos.y + gargoyle->body.size.y));
        tumble_end();
    }
}
