/*
 * wreck_art.[ch] - Small hand-pixelled pictures of the Icebound Wreck (see wreck_art.h).
 */
#include "render/wreck_art.h"

#include <string.h>

void wreck_art_draw(SDL_Renderer *renderer, int x, int y, const char *const *rows, int height, bool flip, const WreckKey *keys)
{
    for (int py = 0; py < height; py++) {
        const int width = (int)strlen(rows[py]);
        for (int px = 0; px < width; px++) {
            const char c = rows[py][px];
            for (const WreckKey *k = keys; k->key != 0; k++) {
                if (k->key == c) {
                    SDL_SetRenderDrawColor(renderer, (Uint8)(k->rgb >> 16), (Uint8)(k->rgb >> 8), (Uint8)k->rgb, 255);
                    SDL_RenderDrawPoint(renderer, x + (flip ? width - 1 - px : px), y + py);
                    break;
                }
            }
        }
    }
}

void wreck_art_draw_inked(SDL_Renderer *renderer, int x, int y, const char *const *rows, int height, bool flip, const WreckKey *keys, uint32_t ink)
{
    SDL_SetRenderDrawColor(renderer, (Uint8)(ink >> 16), (Uint8)(ink >> 8), (Uint8)ink, 255);
    for (int py = 0; py < height; py++) {
        const int width = (int)strlen(rows[py]);
        for (int px = 0; px < width; px++) {
            if (rows[py][px] == '.') {
                continue;
            }
            const int dx = x + (flip ? width - 1 - px : px);
            SDL_RenderDrawPoint(renderer, dx - 1, y + py);
            SDL_RenderDrawPoint(renderer, dx + 1, y + py);
            SDL_RenderDrawPoint(renderer, dx, y + py - 1);
            SDL_RenderDrawPoint(renderer, dx, y + py + 1);
        }
    }
    wreck_art_draw(renderer, x, y, rows, height, flip, keys);
}
