/*
 * draw_tuft.[ch] - The tuft of hair on Bernie's head.
 */
#include "render/draw_tuft.h"

#include "render/sprites.h"

void draw_tuft(SDL_Renderer *renderer, const BernieAnim *anim, bool flip,
               int cell_x, int cell_y)
{
    int head_x, head_y;
    const Tuft tuft = bernie_tuft(anim);
    if (tuft.rows == 0 || !sprite_head_crown((SpriteId)anim->frame, &head_x, &head_y)) {
        return;
    }
    /* The root: the head's top row, columns 6 and 7, just ahead of the middle. */
    const int root_col = head_x + 6;
    int px[TUFT_MAX_ROWS] = { 0 };
    int py[TUFT_MAX_ROWS] = { 0 };
    for (int i = 0; i < tuft.rows; i++) {
        /* dx counts in world pixels; a flipped sprite is drawn mirrored. */
        const int col = flip ? SPRITE_PLAYER_SIZE - 1 - (root_col + 1) : root_col;
        px[i] = cell_x + col + tuft.dx[i];
        py[i] = cell_y + head_y - i;
    }
    SDL_SetRenderDrawColor(renderer, 0x3a, 0x23, 0x14, 255);
    for (int i = 1; i < tuft.rows; i++) {
        const SDL_Rect ring = { px[i] - 1, py[i], (i < 2 ? 2 : 1) + 2, 1 };
        SDL_RenderFillRect(renderer, &ring);
    }
    const SDL_Rect cap = { px[tuft.rows - 1], py[tuft.rows - 1] - 1,
                           tuft.rows < 3 ? 2 : 1, 1 };
    SDL_RenderFillRect(renderer, &cap);
    for (int i = 0; i < tuft.rows; i++) {
        const bool tip = i == tuft.rows - 1;
        SDL_SetRenderDrawColor(renderer, tip ? 0xc4 : 0x8a, tip ? 0x8a : 0x5a,
                               tip ? 0x4a : 0x2b, 255);
        const SDL_Rect fill = { px[i], py[i], i < 2 ? 2 : 1, 1 };
        SDL_RenderFillRect(renderer, &fill);
    }
}
