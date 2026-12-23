/*
 * draw_halls_doors.[ch] - The throne room's doors (see draw_halls_doors.h).
 */
#include "render/draw_halls_doors.h"

#include <math.h>
#include <stdlib.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/lighting.h"

#define INK       0x1c1640
#define GOLD_HI   0xfff0a0
#define GOLD      0xe6ae32
#define GOLD_DEEP 0x94601a

static int inset(int w, int dy)
{
    const int arch = w / 2;
    if (dy >= arch) {
        return 0;
    }
    const float v = 1.0f - ((float)dy + 0.5f) / (float)arch;
    return (int)lroundf((float)w * 0.5f * (1.0f - sqrtf(1.0f - v * v)));
}

static void doors(SDL_Renderer *renderer, const SpriteSheet *sheet, int cx, int floor_y, int w, int h, float time)
{
    const int top = floor_y - h, half = w / 2;
    lighting_glow(renderer, &sheet->lighting, GLOW_ICE, cx, top + h / 2, 160);
    for (int dy = -7; dy < h; dy++) {                                    /* the arch */
        const int in = inset(w + 14, dy + 7);
        const int y = top + dy;
        for (int dx = -half - 7 + in; dx <= half + 6 - in; dx++) {
            const int bead = (abs(dx) + dy + 64) % 7;
            uint32_t colour = dx > 0 ? (bead == 0 ? GOLD_HI : GOLD) : (bead == 0 ? GOLD : GOLD_DEEP);
            if (dx == -half - 7 + in || dx == half + 6 - in || dy == -7) {
                colour = INK;
            }
            fill_square(renderer, colour, cx + dx, y, 1);
        }
    }
    for (int dy = 0; dy < h; dy++) {                                     /* the two leaves */
        const int in = inset(w, dy);
        const int y = top + dy;
        for (int dx = -half + in; dx < half - in; dx++) {
            const int across = dx < 0 ? dx + half : half - 1 - dx;       /* from the leaf's outer stile */
            uint32_t colour = dx < 0 ? 0x7c90cc : 0xa4b8e8;
            if (across > 6 && across < half - 6 && dy > 14) {
                const int panel = (dy - 14) % 34;
                colour = panel < 28 ? ((dx + dy / 2 + 200) % 23 < 4 ? 0xe4f0ff : (dx < 0 ? 0x5c74bc : 0x7c94d4)) : colour;
                if (panel == 0 || panel == 27 || across == 7 || across == half - 7) {
                    colour = GOLD;
                }
            }
            if (dx == -half + in || dx == half - in - 1 || dx == -1 || dx == 0) {
                colour = INK;
            }
            fill_square(renderer, colour, cx + dx, y, 1);
        }
    }
    const int fy = top + h * 2 / 5;                                      /* the great snowflake split across both */
    for (int arm = 0; arm < 6; arm++) {
        const float a = (float)arm * 1.0472f - 1.5708f;
        for (int r = 0; r <= 17; r++) {
            const int px = cx + (int)lroundf(cosf(a) * (float)r), py = fy + (int)lroundf(sinf(a) * (float)r);
            fill_square(renderer, 0xffffff, px, py, 1);
            fill_square(renderer, 0xbfe8ff, px + 1, py, 1);
            if (r == 9 || r == 14) {
                for (int side = -1; side <= 1; side += 2) {
                    for (int k = 1; k <= (r == 9 ? 6 : 4); k++) {
                        const float b = a + (float)side * 0.8f;
                        fill_square(renderer, 0xffffff, px + (int)lroundf(cosf(b) * (float)k), py + (int)lroundf(sinf(b) * (float)k), 1);
                    }
                }
            }
        }
    }
    fill_row(renderer, cx - 4, fy - 1, 9, GOLD_HI);
    fill_row(renderer, cx - 4, fy, 9, GOLD);
    fill_row(renderer, cx - 4, fy + 1, 9, GOLD_DEEP);
    for (int side = -1; side <= 1; side += 2) {                          /* ring handles */
        const int hx = cx + side * 7, hy = top + h * 2 / 3;
        for (int i = 0; i < 16; i++) {
            const float a = (float)i * 0.3927f;
            fill_square(renderer, i > 8 ? GOLD_HI : GOLD, hx + (int)lroundf(cosf(a) * 3.5f), hy + 3 + (int)lroundf(sinf(a) * 3.5f), 1);
        }
        fill_row(renderer, hx - 2, hy - 1, 5, INK);
        fill_row(renderer, hx - 1, hy, 3, GOLD_HI);
    }
    const int sparkle = (int)(time * 3.0f) % 6;
    const float a = (float)sparkle * 1.0472f - 1.5708f;
    const int px = cx + (int)lroundf(cosf(a) * 17.0f), py = fy + (int)lroundf(sinf(a) * 17.0f);
    for (int i = -3; i <= 3; i++) {
        fill_square(renderer, 0xffffff, px + i, py, 1);
        fill_square(renderer, 0xffffff, px, py + i, 1);
    }
}

void draw_halls_doors(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        const HallsProp *p = &game->halls.props.items[i];
        if (!p->active || p->kind != QPROP_THRONE_DOORS) {
            continue;
        }
        const int cx = origin_x + to_pixel(p->x);
        if (cx > -(int)p->w && cx < view_w + (int)p->w) {
            doors(renderer, sheet, cx, to_pixel(p->y), (int)p->w, (int)p->h, time);
        }
    }
}
