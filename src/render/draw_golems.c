/*
 * draw_golems.[ch] - Abandoned Mine's Stone Golems (see draw_golems.h).
 */
#include "render/draw_golems.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/lighting.h"
#include "render/part_shapes.h"
#include "render/shape_canvas.h"
#include "render/shape_tone.h"
#include "render/tumble.h"

#define OUTLINE   0x0a0c12
#define ROCK      0x4f566a
#define ROCK_DARK 0x2f3546
#define ROCK_SHADE 0x3a4053     /* the near arm when it is on the side away from the light */
#define ROCK_DEEP 0x1a1d2b
#define ROCK_LIGHT 0x8a93a8
#define ROCK_HEAD 0x646d82      /* the head is a shade lighter than the body: it must stand out of the chest */
#define MID_UP    16            /* the box's middle is this far above the feet */
#define GOLD_DIM  0x9a7a30
#define GOLD      0xe8c050
#define GOLD_HOT  0xfff2a8

typedef struct Look {
    float glow;
    float raise;
    float stride;
    float flinch;
    int dir;                    /* +1 facing right, -1 left: the shapes turn with it, the light does not (it is from the upper right) */
} Look;

static uint32_t crack_colour(float glow, float k)
{
    const float g = clampf(glow * k, 0.0f, 1.0f);
    return g > 0.8f ? GOLD_HOT : (g > 0.4f ? GOLD : GOLD_DIM);
}

/* The fist's middle for the arm on side `side` (+1 leading, the far arm behind the chest; -1 trailing, the near one in front): hips at rest, overhead winding up, on the floor slamming. */
static void fist_at(const Look *look, int side, float *fx, float *fy)
{
    const float rest_x = side > 0 ? 9.5f : -7.5f;                 /* (the near one hangs clear of the core) */
    const float rest_y = 11.0f;
    if (look->raise >= 0.0f) {
        *fx = rest_x + (3.0f * (float)side + 1.0f - rest_x) * look->raise;
        *fy = rest_y + (31.0f - rest_y) * look->raise;
    } else {
        *fx = rest_x + (9.0f - 1.5f * (float)side - rest_x) * -look->raise;
        *fy = rest_y + (2.2f - rest_y) * -look->raise;
    }
}

/* A form of `base` lit from the upper right of the SCREEN: the shape is in the golem's own frame, so the frame is mirrored about the form's middle when it faces left. */
static uint32_t lit(const Look *look, uint32_t base, float x, float up, float cx, float cy, float rx, float ry)
{
    return part_tone(base, cx + (x - cx) * (float)look->dir, up, cx, cy, rx, ry);
}

static uint32_t lit_rect(const Look *look, uint32_t base, float x, float up, float x0, float up0, float x1, float up1)
{
    const float mid = (x0 + x1) / 2.0f;
    return part_tone_rect(base, mid + (x - mid) * (float)look->dir, up, x0, up0, x1, up1);
}

/* Stone's grain: a chip of lighter rock or a pit of darker, fixed to the place on the golem. */
static uint32_t grain(uint32_t rock, float x, float up)
{
    const uint32_t h = rng_hash((uint32_t)((int)floorf(x * 2.0f) * 73856093) ^ (uint32_t)((int)floorf(up * 2.0f) * 19349663));
    return h % 13u == 0u ? rgb_dim(rock) : (h % 17u == 0u ? rgb_lift(rock) : rock);
}

/* A boulder: lit by its own roundness, with grain, and a crack of gold across it when `vein` is a stroke (ax, ay, bx, by). */
static bool boulder(const Look *look, float x, float up, float cx, float cy, float rx, float ry, uint32_t rock, uint32_t *out)
{
    if (!part_in_ellipse(x, up, cx, cy, rx, ry)) {
        return false;
    }
    *out = grain(lit(look, rock, x, up, cx, cy, rx, ry), x, up);
    return true;
}

