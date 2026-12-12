/*
 * draw_presses.[ch] - The Elf Workshop's stamping presses (see draw_presses.h).
 */
#include "render/draw_presses.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/lighting.h"

#define OUTLINE    0x1e1008
#define IRON_DEEP  0x1a1822
#define IRON_DARK  0x2a2634
#define IRON       0x42394e
#define IRON_LIT   0x645874
#define IRON_HI    0x8e82a0
#define STEEL      0xd8dce8
#define STEEL_DARK 0x8a8aa0
#define HAZARD     0xf0c030
#define HAZARD_DARK 0x2a2230
#define LAMP_OFF   0x6a2020
#define LAMP_ON    0xff4a3a

static void paint_plate(SDL_Renderer *renderer, int x, int y)
{
    const int w = (int)PRESS_WIDTH;
    const int h = (int)PRESS_PLATE_HEIGHT;
    for (int py = 0; py < h; py++) {
        for (int px = 0; px < w; px++) {
            uint32_t rgb = py < 2 ? IRON_HI : (py < 4 ? IRON_LIT : IRON);
            if (py >= h - 4) {
                rgb = ((px + py) / 3) % 2 == 0 ? HAZARD : HAZARD_DARK;     /* the hazard stripes of the face */
            }
            if (py == h - 1 || px == 0 || px == w - 1) {
                rgb = OUTLINE;
            } else if (px < 2 && py < h - 4) {
                rgb = IRON_DARK;
            }
            fill_square(renderer, rgb, x + px, y + py, 1);
        }
    }
    for (int px = 4; px < w - 3; px += 8) {                             /* rivets */
        fill_square(renderer, IRON_HI, x + px, y + 5, 1);
        fill_square(renderer, IRON_DEEP, x + px + 1, y + 6, 1);
    }
}

void draw_presses(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_PRESSES; i++) {
        const Press *press = &game->workshop.presses.items[i];
        if (!press->active) {
            continue;
        }
        const int cx = origin_x + to_pixel(press->base.x);
        if (cx < -24 || cx > view_w + 24) {
            continue;
        }
        const PressState state = press_state(press);
        const int shudder = state == PRESS_WARNING ? ((int)(time * 28.0f) & 1 ? 1 : -1) : 0;
        const Rect plate = press_plate_rect(press);
        const int plate_y = to_pixel(plate.y);
        for (int py = 18; py < plate_y; py++) {                         /* the ram: steel, lit on the right */
            fill_square(renderer, OUTLINE, cx - 4 + shudder, py, 1);
            fill_square(renderer, STEEL_DARK, cx - 3 + shudder, py, 2);
            fill_square(renderer, STEEL, cx - 1 + shudder, py, 2);
            fill_square(renderer, OUTLINE, cx + 3 + shudder, py, 1);
        }
        for (int py = 0; py < 19; py++) {                               /* the hydraulic cylinder under the roof: a banded iron drum, brass rings, a lamp */
            fill_row(renderer, cx - 11, py, 22, OUTLINE);
            const bool ring = py == 4 || py == 5 || py == 13 || py == 14;
            fill_row(renderer, cx - 10, py, 20, ring ? 0xd9a22e : (py < 3 ? IRON_HI : (py < 11 ? IRON_LIT : IRON)));
            fill_square(renderer, ring ? 0xf6d062 : IRON_HI, cx + 7, py, 2);
            fill_square(renderer, IRON_DARK, cx - 10, py, 3);
        }
        fill_row(renderer, cx - 12, 18, 24, OUTLINE);
        const bool lit = state == PRESS_WARNING && ((int)(time * 10.0f) & 1);
        fill_square(renderer, lit ? LAMP_ON : LAMP_OFF, cx - 2, 8, 4);
        if (lit) {
            lighting_glow(renderer, &sheet->lighting, GLOW_EVIL_EYE, cx, 10, 150);
        }
        paint_plate(renderer, cx - (int)(PRESS_WIDTH / 2.0f) + shudder, plate_y);
        if (state == PRESS_SLAMMED) {                                   /* where it hits: a bright line and the sparks along the floor */
            const int floor_y = to_pixel(press->base.y);
            fill_row(renderer, cx - 16, floor_y - 1, 32, 0xfff2a8);
            for (int k = -3; k <= 3; k += 2) {
                fill_square(renderer, 0xffc040, cx + k * 5, floor_y - 3 - (k & 1), 1);
            }
        }
    }
}
