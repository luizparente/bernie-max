/*
 * draw_slide_scenery.[ch] - What stands beside the run (see draw_slide_scenery.h).
 */
#include "render/draw_slide_scenery.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_slide_ground.h"
#include "render/draw_slide_stables_gate.h"
#include "render/draw_slide_util.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/sprite_slide.h"
#include "render/sprites.h"
#include "world/tree.h"

#define POST 0x6b4f3au
#define OUTLINE 0x1b2440u

static const int k_pine_sizes[3] = { 2, 4, 6 };

/* The base of a pine on the hillside: its world x, and the screen y that is `face` of the way up the hillside from the run's line (always inside the snow). */
static int base_y(const SlideCourse *course, const SlideProp *prop, const SlideView *view)
{
    return to_pixel(slide_run_line_y(course, prop->x) - prop->lift * slide_hillside_height(prop->x)) + view->oy;
}

void draw_slide_hillside_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const SlideCourse *course, const SlideView *view)
{
    const float left = (float)(-view->ox - 80);
    const float right = (float)(view->w - view->ox + 80);
    for (int i = 0; i < course->prop_count; i++) {
        const SlideProp *prop = &course->props[i];
        if (prop->kind != PROP_PINE || prop->x < left || prop->x > right) {
            continue;
        }
        const SpriteId id = sprite_tree(k_pine_sizes[prop->size % 3], prop->look % TREE_LOOKS);
        const SDL_Rect *r = &sheet->rects[id];
        draw_sprite(renderer, sheet, id, to_pixel(prop->x) + view->ox - r->w / 2, base_y(course, prop, view) - r->h + 2, (prop->look & 1) != 0);
    }
}

/* ---- Signposts, banners, the finish pole ------------------------------------------------------------------ */

static void draw_signpost(SDL_Renderer *renderer, int sx, int by)
{
    slide_rect(renderer, OUTLINE, sx - 2, by - 22, 4, 23);
    slide_rect(renderer, POST, sx - 1, by - 21, 2, 21);
    slide_rect(renderer, OUTLINE, sx - 11, by - 26, 24, 9);                  /* the board */
    slide_rect(renderer, 0xf2b02e, sx - 10, by - 25, 22, 7);
    slide_rect(renderer, 0xffe08a, sx - 10, by - 25, 22, 2);
    for (int i = 0; i < 6; i++) {                                              /* an arrow that points up and ahead */
        slide_rect(renderer, 0x7a2d18, sx - 6 + i * 2, by - 22 - (i < 3 ? i : 5 - i) / 1, 2, 1);
    }
    slide_rect(renderer, 0x7a2d18, sx + 4, by - 24, 2, 3);
    slide_rect(renderer, 0xf4f9ff, sx - 11, by - 27, 24, 2);                 /* snow on the board */
}

