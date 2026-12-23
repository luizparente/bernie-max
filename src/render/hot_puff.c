/*
 * hot_puff.[ch] - Layered, dithered steam (see hot_puff.h).
 */
#include "render/hot_puff.h"

#include <math.h>
#include <stddef.h>

#include "render/paint.h"

const HotPuffTones k_hot_steam = { 0xfffaf2, 0xf6e0e0, 0xbcaed0, 232 };
const HotPuffTones k_hot_haze  = { 0xf0d8e4, 0xcab8d6, 0x9c90bc, 170 };
const HotPuffTones k_hot_fog   = { 0xfaecec, 0xe0d0e2, 0xb8acd0, 140 };
const HotPuffTones k_hot_bank  = { 0xf2e0e6, 0xcec0da, 0xa498c0, 112 };
const HotPuffTones k_hot_scald = { 0xfff4e0, 0xf2d0c0, 0xb89cb8, 224 };

void hot_puff(SDL_Renderer *renderer, int cx, int cy, float r, float squash, float density, const HotPuffTones *tones, uint32_t seed)
{
    if (renderer == NULL || tones == NULL || r < 1.0f || density <= 0.0f || squash <= 0.0f) {
        return;
    }
    SDL_BlendMode before = SDL_BLENDMODE_NONE;
    (void)SDL_GetRenderDrawBlendMode(renderer, &before);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    const float phase = (float)(seed % 628u) / 100.0f;
    const int reach = (int)ceilf(r * 1.2f);
    const int tall = (int)ceilf(r * 1.2f * squash);
    for (int dy = -tall; dy <= tall; dy++) {
        for (int dx = -reach; dx <= reach; dx++) {
            const float nx = (float)dx / r, ny = (float)dy / (r * squash);
            const float a = atan2f(ny, nx);
            const float edge = 1.0f + 0.13f * sinf(a * 3.0f + phase) + 0.08f * sinf(a * 7.0f + phase * 2.3f);
            const float d = sqrtf(nx * nx + ny * ny) / edge;
            if (d > 1.0f) {
                continue;
            }
            const int x = cx + dx, y = cy + dy;
            const float grain = ((float)bayer4(x, y) + 0.5f) / 16.0f;
            const float cover = density * (d < 0.5f ? 1.0f : (1.0f - d) * 2.0f);
            if (grain >= cover) {
                continue;
            }
            const float light = (nx - ny) * 0.6f + (grain - 0.5f) * 0.45f;       /* the bands are dithered into each other */
            const uint32_t rgb = light > 0.28f ? tones->lit : (light > -0.30f ? tones->mid : tones->shade);
            SDL_SetRenderDrawColor(renderer, (Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, tones->alpha);
            SDL_RenderDrawPoint(renderer, x, y);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, before);
}
