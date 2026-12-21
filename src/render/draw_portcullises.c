/*
 * draw_portcullises.[ch] - The Snow Fort's portcullises (see draw_portcullises.h).
 */
#include "render/draw_portcullises.h"

#include <math.h>

#include "core/config.h"
#include "core/tuning.h"
#include "render/draw_fort_lever.h"
#include "render/draw_util.h"

#define OUTLINE   0x141830
#define IRON      0x5a6478
#define IRON_LIT  0xaab6cc
#define IRON_DARK 0x343c52
#define WOOD      0x6e4a32
#define WOOD_DARK 0x432d22
#define FROST     0xf4fbff
#define TIPS_PX   9             /* the points of the bars that hang out of the slot in the roof while it is up */

/* The whole gate, `full` px long, hanging so that its feet are `visible` px under the roof's slot at `top`: three iron-shod posts with cross bands and pointed feet. It is CLIPPED at the roof, not cut short:
 * as it rises it slides up into the slot (the user, 2026-12-20: "it should retract back up towards the ceiling"), the bands and the feet travelling with it. */
static void bars(SDL_Renderer *renderer, int x, int top, int full, int visible, int shake)
{
    const int w = TILE_SIZE - 2;
    const int y0 = top + visible - full;                                              /* where the gate's own top is: above the slot while it is up */
    const SDL_Rect clip = { x - 2, top, w + 6, visible + 1 };
    SDL_RenderSetClipRect(renderer, &clip);
    for (int py = 0; py < full; py++) {
        const bool foot = py >= full - 4;
        for (int bar = 0; bar < 3; bar++) {
            const int bx = x + 1 + bar * 5 + shake;
            const int half = foot ? (py - (full - 4)) / 2 : 0;                        /* the feet narrow to a point */
            for (int px = half; px < 3 - half; px++) {
                const uint32_t rgb = px == 0 ? IRON_LIT : (px == 2 ? IRON_DARK : IRON);
                fill_square(renderer, py == full - 1 ? OUTLINE : rgb, bx + px, y0 + py, 1);
            }
        }
        if (py % 22 > 18 && py < full - 6) {
            for (int px = 0; px < w; px++) {
                fill_square(renderer, py % 22 == 19 ? IRON_LIT : (py % 22 == 20 ? WOOD : WOOD_DARK), x + 1 + px + shake, y0 + py, 1);       /* a cross band of timber */
            }
        }
    }
    SDL_RenderSetClipRect(renderer, NULL);
    fill_square(renderer, FROST, x + 1 + shake, top - 1, 2);
}

void draw_portcullises(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    if (!game->fort.present) {
        return;
    }
    for (int i = 0; i < MAX_PORTCULLISES; i++) {
        const Portcullis *gate = &game->fort.gates.items[i];
        if (!gate->active) {
            continue;
        }
        const int x = origin_x + gate->col * TILE_SIZE;
        if (x < -TILE_SIZE * 3 || x > view_w + TILE_SIZE * 3) {
            continue;
        }
        const int top = gate->top_row * TILE_SIZE;
        const int full = gate->rows * TILE_SIZE;
        const float drop = portcullis_drop(gate);
        const int visible = TIPS_PX + (int)lroundf(drop * (float)(full - TIPS_PX));
        const int shake = gate->state == PORTCULLIS_WARNING ? ((int)(time * 30.0f) % 2) * 2 - 1 : 0;      /* it shudders on its chain */
        bars(renderer, x, top, full, visible, shake);
        const Rect lever = portcullis_lever_rect(gate);
        draw_fort_lever(renderer, origin_x + (int)(lever.x + lever.w / 2.0f), gate->top_row * TILE_SIZE + full, gate->held ? 1.0f : 0.0f, time);
    }
}
