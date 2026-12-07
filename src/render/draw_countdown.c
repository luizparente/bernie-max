/*
 * draw_countdown.[ch] - The respawn countdown in the middle of the screen
 *   after a fall.
 */
#include "render/draw_countdown.h"

#include "core/config.h"
#include "render/draw_digits.h"
#include "render/text.h"

void draw_respawn_countdown(SDL_Renderer *renderer, const Game *game,
                            int view_w)
{
    const int seconds = game_respawn_seconds(game);
    if (seconds <= 0) {
        return;
    }
    /* Ticks since this number appeared: it pops in larger and settles. */
    const int into = TICKS_PER_SECOND - 1 -
                     (game->respawn_ticks - 1) % TICKS_PER_SECOND;
    const int scale = into < 4 ? 8 : (into < 8 ? 7 : 6);

    char text[12];
    const int length = SDL_snprintf(text, sizeof text, "%d", seconds);
    const int gap = scale;
    const int width = length * FONT_W * scale + (length - 1) * gap;
    const int x0 = (view_w - width) / 2;
    const int y0 = (SCREEN_H - FONT_H * scale) / 2 - 8;
    for (int i = 0; i < length; i++) {
        draw_digit(renderer, text[i] - '0', x0 + i * (FONT_W * scale + gap), y0,
                   (float)scale, 0x1a1033u, 0xffc83au, 0xfff3a8u);
    }
}
