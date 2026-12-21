/*
 * draw_catapults.[ch] - The Snow Fort's catapults (see draw_catapults.h).
 */
#include "render/draw_catapults.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "render/draw_util.h"

#define OUTLINE   0x141830
#define WOOD      0x74502f
#define WOOD_LIT  0xa87850
#define WOOD_DARK 0x45301f
#define IRON      0x5a6478
#define IRON_LIT  0xb4c0d6
#define ROPE      0xd2bc84
#define SNOW      0xf4fbff
#define SNOW_SHADE 0xbcd6ec
#define RED       0xd8403c
#define RED_DARK  0x8a2430
#define STONE     0x8a94a8
#define SHADOW    0x1c2a4a

/* The machine's chassis, drawn once from a sprite description (lit from the upper right): two spoked wheels with iron tyres, the beam with snow on it, two posts braced with a diagonal and capped with snow,
 * the iron axle plate between them, a padded stop post and a winch drum at the back. 38 x 24, its last row on the terrace; the arm is added over it. */
#define CHASSIS_W 38
#define CHASSIS_H 24
#define AXLE_X    19            /* the axle plate's middle in the picture... */
#define AXLE_UP   19            /* ...and its height over the terrace */
static const char *const k_chassis_rows[CHASSIS_H] = {
    "......................................",
    ".............SSS......SSS.............",
    "............SSSSS....SSSSS............",
    ".............LLL......LLL.............",
    ".............DWL.iiii.DWL.............",
    ".............DWL.IKII.DWL.............",
    ".............DWL.IIII.DDL.............",
    "...RRRRR.....DWL.IIIIDDDL..........GGG",
    "...rrrrr.....DWL...DDDDWL.......LLL..G",
    "....DWL......DWL..DDDDDWL......IIIII..",
    "....DWL......DWL.DDDD.DWL.......DWL...",
    "....DWL......DWLDDDD..DWL.......DWL...",
    "...SDWLII....DWDDDS...DWL...II.IIIII..",
    "..SSDWLLLLISSDWDDSSSSSDWLSILLLLIDWLS..",
    "..iIILLLLLLILLLLLLLLLLLLLILLLLLLILiI..",
    "..IILLLLDLLLIWWWWWWWWWWWILLLLDLLLIII..",
    "..ILLWDLDLDLLWWWWWWWWWWWLLWDLDLDLLII..",
    "..IWLWWSiDLLLIDDDDDDDDDIWLWWSiDLLLII..",
    "..IWWDDiiDDDLI.........IWWDDiiDDDLI...",
    "...WWWWDDDLLL...........WWWWDDDLLL....",
    "...IWWDWDWDLI...........IWWDWDWDLI....",
    "....IWWWDLLI.............IWWWDLLI.....",
    ".....IWWWLI...............IWWWLI......",
    ".......II...................II........"
};

static uint32_t chassis_colour(char key)
{
    switch (key) {
    case 'L': return WOOD_LIT;
    case 'W': return WOOD;
    case 'D': return WOOD_DARK;
    case 'I': return IRON;
    case 'i': return IRON_LIT;
    case 'S': return SNOW;
    case 's': return SNOW_SHADE;
    case 'R': return RED;
    case 'r': return RED_DARK;
    case 'G': return STONE;
    default: return 0x12141e;           /* 'K' */
    }
}

/* Puts the picture's top-left at (x0, y0), inked all round. */
static void blit_chassis(SDL_Renderer *renderer, int x0, int y0)
{
    for (int pass = 0; pass < 2; pass++) {
        for (int y = 0; y < CHASSIS_H; y++) {
            for (int x = 0; x < CHASSIS_W; x++) {
                const char key = k_chassis_rows[y][x];
                if (key == '.') {
                    continue;
                }
                if (pass == 0) {
                    for (int dy = 0; dy < 3 && y + dy < CHASSIS_H; dy++) {      /* the same ink, cut at the terrace's top: no dark line under the wheels (the user, 2026-12-20) */
                        fill_row(renderer, x0 + x - 1, y0 + y + dy, 3, OUTLINE);
                    }
                    fill_square(renderer, OUTLINE, x0 + x, y0 + y - 1, 1);
                } else {
                    fill_square(renderer, chassis_colour(key), x0 + x, y0 + y, 1);
                }
            }
        }
    }
}

