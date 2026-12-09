#include "render/draw_map_tally.h"

#include <math.h>
#include <stdio.h>

#include "render/menu_style.h"
#include "render/text.h"
#include "world/progress.h"
#include "world/stage.h"

enum {
    TALLY_X = 3,
    TALLY_Y = 3,
    TALLY_H = 14
};

/* A five-pointed star, 9 px across and 9 tall, a row to a string. */
static const char *const k_star[9] = {
    "....#....",
    "...###...",
    "...###...",
    "#########",
    ".#######.",
    "..#####..",
    "..#####..",
    ".###.###.",
    ".##...##.",
};

static void draw_star(SDL_Renderer *renderer, int x, int y, uint32_t rgb)
{
    for (int row = 0; row < 9; row++) {
        for (int column = 0; column < 9; column++) {
            if (k_star[row][column] == '#') {
                menu_fill(renderer, x + column, y + row, 1, 1, rgb, 255);
            }
        }
    }
}

void draw_map_tally(SDL_Renderer *renderer, const WorldMap *map, float time)
{
    int cleared = 0;
    for (int i = 0; i < map->stages.count; i++) {
        cleared += progress_cleared(&map->progress, i) ? 1 : 0;
    }
    char line[16];
    (void)snprintf(line, sizeof line, "%d/%d", cleared, map->stages.count);
    const int w = 14 + text_width(line, 1) + 3;
    menu_panel(renderer, TALLY_X, TALLY_Y, w, TALLY_H);
    draw_star(renderer, TALLY_X + 3, TALLY_Y + 3, 0x8c4a08u);               /* the star's rim... */
    draw_star(renderer, TALLY_X + 3, TALLY_Y + 2, MENU_GOLD);               /* ...and its face */
    menu_fill(renderer, TALLY_X + 6, TALLY_Y + 4, 2, 1, 0xfff3a8u, 255);
    /* now and then a glint crosses it */
    const float u = fmodf(time * 0.4f, 1.0f);
    const int ray = (int)lroundf(3.0f * sinf(3.1415927f * fminf(u * 6.0f, 1.0f)) * (u < 0.1667f ? 1.0f : 0.0f));
    menu_fill(renderer, TALLY_X + 7 - ray, TALLY_Y + 5, 2 * ray + 1, 1, 0xffffffu, 235);
    menu_fill(renderer, TALLY_X + 7, TALLY_Y + 5 - ray, 1, 2 * ray + 1, 0xffffffu, 235);
    const TextStyle style = text_style_plain(0x2a0a14, MENU_GOLD, 0xfff3a8);
    text_draw(renderer, line, TALLY_X + 14, TALLY_Y + 3, 1, &style);
}
