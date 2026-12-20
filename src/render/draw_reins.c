/*
 * draw_reins.[ch] - The Whip (code name: the Golden Reins; see draw_reins.h).
 */
#include "render/draw_reins.h"

#include <math.h>
#include <stdlib.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "player/player_lantern.h"
#include "render/draw_util.h"
#include "render/draw_whip_lash.h"
#include "render/lighting.h"
#include "render/whip_art.h"

#define INK        0x2a1808
#define GOLD       0xf2c14a
#define GOLD_LIGHT 0xffe9a0
#define TIMBER     0x7a4e2a
#define TIMBER_LT  0xa8743e
#define TIMBER_DK  0x4a2c18
#define BRASS      0xe8c25a
#define FIST_COL   5            /* in whip_held: the column and the row of the fist that holds the handle */
#define FIST_ROW   8

void draw_reins_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time)
{
    if (!item->active || !item->reins) {
        return;
    }
    const int cx = origin_x + to_pixel(item->base.x);
    if (cx > view_w + 30 || cx < -30) {
        return;
    }
    const int floor_y = to_pixel(item->base.y);
    const int hover = (int)floorf(1.0f + 1.0f * sinf(time * 2.4f + item->base.x));
    lighting_glow(renderer, &sheet->lighting, GLOW_FIRE, cx + 2, floor_y - 16, (int)(120.0f + 24.0f * sinf(time * 2.0f)));
    for (int row = 0; row < 16; row++) {                                                    /* the peg post: timber, lit on its right edge, ink round it */
        fill_row(renderer, cx - 3, floor_y - 1 - row, 6, INK);
        fill_row(renderer, cx - 2, floor_y - 1 - row, 4, row % 5 == 4 ? TIMBER_DK : TIMBER);
        fill_square(renderer, TIMBER_LT, cx + 1, floor_y - 1 - row, 1);
    }
    fill_row(renderer, cx - 4, floor_y - 17, 8, INK);
    fill_row(renderer, cx - 3, floor_y - 17, 6, BRASS);                                      /* a brass cap */
    const int peg_x = cx + 3;
    const int peg_y = floor_y - 14;
    const int art_x = peg_x + 4 - 8;                                         /* the coil's middle (column 8, row 14) hangs on the peg's tip */
    const int art_y = peg_y - 14 - hover;
    wreck_art_draw_inked(renderer, art_x, art_y, art_whip_pickup.rows, art_whip_pickup.height, false, k_whip_keys, INK);
    fill_row(renderer, peg_x, peg_y - 1, 8, INK);                                           /* the peg goes through the coil, in front of it */
    fill_row(renderer, peg_x, peg_y, 8, TIMBER_LT);
    fill_row(renderer, peg_x, peg_y + 1, 8, INK);
    for (int k = 0; k < 3; k++) {                                                           /* glints twinkling round it */
        const float a = time * 1.8f + (float)k * 2.1f;
        if (((int)floorf(time * 5.0f + (float)k * 1.7f) % 3) != 0) {
            const int x = peg_x + 5 + (int)lroundf(cosf(a) * 14.0f);
            const int y = peg_y - 4 + (int)lroundf(sinf(a) * 12.0f);
            fill_square(renderer, 0xffffff, x, y, 1);
            fill_square(renderer, GOLD_LIGHT, x + 1, y, 1);
            fill_square(renderer, GOLD_LIGHT, x - 1, y, 1);
            fill_square(renderer, GOLD_LIGHT, x, y + 1, 1);
            fill_square(renderer, GOLD_LIGHT, x, y - 1, 1);
        }
    }
    static const char *const k_marker[6] = { ".NNNNNNN.", "NTTTTTTTN", ".NgggggN.", "..NgggN..", "...NgN...", "....N...." };
    const int bob = (int)floorf(1.5f + 1.5f * sinf(time * 4.2f));
    for (int r = 0; r < 6; r++) {                                                           /* a bobbing arrow: take it */
        for (int c = 0; c < 9; c++) {
            const char ch = k_marker[r][c];
            if (ch != '.') {
                fill_square(renderer, ch == 'N' ? INK : (ch == 'T' ? GOLD_LIGHT : GOLD), peg_x + 1 + c - 4, floor_y - 46 - bob + r, 1);
            }
        }
    }
}

/* The handle's tip, in screen pixels, where the lash leaves it (the fist is at (x, y)). */
static void handle_tip(const Player *player, int x, int y, int *tip_x, int *tip_y)
{
    *tip_x = x + player->facing * 10;                                                         /* (the cap is ten columns on from the fist) */
    *tip_y = y - 4;
}

void draw_held_reins(SDL_Renderer *renderer, const SpriteSheet *sheet, const Player *player, int origin_x, float time, bool lash_out)
{
    if (!player->has_lantern || !player->lantern_is_reins) {
        return;
    }
    const Vec2 hand = player_lantern_hand(player);
    const int x = origin_x + to_pixel(hand.x);
    const int y = to_pixel(hand.y);
    const bool left = player->facing < 0;
    lighting_glow(renderer, &sheet->lighting, GLOW_FIRE, x + player->facing * 4, y, (int)(56.0f + 10.0f * sinf(time * 2.3f)));
    const int x0 = left ? x - (art_whip_held.width - 1 - FIST_COL) : x - FIST_COL;
    const ShapeArt *art = lash_out ? &art_whip_use : &art_whip_held;                           /* while the lash is out the coil is gone from his hip: only the handle is in his fist (the user, 2026-12-20) */
    wreck_art_draw_inked(renderer, x0, y - FIST_ROW, art->rows, art->height, left, k_whip_keys, INK);
}

void draw_lasso(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time)
{
    const Fireball *ball = &game->fireball;
    if (ball->kind != FIREBALL_LASSO || !fireball_present(ball)) {
        return;
    }
    const Rect box = fireball_rect(ball);
    const int cx = origin_x + to_pixel(box.x + box.w / 2.0f);
    const int cy = to_pixel(box.y + box.h / 2.0f);
    const Vec2 hand = player_lantern_hand(&game->player);
    int sx;
    int sy;
    handle_tip(&game->player, origin_x + to_pixel(hand.x), to_pixel(hand.y), &sx, &sy);
    const float dx = (float)(cx - sx);
    const float dy = (float)(cy - sy);
    const float ext = clampf(sqrtf(dx * dx + dy * dy) / (float)REINS_LASSO_RANGE_PX, 0.0f, 1.0f);
    if (ball->state == FIREBALL_FLARE) {                                                     /* it has bitten: taut, with a crack at the tip */
        draw_whip_lash(renderer, sx, sy, cx, cy, 0.6f, time * 20.0f, true);
        draw_whip_crack(renderer, cx, cy, 2 + (int)(ball->age / FIREBALL_BURST_TIME * 2.0f));
        lighting_glow(renderer, &sheet->lighting, GLOW_FIRE, cx, cy, 60);
        return;
    }
    draw_whip_lash(renderer, sx, sy, cx, cy, 1.2f + 6.0f * (1.0f - ext), -ball->age * 60.0f, true);        /* the wave runs out along it as it straightens */
    if (ext > 0.86f) {
        draw_whip_crack(renderer, cx, cy, 2);                                                /* the end of its reach: it cracks */
    }
    lighting_glow(renderer, &sheet->lighting, GLOW_FIRE, cx, cy, 50);
}
