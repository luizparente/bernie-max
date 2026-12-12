/*
 * draw_warps.[ch] - The Elf Workshop's toy-chute warps (see draw_warps.h).
 */
#include "render/draw_warps.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "world/warp.h"

#define OUTLINE   0x10202a
#define TIN_DEEP  0x1c5a6a
#define TIN_DARK  0x2a8a9c
#define TIN       0x44b8c8
#define TIN_LIT   0x9ae8f0
#define BRASS     0xd9a22e
#define BRASS_LIT 0xf6d062
#define BRASS_LOW 0x8a5e18
#define HOLE      0x0a0610

/* A pipe standing on the floor at `at` (the middle of its foot): two tiles wide, WARP_PIPE_ROWS tall, a flared brass lip, the mouth dark (and warm when it has just been used). */
static void pipe(SDL_Renderer *renderer, const Lighting *lighting, int cx, int foot, float glow, float time)
{
    const int w = WARP_PIPE_COLS * TILE_SIZE;
    const int h = WARP_PIPE_ROWS * TILE_SIZE;
    const int left = cx - w / 2;
    const int top = foot - h;
    for (int py = 0; py < h; py++) {
        for (int px = 0; px < w; px++) {
            const int inset = py < 8 ? 0 : 2;                                           /* the lip (the top 8 rows) is wider than the body */
            if (px < inset || px >= w - inset) {
                continue;
            }
            const int across = px - inset;
            const int span = w - 2 * inset;
            uint32_t rgb = across < 2 ? TIN_DEEP : (across < span / 2 ? TIN_DARK : (across < span - 5 ? TIN : TIN_LIT));
            if (across == 0 || across == span - 1) {
                rgb = OUTLINE;
            }
            if (py < 8) {
                rgb = across < 2 || across >= span - 1 ? OUTLINE : (py < 2 ? BRASS_LIT : (py < 6 ? (across > span - 8 ? BRASS_LIT : BRASS) : BRASS_LOW));
            } else if (py % 8 == 4 && across > 1 && across < span - 1) {
                rgb = across < span / 2 ? TIN_DEEP : TIN_DARK;                           /* a rivet seam */
            }
            fill_square(renderer, rgb, left + px, top + py, 1);
        }
    }
    fill_row(renderer, left + 3, top - 1, w - 6, OUTLINE);
    const uint32_t mouth = glow > 0.0f ? 0xffd890 : HOLE;                                /* the dark mouth */
    fill_row(renderer, left + 4, top + 2, w - 8, OUTLINE);
    fill_row(renderer, left + 4, top + 3, w - 8, mouth);
    fill_row(renderer, left + 6, top + 4, w - 12, glow > 0.0f ? 0xffb050 : OUTLINE);
    lighting_glow(renderer, lighting, GLOW_WARM, cx, top + 2, (int)(10.0f + 40.0f * glow / WARP_GLOW_TIME + 6.0f * sinf(time * 3.0f)));
}

/* The loft's chute: a brass-ringed round grate set flush in its floor. */
static void grate(SDL_Renderer *renderer, const Lighting *lighting, int cx, int floor_y, float glow, float time)
{
    for (int dx = -14; dx <= 14; dx++) {
        const int depth = 3 - (int)floorf(fabsf((float)dx) / 5.0f);
        fill_row(renderer, cx + dx, floor_y - 1, 1, OUTLINE);
        for (int dy = 0; dy < depth; dy++) {
            fill_square(renderer, dy == 0 ? (dx > 6 ? BRASS_LIT : BRASS) : (dx % 4 == 0 ? TIN_DEEP : HOLE), cx + dx, floor_y + dy, 1);
        }
    }
    lighting_glow(renderer, lighting, GLOW_WARM, cx, floor_y, (int)(14.0f + 36.0f * glow / WARP_GLOW_TIME + 5.0f * sinf(time * 2.0f)));
}

void draw_warps(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_WARPS; i++) {
        const Warp *warp = &game->workshop.warps.items[i];
        if (!warp->active) {
            continue;
        }
        const int in_x = origin_x + to_pixel(warp->in.x);
        const int out_x = origin_x + to_pixel(warp->out.x);
        if (warp->secret) {
            if (in_x > -20 && in_x < view_w + 20 && attic_is_open(&game->workshop.attic)) {      /* (it shows once the loft is open) */
                grate(renderer, &sheet->lighting, in_x, to_pixel(warp->in.y), warp->in_glow, time);
            }
        } else if (in_x > -24 && in_x < view_w + 24) {
            pipe(renderer, &sheet->lighting, in_x, to_pixel(warp->in.y), warp->in_glow, time);
        }
        if (out_x > -24 && out_x < view_w + 24) {
            pipe(renderer, &sheet->lighting, out_x, to_pixel(warp->out.y), warp->out_glow, time);
        }
    }
}
