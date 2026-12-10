/*
 * draw_worms.[ch] - The cave's evil worms: the walkers of the cave, drawn as caterpillars.
 */
#include "core/config.h"
#include "render/draw_frozen.h"
#include "npc/freeze.h"
#include "render/draw_worms.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/draw_penguins.h"
#include "render/draw_shadow.h"
#include "render/draw_util.h"

#define WORM_SEGMENTS 7
#define WORM_LEGS_PX  2             /* how high its body is carried on its little legs, px */

#define WORM_MANDIBLE  0xece4c4
#define WORM_GLINT     0xfff0d0

/* The look of each colour a worm can be: outline, body, light top, dark underside, pale belly ring, eye. */
typedef struct WormPalette {
    uint32_t outline, body, lit, dark, belly, eye;
} WormPalette;

static const WormPalette k_palettes[WORM_COLOUR_COUNT] = {
    [WORM_GREEN]  = { 0x1c2208, 0x6f8a26, 0xa4c43a, 0x445a16, 0xd2e07a, 0xff3a2a },
    [WORM_ORANGE] = { 0x3a1c08, 0xc8661c, 0xf0a040, 0x8a420e, 0xf8d89a, 0xff3a2a },
    [WORM_PURPLE] = { 0x24103a, 0x7a44a8, 0xb07ad8, 0x4c2a70, 0xe0c8f0, 0xff3a2a },
    [WORM_BLUE]   = { 0x0c1e3a, 0x3a74b8, 0x70a8e0, 0x234a7a, 0xbcd8f4, 0xff5a3a },
    [WORM_PINK]   = { 0x3a1024, 0xc8508a, 0xf08cb8, 0x8a2c5c, 0xffd0e4, 0xffe040 },
    [WORM_YELLOW] = { 0x3a3008, 0xc8a820, 0xf0d848, 0x8a7410, 0xfff0a0, 0xc02020 },
};

typedef struct Seg {
    float x, y;     /* the middle, from the middle of its feet; y up is negative */
} Seg;

/*
 * The segments of a worm `h` tall facing right, tail first, in its own pixels (origin: the middle of its feet).
 * `crawl` is the phase of the inchworm hump; `rear` how far the head rears (0..1); `limp` lays it flat; `legs` how
 * high the little legs carry the body off the floor.
 */
static void worm_shape(Seg *seg, float h, float crawl, float rear, bool limp, float legs)
{
    const float r = fmaxf(2.0f, h / 6.0f);
    const float step = r * 1.45f;
    for (int i = 0; i < WORM_SEGMENTS; i++) {
        const float along = (float)i - (float)(WORM_SEGMENTS - 1) / 2.0f;
        float lift = 0.0f;
        if (!limp) {
            const float wave = sinf(crawl - (float)i * 0.95f);
            lift += fmaxf(wave, 0.0f) * r * 0.9f;                   /* the hump running along it */
            const float neck = fmaxf((float)i - 3.0f, 0.0f) / 3.0f;
            lift += neck * neck * (h - 3.0f * r - legs) * rear;     /* the head rears up on its neck */
        }
        seg[i] = (Seg){ along * step, -r - legs - lift };
        if (!limp && i >= 4) {
            seg[i].x -= (float)(i - 3) * r * 0.35f * rear;          /* the neck curls back a little */
        }
    }
}

