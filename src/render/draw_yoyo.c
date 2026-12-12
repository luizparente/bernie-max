/*
 * draw_yoyo.[ch] - The Clockwork Yo-Yo (see draw_yoyo.h).
 */
#include "render/draw_yoyo.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "player/player_boomerang.h"
#include "render/draw_util.h"
#include "render/lighting.h"

#define OUTLINE    0x40101e
#define DISC       0xe0303a
#define DISC_LIT   0xff7a72
#define DISC_DARK  0x8a1c2e
#define BRASS      0xf0c050
#define BRASS_DARK 0xa8741c
#define STRING     0xf4ecd8
#define PAPER      0x20a89c
#define PAPER_LIT  0x6fe0d0
#define PAPER_DARK 0x0e6a6a
#define RIBBON     0xf6c830
#define RIBBON_DARK 0xb88a1c
#define IDLE_RATE      4.4f     /* rad/s of the idle drop and wind-up: one trip about 1.4 s */
#define IDLE_TOP_PX    3        /* the disc's middle this far under his fist when wound up... */
#define IDLE_BOTTOM_PX 11       /* ...and this far at the bottom of the string (the floor is about 12 px under his fist) */
#define IDLE_SPIN      14.0f    /* radians a second the disc turns */

/* The disc: a red body, a brass rim, a hub, and a white glint that turns with it. */
static void paint_disc(SDL_Renderer *renderer, int cx, int cy, float spin)
{
    for (int dy = -5; dy <= 5; dy++) {
        for (int dx = -5; dx <= 5; dx++) {
            const float r = hypotf((float)dx, (float)dy);
            if (r > 5.0f) {
                continue;
            }
            uint32_t rgb;
            if (r > 4.1f) {
                rgb = OUTLINE;
            } else if (r > 3.0f) {
                rgb = dx - dy > 0 ? 0xfff2a8 : (dx - dy > -3 ? BRASS : BRASS_DARK);
            } else if (r < 1.3f) {
                rgb = BRASS;
            } else {
                rgb = dx - dy > 1 ? DISC_LIT : (dx - dy > -2 ? DISC : DISC_DARK);
            }
            fill_square(renderer, rgb, cx + dx, cy + dy, 1);
        }
    }
    fill_square(renderer, 0xffffff, cx + (int)lroundf(cosf(spin) * 2.0f), cy + (int)lroundf(sinf(spin) * 2.0f), 1);        /* the glint, turning */
}

/* A taut string from (x0, y0) to (x1, y1). */
static void paint_string(SDL_Renderer *renderer, int x0, int y0, int x1, int y1, float sag)
{
    const int steps = (int)fmaxf(fabsf((float)(x1 - x0)), fabsf((float)(y1 - y0))) + 1;
    for (int k = 0; k <= steps; k++) {
        const float t = (float)k / (float)steps;
        fill_square(renderer, STRING, x0 + (int)lroundf((float)(x1 - x0) * t), y0 + (int)lroundf((float)(y1 - y0) * t + sag * 4.0f * t * (1.0f - t)), 1);
    }
}

