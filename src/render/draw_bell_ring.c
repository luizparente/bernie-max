/*
 * draw_bell_ring.[ch] - The Winter Staff's ring and the calm bubble (see draw_bell_ring.h).
 */
#include "render/draw_bell_ring.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "render/paint.h"

#define SILVER_LIT 0xf6faff
#define SILVER     0xc8d2ec
#define TEAL       0x62f0e0
#define DEEP_TEAL  0x2f9aa6

void draw_bell_ring(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time)
{
    const BellRing *ring = &game->bell_ring;
    if (!bell_ring_striking(ring)) {
        return;
    }
    const float progress = bell_ring_progress(ring);
    const int ox = origin_x + to_pixel(ring->origin.x);
    const int oy = to_pixel(ring->origin.y);
    const int fronts = ring->charged ? 4 : 3;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
    for (int front = 0; front < fronts; front++) {
        const float r = ring->radius - (float)front * (ring->charged ? 7.0f : 5.0f);
        if (r < 2.0f) {
            continue;
        }
        const float half = fmaxf(BELL_ARC_MIN_PX, r * BELL_ARC_RISE);
        const int steps = (int)(half * 2.0f) + 6;
        for (int k = 0; k <= steps; k++) {
            const float a = ((float)k / (float)steps - 0.5f) * 3.14159265f;           /* -90 .. +90 degrees */
            const int px = ox + ring->dir * (int)floorf(r * cosf(a) + 0.5f);
            const int py = oy + (int)floorf(half * sinf(a) * (front == 0 ? 1.0f : 0.92f) + 0.5f);
            const int level = dither_level((1.0f - progress) * (1.0f - (float)front / (float)(fronts + 1)) * 4.0f, px, py);
            if (level <= 0) {
                continue;
            }
            const uint32_t rgb = front == 0 ? SILVER_LIT : (front == 1 ? SILVER : (front == 2 ? TEAL : DEEP_TEAL));
            SDL_SetRenderDrawColor(renderer, (Uint8)(rgb_r(rgb) * level / 4), (Uint8)(rgb_g(rgb) * level / 4), (Uint8)(rgb_b(rgb) * level / 4), 255);
            SDL_RenderDrawPoint(renderer, px, py);
            if (front == 0) {
                SDL_RenderDrawPoint(renderer, px - ring->dir, py);                    /* the leading edge is two pixels thick */
            }
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    for (int k = 0; k < 7; k++) {                                                    /* sparkles that ride the front */
        const float a = sinf(time * 9.0f + (float)k * 2.3f) * 1.4f;
        const float r = ring->radius;
        const int px = ox + ring->dir * (int)floorf(r * cosf(a) + 0.5f);
        const int py = oy + (int)floorf(fmaxf(BELL_ARC_MIN_PX, r * BELL_ARC_RISE) * sinf(a) + 0.5f);
        fill_square(renderer, SILVER_LIT, px, py, 1);
        fill_square(renderer, TEAL, px, py - 1, 1);
    }
    lighting_glow(renderer, &sheet->lighting, GLOW_ICE, ox + ring->dir * (int)ring->radius, oy, (int)(140.0f * (1.0f - progress)) + 30);
}

void draw_bell_calm(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    const Wind *wind = &game->pass.wind;
    if (wind->calm_left <= 0.0f) {
        return;
    }
    const int cx = origin_x + to_pixel(wind->calm_x);
    const int cy = to_pixel(wind->calm_y);
    const int radius = (int)wind->calm_radius;
    if (cx + radius < 0 || cx - radius > view_w) {
        return;
    }
    const float fade = clampf(wind->calm_left / 0.5f, 0.0f, 1.0f);                  /* it thins out in its last half second */
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
    for (int dy = -radius; dy <= radius; dy++) {                                      /* a bubble round him: a bright dithered skin with a sparkle running round it, and a faint haze inside */
        for (int dx = -radius; dx <= radius; dx++) {
            const float dist = sqrtf((float)(dx * dx + dy * dy));
            if (dist > (float)radius + 0.5f) {
                continue;
            }
            const float t = dist / (float)radius;
            const float angle = atan2f((float)dy, (float)dx);
            const float skin = t > 0.93f ? (0.9f + 0.5f * sinf(time * 4.0f + angle * 5.0f)) * 2.6f : 0.0f;
            const float haze = t * t * t * 0.55f;
            int level = dither_level(fade * (skin + haze), cx + dx, cy + dy);
            level = level > 3 ? 3 : level;
            if (level > 0) {
                SDL_SetRenderDrawColor(renderer, (Uint8)(60 * level / 3), (Uint8)(190 * level / 3), (Uint8)(210 * level / 3), 255);
                SDL_RenderDrawPoint(renderer, cx + dx, cy + dy);
            }
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
