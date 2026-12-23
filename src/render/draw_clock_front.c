/*
 * draw_clock_front.[ch] - The tower's foreground (see draw_clock_front.h).
 */
#include "render/draw_clock_front.h"

#include <math.h>

#include "core/config.h"
#include "core/rng.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define FRONT_PERCENT 124         /* nearer than the floor he walks on: it passes faster */
#define CHAIN_GAP     268
#define MOTES         34
#define DARK          0x0e0814
#define DARK_BODY     0x1c1018
#define DARK_RIM      0x6a4428
#define DARK_GLINT    0xa87840

static int wrap(int v, int m)
{
    return ((v % m) + m) % m;
}

/* A chain from the dark overhead, swaying, a counterweight on it. */
static void chain(SDL_Renderer *renderer, int x, int length, float swing)
{
    int at = x;
    for (int y = 0; y < length; y++) {
        const float u = (float)y / (float)length;
        at = x + (int)lroundf(swing * u * u);
        const bool link = y % 6 < 4;
        fill_square(renderer, DARK, at - (link ? 2 : 0), y, link ? 2 : 1);
        fill_square(renderer, link ? DARK_RIM : DARK_BODY, at + 1, y, 1);
    }
    for (int y = 0; y < 17; y++) {                              /* the weight: a turned bob with a band */
        const int half = y < 2 ? 3 : (y > 14 ? 4 - (y - 14) : 6);
        fill_row(renderer, at - half, length + y, half * 2 + 1, DARK_BODY);
        fill_square(renderer, DARK, at - half, length + y, 1);
        fill_square(renderer, y > 1 && y < 14 ? DARK_RIM : DARK, at + half, length + y, 1);
        if (y == 4 || y == 11) {
            fill_row(renderer, at - half, length + y, half * 2 + 1, DARK_RIM);
            fill_square(renderer, DARK_GLINT, at + half - 1, length + y, 1);
        }
    }
    fill_row(renderer, at - 3, length + 17, 7, DARK);
}

/* A quarter of a great wheel hanging into the top corner at (cx, cy), turned by `turn`. */
static void corner_wheel(SDL_Renderer *renderer, int cx, int cy, int radius, float turn, int view_w)
{
    for (int y = cy - radius; y <= cy + radius; y++) {
        for (int x = cx - radius; x <= cx + radius; x++) {
            if (x < 0 || x >= view_w || y < 0) {
                continue;
            }
            const float dx = (float)(x - cx);
            const float dy = (float)(y - cy);
            const float d = sqrtf(dx * dx + dy * dy);
            const float a = atan2f(dy, dx) - turn;
            const float teeth = a * 14.0f / 6.2831853f;
            const float reach = (float)radius - (teeth - floorf(teeth) < 0.5f ? 0.0f : 6.0f);
            const bool rim = d > (float)radius - 13.0f;
            if (d > reach || (!rim && d > 11.0f && fabsf(sinf(a * 2.5f)) * d > 4.0f)) {
                continue;
            }
            uint32_t rgb = DARK_BODY;
            if (d > reach - 1.5f) {
                rgb = dy - fabsf(dx) * 0.3f > 0.0f ? DARK_GLINT : DARK_RIM;      /* the lamps below catch its lower edge */
            } else if (d > (float)radius - 13.0f && d < (float)radius - 11.5f) {
                rgb = DARK;
            }
            fill_square(renderer, rgb, x, y, 1);
        }
    }
}

static void steam(SDL_Renderer *renderer, int x, int y, float time, int seed)
{
    for (int puff = 0; puff < 4; puff++) {
        const float age = fmodf(time * 0.7f + (float)puff * 0.25f + (float)seed * 0.13f, 1.0f);
        const int r = 2 + (int)(age * 4.0f);
        const int px = x + (int)lroundf(sinf(age * 5.0f + (float)seed) * 3.0f);
        const int py = y - (int)(age * 24.0f);
        const int level = (int)((1.0f - age) * 11.0f);
        for (int dy = -r; dy <= r; dy++) {
            for (int dx = -r; dx <= r; dx++) {
                if (dx * dx + dy * dy <= r * r && bayer4(px + dx, py + dy) < level) {
                    fill_square(renderer, dx - dy > 0 ? 0xf4f0e8 : 0xbcb4c0, px + dx, py + dy, 1);
                }
            }
        }
    }
}

