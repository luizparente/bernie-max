/*
 * draw_falls_props.c - The Fishing Camp's furniture (see draw_falls_props.h).
 */
#include "render/draw_falls_props.h"

#include <math.h>

#include "core/config.h"
#include "core/tuning.h"
#include "render/draw_flame_light.h"
#include "render/draw_mine_lamps.h"
#include "render/draw_util.h"

#define INK        0x2a1a1a
#define WOOD_LIT   0x9c6a44
#define WOOD       0x7a5034
#define WOOD_SHADE 0x573824
#define WOOD_DEEP  0x3a2418
#define SNOW       0xf6fdff
#define SNOW_SHADE 0xc2e2ee
#define SNOW_DEEP  0x8fbfd2
#define SHINGLE    0xa8463a
#define SHINGLE_DK 0x74302e
#define GOLD       0xe8b84a
#define WARM_LIT   0xffe9a0
#define WARM       0xffc060
#define WARM_DEEP  0xd88a30
#define IRON       0x4a5a68
#define IRON_DARK  0x262c36
#define IRON_LIT   0x8ea0ae
#define SMOKE      0xe2f1f6
#define FISH       0xb8d2dc
#define FISH_BELLY 0xeaf6f8
#define FISH_DARK  0x5a7686

/* A filled box as rows. */
static void box(SDL_Renderer *renderer, int x, int y, int w, int h, uint32_t rgb)
{
    for (int row = 0; row < h; row++) {
        fill_row(renderer, x, y + row, w, rgb);
    }
}

/* Light spilling out of a lit window or lantern: a thin bloom hugging the frame (x0..x1, y0..y1), three pixels deep at most,
 * thinning outwards (a solid pixel, then a checker, then a sparse one that breathes), never wider than `max_x` so it stays on the wall. */
static void bloom(SDL_Renderer *renderer, int x0, int y0, int x1, int y1, int max_x, float time)
{
    const int breathe = sinf(time * 3.1f) > -0.3f;
    for (int y = y0 - 3; y <= y1 + 3; y++) {
        for (int x = x0 - 3; x <= x1 + 3 && x <= max_x; x++) {
            const int dx = x < x0 ? x0 - x : (x > x1 ? x - x1 : 0);
            const int dy = y < y0 ? y0 - y : (y > y1 ? y - y1 : 0);
            const int d = dx > dy ? dx : dy;
            const int on = (d == 1) || (d == 2 && ((x + y) & 1) == 0) || (d == 3 && breathe && ((x & 1) == 0) && ((y & 1) == 0));
            if (d > 0 && on) {
                fill_square(renderer, WARM_DEEP, x, y, 1);
            }
        }
    }
}

static void paint_smoke(SDL_Renderer *renderer, int cx, int top, float time)
{
    for (int k = 0; k < 5; k++) {
        const float phase = fmodf(time * 0.45f + (float)k * 0.2f, 1.0f);
        const int x = cx + (int)(sinf(phase * 6.0f + (float)k) * 2.5f) - (int)(phase * 8.0f);
        const int y = top - 2 - (int)(phase * 30.0f);
        const int size = phase < 0.3f ? 2 : (phase < 0.7f ? 3 : 2);
        if (phase < 0.92f && (((x + y) & 1) == 0 || phase < 0.6f)) {
            fill_square(renderer, phase < 0.7f ? SMOKE : SNOW_SHADE, x, y, size);
        }
    }
}

