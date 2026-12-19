/*
 * draw_slide.[ch] - A whole frame of Glacier Slide (see draw_slide.h).
 */
#include "render/draw_slide.h"

#include <math.h>

#include "core/mathutil.h"
#include "core/rng.h"
#include "render/backdrop_slide.h"
#include "render/draw_particles.h"
#include "render/draw_sledge.h"
#include "render/draw_slide_avalanche.h"
#include "render/draw_slide_front.h"
#include "render/draw_slide_ground.h"
#include "render/draw_slide_obstacles.h"
#include "render/draw_slide_pickups.h"
#include "render/draw_slide_scenery.h"
#include "render/draw_slide_util.h"
#include "render/draw_util.h"

#define SHAKE_FROM_SPEED 14.0f              /* m/s above which the camera begins to shake... */
#define SHAKE_TICK_RATE 30.0f               /* ...a new offset this many times a second */

SlideView slide_view_for(const Game *game, const Fx *fx, int view_w)
{
    const Slide *slide = &game->slide;
    int shake_x = 0;
    int shake_y = 0;
    float strength = clampf((slide->sledge.speed - SHAKE_FROM_SPEED) / 8.0f, 0.0f, 1.0f) * 0.6f;
    if (slide->avalanche_on) {
        strength += 0.4f * slide->avalanche_dust;
    }
    if (slide->sledge.hit_time > 0.0f) {
        strength += 1.0f;
    }
    if (strength > 0.05f) {
        const uint32_t h = rng_hash((uint32_t)(fx->time * SHAKE_TICK_RATE));
        shake_x = (int)lroundf(((float)(h & 7u) / 3.5f - 1.0f) * strength);
        shake_y = (int)lroundf(((float)((h >> 4) & 7u) / 3.5f - 1.0f) * strength);
    }
    return (SlideView){ -to_pixel(slide->camera.x) + shake_x, -to_pixel(slide->camera.y) + shake_y, view_w };
}

static void draw_balls(SDL_Renderer *renderer, const SpriteSheet *sheet, const Slide *slide, const SlideView *view)
{
    for (int i = 0; i < SLIDE_MAX_BALLS; i++) {
        const SlideBall *ball = &slide->balls[i];
        if (!ball->active) {
            continue;
        }
        const float lift = ball->height * SLIDE_PX_PER_M / cosf(slide_ground_angle(slide->course, ball->x));
        const SDL_Rect *r = &sheet->rects[SPRITE_SNOWBALL];
        draw_sprite(renderer, sheet, SPRITE_SNOWBALL, to_pixel(ball->x) + view->ox - r->w / 2,
                    to_pixel(slide_ground_y(slide->course, ball->x) - lift) + view->oy - r->h / 2, false);
    }
}

void draw_slide(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx)
{
    const Slide *slide = &game->slide;
    const SlideCourse *course = slide->course;
    const SlideView view = slide_view_for(game, fx, sheet->view_w);
    const float time = fx->time;

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    backdrop_slide_draw(renderer, &sheet->slide_backdrop, &sheet->lighting, to_pixel(slide->camera.x), time);
    draw_slide_hillside(renderer, course, &view);
    draw_slide_hillside_props(renderer, sheet, course, &view);
    draw_slide_obstacles(renderer, sheet, course, &view);
    draw_slide_ground(renderer, course, &view, time);
    draw_slide_breaks(renderer, course, &view);
    draw_slide_markers(renderer, course, &view, time);
    draw_slide_pickups(renderer, sheet, course, &view, time);
    draw_sledge_shadow(renderer, game, &view, time);
    draw_slide_avalanche(renderer, game, &view, time);
    draw_sledge(renderer, sheet, game, fx, &view, time);
    draw_balls(renderer, sheet, slide, &view);
    draw_particles_over(renderer, sheet, fx, view.ox, view.oy);
    draw_slide_front(renderer, game, &view, time);
    draw_slide_haze(renderer, game, &view);
}
