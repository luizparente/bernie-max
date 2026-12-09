#include "render/draw_map_aurora.h"

#include <math.h>

#include "render/map_aurora.h"

#define STRIP MAP_AURORA_PERIOD_STEP

typedef struct Layer {
    float speed;                /* px a second along the sky; negative drifts the other way */
    float sway;                 /* the up and down of the strips, px */
    float breathe_hz;
    float breathe_phase;
    int shift_x;                /* where in the picture it starts, px */
    int lift;                   /* how far down it hangs, px */
} Layer;

static const Layer k_layers[2] = {
    { 5.0f, 3.0f, 0.11f, 0.0f, 0, 0 },
    { -3.2f, 4.0f, 0.07f, 2.4f, 211, 7 },
};

void draw_map_aurora(SDL_Renderer *renderer, SDL_Texture *aurora, int view_w, float time)
{
    const int period = map_aurora_period(view_w);
    for (int l = 0; l < 2; l++) {
        const Layer *layer = &k_layers[l];
        /* The brightness comes and goes, never to nothing. */
        const float breath = 0.5f + 0.5f * sinf(6.2831853f * layer->breathe_hz * time + layer->breathe_phase);
        SDL_SetTextureAlphaMod(aurora, (Uint8)(120.0f + 135.0f * breath));
        const int slide = (int)floorf(layer->speed * time) + layer->shift_x;
        for (int x = 0; x < view_w; x += STRIP) {
            const int from = (((x + slide) % period) + period) % period;
            const int sway = (int)lroundf(layer->sway * sinf(0.045f * (float)x + 0.7f * time + (float)l * 1.3f));
            const SDL_Rect src = { from, 0, STRIP, MAP_AURORA_H };
            const SDL_Rect dst = { x, layer->lift + sway, STRIP, MAP_AURORA_H };
            SDL_RenderCopy(renderer, aurora, &src, &dst);
        }
    }
}