static void paint_hut(SDL_Renderer *renderer, int cx, int fy, float time)
{
    const int wx = cx - 24;                                                                  /* the walls: 48 wide, 26 tall */
    const int wy = fy - 26;
    box(renderer, wx, wy, 48, 26, WOOD);
    for (int row = 0; row < 26; row += 4) {                                                  /* planks: a dark seam every 4 px */
        fill_row(renderer, wx, wy + row, 48, WOOD_SHADE);
        fill_row(renderer, wx, wy + row + 1, 48, WOOD_LIT);
    }
    for (int row = 0; row < 24; row += 4) {                                                  /* ...with butt joints staggered (none below the last plank: the hut ends on the floor line) */
        fill_square(renderer, WOOD_DEEP, wx + 9 + (row * 7) % 30, wy + row + 2, 1);
    }
    box(renderer, wx + 44, wy, 4, 26, WOOD_LIT);                                             /* the lit corner post (light from the right) */
    box(renderer, wx, wy, 3, 26, WOOD_DEEP);
    for (int y = wy; y < fy; y += 2) {
        fill_square(renderer, WOOD_SHADE, wx + 3, y, 1);
    }
    box(renderer, cx - 17, fy - 19, 12, 19, WOOD_DEEP);                                      /* the door, framed */
    box(renderer, cx - 16, fy - 18, 10, 18, WOOD_SHADE);
    for (int x = cx - 16; x < cx - 6; x += 3) {
        fill_row(renderer, x, fy - 17, 1, 1);
        box(renderer, x, fy - 17, 1, 17, WOOD_DEEP);
    }
    fill_square(renderer, GOLD, cx - 8, fy - 9, 1);                                          /* a brass knob */
    bloom(renderer, cx + 5, fy - 21, cx + 17, fy - 10, cx + 19, time);                       /* the light it lets out, on the wall only */
    box(renderer, cx + 5, fy - 21, 13, 12, WOOD_DEEP);                                       /* the window: a frame... */
    box(renderer, cx + 6, fy - 20, 11, 10, WARM);                                            /* ...lit from inside, hot at the middle */
    box(renderer, cx + 8, fy - 18, 7, 6, WARM_LIT);
    box(renderer, cx + 11, fy - 20, 1, 10, WOOD_DEEP);                                       /* the mullion and the bar */
    box(renderer, cx + 6, fy - 16, 11, 1, WOOD_DEEP);
    fill_row(renderer, cx + 4, fy - 9, 15, SNOW);                                            /* a sill with a rim of snow */
    fill_row(renderer, cx + 4, fy - 8, 15, WOOD_LIT);
    box(renderer, cx + 12, fy - 46, 7, 14, WOOD_SHADE);                                      /* the chimney, behind the roof's ridge */
    box(renderer, cx + 16, fy - 46, 3, 14, WOOD);
    fill_row(renderer, cx + 11, fy - 48, 9, SNOW);
    fill_row(renderer, cx + 12, fy - 49, 7, SNOW);
    for (int r = 0; r < 17; r++) {                                                           /* the roof: a pitched triangle, eaves overhanging, red shingles under a deep coat of snow */
        const int half = 30 - 2 * r;
        const int y = fy - 27 - r;
        fill_row(renderer, cx - half - 1, y, 2 * half + 3, INK);                              /* its outline */
        fill_row(renderer, cx - half, y, 2 * half + 1, r < 3 ? SHINGLE_DK : SNOW_SHADE);
        fill_row(renderer, cx, y, half + 1, r < 3 ? SHINGLE : SNOW);                          /* the lit right half */
        if (r >= 3 && r % 4 == 0) {
            fill_row(renderer, cx - half + 2, y, half, SNOW_DEEP);                            /* the snow's own drifts */
        }
    }
    for (int x = cx - 29; x <= cx + 29; x += 4) {                                            /* the eave's icicles */
        fill_square(renderer, SNOW, x, fy - 24, 1);
        fill_square(renderer, SNOW_SHADE, x, fy - 23, 1);
        if (((x + cx) & 7) == 0) {
            fill_square(renderer, SNOW, x, fy - 22, 1);
        }
    }
    fill_row(renderer, cx - 29, fy - 1, 58, SNOW);                                           /* the drift banked along its foot */
    fill_row(renderer, cx - 25, fy - 2, 50, SNOW);
    fill_row(renderer, cx - 21, fy - 3, 38, SNOW_SHADE);
    fill_row(renderer, cx + 2, fy - 3, 16, SNOW);
    paint_smoke(renderer, cx + 15, fy - 49, time);
}

static void paint_rack(SDL_Renderer *renderer, int cx, int fy, float time)
{
    box(renderer, cx - 19, fy - 26, 3, 26, WOOD_SHADE);                                      /* two posts, leaning a hair together */
    box(renderer, cx + 16, fy - 26, 3, 26, WOOD);
    box(renderer, cx + 18, fy - 26, 1, 26, WOOD_LIT);
    box(renderer, cx - 21, fy - 27, 42, 3, WOOD);                                            /* the rail */
    fill_row(renderer, cx - 21, fy - 27, 42, WOOD_LIT);
    fill_row(renderer, cx - 21, fy - 25, 42, WOOD_DEEP);
    fill_row(renderer, cx - 20, fy - 29, 40, SNOW);                                          /* snow along it */
    fill_row(renderer, cx - 18, fy - 30, 30, SNOW);
    box(renderer, cx - 17, fy - 10, 34, 2, WOOD_SHADE);                                      /* a low brace */
    for (int k = 0; k < 6; k++) {                                                            /* the fish, hung by the tail from the rail, each swaying on its own phase */
        const int sway = (int)roundf(sinf(time * 1.6f + (float)k * 1.3f) * 0.8f);
        const int x = cx - 17 + k * 7 + sway;
        const int len = 9 + (k % 3);
        box(renderer, x, fy - 24, 3, len, FISH);
        box(renderer, x + 2, fy - 24, 1, len, FISH_BELLY);
        fill_square(renderer, INK, x, fy - 24 + len, 3);                                     /* the head and a dark eye */
        fill_square(renderer, FISH_BELLY, x + 1, fy - 22 + len, 1);
        fill_row(renderer, x, fy - 25, 3, FISH_DARK);                                        /* the tied tail */
        fill_square(renderer, FISH_DARK, x + 1, fy - 24 + (k % 3), 1);                       /* a fin */
    }
    fill_row(renderer, cx - 22, fy - 1, 44, SNOW);
    fill_row(renderer, cx - 17, fy - 2, 34, SNOW_SHADE);
}