/* A thick inked line: the dark body, a lit stripe along it. */
static void line(SDL_Renderer *renderer, int x0, int y0, int x1, int y1, int thick, uint32_t lit, uint32_t dark)
{
    const int n = (int)fmaxf(fabsf((float)(x1 - x0)), fabsf((float)(y1 - y0)));
    for (int i = 0; i <= n; i++) {
        const int x = x0 + (x1 - x0) * i / (n > 0 ? n : 1);
        const int y = y0 + (y1 - y0) * i / (n > 0 ? n : 1);
        fill_square(renderer, OUTLINE, x - 1, y - 1, thick + 2);
    }
    for (int i = 0; i <= n; i++) {
        const int x = x0 + (x1 - x0) * i / (n > 0 ? n : 1);
        const int y = y0 + (y1 - y0) * i / (n > 0 ? n : 1);
        fill_square(renderer, dark, x, y, thick);
        fill_square(renderer, lit, x, y, 1);
    }
}

/* The ball is Bernie's own snowball at twice its size (16 px: the same art, whole pixels), with the same icy glow round it while it flies. */
static void ball(SDL_Renderer *renderer, const SpriteSheet *sheet, int cx, int cy, bool glow)
{
    const SDL_Rect *src = &sheet->rects[SPRITE_SNOWBALL];
    const SDL_Rect dst = { cx - src->w, cy - src->h, src->w * 2, src->h * 2 };
    SDL_RenderCopy(renderer, sheet->atlas, src, &dst);
    if (glow) {
        lighting_glow(renderer, &sheet->lighting, GLOW_ICE, cx, cy, 130);
    }
}

/* The splash: Bernie's burst art at twice its size, two frames, over the fx's flecks and dust. */
static void splash(SDL_Renderer *renderer, const SpriteSheet *sheet, int cx, int cy, float u)
{
    const SDL_Rect *src = &sheet->rects[u < 0.5f ? SPRITE_BURST_0 : SPRITE_BURST_1];
    const SDL_Rect dst = { cx - src->w, cy - src->h, src->w * 2, src->h * 2 };
    SDL_RenderCopy(renderer, sheet->atlas, src, &dst);
}

