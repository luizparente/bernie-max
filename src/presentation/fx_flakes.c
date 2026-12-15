/*
 * fx_flakes.[ch] - The falling snow: three depths, drifting with a lazy sway.
 */
#include "presentation/fx_flakes.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"

#define FLAKE_WIND_PX_S     7.0f    /* steady drift, left to right */

#define FLAKE_SWAY_PX_S     9.0f    /* peak sideways speed of the lazy wobble */

#define FLAKE_SWAY_RATE     1.1f    /* radians per second */

static const float k_flake_fall[FX_FLAKE_LAYERS] = { 13.0f, 24.0f, 40.0f };

static const float k_flake_parallax[FX_FLAKE_LAYERS] = { 0.10f, 0.35f, 0.80f };

float fx_flake_parallax(int layer)
{
    return k_flake_parallax[layer];
}

int fx_flake_layer_for(int index)
{
    const int slot = index % 6;
    return slot < 3 ? 0 : (slot < 5 ? 1 : 2);
}

void fx_set_storm(Fx *fx, bool storm)
{
    fx->storm = approachf(fx->storm, storm ? 1.0f : 0.0f, FLAKE_STORM_RATE * TICK_DT);
    fx->flake_count = fx->calm_flake_count +
                      (int)((float)(fx->calm_flake_count * (FLAKE_STORM_GAIN - 1)) * fx->storm) +
                      (int)((float)(fx->calm_flake_count * FLAKE_BLIZZARD_EXTRA) * fx->headwind);
}

void fx_set_headwind(Fx *fx, bool blowing, float gust)
{
    fx->headwind = approachf(fx->headwind, blowing ? 1.0f : 0.0f, FLAKE_HEADWIND_RATE * TICK_DT);
    fx->gust = blowing ? clampf(gust, 0.0f, 1.0f) : 0.0f;
}

void update_flakes(Fx *fx)
{
    const float width = (float)fx->view_w;
    const float calm_wind = FLAKE_WIND_PX_S * (1.0f + (FLAKE_STORM_WIND - 1.0f) * fx->storm);
    const float wind = calm_wind * (1.0f - fx->headwind) - (FLAKE_HEADWIND_PX_S + FLAKE_GUST_PX_S * fx->gust) * fx->headwind;
    const float fall = 1.0f + (FLAKE_STORM_FALL - 1.0f) * fx->storm;

    for (int i = 0; i < fx->flake_count; i++) {
        Flake *f = &fx->flakes[i];
        const float sway = sinf(fx->time * FLAKE_SWAY_RATE + f->phase);
        f->x += (wind + sway * FLAKE_SWAY_PX_S) * TICK_DT *
                (0.5f + 0.25f * (float)f->layer);
        f->y += k_flake_fall[f->layer] * fall * TICK_DT;
        if (f->y >= (float)SCREEN_H) {
            f->y -= (float)SCREEN_H;
            f->x = rng_float(&fx->rng, 0.0f, width);
        }
        if (f->x >= width) {
            f->x -= width;
        } else if (f->x < 0.0f) {
            f->x += width;
        }
    }
}
