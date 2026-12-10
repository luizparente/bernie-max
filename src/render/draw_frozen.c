/*
 * draw_frozen.[ch] - The glitter on a creature frozen by the Icy Sword (see draw_frozen.h).
 */
#include "render/draw_frozen.h"

#include <math.h>

#include "render/draw_util.h"
#include "render/paint.h"

#define GLINT_BRIGHT 0xffffff
#define GLINT_SOFT   0xcdefff
#define GLINT_COUNT  3          /* glints on a body, each twinkling in its own time */
#define DUST_COUNT   4          /* flecks of frost dust at its feet */
#define DROP_COLOUR  0x9fe0ff

/* A four-point glint: `size` 0 is a lone pixel, 1 a small cross, 2 a long-armed cross. */
static void glint(SDL_Renderer *renderer, int x, int y, int size)
{
    fill_square(renderer, GLINT_BRIGHT, x, y, 1);
    for (int arm = 1; arm <= size; arm++) {
        const uint32_t rgb = arm == size ? GLINT_SOFT : GLINT_BRIGHT;
        fill_square(renderer, rgb, x - arm, y, 1);
        fill_square(renderer, rgb, x + arm, y, 1);
        fill_square(renderer, rgb, x, y - arm, 1);
        fill_square(renderer, rgb, x, y + arm, 1);
    }
}

void draw_frozen(SDL_Renderer *renderer, SDL_Rect box, float amount, uint32_t seed, float time)
{
    for (int i = 0; i < GLINT_COUNT; i++) {
        const uint32_t h = hash2((int)seed, i, 0x911cu);
        const float cycle = fmodf(time * 1.3f + (float)(h & 15u) / 15.0f, 1.0f);       /* 0..1, the glint lives in the first part */
        if (cycle > 0.4f) {
            continue;
        }
        const int x = box.x + 2 + (int)((h >> 4) % (uint32_t)(box.w > 4 ? box.w - 4 : 1));
        const int y = box.y + 1 + (int)((h >> 12) % (uint32_t)(box.h > 3 ? box.h - 3 : 1));
        glint(renderer, x, y, cycle < 0.12f || cycle > 0.28f ? 0 : (cycle < 0.2f ? 2 : 1));
    }
    for (int i = 0; i < DUST_COUNT; i++) {                                              /* frost dust sliding off at its feet */
        const uint32_t h = hash2((int)seed, i, 0xd057u);
        const float t = fmodf(time * 0.9f + (float)(h & 7u) * 0.125f, 1.0f);
        const int x = box.x + (int)((h >> 3) % (uint32_t)(box.w > 0 ? box.w : 1));
        fill_square(renderer, t < 0.5f ? GLINT_BRIGHT : GLINT_SOFT, x, box.y + box.h - 1 - (int)(t * 2.0f), 1);
    }
    if (amount < 0.35f) {                                                               /* thawing: drops of water running off it */
        for (int i = 0; i < 3; i++) {
            const uint32_t h = hash2((int)seed, i, 0x1c1cu);
            const float fall = fmodf(time * 2.2f + (float)(h >> 16 & 7u) * 0.3f, 1.0f);
            const int x = box.x + 2 + (int)(h % (uint32_t)(box.w > 4 ? box.w - 4 : 1));
            fill_square(renderer, DROP_COLOUR, x, box.y + box.h - 3 + (int)(fall * 6.0f), 1);
        }
    }
}
