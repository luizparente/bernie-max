/*
 * draw_steam.[ch] - The Elf Workshop's steam vents (see draw_steam.h).
 */
#include "render/draw_steam.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define OUTLINE    0x1e1008
#define BRASS_DARK 0x8a5a14
#define BRASS      0xd9a22e
#define BRASS_LIT  0xf6d062
#define BRASS_HI   0xfff2a8
#define IRON       0x42394e
#define IRON_LIT   0x645874
#define CAP_RED    0xd0303a
#define CAP_LIT    0xff6a6a
#define WHITE      0xfff6ec
#define BLUE_WHITE 0xc4d8f0
#define WOOD_DARK  0x573520
#define WOOD       0x7a4e2c
#define WOOD_LIT   0x9c6a3c
#define CREAM      0xfff0d6
#define STEAM_PLUME_ROWS 8          /* the plume's height in tiles: it climbs far past the part that burns (STEAM_JET_ROWS) and thins out up there */
#define PLUME_RISE       0.2f       /* the fraction of the burst in which the column climbs to its full height */
#define PLUME_FADE_FROM  0.7f       /* ...and from here to the end of the burst it fades away */
#define PLUME_HEAD_PX    30.0f      /* the head of a rising column thins out over this many pixels */
#define PLUME_BILLOW_PX  14.0f      /* it spreads this much wider by the top */
#define PLUME_SWAY_PX    4.0f       /* and sways this far sideways by the top */

/* The nozzle: a brass stub with a flange, rattling in its warning, capped red when it is shut. */
static void paint_nozzle(SDL_Renderer *renderer, int cx, int floor_y, SteamState state, float time)
{
    const int shake = state == STEAM_HISS ? ((int)(time * 30.0f) & 1) : 0;
    const int x = cx - 4 + shake;
    for (int py = 0; py < 5; py++) {
        fill_row(renderer, x - 1, floor_y - 5 + py, 10, OUTLINE);
        fill_row(renderer, x, floor_y - 5 + py, 8, py == 0 ? BRASS_HI : BRASS);
        fill_square(renderer, BRASS_LIT, x + 5, floor_y - 5 + py, 2);
        fill_square(renderer, BRASS_DARK, x, floor_y - 5 + py, 2);
    }
    fill_row(renderer, x - 3, floor_y - 7, 14, OUTLINE);               /* the flange */
    fill_row(renderer, x - 2, floor_y - 7, 12, BRASS_LIT);
    fill_row(renderer, x - 2, floor_y - 6, 12, BRASS);
    if (state == STEAM_SHUT) {
        fill_row(renderer, x - 2, floor_y - 10, 12, OUTLINE);          /* a red cap clamped over it */
        fill_row(renderer, x - 1, floor_y - 9, 10, CAP_RED);
        fill_row(renderer, x - 1, floor_y - 9, 10, CAP_LIT);
        fill_row(renderer, x - 1, floor_y - 8, 10, CAP_RED);
    } else if (state == STEAM_HISS) {
        fill_row(renderer, x + 1, floor_y - 8, 6, ((int)(time * 12.0f) & 1) ? 0xffe27a : BRASS_HI);   /* the mouth glows */
    }
}

/* A cuckoo clock on the wall: a gabled wooden house with a face, a swinging pendulum, and a door the bird comes out of when the vent begins to hiss. */
static void paint_clock(SDL_Renderer *renderer, int x, int y, bool bird_out, float time, float salt)
{
    for (int py = 0; py < 4; py++) {                                   /* the roof */
        fill_row(renderer, x + 3 - py - 1, y + py, 2 * py + 8, OUTLINE);
        fill_row(renderer, x + 3 - py, y + py, 2 * py + 6, py == 0 ? WOOD_LIT : WOOD_DARK);
    }
    for (int py = 4; py < 13; py++) {                                  /* the body */
        fill_row(renderer, x - 1, y + py, 10, OUTLINE);
        fill_row(renderer, x, y + py, 8, py < 6 ? WOOD_LIT : WOOD);
        fill_square(renderer, WOOD_DARK, x, y + py, 1);
    }
    fill_row(renderer, x + 1, y + 4, 6, bird_out ? 0x2a1418 : WOOD_DARK);      /* the little door */
    if (bird_out) {
        fill_square(renderer, 0xe8302a, x + 3, y + 3, 2);              /* the bird */
        fill_square(renderer, 0xffd24a, x + 5, y + 3, 1);
    }
    for (int dy = -2; dy <= 2; dy++) {                                 /* the face */
        for (int dx = -2; dx <= 2; dx++) {
            if (dx * dx + dy * dy <= 5) {
                fill_square(renderer, (dx * dx + dy * dy >= 4) ? WOOD_DARK : CREAM, x + 4 + dx, y + 9 + dy, 1);
            }
        }
    }
    fill_square(renderer, OUTLINE, x + 4, y + 8, 1);
    fill_square(renderer, OUTLINE, x + 5, y + 9, 1);
    const int swing = (int)lroundf(2.5f * sinf(time * 3.0f + salt));    /* the pendulum */
    for (int py = 13; py < 17; py++) {
        fill_square(renderer, OUTLINE, x + 4 + swing * (py - 12) / 4, py, 1);
    }
    fill_square(renderer, BRASS_LIT, x + 3 + swing, y + 17, 2);
    fill_square(renderer, BRASS, x + 3 + swing, y + 18, 2);
}

