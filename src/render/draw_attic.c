/*
 * draw_attic.[ch] - The Elf Workshop's hidden loft (see draw_attic.h).
 */
#include "render/draw_attic.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/lighting.h"

#define PLANK_DEEP 0x2a1a10
#define PLANK_DARK 0x3e2818
#define PLANK      0x56381f
#define PLANK_LIT  0x6e4a2a
#define OUTLINE    0x1e1008
#define BRASS      0xd9a22e
#define BRASS_LIT  0xf6d062
#define MOON       0xd8e0f0

void draw_attic_back(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    const Attic *attic = &game->workshop.attic;
    if (!attic->present) {
        return;
    }
    const int x0 = origin_x + (attic->left + 1) * TILE_SIZE;
    const int w = (attic->right - attic->left - 1) * TILE_SIZE;
    if (x0 > view_w || x0 + w < 0) {
        return;
    }
    const int y0 = TILE_SIZE;                                                       /* the two rows between the roof and the floor */
    for (int py = 0; py < 2 * TILE_SIZE; py++) {
        for (int px = 0; px < w; px++) {
            const bool seam = px % 24 == 23;
            fill_square(renderer, seam ? PLANK_DEEP : (py % 8 < 2 ? PLANK_LIT : (py % 8 < 6 ? PLANK : PLANK_DARK)), x0 + px, y0 + py, 1);
        }
    }
    const int window = x0 + w / 2 - 10;                                             /* a round skylight on the right wall's side: a moon over the snow */
    for (int dy = -7; dy <= 7; dy++) {
        const int half = (int)floorf(sqrtf((float)(49 - dy * dy)) + 0.5f);
        fill_row(renderer, window - half + 8, y0 + 14 + dy, 2 * half + 1, dy < 0 ? 0x5a78b8 : 0x3a5090);
    }
    fill_square(renderer, MOON, window + 11, y0 + 11, 3);
    fill_square(renderer, 0xffffff, window + 12, y0 + 11, 1);
    for (int dx = 0; dx < 3; dx++) {                                                /* a hanging lantern, swinging a little, and its glow over the boxes */
        fill_square(renderer, dx == 1 ? BRASS_LIT : BRASS, x0 + w / 2 + 28 + dx + (int)floorf(sinf(time * 1.3f) + 0.5f), y0 + 2, 1);
    }
    fill_square(renderer, OUTLINE, x0 + w / 2 + 28, y0, 1);
    lighting_glow(renderer, &sheet->lighting, GLOW_WARM, x0 + w / 2 + 29, y0 + 6, (int)(56.0f + 8.0f * sinf(time * 2.1f)));
}

void draw_attic_hatch(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w)
{
    const Attic *attic = &game->workshop.attic;
    if (!attic->present) {
        return;
    }
    const int x = origin_x + attic->hatch_col * TILE_SIZE;
    const int y = attic->hatch_row * TILE_SIZE;
    if (x > view_w || x + TILE_SIZE < 0) {
        return;
    }
    if (attic->state == ATTIC_SHUT) {                                               /* shut: a trap door of planks with a brass ring, flush with the brick */
        for (int py = 0; py < TILE_SIZE; py++) {
            for (int px = 0; px < TILE_SIZE; px++) {
                fill_square(renderer, px < 1 || px > TILE_SIZE - 2 || py < 1 || py > TILE_SIZE - 2 ? OUTLINE : (px % 5 == 4 ? PLANK_DEEP : (py < 4 ? PLANK_LIT : PLANK)), x + px, y + py, 1);
            }
        }
        fill_square(renderer, BRASS, x + 6, y + 11, 4);
        fill_square(renderer, OUTLINE, x + 7, y + 12, 2);
        fill_square(renderer, BRASS_LIT, x + 8, y + 11, 1);
        return;
    }
    const float open = attic->state == ATTIC_OPEN ? 1.0f : clampf(attic->timer / ATTIC_OPEN_TIME, 0.0f, 1.0f);      /* the leaf swings down on its hinge and hangs against the wall */
    const int drop = (int)floorf(open * 11.0f);
    fill_square(renderer, OUTLINE, x + 12, y + 1, 4);
    for (int py = 0; py <= drop; py++) {
        fill_square(renderer, py % 4 == 3 ? PLANK_DEEP : PLANK, x + 13, y + 2 + py, 2);
        fill_square(renderer, OUTLINE, x + 15, y + 2 + py, 1);
    }
    fill_square(renderer, BRASS_LIT, x + 12, y + 2, 1);
}
