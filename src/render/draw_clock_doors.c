/*
 * draw_clock_doors.[ch] - The Cuckoo Sentries' clock doors (see draw_clock_doors.h).
 */
#include "render/draw_clock_doors.h"

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/clock_door_art.h"

#define FLAP_RATE  8.0f        /* how fast the flaps beat while it calls */

void draw_clock_door_at(SDL_Renderer *renderer, int state, int sx, int bottom)
{
    clock_art_draw(renderer, &art_clock_door[clampi(state, 0, 2)], k_clock_door_keys, DOOR_ART_W / 2, DOOR_ART_H, sx, bottom);
}

#define POST_INK   0x100806         /* the clock's own woods (k_clock_door_keys), lit from the upper right */
#define POST_DEEP  0x32180c
#define POST_DARK  0x5a321a
#define POST_MID   0x84502a
#define POST_LIT   0xb07440
#define POST_GRAIN 11               /* px between the grain's knots */

/* A squared block of the post's wood, outlined: the beam under the clock and the shoe on the floor. */
static void block(SDL_Renderer *renderer, int x, int y, int w, int h)
{
    fill_row(renderer, x, y - 1, w, POST_INK);
    for (int k = 0; k < h; k++) {
        fill_row(renderer, x - 1, y + k, w + 2, POST_INK);
        fill_row(renderer, x, y + k, w, k == 0 ? POST_LIT : (k == h - 1 ? POST_DARK : POST_MID));
    }
    fill_row(renderer, x, y + h, w, POST_INK);
}

/* One post from the door's foot at `top` down to the floor at `foot`: a beam under the clock with a brace each side, the shaft, a shoe. */
static void post(SDL_Renderer *renderer, int x, int top, int foot)
{
    static const uint32_t k_across[8] = { POST_INK, POST_DEEP, POST_DARK, POST_MID, POST_MID, POST_LIT, POST_DARK, POST_INK };
    for (int y = top; y < foot; y++) {
        for (int i = 0; i < 8; i++) {
            fill_square(renderer, k_across[i], x - 4 + i, y, 1);
        }
        if ((y - top) % POST_GRAIN == 7) {
            fill_square(renderer, POST_DEEP, x - 1, y, 1);
            fill_square(renderer, POST_DARK, x - 1, y + 1, 1);
        }
    }
    for (int k = 0; k < 6; k++) {                                  /* the braces, from the shaft out to the beam's ends */
        const int y = top + 9 - k;
        fill_square(renderer, POST_INK, x - 5 - k, y - 1, 1);
        fill_square(renderer, POST_DARK, x - 5 - k, y, 1);
        fill_square(renderer, POST_INK, x - 5 - k, y + 1, 1);
        fill_square(renderer, POST_INK, x + 4 + k, y - 1, 1);
        fill_square(renderer, POST_LIT, x + 4 + k, y, 1);
        fill_square(renderer, POST_INK, x + 4 + k, y + 1, 1);
    }
    block(renderer, x - 11, top, 22, 4);
    block(renderer, x - 6, foot - 4, 12, 4);
}

void draw_clock_door_posts(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w)
{
    for (int i = 0; i < MAX_CUCKOOS; i++) {
        const Cuckoo *cuckoo = &game->clocktower.cuckoos.items[i];
        const int sx = origin_x + to_pixel(cuckoo->door.x);
        if (cuckoo->clock && sx > -DOOR_ART_W && sx < view_w + DOOR_ART_W) {
            post(renderer, sx, to_pixel(cuckoo->door.y) - 2, to_pixel(cuckoo_post_foot(cuckoo, &game->map)));
        }
    }
}

static int door_state(const Cuckoo *cuckoo)
{
    switch (cuckoo->state) {
    case CUCKOO_HOUSED: return 0;
    case CUCKOO_CALLING: return 1 + (int)(cuckoo->timer * FLAP_RATE) % 2;
    default: return 2;
    }
}

void draw_clock_doors(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_CUCKOOS; i++) {
        const Cuckoo *cuckoo = &game->clocktower.cuckoos.items[i];
        const int sx = origin_x + to_pixel(cuckoo->door.x);
        if (cuckoo->clock && sx > -DOOR_ART_W && sx < view_w + DOOR_ART_W) {
            draw_clock_door_at(renderer, door_state(cuckoo), sx, to_pixel(cuckoo->door.y));
        }
    }
}
