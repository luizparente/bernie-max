/*
 * draw_crushers.[ch] - Gingerbread Village's Candy Cane Crushers (see draw_crushers.h).
 */
#include "render/draw_crushers.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/tumble.h"

#define CANE_RED       0xe0303a
#define CANE_RED_LIGHT 0xff6b6e
#define CANE_RED_DARK  0x9c1c2e
#define CANE_WHITE     0xfff6ea
#define CANE_WHITE_LO  0xd9c4bd
#define CANE_OUTLINE   0x40101e
#define CANE_EYE       0xffffff
#define CANE_PUPIL     0x2a1018
#define SHOCK_DUST     0xfff0d6
#define SHOCK_PINK     0xffc4e2

#define NONE (-1)

#define SHAFT_HALF     4.0f      /* px: half the shaft's width */
#define SHAFT_TOP      30.0f     /* px above the point where the shaft ends and the crook begins */
#define HOOK_CENTRE_X  4.5f      /* the crook's centre, toward the way it faces */
#define HOOK_OUTER     9.0f
#define HOOK_INNER     5.0f
#define HOOK_DROP      4.0f      /* how far down the far side of the crook runs */

typedef struct Look {
    float sx, sy;       /* squash and stretch: the picture is sampled at x / sx, y / sy */
    int dir;
    float flash;
} Look;

/* Is picture pixel (x, up) inside the cane? (x right, up from the point, the picture faces right.) */
static bool inside(float x, float up)
{
    if (up < 0.0f) {
        return false;
    }
    if (up <= SHAFT_TOP) {
        const float half = up < 6.0f ? 1.5f + (SHAFT_HALF - 1.5f) * up / 6.0f : SHAFT_HALF;     /* the point: tapering over its first six pixels */
        return fabsf(x) <= half;
    }
    const float dx = x - HOOK_CENTRE_X;
    const float dy = up - SHAFT_TOP;
    const float r = hypotf(dx, dy);
    if (dy >= 0.0f && r <= HOOK_OUTER && r >= HOOK_INNER) {
        return true;                                    /* the arc over the top */
    }
    return dx >= HOOK_INNER && dx <= HOOK_OUTER && dy < 0.0f && dy > -HOOK_DROP;          /* the far side, hanging down */
}

static uint32_t mix_white(uint32_t rgb, float t)
{
    const float r = (float)((rgb >> 16) & 0xff);
    const float g = (float)((rgb >> 8) & 0xff);
    const float b = (float)(rgb & 0xff);
    return ((uint32_t)(r + (255.0f - r) * t) << 16) | ((uint32_t)(g + (255.0f - g) * t) << 8) | (uint32_t)(b + (255.0f - b) * t);
}

/* The colour of the cane's pixel (x, up): diagonal stripes, light at the upper right, the face on the shaft. */
static uint32_t body_colour(const Look *look, float x, float up)
{
    /* The face. */
    if (up > 17.0f && up < 26.0f && fabsf(x) < SHAFT_HALF) {
        const bool eye = (x >= 0.0f && x < 2.5f && up > 21.0f && up < 24.5f) || (x > -3.5f && x <= -1.0f && up > 21.0f && up < 24.5f);
        if (eye) {
            const bool pupil = x > (look->dir > 0 ? 0.8f : -2.2f) && x < (look->dir > 0 ? 2.2f : -1.2f) && up < 23.2f;
            return pupil ? CANE_PUPIL : CANE_EYE;
        }
        if (up >= 24.5f && up < 25.6f) {
            return CANE_PUPIL;                           /* a cross brow */
        }
        if (up > 17.5f && up < 19.5f) {
            return ((int)floorf(x + 4.0f) & 1) ? CANE_EYE : CANE_PUPIL;        /* teeth */
        }
    }
    const float stripe = fmodf(x + up + 64.0f, 8.0f);
    const bool red = stripe < 4.0f;
    uint32_t colour = red ? CANE_RED : CANE_WHITE;
    if (x * (float)look->dir > SHAFT_HALF - 2.2f) {
        colour = red ? CANE_RED_LIGHT : CANE_WHITE;                              /* the lit side */
    } else if (x * (float)look->dir < -SHAFT_HALF + 1.6f) {
        colour = red ? CANE_RED_DARK : CANE_WHITE_LO;                            /* the shaded side */
    }
    return colour;
}

