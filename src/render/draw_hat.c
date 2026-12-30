/*
 * draw_hat.[ch] - A hat on Bernie's head (see draw_hat.h).
 */
#include "render/draw_hat.h"

#include <math.h>

#include "render/draw_tuft.h"
#include "render/draw_util.h"
#include "render/sprite_hat.h"

/* What a hat turns about in its box: the corner of his head is on its row (HAT_HEAD_Y), whatever hangs below it. */
#define TURN_X (HAT_W / 2)
#define TURN_Y HAT_HEAD_Y

/* In the somersault: from the middle of the ball to that point, before it turns (sprite_bernie.c's TUCK_HEAD_*). */
#define TUCK_HAT_DX 2.0f
#define TUCK_HAT_DY (-9.0f)

void draw_hat_on(SDL_Renderer *renderer, const SpriteSheet *sheet, Hat hat, HatView view, int head_x, int head_y)
{
    draw_sprite(renderer, sheet, sprite_hat(hat, view), head_x - HAT_HEAD_X, head_y - HAT_HEAD_Y, false);
}

/* Turned `degrees` clockwise with whatever it sits on, about that thing's middle (x, y): (dx, dy) is where the hat's own turning point was from there. Mirrored if `flip`. */
static void draw_turned(SDL_Renderer *renderer, const SpriteSheet *sheet, Hat hat, float x, float y, float dx, float dy, float degrees, bool flip)
{
    const float angle = degrees * (3.14159265f / 180.0f);
    const float turned_x = dx * cosf(angle) - dy * sinf(angle);
    const float turned_y = dx * sinf(angle) + dy * cosf(angle);
    const SDL_Rect to = { (int)lroundf(x + (flip ? -turned_x : turned_x) - (float)TURN_X), (int)lroundf(y + turned_y - (float)TURN_Y), HAT_W, HAT_H };
    const SDL_Point about = { TURN_X, TURN_Y };
    SDL_RenderCopyEx(renderer, sheet->atlas, &sheet->rects[sprite_hat(hat, HAT_SIDE)], &to, (double)(flip ? -degrees : degrees), &about,
                     flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

void draw_hat_on_turned(SDL_Renderer *renderer, const SpriteSheet *sheet, Hat hat, int head_x, int head_y, float degrees)
{
    draw_turned(renderer, sheet, hat, (float)head_x + 7.0f, (float)head_y + 6.0f, 0.0f, -6.0f, -degrees, false);
}

/* A piece of the frame once more, over the hat. */
static void draw_again(SDL_Renderer *renderer, const SpriteSheet *sheet, PlayerFrame frame, SDL_Rect piece, bool flip, int cell_x, int cell_y)
{
    const SDL_Rect cell = sheet->rects[frame];
    const SDL_Rect from = { cell.x + piece.x, cell.y + piece.y, piece.w, piece.h };
    const SDL_Rect to = { cell_x + (flip ? SPRITE_PLAYER_SIZE - piece.x - piece.w : piece.x), cell_y + piece.y, piece.w, piece.h };
    SDL_RenderCopyEx(renderer, sheet->atlas, &from, &to, 0.0, NULL, flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

void draw_hat(SDL_Renderer *renderer, const SpriteSheet *sheet, Hat hat, PlayerFrame frame, bool flip, int cell_x, int cell_y)
{
    int head_x, head_y;
    if (!sprite_head_crown((SpriteId)frame, &head_x, &head_y)) {
        draw_turned(renderer, sheet, hat, (float)cell_x + (float)SPRITE_PLAYER_SIZE / 2.0f, (float)(cell_y + SPRITE_PLAYER_SIZE - SOMERSAULT_PIVOT_Y),
                    TUCK_HAT_DX, TUCK_HAT_DY, 45.0f * (float)((int)frame - PF_SOMERSAULT_0), flip);        /* (an eighth of a turn a frame) */
        return;
    }
    const bool climbing = frame >= PF_CLIMB_0 && frame <= PF_CLIMB_3;
    const int left = head_x - HAT_HEAD_X;
    draw_sprite(renderer, sheet, sprite_hat(hat, climbing ? HAT_BACK : HAT_SIDE), cell_x + (flip ? SPRITE_PLAYER_SIZE - left - HAT_W : left),
                cell_y + head_y - HAT_HEAD_Y, flip);
    int arm_x, arm_y;
    if (sprite_raised_arm((SpriteId)frame, &arm_x, &arm_y)) {       /* the fist is in front of his face, so in front of the brim: the fist, then the forearm, a pixel in */
        draw_again(renderer, sheet, frame, (SDL_Rect){ arm_x, arm_y, 5, 4 }, flip, cell_x, cell_y);
        draw_again(renderer, sheet, frame, (SDL_Rect){ arm_x + 1, arm_y + 4, 4, 6 }, flip, cell_x, cell_y);
    }
}

void draw_headwear(SDL_Renderer *renderer, const SpriteSheet *sheet, Hat hat, const BernieAnim *anim, bool flip, int cell_x, int cell_y)
{
    if (hat == HAT_NONE) {
        draw_tuft(renderer, anim, flip, cell_x, cell_y);
    } else {
        draw_hat(renderer, sheet, hat, anim->frame, flip, cell_x, cell_y);
    }
}

/* One row of a sprite, `w` pixels from (col, row) of it. */
static void draw_row(SDL_Renderer *renderer, const SpriteSheet *sheet, SpriteId id, int col, int row, int w, int x, int y)
{
    const SDL_Rect from = { sheet->rects[id].x + col, sheet->rects[id].y + row, w, 1 };
    const SDL_Rect to = { x, y, w, 1 };
    SDL_RenderCopy(renderer, sheet->atlas, &from, &to);
}

void draw_hat_seated(SDL_Renderer *renderer, const SpriteSheet *sheet, Hat hat, SeatedLook look, float tilt, int hip_x, int hip_y)
{
    /* His body leans by sliding each row sideways (sprite_seated.c): so does the hat, by the same whole pixels. */
    const float lean = tanf(sprite_seated_body_lean(tilt));
    const int crown = SEATED_BERNIE_CROWN - (look == SEAT_UP ? SEATED_UP_SHRUG : 0);
    for (int row = 0; row < HAT_H; row++) {
        const int up = crown + HAT_HEAD_Y - row;
        draw_row(renderer, sheet, sprite_hat(hat, HAT_SIDE), 0, row, HAT_W, hip_x - 6 - HAT_HEAD_X + (int)lroundf((float)up * lean), hip_y - up);
    }
    for (int row = 0; look == SEAT_UP && row < 10; row++) {
        const int up = SEATED_HIP_Y - SEATED_ARM_Y - row;
        const int in = row < 4 ? 0 : 1;                     /* the fist, then the forearm */
        const int col = SEATED_ARM_X + in + (int)lroundf((float)up * lean);
        draw_row(renderer, sheet, sprite_seated(SEATED_BERNIE, look, tilt), col, SEATED_ARM_Y + row, 5 - in, hip_x + col - SEATED_HIP_X, hip_y - up);
    }
}
