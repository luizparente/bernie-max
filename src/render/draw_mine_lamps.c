/*
 * draw_mine_lamps.c - The lamps of Abandoned Mine (see draw_mine_lamps.h).
 */
#include "render/draw_mine_lamps.h"

#include <math.h>

#include "core/mathutil.h"
#include "core/tuning.h"
#include "render/draw_flame_light.h"
#include "render/draw_util.h"
#include "render/lighting.h"

#define IRON_LIT   0x6b7585
#define IRON       0x47505f
#define IRON_DARK  0x262c36
#define PANE_TOP   0x8a4a18     /* the glass panes of the cage, lit from inside: dull amber at the top... */
#define PANE_LOW   0xd2781e     /* ...hot orange at the bottom */
#define BAR_WARM   0xb87a34     /* an iron bar's inner edge, caught by the flame */
#define FLAME_OUT  0xe0801e
#define FLAME_MID  0xffb83a
#define FLAME_HOT  0xfff0a8

static bool on_screen(float x, int origin_x, int view_w)
{
    const int sx = origin_x + to_pixel(x);
    return sx > -24 && sx < view_w + 24;
}

/* The flame: a teardrop that wavers with the flicker, three tones from the rim in to the hot core. */
void mine_lamp_paint_flame(SDL_Renderer *renderer, int cx, int cy, float flicker, float time)
{
    const int tall = 4 + (flicker > 0.93f ? 1 : 0);
    const int lean = ((int)(time * 9.0f) % 3) - 1;
    fill_square(renderer, FLAME_OUT, cx - 2, cy - 1, 4);
    fill_square(renderer, FLAME_OUT, cx - 1 + lean / 2, cy - tall, 2);
    fill_square(renderer, FLAME_MID, cx - 1, cy - 1, 2);
    fill_square(renderer, FLAME_MID, cx - 1 + lean / 2, cy - tall + 1, 2);
    fill_square(renderer, FLAME_HOT, cx - 1, cy, 1);
    fill_square(renderer, FLAME_HOT, cx, cy - 1, 1);
}

/* The iron cage round it: a cap, two bars with the glass between them lit from inside (amber at the top, hot at the bottom), a base, and a ring to hang it by. */
static void cage(SDL_Renderer *renderer, int cx, int cy)
{
    fill_square(renderer, IRON_DARK, cx - 4, cy - 7, 8);              /* the cap's shadow... */
    fill_square(renderer, IRON, cx - 3, cy - 8, 6);
    fill_square(renderer, IRON_LIT, cx - 2, cy - 8, 3);
    for (int row = -6; row <= 1; row++) {                             /* the panes: a gradient of flame-lit glass from the cap down to the base */
        fill_row(renderer, cx - 3, cy + row, 6, row < -2 ? PANE_TOP : PANE_LOW);
    }
    for (int row = -6; row <= 1; row++) {                             /* the bars: iron outside, warm where the flame touches them */
        fill_square(renderer, row % 2 == 0 ? IRON : IRON_DARK, cx - 4, cy + row, 1);
        fill_square(renderer, row % 2 == 0 ? IRON : IRON_DARK, cx + 3, cy + row, 1);
        fill_square(renderer, BAR_WARM, cx - 3, cy + row, 1);
        fill_square(renderer, BAR_WARM, cx + 2, cy + row, 1);
    }
    fill_square(renderer, IRON, cx - 4, cy + 2, 8);                   /* the base */
    fill_square(renderer, IRON_DARK, cx - 3, cy + 3, 6);
    fill_square(renderer, IRON_LIT, cx + 1, cy + 2, 3);
}

/* How far the earthquake swings the flame sideways of where its chain hangs from the roof (0 when the mine is still). */
static int swing_of(const Game *game)
{
    return (int)lroundf(QUAKE_LAMP_SWING_PX * quake_sway(&game->quake));
}

void draw_mine_lamps(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    const int swing = swing_of(game);
    for (int i = 0; i < MAX_MINE_LAMPS; i++) {
        const MineLamp *lamp = &game->mine.lamps.items[i];
        if (!lamp->active || !on_screen(lamp->pos.x, origin_x, view_w)) {
            continue;
        }
        const int hook = origin_x + to_pixel(lamp->pos.x);              /* where the chain hangs from the roof... */
        const int cx = hook + swing;                                      /* ...and where the lamp is (the same, but in a quake) */
        const int cy = to_pixel(lamp->pos.y);
        const int top = cy - to_pixel(lamp->chain);
        for (int y = top; y < cy - 8; y += 2) {                            /* the chain from the roof: links, two px each, leaning with the swing */
            fill_square(renderer, (y / 2) % 2 == 0 ? IRON : IRON_DARK, hook + swing * (y - top) / (cy - 8 - top > 1 ? cy - 8 - top : 1), y, 1);
        }
        cage(renderer, cx, cy);
        mine_lamp_paint_flame(renderer, cx, cy + 1, mine_lamp_flicker(lamp, time), time);
    }
}

void draw_mine_lamp_bloom(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_MINE_LAMPS; i++) {
        const MineLamp *lamp = &game->mine.lamps.items[i];
        if (lamp->active && on_screen(lamp->pos.x, origin_x, view_w)) {
            const FlameLight light = { origin_x + to_pixel(lamp->pos.x) + swing_of(game), to_pixel(lamp->pos.y) - 1, FLAME_LAMP, mine_lamp_flicker(lamp, time) * MINE_LAMP_LIGHT_POWER, time, lamp->pos.x, -1, MINE_LAMP_BLOOM, MINE_LAMP_EMBERS };
            flame_light_under(renderer, &sheet->lighting, &light);
            flame_light_over(renderer, &sheet->lighting, &light);
        }
    }
}
