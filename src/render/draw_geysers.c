/*
 * draw_geysers.[ch] - The freezing geysers (see draw_geysers.h).
 */
#include "render/draw_geysers.h"

#include <math.h>

#include "core/config.h"
#include "core/tuning.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define SNOW     0xf4fdff
#define RIM_LIT  0xcaf4ff
#define RIM      0x74c4dc
#define RIM_DEEP 0x2a7090
#define INK      0x0f3350
#define HOLE     0x0b2f48
#define JET_CORE 0xffffff
#define JET_LIT  0xd2f8ff
#define JET      0x8ee4f8
#define JET_DEEP 0x3ea8d0
#define MIST     0xe8fbff

/* The mound the vent sits in: a dome of frosted ice with a snow lip and a dark mouth, 18 px wide, 5 tall (light from the upper right). */
static void paint_mound(SDL_Renderer *renderer, int cx, int fy)
{
    fill_row(renderer, cx - 9, fy - 1, 18, INK);
    fill_row(renderer, cx - 8, fy - 2, 16, RIM_DEEP);
    fill_row(renderer, cx - 7, fy - 3, 14, RIM);
    fill_row(renderer, cx - 5, fy - 4, 10, RIM_LIT);
    fill_row(renderer, cx - 4, fy - 5, 8, SNOW);
    fill_row(renderer, cx - 3, fy - 4, 6, HOLE);                                            /* the mouth */
    fill_row(renderer, cx - 2, fy - 5, 4, INK);
    fill_square(renderer, JET_CORE, cx + 5, fy - 3, 1);                                     /* a glint on the rim */
}

/* A soft puff of mist over the vent: three dithered specks that drift up and out. */
static void paint_mist(SDL_Renderer *renderer, int cx, int fy, float time, int count, float rise)
{
    for (int k = 0; k < count; k++) {
        const float phase = fmodf(time * 1.3f + (float)k * 0.31f, 1.0f);
        const int mx = cx + (int)(sinf((float)k * 2.1f + time * 2.0f) * (3.0f + phase * 6.0f));
        const int my = fy - 6 - (int)(phase * rise);
        if (((mx + my + k) & 1) == 0) {                                                     /* a Bayer-like checker: never a soft edge */
            fill_square(renderer, phase < 0.6f ? MIST : JET_LIT, mx, my, phase < 0.5f ? 2 : 1);
        }
    }
}

static void paint_bubbling(SDL_Renderer *renderer, const Geyser *geyser, int cx, int fy, float time)
{
    const float energy = geyser_energy(geyser);
    for (int k = 0; k < 6; k++) {                                                           /* bubbles boil up out of the mouth, more and higher as the warning grows */
        const float phase = fmodf(time * (1.6f + energy * 3.2f) + (float)k * 0.29f, 1.0f);
        const int bx = cx - 3 + (k * 5) % 7;
        const int by = fy - 6 - (int)(phase * (3.0f + 10.0f * energy));
        if (phase < 0.85f) {
            fill_square(renderer, INK, bx - 1, by + 1, 1);                                  /* a bubble: dark ring, pale heart */
            fill_square(renderer, JET_LIT, bx, by, 2);
            fill_square(renderer, JET_CORE, bx + 1, by, 1);
        }
    }
    if (energy > 0.45f) {
        fill_row(renderer, cx - 3, fy - 6, 6, JET);                                         /* the water heaves in the mouth */
        fill_row(renderer, cx - 2, fy - 7, 4, JET_LIT);
    }
    paint_mist(renderer, cx, fy, time, 2 + (int)(energy * 4.0f), 6.0f + 12.0f * energy);
}

/* One column of the jet: its colour from how far across (-1 left edge .. +1 right edge) and a streak that runs up it. Light from the upper right: the right side is lit, the left is deep. */
static uint32_t jet_colour(float across, int py, float time)
{
    const float streak = sinf((float)py * 0.2f - time * 30.0f + (float)(hash2((int)floorf(across * 4.0f), 0, 0x9e75u) % 628u) / 100.0f);   /* streaks run straight up each column */
    if (across > 0.78f) {
        return JET_LIT;                                                                     /* the lit rim */
    }
    if (across < -0.72f) {
        return JET_DEEP;                                                                    /* the shaded rim */
    }
    if (fabsf(across) < 0.3f && streak > 0.2f) {
        return JET_CORE;                                                                    /* a hot white core that streaks upward */
    }
    return streak > 0.55f ? JET_LIT : JET;
}