void draw_catapult_at(SDL_Renderer *renderer, const SpriteSheet *sheet, int sx, int feet, float arm, bool broken, bool loaded)
{
    blit_chassis(renderer, sx - AXLE_X, feet - CHASSIS_H);
    const int ax = sx;
    const int ay = feet - AXLE_UP;
    if (broken) {                                                                /* the arm snapped in two and lies across the beam, the counterweight rolled off in front */
        line(renderer, sx - 15, feet - 12, sx + 3, feet - 16, 2, WOOD_LIT, WOOD);
        line(renderer, sx + 8, feet - 15, sx + 16, feet - 11, 2, WOOD_LIT, WOOD_DARK);
        fill_square(renderer, OUTLINE, sx - 21, feet - 8, 8);                    /* (resting ON the terrace: nothing under its top line) */
        fill_square(renderer, STONE, sx - 20, feet - 7, 6);
        for (int row = 0; row < 3; row++) {                                      /* the iron band round its foot, three rows, inside the ink */
            fill_row(renderer, sx - 20, feet - 5 + row, 6, IRON);
        }
        fill_square(renderer, SNOW, sx - 4, feet - 17, 3);
        return;
    }
    /* the arm turns on the axle: the long end carries the cup, the short end the counterweight */
    const float swing = (1.0f - arm) * 2.2f + arm * 0.5f;
    const float angle = swing - 1.2f;
    const int tx = ax - (int)lroundf(sinf(angle) * 19.0f);
    const int ty = ay - (int)lroundf(cosf(angle) * 19.0f);
    const int bx = ax + (int)lroundf(sinf(angle) * 8.0f);
    const int by = ay + (int)lroundf(cosf(angle) * 8.0f);
    line(renderer, bx, by, tx, ty, 2, WOOD_LIT, WOOD);
    const int mx = ax - (int)lroundf(sinf(angle) * 9.0f);                       /* iron bands round the beam */
    const int my = ay - (int)lroundf(cosf(angle) * 9.0f);
    fill_square(renderer, IRON, mx - 1, my - 1, 3);
    fill_square(renderer, IRON_LIT, mx, my - 1, 1);
    fill_square(renderer, OUTLINE, bx - 4, by - 1, 9);                           /* the counterweight: a stone-filled crate hung from the short end */
    fill_square(renderer, STONE, bx - 3, by, 7);
    fill_square(renderer, SNOW_SHADE, bx - 3, by, 7);
    fill_square(renderer, STONE, bx - 3, by + 1, 6);
    fill_square(renderer, IRON, bx - 3, by + 4, 7);
    fill_square(renderer, IRON, bx, by, 1);
    fill_square(renderer, IRON_LIT, bx + 2, by + 1, 1);
    fill_square(renderer, OUTLINE, tx - 5, ty - 3, 10);                          /* the sling's cup: a wooden bowl on two ropes */
    fill_square(renderer, ROPE, tx - 4, ty - 2, 8);
    fill_square(renderer, WOOD, tx - 4, ty, 8);
    fill_square(renderer, WOOD_DARK, tx - 3, ty + 2, 6);
    fill_square(renderer, WOOD_LIT, tx - 4, ty, 3);
    fill_square(renderer, OUTLINE, ax - 3, ay - 3, 6);                           /* the pin through the axle */
    fill_square(renderer, IRON_LIT, ax - 2, ay - 2, 4);
    fill_square(renderer, IRON, ax - 1, ay - 1, 2);
    if (loaded) {
        ball(renderer, sheet, tx, ty - 7, false);
    }
}

/* The marker where the ball will land: a dark ellipse, Bayer-dithered, growing as the ball comes down. */
static void marker(SDL_Renderer *renderer, int cx, int y, float grow)
{
    const int rx = 5 + (int)lroundf(grow * 11.0f);
    const int ry = 2 + (int)lroundf(grow * 2.0f);
    for (int py = -ry; py <= ry; py++) {
        for (int px = -rx; px <= rx; px++) {
            const float d = (float)(px * px) / (float)(rx * rx) + (float)(py * py) / (float)(ry * ry);
            if (d <= 1.0f && ((px + py) & 1) == 0) {
                fill_square(renderer, SHADOW, cx + px, y - 1 + py, 1);
            }
        }
    }
}

void draw_catapults(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)time;
    if (!game->fort.present) {
        return;
    }
    for (int i = 0; i < MAX_CATAPULTS; i++) {
        const Catapult *c = &game->fort.catapults.items[i];
        if (!c->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(c->x);
        if (sx < -CATAPULT_REACH - 40 || sx > view_w + CATAPULT_REACH + 40) {
            continue;
        }
        draw_catapult_at(renderer, sheet, sx, to_pixel(c->feet), catapult_arm(c), c->state == CATAPULT_BROKEN, c->state == CATAPULT_CREAKING);
        if (c->state == CATAPULT_CREAKING || c->ball_flying) {
            const float grow = c->state == CATAPULT_CREAKING ? 0.0f : clampf(c->timer / CATAPULT_FLIGHT_TIME, 0.0f, 1.0f);
            marker(renderer, origin_x + to_pixel(c->target_x), to_pixel(c->target_y), grow);
        }
        if (c->ball_flying) {
            ball(renderer, sheet, origin_x + to_pixel(c->ball.x), to_pixel(c->ball.y), true);
        }
        if (c->burst > 0.0f) {
            splash(renderer, sheet, origin_x + to_pixel(c->target_x), to_pixel(c->target_y) - 6, 1.0f - c->burst / CATAPULT_BURST_TIME);
        }
    }
}
