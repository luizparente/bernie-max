/*
 * draw_halls_supports.[ch] - The pillars and chains under and over the halls' ledges (see draw_halls_supports.h). Lit from the upper right.
 */
#include "render/draw_halls_supports.h"

#include "core/config.h"
#include "render/draw_util.h"
#include "world/halls_supports.h"

#define INK        0x1c1640
#define SILVER_HI  0xf4f8ff
#define SILVER     0xb4bce4
#define SILVER_LO  0x6870a8
#define GOLD_HI    0xfff0a0
#define GOLD       0xe6ae32
#define GOLD_DEEP  0x94601a
#define MOST       128          /* more than a screenful of ledges can need */
#define RING_EVERY 40           /* a tall shaft is banded in gold this often */

/* A band of gold `half` wide either side of x, in an ink rim. */
static void band(SDL_Renderer *renderer, int x, int y, int half)
{
    fill_row(renderer, x - half - 1, y, 2 * half + 3, INK);
    fill_row(renderer, x - half, y, 2 * half + 1, GOLD);
    fill_row(renderer, x + half - 2, y, 2, GOLD_HI);
    fill_row(renderer, x - half, y, 2, GOLD_DEEP);
}

static void column(SDL_Renderer *renderer, int x, int cap, int foot)
{
    for (int y = cap; y < foot; y++) {
        fill_row(renderer, x - 3, y, 7, INK);
        fill_square(renderer, SILVER_LO, x - 2, y, 1);
        fill_square(renderer, SILVER, x - 1, y, 1);
        fill_square(renderer, SILVER_LO, x, y, 1);                      /* the flute */
        fill_row(renderer, x + 1, y, 2, SILVER_HI);
    }
    band(renderer, x, cap, 6);                                          /* the capital, spreading under what it holds */
    band(renderer, x, cap + 1, 5);
    fill_row(renderer, x - 4, cap + 2, 9, INK);
    fill_row(renderer, x - 3, cap + 2, 7, SILVER);
    for (int y = cap + RING_EVERY; y < foot - 16; y += RING_EVERY) {
        band(renderer, x, y, 3);
    }
    band(renderer, x, foot - 4, 3);                                     /* the foot: a ring and a small base */
    fill_row(renderer, x - 5, foot - 3, 11, INK);
    fill_row(renderer, x - 4, foot - 2, 9, SILVER);
    fill_row(renderer, x + 1, foot - 2, 4, SILVER_HI);
    fill_row(renderer, x - 5, foot - 1, 11, SILVER_LO);
}

static void chain(SDL_Renderer *renderer, int x, int top, int foot)
{
    for (int y = top; y < foot - 3; y++) {                              /* links: seen face on, then edge on */
        if (y % 4 < 2) {
            fill_square(renderer, INK, x - 2, y, 1);
            fill_square(renderer, SILVER_LO, x - 1, y, 1);
            fill_square(renderer, SILVER_HI, x + 1, y, 1);
            fill_square(renderer, INK, x + 2, y, 1);
        } else {
            fill_square(renderer, SILVER, x, y, 1);
        }
    }
    band(renderer, x, foot - 3, 2);                                     /* the eye it holds by */
    band(renderer, x, foot - 2, 3);
    band(renderer, x, foot - 1, 2);
}

void draw_halls_supports(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, bool chains)
{
    static HallsSupport supports[MOST];
    const int first = -origin_x / TILE_SIZE - 1;
    const int n = halls_supports(&game->map, &game->halls.layout, &game->halls.props, first, first + view_w / TILE_SIZE + 3, supports, MOST);
    for (int i = 0; i < n; i++) {
        const HallsSupport *s = &supports[i];
        const int x = origin_x + s->x;
        if (s->chain != chains) {
            continue;
        }
        if (chains) {
            chain(renderer, x, s->top, s->foot);
            continue;
        }
        const TileType held = tilemap_get(&game->map, s->x / TILE_SIZE, s->top / TILE_SIZE - 1);
        const int cap = held == TILE_SHELF || held == TILE_THIN_ICE ? s->top - TILE_SIZE / 2 - 1 : s->top;         /* a thin ledge: the capital comes up under its moulding */
        column(renderer, x, cap, s->foot);
    }
}