void draw_worm_segment(SDL_Renderer *renderer, int x, int y, int r, int tone, WormColour colour)
{
    const WormPalette *pal = &k_palettes[colour];
    /* A disc: outline, body, a light top-right and a dark underside. */
    for (int dy = -r - 1; dy <= r + 1; dy++) {
        for (int dx = -r - 1; dx <= r + 1; dx++) {
            const float d = sqrtf((float)(dx * dx + dy * dy));
            if (d > (float)r + 0.9f) {
                continue;
            }
            uint32_t rgb = pal->body;
            if (d > (float)r - 0.1f) {
                rgb = pal->outline;
            } else if (dy > r / 2) {
                rgb = pal->dark;
            } else if (dy < -r / 3 && dx > -r / 2) {
                rgb = pal->lit;
            }
            if (tone == 1 && dx == 0 && d < (float)r - 0.5f && dy > 0) {
                rgb = pal->belly;                                /* a pale ring across every other segment */
            }
            fill_square(renderer, rgb, x + dx, y + dy, 1);
        }
    }
    if (tone == 1) {                                             /* the others carry a tuft of bristles on the back... */
        fill_square(renderer, pal->outline, x, y - r - 1, 1);
        fill_square(renderer, pal->lit, x, y - r - 2, 1);
        fill_square(renderer, pal->outline, x - 1, y - r - 1, 1);
    } else if (r >= 3) {                                         /* ...and a dark spot on the side */
        fill_square(renderer, pal->dark, x - 1, y + 1, 1);
        fill_square(renderer, pal->dark, x, y + 1, 1);
    }
}

/* A pair of little legs under the segment at (x, y), `len` px long, ending in a dark foot. */
static void draw_worm_legs(SDL_Renderer *renderer, int x, int y, int r, int len, WormColour colour)
{
    const WormPalette *pal = &k_palettes[colour];
    for (int side = -1; side <= 1; side += 2) {
        const int lx = x + side * (r / 2 + 1);
        for (int i = 0; i < len; i++) {
            fill_square(renderer, i == len - 1 ? pal->outline : pal->dark, lx, y + r + 1 + i, 1);
        }
    }
}

static void draw_one(SDL_Renderer *renderer, const Penguin *worm, int origin_x)
{
    const Body *body = &worm->body;
    const float h = body->size.y;
    const int r = (int)fmaxf(2.0f, h / 6.0f);
    const bool flying = worm->state == PENGUIN_FLYING;
    const bool limp = worm->state == PENGUIN_DAZED;
    const float crawl = worm->walk_distance * 0.42f;
    const float sway = sinf(worm->walk_distance * 0.05f);
    const float legs = flying || limp ? 0.0f : (float)WORM_LEGS_PX;
    Seg seg[WORM_SEGMENTS];
    worm_shape(seg, h, crawl, flying ? 0.0f : 0.95f + 0.1f * sway, limp || flying, legs);

    const float facing = worm->facing == FACING_LEFT ? -1.0f : 1.0f;
    const float cx = (float)origin_x + (float)to_pixel(body->pos.x + body->size.x / 2.0f);
    const float feet = (float)to_pixel(body->pos.y + body->size.y);
    float angle = 0.0f;
    float pivot_y = 0.0f;
    if (flying) {                                                   /* tumbling end over end */
        angle = worm->timer * (worm->banished ? 20.0f : 13.0f) * (float)worm->thrown_dir;
        pivot_y = -h / 2.0f;
    }
    int px[WORM_SEGMENTS];
    int py[WORM_SEGMENTS];
    for (int i = 0; i < WORM_SEGMENTS; i++) {
        const float lx = seg[i].x * facing;
        const float ly = seg[i].y - pivot_y;
        px[i] = (int)floorf(cx + lx * cosf(angle) - ly * sinf(angle) + 0.5f);
        py[i] = (int)floorf(feet + pivot_y + lx * sinf(angle) + ly * cosf(angle) + 0.5f);
    }
    if (!flying) {                                                  /* the legs, behind the body: only the ones on the floor */
        for (int i = 0; i < WORM_SEGMENTS - 1; i++) {
            const int len = (int)feet - (py[i] + r + 1);
            if (len >= 1 && len <= WORM_LEGS_PX + 1) {
                draw_worm_legs(renderer, px[i], py[i], r, len, worm->colour);
            }
        }
    }
    for (int i = 0; i < WORM_SEGMENTS; i++) {                       /* tail first, so the head is on top */
        draw_worm_segment(renderer, px[i], py[i], r, i & 1, worm->colour);
    }
    const int jaw = flying || limp ? 0 : (int)(1.5f + 1.5f * sinf(worm->walk_distance * 0.2f));
    draw_worm_face(renderer, px[WORM_SEGMENTS - 1], py[WORM_SEGMENTS - 1], r, (int)facing, jaw, limp, worm->colour);
}