void draw_yoyo_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time)
{
    if (!item->active || !item->yoyo) {
        return;
    }
    const int cx = origin_x + to_pixel(item->base.x);
    if (cx > view_w + 12 || cx < -12) {
        return;
    }
    const int floor_y = to_pixel(item->base.y);
    const int hover = (int)floorf(1.5f + 1.5f * sinf(time * 2.4f + item->base.x));
    const float shimmer = 0.5f + 0.5f * sinf(time * 3.1f);
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, cx, floor_y - 14 - hover, (int)(150.0f + 40.0f * shimmer));
    const int foot = floor_y - 3 - hover;
    fill_row(renderer, cx - 5, floor_y - 2, 10, 0x573520);                     /* the plank it hovers over */
    fill_row(renderer, cx - 4, floor_y - 3, 8, 0x7a4e2c);
    fill_row(renderer, cx - 3, floor_y - 3, 3, 0x9c6a3c);
    /* The yo-yo bobs up out of the open lid on its string. */
    const int bob = (int)lroundf(2.0f * sinf(time * 3.0f));
    paint_string(renderer, cx, foot - 9, cx, foot - 15 - bob, 0.0f);
    paint_disc(renderer, cx, foot - 16 - bob, time * 6.0f);
    /* The box: teal paper, a gold ribbon, a bow; the lid pushed up and open behind the yo-yo. */
    const int w = 12;
    const int h = 10;
    const int x = cx - w / 2;
    const int y = foot - h;
    for (int row = 0; row < h; row++) {
        fill_row(renderer, x - 1, y + row, w + 2, OUTLINE);
        fill_row(renderer, x, y + row, w, PAPER);
        fill_square(renderer, PAPER_LIT, x + w - 2, y + row, 1);
        fill_square(renderer, PAPER_DARK, x, y + row, 1);
    }
    fill_row(renderer, x - 1, y + h, w + 2, OUTLINE);
    fill_row(renderer, x - 1, y - 1, w + 2, OUTLINE);
    fill_row(renderer, x, y, w, PAPER_LIT);
    for (int row = 0; row < h; row++) {
        fill_square(renderer, RIBBON, cx - 1, y + row, 1);
        fill_square(renderer, RIBBON_DARK, cx, y + row, 1);
    }
    fill_row(renderer, x, y + h / 2, w, RIBBON);
    fill_row(renderer, x, y + h / 2 + 1, w, RIBBON_DARK);
    fill_row(renderer, cx - 4, y - 3, 3, OUTLINE);                              /* the bow */
    fill_row(renderer, cx + 1, y - 3, 3, OUTLINE);
    fill_row(renderer, cx - 3, y - 2, 2, RIBBON);
    fill_row(renderer, cx + 1, y - 2, 2, RIBBON);
}

void draw_yoyo(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time)
{
    if (!game->player.has_lantern || !game->player.lantern_is_yoyo) {
        return;
    }
    const Yoyo *yoyo = &game->yoyo;
    const Vec2 hand = player_boomerang_hand(&game->player);
    const int hx = origin_x + to_pixel(hand.x);
    const int hy = to_pixel(hand.y);
    if (yoyo->state == YOYO_HELD) {          /* not striking: it plays on its string, dropping from his fist and winding back up to it, over and over, spinning as it goes */
        const float u = 0.5f - 0.5f * cosf(time * IDLE_RATE);                    /* 0 at his fist .. 1 at the bottom of the string, smooth at both ends like a real one */
        const int x = hx + (int)game->player.facing * 2;
        const int cy = hy + IDLE_TOP_PX + (int)lroundf((float)(IDLE_BOTTOM_PX - IDLE_TOP_PX) * u);
        paint_string(renderer, hx, hy, x, cy - 4, 0.0f);
        paint_disc(renderer, x, cy, time * IDLE_SPIN);
        return;
    }
    const int px = origin_x + to_pixel(yoyo->pos.x);
    const int py = to_pixel(yoyo->pos.y);
    for (int k = 3; k >= 1; k--) {                                              /* a short trail behind it */
        const float back = yoyo->state == YOYO_SPIN ? 0.35f * (float)k : (float)k * 5.0f;
        const int tx = yoyo->state == YOYO_SPIN ? origin_x + to_pixel(hand.x + cosf(yoyo->angle - back) * yoyo->reach) : px - yoyo->dir * k * 5;
        const int ty = yoyo->state == YOYO_SPIN ? to_pixel(hand.y + sinf(yoyo->angle - back) * yoyo->reach) : py;
        fill_square(renderer, k == 1 ? 0xfff2a8 : 0xb8903a, tx, ty, 1);
    }
    paint_string(renderer, hx, hy, px, py, 0.0f);
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, px, py, 90);
    paint_disc(renderer, px, py, time * 20.0f);
}