void draw_clock_front(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time)
{
    for (int i = 0; i < MAX_CLOCK_PROPS; i++) {                 /* faint steam from the valves */
        const ClockProp *prop = &game->clocktower.props.items[i];
        const int sx = to_pixel(prop->x) - camera_px;
        if (prop->active && prop->kind == CPROP_VALVE && sx > -20 && sx < view_w + 20) {
            steam(renderer, sx + 9, to_pixel(prop->floor_y) - 14, time, i);
        }
    }
    for (int k = 0; k < MOTES; k++) {                           /* dust in the light */
        const uint32_t h = rng_hash((uint32_t)k * 0x9e3779b1u + 0x77u);
        const int x = wrap((int)(h % 977u) - camera_px * 7 / 10 + (int)(time * (float)((int)(h >> 10) % 5 - 2) * 3.0f), view_w);
        const int y = wrap((int)((h >> 12) % (unsigned)SCREEN_H) + (int)(time * (float)(3 + (h >> 20) % 5u)), SCREEN_H);
        if (((int)floorf(time * 1.5f) + k) % 4 != 0) {
            fill_square(renderer, (h >> 24) & 1u ? 0xfff0c0 : 0xd8a860, x, y, 1);
        }
    }
    const int shift = camera_px * FRONT_PERCENT / 100;
    for (int k = shift / CHAIN_GAP - 1; k * CHAIN_GAP - shift < view_w + CHAIN_GAP; k++) {
        const uint32_t h = rng_hash((uint32_t)(k + 64) * 0x45d9f3bu);
        const int x = k * CHAIN_GAP - shift + (int)(h % 90u);
        const int length = 14 + (int)((h >> 8) % 30u);
        chain(renderer, x, length, sinf(time * 1.3f + (float)(h % 7u)) * 4.0f);
        /* a drop of oil gathering and falling from a fitting, and now and then a spark */
        const float drip = fmodf(time * 0.55f + (float)((h >> 16) % 100u) / 100.0f, 1.0f);
        const int drop_x = x + 120;
        const int drop_y = drip < 0.4f ? 2 : 2 + (int)((drip - 0.4f) * (drip - 0.4f) * 520.0f);
        fill_square(renderer, DARK, drop_x - 2, 0, 5);
        fill_row(renderer, drop_x - 2, 1, 5, DARK_RIM);
        if (drop_y < SCREEN_H - TILE_SIZE * 2) {
            fill_square(renderer, 0x6a3c10, drop_x, drop_y, 2);
            fill_square(renderer, 0xffc860, drop_x + 1, drop_y, 1);
            if (drip >= 0.4f) {
                fill_square(renderer, 0x8a5418, drop_x + 1, drop_y - 2, 1);
            }
        }
        const float fuse = fmodf(time * 0.4f + (float)((h >> 4) % 100u) / 100.0f, 1.0f);
        if (fuse < 0.2f) {
            const float t = fuse / 0.2f;
            for (int s = 0; s < 7; s++) {
                const float a = (float)s * 0.9f + (float)(h % 5u);
                const int px = x + 58 + (int)lroundf(cosf(a) * t * 14.0f);
                const int py = 46 + (int)lroundf(sinf(a) * t * 9.0f + t * t * 18.0f);
                fill_square(renderer, t < 0.3f ? 0xffffff : (t < 0.65f ? 0xffd860 : 0xe86820), px, py, 1);
            }
        }
    }
    corner_wheel(renderer, -6, -8, 40, time * 0.25f, view_w);
    corner_wheel(renderer, view_w + 4, -12, 46, -time * 0.2f, view_w);
}