/* The golem's arm on side `side`: a shoulder boulder, an upper arm, an elbow, a forearm and a fist of boulder with knuckles; `rock` is its tone (the far arm is darker). */
static bool arm_at(const Look *look, int side, float x, float up, uint32_t rock, uint32_t *out)
{
    float fx;
    float fy;
    fist_at(look, side, &fx, &fy);
    const float sx = 8.4f * (float)side;
    const float sy = 20.6f;
    const float ex = (sx + fx) / 2.0f + 1.0f * (float)side;
    const float ey = (sy + fy) / 2.0f - 0.4f;
    if (part_in_ellipse(x, up, fx, fy, 5.0f, 4.6f) || part_in_ellipse(x, up, fx + 2.4f, fy + 3.6f, 1.5f, 1.3f) || part_in_ellipse(x, up, fx + 0.1f, fy + 4.3f, 1.5f, 1.3f) ||
        part_in_ellipse(x, up, fx - 2.2f, fy + 3.7f, 1.4f, 1.2f)) {
        if (part_near_stroke(x, up, fx - 2.8f, fy + 1.4f, fx + 1.8f, fy - 2.8f, 0.5f) && side < 0) {
            *out = crack_colour(look->glow, 0.9f);                                          /* a crack across the knuckles */
            return true;
        }
        *out = grain(lit(look, rock, x, up, fx, fy, 5.0f, 4.6f), x, up);
        return true;
    }
    if (part_near_stroke(x, up, ex, ey, fx, fy + 1.4f, 3.0f)) {                            /* the forearm */
        const bool band = side < 0 && part_near_stroke(x, up, ex * 0.35f + fx * 0.65f, ey * 0.35f + (fy + 1.4f) * 0.65f, ex * 0.35f + fx * 0.65f + 0.6f, ey * 0.35f + (fy + 1.4f) * 0.65f + 0.3f, 3.3f);
        if (band) {
            *out = crack_colour(look->glow, 0.55f);                                         /* a ring of gold at the wrist */
            return true;
        }
        *out = grain(lit(look, rock, x, up, (ex + fx) / 2.0f, (ey + fy) / 2.0f, 4.0f, 5.0f), x, up);
        return true;
    }
    if (boulder(look, x, up, ex, ey, 3.5f, 3.3f, rock, out)) {                                /* the elbow */
        return true;
    }
    if (part_near_stroke(x, up, sx, sy - 0.8f, ex, ey, 3.3f)) {                           /* the upper arm */
        *out = grain(lit(look, rock, x, up, sx, sy, 5.0f, 6.0f), x, up);
        return true;
    }
    return boulder(look, x, up, sx, sy, 5.0f, 4.4f, rock, out);                           /* the shoulder */
}

