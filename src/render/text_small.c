/*
 * text_small.c - See text_small.h.
 */
#include "render/text_small.h"

#include <math.h>
#include <stdbool.h>

#include "render/paint.h"
#include "ui/font.h"

/* A letter's pixel, in art pixels. */
static float dot(SDL_Renderer *renderer)
{
    float sx = 1.0f, sy = 1.0f;
    SDL_RenderGetScale(renderer, &sx, &sy);
    const float screen = floorf(sx / 2.0f);
    return sx > 0.0f ? (screen > 1.0f ? screen : 1.0f) / sx : 1.0f;
}

float text_small_width(SDL_Renderer *renderer, const char *text)
{
    return (float)font_text_columns(text) * dot(renderer);
}

/* Every lit pixel of the line, grown by `grow` of its own size. */
static void line(SDL_Renderer *renderer, const char *text, float x, float y, int grow, uint32_t face, uint32_t top)
{
    const float u = dot(renderer);
    for (int i = 0; text[i] != '\0'; i++) {
        const char *const *rows = font_glyph(text[i]);
        for (int row = 0; rows != NULL && row < FONT_H; row++) {
            for (int col = 0; col < FONT_W; col++) {
                if (rows[row][col] != '1') {
                    continue;
                }
                const bool edge = row == 0 || rows[row - 1][col] != '1';
                const uint32_t colour = edge ? top : face;
                SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(colour), (Uint8)rgb_g(colour), (Uint8)rgb_b(colour), 255);
                const SDL_FRect box = { x + (float)(i * FONT_ADVANCE + col - grow) * u, y + (float)(row - grow) * u,
                                        (float)(1 + 2 * grow) * u, (float)(1 + 2 * grow) * u };
                SDL_RenderFillRectF(renderer, &box);
            }
        }
    }
}

void text_small_draw(SDL_Renderer *renderer, const char *text, float x, float y, uint32_t ink, uint32_t face, uint32_t top)
{
    line(renderer, text, x, y, 1, ink, ink);
    line(renderer, text, x, y, 0, face, top);
}
