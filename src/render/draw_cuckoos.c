/*
 * draw_cuckoos.[ch] - The Cuckoo Sentries: a carved and painted wooden cuckoo with a wind-up key, out of its clock door (draw_clock_doors (see draw_cuckoos.h).
 */
#include "render/draw_cuckoos.h"

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/clock_cuckoo_art.h"
#include "render/draw_frozen.h"
#include "render/frost.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"

#define FLAP_RATE      14.0f   /* dive frames a second */
#define CLACK_RATE     3.0f    /* perched: the beak and the tail */
#define TUMBLE_RATE    8.0f

static const ClockFrame *frame_of(const Cuckoo *cuckoo)
{
    switch (cuckoo->state) {
    case CUCKOO_CALLING: return &art_cuckoo_flap;
    case CUCKOO_LAUNCHING: return &art_cuckoo_launch;
    case CUCKOO_RETURNING: return &art_cuckoo_home[(int)(cuckoo->timer * FLAP_RATE) % 2];
    case CUCKOO_HOUSED:
    case CUCKOO_PERCHED: return &art_cuckoo_perch[(int)(cuckoo->timer * CLACK_RATE) % 2];
    case CUCKOO_FLUNG: return &art_cuckoo_hit[(int)(cuckoo->timer * TUMBLE_RATE) % 2];
    default: return &art_cuckoo_dive[(int)(cuckoo->timer * FLAP_RATE) % 6];
    }
}

void draw_cuckoo_at(SDL_Renderer *renderer, const Cuckoo *cuckoo, int sx, int sy)
{
    const int mid_y = sy - CUCKOO_MID_UP;
    const SDL_Rect box = { sx - CUCKOO_RADIUS, mid_y - CUCKOO_RADIUS, 2 * CUCKOO_RADIUS + 1, 2 * CUCKOO_RADIUS + 1 };
    if (cuckoo->frozen > 0.0f) {
        frost_begin(box.x, box.y, cuckoo->frozen, cuckoo->walk_distance);
    }
    shape_begin(CUCKOO_RADIUS);
    clock_art_stamp(frame_of(cuckoo), k_cuckoo_keys, CUCKOO_ART_MID, CUCKOO_ART_UP, CUCKOO_MID_UP, cuckoo->facing);
    shape_end(renderer, sx, mid_y, CLOCK_INK, CLOCK_RIM);
    if (cuckoo->frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, cuckoo->frozen, (uint32_t)cuckoo->facing, cuckoo->walk_distance);
    }
}

void draw_cuckoos(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_CUCKOOS; i++) {
        const Cuckoo *cuckoo = &game->clocktower.cuckoos.items[i];
        if (!cuckoo->active || cuckoo->state == CUCKOO_HOUSED) {
            continue;
        }
        const int sx = origin_x + to_pixel(cuckoo->body.pos.x + cuckoo->body.size.x / 2.0f);
        if (sx < -CUCKOO_RADIUS - 2 || sx > view_w + CUCKOO_RADIUS + 2) {
            continue;
        }
        if (cuckoo->state == CUCKOO_FLUNG) {
            tumble_begin(sx, to_pixel(cuckoo->body.pos.y + cuckoo->body.size.y / 2.0f), tumble_quarters(cuckoo->timer, cuckoo->body.vel.x));
        }
        draw_cuckoo_at(renderer, cuckoo, sx, to_pixel(cuckoo->body.pos.y + cuckoo->body.size.y));
        tumble_end();
    }
}
