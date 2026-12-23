/*
 * draw_sky_gate.[ch] - The finish of Aurora Ridge (see draw_sky_gate.h).
 */
#include "render/draw_sky_gate.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/draw_layer.h"
#include "render/paint.h"
#include "render/soft_glow.h"

#define CAP_H 12                /* the chequered caps at the top and the foot */
#define CAP_W 14
#define CHEQUER 3

void draw_sky_gate(SDL_Renderer *renderer, const Game *game, int origin_x, float time)
{
    const int x = origin_x + game->goal_col * TILE_SIZE + TILE_SIZE / 2;
    if (x < -CAP_W || x > game->view_w + CAP_W) {
        return;
    }
    /* The light: a column that is brightest down its middle, fading as every glow does (soft_glow.h) and pulsing along it, drawn additively. */
    for (int y = CAP_H; y < SCREEN_H - CAP_H; y++) {
        const float pulse = 0.78f + 0.22f * sinf(time * 3.4f - (float)y * 0.07f);
        for (int dx = -SKY_GATE_HALF_W; dx <= SKY_GATE_HALF_W; dx++) {
            const float edge = 1.0f - (float)abs(dx) / (float)(SKY_GATE_HALF_W + 1);
            const int alpha = soft_glow_alpha(edge, 255.0f * pulse, x + dx, y);
            if (alpha > 0) {
                draw_layer_add(renderer, x + dx, y, 0xf0c860u, alpha);
            }
        }
    }
    /* The caps: a chequered flag's squares, black and white. */
    for (int cap = 0; cap < 2; cap++) {
        const int y0 = cap == 0 ? 0 : SCREEN_H - CAP_H;
        for (int cy = 0; cy < CAP_H / CHEQUER; cy++) {
            for (int cx = 0; cx < (CAP_W + CHEQUER - 1) / CHEQUER; cx++) {
                const bool light = ((cx + cy) & 1) == 0;
                const int w = (cx + 1) * CHEQUER > CAP_W ? CAP_W - cx * CHEQUER : CHEQUER;
                fill_row(renderer, x - CAP_W / 2 + cx * CHEQUER, y0 + cy * CHEQUER, w, light ? 0xf4f4ff : 0x1b1018);
                fill_row(renderer, x - CAP_W / 2 + cx * CHEQUER, y0 + cy * CHEQUER + 1, w, light ? 0xf4f4ff : 0x1b1018);
                fill_row(renderer, x - CAP_W / 2 + cx * CHEQUER, y0 + cy * CHEQUER + 2, w, light ? 0xf4f4ff : 0x1b1018);
            }
        }
    }
}
