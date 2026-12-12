/*
 * draw_grunts.[ch] - Gingerbread Village's Gumdrop Grunts (see draw_grunts.h).
 */
#include "render/draw_grunts.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"

#define GRUNT_OUTLINE_K 0.28f       /* the rim is the body colour this dark */
#define GRUNT_HALF_W    7.0f        /* px: half the body's width at rest */
#define GRUNT_BODY_H    12.0f       /* px: the dome's height at rest (the feet add one more) */
#define GRUNT_SHAPE_SHOULDER 0.32f  /* how far up the straight sides run before the dome curves in */

static const uint32_t k_gumdrop[GRUNT_COLOURS] = { 0xe8344c, 0x3fb85c, 0xf5962a, 0x9a58de, 0x3d8fe6 };

static uint32_t tone(uint32_t rgb, float k)
{
    const float r = (float)((rgb >> 16) & 0xff) * k;
    const float g = (float)((rgb >> 8) & 0xff) * k;
    const float b = (float)(rgb & 0xff) * k;
    return ((uint32_t)clampf(r, 0.0f, 255.0f) << 16) | ((uint32_t)clampf(g, 0.0f, 255.0f) << 8) | (uint32_t)clampf(b, 0.0f, 255.0f);
}

static uint32_t mix_white(uint32_t rgb, float t)
{
    const float r = (float)((rgb >> 16) & 0xff);
    const float g = (float)((rgb >> 8) & 0xff);
    const float b = (float)(rgb & 0xff);
    return ((uint32_t)(r + (255.0f - r) * t) << 16) | ((uint32_t)(g + (255.0f - g) * t) << 8) | (uint32_t)(b + (255.0f - b) * t);
}

typedef struct Shape {
    float half_w, height;       /* the body now, squashed or stretched */
    int dir;                    /* +1 faces right */
    float flat;
    float step;                 /* -1..1: which foot is up */
} Shape;

/* Is the picture's pixel (x, up) (x to the right of the middle, up from the floor) inside the body? */
static bool inside(const Shape *s, float x, float up)
{
    if (up < 0.0f || up > s->height) {
        return false;
    }
    const float h = up / s->height;
    const float round = h <= GRUNT_SHAPE_SHOULDER ? 0.9f + 0.1f * (h / GRUNT_SHAPE_SHOULDER)
                                                  : powf(fmaxf(0.0f, 1.0f - powf((h - GRUNT_SHAPE_SHOULDER) / (1.0f - GRUNT_SHAPE_SHOULDER), 2.6f)), 1.0f / 2.6f);
    return fabsf(x) <= s->half_w * round;
}

static uint32_t body_colour(const Shape *s, uint32_t base, float x, float up, int px, int py)
{
    const float h = up / s->height;
    const float lit = (x * (float)s->dir >= 0.0f ? 1.0f : 0.0f) + (h > 0.45f ? 1.0f : 0.0f);       /* light from the upper right (mirrored with it) */
    uint32_t colour = lit >= 2.0f ? tone(base, 1.14f) : (lit >= 1.0f ? base : tone(base, 0.8f));
    if (h < 0.18f) {
        colour = tone(base, 0.66f);                                         /* the underside, in shade */
    }
    /* The jelly's shine: a glossy slip at the upper right of the dome. */
    const float sx = x * (float)s->dir;
    if (h > 0.58f && h < 0.86f && sx > s->half_w * 0.18f && sx < s->half_w * 0.62f && h + sx / s->half_w * 0.12f > 0.74f) {
        colour = mix_white(base, 0.78f);
    }
    /* Sugar crystals dust it: sparse white grains, thicker where the light falls. */
    const uint32_t grain = rng_hash((uint32_t)(px * 73856093) ^ (uint32_t)(py * 19349663));
    if ((grain % 100u) < (lit >= 2.0f ? 10u : 5u)) {
        colour = mix_white(base, 0.62f);
    }
    return colour;
}

