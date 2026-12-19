/*
 * draw_slide_obstacles.[ch] - What is in the way (see draw_slide_obstacles.h).
 */
#include "render/draw_slide_obstacles.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_slide_util.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/sprite_slide.h"

#define PIECE_GRAVITY 520.0f            /* px/s^2 on what flies off */

static SpriteId sprite_for(const SlideObstacle *ob)
{
    switch ((SlideObstacleKind)ob->kind) {
    case OBSTACLE_STONE:
        return sprite_slide_stone(ob->variant);
    case OBSTACLE_ROCK:
        return sprite_slide_rock(ob->variant, ob->h);
    case OBSTACLE_ICE:
        return sprite_slide_ice(ob->variant);
    case OBSTACLE_SNOWMAN:
    default:
        return sprite_slide_snowman(ob->variant, ob->hat);
    }
}

/* The screen y of the ground at world x. */
static int ground_sy(const SlideCourse *course, float x, const SlideView *view)
{
    return to_pixel(slide_ground_y(course, x)) + view->oy;
}

void draw_slide_obstacles(SDL_Renderer *renderer, const SpriteSheet *sheet, const SlideCourse *course, const SlideView *view)
{
    const float left = (float)(-view->ox - 48);
    const float right = (float)(view->w - view->ox + 48);
    for (int i = slide_first_obstacle_from(course, left); i < course->obstacle_count; i++) {
        const SlideObstacle *ob = &course->obstacles[i];
        if (ob->x > right) {
            break;
        }
        if (ob->state != OBSTACLE_STANDING) {
            continue;
        }
        const SpriteId id = sprite_for(ob);
        const SDL_Rect *r = &sheet->rects[id];
        /* The foot row is on the ground at the downhill corner; the uphill side sinks into the snow (drawn over by the run). */
        const int gy = ground_sy(course, ob->x + (float)(ob->kind == OBSTACLE_ROCK ? SLIDE_ROCK_BODY_W : r->w) / 5.0f, view);
        draw_sprite(renderer, sheet, id, to_pixel(ob->x) + view->ox - r->w / 2, gy - (r->h - 1 - SLIDE_FOOT), ob->kind == OBSTACLE_SNOWMAN || (ob->variant & 4) != 0);   /* a snowman faces the sledge coming down at it */
    }
}

/* ---- What flies off ------------------------------------------------------------------------------------ */

/* One piece: launched from (x, y) at `speed` along the angle, falling under gravity; `age` s since. */
typedef struct Piece {
    float x, y;
    float vx, vy;
} Piece;

static Piece piece(float x, float y, float angle, float speed)
{
    return (Piece){ x, y, cosf(angle) * speed, sinf(angle) * speed };
}

static void at(const Piece *p, float age, int *sx, int *sy)
{
    *sx = to_pixel(p->x + p->vx * age);
    *sy = to_pixel(p->y + p->vy * age + 0.5f * PIECE_GRAVITY * age * age);
}

static void draw_ice_break(SDL_Renderer *renderer, const SlideObstacle *ob, float x, float y, const SlideView *view)
{
    const float age = ob->age;
    if (age < 0.07f) {
        slide_rect_add(renderer, 0xcfeeff, 230, to_pixel(x) + view->ox - 9, to_pixel(y) + view->oy - 9, 18, 18);
    }
    for (int i = 0; i < 9; i++) {
        const uint32_t h = hash2(i, (int)ob->x, 0x1ce0u);
        const Piece p = piece(x, y, -3.14159f * (0.1f + 0.8f * (float)(h % 100u) / 100.0f), 60.0f + (float)((h >> 8) % 80u));
        int sx, sy;
        at(&p, age, &sx, &sy);
        const int size = age < 0.5f ? 3 - (int)(i % 2) : 1 + (int)(i % 2);
        const uint32_t rgb = (i % 3) == 0 ? 0xeaf9ff : (i % 3) == 1 ? 0x8fd2fa : 0x4a9be0;
        slide_rect(renderer, rgb, sx + view->ox, sy + view->oy, size, size);
        if (((int)(age * 24.0f) + i) % 4 == 0) {
            slide_rect_add(renderer, 0xffffff, 220, sx + view->ox - 1, sy + view->oy, 3, 1);       /* a glint on a tumbling shard */
        }
    }
}