static void paint_eruption(SDL_Renderer *renderer, const Geyser *geyser, int cx, int fy, float time)
{
    const int height = GEYSER_HEIGHT_ROWS * TILE_SIZE;
    const float grow = fminf(1.0f, geyser->timer / 0.12f);                                  /* shoots up in a moment... */
    const float fall = geyser->timer > GEYSER_ERUPT_TIME - 0.25f ? (GEYSER_ERUPT_TIME - geyser->timer) / 0.25f : 1.0f;   /* ...and sinks back */
    const int top = fy - 5 - (int)((float)height * grow * fall);
    const int base = fy - 5;
    const int rows = base - top;
    for (int py = top; py < base; py++) {                                                   /* the jet: slim at the neck, swelling to a crown, with a wobble that rises */
        const float t = rows > 0 ? (float)(base - py) / (float)rows : 0.0f;                 /* 0 at the vent, 1 at the crown */
        const float swell = t < 0.8f ? t * t * 3.0f : 3.0f * 0.64f + (t - 0.8f) * 26.0f;
        const float wobble = sinf((float)py * 0.35f - time * 22.0f) * 0.8f;
        const int below_top = py - top;                                                      /* the head of the jet is a dome, not a flat cut */
        const float dome = below_top >= 6 ? 1.0f : sqrtf(1.0f - ((float)(6 - below_top) / 6.0f) * ((float)(6 - below_top) / 6.0f));
        const int half = (int)((4.0f + swell + wobble * 0.6f + 0.5f) * dome) + (below_top == 0 ? 0 : 1);
        for (int dx = -half; dx <= half; dx++) {
            const float across = (float)dx / (float)half;
            const bool edge = dx == -half || dx == half;
            fill_square(renderer, edge && dx < 0 ? INK : jet_colour(across, py, time), cx + dx, py, 1);
        }
    }
    const int crown = top - 1;
    for (int k = 0; k < 9; k++) {                                                           /* the crown: lumps of spray hurled up and out, each its own phase, falling back */
        const float phase = fmodf(time * 2.4f + (float)k * 0.137f, 1.0f);
        const float dir = (float)(k - 4) / 4.0f;
        const int px = cx + (int)(dir * (6.0f + phase * 12.0f));
        const int py = crown - 3 + (int)((phase * phase) * 26.0f - phase * 14.0f - (1.0f - fabsf(dir)) * 6.0f);
        if (py < fy - 6) {
            fill_square(renderer, phase < 0.7f ? JET_CORE : JET_LIT, px, py, phase < 0.45f ? 2 : 1);
        }
    }
    for (int k = 0; k < 4; k++) {                                                           /* ice crystals in it: little diamonds that wink */
        const float phase = fmodf(time * 1.7f + (float)k * 0.25f, 1.0f);
        const int px = cx + (k % 2 == 0 ? -1 : 1) * (4 + (int)(phase * 9.0f));
        const int py = crown + (int)(phase * 20.0f) - 4;
        if (py < fy - 7 && ((int)(time * 12.0f) + k) % 3 != 0) {
            fill_square(renderer, JET_CORE, px, py - 1, 1);
            fill_row(renderer, px - 1, py, 3, JET_LIT);
            fill_square(renderer, JET_CORE, px, py + 1, 1);
        }
    }
    fill_row(renderer, cx - 7, fy - 6, 14, JET_LIT);                                        /* the foam where it leaves the mouth */
    fill_row(renderer, cx - 5, fy - 7, 10, JET_CORE);
    paint_mist(renderer, cx, fy, time, 5, 14.0f);
}

void draw_geysers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    if (!game->falls.present) {
        return;
    }
    for (int i = 0; i < MAX_GEYSERS; i++) {
        const Geyser *geyser = &game->falls.geysers.items[i];
        if (!geyser->active) {
            continue;
        }
        const int cx = origin_x + to_pixel(geyser->x);
        if (cx < -GEYSER_DRAW_REACH_PX || cx > view_w + GEYSER_DRAW_REACH_PX) {
            continue;
        }
        const int fy = to_pixel(geyser->floor_y);
        paint_mound(renderer, cx, fy);
        if (geyser->state == GEYSER_BUBBLING) {
            paint_bubbling(renderer, geyser, cx, fy, time);
        } else if (geyser->state == GEYSER_ERUPTING) {
            paint_eruption(renderer, geyser, cx, fy, time);
        }
    }
}
