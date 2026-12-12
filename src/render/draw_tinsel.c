/*
 * draw_tinsel.[ch] - The Elf Workshop's tangled tinsel (see draw_tinsel.h).
 */
#include "render/draw_tinsel.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "render/draw_util.h"
#include "world/tinsel.h"

#define WIRE 0x2a2230

static const uint32_t k_foil[4] = { 0xe0404a, 0x2ee0a0, 0xf6d062, 0xc8d4ec };       /* red, green, gold and silver tinsel */

void draw_tinsel(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    for (int i = 0; i < MAX_TINSELS; i++) {
        const Tinsel *tinsel = &game->workshop.tinsels.items[i];
        const Rect box = tinsel_rect(tinsel);
        const int x0 = origin_x + to_pixel(box.x);
        if (!tinsel->active || x0 > view_w || x0 + (int)box.w < 0) {
            continue;
        }
        const float swing = tinsel->tangled ? 1.0f : 1.0f / (1.0f + tinsel->sway * 3.0f);          /* it dies away once he has gone */
        for (int px = 1; px < (int)box.w - 2; px += 3) {
            const uint32_t h = rng_hash((uint32_t)(tinsel->first_col * 131 + px) * 0x9e3779b1u);
            const int length = (int)box.h - (int)(h % 30u) - 6;
            const uint32_t foil = k_foil[(h >> 8) % 4u];
            for (int py = 0; py < length; py++) {
                const float bend = sinf(time * 2.2f + (float)px * 0.7f + (float)py * 0.11f) * (0.6f + 2.4f * swing) * (float)py / box.h;
                const int x = x0 + px + (int)floorf(bend + 0.5f);
                const bool tinselled = py > 6 && (py + (int)(h >> 16)) % 3 != 2;                      /* bare wire at the top, foil fringes below */
                fill_square(renderer, tinselled ? foil : WIRE, x, py, tinselled ? 2 : 1);                    /* a strand two pixels thick, shaded on its left */
                if (tinselled) {
                    fill_square(renderer, (py + (int)(h >> 4)) % 5 == 0 ? 0xffffff : 0xfff0c8, x + 1, py, 1);       /* ...lit on the right */
                }
            }
            if (((int)floorf(time * 6.0f) + px + (int)(h >> 20)) % 9 == 0) {                          /* a glint */
                fill_square(renderer, 0xffffff, x0 + px, 8 + (int)(h % (unsigned)(length - 10)), 1);
            }
        }
        fill_row(renderer, x0, 0, (int)box.w, WIRE);                                                 /* the wire they hang from, along the roof */
    }
}
