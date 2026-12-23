/*
 * draw_glass_sentinels.[ch] - The Glass Sentinels (see draw_glass_sentinels.h).
 */
#include "render/draw_glass_sentinels.h"

#include "core/config.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/lighting.h"
#include "render/sentinel_art.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"
#include "world/tilemap.h"

#define OUTLINE   0x1c1640
#define MID_UP    50            /* the box's middle is this far above the feet */
#define CHEST_UP  52

void draw_glass_sentinel_at(SDL_Renderer *renderer, const GlassSentinel *sentinel, int sx, int sy)
{
    const SDL_Rect box = { sx - SENTINEL_RADIUS, sy - MID_UP - SENTINEL_RADIUS, 2 * SENTINEL_RADIUS + 1, 2 * SENTINEL_RADIUS + 1 };
    if (sentinel->frozen > 0.0f) {
        frost_begin(box.x, box.y, sentinel->frozen, sentinel->walk_distance);
    }
    shape_begin(SENTINEL_RADIUS);
    shape_art_stamp(&art_sentinel[glass_sentinel_frame(sentinel)], k_sentinel_keys, MID_UP, sentinel->facing, -SENTINEL_ART_MID, SENTINEL_ART_H, 0.0f, 0, 0);
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 24);
    if (sentinel->frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, sentinel->frozen, 17u, sentinel->walk_distance);
    }
}

void draw_crack_ripple(SDL_Renderer *renderer, const TileMap *map, int origin_x, int floor_row, int x, int floor_y, int dir, int length)
{
    static const int k_run[24] = { 1, 1, 2, 2, 2, 3, 4, 3, 3, 3, 2, 2, 1, 2, 3, 3, 4, 4, 3, 2, 2, 2, 1, 1 };
    int front = -1;
    for (int i = 0; i < length; i++) {
        const int px = x + dir * i;
        const int col = (px - origin_x) / TILE_SIZE;
        if (px < origin_x || !tilemap_is_solid(map, col, floor_row)) {
            break;                                                  /* the crack stops at the edge of the floor */
        }
        const int dy = k_run[i % 24];
        fill_row(renderer, px, floor_y + dy - 1, 1, 0xffffff);
        fill_row(renderer, px, floor_y + dy, 1, 0x1c1850);
        if (i % 24 > 4 && i % 24 < 10) {
            fill_row(renderer, px, floor_y + dy + 1, 1, 0x3c4890);        /* it gapes here and there */
        }
        if (i % 24 == 7 || i % 24 == 17) {                                /* a short branch running down */
            for (int k = 1; k <= 5; k++) {
                fill_row(renderer, px - dir * (k / 2), floor_y + dy + k, 1, 0x343c80);
            }
        }
        front = px;
    }
    if (front < 0) {
        return;
    }
    /* the front of it: blades of glass thrust up out of the floor, chips thrown over them */
    static const struct { int dx, h, lean; } k_blades[] = { { 0, 18, 1 }, { -7, 12, 0 }, { 6, 9, 2 }, { -13, 7, -1 }, { -20, 4, 0 } };
    for (size_t i = 0; i < sizeof k_blades / sizeof k_blades[0]; i++) {
        const int px = front + dir * k_blades[i].dx;
        for (int r = 0; r < k_blades[i].h; r++) {
            const int half = (k_blades[i].h - r) * 3 / k_blades[i].h;
            const int cx = px + dir * (k_blades[i].lean * r / 8);
            fill_row(renderer, cx - half - 1, floor_y - 1 - r, 2 * half + 3, 0x1c1640);
            fill_row(renderer, cx - half, floor_y - 1 - r, half + 1, 0x8cc0f0);
            fill_row(renderer, cx + 1, floor_y - 1 - r, half, 0xffffff);
        }
        fill_row(renderer, px + dir * (k_blades[i].lean * k_blades[i].h / 8), floor_y - 1 - k_blades[i].h, 1, 0x1c1640);
    }
    static const struct { int dx, up; } k_chips[] = { { -4, 24 }, { 8, 16 }, { -16, 15 }, { 12, 7 }, { 2, 28 } };
    for (size_t i = 0; i < sizeof k_chips / sizeof k_chips[0]; i++) {
        const int cx = front + dir * k_chips[i].dx, cy = floor_y - k_chips[i].up;
        fill_row(renderer, cx - 1, cy - 2, 2, 0x1c1640);
        fill_row(renderer, cx - 2, cy - 1, 4, 0xffffff);
        fill_row(renderer, cx - 1, cy, 4, 0x8cc0f0);
        fill_row(renderer, cx, cy + 1, 2, 0x1c1640);
    }
}

void draw_glass_sentinels(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    for (int i = 0; i < MAX_GLASS_SENTINELS; i++) {
        const GlassSentinel *g = &game->halls.sentinels.items[i];
        if (!g->active) {
            continue;
        }
        const float cx = g->body.pos.x + g->body.size.x / 2.0f, feet = g->body.pos.y + g->body.size.y;
        const int sx = origin_x + to_pixel(cx), sy = to_pixel(feet);
        const int reach = SENTINEL_RADIUS + (int)g->ripple + 2;
        if (sx < -reach || sx > view_w + reach) {
            continue;
        }
        if (g->state != SENTINEL_FLUNG && g->frozen <= 0.0f) {
            const int glow = glass_sentinel_glow(g);
            lighting_glow(renderer, &sheet->lighting, glow >= 2 ? GLOW_GOLD : GLOW_ICE, sx + g->facing * 3, sy - CHEST_UP, 40 + glow * 55);
        }
        if (g->state == SENTINEL_FLUNG) {
            tumble_begin(sx, to_pixel(g->body.pos.y + g->body.size.y / 2.0f), tumble_quarters(g->timer, g->body.vel.x));
        }
        draw_glass_sentinel_at(renderer, g, sx, sy);
        tumble_end();
        if (g->ripple > 0.0f) {
            draw_crack_ripple(renderer, &game->map, origin_x, to_pixel(feet) / TILE_SIZE, sx + g->facing * 14, sy, g->facing, (int)g->ripple);
        }
    }
}