static void crate(SDL_Renderer *renderer, int x, int y, int size)
{
    box(renderer, x, y, size, size, WOOD);
    box(renderer, x, y, size, 2, WOOD_LIT);                                                  /* lit top edge */
    box(renderer, x + size - 2, y, 2, size, WOOD_LIT);                                       /* lit right edge */
    box(renderer, x, y, 2, size, WOOD_SHADE);
    box(renderer, x, y + size - 2, size, 2, WOOD_DEEP);
    for (int k = 2; k < size - 2; k++) {                                                     /* the X brace */
        fill_square(renderer, WOOD_DEEP, x + k, y + k, 1);
        fill_square(renderer, WOOD_DEEP, x + size - 1 - k, y + k, 1);
    }
    fill_square(renderer, INK, x, y, 1);
}

static void paint_crates(SDL_Renderer *renderer, int cx, int fy)
{
    crate(renderer, cx - 15, fy - 16, 16);
    crate(renderer, cx + 1, fy - 16, 16);
    crate(renderer, cx - 9, fy - 30, 14);
    fill_row(renderer, cx - 10, fy - 31, 16, SNOW);                                          /* snow lying ON each crate's lid: the top one... */
    fill_row(renderer, cx - 8, fy - 32, 11, SNOW);
    fill_row(renderer, cx - 15, fy - 17, 6, SNOW);                                           /* ...and the bare lid of each one under it */
    fill_row(renderer, cx + 6, fy - 17, 11, SNOW);
    fill_row(renderer, cx + 8, fy - 18, 7, SNOW);
    fill_row(renderer, cx - 16, fy - 1, 34, SNOW);
}

static void paint_barrel(SDL_Renderer *renderer, int cx, int fy)
{
    for (int row = 0; row < 16; row++) {                                                     /* a belly: wider in the middle */
        const int half = 5 + (row > 3 && row < 12 ? 1 : 0) + (row > 6 && row < 10 ? 1 : 0);
        fill_row(renderer, cx - half, fy - 16 + row, 2 * half, WOOD);
        fill_row(renderer, cx + half - 3, fy - 16 + row, 3, WOOD_LIT);
        fill_row(renderer, cx - half, fy - 16 + row, 2, WOOD_SHADE);
        fill_square(renderer, INK, cx - half - 1, fy - 16 + row, 1);
        fill_square(renderer, INK, cx + half, fy - 16 + row, 1);
    }
    for (int k = 0; k < 2; k++) {                                                            /* two iron hoops */
        const int y = fy - 13 + k * 8;
        fill_row(renderer, cx - 7, y, 14, IRON);
        fill_row(renderer, cx + 1, y, 6, IRON_LIT);
    }
    fill_row(renderer, cx - 5, fy - 17, 11, SNOW);                                           /* a cap of snow on the lid */
    fill_row(renderer, cx - 3, fy - 18, 7, SNOW);
    fill_row(renderer, cx - 8, fy - 1, 16, SNOW);
}

#define PANE_TOP   0x8a4a18     /* the glass of the lantern, lit from inside like the mine's lamps: dull amber at the top... */
#define PANE_LOW   0xd2781e     /* ...hot orange at the bottom */

/* The lantern: an iron cap with a peak, six panes of flame-lit glass between two bars, a base with a point to it. Its flame sits at (cx, cy + 1); it spans cy - 8 .. cy + 4. */
static void lantern(SDL_Renderer *renderer, int cx, int cy)
{
    fill_row(renderer, cx - 2, cy - 8, 4, IRON_LIT);                                         /* the cap: a peak... */
    fill_row(renderer, cx - 4, cy - 7, 8, IRON);                                             /* ...a brim, lit on the left... */
    fill_row(renderer, cx - 4, cy - 7, 4, IRON_LIT);
    fill_row(renderer, cx - 4, cy - 6, 8, IRON_DARK);                                        /* ...and its shadow on the glass */
    for (int row = -5; row <= 1; row++) {
        fill_row(renderer, cx - 3, cy + row, 6, row < -2 ? PANE_TOP : PANE_LOW);             /* the panes: amber above, hot below */
        fill_square(renderer, IRON_DARK, cx - 4, cy + row, 1);                               /* the bars */
        fill_square(renderer, IRON, cx + 3, cy + row, 1);
        fill_square(renderer, WARM_DEEP, cx - 3, cy + row, 1);                               /* the flame catching the bars' inner edges */
        fill_square(renderer, WARM_DEEP, cx + 2, cy + row, 1);
    }
    fill_row(renderer, cx - 4, cy + 2, 8, IRON);                                             /* the base */
    fill_row(renderer, cx - 3, cy + 3, 6, IRON_DARK);
    fill_row(renderer, cx - 1, cy + 4, 2, IRON);
}

