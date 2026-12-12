/*
 * tumble.[ch] - A struck enemy goes off the screen spinning (see tumble.h).
 */
#include "render/tumble.h"

#include "core/tuning.h"

static bool g_active;
static int g_pivot_x;
static int g_pivot_y;
static int g_quarters;

void tumble_begin(int pivot_x, int pivot_y, int quarters)
{
    g_active = true;
    g_pivot_x = pivot_x;
    g_pivot_y = pivot_y;
    g_quarters = quarters & 3;
}

void tumble_end(void)
{
    g_active = false;
}

bool tumble_active(void)
{
    return g_active;
}

SDL_Rect tumble_rect(SDL_Rect rect)
{
    if (!g_active) {
        return rect;
    }
    const int x0 = rect.x - g_pivot_x;                      /* the rectangle's corners from the pivot: a turn clockwise (y down) sends (x, y) to (-y, x) */
    const int y0 = rect.y - g_pivot_y;
    const int x1 = x0 + rect.w;
    const int y1 = y0 + rect.h;
    switch (g_quarters) {
    case 1:
        return (SDL_Rect){ g_pivot_x - y1, g_pivot_y + x0, rect.h, rect.w };
    case 2:
        return (SDL_Rect){ g_pivot_x - x1, g_pivot_y - y1, rect.w, rect.h };
    case 3:
        return (SDL_Rect){ g_pivot_x + y0, g_pivot_y - x1, rect.h, rect.w };
    default:
        return rect;
    }
}

int tumble_quarters(float seconds, float vel_x)
{
    const int quarters = (int)(seconds * FLING_TUMBLE_RATE) % 4;
    return vel_x < 0.0f ? (4 - quarters) % 4 : quarters;
}
