/*
 * draw_barrels.[ch] - The Icebound Wreck's rolling cargo (see draw_barrels.h).
 */
#include "render/draw_barrels.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"

#define OUTLINE 0x120c0a
#define WOOD    0x6e5238
#define WOOD_LIT 0xa8865a
#define WOOD_DARK 0x3e2a1e
#define IRON    0x4a4e5a
#define IRON_LIT 0x8a93a6
#define FROST   0xe4f6fc

static void put(SDL_Renderer *renderer, int x, int y, uint32_t rgb)
{
    SDL_SetRenderDrawColor(renderer, (Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, 255);
    SDL_RenderDrawPoint(renderer, x, y);
}

/* A round thing: radius r, rolled by `spin` (its hoops and staves turn), lit from the upper right. */
static void round_thing(SDL_Renderer *renderer, int cx, int cy, int r, float spin, bool ball)
{
    for (int dy = -r; dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            const float d2 = (float)(dx * dx + dy * dy);
            if (d2 > (float)((r + 1) * r)) {
                continue;
            }
            const bool rim = d2 > (float)((r - 1) * r) - 1.0f;
            const float lit = ((float)dx - (float)dy) / (float)(2 * r);
            const float ang = atan2f((float)dy, (float)dx) - spin;
            uint32_t rgb;
            if (ball) {
                rgb = lit > 0.25f ? IRON_LIT : (lit < -0.3f ? 0x2a2e38 : IRON);
            } else {
                const bool hoop = fabsf(sinf(ang * 2.0f)) > 0.86f && d2 > (float)(r * r) * 0.2f;        /* the hoops turn with the barrel */
                const bool stave = fabsf(sinf(ang * 4.0f)) < 0.14f;
                rgb = hoop ? (lit > 0.0f ? IRON_LIT : IRON) : (stave ? WOOD_DARK : (lit > 0.3f ? WOOD_LIT : (lit < -0.35f ? WOOD_DARK : WOOD)));
            }
            put(renderer, cx + dx, cy + dy, rim ? OUTLINE : rgb);
        }
    }
    if (ball) {
        put(renderer, cx + r / 2, cy - r / 2, 0xf4fbff);                          /* a glint of rime */
    }
}

static void crate(SDL_Renderer *renderer, int cx, int cy, float spin)
{
    const float c = cosf(spin);
    const float s = sinf(spin);
    for (int dy = -9; dy <= 9; dy++) {
        for (int dx = -9; dx <= 9; dx++) {
            const float u = (float)dx * c + (float)dy * s;                       /* into the crate's own frame */
            const float v = -(float)dx * s + (float)dy * c;
            if (fabsf(u) > 5.5f || fabsf(v) > 5.5f) {
                continue;
            }
            const bool rim = fabsf(u) > 4.5f || fabsf(v) > 4.5f;
            const bool slat = ((int)floorf(v + 8.0f) % 4) == 3;
            const bool band = fabsf(u) < 0.9f;
            put(renderer, cx + dx, cy + dy, rim ? OUTLINE : (band ? 0xc8b078 : (slat ? WOOD_DARK : (u > 1.5f ? WOOD_LIT : WOOD))));
        }
    }
}

void draw_barrels(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    (void)time;
    if (!game->wreck.present) {
        return;
    }
    for (int i = 0; i < MAX_BARRELS; i++) {
        const Barrel *barrel = &game->wreck.barrels.items[i];
        if (!barrel->active || barrel->state == BARREL_WARNING) {
            continue;
        }
        const int cx = origin_x + to_pixel(barrel->body.pos.x + barrel->body.size.x / 2.0f);
        const int cy = to_pixel(barrel->body.pos.y + barrel->body.size.y / 2.0f);
        if (cx < -BARREL_DRAW_RADIUS - 2 || cx > view_w + BARREL_DRAW_RADIUS + 2) {
            continue;
        }
        if (barrel->state == BARREL_POPPING) {                                   /* staves and splinters fly out and fall */
            const float t = barrel->timer / BARREL_POP_TIME;
            for (int k = 0; k < 7; k++) {
                const float ang = (float)k * 0.9f + 0.4f;
                const int x = cx + (int)(cosf(ang) * (2.0f + t * 10.0f));
                const int y = cy + (int)(sinf(ang) * (2.0f + t * 8.0f) + t * t * 10.0f);
                fill_square(renderer, k % 3 == 0 ? IRON : (k % 2 ? WOOD_LIT : WOOD), x, y, t < 0.6f ? 2 : 1);
            }
            continue;
        }
        if (barrel->kind == BARREL_CRATE) {
            crate(renderer, cx, cy, barrel->spin);
        } else {
            round_thing(renderer, cx, cy, barrel->kind == BARREL_BALL ? 4 : 6, barrel->spin, barrel->kind == BARREL_BALL);
            if (barrel->kind == BARREL_CASK) {
                fill_row(renderer, cx - 2, cy - 6, 4, FROST);
            }
        }
    }
}
