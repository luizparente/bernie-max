/*
 * render_items.[ch] - Draws the items page (see render_items.h).
 */
#include "render/render_items.h"

#include "render/draw_squares.h"
#include "render/item_icons.h"
#include "render/render_wardrobe.h"
#include "render/text.h"

enum { NAME_H = 12 };           /* the line of the item's name, over the window */

void render_items(SDL_Renderer *renderer, const SpriteSheet *sheet, const SquareCursor *cursor,
                  const ItemBag *bag, const Outfit *outfit, float time)
{
    const SquareGrid *grid = &k_items_grid;
    const SDL_Rect window = draw_squares_panel(renderer, grid, sheet->view_w, "ITEMS", "ENTER > USE   ESC > BACK", NAME_H, time);
    const char *name = stage_item_name(cursor->index);
    const TextStyle style = item_bag_has(bag, cursor->index) ? text_style_plain(0x14204a, 0xe3f1ff, 0xffffff) : text_style_plain(0x14204a, 0x7c86a4, 0x8d97b4);
    text_draw(renderer, name, (sheet->view_w - text_width(name, 1)) / 2, window.y - NAME_H + 1, 1, &style);

    SDL_RenderSetClipRect(renderer, &window);
    for (int item = 0; item < STAGE_ITEM_COUNT; item++) {
        const Rect cell = squares_cell(grid, cursor->section, item);
        const int x = window.x + (int)cell.x;
        const int y = window.y - cursor->scroll + (int)cell.y;
        const bool found = item_bag_has(bag, item);
        draw_item_icon(renderer, sheet, (StageItem)item, found, x, y);
        if (item == STAGE_ITEM_NONE) {
            draw_wardrobe_model(renderer, sheet, outfit, OUTFIT_COSTUME, outfit->worn[OUTFIT_COSTUME], x, y, time);
        }
        draw_square_marks(renderer, x, y, !found, item == (int)bag->held, item == cursor->index, time);
    }
    SDL_RenderSetClipRect(renderer, NULL);
    draw_squares_bar(renderer, grid, cursor, window);
}