static void draw_snowman_burst(SDL_Renderer *renderer, const SlideObstacle *ob, float x, float y, const SlideView *view)
{
    const float age = ob->age;
    const int cx = to_pixel(x) + view->ox;
    const int cy = to_pixel(y) + view->oy;
    if (age < 0.16f) {                                                   /* the flash: a coral-white star, bright against the snow */
        const int r = 7 + (int)(age * 110.0f);
        for (int k = 0; k < 8; k++) {
            const float a = 0.3926991f * (float)k * 2.0f;
            const int len = r + (k % 2 == 0 ? 6 : 0);
            slide_line(renderer, k % 2 == 0 ? 0xffffff : 0xffb27a, cx, cy, cx + (int)(cosf(a) * (float)len), cy + (int)(sinf(a) * (float)len), 2);
        }
        slide_rect(renderer, 0xfff6d8, cx - 4, cy - 4, 8, 8);
    }
    for (int i = 0; i < 8; i++) {                                         /* a ring of dust that swells and thins, shaded so it shows on snow */
        const float a = 6.2831853f * (float)i / 8.0f + 0.3f;
        const float d = 6.0f + age * 52.0f;
        const int size = 5 + (int)(age * 8.0f);
        const int alpha = clampi(235 - (int)(age * 220.0f), 0, 235);
        const int px = cx + (int)(cosf(a) * d) - size / 2;
        const int py = cy + (int)(sinf(a) * d * 0.7f) - size / 2 - (int)(age * 10.0f);
        slide_rect_alpha(renderer, 0x7f93d8, alpha / 2, px, py + 1, size, size);
        slide_rect_alpha(renderer, i % 2 ? 0xdde7fb : 0xffffff, alpha, px, py, size, size);
    }
    for (int i = 0; i < 14; i++) {                                        /* snow in lumps, outlined in blue so they read on the slope */
        const uint32_t h = hash2(i, (int)ob->x, 0x5a0du);
        const Piece p = piece(x, y, -3.14159f * (0.05f + 0.9f * (float)(h % 100u) / 100.0f), 70.0f + (float)((h >> 8) % 110u));
        int sx, sy;
        at(&p, age, &sx, &sy);
        const int size = age < 0.45f ? 4 : 3;
        slide_rect(renderer, 0x7a8fd6, sx + view->ox + 1, sy + view->oy + 1, size, size);          /* a lump: white, lit on its upper right, its shadow under it */
        slide_rect(renderer, 0xffffff, sx + view->ox, sy + view->oy, size, size);
        slide_rect(renderer, 0xb4c4ee, sx + view->ox, sy + view->oy + size - 1, size - 1, 1);
    }
    for (int i = 0; i < 6; i++) {                                         /* coal: small, dark, quick */
        const uint32_t h = hash2(i, (int)ob->x, 0xc0a1u);
        const Piece p = piece(x, y, -3.14159f * (0.1f + 0.8f * (float)(h % 100u) / 100.0f), 80.0f + (float)((h >> 8) % 90u));
        int sx, sy;
        at(&p, age, &sx, &sy);
        slide_rect(renderer, 0x1d1a26, sx + view->ox, sy + view->oy, 3, 3);
        slide_rect(renderer, 0x5b5a72, sx + view->ox, sy + view->oy, 1, 1);
    }
    {                                                                     /* the carrot: farthest, end over end */
        const Piece p = piece(x + 3.0f, y - 2.0f, -0.9f, 150.0f);
        int sx, sy;
        at(&p, age, &sx, &sy);
        const bool flat = ((int)(age * 14.0f) % 2) == 0;
        slide_rect(renderer, 0x1b2440, sx + view->ox - 1, sy + view->oy - 1, flat ? 8 : 5, flat ? 5 : 8);
        slide_rect(renderer, 0xff8a2a, sx + view->ox, sy + view->oy, flat ? 6 : 3, flat ? 3 : 6);
        slide_rect(renderer, 0xc2561a, sx + view->ox + (flat ? 4 : 0), sy + view->oy + (flat ? 1 : 4), 2, 2);
    }
    {                                                                     /* the scarf, fluttering down */
        const Piece p = piece(x, y - 6.0f, -2.2f, 70.0f);
        int sx, sy;
        at(&p, age * 0.8f, &sx, &sy);
        const int wave = (int)(2.0f * sinf(age * 18.0f));
        const uint32_t rgb = ob->variant % 3 == 0 ? 0xd8322e : ob->variant % 3 == 1 ? 0x2fa8a0 : 0xf2b02e;
        slide_rect(renderer, rgb, sx + view->ox, sy + view->oy + wave, 7, 2);
    }
    if (ob->hat != 0) {                                                   /* the hat tumbles high */
        const Piece p = piece(x, y - 10.0f, -1.7f, 160.0f);
        int sx, sy;
        at(&p, age, &sx, &sy);
        const bool tipped = ((int)(age * 10.0f) % 2) == 0;
        const uint32_t rgb = ob->hat == 1 ? 0x2a2536 : 0xd8322e;
        slide_rect(renderer, rgb, sx + view->ox, sy + view->oy, tipped ? 7 : 5, tipped ? 4 : 6);
        slide_rect(renderer, ob->hat == 1 ? 0xb8323a : 0xffd25c, sx + view->ox + 1, sy + view->oy + 1, 2, 1);
    }
}

void draw_slide_breaks(SDL_Renderer *renderer, const SlideCourse *course, const SlideView *view)
{
    const float left = (float)(-view->ox - 80);
    const float right = (float)(view->w - view->ox + 80);
    for (int i = slide_first_obstacle_from(course, left); i < course->obstacle_count; i++) {
        const SlideObstacle *ob = &course->obstacles[i];
        if (ob->x > right) {
            break;
        }
        if (ob->state != OBSTACLE_BROKEN || ob->age > SLIDE_BREAK_SHOW) {
            continue;
        }
        const float y = slide_ground_y(course, ob->x) - ob->h * 0.5f;
        if (ob->kind == OBSTACLE_ICE) {
            draw_ice_break(renderer, ob, ob->x, y, view);
        } else if (ob->kind == OBSTACLE_SNOWMAN) {
            draw_snowman_burst(renderer, ob, ob->x, y, view);
        }
    }
}
