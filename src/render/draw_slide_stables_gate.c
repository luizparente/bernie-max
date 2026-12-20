/*
 * draw_slide_stables_gate.[ch] - The way into Reindeer Stables (see draw_slide_stables_gate.h).
 */
#include "render/draw_slide_stables_gate.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/draw_slide_util.h"
#include "render/draw_util.h"

#define OUTLINE   0x1c0e0a
#define BARN      0x8a2a22      /* barn red */
#define BARN_LIT  0xc0453a
#define BARN_DARK 0x56181a
#define TIMBER    0x7a5530
#define TIMBER_LT 0xa8743e
#define TIMBER_DK 0x4a3018
#define HAY       0xe0b040
#define HAY_LIT   0xfad870
#define HAY_DARK  0xa87a20
#define AMBER     0xffb84a
#define AMBER_HOT 0xfff0b0
#define SNOW      0xf4faff
#define SNOW_SHADE 0xa8bede
#define IRON      0x8a8a98

#define HALF_W 30               /* the barn front's half width */

static void box(SDL_Renderer *renderer, uint32_t rgb, int x, int y, int w, int h)
{
    slide_rect(renderer, rgb, x, y, w, h);
}

void draw_stables_gate_at(SDL_Renderer *renderer, int sx, int by, float time)
{
    const int left = sx - HALF_W;
    const int wall_top = by - 38;
    /* The gable first (it stands behind the walls): a steep roof of dark shingles under a snow cap, hay-gold boards in the gable. */
    for (int row = 0; row < 18; row++) {
        const int half = HALF_W + 3 - row * 2;
        if (half <= 1) {
            break;
        }
        box(renderer, OUTLINE, sx - half - 1, wall_top - row - 1, 2 * half + 3, 1);
        box(renderer, row % 3 == 2 ? BARN_DARK : BARN, sx - half, wall_top - row, 2 * half + 1, 1);
        box(renderer, BARN_LIT, sx + half - 4, wall_top - row, 4 < half ? 3 : 1, 1);       /* the right edge catches the light */
    }
    for (int row = 0; row < 17; row++) {                                                    /* the snow along the roof's slope */
        const int half = HALF_W + 3 - row * 2;
        if (half <= 3) {
            break;
        }
        box(renderer, row % 2 == 0 ? SNOW : SNOW_SHADE, sx - half, wall_top - row - 1, 3, 1);
        box(renderer, row % 2 == 0 ? SNOW : SNOW_SHADE, sx + half - 2, wall_top - row - 1, 3, 1);
    }
    box(renderer, OUTLINE, left - 2, wall_top - 1, 2 * HALF_W + 5, 40);
    /* The front wall: barn-red boards, a timber frame, an eave of snow. */
    box(renderer, BARN, left, wall_top, 2 * HALF_W + 1, 38);
    for (int x = left; x <= sx + HALF_W; x += 4) {
        box(renderer, BARN_DARK, x, wall_top, 1, 38);                                        /* the board seams */
    }
    box(renderer, BARN_LIT, sx + HALF_W - 3, wall_top, 3, 38);
    box(renderer, TIMBER_DK, left, wall_top, 2 * HALF_W + 1, 2);
    box(renderer, SNOW, left - 1, wall_top - 2, 2 * HALF_W + 3, 2);
    box(renderer, SNOW_SHADE, left - 1, wall_top, 2 * HALF_W + 3, 1);
    /* The great doors, ajar: a bright slit of lantern light between two leaves with a timber X on each. */
    const int door_h = 30;
    const int door_top = by - door_h;
    const int gap = 3 + (int)(1.5f * sinf(time * 1.7f) + 1.5f);
    box(renderer, OUTLINE, sx - 17, door_top - 1, 35, door_h + 1);
    box(renderer, AMBER, sx - gap, door_top, 2 * gap + 1, door_h);
    box(renderer, AMBER_HOT, sx - gap / 2, door_top, gap + 1, door_h);
    for (int leaf = 0; leaf < 2; leaf++) {
        const int x0 = leaf == 0 ? sx - 16 : sx + gap + 1;
        const int w = leaf == 0 ? 16 - gap : 16 - gap;
        box(renderer, TIMBER, x0, door_top, w, door_h);
        box(renderer, TIMBER_LT, leaf == 0 ? x0 : x0 + w - 2, door_top, 2, door_h);
        box(renderer, TIMBER_DK, leaf == 0 ? x0 + w - 2 : x0, door_top, 2, door_h);
        slide_line(renderer, TIMBER_DK, x0 + 1, door_top + 2, x0 + w - 2, door_top + door_h - 3, 1);
        slide_line(renderer, TIMBER_DK, x0 + w - 2, door_top + 2, x0 + 1, door_top + door_h - 3, 1);
        box(renderer, IRON, leaf == 0 ? x0 + w - 4 : x0 + 2, door_top + door_h / 2 - 1, 2, 4);      /* a handle */
    }
    slide_rect_add(renderer, AMBER, 70, sx - 22, by - 8, 45, 8);                             /* the light spilling over the snow at the doors' foot */
    /* The gable's loft hatch, hay showing, braced with timber. */
    box(renderer, OUTLINE, sx - 8, wall_top - 15, 17, 11);
    box(renderer, HAY, sx - 7, wall_top - 14, 15, 9);
    box(renderer, HAY_LIT, sx - 7, wall_top - 14, 15, 2);
    box(renderer, HAY_DARK, sx - 7, wall_top - 7, 15, 2);
    slide_line(renderer, TIMBER_DK, sx - 6, wall_top - 13, sx + 6, wall_top - 6, 1);          /* a timber cross-brace on the hatch */
    slide_line(renderer, TIMBER_DK, sx + 6, wall_top - 13, sx - 6, wall_top - 6, 1);
    /* A hanging lantern at the left of the doors, glowing, and a few bales and a sleigh runner's glint in the snow. */
    box(renderer, OUTLINE, left + 4, wall_top + 8, 7, 12);
    box(renderer, IRON, left + 6, wall_top + 8, 3, 2);
    box(renderer, AMBER, left + 5, wall_top + 10, 5, 8);
    box(renderer, AMBER_HOT, left + 6, wall_top + 12, 3, 4);
    slide_rect_add(renderer, AMBER, 60, left + 1, wall_top + 8, 13, 14);
    for (int bale = 0; bale < 2; bale++) {
        const int bx = sx + 20 + bale * 9;
        box(renderer, OUTLINE, bx - 1, by - 11, 10, 12);
        box(renderer, HAY, bx, by - 10, 8, 10);
        box(renderer, HAY_LIT, bx, by - 10, 8, 2);
        box(renderer, HAY_DARK, bx, by - 3, 8, 2);
        box(renderer, TIMBER_DK, bx + 3, by - 10, 1, 10);
    }
    box(renderer, SNOW, left - 1, by - 3, 2 * HALF_W + 3, 3);                                /* the snow banked along the foot */
    box(renderer, SNOW_SHADE, left - 1, by - 1, 2 * HALF_W + 3, 1);
    if (fmodf(time, 3.0f) < 0.25f) {
        slide_rect_add(renderer, 0xffffff, 200, left + 2, by - 5, 3, 1);                      /* a sleigh runner's glint */
    }
}

void draw_slide_stables_gate(SDL_Renderer *renderer, const SlideCourse *course, const SlideView *view, float time)
{
    const float x = course->finish_x + (float)STABLES_GATE_DX;
    const float left = (float)(-view->ox - STABLES_GATE_W);
    const float right = (float)(view->w - view->ox + STABLES_GATE_W);
    if (x > left && x < right) {
        draw_stables_gate_at(renderer, to_pixel(x) + view->ox, to_pixel(slide_ground_y(course, x)) + view->oy + 1, time);
    }
}
