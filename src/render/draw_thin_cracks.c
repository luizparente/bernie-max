/*
 * draw_thin_cracks.[ch] - The cracks in the lake's thin ice (see draw_thin_cracks.h).
 */
#include "render/draw_thin_cracks.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define CRACK_DARK  0x234d8c
#define CRACK_LIT   0xdff6ff
#define CRACK_WATER 0x0f2d5e
#define HAIRLINE    0x86c6ec
#define WELL_BLUE   0x3d9be0
#define WELL_LIGHT  0x9ee2fa
#define FROST       0xf4fdff

#define SLAB_TILES_SOLID_BELOW 2        /* a patch with ground under it is two tiles thick in the picture (the lake's ice), a ledge with air under it one */
#define CRACKS_BASE 3                   /* cracks in a patch, and this many more for every column */
#define CRACK_MAX_LEN 34

/* One crack's plan: where it starts (px from the patch's left edge, px under the surface), which way it runs, how long, and when it opens. */
typedef struct Crack {
    int x;
    int y;
    int dir;                /* -1 or +1: the way it leans, or runs when horizontal */
    bool horizontal;        /* along the slab's middle rather than down from the surface */
    int length;
    float opens;            /* the progress at which it begins */
    uint32_t seed;
} Crack;

static Crack plan_crack(const ThinPatch *patch, int k, int epicenter_px)
{
    const uint32_t h = hash2(patch->col, k, 0xc4acu);
    const int width = patch->cols * TILE_SIZE;
    Crack c;
    c.horizontal = k % 3 == 2;
    c.dir = (h >> 3) % 2u == 0 ? 1 : -1;
    const int reach = width / 2 + 6;
    c.x = clampi(epicenter_px + (int)((h >> 8) % (uint32_t)(2 * reach + 1)) - reach, 2, width - 3);
    c.y = c.horizontal ? 8 + (int)((h >> 16) % 14u) : 0;
    c.length = (c.horizontal ? 14 : 18) + (int)((h >> 20) % 16u);
    /* The nearer the spot that was stepped on, the sooner it opens. */
    const float away = (float)abs(c.x - epicenter_px) / (float)(width > 0 ? width : 1);
    c.opens = 0.03f + 0.42f * away + 0.07f * (float)((h >> 24) % 8u) / 8.0f;
    c.seed = h;
    return c;
}

/* A pixel of a crack at (x, y), px from the patch's origin: its dark core, its lit lip, and wider and wet as the end nears. */
static void put_crack_pixel(SDL_Renderer *renderer, int px, int py, float progress, int dir)
{
    if (progress > 0.82f) {
        fill_square(renderer, CRACK_WATER, px, py, 1);
        fill_square(renderer, CRACK_WATER, px + dir, py, 1);
        fill_square(renderer, CRACK_LIT, px - dir, py, 1);
        fill_square(renderer, CRACK_LIT, px + 2 * dir, py, 1);
        return;
    }
    fill_square(renderer, CRACK_DARK, px, py, 1);
    fill_square(renderer, CRACK_LIT, px + 1, py, 1);
    if (progress > 0.55f) {
        fill_square(renderer, CRACK_DARK, px - 1, py, 1);
    }
}

/* Walks `count` pixels of a crack from its start, forking once or twice (the forks are shorter and open a little later). */
static void walk_crack(SDL_Renderer *renderer, int left_px, int top_px, int slab_px, const Crack *c, int count, float progress, int depth)
{
    int x = c->x;
    int y = c->horizontal ? clampi(c->y, 6, slab_px - 8) : c->y;
    for (int i = 0; i < count && y < slab_px - 1; i++) {
        put_crack_pixel(renderer, left_px + x, top_px + y, progress, c->dir);
        const uint32_t h = hash2(i, (int)c->seed, 0xc4adu);
        if (c->horizontal) {
            x += c->dir;
            y = clampi(y + (h % 6u == 0 ? 1 : (h % 6u == 1 ? -1 : 0)), 6, slab_px - 8);
        } else {
            x += h % 4u == 0 ? c->dir : (h % 9u == 0 ? -c->dir : 0);
            y += h % 4u == 0 ? 0 : 1;
        }
        if (depth < 1 && i == c->length / 2 && count > i + 4 && c->seed % 3u != 0) {
            Crack fork = *c;
            fork.x = x;
            fork.y = y;
            fork.dir = -c->dir;
            fork.horizontal = !c->horizontal;
            fork.length = c->length / 2;
            fork.seed = c->seed + 977u;
            walk_crack(renderer, left_px, top_px, slab_px, &fork, (count - i) * 2 / 3, progress, depth + 1);
        }
    }
}

