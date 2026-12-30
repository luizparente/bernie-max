/*
 * draw_squares.[ch] - The pages of squares of the options menu (see draw_squares.h).
 */
#include "render/draw_squares.h"

#include "core/config.h"
#include "render/menu_style.h"

#define SQUARE_EDGE     0x4a68aau
#define SQUARE_WALL     0x2a4684u
#define SQUARE_FLOOR    0x1f356au
#define GREY_EDGE       0x3c4358u
#define BAR_TRACK       0x1c2c5cu

enum {
    PAD = 10,               /* round the window, inside the panel */
    HEADING_H = 30,         /* the page's name, over the window */
    HINT_H = 22,            /* the line of keys, under it */
    BAR_W = 3,
    BAR_GAP = 6             /* from the squares to the bar */
};

/* A frame `t` pixels thick just inside the box. */
static void frame(SDL_Renderer *renderer, SDL_Rect box, int t, uint32_t rgb)
{
    menu_fill(renderer, box.x, box.y, box.w, t, rgb, 255);
    menu_fill(renderer, box.x, box.y + box.h - t, box.w, t, rgb, 255);
    menu_fill(renderer, box.x, box.y + t, t, box.h - 2 * t, rgb, 255);
    menu_fill(renderer, box.x + box.w - t, box.y + t, t, box.h - 2 * t, rgb, 255);
}

SDL_Rect draw_squares_panel(SDL_Renderer *renderer, const SquareGrid *grid, int view_w, const char *heading, const char *hint, int line_h, float time)
{
    const int w = PAD + SQUARES_W + BAR_GAP + BAR_W + PAD;
    const int h = HEADING_H + line_h + grid->view_h + HINT_H;
    const int x = (view_w - w) / 2;
    const int y = (SCREEN_H - h) / 2;
    menu_panel(renderer, x, y, w, h);
    const TextStyle head = menu_gradient(k_menu_gold_rows, MENU_INK, MENU_DARK_RED, 1);
    text_draw(renderer, heading, (view_w - text_width(heading, 2)) / 2, y + 8, 2, &head);
    menu_hint(renderer, hint, view_w, y + h - 14, time);
    const int left = squares_scroll_max(grid) > 0 ? x + PAD : (view_w - SQUARES_W) / 2;       /* (no bar: in the middle) */
    return (SDL_Rect){ left, y + HEADING_H + line_h, SQUARES_W, grid->view_h };
}

void draw_squares_bar(SDL_Renderer *renderer, const SquareGrid *grid, const SquareCursor *cursor, SDL_Rect window)
{
    if (squares_scroll_max(grid) == 0) {
        return;
    }
    const int x = window.x + window.w + BAR_GAP;
    const int height = squares_height(grid);
    menu_fill(renderer, x, window.y, BAR_W, window.h, BAR_TRACK, 255);
    menu_fill(renderer, x, window.y + cursor->scroll * window.h / height, BAR_W, window.h * window.h / height, MENU_GOLD, 255);
}

void draw_square_room(SDL_Renderer *renderer, int x, int y)
{
    menu_fill(renderer, x, y, SQUARES_CELL, SQUARES_CELL - SQUARES_FLOOR_H, SQUARE_WALL, 255);
    menu_fill(renderer, x, y + SQUARES_CELL - SQUARES_FLOOR_H, SQUARES_CELL, SQUARES_FLOOR_H, SQUARE_FLOOR, 255);
}

/* A tick in gold in the square's top left corner, clear of his head. */
static void draw_tick(SDL_Renderer *renderer, int left, int top)
{
    static const int k_drop[6] = { 2, 3, 4, 3, 2, 1 };       /* how far down each of its columns starts, left to right */
    for (int i = 0; i < 6; i++) {
        menu_fill(renderer, left + i, top + k_drop[i], 1, 2, MENU_GOLD, 255);
    }
}

void draw_square_marks(SDL_Renderer *renderer, int x, int y, bool grey, bool chosen, bool under_cursor, float time)
{
    const SDL_Rect box = { x, y, SQUARES_CELL, SQUARES_CELL };
    frame(renderer, box, 1, chosen ? MENU_GOLD : (grey ? GREY_EDGE : SQUARE_EDGE));
    if (chosen) {
        draw_tick(renderer, x + 3, y + 2);
    }
    if (under_cursor) {
        const SDL_Rect round = { x - 2, y - 2, box.w + 4, box.h + 4 };
        frame(renderer, round, 2, menu_blink_on(time, 0.8f) ? 0xffffff : 0xff3b52);
    }
}