static void draw_banner(SDL_Renderer *renderer, const SlideCourse *course, const SlideRamp *ramp, const SlideView *view, float time)
{
    const int sx = to_pixel(ramp->banner_x) + view->ox;
    const int by = to_pixel(slide_ground_y(course, ramp->banner_x)) + view->oy;
    const int top = by - 46;
    slide_rect(renderer, OUTLINE, sx - 1, top - 2, 4, 49);
    slide_rect(renderer, 0xf4f9ff, sx, top - 1, 2, 47);
    slide_rect(renderer, 0xffd25c, sx - 1, top - 3, 4, 3);                    /* a gold knob on the pole */
    for (int col = 0; col < 34; col++) {                                        /* the cloth waves from the pole */
        const int wave = (int)(2.2f * sinf(time * 5.0f + (float)col * 0.34f) * ((float)col / 34.0f));
        const int x = sx + 2 + col;
        slide_rect(renderer, OUTLINE, x, top + wave - 1, 1, 17);
        slide_rect(renderer, col % 17 < 8 ? 0xff6a54 : 0xe0352b, x, top + wave, 1, 15);
        slide_rect(renderer, 0xffd25c, x, top + wave + 1, 1, 1);
        slide_rect(renderer, 0xffd25c, x, top + wave + 13, 1, 1);
    }
    for (int i = 0; i < 3; i++) {                                              /* three gold chevrons: this way up */
        const int cx = sx + 9 + i * 8;
        const int wave = (int)(2.2f * sinf(time * 5.0f + (float)(cx - sx) * 0.34f) * ((float)(cx - sx) / 34.0f));
        for (int k = 0; k < 4; k++) {
            slide_rect(renderer, 0xffe27a, cx + k, top + wave + 4 + (k < 2 ? k : 3 - k), 1, 2);
        }
    }
    /* The sparkling trail from the banner to the lip: twinkles that run along the ground toward the ramp. */
    const float run = ramp->lip_x - ramp->banner_x;
    for (int i = 0; i < 14; i++) {
        const float t = fmodf((float)i / 14.0f + time * 0.45f, 1.0f);
        const float x = ramp->banner_x + run * t;
        const int tx = to_pixel(x) + view->ox;
        if (tx < -4 || tx > view->w + 4) {
            continue;
        }
        const int ty = to_pixel(slide_ground_y(course, x)) + view->oy - 6 - (int)(3.0f * sinf(time * 6.0f + (float)i));
        const bool cross = ((int)(time * 12.0f) + i) % 3 == 0;
        slide_rect_add(renderer, 0xfff0a0, 200, tx, ty, 1, 1);
        if (cross) {
            slide_rect_add(renderer, 0xfff0a0, 150, tx - 1, ty, 3, 1);
            slide_rect_add(renderer, 0xfff0a0, 150, tx, ty - 1, 1, 3);
        }
    }
}

void draw_slide_finish_pole(SDL_Renderer *renderer, const SlideCourse *course, const SlideView *view, float time)
{
    const int sx = to_pixel(course->finish_x) + view->ox;
    const int by = to_pixel(slide_ground_y(course, course->finish_x)) + view->oy;
    const int top = by - 70;
    slide_rect(renderer, OUTLINE, sx - 3, top - 3, 7, 74);
    for (int y = 0; y < 70; y += 8) {                                            /* a striped pole */
        slide_rect(renderer, (y / 8) % 2 == 0 ? 0xe0352b : 0xfff7f0, sx - 2, top + y, 5, 8);
        slide_rect(renderer, (y / 8) % 2 == 0 ? 0xff6a54 : 0xffffff, sx, top + y, 2, 8);
    }
    slide_rect(renderer, 0xffd25c, sx - 3, top - 6, 7, 4);
    for (int row = 0; row < 3; row++) {                                          /* a chequered flag, waving */
        for (int col = 0; col < 14; col++) {
            const int wave = (int)(2.0f * sinf(time * 6.0f + (float)col * 0.5f) * ((float)col / 14.0f));
            slide_rect(renderer, (row + col / 2) % 2 == 0 ? 0x1b2440 : 0xffffff, sx + 3 + col, top - 2 + row * 4 + wave, 1, 4);
        }
    }
}

void draw_slide_markers(SDL_Renderer *renderer, const SlideCourse *course, const SlideView *view, float time)
{
    const float left = (float)(-view->ox - 80);
    const float right = (float)(view->w - view->ox + 80);
    for (int i = 0; i < course->prop_count; i++) {
        const SlideProp *prop = &course->props[i];
        if (prop->kind == PROP_SIGNPOST && prop->x > left && prop->x < right) {
            draw_signpost(renderer, to_pixel(prop->x) + view->ox, to_pixel(slide_ground_y(course, prop->x)) + view->oy + 1);
        }
    }
    for (int i = 0; i < course->ramp_count; i++) {
        if (course->ramps[i].lip_x > left && course->ramps[i].banner_x < right) {
            draw_banner(renderer, course, &course->ramps[i], view, time);
        }
    }
    if (course->finish_x > left && course->finish_x < right) {
        draw_slide_finish_pole(renderer, course, view, time);
    }
    draw_slide_stables_gate(renderer, course, view, time);                      /* past the pole: the way into Reindeer Stables, the next stage */
}