/* The colour of the golem at (x, up) in its own frame, x ahead of the middle. */
static int colour_at(const Look *look, float x, float up, int *depth, int *group)
{
    const float sway = look->flinch * -1.6f * (up / 30.0f);                          /* a hit rocks it back */
    const float bx = x - sway;
    uint32_t c;
    *depth = 0;
    *group = 0;
    /* The eyes: two slits of gold light under the brow. */
    if (part_in_rect(bx, up, 0.8f, 23.2f, 2.6f, 24.2f) || part_in_rect(bx, up, 4.0f, 23.2f, 5.8f, 24.2f)) {
        return (int)crack_colour(look->glow, 1.4f);
    }
    *depth = 1;
    *group = 1;
    /* The crown: three shards of rock standing up from the head. */
    if (part_near_stroke(bx, up, -0.2f, 27.0f, -2.2f, 30.4f, 0.9f) || part_near_stroke(bx, up, 2.8f, 27.2f, 2.5f, 32.6f, 1.0f) || part_near_stroke(bx, up, 4.8f, 27.0f, 5.4f, 29.6f, 0.7f) || part_near_stroke(bx, up, 6.4f, 26.6f, 8.8f, 29.4f, 0.9f)) {
        return (int)(up > 29.0f ? rgb_lift(ROCK) : ROCK);
    }
    /* The head: a squat block of rock sunk between the shoulders, a ledge of brow over the eyes, a jutting jaw with a dark mouth. */
    if (part_in_rect(bx, up, -2.0f, 24.6f, 8.0f, 26.2f)) {
        return (int)(up > 25.6f ? rgb_lift(ROCK) : ROCK_DARK);                      /* the brow */
    }
    if (part_in_rect(bx, up, 1.0f, 20.9f, 5.6f, 21.9f)) {
        return (int)(bx > 2.0f && bx < 2.8f ? rgb_lift(ROCK_LIGHT) : ROCK_DEEP);   /* the mouth, a tooth of stone in it */
    }
    if (part_in_rect(bx, up, -0.6f, 20.0f, 7.0f, 27.0f) || part_in_rect(bx, up, -1.4f, 21.4f, 7.8f, 26.0f)) {
        return (int)grain(lit_rect(look, ROCK_HEAD, bx, up, -1.0f, 20.0f, 7.4f, 27.0f), bx, up);
    }
    /* The near arm, the trailing one: over the chest, open at its shoulder where it is part of it. (It faces +x, so the leading arm is the one on the far side of the body.) */
    *depth = 2;
    *group = 2;
    if (arm_at(look, -1, bx, up, look->dir < 0 ? ROCK : ROCK_SHADE, &c)) {     /* (the light is on the screen's right) */
        return (int)c;
    }
    *depth = 3;
    *group = 3;
    /* The chest: a broad trapezoid of stacked slabs (seams between them), and in its middle the core, the weak point, a gold crack in a socket with veins running out of it. */
    const float hw = 5.8f + (up - 9.5f) * 0.37f;
    if (up >= 9.4f && up <= 22.4f && fabsf(bx + 0.4f) <= hw) {
        const float core_x = 0.6f;
        const float core_y = 16.2f;
        if (part_near_stroke(bx, up, core_x, core_y - 2.3f, core_x + 1.5f, core_y + 0.2f, 0.9f) || part_near_stroke(bx, up, core_x + 1.5f, core_y + 0.2f, core_x - 0.2f, core_y + 2.4f, 0.9f) ||
            part_near_stroke(bx, up, core_x - 0.2f, core_y + 2.4f, core_x - 1.6f, core_y - 0.2f, 0.8f) || part_near_stroke(bx, up, core_x - 1.6f, core_y - 0.2f, core_x, core_y - 2.3f, 0.8f)) {
            return (int)(part_in_ellipse(bx, up, core_x, core_y, 0.8f, 1.0f) ? crack_colour(look->glow, 1.7f) : crack_colour(look->glow, 1.2f));      /* a faceted jewel of gold */
        }
        if (part_in_ellipse(bx, up, core_x, core_y, 2.7f, 3.3f)) {
            return (int)ROCK_DEEP;                                                   /* its socket */
        }
        if (part_near_stroke(bx, up, 0.6f, 18.6f, 0.0f, 22.0f, 0.4f) || part_near_stroke(bx, up, -1.6f, 15.0f, -5.8f, 17.4f, 0.4f) || part_near_stroke(bx, up, -5.8f, 17.4f, -6.2f, 20.2f, 0.35f) ||
            part_near_stroke(bx, up, 2.4f, 15.0f, 6.0f, 17.0f, 0.4f) || part_near_stroke(bx, up, 6.0f, 17.0f, 6.8f, 20.0f, 0.35f) || part_near_stroke(bx, up, 0.4f, 13.6f, -0.6f, 10.4f, 0.4f)) {
            return (int)crack_colour(look->glow, 0.85f);
        }
        if ((up > 13.6f && up < 14.4f) || (up > 19.0f && up < 19.8f) || (up > 9.4f && up < 10.2f)) {
            return (int)ROCK_DEEP;                                                   /* the seams between the slabs */
        }
        return (int)grain(lit_rect(look, ROCK, bx, up, -6.4f, 9.4f, 6.2f, 22.4f), bx, up);
    }
    *depth = 4;
    *group = 4;
    if (arm_at(look, 1, bx, up, look->dir > 0 ? ROCK : ROCK_DARK, &c)) {
        return (int)c;                                                               /* the far arm, behind the chest */
    }
    /* The legs: two stout columns, the one that steps lifted, each with a knee of boulder and a wide foot slab. */
    *depth = 5;
    *group = 5;
    for (int leg = 0; leg < 2; leg++) {
        const float x0 = leg == 0 ? -6.6f : 1.8f;
        const float lift = (leg == 0 ? look->stride > 0.3f : look->stride < -0.3f) ? 1.3f : 0.0f;
        const uint32_t rock = leg == 0 ? ROCK_DARK : ROCK;
        if (part_in_rect(bx, up, x0 - 0.7f, lift, x0 + 5.5f, 3.0f + lift)) {
            return (int)grain(lit_rect(look, rock, bx, up, x0 - 0.7f, lift, x0 + 5.5f, 3.0f + lift), bx, up);       /* the foot */
        }
        if (boulder(look, bx, up, x0 + 2.4f, 6.4f + lift, 3.0f, 2.9f, rock, &c)) {
            return (int)(leg == 1 && part_in_rect(bx, up, x0 + 2.0f, 5.8f + lift, x0 + 2.8f, 7.8f + lift) ? crack_colour(look->glow, 0.6f) : c);        /* the knee */
        }
        if (part_in_rect(bx, up, x0, 3.0f + lift, x0 + 4.8f, 10.4f)) {
            return (int)grain(lit_rect(look, rock, bx, up, x0, 3.0f + lift, x0 + 4.8f, 10.4f), bx, up);
        }
    }
    return SHAPE_NO_COLOUR;
}

