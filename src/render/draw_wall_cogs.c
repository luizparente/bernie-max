/*
 * draw_wall_cogs.[ch] - The Elf Workshop's wall gears (see draw_wall_cogs.h).
 */
#include "render/draw_wall_cogs.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "world/cog.h"

#define OUTLINE    0x1e1008
#define BRASS_DEEP 0x7a5418
#define BRASS_DARK 0xa87a22
#define BRASS      0xd9a22e
#define BRASS_LIT  0xf6d062
#define IRON_DEEP  0x1a1822
#define IRON       0x42394e

/* A filled disc: one row at a time, lit from the upper right (the project's light). */
static void disc(SDL_Renderer *renderer, int cx, int cy, int r, uint32_t rgb)
{
    for (int dy = -r; dy <= r; dy++) {
        const int half = (int)floorf(sqrtf((float)(r * r - dy * dy)) + 0.5f);
        fill_row(renderer, cx - half, cy + dy, 2 * half + 1, rgb);
    }
}

void draw_wall_cogs(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    (void)time;
    for (int i = 0; i < MAX_COGS; i++) {
        const Cog *cog = &game->workshop.cogs.items[i];
        const int radius = (int)COG_RADIUS_PX;
        const int cx = origin_x + to_pixel(cog->centre.x);
        const int cy = to_pixel(cog->centre.y);
        if (!cog->active || cx > view_w + radius || cx < -radius) {
            continue;
        }
        const int body = (int)COG_RADIUS_PX - (int)COG_TOOTH_SIZE + 1;
        disc(renderer, cx, cy, body + 1, OUTLINE);                                      /* the disc, outlined, shaded low left and lit high right */
        disc(renderer, cx, cy, body, BRASS_DARK);
        disc(renderer, cx + 1, cy - 1, body - 2, BRASS);
        disc(renderer, cx + 2, cy - 2, body - 5, BRASS_LIT);
        disc(renderer, cx, cy, 4, OUTLINE);                                              /* the hub, a bolt in it */
        disc(renderer, cx, cy, 3, IRON);
        fill_square(renderer, BRASS_LIT, cx, cy - 1, 1);
        for (int k = 0; k < COG_TEETH; k++) {                                            /* the spokes cut out of the disc, between the teeth */
            const float a = cog->angle + ((float)k + 0.5f) * 6.2831853f / (float)COG_TEETH;
            for (int d = 5; d < body - 2; d++) {
                fill_square(renderer, IRON_DEEP, cx + (int)floorf(cosf(a) * (float)d), cy + (int)floorf(sinf(a) * (float)d), 1);
            }
        }
        for (int k = 0; k < COG_TEETH; k++) {                                            /* the teeth: the hurt boxes themselves */
            const Rect tooth = cog_tooth_rect(cog, k);
            const int tx = origin_x + to_pixel(tooth.x);
            const int ty = to_pixel(tooth.y);
            const int s = (int)tooth.w;
            fill_square(renderer, OUTLINE, tx - 1, ty - 1, s + 2);
            fill_square(renderer, BRASS_DEEP, tx, ty, s);
            fill_square(renderer, BRASS, tx, ty, s - 1);
            fill_square(renderer, BRASS_LIT, tx + s - 2, ty, 2);
        }
        if (cog->events & COG_EVENT_TOOTH) {                                             /* a spark where a tooth strikes the floor's edge */
            fill_square(renderer, 0xffffff, cx - radius, cy + radius, 2);
        }
    }
}
