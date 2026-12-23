/*
 * draw_darkness.c - See draw_darkness.h.
 */
#include "render/draw_darkness.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_layer.h"
#include "render/draw_mine_darkness.h"
#include "render/paint.h"
#include "render/soft_glow.h"

/* The dark where no light reaches: it leaves a faint ghost of the scenery, not a hole. Light fades into it smoothly, as every glow does (soft_glow.h), with no steps to be seen. */
#define DARK_ALPHA 234

static float falloff(float distance, float radius, float core)
{
    const float u = distance / radius;
    if (u <= core) {
        return 1.0f;
    }
    if (u >= 1.0f) {
        return 0.0f;
    }
    const float t = (1.0f - u) / (1.0f - core);
    return t * t * (3.0f - 2.0f * t);
}

float darkness_lit_at(const MineLight *lights, int count, int x, int y)
{
    float best = 0.0f;
    for (int i = 0; i < count; i++) {
        const float dx = (float)x + 0.5f - lights[i].x;
        const float dy = (float)y + 0.5f - lights[i].y;
        if (fabsf(dx) >= lights[i].radius || fabsf(dy) >= lights[i].radius) {
            continue;
        }
        best = maxf(best, falloff(sqrtf(dx * dx + dy * dy), lights[i].radius, lights[i].core) * lights[i].strength);
    }
    return best;
}

void draw_darkness(SDL_Renderer *renderer, const MineLight *lights, int count, int view_w, int depth, uint32_t rgb)
{
    draw_layer_begin(view_w);
    const float deepest = (float)(DARK_ALPHA * depth / 256) / (float)SOFT_GLOW_STEP;
    for (int y = 0; y < SCREEN_H; y++) {
        for (int x = 0; x < view_w; x++) {
            const int alpha = dither_level((1.0f - darkness_lit_at(lights, count, x, y)) * deepest, x, y) * SOFT_GLOW_STEP;
            if (alpha > 0) {
                draw_layer_veil(renderer, x, y, rgb, alpha);
            }
        }
    }
    draw_layer_end(renderer);
}