void draw_golem_at(SDL_Renderer *renderer, const Golem *golem, int sx, int sy)
{
    const GolemPose pose = golem_pose(golem);
    const Look look = { pose.glow, pose.raise, pose.stride, pose.flinch, golem->facing };
    const int dir = golem->facing;
    const SDL_Rect box = { sx - GOLEM_RADIUS, sy - MID_UP - GOLEM_RADIUS, 2 * GOLEM_RADIUS + 1, 2 * GOLEM_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, golem->walk_distance);
    }
    shape_begin(GOLEM_RADIUS);
    for (int iy = -GOLEM_RADIUS; iy <= GOLEM_RADIUS; iy++) {
        for (int ix = -GOLEM_RADIUS; ix <= GOLEM_RADIUS; ix++) {
            const float a = ((float)ix + 0.5f) * (float)dir;
            const float u = (float)(MID_UP - iy) - 0.5f;
            int depth;
            int group;
            const int colour = colour_at(&look, a, u, &depth, &group);
            if (colour != SHAPE_NO_COLOUR) {
                shape_set(ix, iy, colour, depth, group);
                if (group == 2 && part_in_ellipse(a - look.flinch * -1.6f * (u / 30.0f), u, -8.4f, 20.6f, 4.8f, 4.6f)) {
                    shape_joint(ix, iy, group);
                }
            }
        }
    }
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 36);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, 11u, golem->walk_distance);
    }
}

/* The slam's wave: a ridge of dust and rock chips running out along the floor from the fists, thinning as it goes. */
static void draw_shock(SDL_Renderer *renderer, const Golem *golem, int origin_x)
{
    Rect wave;
    if (!golem_shock_rect(golem, &wave)) {
        return;
    }
    const int left = origin_x + to_pixel(wave.x);
    const int floor_y = to_pixel(wave.y + wave.h);
    const int width = to_pixel(wave.w);
    const float life = clampf(golem->timer / GOLEM_SLAM_TIME, 0.0f, 1.0f);
    for (int dx = 0; dx < width; dx += 2) {
        const float edge = fabsf((float)dx - (float)width / 2.0f) / ((float)width / 2.0f);          /* 0 at the fists .. 1 at the wave's front */
        const int h = (int)((1.0f - 0.7f * edge) * (1.0f - life) * 7.0f * (0.6f + 0.4f * (float)(rng_hash((uint32_t)dx * 2654435761u) % 5u) / 4.0f));
        if (h > 0) {
            fill_row(renderer, left + dx, floor_y - h, 2, edge > 0.8f ? 0xe8ecf4 : 0x9aa2b4);
            fill_row(renderer, left + dx, floor_y - h, 1, 0xd0d6e4);
        }
    }
    fill_row(renderer, left, floor_y - 1, width, 0xc8d0e0);                                           /* the ridge itself, lit */
}

void draw_golems(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)time;
    for (int i = 0; i < MAX_GOLEMS; i++) {
        const Golem *golem = &game->mine.golems.items[i];
        if (!golem->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(golem->body.pos.x + golem->body.size.x / 2.0f);
        if (sx < -GOLEM_RADIUS - 2 || sx > view_w + GOLEM_RADIUS + 2) {
            continue;
        }
        const int sy = to_pixel(golem->body.pos.y + golem->body.size.y);
        if (golem->state == GOLEM_FLUNG) {
            tumble_begin(sx, to_pixel(golem->body.pos.y + golem->body.size.y / 2.0f), tumble_quarters(golem->timer, golem->body.vel.x));
        }
        draw_golem_at(renderer, golem, sx, sy);
        tumble_end();
        draw_shock(renderer, golem, origin_x);
        const GolemPose pose = golem_pose(golem);                                  /* the glow of its cracks lights the rock about it */
        lighting_glow(renderer, &sheet->lighting, GLOW_EMBER, sx, sy - 14, (int)(60.0f + 140.0f * pose.glow));
    }
}