/* A faint frost on the surface where it was stepped on, a ring of white dither that spreads as the ice is stressed. */
static void draw_frost(SDL_Renderer *renderer, int left_px, int surface_y, int epicenter_px, float progress)
{
    const int radius = 5 + (int)(progress * 22.0f);
    for (int dx = -radius; dx <= radius; dx++) {
        for (int dy = 0; dy < 3; dy++) {
            const float fall = 1.0f - (float)abs(dx) / (float)radius;
            if (dither_level(fall * (1.0f - (float)dy / 3.0f) * 2.4f, left_px + epicenter_px + dx, surface_y + dy) > 0) {
                fill_square(renderer, FROST, left_px + epicenter_px + dx, surface_y + dy, 1);
            }
        }
    }
}

/* Water welling up through the cracks and spreading over the surface in the last stretch: blue with a lit crest, a flicker of its own. */
static void draw_welling(SDL_Renderer *renderer, int left_px, int surface_y, int width_px, float progress, float time)
{
    const float amount = clampf((progress - 0.6f) / 0.4f, 0.0f, 1.0f);
    for (int x = 2; x < width_px - 2; x++) {
        const uint32_t h = hash2(x / 3, 7, 0x3e11u);
        if ((float)(h % 100u) / 100.0f > amount * 0.8f) {
            continue;
        }
        const bool glint = (int)(time * 8.0f + (float)(h % 5u)) % 5 == 0;
        fill_square(renderer, glint ? WELL_LIGHT : WELL_BLUE, left_px + x, surface_y - 1, 1);
        if (amount > 0.5f && h % 3u == 0) {
            fill_square(renderer, WELL_BLUE, left_px + x, surface_y, 1);
        }
    }
}

static void draw_patch(SDL_Renderer *renderer, const ThinPatch *patch, int surface_row, int slab_px, int origin_x, float time)
{
    const float progress = thin_ice_progress(patch);
    const int left_px = origin_x + patch->col * TILE_SIZE;
    const int top_px = surface_row * TILE_SIZE;
    const int width_px = patch->cols * TILE_SIZE;
    if (patch->clock < 0.0f) {                                   /* not stepped on: a hairline or two, hardly there */
        for (int i = 0; i < 2; i++) {
            const uint32_t h = hash2(patch->col, i, 0x9a1cu);
            const int x = 3 + (int)(h % (uint32_t)(width_px - 8));
            for (int j = 0; j < 4; j++) {
                fill_square(renderer, HAIRLINE, left_px + x + (j % 2), top_px + 1 + j, 1);
            }
        }
        return;
    }
    /* The last second: the whole patch shudders a pixel each way. */
    const int shudder = progress > 0.8f ? (int)floorf(1.4f * sinf(time * 55.0f)) : 0;
    const int epicenter_px = (patch->origin_col - patch->col) * TILE_SIZE + TILE_SIZE / 2;
    /* Everything stays inside the slab itself: a crack never runs past its sides or down out of its underside (the user, 2026-12-20: "the cracks go beyond the object itself"). */
    const int lip = slab_px > TILE_SIZE ? 1 : 0;                  /* the lake's ice lets its welling water lie one row over the surface; a ledge has no such lip */
    const SDL_Rect slab = { origin_x + patch->col * TILE_SIZE, top_px - lip, width_px, slab_px + lip };
    SDL_RenderSetClipRect(renderer, &slab);
    draw_frost(renderer, left_px, top_px, epicenter_px, progress);
    const int count = CRACKS_BASE + patch->cols * 2;
    for (int k = 0; k < count; k++) {
        const Crack c = plan_crack(patch, k, epicenter_px);
        const float open = clampf((progress - c.opens) / 0.30f, 0.0f, 1.0f);
        const int shown = (int)(open * (float)c.length);
        if (shown > 0) {
            walk_crack(renderer, left_px + shudder, top_px, slab_px, &c, shown, progress, 0);
        }
    }
    draw_welling(renderer, left_px, top_px, width_px, progress, time);
    SDL_RenderSetClipRect(renderer, NULL);
}

void draw_thin_cracks(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    const ThinIceField *field = &game->thin_ice;
    for (int i = 0; i < field->count; i++) {
        const ThinPatch *patch = &field->items[i];
        const int left = origin_x + patch->col * TILE_SIZE;
        if (patch->broken || left + patch->cols * TILE_SIZE < 0 || left > view_w) {
            continue;
        }
        int row = 0;
        while (row < game->map.rows - 1 && tilemap_get(&game->map, patch->col, row) != TILE_THIN_ICE) {
            row++;
        }
        const int slab_px = (tilemap_is_solid(&game->map, patch->col, row + 1) ? SLAB_TILES_SOLID_BELOW : 1) * TILE_SIZE;
        draw_patch(renderer, patch, row, slab_px, origin_x, time);
    }
}
