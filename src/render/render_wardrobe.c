/*
 * render_wardrobe.[ch] - Draws the wardrobe (see render_wardrobe.h).
 */
#include "render/render_wardrobe.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_hat.h"
#include "render/draw_scarf.h"
#include "render/menu_style.h"

#define SQUARE_EDGE     0x4a68aau
#define SQUARE_WALL     0x2a4684u
#define SQUARE_FLOOR    0x1f356au
#define BAR_TRACK       0x1c2c5cu

enum {
    PAD = 10,               /* round the window, inside the panel */
    HEADING_H = 30,         /* the page's name, over the window */
    HINT_H = 22,            /* the line of keys, under it */
    BAR_W = 3,
    BAR_GAP = 6,            /* from the squares to the bar */
    FLOOR_H = 7             /* a square's floor, that he stands on */
};

/* A frame `t` pixels thick just inside the box. */
static void frame(SDL_Renderer *renderer, SDL_Rect box, int t, uint32_t rgb)
{
    menu_fill(renderer, box.x, box.y, box.w, t, rgb, 255);
    menu_fill(renderer, box.x, box.y + box.h - t, box.w, t, rgb, 255);
    menu_fill(renderer, box.x, box.y + t, t, box.h - 2 * t, rgb, 255);
    menu_fill(renderer, box.x + box.w - t, box.y + t, t, box.h - 2 * t, rgb, 255);
}

/* A tick in gold, for the garment he has on, in the square's top left corner, clear of his head. */
static void draw_worn_mark(SDL_Renderer *renderer, int left, int top)
{
    static const int k_drop[6] = { 2, 3, 4, 3, 2, 1 };       /* how far down each of its columns starts, left to right */
    for (int i = 0; i < 6; i++) {
        menu_fill(renderer, left + i, top + k_drop[i], 1, 2, MENU_GOLD, 255);
    }
}

/* Him in one garment, standing in the square at (x, y), his scarf stirring behind him. */
static void draw_model(SDL_Renderer *renderer, const SpriteSheet *sheet, const Outfit *outfit, int piece, int index, int x, int y, float time)
{
    Outfit tried = *outfit;
    tried.worn[piece] = index;
    const int left = x + (WARDROBE_CELL - SPRITE_PLAYER_SIZE) / 2 + 1;
    const int top = y + WARDROBE_CELL - 2 - SPRITE_PLAYER_SIZE;

    BernieAnim still = { .frame = PF_IDLE_0 };
    for (int i = 0; i < SCARF_NODES; i++) {
        const float along = (float)i;
        still.scarf[i].pos = (Vec2){ (float)left + 5.5f - along * 0.7f - 0.1f * along * sinf(time * 3.0f - along * 0.8f),
                                     (float)top + 13.5f + along * 1.45f };
    }
    draw_scarf(renderer, &still, &tried, 0, SCARF_NODES);
    const SDL_Rect from = sprites_wardrobe_cell(piece, index);
    const SDL_Rect to = { left, top, from.w, from.h };
    SDL_RenderCopy(renderer, sheet->wardrobe, &from, &to);
    draw_headwear(renderer, sheet, outfit_hat(&tried), &still, false, left, top);
}

static void draw_square(SDL_Renderer *renderer, const SpriteSheet *sheet, const Wardrobe *wardrobe, const Outfit *outfit,
                        int piece, int index, int x, int y, float time)
{
    const SDL_Rect box = { x, y, WARDROBE_CELL, WARDROBE_CELL };
    const bool worn = outfit->worn[piece] == index;
    menu_fill(renderer, x, y, box.w, box.h - FLOOR_H, SQUARE_WALL, 255);
    menu_fill(renderer, x, y + box.h - FLOOR_H, box.w, FLOOR_H, SQUARE_FLOOR, 255);
    draw_model(renderer, sheet, outfit, piece, index, x, y, time);
    frame(renderer, box, 1, worn ? MENU_GOLD : SQUARE_EDGE);
    if (worn) {
        draw_worn_mark(renderer, x + 3, y + 2);
    }
    if (piece == wardrobe->piece && index == wardrobe->index) {
        const SDL_Rect round = { x - 2, y - 2, box.w + 4, box.h + 4 };
        frame(renderer, round, 2, menu_blink_on(time, 0.8f) ? 0xffffff : 0xff3b52);
    }
}

void render_wardrobe(SDL_Renderer *renderer, const SpriteSheet *sheet, const Wardrobe *wardrobe,
                     const Outfit *outfit, float time)
{
    const int view_w = sheet->view_w;
    const int w = PAD + WARDROBE_W + BAR_GAP + BAR_W + PAD;
    const int h = HEADING_H + WARDROBE_VIEW_H + HINT_H;
    const int x = (view_w - w) / 2;
    const int y = (SCREEN_H - h) / 2;
    menu_panel(renderer, x, y, w, h);

    const char *heading = "WARDROBE";
    const TextStyle head = menu_gradient(k_menu_gold_rows, MENU_INK, MENU_DARK_RED, 1);
    text_draw(renderer, heading, (view_w - text_width(heading, 2)) / 2, y + 8, 2, &head);

    /* The window: the layout, moved up by what is scrolled, and cut to it. */
    const SDL_Rect window = { x + PAD, y + HEADING_H, WARDROBE_W, WARDROBE_VIEW_H };
    const int top = window.y - wardrobe->scroll;
    SDL_RenderSetClipRect(renderer, &window);
    const TextStyle name = text_style_plain(0x14204a, 0xe3f1ff, 0xffffff);
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        text_draw(renderer, outfit_piece_name(piece), window.x + WARDROBE_MARGIN, top + wardrobe_heading_y(piece) + 2, 1, &name);
        for (int i = 0; i < outfit_count(piece); i++) {
            const Rect cell = wardrobe_cell(piece, i);
            draw_square(renderer, sheet, wardrobe, outfit, piece, i, window.x + (int)cell.x, top + (int)cell.y, time);
        }
    }
    SDL_RenderSetClipRect(renderer, NULL);

    /* How far down the window is. */
    const int bar_x = window.x + window.w + BAR_GAP;
    const int thumb = WARDROBE_VIEW_H * WARDROBE_VIEW_H / wardrobe_height();
    menu_fill(renderer, bar_x, window.y, BAR_W, window.h, BAR_TRACK, 255);
    menu_fill(renderer, bar_x, window.y + wardrobe->scroll * WARDROBE_VIEW_H / wardrobe_height(), BAR_W, thumb, MENU_GOLD, 255);

    menu_hint(renderer, "ENTER > WEAR   ESC > BACK", view_w, y + h - 14, time);
}
