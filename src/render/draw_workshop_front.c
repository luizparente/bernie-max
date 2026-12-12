/*
 * draw_workshop_front.[ch] - The garlands and motes in front of the Elf Workshop (see draw_workshop_front.h).
 */
#include "render/draw_workshop_front.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "presentation/wind_down.h"
#include "render/draw_util.h"
#include "render/lighting.h"

#define GARLAND_SPAN   144          /* px between two hooks */
#define GARLAND_SAG    13
#define GARLAND_PARALLAX_PERCENT 112
#define BULB_GAP       18
#define MOTES          28

static const uint32_t k_bulb[4] = { 0xff4a52, 0xffd24a, 0x2ee0c8, 0x6ae060 };

void draw_workshop_front(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int camera_px, int view_w, float time)
{
    const float wind = workshop_wind(game);
    const int shift = camera_px * GARLAND_PARALLAX_PERCENT / 100;
    const int first = shift / GARLAND_SPAN - 1;
    for (int span = first; span * GARLAND_SPAN - shift < view_w + GARLAND_SPAN; span++) {
        const int x0 = span * GARLAND_SPAN - shift;
        for (int i = 0; i <= GARLAND_SPAN; i++) {                      /* the wire: a catenary between two hooks */
            const float u = (float)i / (float)GARLAND_SPAN;
            fill_square(renderer, 0x0c0a12, x0 + i, 1 + (int)((1.0f - (2.0f * u - 1.0f) * (2.0f * u - 1.0f)) * (float)GARLAND_SAG), 1);
        }
        for (int b = 1; b < GARLAND_SPAN / BULB_GAP; b++) {
            const float u = (float)(b * BULB_GAP) / (float)GARLAND_SPAN;
            const int x = x0 + b * BULB_GAP;
            const int y = 2 + (int)((1.0f - (2.0f * u - 1.0f) * (2.0f * u - 1.0f)) * (float)GARLAND_SAG);
            const uint32_t colour = k_bulb[(unsigned)(b + span) % 4u];
            const bool lit = ((int)floorf(time * 2.0f) + b + span) % 3 != 0 && (float)(rng_hash((uint32_t)(b + span * 31)) % 100u) < wind * 100.0f;      /* they chase, and go out one by one as it winds down */
            fill_square(renderer, lit ? colour : 0x3a2a30, x - 1, y, 3);
            fill_square(renderer, 0x0c0a12, x, y - 1, 1);
            if (lit) {
                fill_square(renderer, 0xffffff, x, y, 1);
                lighting_glow(renderer, &sheet->lighting, GLOW_WARM, x, y + 1, 36);
            }
        }
    }
    /* Dust motes in the lamplight: single warm pixels drifting up and sideways, wrapping round the screen; more of them in the heat of the boiler hall. */
    const int boiler = game->workshop.layout.boiler_first * TILE_SIZE;
    const int heat = boiler > 0 ? clampi(camera_px, 0, boiler) * 100 / boiler : 0;
    const int count = MOTES / 2 + MOTES * heat / 200;
    for (int k = 0; k < count; k++) {
        const uint32_t h = rng_hash((uint32_t)k * 0x9e3779b1u + 0x51u);
        const float fall = -(float)(5 + h % 9u);
        const int x = (int)fmodf((float)(h % 997u) * 0.5f * (float)view_w / 500.0f - (float)camera_px * 0.7f + time * (float)((int)(h >> 10) % 7 - 3) * 3.0f, (float)view_w);
        const int y = (int)fmodf((float)((h >> 12) % (unsigned)SCREEN_H) + time * fall + (float)SCREEN_H * 10.0f, (float)SCREEN_H);
        if (((int)floorf(time * 1.5f) + k) % 4 != 0) {
            fill_square(renderer, (h >> 20) & 1 ? 0xffe0a8 : 0xffc870, ((x % view_w) + view_w) % view_w, y, 1);
        }
    }
}
