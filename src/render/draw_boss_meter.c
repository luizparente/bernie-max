/*
 * draw_boss_meter.c - See draw_boss_meter.h.
 */
#include "render/draw_boss_meter.h"

#include <math.h>

#include "render/draw_util.h"
#include "render/text_small.h"

#define INK 0x0e0a18u
#define PIP_W 8
#define PIP_H 7
#define PIP_STEP 10                 /* from one pip's left edge to the next... */
#define ROUND_GAP 5                 /* ...and this much more between one round's pips and the next's */
#define NAME_Y 8.0f
#define PIPS_Y 14
#define SAY_Y 25.0f
#define BLINK_HZ 3.0f

static void say(SDL_Renderer *renderer, const char *text, float y, int view_w, uint32_t face, uint32_t top)
{
    text_small_draw(renderer, text, floorf(((float)view_w - text_small_width(renderer, text)) / 2.0f), y, INK, face, top);
}

/* One blow still to be landed (lit) or already landed (a dark socket). */
static void pip(SDL_Renderer *renderer, int x, bool lit)
{
    for (int row = -1; row <= PIP_H; row++) {
        const bool rim = row < 0 || row == PIP_H;
        fill_row(renderer, x - (rim ? 0 : 1), PIPS_Y + row, PIP_W + (rim ? 0 : 2), INK);
    }
    for (int row = 0; row < PIP_H; row++) {
        const uint32_t colour = !lit ? 0x3a2c48u : (row < 2 ? 0xc8ff7au : (row < 5 ? 0x6cd83cu : 0x2f8a30u));
        fill_row(renderer, x, PIPS_Y + row, PIP_W, colour);
    }
}

void draw_boss_meter(SDL_Renderer *renderer, const BossMeter *meter, int view_w, float time)
{
    const int total = meter->rounds * meter->per_round;
    const int wide = total * PIP_STEP + (meter->rounds - 1) * ROUND_GAP - (PIP_STEP - PIP_W);
    say(renderer, meter->name, NAME_Y, view_w, 0xe0c8ffu, 0xffffffu);
    for (int i = 0; i < total; i++) {
        pip(renderer, (view_w - wide) / 2 + i * PIP_STEP + i / meter->per_round * ROUND_GAP, i < meter->left);
    }
    if (!meter->open) {
        say(renderer, meter->wait, SAY_Y, view_w, 0xb08ce8u, 0xd8c0ffu);
        return;
    }
    const bool blink = fmodf(time * BLINK_HZ, 1.0f) < 0.65f;
    say(renderer, meter->strike, SAY_Y, view_w, blink ? 0xffd030u : 0xffffffu, 0xfff6c0u);
}
