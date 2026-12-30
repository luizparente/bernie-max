/*
 * render_wardrobe.[ch] - Draws the wardrobe (see render_wardrobe.h).
 */
#include "render/render_wardrobe.h"

#include <math.h>

#include "render/draw_hat.h"
#include "render/draw_scarf.h"
#include "render/draw_squares.h"
#include "render/item_icons.h"
#include "render/text.h"

void draw_wardrobe_model(SDL_Renderer *renderer, const SpriteSheet *sheet, const Outfit *outfit, int piece, int index, int x, int y, float time)
{
    Outfit tried = *outfit;
    outfit_wear(&tried, piece, index);
    const int left = x + (SQUARES_CELL - SPRITE_PLAYER_SIZE) / 2 + 1;
    const int top = y + SQUARES_CELL - 2 - SPRITE_PLAYER_SIZE;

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

void render_wardrobe(SDL_Renderer *renderer, const SpriteSheet *sheet, const SquareCursor *cursor,
                     const Outfit *outfit, bool beaten, float time)
{
    const SquareGrid *grid = &k_wardrobe_grid;
    const SDL_Rect window = draw_squares_panel(renderer, grid, sheet->view_w, "WARDROBE", "ENTER > WEAR   ESC > BACK", 0, time);
    const int top = window.y - cursor->scroll;
    SDL_RenderSetClipRect(renderer, &window);
    const TextStyle name = text_style_plain(0x14204a, 0xe3f1ff, 0xffffff);
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        text_draw(renderer, outfit_piece_name(piece), window.x + SQUARES_MARGIN, top + squares_heading_y(grid, piece) + 2, 1, &name);
        for (int i = 0; i < outfit_count(piece); i++) {
            const Rect cell = squares_cell(grid, piece, i);
            const int x = window.x + (int)cell.x;
            const int y = top + (int)cell.y;
            const bool locked = !beaten && outfit_needs_the_end(piece, i);
            if (locked) {
                draw_locked_costume(renderer, sheet, i, x, y);
            } else {
                draw_square_room(renderer, x, y);
                draw_wardrobe_model(renderer, sheet, outfit, piece, i, x, y, time);
            }
            draw_square_marks(renderer, x, y, locked, outfit_shows(outfit, piece) && outfit->worn[piece] == i, piece == cursor->section && i == cursor->index, time);
        }
    }
    SDL_RenderSetClipRect(renderer, NULL);
    draw_squares_bar(renderer, grid, cursor, window);
}