void draw_crusher_at(SDL_Renderer *renderer, const Crusher *crusher, int sx, int sy)
{
    const CrusherPose pose = crusher_pose(crusher);
    Look look;
    look.dir = pose.facing;
    look.sx = 1.0f - 0.08f * pose.stretch;                         /* stretched: tall and thin; crouched: short and fat */
    look.sy = 1.0f + (pose.stretch > 0.0f ? 0.12f : 0.18f) * pose.stretch;
    look.flash = pose.flash > 0.0f && ((int)(pose.flash * 14.0f) & 1) ? 0.7f : 0.0f;
    const SDL_Rect box = { sx - CRUSHER_REACH_X, sy - CRUSHER_REACH_UP, 2 * CRUSHER_REACH_X + 1, CRUSHER_REACH_UP + 3 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, (float)sx);
    }
    for (int dy = -CRUSHER_REACH_UP; dy <= 0; dy++) {
        for (int dx = -CRUSHER_REACH_X; dx <= CRUSHER_REACH_X; dx++) {
            const float x = ((float)dx + 0.5f) * (float)look.dir / look.sx;
            const float up = (-(float)dy - 0.5f) / look.sy;
            const bool in = inside(x, up);
            bool edge = false;
            if (!in) {
                const float px = 1.0f / look.sx;
                const float py = 1.0f / look.sy;
                edge = inside(x - px, up) || inside(x + px, up) || inside(x, up - py) || inside(x, up + py);
            }
            if (!in && !edge) {
                continue;
            }
            uint32_t colour = in ? body_colour(&look, x, up) : CANE_OUTLINE;
            if (look.flash > 0.0f) {
                colour = mix_white(colour, look.flash);
            }
            fill_square(renderer, colour, sx + dx, sy + dy, 1);
        }
    }
    frost_end();
    if (pose.frozen > 0.0f) {
        draw_frozen(renderer, box, pose.frozen, (uint32_t)sx, (float)sy);
    }
}

/* A shockwave: a low arc of dust that leans the way it runs and thins out towards the end of its range. */
static void draw_shock(SDL_Renderer *renderer, const Shockwave *shock, int sx, int sy)
{
    const float life = 1.0f - shock->travelled / CRUSHER_SHOCK_RANGE_PX;
    const int height = 2 + (int)(5.0f * life);
    for (int i = 0; i < height; i++) {
        const int lean = (height - 1 - i) / 2;
        const int x = sx - shock->dir * lean;
        const uint32_t grain = rng_hash((uint32_t)(sx * 31 + i * 17));
        if ((float)(grain % 100u) > 40.0f + 60.0f * life) {
            continue;                                   /* it breaks up as it fades */
        }
        fill_square(renderer, i % 2 == 0 ? SHOCK_DUST : SHOCK_PINK, x, sy - 1 - i, 1);
        fill_square(renderer, SHOCK_DUST, x + shock->dir, sy - 1 - i, 1);
    }
}

void draw_crushers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_CRUSHERS; i++) {
        const Crusher *crusher = &game->crushers.items[i];
        const int sx = origin_x + to_pixel(crusher->body.pos.x + crusher->body.size.x / 2.0f);
        if (crusher->active && sx > -CRUSHER_REACH_X - 2 && sx < view_w + CRUSHER_REACH_X + 2) {
            if (crusher->state == CRUSHER_FLUNG) {                   /* thrown away: spinning end over end about its middle, like a penguin */
                tumble_begin(sx, to_pixel(crusher->body.pos.y + crusher->body.size.y / 2.0f), tumble_quarters(crusher->timer, crusher->body.vel.x));
            }
            draw_crusher_at(renderer, crusher, sx, to_pixel(crusher->body.pos.y + crusher->body.size.y));
            tumble_end();
        }
    }
    for (int i = 0; i < MAX_SHOCKWAVES; i++) {
        const Shockwave *shock = &game->crushers.shocks[i];
        const int sx = origin_x + to_pixel(shock->x);
        if (shock->active && sx > -8 && sx < view_w + 8) {
            draw_shock(renderer, shock, sx, to_pixel(shock->y));
        }
    }
}
