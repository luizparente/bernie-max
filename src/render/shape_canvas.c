/*
 * shape_canvas.[ch] - Where a creature painted from shapes is put together (see shape_canvas.h).
 */
#include "render/shape_canvas.h"

#include <string.h>

#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define SIDE (2 * SHAPE_MAX_RADIUS + 1)

static int g_radius;
static int g_colour[SIDE][SIDE];
static signed char g_depth[SIDE][SIDE];
static signed char g_group[SIDE][SIDE];
static unsigned char g_alpha[SIDE][SIDE];
static bool g_touched_edge;
static int g_pixels;

void shape_begin(int radius)
{
    g_radius = radius > SHAPE_MAX_RADIUS ? SHAPE_MAX_RADIUS : radius;
    const int side = 2 * g_radius + 1;
    for (int y = 0; y < side; y++) {
        for (int x = 0; x < side; x++) {
            g_colour[y][x] = SHAPE_NO_COLOUR;
        }
    }
    g_touched_edge = false;
    g_pixels = 0;
}

void shape_set(int x, int y, int colour, int depth, int group)
{
    if (x < -g_radius || x > g_radius || y < -g_radius || y > g_radius) {
        return;
    }
    g_colour[y + g_radius][x + g_radius] = colour;
    g_depth[y + g_radius][x + g_radius] = (signed char)depth;
    g_group[y + g_radius][x + g_radius] = (signed char)group;
    g_alpha[y + g_radius][x + g_radius] = 255;
}

void shape_fade(int x, int y, int alpha)
{
    if (x < -g_radius || x > g_radius || y < -g_radius || y > g_radius) {
        return;
    }
    g_alpha[y + g_radius][x + g_radius] = (unsigned char)clampi(alpha, 0, 255);
}

void shape_end(SDL_Renderer *renderer, int cx, int cy, uint32_t outline, int rim)
{
    static const int k_dx[4] = { 1, -1, 0, 0 };
    static const int k_dy[4] = { 0, 0, 1, -1 };
    const int side = 2 * g_radius + 1;
    for (int y = 0; y < side; y++) {
        for (int x = 0; x < side; x++) {
            bool ink = false;
            int beside = 0;                                 /* how solid the most solid neighbour is */
            for (int k = 0; k < 4; k++) {
                const int nx = x + k_dx[k];
                const int ny = y + k_dy[k];
                if (nx < 0 || ny < 0 || nx >= side || ny >= side || g_colour[ny][nx] == SHAPE_NO_COLOUR) {
                    continue;
                }
                beside = g_alpha[ny][nx] > beside ? g_alpha[ny][nx] : beside;
                /* Round the whole creature, and wherever a part in front passes over a different part behind it. */
                if (g_colour[y][x] == SHAPE_NO_COLOUR || (g_group[ny][nx] != g_group[y][x] && g_depth[ny][nx] < g_depth[y][x])) {
                    ink = true;
                }
            }
            if (!ink && (g_colour[y][x] == SHAPE_NO_COLOUR || g_colour[y][x] == SHAPE_SEE_THROUGH)) {
                continue;
            }
            uint32_t colour = ink ? outline : (uint32_t)g_colour[y][x];
            if (!ink && rim > 0 && (y == 0 || g_colour[y - 1][x] == SHAPE_NO_COLOUR || g_group[y - 1][x] != g_group[y][x])) {
                colour = rgb_mix(colour, 0xfff4d0, rim);        /* nothing of the same part above it: the top edge catches the light */
            }
            const int alpha = g_colour[y][x] == SHAPE_NO_COLOUR ? beside : g_alpha[y][x];
            if (alpha < 255) {
                blend_pixel(renderer, colour, alpha, cx + x - g_radius, cy + y - g_radius);
            } else {
                fill_square(renderer, colour, cx + x - g_radius, cy + y - g_radius, 1);
            }
            g_pixels++;
            if (x == 0 || y == 0 || x == side - 1 || y == side - 1) {
                g_touched_edge = true;
            }
        }
    }
}

bool shape_touched_edge(void)
{
    return g_touched_edge;
}

int shape_pixel_count(void)
{
    return g_pixels;
}