static void paint_eyes(SDL_Renderer *renderer, const Shape *s, int sx, int sy, bool wide)
{
    const float eye_up = s->height * 0.52f;
    const int top = sy - (int)(eye_up + 1.5f);
    for (int e = 0; e < 2; e++) {
        const int ex = sx + s->dir * (e == 0 ? 1 : 5) - 1;
        if (s->flat > 0.5f) {
            fill_square(renderer, 0x241018, ex, sy - (int)(s->height * 0.5f), 1);         /* squeezed shut */
            fill_square(renderer, 0x241018, ex + 1, sy - (int)(s->height * 0.5f), 1);
            continue;
        }
        fill_square(renderer, 0xfff8f0, ex, top, 2);                                       /* the white */
        fill_square(renderer, 0x241018, ex + (s->dir > 0 ? 1 : 0), top + (wide ? 0 : 1), 1);       /* the pupil, looking the way it goes */
        fill_square(renderer, 0x241018, ex + (s->dir > 0 ? 0 : 1), top - 1, 1);           /* a cross brow, slanting down to the middle */
    }
    if (s->flat <= 0.5f) {
        fill_square(renderer, 0x241018, sx + s->dir * 2, top + 4, 2);                      /* a frown */
    }
}

void draw_grunt_at(SDL_Renderer *renderer, const Grunt *grunt, int sx, int sy)
{
    const GruntPose pose = grunt_pose(grunt);
    Shape s;
    s.dir = grunt->facing;
    s.flat = pose.flat;
    s.half_w = GRUNT_HALF_W * (1.0f - 0.1f * pose.stretch) * (1.0f + 0.4f * pose.flat);
    s.height = GRUNT_BODY_H * (1.0f + 0.13f * pose.stretch) * (1.0f - 0.72f * pose.flat);
    s.step = sinf(grunt->walk_distance * 3.14159265f / GRUNT_STEP_PX);
    const uint32_t base = k_gumdrop[(unsigned)grunt->colour % (unsigned)GRUNT_COLOURS];
    const uint32_t rim = tone(base, GRUNT_OUTLINE_K);
    const SDL_Rect box = { sx - GRUNT_REACH_X, sy - GRUNT_REACH_UP, 2 * GRUNT_REACH_X + 1, GRUNT_REACH_UP + 3 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, grunt->walk_distance);
    }
    /* Two stubby feet under it, one lifted as it steps. */
    if (grunt->state == GRUNT_WALKING) {
        fill_square(renderer, rim, sx - 5 + (s.step > 0.3f ? 1 : 0) * 0, sy - (s.step > 0.3f ? 1 : 0), 1);
        fill_square(renderer, rim, sx - 4, sy, 3);
        fill_square(renderer, rim, sx + 2, sy - (s.step < -0.3f ? 1 : 0), 3);
    }
    for (int py = -GRUNT_REACH_UP; py <= 1; py++) {
        for (int px = -GRUNT_REACH_X; px <= GRUNT_REACH_X; px++) {
            const float up = (float)(-py) - 0.5f;
            const float x = (float)px;
            if (inside(&s, x, up)) {
                const bool edge = !inside(&s, x - 1.0f, up) || !inside(&s, x + 1.0f, up) || !inside(&s, x, up + 1.0f) || !inside(&s, x, up - 1.0f);
                fill_square(renderer, edge ? rim : body_colour(&s, base, x, up, px, py), sx + px, sy + py, 1);
            }
        }
    }
    paint_eyes(renderer, &s, sx, sy, grunt->state == GRUNT_FLUNG);
    frost_end();
    if (pose.frozen > 0.0f) {
        draw_frozen(renderer, box, pose.frozen, (uint32_t)grunt->colour, grunt->walk_distance);
    }
}

void draw_grunts(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_GRUNTS; i++) {
        const Grunt *grunt = &game->grunts.items[i];
        if (!grunt->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(grunt->body.pos.x + grunt->body.size.x / 2.0f);
        if (sx < -GRUNT_REACH_X - 2 || sx > view_w + GRUNT_REACH_X + 2) {
            continue;
        }
        draw_grunt_at(renderer, grunt, sx, to_pixel(grunt->body.pos.y + grunt->body.size.y));
    }
}