void draw_steam(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    for (int i = 0; i < MAX_STEAMS; i++) {
        const Steam *steam = &game->workshop.steams.items[i];
        if (!steam->active) {
            continue;
        }
        const int x = origin_x + to_pixel(steam->base.x);
        if (x < -24 || x > view_w + 24) {
            continue;
        }
        const SteamState state = steam_state(steam);
        const int floor_y = to_pixel(steam->base.y);
        if (steam->clock) {
            paint_clock(renderer, x + 14, floor_y - 52, state == STEAM_HISS, time, (float)i);
        }
        paint_nozzle(renderer, x, floor_y, state, time);
    }
}

static float smooth01(float t)
{
    const float c = clampf(t, 0.0f, 1.0f);
    return c * c * (3.0f - 2.0f * c);
}

/* An ordered dither of 64 levels (a 4x4 Bayer inside a 4x4 Bayer): the 16 of one matrix show as steps in a long soft fade, these do not. */
static int plume_threshold(int x, int y)
{
    return bayer4(x, y) * 4 + (bayer4(x >> 2, y >> 2) >> 2);
}

void draw_steam_jets(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    for (int i = 0; i < MAX_STEAMS; i++) {
        const Steam *steam = &game->workshop.steams.items[i];
        if (!steam->active) {
            continue;
        }
        const int x = origin_x + to_pixel(steam->base.x);
        if (x < -24 || x > view_w + 24) {
            continue;
        }
        const SteamState state = steam_state(steam);
        const int floor_y = to_pixel(steam->base.y);
        const int full = STEAM_PLUME_ROWS * TILE_SIZE;
        if (state == STEAM_HISS) {                                       /* the warning: thin wisps curling up, thicker as the burst nears */
            for (int k = 0; k < 6; k++) {
                const float t = fmodf(time * 0.9f + (float)k / 6.0f + (float)i * 0.31f, 1.0f);
                const int px = x + (int)(3.0f * sinf(t * 9.0f + (float)k)) + (k % 2 ? 2 : -2);
                const int py = floor_y - 9 - (int)(t * 18.0f);
                fill_square(renderer, t < 0.5f ? WHITE : BLUE_WHITE, px, py, t < 0.3f ? 2 : 1);
            }
        } else if (state == STEAM_BURST) {
            /* The jet: a dithered column, widening as it climbs and rolling upward. It is a plume taller than the part that burns (STEAM_JET_ROWS): the part above thins out
             * grain by grain to nothing (the dither's density falls to zero with the height), the head of it is thin from the first moment it rises, and at the end of the burst the whole
             * column fades away: at no time is there a hard edge across the top. */
            const float u = clampf((steam->phase - (STEAM_PERIOD - STEAM_BURST_TIME)) / STEAM_BURST_TIME, 0.0f, 1.0f);
            const int height = (int)((float)full * smooth01(u / PLUME_RISE));
            const float fade = 1.0f - smooth01((u - PLUME_FADE_FROM) / (1.0f - PLUME_FADE_FROM));
            const float roll = time * 150.0f;
            for (int y = 0; y < height; y++) {
                const float t = (float)y / (float)full;
                const int sway = (int)lroundf(PLUME_SWAY_PX * t * sinf((float)y * 0.09f - time * 4.0f));
                const int half = (int)(STEAM_JET_WIDTH / 2.0f + PLUME_BILLOW_PX * t + 1.5f * sinf((float)y * 0.4f - time * 9.0f));
                const float thin = powf(1.0f - smooth01((t - 0.12f) / 0.88f), 1.4f) * smooth01((float)(height - y) / PLUME_HEAD_PX) * fade;
                const float level = 64.0f * thin;                                   /* how many of the 64 dither thresholds are under it */
                for (int dx = -half; dx <= half; dx++) {
                    const bool edge = dx == -half || dx == half;
                    if ((float)plume_threshold(x + dx + (int)roll / 7, y + (int)roll) + 0.5f < (edge ? level - 20.0f : level)) {
                        const int cool = (int)(16.0f * smooth01((t - 0.15f) / 0.45f));      /* white at the foot, blue-white at the head, mixed grain by grain between */
                        fill_square(renderer, edge || bayer4(x + dx + 2, y + 1) < cool ? BLUE_WHITE : WHITE, x + dx + sway, floor_y - 9 - y, 1);
                    }
                }
            }
        }
    }
}