void draw_worm_face(SDL_Renderer *renderer, int hx, int hy, int r, int ahead, int jaw, bool dazed, WormColour colour)
{
    const WormPalette *pal = &k_palettes[colour];
    /* Two feelers on the top of the head, ending in a pale bulb. */
    fill_square(renderer, pal->outline, hx + ahead * (r / 2 + 1), hy - r - 1, 1);
    fill_square(renderer, pal->outline, hx + ahead * (r / 2 + 2), hy - r - 2, 1);
    fill_square(renderer, pal->belly, hx + ahead * (r / 2 + 2), hy - r - 3, 1);
    fill_square(renderer, pal->outline, hx - ahead * (r / 2 - 1), hy - r - 1, 1);
    fill_square(renderer, pal->belly, hx - ahead * (r / 2 - 1), hy - r - 2, 1);
    const int ex = hx + ahead * (r / 2) - (ahead > 0 ? 1 : 0);
    if (dazed) {
        fill_square(renderer, pal->outline, hx + ahead * (r / 2) - 1, hy - 1, 1);
        fill_square(renderer, pal->outline, hx + ahead * (r / 2) + 1, hy - 1, 1);
        fill_square(renderer, pal->outline, hx + ahead * (r / 2), hy, 1);
    } else {
        fill_square(renderer, pal->outline, ex, hy - r / 3 - 2, 3);                  /* the scowl */
        fill_square(renderer, pal->eye, ex, hy - r / 3 - 1, 2);
        fill_square(renderer, WORM_GLINT, ex + (ahead > 0 ? 1 : 0), hy - r / 3 - 1, 1);   /* a glint in it */
    }
    fill_square(renderer, WORM_MANDIBLE, hx + ahead * (r + 1) - (ahead > 0 ? 0 : 1), hy + r / 3 - jaw, 2);
    fill_square(renderer, WORM_MANDIBLE, hx + ahead * (r + 1) - (ahead > 0 ? 0 : 1), hy + r / 3 + 1 + jaw, 2);
}

void draw_worms(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx, int origin_x,
                int view_w)
{
    for (int i = 0; i < MAX_PENGUINS; i++) {
        const Penguin *worm = &game->penguins.items[i];
        const Body *body = &worm->body;
        if (!worm->active || worm->species != SPECIES_WORM || origin_x + to_pixel(body->pos.x) > view_w + 40 ||
            origin_x + to_pixel(body->pos.x + body->size.x) < -40) {
            continue;
        }
        draw_shadow_under(renderer, sheet, &game->map, body->pos.x + body->size.x / 2.0f,
                          body->pos.y + body->size.y, origin_x);
        const int ride = worm->state == PENGUIN_FLYING ? 0 : to_pixel(fx_support_lift(fx, &game->map, body_rect(body)));
        lift_begin(renderer, ride, view_w);
        const SDL_Rect box = { origin_x + to_pixel(body->pos.x) - 2, to_pixel(body->pos.y) - 2,
                               to_pixel(body->size.x) + 4, to_pixel(body->size.y) + 3 };
        if (worm->frozen > 0.0f) {
            frost_begin(box.x, box.y, freeze_amount(worm->frozen), (float)game->level_ticks * TICK_DT);
        }
        draw_one(renderer, worm, origin_x);
        frost_end();
        if (worm->state == PENGUIN_DAZED) {
            draw_penguin_daze_stars(renderer, worm, origin_x);
        }
        if (worm->frozen > 0.0f) {
            draw_frozen(renderer, box, freeze_amount(worm->frozen), (uint32_t)i, (float)game->level_ticks * TICK_DT);
        }
        lift_end(renderer, ride);
    }
}
