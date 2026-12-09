#include "render/draw_map_walkers.h"

#include <math.h>

#include "render/menu_style.h"

#define WALK_SPEED  11.0f           /* px a second */
#define SKIN        0xf4c9a0u
#define HAT         0xd62a3cu
#define POM         0xffffffu
#define PARCEL      0xffd23fu
#define SHADOW      0x4a62a8u

static const uint32_t k_coat[3] = { 0x2f9e57u, 0xc23a48u, 0x3a6fd0u };

/* How far along the road he is (0..1), and whether he is on the move: there and back, standing a moment at each end. */
static float place_on_road(float length, float time, uint32_t seed, bool *moving, bool *outward)
{
    const float cycle = fmodf(time * WALK_SPEED / (2.0f * fmaxf(length, 1.0f)) + (float)(seed % 17u) * 0.059f, 1.0f);
    const float tri = 1.0f - fabsf(2.0f * cycle - 1.0f);        /* 0 .. 1 .. 0 */
    const float raw = tri * 1.4f - 0.2f;                        /* held at both ends */
    *moving = raw > 0.0f && raw < 1.0f;
    *outward = cycle < 0.5f;
    return fminf(fmaxf(raw, 0.0f), 1.0f);
}

/* An elf: red hat with a pom, a coat, a belt; some carry a parcel on the back. Feet at (x, y). */
static void draw_elf(SDL_Renderer *renderer, int x, int y, int dir, int stride, uint32_t seed)
{
    const uint32_t coat = k_coat[(seed / 3u) % 3u];
    menu_fill(renderer, x - 1, y - 1 - stride, 1, 1 + stride, 0x3b2a1c, 255);          /* legs */
    menu_fill(renderer, x + 1, y - 2 + stride, 1, 2 - stride, 0x3b2a1c, 255);
    menu_fill(renderer, x - 1, y - 4, 3, 2, coat, 255);                               /* coat */
    menu_fill(renderer, x - 1, y - 3, 3, 1, PARCEL, 255);                             /* belt */
    menu_fill(renderer, x - 1, y - 6, 3, 2, SKIN, 255);                               /* face */
    menu_fill(renderer, x - 1 + (dir > 0 ? 1 : 0), y - 5, 1, 1, 0x1a1f3c, 255);       /* an eye, on the side he looks to */
    menu_fill(renderer, x - 1, y - 7, 3, 1, HAT, 255);                                /* hat, a tail and a pom */
    menu_fill(renderer, x - dir, y - 8, 1, 1, HAT, 255);
    menu_fill(renderer, x - 2 * dir, y - 8 + stride, 1, 1, POM, 255);
    if ((seed / 3u) % 2u == 1u) {
        menu_fill(renderer, x - 2 * dir, y - 5, 2, 2, PARCEL, 255);                  /* a parcel on his back */
        menu_fill(renderer, x - 2 * dir + (dir > 0 ? 0 : 1), y - 5, 1, 2, HAT, 255);
    }
}

/* A penguin of the good sort, waddling: a scarf in the colour of its seed. */
static void draw_walking_penguin(SDL_Renderer *renderer, int x, int y, int dir, int stride, uint32_t seed)
{
    menu_fill(renderer, x - 1, y - 1, 1, 1, 0xff9a2e, 255);                           /* feet, one lifted */
    menu_fill(renderer, x + 1, y - stride, 1, 1, 0xff9a2e, 255);
    menu_fill(renderer, x - 1 + stride, y - 5, 3, 4, 0x1a1f3c, 255);                  /* the waddle sways the body */
    menu_fill(renderer, x - 1 + stride + (dir > 0 ? 1 : 0), y - 4, 1, 3, 0xffffff, 255);
    menu_fill(renderer, x - 1 + stride, y - 6, 3, 1, 0x1a1f3c, 255);                  /* head */
    menu_fill(renderer, x + dir + stride, y - 5, 1, 1, 0xff9a2e, 255);                /* beak */
    menu_fill(renderer, x - 1 + stride, y - 4, 3, 1, k_coat[(seed / 3u) % 3u], 255);   /* scarf */
}

/* A reindeer: brown, four legs that trot in pairs, antlers, a red nose. Wider than the others, 9 px. */
static void draw_reindeer(SDL_Renderer *renderer, int x, int y, int dir, int stride)
{
    menu_fill(renderer, x - 3, y - 2 + stride, 1, 2 - stride, 0x5a3820, 255);         /* legs, in pairs */
    menu_fill(renderer, x - 1, y - 1 - stride + 1, 1, stride, 0x5a3820, 255);
    menu_fill(renderer, x - 1, y - 2, 1, 2 - stride, 0x5a3820, 255);
    menu_fill(renderer, x + 2, y - 2 + stride, 1, 2 - stride, 0x5a3820, 255);
    menu_fill(renderer, x + 3, y - 2, 1, 2 - stride, 0x5a3820, 255);
    menu_fill(renderer, x - 3, y - 5, 7, 3, 0x8a5a34, 255);                           /* body */
    menu_fill(renderer, x - 2, y - 3, 5, 1, 0xe9d3b0, 255);                           /* a pale belly */
    menu_fill(renderer, x - 3 - (dir > 0 ? 1 : -6), y - 6, 1, 1, POM, 255);          /* the tail (behind him) */
    const int head = dir > 0 ? x + 4 : x - 6;
    menu_fill(renderer, head, y - 7 + stride, 3, 3, 0x8a5a34, 255);                   /* head and neck */
    menu_fill(renderer, head + (dir > 0 ? 2 : 0), y - 6 + stride, 1, 1, 0xff3b30, 255);   /* a red nose */
    menu_fill(renderer, head + (dir > 0 ? 0 : 2), y - 9 + stride, 1, 2, 0xe9d3b0, 255);   /* antlers */
    menu_fill(renderer, head + 1, y - 10 + stride, 1, 1, 0xe9d3b0, 255);
}

void draw_map_walker(SDL_Renderer *renderer, int ax, int ay, int bx, int by, float time, uint32_t seed)
{
    const float length = hypotf((float)(bx - ax), (float)(by - ay));
    bool moving;
    bool outward;
    const float along = place_on_road(length, time, seed, &moving, &outward);
    const int x = ax + (int)lroundf((float)(bx - ax) * along);
    const int y = ay + (int)lroundf((float)(by - ay) * along);
    /* He faces the way he goes along the road (the right when it runs up or down). */
    const int run = outward ? bx - ax : ax - bx;
    const int dir = run < 0 ? -1 : 1;
    const int stride = moving ? ((int)(time * 7.0f + (float)seed) & 1) : 0;

    menu_fill(renderer, x - 3, y, 7, 1, SHADOW, 90);
    switch (seed % 3u) {
    case 0:
        draw_elf(renderer, x, y, dir, stride, seed);
        break;
    case 1:
        draw_walking_penguin(renderer, x, y, dir, stride, seed);
        break;
    case 2:
    default:
        draw_reindeer(renderer, x, y, dir, stride);
        break;
    }
}