/* A lamp post of the camp: a wrought-iron post on a stone footing with a scroll brace and an arm, from whose end hangs a lantern like the mine's lamps (the flame is theirs, draw_mine_lamps.h), lit by the same flame light
 * (draw_flame_light.h: rim, body and heart in eight steps, a cross of light, embers); snow lies on the arm, the cap and the footing. */
static void paint_lamp(SDL_Renderer *renderer, const SpriteSheet *sheet, int cx, int fy, float time)
{
    const int lx = cx + 10;                                                                  /* the lantern hangs here... */
    const int ly = fy - 27;                                                                  /* ...its middle, so the cage spans fy-35 .. fy-24 */
    box(renderer, cx - 4, fy - 4, 9, 4, SNOW_DEEP);                                          /* the footing: stone, with a drift on it */
    box(renderer, cx - 3, fy - 5, 7, 1, SNOW_SHADE);
    box(renderer, cx - 4, fy - 4, 2, 4, IRON_DARK);
    box(renderer, cx - 1, fy - 42, 3, 38, IRON);                                             /* the post, lit on its right */
    box(renderer, cx + 1, fy - 42, 1, 38, IRON_LIT);
    box(renderer, cx - 2, fy - 14, 5, 2, IRON_DARK);                                         /* two collars */
    box(renderer, cx - 2, fy - 30, 5, 2, IRON_DARK);
    fill_square(renderer, IRON_LIT, cx + 1, fy - 14, 2);
    fill_square(renderer, IRON_LIT, cx + 1, fy - 30, 2);
    box(renderer, cx - 1, fy - 44, 3, 2, IRON_DARK);                                         /* the finial */
    fill_square(renderer, IRON_LIT, cx, fy - 45, 1);
    box(renderer, cx + 2, fy - 41, lx - cx - 1, 2, IRON);                                    /* the arm, out over the lantern */
    box(renderer, cx + 2, fy - 41, lx - cx - 1, 1, IRON_LIT);
    for (int k = 0; k < 6; k++) {                                                            /* the scroll brace: a diagonal from post to arm, ending in a curl */
        fill_square(renderer, IRON, cx + 2 + k, fy - 33 - k, 1);
        fill_square(renderer, IRON_LIT, cx + 2 + k, fy - 34 - k, 1);
    }
    fill_square(renderer, IRON, cx + 4, fy - 32, 2);
    fill_square(renderer, IRON_DARK, cx + 3, fy - 31, 1);
    fill_row(renderer, cx + 3, fy - 42, lx - cx - 2, SNOW);                                  /* snow lying on the arm */
    box(renderer, lx, fy - 39, 1, 3, IRON_DARK);                                             /* the chain, down to the lantern's cap */
    const FlameLight light = { lx, ly, FLAME_LAMP, 1.25f, time, (float)cx * 0.37f, -1, 0.45f, 3 };
    const float flicker = flame_flicker(time, light.seed);
    flame_light_under(renderer, &sheet->lighting, &light);
    lantern(renderer, lx, ly);
    mine_lamp_paint_flame(renderer, lx, ly + 1, flicker, time);
    fill_row(renderer, lx - 2, ly - 9, 4, SNOW);                                             /* a cap of snow on the lantern, lying on its peak */
    fill_row(renderer, lx - 1, ly - 10, 2, SNOW);
    flame_light_over(renderer, &sheet->lighting, &light);
}

void draw_falls_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    if (!game->falls.present) {
        return;
    }
    for (int i = 0; i < MAX_FALLS_PROPS; i++) {
        const FallsProp *prop = &game->falls.props.items[i];
        if (!prop->active) {
            continue;
        }
        const int cx = origin_x + to_pixel(prop->x);
        if (cx < -FALLS_PROP_REACH_X || cx > view_w + FALLS_PROP_REACH_X) {
            continue;
        }
        const int fy = to_pixel(prop->floor_y);
        switch (prop->kind) {
        case FPROP_HUT:
            paint_hut(renderer, cx, fy, time);
            break;
        case FPROP_RACK:
            paint_rack(renderer, cx, fy, time);
            break;
        case FPROP_CRATES:
            paint_crates(renderer, cx, fy);
            break;
        case FPROP_BARREL:
            paint_barrel(renderer, cx, fy);
            break;
        case FPROP_LAMP:
        default:
            paint_lamp(renderer, sheet, cx, fy, time);
            break;
        }
    }
}
