#include "render/text.h"

#include <math.h>

#include "render/paint.h"

TextStyle text_style_plain(uint32_t outline, uint32_t face, uint32_t top)
{
    TextStyle style = { .top = top, .top_edge = true, .outline = outline,
                        .outlined = true, .alpha = 255 };
    for (int row = 0; row < FONT_H; row++) {
        style.face[row] = face;
    }
    return style;
}

static void set_colour(SDL_Renderer *renderer, uint32_t rgb, int alpha)
{
    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb),
                           (Uint8)rgb_b(rgb), (Uint8)alpha);
}

/* The screen box of bitmap pixel (col, row), pushed `dy` down and grown by `grow`. */
static SDL_Rect pixel_box(int x, int y, float scale, int col, int row, int dy,
                          int grow)
{
    const int left = x + (int)lroundf((float)col * scale);
    const int top = y + (int)lroundf((float)row * scale);
    const int right = x + (int)lroundf((float)(col + 1) * scale);
    const int bottom = y + (int)lroundf((float)(row + 1) * scale);
    return (SDL_Rect){ left - grow, top + dy - grow, right - left + 2 * grow,
                       bottom - top + 2 * grow };
}

void text_draw_glyph(SDL_Renderer *renderer, char c, int x, int y, float scale,
                     const TextStyle *style)
{
    const char *const *rows = font_glyph(c);
    if (rows == NULL || style->alpha <= 0) {
        return;
    }
    const int alpha = style->alpha > 255 ? 255 : style->alpha;
    const int grow = scale >= 5.0f ? 2 : 1;
    SDL_BlendMode before;
    SDL_GetRenderDrawBlendMode(renderer, &before);
    SDL_SetRenderDrawBlendMode(renderer, alpha < 255 ? SDL_BLENDMODE_BLEND
                                                     : SDL_BLENDMODE_NONE);

    /* The outline, along the whole of the extrusion too, then the extrusion. */
    for (int pass = 0; pass < 2; pass++) {
        if ((pass == 0 && !style->outlined) || (pass == 1 && style->depth <= 0)) {
            continue;
        }
        set_colour(renderer, pass == 0 ? style->outline : style->extrude, alpha);
        for (int row = 0; row < FONT_H; row++) {
            const int lean = (int)lroundf((float)(FONT_H - 1 - row) * style->slant * scale);
            for (int col = 0; col < FONT_W; col++) {
                if (rows[row][col] != '1') {
                    continue;
                }
                const int first = pass == 0 ? 0 : 1;
                for (int dy = first; dy <= style->depth; dy++) {
                    const SDL_Rect box =
                        pixel_box(x + lean, y, scale, col, row, dy, pass == 0 ? grow : 0);
                    SDL_RenderFillRect(renderer, &box);
                }
            }
        }
    }
    for (int row = 0; row < FONT_H; row++) {
        for (int col = 0; col < FONT_W; col++) {
            if (rows[row][col] != '1') {
                continue;
            }
            const bool edge = style->top_edge &&
                              (row == 0 || rows[row - 1][col] != '1');
            set_colour(renderer, edge ? style->top : style->face[row], alpha);
            const int lean = (int)lroundf((float)(FONT_H - 1 - row) * style->slant * scale);
            const SDL_Rect box = pixel_box(x + lean, y, scale, col, row, 0, 0);
            SDL_RenderFillRect(renderer, &box);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, before);
}

void text_draw(SDL_Renderer *renderer, const char *text, int x, int y, int scale,
               const TextStyle *style)
{
    for (int i = 0; text[i] != '\0'; i++) {
        text_draw_glyph(renderer, text[i], x + i * FONT_ADVANCE * scale, y,
                        (float)scale, style);
    }
}

int text_width(const char *text, int scale)
{
    return font_text_columns(text) * scale;
}
