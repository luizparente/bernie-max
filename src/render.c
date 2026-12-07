#include "render.h"

#include <math.h>

#include "boomerang.h"
#include "candycane.h"
#include "config.h"
#include "debris.h"
#include "hud.h"
#include "mathutil.h"
#include "paint.h"
#include "player.h"
#include "projectile.h"
#include "tilemap.h"

/* How strong (of 255) a floating present's glow is: a hint, not a lamp. */
#define PRESENT_GLOW_STRENGTH 135.0f

/* Ground this many tiles under the snow is as dark as it gets. */
#define GROUND_DEPTH_STEPS 3

/* Rounds a world coordinate to the nearest screen pixel. */
static int to_pixel(float value)
{
    return (int)floorf(value + 0.5f);
}

/*
 * The camera scrolls the world sideways: `origin_x` is the screen x of the
 * map's left edge, i.e. minus the camera's whole-pixel position (positive when
 * a map narrower than the screen sits centred). Everything below draws in world
 * coordinates plus origin_x.
 */
static void draw_sprite(SDL_Renderer *renderer, const SpriteSheet *sheet,
                        SpriteId id, int x, int y, bool flip)
{
    const SDL_Rect *src = &sheet->rects[id];
    const SDL_Rect dst = { x, y, src->w, src->h };
    SDL_RenderCopyEx(renderer, sheet->atlas, src, &dst, 0.0, NULL,
                     flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

static bool is_open(const TileMap *map, int col, int row)
{
    return !tile_type_is_solid(tilemap_get(map, col, row));
}

/* How many ground tiles lie directly above: the deeper, the darker. */
static int ground_depth(const TileMap *map, int col, int row)
{
    int depth = 0;
    while (depth < GROUND_DEPTH_STEPS &&
           tilemap_get(map, col, row - depth - 1) == TILE_GROUND) {
        depth++;
    }
    return depth;
}

static SpriteId tile_sprite(const TileMap *map, int col, int row)
{
    switch (tilemap_get(map, col, row)) {
    case TILE_GROUND: {
        const int look = tile_variant(col, row, GROUND_VARIANTS) * 4 +
                         (is_open(map, col - 1, row) ? TILE_EDGE_LEFT : 0) +
                         (is_open(map, col + 1, row) ? TILE_EDGE_RIGHT : 0);
        /* Snow settles on open-topped ground, not under more ground. */
        return (tilemap_is_snowy(map, col, row) ? SPRITE_TILE_SNOW_0
                                                : SPRITE_TILE_EARTH_0) + look;
    }
    case TILE_BRICK: {
        const bool hangs = row + 1 < map->rows && is_open(map, col, row + 1);
        return SPRITE_TILE_BRICK_0 + tile_variant(col, row, BRICK_VARIANTS) +
               (is_open(map, col, row - 1) ? BRICK_SNOWY : 0) +
               (hangs ? BRICK_ICICLES : 0);
    }
    case TILE_PRESENT:
        return SPRITE_TILE_PRESENT_0 + tile_variant(col, row, PRESENT_VARIANTS);
    case TILE_LADDER:
        /* The highest tile of a ladder has the rails end, capped with snow. */
        return tilemap_get(map, col, row - 1) != TILE_LADDER
            ? SPRITE_TILE_LADDER_TOP
            : SPRITE_TILE_LADDER_0 + tile_variant(col, row, LADDER_VARIANTS);
    default:
        return SPRITE_COUNT;    /* nothing to draw */
    }
}

/* Soil darkens, and cools toward blue, the deeper it lies under the snow. */
static void set_depth_tint(const SpriteSheet *sheet, int depth)
{
    static const Uint8 k_tint[GROUND_DEPTH_STEPS + 1][3] = {
        { 255, 255, 255 }, { 226, 222, 238 }, { 194, 192, 220 },
        { 164, 164, 202 } };
    SDL_SetTextureColorMod(sheet->atlas, k_tint[depth][0], k_tint[depth][1],
                           k_tint[depth][2]);
}

/*
 * Tiny glints that wink on snow, ice and ribbons: a few tiles at a time, each
 * on its own slow beat, as a flash of one pixel and then four.
 */
static void draw_glint(SDL_Renderer *renderer, int col, int row, int x, int y,
                       float time)
{
    const uint32_t h = hash2(col, row, 0x611u);
    if (h % 5u != 0) {
        return;
    }
    const float beat = fmodf(time * 0.45f + (float)((h >> 8) & 255u) / 255.0f,
                             1.0f);
    if (beat > 0.10f) {
        return;
    }
    const int gx = x + 2 + (int)((h >> 16) % 12u);
    const int gy = y + 2;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDrawPoint(renderer, gx, gy);
    if (beat < 0.055f) {
        SDL_SetRenderDrawColor(renderer, 150, 180, 255, 255);
        SDL_RenderDrawPoint(renderer, gx - 1, gy);
        SDL_RenderDrawPoint(renderer, gx + 1, gy);
        SDL_RenderDrawPoint(renderer, gx, gy - 1);
        SDL_RenderDrawPoint(renderer, gx, gy + 1);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

/*
 * The faint halo a floating present gives off, in the colour of its box. It is
 * drawn under the tiles, so it lights the air around the box and not the box.
 */
static void draw_present_glows(SDL_Renderer *renderer, const SpriteSheet *sheet,
                               const Fx *fx, const TileMap *map, int origin_x,
                               int view_w)
{
    int first = (int)floorf((float)(-origin_x) / (float)TILE_SIZE) - 2;
    int last = (int)floorf((float)(view_w - origin_x - 1) / (float)TILE_SIZE) + 2;
    first = first < 0 ? 0 : first;
    last = last >= map->cols ? map->cols - 1 : last;

    for (int row = 0; row < map->rows; row++) {
        for (int col = first; col <= last; col++) {
            if (!fx_present_floats(map, col, row)) {
                continue;
            }
            /* It breathes a little, each on its own beat. */
            const float beat = sinf(fx->time * 1.7f + (float)(col * 5 + row * 3));
            const int lift = to_pixel(fx_present_lift(fx, col, row));
            lighting_glow(renderer, &sheet->lighting,
                          (GlowKind)(GLOW_PRESENT_0 +
                                     tile_variant(col, row, PRESENT_VARIANTS)),
                          origin_x + col * TILE_SIZE + TILE_SIZE / 2,
                          row * TILE_SIZE + TILE_SIZE / 2 + lift,
                          (int)(PRESENT_GLOW_STRENGTH + 14.0f * beat));
        }
    }
}

static bool is_ladder_sprite(SpriteId id)
{
    return id >= SPRITE_TILE_LADDER_0 && id <= SPRITE_TILE_LADDER_TOP;
}

/* Draws only the columns that can be on screen. */
static void draw_tiles(SDL_Renderer *renderer, const SpriteSheet *sheet,
                       const Fx *fx, const TileMap *map, int origin_x,
                       int view_w, float time)
{
    int first = (int)floorf((float)(-origin_x) / (float)TILE_SIZE);
    int last = (int)floorf((float)(view_w - origin_x - 1) / (float)TILE_SIZE);
    first = first < 0 ? 0 : first;
    last = last >= map->cols ? map->cols - 1 : last;

    for (int row = 0; row < map->rows; row++) {
        for (int col = first; col <= last; col++) {
            const SpriteId id = tile_sprite(map, col, row);
            if (id == SPRITE_COUNT || is_ladder_sprite(id)) {
                continue;
            }
            const int x = origin_x + col * TILE_SIZE;
            /* A floating present hovers, and sinks under a weight. */
            const int y = row * TILE_SIZE +
                          (fx_present_floats(map, col, row)
                               ? to_pixel(fx_present_lift(fx, col, row)) : 0);
            const bool earth = id >= SPRITE_TILE_EARTH_0 &&
                               id < SPRITE_TILE_BRICK_0;
            if (earth) {
                set_depth_tint(sheet, ground_depth(map, col, row));
            }
            draw_sprite(renderer, sheet, id, x, y, false);
            if (earth) {
                set_depth_tint(sheet, 0);
            }
            if (id < SPRITE_TILE_EARTH_0 || id >= SPRITE_TILE_BRICK_0) {
                draw_glint(renderer, col, row, x, y, time);
            }
        }
    }

    /* Ladders last: they are wider than their tiles and stand against the
     * stones beside them, so a neighbouring tile must not paint over them. */
    for (int row = 0; row < map->rows; row++) {
        for (int col = first - 1; col <= last + 1; col++) {
            const SpriteId id = tile_sprite(map, col, row);
            if (is_ladder_sprite(id)) {
                draw_sprite(renderer, sheet, id,
                            origin_x + col * TILE_SIZE - LADDER_OVERHANG,
                            row * TILE_SIZE, false);
            }
        }
    }
}

/*
 * Whoever stands on a floating present rides it as it hovers and sinks:
 * everything drawn between lift_begin() and lift_end() is shifted down by
 * `dy` pixels (whole ones: the pixels stay square).
 */
static void lift_begin(SDL_Renderer *renderer, int dy, int view_w)
{
    if (dy != 0) {
        const SDL_Rect shifted = { 0, dy, view_w, SCREEN_H };
        SDL_RenderSetViewport(renderer, &shifted);
    }
}

static void lift_end(SDL_Renderer *renderer, int dy)
{
    if (dy != 0) {
        SDL_RenderSetViewport(renderer, NULL);
    }
}

/*
 * The snow at the foot of a tree in front is the ground's own: its top rows
 * are drawn again over the tree's footprint, tile by tile, so the trunk sinks
 * into the snow with no seam, and the shadow of whoever stands behind the tree
 * (drawn on that snow) is covered as it would be by the tree's own shade.
 */
#define TREE_SNOW_ROWS 4        /* a shadow is three rows tall */
#define TREE_SNOW_INSET 2       /* the footprint is the boughs, less their tips */
#define TREE_SNOW_FADE 7        /* pixels over which the cover thins out at each end */

/* Draws the ground's top rows again over world pixels [from_x, to_x) of `row`,
 * keeping only the pixels the dither lets through when `thin` (the fraction
 * of pixels kept, 0..1, falling away from the tree). */
static void redraw_snow_pixel_column(SDL_Renderer *renderer,
                                     const SpriteSheet *sheet,
                                     const TileMap *map, int row, int x,
                                     float keep, int origin_x)
{
    const int col = x >= 0 ? x / TILE_SIZE : -1;
    const SpriteId id = tile_sprite(map, col, row);
    if (id == SPRITE_COUNT || tilemap_get(map, col, row) != TILE_GROUND) {
        return;
    }
    const SDL_Rect *tile = &sheet->rects[id];
    for (int dy = 0; dy < TREE_SNOW_ROWS; dy++) {
        if (keep < 1.0f && bayer4(x, row * TILE_SIZE + dy) >= (int)(keep * 16.0f)) {
            continue;
        }
        const SDL_Rect part = { tile->x + (x - col * TILE_SIZE), tile->y + dy, 1, 1 };
        const SDL_Rect dst = { origin_x + x, row * TILE_SIZE + dy, 1, 1 };
        SDL_RenderCopy(renderer, sheet->atlas, &part, &dst);
    }
}

static void plant_tree_in_snow(SDL_Renderer *renderer, const SpriteSheet *sheet,
                               const TileMap *map, const Tree *tree,
                               int origin_x)
{
    const int row = (int)floorf(tree->base.y / (float)TILE_SIZE);
    const int half = (tree_width(tree->size) - 1) / 2 - TREE_SNOW_INSET;
    const int left = to_pixel(tree->base.x) - half;
    const int right = to_pixel(tree->base.x) + half + 1;     /* exclusive */

    /* Solid cover over the boughs, a tile at a time. */
    for (int col = left / TILE_SIZE - (left < 0 ? 1 : 0);
         col * TILE_SIZE < right; col++) {
        const SpriteId id = tile_sprite(map, col, row);
        if (id == SPRITE_COUNT || tilemap_get(map, col, row) != TILE_GROUND) {
            continue;
        }
        const int from_x = left > col * TILE_SIZE ? left : col * TILE_SIZE;
        const int to_x = right < (col + 1) * TILE_SIZE ? right
                                                       : (col + 1) * TILE_SIZE;
        if (to_x <= from_x) {
            continue;
        }
        const SDL_Rect *tile = &sheet->rects[id];
        const SDL_Rect part = { tile->x + (from_x - col * TILE_SIZE), tile->y,
                                to_x - from_x, TREE_SNOW_ROWS };
        const SDL_Rect dst = { origin_x + from_x, row * TILE_SIZE, to_x - from_x,
                               TREE_SNOW_ROWS };
        SDL_RenderCopy(renderer, sheet->atlas, &part, &dst);
    }
    /*
     * Past each end the cover thins out in a dither (the ground's pixels over
     * the shadow's, fewer and fewer), so a shadow running out from under the
     * tree fades away in the snow instead of being cut off.
     */
    for (int i = 0; i < TREE_SNOW_FADE; i++) {
        const float keep = (float)(TREE_SNOW_FADE - i) / (float)(TREE_SNOW_FADE + 1);
        redraw_snow_pixel_column(renderer, sheet, map, row, left - 1 - i, keep,
                                 origin_x);
        redraw_snow_pixel_column(renderer, sheet, map, row, right + i, keep,
                                 origin_x);
    }
}

/*
 * Pines: those whose `in_front` is `front`, culled to the screen. A tree's
 * sprite has the trunk on its middle column and the snow line TREE_PAD_BELOW
 * rows above its bottom; the ones behind Bernie are drawn before the ground,
 * which covers the foot of the trunk, the ones in front after him.
 */
static void draw_trees(SDL_Renderer *renderer, const SpriteSheet *sheet,
                       const TileMap *map, const TreeField *trees, int origin_x,
                       int view_w, bool front)
{
    for (int i = 0; i < MAX_TREES; i++) {
        const Tree *tree = &trees->items[i];
        if (!tree->active || tree->in_front != front) {
            continue;
        }
        const SpriteId id = sprite_tree(tree->size, tree->look);
        const SDL_Rect *src = &sheet->rects[id];
        const int x = origin_x + to_pixel(tree->base.x) - src->w / 2;
        if (x > view_w || x + src->w < 0) {
            continue;
        }
        draw_sprite(renderer, sheet, id, x,
                    to_pixel(tree->base.y) - (src->h - TREE_PAD_BELOW),
                    tree->mirrored);
        if (front) {
            plant_tree_in_snow(renderer, sheet, map, tree, origin_x);
        }
    }
}

static void draw_scarf_chain(SDL_Renderer *renderer, const ScarfNode *nodes,
                             int count, int origin_x, uint32_t outline,
                             const uint32_t stripe[2],
                             const uint32_t stripe_shade[2]);

/* A horizontal run of pixels in one colour. */
static void fill_row(SDL_Renderer *renderer, int x, int y, int w, uint32_t rgb)
{
    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb),
                           (Uint8)rgb_b(rgb), 255);
    const SDL_Rect run = { x, y, w, 1 };
    SDL_RenderFillRect(renderer, &run);
}

/*
 * ---- Snowmen --------------------------------------------------------------
 * Put together every frame from the parts in the sprite sheet and the pose
 * snowman_pose() gives (see snowman.h): the far arm, the bottom ball, the near
 * arm, the head, the scarf, the hat, then the glowing eyes and the ball in hand.
 * Arms are twigs drawn pixel by pixel from shoulder to elbow to hand, so they
 * can reach wherever the pose says. Behind Bernie, who walks past them.
 */
typedef struct SnowmanView {
    int base_x;         /* screen column of its axis */
    int base_y;         /* screen row of its base */
    int dir;            /* +1, or -1 when it looks left */
} SnowmanView;

/* The screen x of the pixel at local x `lx` (its left edge). */
static int sm_px(const SnowmanView *v, int lx)
{
    return v->dir > 0 ? v->base_x + lx : v->base_x - lx - 1;
}

static void sm_dot(SDL_Renderer *renderer, const SnowmanView *v, int lx, int ly,
                   uint32_t rgb, int alpha)
{
    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb),
                           (Uint8)rgb_b(rgb), (Uint8)alpha);
    const SDL_Rect dot = { sm_px(v, lx), v->base_y + ly, 1, 1 };
    SDL_RenderFillRect(renderer, &dot);
}

/* A pixel line between two local points (Bresenham). */
static void sm_line(SDL_Renderer *renderer, const SnowmanView *v, Vec2 a, Vec2 b,
                    uint32_t rgb, int alpha, int dy)
{
    int x0 = to_pixel(a.x), y0 = to_pixel(a.y);
    const int x1 = to_pixel(b.x), y1 = to_pixel(b.y);
    const int dx = abs(x1 - x0), sy_step = y0 < y1 ? 1 : -1;
    const int sx_step = x0 < x1 ? 1 : -1;
    const int ddy = -abs(y1 - y0);
    int err = dx + ddy;
    for (;;) {
        sm_dot(renderer, v, x0, y0 + dy, rgb, alpha);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        const int e2 = 2 * err;
        if (e2 >= ddy) {
            err += ddy;
            x0 += sx_step;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy_step;
        }
    }
}

/* One twig arm: a thick upper twig, a thinner forearm and three fingers. */
static void draw_snowman_arm(SDL_Renderer *renderer, const SnowmanView *v,
                             const SnowmanPose *pose, int arm, int alpha,
                             bool ghost)
{
    const Vec2 s = pose->shoulder[arm];
    const Vec2 e = pose->elbow[arm];
    const Vec2 h = pose->hand[arm];
    const uint32_t base = ghost ? 0xdfe9ff : 0x5e3b20;
    const uint32_t lit = ghost ? 0xffffff : 0x7a4f2b;
    const uint32_t dark = ghost ? 0xb8c8ee : 0x3b2411;

    sm_line(renderer, v, s, e, dark, alpha, 1);          /* the upper twig: 3 thick */
    sm_line(renderer, v, s, e, lit, alpha, -1);
    sm_line(renderer, v, s, e, base, alpha, 0);
    sm_line(renderer, v, e, h, lit, alpha, -1);          /* the forearm: lit top */
    sm_line(renderer, v, e, h, base, alpha, 0);
    if (ghost) {
        return;
    }
    /* Fingers: three short twigs fanning out of the hand along the forearm. */
    float fx_ = h.x - e.x, fy = h.y - e.y;
    const float len = sqrtf(fx_ * fx_ + fy * fy);
    if (len > 0.01f) {
        fx_ /= len;
        fy /= len;
    }
    static const float k_fan[3] = { -0.62f, 0.0f, 0.62f };
    static const float k_len[3] = { 3.2f, 4.0f, 3.2f };
    for (int i = 0; i < 3; i++) {
        const float c = cosf(k_fan[i]), sn = sinf(k_fan[i]);
        const Vec2 tip = { h.x + (fx_ * c - fy * sn) * k_len[i],
                           h.y + (fx_ * sn + fy * c) * k_len[i] };
        sm_line(renderer, v, h, tip, i == 1 ? base : dark, alpha, 0);
    }
    /* A little snow settled on the elbow. */
    sm_dot(renderer, v, to_pixel(e.x), to_pixel(e.y) - 2, 0xf4f8ff, alpha);
}

/* Draws one part so its axis column and its (x, y) anchor land on a point. */
static void draw_snowman_part(SDL_Renderer *renderer, const SpriteSheet *sheet,
                              const SnowmanView *v, SpriteId id, float lx,
                              int top)
{
    const SDL_Rect *src = &sheet->rects[id];
    draw_sprite(renderer, sheet, id,
                v->base_x + v->dir * to_pixel(lx) - src->w / 2, top, v->dir < 0);
}

static void draw_snowman_eyes(SDL_Renderer *renderer, const SpriteSheet *sheet,
                              const SnowmanView *v, const SnowmanPose *pose,
                              SDL_Rect head)
{
    if (pose->face == SNOWMAN_FACE_FRIENDLY || pose->eyes < 0.02f) {
        return;
    }
    static const signed char k_far[][2] = { { -4, 0 }, { -3, 0 }, { -3, 1 }, { -2, 1 } };
    static const signed char k_near[][2] = { { 3, 0 }, { 4, 0 }, { 2, 1 }, { 3, 1 } };
    const float g = pose->eyes;
    const uint32_t body = rgb_mix(0x4a0c12, 0xff2a1a, (int)(g * 256.0f));
    const uint32_t core = rgb_mix(body, 0xffe0b0, (int)(g * g * 256.0f));
    const int mid = head.w / 2;
    const int row = SNOWMAN_HEAD_PAD + SNOWMAN_EYE_ROW;
    (void)v;

    /* Sprite column c is drawn at left + c, or mirrored at left + (w - 1 - c). */
    for (int e = 0; e < 2; e++) {
        const signed char (*shape)[2] = e == 0 ? k_far : k_near;
        for (int i = 0; i < 4; i++) {
            const int c = mid + 1 + shape[i][0];
            const int x = v->dir > 0 ? head.x + c : head.x + (head.w - 1 - c);
            const bool hot = (e == 0 && i == 3) || (e == 1 && i == 2);
            SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(hot ? core : body),
                                   (Uint8)rgb_g(hot ? core : body),
                                   (Uint8)rgb_b(hot ? core : body), 255);
            const SDL_Rect px = { x, head.y + row + shape[i][1], 1, 1 };
            SDL_RenderFillRect(renderer, &px);
        }
    }
    /* The glare spills onto the snow around them: a glow on each eye, a wide one
     * over the face. */
    const int strength = (int)(g * 105.0f + pose->flare * 40.0f);
    for (int e = 0; e < 2; e++) {
        const int c = mid + 1 + (e == 0 ? -3 : 3);
        const int x = (v->dir > 0 ? head.x + c : head.x + (head.w - 1 - c)) + 1;
        lighting_glow(renderer, &sheet->lighting, GLOW_EVIL_EYE, x,
                      head.y + row + 1, strength);
    }
    lighting_glow(renderer, &sheet->lighting, GLOW_EVIL_AURA,
                  head.x + head.w / 2, head.y + row + 3,
                  (int)(g * 26.0f + pose->flare * 22.0f));
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

/* The scarf: a wrap round the neck with a lit top and a shaded underside, a knot
 * at the back, and the tail blowing from it. */
static void draw_snowman_scarf(SDL_Renderer *renderer, const SnowmanView *v,
                               const Snowman *sm, const SnowmanPose *pose,
                               const SnowmanScarf *scarf, int origin_x)
{
    const uint32_t rgb = snowman_scarf_rgb(sm->scarf_colour);
    const uint32_t shade = rgb_mix(rgb, 0x000000, 70);
    const uint32_t outline = rgb_mix(rgb, 0x000000, 150);
    const uint32_t lit = rgb_mix(rgb, 0xffffff, 70);
    const uint32_t stripe[2] = { rgb, rgb };
    const uint32_t stripe_shade[2] = { shade, shade };
    const uint32_t rows[3] = { lit, rgb, shade };

    const int half = snowman_head_diameter() / 2 - 1;
    const int centre = v->base_x + v->dir * to_pixel(pose->wrap.x);
    const int top = v->base_y + to_pixel(pose->wrap.y) - 1;
    fill_row(renderer, centre - half + 1, top - 1, 2 * half - 2, outline);
    for (int row = 0; row < 3; row++) {
        fill_row(renderer, centre - half - 1, top + row, 2 * half + 2, outline);
        fill_row(renderer, centre - half, top + row, 2 * half, rows[row]);
    }
    fill_row(renderer, centre - half + 1, top + 3, 2 * half - 2, outline);
    const Vec2 neck = snowman_neck(sm, pose);
    const int knot = origin_x + to_pixel(neck.x) - 1;
    fill_row(renderer, knot - 1, top - 1, 4, outline);
    fill_row(renderer, knot, top, 2, shade);
    fill_row(renderer, knot, top + 1, 2, shade);

    draw_scarf_chain(renderer, scarf->nodes, SNOWMAN_SCARF_NODES, origin_x,
                     outline, stripe, stripe_shade);
}

static void draw_one_snowman(SDL_Renderer *renderer, const SpriteSheet *sheet,
                             const Fx *fx, const Snowman *sm, int index,
                             int origin_x)
{
    SnowmanPose pose;
    snowman_pose(sm, fx->time + (float)index * 0.37f, &pose);
    const SnowmanView v = { origin_x + to_pixel(sm->base.x),
                            to_pixel(sm->base.y), sm->mirrored ? -1 : 1 };

    /* Behind: the far arm. */
    draw_snowman_arm(renderer, &v, &pose, 1, 255, false);

    const SpriteId body_id = sprite_snowman_body(pose.squash_level);
    draw_snowman_part(renderer, sheet, &v, body_id, pose.body_dx,
                      v.base_y + to_pixel(pose.lift) -
                          (sheet->rects[body_id].h - SNOWMAN_PAD_BELOW));

    /* The whip leaves pale streaks of the near arm behind it. */
    if (sm->phase == SNOWMAN_THROW) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        for (int ghost = 3; ghost >= 1; ghost--) {
            Snowman earlier = *sm;
            earlier.time = sm->time - 0.018f * (float)ghost;
            if (earlier.time < 0.0f) {
                continue;
            }
            SnowmanPose old;
            snowman_pose(&earlier, 0.0f, &old);
            draw_snowman_arm(renderer, &v, &old, 0, 150 - ghost * 35, true);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
    draw_snowman_arm(renderer, &v, &pose, 0, 255, false);

    const SpriteId head_id = sprite_snowman_head((int)pose.face);
    const SDL_Rect *head_rect = &sheet->rects[head_id];
    const int head_top = to_pixel(pose.head.y) - head_rect->h / 2;
    draw_snowman_part(renderer, sheet, &v, head_id, pose.head.x,
                      v.base_y + head_top);

    draw_snowman_scarf(renderer, &v, sm, &pose, &fx->snow_scarves[index], origin_x);

    const SpriteId hat_id = SPRITE_SNOWMAN_HAT;
    draw_snowman_part(renderer, sheet, &v, hat_id, pose.hat.x,
                      v.base_y + to_pixel(pose.hat.y) - sheet->rects[hat_id].h);

    const SDL_Rect head_at = { v.base_x + v.dir * to_pixel(pose.head.x) -
                                   head_rect->w / 2,
                               v.base_y + head_top, head_rect->w, head_rect->h };
    draw_snowman_eyes(renderer, sheet, &v, &pose, head_at);

    if (pose.held > 0.04f) {                            /* the ball in its hand */
        const SpriteId ball = sprite_snowman_ball(pose.ball_size);
        const SDL_Rect *r = &sheet->rects[ball];
        draw_sprite(renderer, sheet, ball,
                    v.base_x + v.dir * to_pixel(pose.ball.x) - r->w / 2,
                    v.base_y + to_pixel(pose.ball.y) - r->h / 2, false);
        if (pose.held > 0.9f) {
            lighting_glow(renderer, &sheet->lighting, GLOW_EVIL_EYE,
                          v.base_x + v.dir * to_pixel(pose.ball.x),
                          v.base_y + to_pixel(pose.ball.y), 55);
        }
    }
}

static void draw_snowmen(SDL_Renderer *renderer, const SpriteSheet *sheet,
                         const Fx *fx, const SnowmanField *snowmen, int origin_x,
                         int view_w)
{
    for (int i = 0; i < MAX_SNOWMEN; i++) {
        const Snowman *sm = &snowmen->items[i];
        if (!sm->active) {
            continue;
        }
        const int x = origin_x + to_pixel(sm->base.x);
        if (x > view_w + 40 || x < -40) {
            continue;
        }
        draw_one_snowman(renderer, sheet, fx, sm, i, origin_x);
    }
}

/* The candy-cane pole that ends the level, standing on the ground. */
static void draw_goal(SDL_Renderer *renderer, const SpriteSheet *sheet,
                      const Game *game, int origin_x, float time)
{
    const int x = origin_x + game->goal_col * TILE_SIZE;
    const int top_row = game->goal_row - LEVEL_GOAL_POLE_ROWS;

    draw_sprite(renderer, sheet, SPRITE_GOAL_TOP, x, top_row * TILE_SIZE,
                false);
    for (int row = top_row + 1; row < game->goal_row; row++) {
        draw_sprite(renderer, sheet, SPRITE_GOAL_POLE, x, row * TILE_SIZE,
                    false);
    }

    /* The flag ripples through its frames, out and back. */
    static const int k_ripple[4] = { 0, 1, 2, 1 };
    const int frame = k_ripple[(int)(time * 6.0f) & 3];
    draw_sprite(renderer, sheet, SPRITE_GOAL_FLAG_0 + frame, x + 10,
                top_row * TILE_SIZE + 8, false);
}

/* The star is a beacon: it glows, and the glow breathes. */
static void draw_goal_glow(SDL_Renderer *renderer, const SpriteSheet *sheet,
                           const Game *game, int origin_x, float time)
{
    const int x = origin_x + game->goal_col * TILE_SIZE + TILE_SIZE / 2;
    const int y = (game->goal_row - LEVEL_GOAL_POLE_ROWS) * TILE_SIZE + 5;
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, x, y,
                  (int)(150.0f + 40.0f * sinf(time * 3.2f)));
}

/* A flying cane tumbles end over end in quarter turns, the way it was thrown. */
static void draw_thrown_cane(SDL_Renderer *renderer, const SpriteSheet *sheet,
                             const Projectile *p, int origin_x)
{
    const SDL_Rect *src = &sheet->rects[SPRITE_CANE_SPIN];
    const float dir = p->body.vel.x < 0.0f ? -1.0f : 1.0f;
    const int quarter = (int)(p->timer * 14.0f) % 4;
    const SDL_Rect dst = {
        origin_x + to_pixel(p->body.pos.x + p->body.size.x / 2.0f) - src->w / 2,
        to_pixel(p->body.pos.y + p->body.size.y / 2.0f) - src->h / 2,
        src->w, src->h };
    SDL_RenderCopyEx(renderer, sheet->atlas, src, &dst,
                     (double)(dir * 90.0f * (float)quarter), NULL,
                     dir < 0.0f ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    lighting_glow(renderer, &sheet->lighting, GLOW_ICE, dst.x + src->w / 2,
                  dst.y + src->h / 2, 70);
}

static void draw_projectiles(SDL_Renderer *renderer, const SpriteSheet *sheet,
                             const ProjectilePool *pool, int origin_x)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *p = &pool->items[i];
        if (p->state == PROJECTILE_INACTIVE) {
            continue;
        }

        if (p->kind == PROJECTILE_CANE) {
            draw_thrown_cane(renderer, sheet, p, origin_x);
            continue;
        }

        if (p->kind == PROJECTILE_FOE_BALL) {
            /* A snowman's: the biggest packed ball, with a red ember's glow. */
            const SpriteId ball = sprite_snowman_ball(SNOWMAN_BALL_SIZES - 1);
            const SDL_Rect *r = &sheet->rects[ball];
            const int cx = origin_x + to_pixel(p->body.pos.x + p->body.size.x / 2.0f);
            const int cy = to_pixel(p->body.pos.y + p->body.size.y / 2.0f);
            if (p->state == PROJECTILE_BURST) {
                draw_sprite(renderer, sheet,
                            p->timer < SNOWBALL_BURST_TIME / 2.0f ? SPRITE_BURST_0
                                                                  : SPRITE_BURST_1,
                            cx - 4, cy - 4, false);
            } else {
                draw_sprite(renderer, sheet, ball, cx - r->w / 2, cy - r->h / 2,
                            false);
                lighting_glow(renderer, &sheet->lighting, GLOW_EVIL_EYE, cx, cy,
                              90);
            }
            continue;
        }

        /* The 8px art is centred on the 6px hitbox. */
        const int x = origin_x +
                      to_pixel(p->body.pos.x + p->body.size.x / 2.0f) - 4;
        const int y = to_pixel(p->body.pos.y + p->body.size.y / 2.0f) - 4;
        SpriteId id = SPRITE_SNOWBALL;
        if (p->state == PROJECTILE_BURST) {
            id = p->timer < SNOWBALL_BURST_TIME / 2.0f ? SPRITE_BURST_0
                                                       : SPRITE_BURST_1;
        }
        draw_sprite(renderer, sheet, id, x, y, false);
        if (p->state == PROJECTILE_FLYING) {
            lighting_glow(renderer, &sheet->lighting, GLOW_ICE, x + 4, y + 4,
                          110);
        }
    }
}

/* The art a block's pieces are cut from: plain, as it was before it broke. */
static SpriteId debris_sprite(TileType type, int present_look)
{
    switch (type) {
    case TILE_PRESENT:
        return SPRITE_TILE_PRESENT_0 + present_look;
    case TILE_BRICK:
        return SPRITE_TILE_BRICK_0;
    default:
        return SPRITE_TILE_EARTH_0;
    }
}

/* Each fragment is a slice of the broken block's own art, tumbling in 90
 * degree steps so it stays crisp pixel art. */
static void draw_debris(SDL_Renderer *renderer, const SpriteSheet *sheet,
                        const DebrisPool *pool, const Fx *fx, int origin_x)
{
    const int size = TILE_SIZE / DEBRIS_GRID;

    for (int i = 0; i < MAX_DEBRIS; i++) {
        const Debris *d = &pool->items[i];
        if (!d->active) {
            continue;
        }

        const SDL_Rect *tile = &sheet->rects[
            d->source == DEBRIS_FROM_CANE
                ? SPRITE_CANE_BITS
                : debris_sprite(d->tile, fx_debris_look(fx, i))];
        const SDL_Rect src = { tile->x + d->piece_col * size,
                               tile->y + d->piece_row * size, size, size };
        const SDL_Rect dst = { origin_x + to_pixel(d->pos.x) - size / 2,
                               to_pixel(d->pos.y) - size / 2, size, size };
        SDL_RenderCopyEx(renderer, sheet->atlas, &src, &dst,
                         90.0 * (double)debris_quarter_turns(d), NULL,
                         SDL_FLIP_NONE);
    }
}

/*
 * The planted canes. They are drawn after Bernie, so he walks behind them:
 * they are a layer in front of the action, though they never get in his way.
 */
static void draw_canes(SDL_Renderer *renderer, const SpriteSheet *sheet,
                       const CaneField *canes, int origin_x, int view_w)
{
    for (int i = 0; i < MAX_CANES; i++) {
        const Cane *cane = &canes->items[i];
        if (!cane->active) {
            continue;
        }
        const int x = origin_x + to_pixel(cane->base.x) - CANE_STAND_BASE_X;
        if (x > view_w || x + sheet->rects[SPRITE_CANE_STAND_0].w < 0) {
            continue;
        }
        const bool flipped = !cane->hook_left;      /* the art's crook turns left */
        draw_sprite(renderer, sheet, sprite_cane_stand(cane->tilt, flipped), x,
                    to_pixel(cane->base.y) - CANE_STAND_BASE_Y, flipped);
    }
}

static void fill_square(SDL_Renderer *renderer, uint32_t colour, int x, int y,
                        int size)
{
    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(colour), (Uint8)rgb_g(colour),
                           (Uint8)rgb_b(colour), 255);
    const SDL_Rect box = { x, y, size, size };
    SDL_RenderFillRect(renderer, &box);
}

/*
 * ---- The golden boomerang ------------------------------------------------------
 * Stuck in the snow it glows softly and now and then a star twinkles on it, so
 * it can be found. In the air it turns, trailing a streak of fading copies of
 * itself (each turned back a step, so the streak shows the spin) and a golden
 * glow; in his hand it rests tilted, and in the wind-up it spins up in his
 * fist, brighter as he gets nearer to letting go.
 */
static void draw_boomerang_item(SDL_Renderer *renderer, const SpriteSheet *sheet,
                                const BoomerangPickup *item, int origin_x,
                                int view_w, float time)
{
    if (!item->active) {
        return;
    }
    const int x = origin_x + to_pixel(item->base.x) - BOOMERANG_STAND_BASE_X;
    if (x > view_w || x + BOOMERANG_STAND_W < 0) {
        return;
    }
    const int y = to_pixel(item->base.y) - BOOMERANG_STAND_BASE_Y;
    const int cx = x + BOOMERANG_STAND_BASE_X + (item->flipped ? -5 : 5);
    const int cy = y + 10;
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, cx, cy,
                  (int)(110.0f + 30.0f * sinf(time * 3.0f)));
    draw_sprite(renderer, sheet, sprite_boomerang_stand(item->tilt, item->flipped),
                x, y, item->flipped);

    /* A twinkle every couple of seconds, on the bend of it. */
    const float phase = fmodf(time * 0.6f + item->base.x * 0.013f, 1.0f);
    if (phase < 0.16f) {
        const int arm = phase < 0.05f ? 1 : (phase < 0.11f ? 3 : 2);
        const int tx = x + BOOMERANG_STAND_BASE_X + (item->flipped ? 1 : -1);
        const int ty = y + 8;
        fill_square(renderer, 0xffffff, tx, ty, 1);
        for (int i = 1; i <= arm; i++) {
            fill_square(renderer, i == 1 ? 0xffffff : 0xfff0a0, tx + i, ty, 1);
            fill_square(renderer, i == 1 ? 0xffffff : 0xfff0a0, tx - i, ty, 1);
            fill_square(renderer, i == 1 ? 0xffffff : 0xfff0a0, tx, ty + i, 1);
            fill_square(renderer, i == 1 ? 0xffffff : 0xfff0a0, tx, ty - i, 1);
        }
    }
}

static void draw_boomerang_at(SDL_Renderer *renderer, const SpriteSheet *sheet,
                              float degrees, int cx, int cy, bool flip)
{
    const SpriteId id = sprite_boomerang_spin(degrees);
    const SDL_Rect *src = &sheet->rects[id];
    draw_sprite(renderer, sheet, id, cx - src->w / 2, cy - src->h / 2, flip);
}

static void draw_boomerang_flight(SDL_Renderer *renderer, const SpriteSheet *sheet,
                                  const Game *game, const Fx *fx, int origin_x)
{
    const Boomerang *boom = &game->player.boomerang;
    if (!boom->flying) {
        return;
    }
    /* The streak: older copies, fainter and turned back a step per tick. */
    static const int k_age[4] = { 2, 4, 6, 8 };
    static const Uint8 k_alpha[4] = { 150, 105, 66, 34 };
    for (int i = 3; i >= 0; i--) {
        Vec2 at;
        if (!fx_boomerang_trail(fx, k_age[i], &at)) {
            continue;
        }
        SDL_SetTextureAlphaMod(sheet->atlas, k_alpha[i]);
        draw_boomerang_at(renderer, sheet,
                          boom->spin - (float)(boom->dir * k_age[i]) *
                              BOOMERANG_SPIN_DEGREES * TICK_DT,
                          origin_x + to_pixel(at.x), to_pixel(at.y), false);
    }
    SDL_SetTextureAlphaMod(sheet->atlas, 255);

    const int cx = origin_x + to_pixel(boom->pos.x);
    const int cy = to_pixel(boom->pos.y);
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, cx, cy, 170);
    draw_boomerang_at(renderer, sheet, boom->spin, cx, cy, false);
}

static void draw_held_boomerang(SDL_Renderer *renderer, const SpriteSheet *sheet,
                                const Player *player, const BernieAnim *anim,
                                int origin_x, float time)
{
    Vec2 grip;
    const HeldBoomerang held = bernie_held_boomerang(anim->frame, &grip);
    if (held == HELD_BOOM_NONE || !player_boomerang_in_hand(player)) {
        return;
    }
    const Body *body = &player->body;
    const bool left = player->facing == FACING_LEFT;
    const int cx = origin_x + to_pixel(body->pos.x + body->size.x / 2.0f) +
                   (left ? -1 : 1) * (int)floorf(grip.x + 0.5f);
    const int cy = to_pixel(body->pos.y + body->size.y) - (int)floorf(grip.y + 0.5f);

    float degrees = 30.0f;                  /* resting: one arm forward, one hanging */
    if (held == HELD_BOOM_CHARGE) {
        /* Spinning up in the fist, faster and brighter as he gets to the snap. */
        const float charge = clampf(player->boom_time / PLAYER_BOOM_RELEASE, 0.0f,
                                    1.0f);
        degrees = time * BOOMERANG_SPIN_DEGREES * (0.35f + 0.65f * charge);
        lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, cx, cy,
                      (int)(90.0f + 150.0f * charge));
    } else if (held == HELD_BOOM_COIL) {
        degrees = -50.0f;
    }
    draw_boomerang_at(renderer, sheet, left ? -degrees : degrees, cx, cy, left);
}

/* A blade pointing further back than this is behind his shoulder. */
#define SWORD_BEHIND_DEGREES (-105.0f)

/*
 * A sword strike (see sword_strike()): the blade drawn at its angle for this
 * moment of the punch, a dithered streak of white fading to blue behind the
 * cut, and a flash where the blade crosses his fist. All whole pixels; the
 * streak and the flash are worked out from the time alone, so there is
 * nothing to remember between frames.
 */
static void draw_sword_strike(SDL_Renderer *renderer, const SpriteSheet *sheet,
                              const Player *player, Vec2 grip, int origin_x,
                              bool behind)
{
    static const float k_radius[3] = { 19.0f, 15.0f, 11.0f };
    static const uint32_t k_streak[3] = { 0xf4eef4, 0xb9bfe0, 0x7f93c8 };
    enum { STREAK_SAMPLES = 12 };
    const float step = 0.005f;

    const Body *body = &player->body;
    const int dir = player->facing == FACING_LEFT ? -1 : 1;
    const int cx = to_pixel(body->pos.x + body->size.x / 2.0f);
    const int feet = to_pixel(body->pos.y + body->size.y);
    const float now = PLAYER_PUNCH_DURATION - player->punch_timer;

    /* The tip of the blade, `reach` from the hand, `seconds` into the strike. */
    #define TIP(seconds, reach, out_x, out_y)                                  \
        do {                                                                   \
            const SwordStrike at_ = sword_strike(seconds);                     \
            const float rad_ = at_.degrees * (3.14159265f / 180.0f);           \
            (out_x) = origin_x + cx + dir * (int)floorf(grip.x + at_.hand.x +  \
                                       cosf(rad_) * (reach) + 0.5f);           \
            (out_y) = feet - (int)floorf(grip.y + at_.hand.y -                 \
                                         sinf(rad_) * (reach) + 0.5f);         \
        } while (0)

    for (int k = STREAK_SAMPLES; k >= 1 && !behind; k--) {
        const float t = now - (float)k * step;
        if (t < SWORD_STRIKE_TRAIL_START || t > SWORD_STRIKE_TRAIL_END) {
            continue;
        }
        const int shade = k <= 2 ? 0 : (k <= 5 ? 1 : 2);
        for (int r = 0; r < 3; r++) {
            if (k > 3 && ((k + r) & 1)) {
                continue;                           /* dithered, never smoothed */
            }
            int x, y;
            TIP(t, k_radius[r], x, y);
            fill_square(renderer, k_streak[shade], x - 1, y - 1,
                        k <= 2 ? 3 : (k <= 5 ? 2 : 1));
        }
    }

    const SwordStrike strike = sword_strike(now);
    if ((strike.degrees < SWORD_BEHIND_DEGREES) != behind) {
        return;     /* drawn on the other pass: behind him, or in front */
    }
    const int hx = origin_x + cx + dir * (int)floorf(grip.x + strike.hand.x + 0.5f);
    const int hy = feet - (int)floorf(grip.y + strike.hand.y + 0.5f);
    draw_sprite(renderer, sheet, sprite_cane_slash(strike.degrees),
                hx - SLASH_SIZE / 2, hy - SLASH_SIZE / 2, dir < 0);
    /* The sprites face right; a mirrored one is drawn about the same hand. */

    /* The flash at the moment of impact: a star that shrinks as it fades. */
    const float since = fabsf(now - SWORD_STRIKE_IMPACT);
    if (since < 0.045f && !behind) {
        int x, y;
        TIP(SWORD_STRIKE_IMPACT, 19.0f, x, y);
        const int arm = since < 0.012f ? 6 : (since < 0.03f ? 4 : 2);
        fill_square(renderer, 0xf4eef4, x - 1, y - 1, 3);
        for (int i = 2; i <= arm; i++) {
            const uint32_t colour = i <= 3 ? 0xf4eef4 : 0xb9bfe0;
            fill_square(renderer, colour, x + i - 1, y, 1);
            fill_square(renderer, colour, x - i, y, 1);
            fill_square(renderer, colour, x, y + i - 1, 1);
            fill_square(renderer, colour, x, y - i, 1);
            if (i <= arm - 2) {
                fill_square(renderer, 0xe0352b, x + i, y + i, 1);
                fill_square(renderer, 0xe0352b, x - i - 1, y - i - 1, 1);
                fill_square(renderer, 0xf4eef4, x + i, y - i - 1, 1);
                fill_square(renderer, 0xf4eef4, x - i - 1, y + i, 1);
            }
        }
    }
    #undef TIP
}

/*
 * The cane in his hand: carried, wound back for a throw, or swung. Drawn in
 * two passes: a blade pointing back over his shoulder goes behind him
 * (`behind`), everything else in front.
 */
static void draw_held_cane(SDL_Renderer *renderer, const SpriteSheet *sheet,
                           const Player *player, const BernieAnim *anim,
                           int origin_x, bool behind)
{
    Vec2 grip;
    const HeldCane held = bernie_held_cane(anim->frame,
                                           player_has_sword(player), &grip);
    if (held == HELD_NONE) {
        return;
    }
    if (held == HELD_SLASH) {
        draw_sword_strike(renderer, sheet, player, grip, origin_x, behind);
        return;
    }
    if (behind) {
        return;
    }
    static const struct { SpriteId id; int x; int y; } k_look[] = {
        [HELD_CARRY] = { SPRITE_CANE_CARRY, CANE_CARRY_GRIP_X, CANE_CARRY_GRIP_Y },
        [HELD_BACK] = { SPRITE_CANE_BACK, CANE_BACK_GRIP_X, CANE_BACK_GRIP_Y },
        [HELD_SWING] = { SPRITE_CANE_SWING, CANE_SWING_GRIP_X, CANE_SWING_GRIP_Y },
    };
    const Body *body = &player->body;
    const bool left = player->facing == FACING_LEFT;
    const int cx = to_pixel(body->pos.x + body->size.x / 2.0f);
    const int feet = to_pixel(body->pos.y + body->size.y);
    const int w = sheet->rects[k_look[held].id].w;
    const int gx = cx + (left ? -1 : 1) * (int)floorf(grip.x + 0.5f);
    const int x = gx - (left ? w - k_look[held].x : k_look[held].x);
    const int y = feet - (int)floorf(grip.y + 0.5f) - k_look[held].y;
    draw_sprite(renderer, sheet, k_look[held].id, origin_x + x, y, left);
}

/*
 * A scarf's chain as 2px links, outlined, the first `count` of `nodes`; the
 * links take the colours of `stripe` in turn, each with a shaded corner away
 * from the moon.
 */
static void draw_scarf_chain(SDL_Renderer *renderer, const ScarfNode *nodes,
                             int count, int origin_x, uint32_t outline,
                             const uint32_t stripe[2],
                             const uint32_t stripe_shade[2])
{
    /* Outlines first, so a link never paints over its neighbour's colour. */
    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(outline),
                           (Uint8)rgb_g(outline), (Uint8)rgb_b(outline), 255);
    for (int i = 1; i < count; i++) {
        const SDL_Rect box = { origin_x + to_pixel(nodes[i].pos.x) - 2,
                               to_pixel(nodes[i].pos.y) - 2, 4, 4 };
        SDL_RenderFillRect(renderer, &box);
    }
    for (int i = count - 1; i >= 1; i--) {
        const int x = origin_x + to_pixel(nodes[i].pos.x) - 1;
        const int y = to_pixel(nodes[i].pos.y) - 1;
        const int colour = i % 2;
        SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(stripe[colour]),
                               (Uint8)rgb_g(stripe[colour]),
                               (Uint8)rgb_b(stripe[colour]), 255);
        const SDL_Rect fill = { x, y, 2, 2 };
        SDL_RenderFillRect(renderer, &fill);
        SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(stripe_shade[colour]),
                               (Uint8)rgb_g(stripe_shade[colour]),
                               (Uint8)rgb_b(stripe_shade[colour]), 255);
        const SDL_Rect shade = { x + 1, y + 1, 1, 1 };    /* away from the moon */
        SDL_RenderFillRect(renderer, &shade);
    }

    /* Frayed fringe at the end: three short threads fanned out along the last
     * link's direction, in the colour of the stripe it would have been. */
    if (count >= 3) {
        const float dx = nodes[count - 1].pos.x - nodes[count - 2].pos.x;
        const float dy = nodes[count - 1].pos.y - nodes[count - 2].pos.y;
        const float len = sqrtf(dx * dx + dy * dy);
        if (len > 0.001f) {
            const float ux = dx / len;
            const float uy = dy / len;
            const int colour = count % 2;
            for (int k = -1; k <= 1; k++) {
                const float fx = nodes[count - 1].pos.x + ux * 2.4f - uy * (float)k * 1.1f;
                const float fy = nodes[count - 1].pos.y + uy * 2.4f + ux * (float)k * 1.1f;
                const uint32_t c = k == 0 ? stripe[colour] : stripe_shade[colour];
                SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(c), (Uint8)rgb_g(c),
                                       (Uint8)rgb_b(c), 255);
                const SDL_Rect thread = { origin_x + to_pixel(fx) - 1 + (ux > 0.5f ? 1 : 0),
                                          to_pixel(fy) - 1 + (uy > 0.5f ? 1 : 0), 1, 1 };
                SDL_RenderFillRect(renderer, &thread);
            }
        }
    }
}

/* The red-and-white scarf: a chain of 2px links, outlined, tail behind him. */
static void draw_scarf(SDL_Renderer *renderer, const BernieAnim *anim,
                       int origin_x, int nodes)
{
    static const uint32_t k_stripe[2] = { 0xf4eef4, 0xe0352b };
    static const uint32_t k_stripe_shade[2] = { 0xb9bfe0, 0xa5232c };
    draw_scarf_chain(renderer, anim->scarf, nodes, origin_x, 0x2a1022, k_stripe,
                     k_stripe_shade);
}

/*
 * The cowlick: a small curl of hair standing up from the crown, two pixels wide
 * for its first two rows and one above, rows shifted by the spring in the
 * animation, a lit tip, a dark brown line round it.
 */
static void draw_tuft(SDL_Renderer *renderer, const BernieAnim *anim, bool flip,
                      int cell_x, int cell_y)
{
    int head_x, head_y;
    const Tuft tuft = bernie_tuft(anim);
    if (tuft.rows == 0 || !sprite_head_crown((SpriteId)anim->frame, &head_x, &head_y)) {
        return;
    }
    /* The root: the head's top row, columns 6 and 7, just ahead of the middle. */
    const int root_col = head_x + 6;
    int px[TUFT_MAX_ROWS] = { 0 };
    int py[TUFT_MAX_ROWS] = { 0 };
    for (int i = 0; i < tuft.rows; i++) {
        /* dx counts in world pixels; a flipped sprite is drawn mirrored. */
        const int col = flip ? SPRITE_PLAYER_SIZE - 1 - (root_col + 1) : root_col;
        px[i] = cell_x + col + tuft.dx[i];
        py[i] = cell_y + head_y - i;
    }
    SDL_SetRenderDrawColor(renderer, 0x3a, 0x23, 0x14, 255);
    for (int i = 1; i < tuft.rows; i++) {
        const SDL_Rect ring = { px[i] - 1, py[i], (i < 2 ? 2 : 1) + 2, 1 };
        SDL_RenderFillRect(renderer, &ring);
    }
    const SDL_Rect cap = { px[tuft.rows - 1], py[tuft.rows - 1] - 1,
                           tuft.rows < 3 ? 2 : 1, 1 };
    SDL_RenderFillRect(renderer, &cap);
    for (int i = 0; i < tuft.rows; i++) {
        const bool tip = i == tuft.rows - 1;
        SDL_SetRenderDrawColor(renderer, tip ? 0xc4 : 0x8a, tip ? 0x8a : 0x5a,
                               tip ? 0x4a : 0x2b, 255);
        const SDL_Rect fill = { px[i], py[i], i < 2 ? 2 : 1, 1 };
        SDL_RenderFillRect(renderer, &fill);
    }
}

static void draw_player(SDL_Renderer *renderer, const SpriteSheet *sheet,
                        const Player *player, const BernieAnim *anim,
                        int origin_x)
{
    const Body *body = &player->body;
    const int x = origin_x + to_pixel(body->pos.x + body->size.x / 2.0f) -
                  SPRITE_PLAYER_SIZE / 2 + anim->shake_x;
    const int y = to_pixel(body->pos.y + body->size.y) - SPRITE_PLAYER_SIZE;

    /* From behind on a ladder he is never mirrored, and the scarf's tail hangs
     * down his back, in front of the drawing and a little shorter. */
    const bool climbing = anim->frame >= PF_CLIMB_0 && anim->frame <= PF_CLIMB_3;
    if (!climbing) {
        draw_scarf(renderer, anim, origin_x, SCARF_NODES);
    }
    const bool flip = !climbing && player->facing == FACING_LEFT;
    draw_sprite(renderer, sheet, (SpriteId)anim->frame, x, y, flip);
    draw_tuft(renderer, anim, flip, x, y);
    if (climbing) {
        draw_scarf(renderer, anim, origin_x, CLIMB_SCARF_NODES);
    }
}

/* ---- Debug overlay ------------------------------------------------------ */

static void outline_rect(SDL_Renderer *renderer, Rect rect, int origin_x,
                         Uint8 r, Uint8 g, Uint8 b)
{
    const SDL_Rect box = { origin_x + to_pixel(rect.x), to_pixel(rect.y),
                           to_pixel(rect.w), to_pixel(rect.h) };
    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
    SDL_RenderDrawRect(renderer, &box);
}

static void draw_debug(SDL_Renderer *renderer, const Game *game,
                       int origin_x, int view_w)
{
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 28);
    for (int col = 1; col < game->map.cols; col++) {
        const int x = origin_x + col * TILE_SIZE;
        if (x >= 0 && x < view_w) {
            SDL_RenderDrawLine(renderer, x, 0, x, SCREEN_H);
        }
    }
    for (int row = 1; row < game->map.rows; row++) {
        SDL_RenderDrawLine(renderer, 0, row * TILE_SIZE, view_w,
                           row * TILE_SIZE);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    outline_rect(renderer, body_rect(&game->player.body), origin_x, 0, 255, 0);

    Rect fist;
    if (player_fist_rect(&game->player, &fist)) {
        outline_rect(renderer, fist, origin_x, 255, 40, 40);
    }

    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *p = &game->projectiles.items[i];
        if (p->state == PROJECTILE_FLYING) {
            outline_rect(renderer, body_rect(&p->body), origin_x, 255, 230, 0);
        }
    }
    for (int i = 0; i < MAX_CANES; i++) {
        if (game->canes.items[i].active) {
            outline_rect(renderer, cane_rect(&game->canes.items[i]), origin_x,
                         255, 80, 255);
        }
    }
    if (game->boomerang_item.active) {
        outline_rect(renderer, boomerang_pickup_rect(&game->boomerang_item),
                     origin_x, 255, 200, 40);
    }
    if (game->player.boomerang.flying) {
        outline_rect(renderer, boomerang_rect(&game->player.boomerang), origin_x,
                     255, 230, 0);
    }
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *enemy = &game->enemies.items[i];
        if (enemy->active) {
            /* Red while it can shove him, orange when it is harmless. */
            const bool harmless = enemy->state != ENEMY_WALKING;
            outline_rect(renderer, enemy_rect(enemy), origin_x, 255,
                         harmless ? 160 : 40, 40);
        }
    }
}

/*
 * The engine treats everything beyond the map's left and right edges as solid
 * wall. When the map is a few pixels narrower than the screen, draw that wall
 * so the world visibly ends where Bernie stops.
 */
static void draw_side_walls(SDL_Renderer *renderer, const SpriteSheet *sheet,
                            const TileMap *map, int origin_x)
{
    const int left = origin_x - TILE_SIZE;
    const int right = origin_x + map->cols * TILE_SIZE;

    for (int row = 0; row < map->rows; row++) {
        draw_sprite(renderer, sheet, SPRITE_TILE_BRICK_0, left,
                    row * TILE_SIZE, false);
        draw_sprite(renderer, sheet, SPRITE_TILE_BRICK_0, right,
                    row * TILE_SIZE, false);
    }
}

/* ---- Shadow ------------------------------------------------------------- */

/* Strongest the blob shadow gets, with Bernie's feet on the ground. */
#define SHADOW_MAX_ALPHA 120
#define SHADOW_REACH_PX 88

/*
 * A flat blob on whatever Bernie would land on, small and faint the higher
 * he is. It tells where a jump will end, and it ties him to the ground. It is
 * cropped to the stretch of solid floor, so it never hangs over a pit.
 */
/* The blob shadow on the floor under something standing or flying at
 * (`feet_x`, `feet_y`), if there is floor within reach below it. */
static void draw_shadow_under(SDL_Renderer *renderer, const SpriteSheet *sheet,
                              const TileMap *map, float feet_x, float feet_y,
                              int origin_x)
{
    const int col = (int)floorf(feet_x / (float)TILE_SIZE);

    int row = (int)floorf(feet_y / (float)TILE_SIZE);
    while (row < map->rows && !tilemap_is_solid(map, col, row)) {
        row++;
    }
    const float distance = (float)(row * TILE_SIZE) - feet_y;
    if (row >= map->rows || distance < -1.0f ||
        distance > (float)SHADOW_REACH_PX) {
        return;
    }

    const int size = distance < 10.0f ? 0 : (distance < 34.0f ? 1 : 2);
    const SDL_Rect *src = &sheet->rects[SPRITE_SHADOW_0 + size];
    const int alpha = SHADOW_MAX_ALPHA - (int)(distance * 0.9f);

    /* The solid run of floor under him, at most one tile either side. */
    int lo_col = col;
    int hi_col = col;
    while (lo_col > col - 1 && tilemap_is_solid(map, lo_col - 1, row)) {
        lo_col--;
    }
    while (hi_col < col + 1 && tilemap_is_solid(map, hi_col + 1, row)) {
        hi_col++;
    }
    const int lo = origin_x + lo_col * TILE_SIZE;
    const int hi = origin_x + (hi_col + 1) * TILE_SIZE;

    int x = origin_x + to_pixel(feet_x) - src->w / 2;
    int left = 0;
    int width = src->w;
    if (x < lo) {
        left = lo - x;
        width -= left;
        x = lo;
    }
    if (x + width > hi) {
        width = hi - x;
    }
    if (width <= 0) {
        return;
    }

    const SDL_Rect part = { src->x + left, src->y, width, src->h };
    const SDL_Rect dst = { x, row * TILE_SIZE, width, src->h };
    SDL_SetTextureAlphaMod(sheet->atlas, (Uint8)(alpha < 24 ? 24 : alpha));
    SDL_RenderCopy(renderer, sheet->atlas, &part, &dst);
    SDL_SetTextureAlphaMod(sheet->atlas, 255);
}

static void draw_player_shadow(SDL_Renderer *renderer,
                               const SpriteSheet *sheet, const Game *game,
                               int origin_x)
{
    const Body *body = &game->player.body;
    draw_shadow_under(renderer, sheet, &game->map,
                      body->pos.x + body->size.x / 2.0f,
                      body->pos.y + body->size.y, origin_x);
}

/* ---- Penguins ----------------------------------------------------------- */

/* Which frame a penguin shows: a waddle while it walks, wide eyes when hit. */
static PenguinFrame penguin_frame(const Enemy *enemy)
{
    if (enemy->state != ENEMY_WALKING) {
        return PENGUIN_HURT;
    }
    if (fabsf(enemy->body.vel.x) < 6.0f) {
        return PENGUIN_STAND;
    }
    const int phase = (int)(enemy->walk_distance / 4.0f) & 3;
    return phase == 0 ? PENGUIN_STEP_A : (phase == 2 ? PENGUIN_STEP_B
                                                      : PENGUIN_STAND);
}

/* Three little stars circling a dazed penguin's head. */
static void draw_daze_stars(SDL_Renderer *renderer, const Enemy *enemy,
                            int origin_x)
{
    const float spun = (ENEMY_DAZE_TIME - enemy->timer) * 9.0f;
    const int cx = origin_x + to_pixel(enemy->body.pos.x + enemy->body.size.x / 2.0f);
    const int top = to_pixel(enemy->body.pos.y) - 4;
    for (int i = 0; i < 3; i++) {
        const float angle = spun + (float)i * 2.0944f;
        const int x = cx + (int)floorf(cosf(angle) * (enemy->body.size.x * 0.5f + 3.0f));
        const int y = top + (int)floorf(sinf(angle) * 3.0f);
        const bool front = sinf(angle) > 0.0f;
        if (front) {                                /* a plus-shaped star */
            fill_square(renderer, 0xffe27a, x - 1, y, 3);
            fill_square(renderer, 0xffe27a, x, y - 1, 1);
            fill_square(renderer, 0xffe27a, x, y + 3, 1);
            fill_square(renderer, 0xfff6c8, x, y + 1, 1);
        } else {
            fill_square(renderer, 0xc9a63c, x, y, 2);
        }
    }
}

static void draw_enemies(SDL_Renderer *renderer, const SpriteSheet *sheet,
                         const Game *game, const Fx *fx, int origin_x,
                         int view_w)
{
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *enemy = &game->enemies.items[i];
        const Body *body = &enemy->body;
        if (!enemy->active || origin_x + to_pixel(body->pos.x) > view_w + 40 ||
            origin_x + to_pixel(body->pos.x + body->size.x) < -40) {
            continue;
        }
        draw_shadow_under(renderer, sheet, &game->map,
                          body->pos.x + body->size.x / 2.0f,
                          body->pos.y + body->size.y, origin_x);

        const SDL_Rect *src = &sheet->rects[sprite_penguin(enemy->size,
                                                           penguin_frame(enemy))];
        const bool flip = enemy->facing == FACING_LEFT;
        if (enemy->state == ENEMY_FLYING) {
            /* Tumbling end over end, a quarter turn at a time. */
            const int quarter = (int)(enemy->timer * (enemy->banished ? 20.0f : 13.0f)) % 4;
            const SDL_Rect dst = {
                origin_x + to_pixel(body->pos.x + body->size.x / 2.0f) - src->w / 2,
                to_pixel(body->pos.y + body->size.y / 2.0f) - src->h / 2,
                src->w, src->h };
            SDL_RenderCopyEx(renderer, sheet->atlas, src, &dst,
                             (double)((float)enemy->thrown_dir * 90.0f * (float)quarter),
                             NULL, flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
            continue;
        }
        const int ride = to_pixel(fx_support_lift(fx, &game->map,
                                                  body_rect(body)));
        lift_begin(renderer, ride, view_w);
        draw_sprite(renderer, sheet,
                    sprite_penguin(enemy->size, penguin_frame(enemy)),
                    origin_x + to_pixel(body->pos.x) - PENGUIN_PAD_X,
                    to_pixel(body->pos.y) - PENGUIN_PAD_Y, flip);
        if (enemy->state == ENEMY_DAZED) {
            draw_daze_stars(renderer, enemy, origin_x);
        }
        lift_end(renderer, ride);
    }
}

/* ---- Effects ------------------------------------------------------------ */

/* The colours a sparkle can take (indexed by Tint). */
static const uint32_t k_tint_rgb[TINT_COUNT] = {
    [TINT_SNOW] = 0xf2f8ff, [TINT_GOLD] = 0xffd84a, [TINT_RED] = 0xff5a4a,
    [TINT_GREEN] = 0x5fe07c, [TINT_ICE] = 0xa6d2ff,
    /* the colours of the present boxes themselves: their glow and smoke */
    [TINT_BOX_0] = 0xe0352b, [TINT_BOX_1] = 0x2f9a4a, [TINT_BOX_2] = 0x4a7de0,
};

/* Fading in whole steps, not smoothly: four levels is plenty at this size. */
static int fade_alpha(float progress, int max_alpha)
{
    const int steps = (int)((1.0f - progress) * 4.0f);
    return steps >= 4 ? max_alpha : steps * max_alpha / 4;
}

static void draw_puff(SDL_Renderer *renderer, const SpriteSheet *sheet,
                      const Particle *p, int origin_x, int max_sizes,
                      int max_alpha)
{
    const float t = particle_progress(p);
    const int size = (int)(t * (float)max_sizes);
    const SpriteId id = SPRITE_PUFF_0 + (size >= max_sizes ? max_sizes - 1
                                                           : size);
    const SDL_Rect *src = &sheet->rects[id];
    const SDL_Rect dst = { origin_x + to_pixel(p->pos.x) - src->w / 2,
                           to_pixel(p->pos.y) - src->h / 2, src->w, src->h };
    const int alpha = fade_alpha(t, max_alpha);

    if (alpha > 0) {
        SDL_SetTextureAlphaMod(sheet->atlas, (Uint8)alpha);
        SDL_RenderCopy(renderer, sheet->atlas, src, &dst);
    }
}

static void put_dot(SDL_Renderer *renderer, int x, int y, int w)
{
    const SDL_Rect dot = { x, y, w, w };
    SDL_RenderFillRect(renderer, &dot);
}

static void draw_particles(SDL_Renderer *renderer, const SpriteSheet *sheet,
                           const Fx *fx, int origin_x)
{
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        const Particle *p = &fx->particles[i];
        if (!p->active) {
            continue;
        }
        const float t = particle_progress(p);
        const int x = origin_x + to_pixel(p->pos.x);
        const int y = to_pixel(p->pos.y);

        switch (p->kind) {
        case PARTICLE_PUFF:
            draw_puff(renderer, sheet, p, origin_x, 3, 215);
            break;
        case PARTICLE_BREATH:
            draw_puff(renderer, sheet, p, origin_x, 3, 120);
            break;
        case PARTICLE_SMOKE: {
            /* The white puff, tinted to the box it came off. */
            const uint32_t rgb = k_tint_rgb[p->tint];
            SDL_SetTextureColorMod(sheet->atlas, (Uint8)rgb_r(rgb),
                                   (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb));
            draw_puff(renderer, sheet, p, origin_x, 3, 120);
            SDL_SetTextureColorMod(sheet->atlas, 255, 255, 255);
            break;
        }
        case PARTICLE_FLECK: {
            const int alpha = fade_alpha(t, 240);
            const uint32_t rgb = k_tint_rgb[p->tint];
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb),
                                   (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb),
                                   (Uint8)alpha);
            put_dot(renderer, x, y, t < 0.35f ? 2 : 1);
            break;
        }
        case PARTICLE_SPARKLE: {
            /* A twinkle: dot, cross, dot, ... it never sits still. */
            const int phase = ((int)(p->age * 16.0f) + i) % 3;
            const uint32_t rgb = k_tint_rgb[p->tint];
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
            SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb),
                                   (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb),
                                   (Uint8)fade_alpha(t, 255));
            put_dot(renderer, x, y, 1);
            if (phase == 1) {
                put_dot(renderer, x - 1, y, 1);
                put_dot(renderer, x + 1, y, 1);
                put_dot(renderer, x, y - 1, 1);
                put_dot(renderer, x, y + 1, 1);
            }
            break;
        }
        }
    }
    SDL_SetTextureAlphaMod(sheet->atlas, 255);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

/* Which layers of falling snow to draw: behind the action, or in front of it. */
typedef enum SnowPass {
    SNOW_BEHIND,    /* the far and middle layers */
    SNOW_IN_FRONT   /* the near layer, big flakes drifting past the camera */
} SnowPass;

static void draw_snowfall(SDL_Renderer *renderer, const Fx *fx, int camera_px,
                          SnowPass pass)
{
    static const uint32_t k_flake_rgb[FX_FLAKE_LAYERS] = { 0xa9bde6, 0xdde9fb,
                                                           0xffffff };
    static const int k_flake_alpha[FX_FLAKE_LAYERS] = { 140, 205, 235 };
    const int width = fx->view_w;

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < fx->flake_count; i++) {
        const Flake *f = &fx->flakes[i];
        const bool near_layer = f->layer == FX_FLAKE_LAYERS - 1;
        if (near_layer != (pass == SNOW_IN_FRONT)) {
            continue;
        }
        /* The nearer a flake, the more the camera's movement streams it by. */
        const int shifted = (int)floorf(f->x) -
                            (int)(fx_flake_parallax(f->layer) *
                                  (float)camera_px);
        const int x = ((shifted % width) + width) % width;
        const uint32_t rgb = k_flake_rgb[f->layer];
        SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb),
                               (Uint8)rgb_b(rgb),
                               (Uint8)k_flake_alpha[f->layer]);
        put_dot(renderer, x, (int)f->y, near_layer ? 2 : 1);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

/* A shooting star: a bright head with a tail that fades behind it. */
static void draw_shooting_star(SDL_Renderer *renderer, const ShootingStar *s)
{
    if (!s->active) {
        return;
    }
    const float len = sqrtf(s->vel.x * s->vel.x + s->vel.y * s->vel.y);
    const float ux = s->vel.x / len;
    const float uy = s->vel.y / len;
    const float fade = 1.0f - s->age / 0.75f;

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
    for (int i = 0; i < 14; i++) {
        const float along = (float)i;
        const int alpha = (int)(255.0f * fade * (1.0f - along / 14.0f));
        SDL_SetRenderDrawColor(renderer, 230, 240, 255, (Uint8)alpha);
        put_dot(renderer, to_pixel(s->pos.x - ux * along),
                to_pixel(s->pos.y - uy * along), 1);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

/*
 * ---- The countdown after a fall ----------------------------------------------
 * Big arcade digits in the middle of the screen: a 5x7 bitmap font drawn with
 * a dark outline and a bright face under a lighter top edge. Each number pops
 * in a little larger and settles. (Only digits: there is no other text.)
 */
enum { GLYPH_DOLLAR = 10 };         /* after the ten digits */

static const char *const k_digit_rows[11][7] = {
    { "01110", "10001", "10011", "10101", "11001", "10001", "01110" },
    { "00100", "01100", "00100", "00100", "00100", "00100", "01110" },
    { "01110", "10001", "00001", "00010", "00100", "01000", "11111" },
    { "11110", "00001", "00001", "01110", "00001", "00001", "11110" },
    { "00010", "00110", "01010", "10010", "11111", "00010", "00010" },
    { "11111", "10000", "11110", "00001", "00001", "10001", "01110" },
    { "00110", "01000", "10000", "11110", "10001", "10001", "01110" },
    { "11111", "00001", "00010", "00100", "01000", "01000", "01000" },
    { "01110", "10001", "10001", "01110", "10001", "10001", "01110" },
    { "01110", "10001", "10001", "01111", "00001", "00010", "01100" },
    { "00100", "01111", "10100", "01110", "00101", "11110", "00100" }   /* $ */
};

enum { DIGIT_COLS = 5, DIGIT_ROWS = 7 };

/* One glyph (a digit, or GLYPH_DOLLAR) with its top-left at (x, y), each bitmap
 * pixel `scale` px square. */
static void draw_digit(SDL_Renderer *renderer, int digit, int x, int y, float scale,
                       uint32_t outline, uint32_t face, uint32_t top)
{
    for (int pass = 0; pass < 2; pass++) {
        for (int row = 0; row < DIGIT_ROWS; row++) {
            for (int col = 0; col < DIGIT_COLS; col++) {
                if (k_digit_rows[digit][row][col] != '1') {
                    continue;
                }
                if (pass == 0) {
                    /* The outline: the pixel grown by one screen pixel all round. */
                    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(outline),
                                           (Uint8)rgb_g(outline),
                                           (Uint8)rgb_b(outline), 255);
                    const int grow = scale >= 5.0f ? 2 : 1;
                    const int left = x + (int)lroundf((float)col * scale);
                    const int top_edge = y + (int)lroundf((float)row * scale);
                    const int right = x + (int)lroundf((float)(col + 1) * scale);
                    const int bottom = y + (int)lroundf((float)(row + 1) * scale);
                    const SDL_Rect grown = { left - grow, top_edge - grow,
                                             right - left + 2 * grow,
                                             bottom - top_edge + 2 * grow };
                    SDL_RenderFillRect(renderer, &grown);
                } else {
                    const bool edge = row == 0 || k_digit_rows[digit][row - 1][col] != '1';
                    const uint32_t colour = edge ? top : face;
                    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(colour),
                                           (Uint8)rgb_g(colour), (Uint8)rgb_b(colour),
                                           255);
                    const int left = x + (int)lroundf((float)col * scale);
                    const int top_edge = y + (int)lroundf((float)row * scale);
                    const SDL_Rect box = {
                        left, top_edge,
                        x + (int)lroundf((float)(col + 1) * scale) - left,
                        y + (int)lroundf((float)(row + 1) * scale) - top_edge };
                    SDL_RenderFillRect(renderer, &box);
                }
            }
        }
    }
}

static void draw_respawn_countdown(SDL_Renderer *renderer, const Game *game,
                                   int view_w)
{
    const int seconds = game_respawn_seconds(game);
    if (seconds <= 0) {
        return;
    }
    /* Ticks since this number appeared: it pops in larger and settles. */
    const int into = TICKS_PER_SECOND - 1 -
                     (game->respawn_ticks - 1) % TICKS_PER_SECOND;
    const int scale = into < 4 ? 8 : (into < 8 ? 7 : 6);

    char text[12];
    const int length = SDL_snprintf(text, sizeof text, "%d", seconds);
    const int gap = scale;
    const int width = length * DIGIT_COLS * scale + (length - 1) * gap;
    const int x0 = (view_w - width) / 2;
    const int y0 = (SCREEN_H - DIGIT_ROWS * scale) / 2 - 8;
    for (int i = 0; i < length; i++) {
        draw_digit(renderer, text[i] - '0', x0 + i * (DIGIT_COLS * scale + gap), y0,
                   (float)scale, 0x1a1033u, 0xffc83au, 0xfff3a8u);
    }
}

/*
 * ---- Gold coins and the money counter ---------------------------------------
 * A coin is a little solid thing: a warm glow round it, a shadow on whatever it
 * will land on (smaller and fainter the higher it is, which is what makes the
 * bounce read as depth), its spin drawn as the cylinder turning (see
 * sprites.c), and a twinkle on its face each time it comes round. Blinking, it
 * goes on and off ever quicker.
 */
static void draw_coin_shadow(SDL_Renderer *renderer, const TileMap *map, float x,
                             float feet_y, int origin_x)
{
    const int col = (int)floorf(x / (float)TILE_SIZE);
    int row = (int)floorf(feet_y / (float)TILE_SIZE);
    while (row < map->rows && !tilemap_is_solid(map, col, row)) {
        row++;
    }
    const float height = (float)(row * TILE_SIZE) - feet_y;
    if (row >= map->rows || height < -1.0f || height > 70.0f) {
        return;
    }
    const int alpha = 120 - (int)(height * 1.4f);
    const int half = 5 - (int)(height / 22.0f);
    if (alpha <= 8 || half < 2) {
        return;
    }
    const int cx = origin_x + to_pixel(x);
    const int ground = row * TILE_SIZE;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 10, 12, 40, (Uint8)alpha);
    const SDL_Rect wide = { cx - half, ground - 1, 2 * half, 1 };
    const SDL_Rect narrow = { cx - half + 1, ground - 2, 2 * half - 2, 1 };
    SDL_RenderFillRect(renderer, &wide);
    SDL_RenderFillRect(renderer, &narrow);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

static void draw_coins(SDL_Renderer *renderer, const SpriteSheet *sheet,
                       const Game *game, const Fx *fx, int origin_x, int view_w)
{
    for (int i = 0; i < MAX_COINS; i++) {
        const Coin *coin = &game->coins.items[i];
        if (!coin->active || coin->taken) {
            continue;
        }
        const int cx = origin_x + to_pixel(coin->body.pos.x + coin->body.size.x / 2.0f);
        if (cx < -16 || cx > view_w + 16) {
            continue;
        }
        draw_coin_shadow(renderer, &game->map,
                         coin->body.pos.x + coin->body.size.x / 2.0f,
                         coin->body.pos.y + coin->body.size.y, origin_x);
        if (!coin_is_shown(coin)) {
            continue;
        }
        const int cy = to_pixel(coin->body.pos.y + coin->body.size.y / 2.0f);
        const float shine = 0.5f + 0.5f * sinf(fx->time * 5.0f + (float)i * 1.7f);
        lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, cx, cy,
                      (int)(52.0f + 22.0f * shine));
        const float turn = coin_turn(coin);
        draw_sprite(renderer, sheet, sprite_coin(turn),
                    cx - COIN_SPRITE_SIZE / 2, cy - COIN_SPRITE_SIZE / 2, false);

        /* A four-point twinkle on it as its face comes round to the light. */
        const int step = (int)floorf(turn * (float)COIN_SPIN_FRAMES);
        if (step == COIN_SPIN_FRAMES - 1 || step == 0 ||
            step == COIN_SPIN_FRAMES / 2 - 1 || step == COIN_SPIN_FRAMES / 2) {
            const int sx = cx - 3;
            const int sy = cy - 4;
            const int arm = (step == 0 || step == COIN_SPIN_FRAMES / 2) ? 2 : 1;
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
            SDL_SetRenderDrawColor(renderer, 255, 250, 210, 230);
            put_dot(renderer, sx, sy, 1);
            for (int a = 1; a <= arm; a++) {
                put_dot(renderer, sx - a, sy, 1);
                put_dot(renderer, sx + a, sy, 1);
                put_dot(renderer, sx, sy - a, 1);
                put_dot(renderer, sx, sy + a, 1);
            }
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        }
    }
}

/* "$ 123" in the top-right corner, and the coins flying into it. */
static void draw_money(SDL_Renderer *renderer, const SpriteSheet *sheet,
                       const Fx *fx, int view_w)
{
    /* The counter swells as each coin lands, and flashes white. */
    const float scale = fx->money_pop > 0.55f ? HUD_SWELL : HUD_SCALE;
    const bool flash = fx->money_pop > 0.3f;
    const uint32_t face = flash ? 0xffffffu : 0xffc83au;
    const uint32_t top = flash ? 0xffffffu : 0xfff3a8u;
    const HudMoney hud = hud_money_layout(view_w, fx->money_shown, scale);

    draw_digit(renderer, GLYPH_DOLLAR, hud.dollar_x, hud.y, scale, 0x1a1033u, face, top);
    char text[16];
    (void)SDL_snprintf(text, sizeof text, "%d", fx->money_shown);
    for (int i = 0; text[i] != '\0'; i++) {
        draw_digit(renderer, text[i] - '0', hud.number_x + (int)lroundf((float)(i * (HUD_GLYPH_W + 1)) * scale),
                   hud.y, scale, 0x1a1033u, face, top);
    }

    /* Glints orbiting the "$" as a coin lands. */
    if (fx->money_pop > 0.15f) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
        SDL_SetRenderDrawColor(renderer, 255, 244, 190, (Uint8)(fx->money_pop * 255.0f));
        for (int k = 0; k < 4; k++) {
            const float angle = fx->time * 9.0f + (float)k * 1.5707963f;
            const float reach = 4.0f + 3.0f * (1.0f - fx->money_pop);
            put_dot(renderer, hud.dollar_cx + (int)(cosf(angle) * reach),
                    hud.dollar_cy + (int)(sinf(angle) * reach), 1);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }

    /* The coins on their way: spinning, with a streak of gold behind each. */
    for (int i = 0; i < FX_MAX_FLYERS; i++) {
        const MoneyFlyer *flyer = &fx->flyers[i];
        Vec2 at;
        if (!fx_flyer_position(fx, flyer, &at)) {
            continue;
        }
        for (int k = 4; k >= 1; k--) {
            MoneyFlyer earlier = *flyer;
            earlier.age -= (float)k * 0.022f;
            Vec2 back;
            if (!fx_flyer_position(fx, &earlier, &back)) {
                continue;
            }
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
            SDL_SetRenderDrawColor(renderer, 255, 200, 60, (Uint8)(200 - k * 40));
            put_dot(renderer, (int)back.x - (k < 3 ? 1 : 0), (int)back.y - (k < 3 ? 1 : 0),
                    k < 3 ? 3 : 2);
        }
        lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, (int)at.x, (int)at.y, 90);
        draw_sprite(renderer, sheet, sprite_coin(flyer->age * 3.4f + (float)i * 0.37f),
                    (int)at.x - COIN_SPRITE_SIZE / 2, (int)at.y - COIN_SPRITE_SIZE / 2,
                    false);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void render_game(SDL_Renderer *renderer, const SpriteSheet *sheet,
                 const Game *game, const Fx *fx, bool debug_overlay)
{
    const int view_w = sheet->view_w;
    const int camera_px = to_pixel(game->camera.x);
    const int origin_x = -camera_px;
    const float time = fx->time;

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    backdrop_draw(renderer, &sheet->backdrop, &sheet->lighting, camera_px,
                  time);
    /*
     * The vignette is part of the scenery, so it goes here, under the action.
     * Its dither is fixed to the screen: drawn over Bernie it would sit on his
     * face as a grid of dark spots wherever he stands near an edge.
     */
    lighting_vignette(renderer, &sheet->lighting);
    draw_shooting_star(renderer, &fx->shooting_star);
    draw_snowfall(renderer, fx, camera_px, SNOW_BEHIND);

    if (camera_px < 0) {
        draw_side_walls(renderer, sheet, &game->map, origin_x);
    }
    if (game->has_goal) {
        draw_goal(renderer, sheet, game, origin_x, time);
    }
    draw_present_glows(renderer, sheet, fx, &game->map, origin_x, view_w);
    draw_trees(renderer, sheet, &game->map, &game->trees, origin_x, view_w, false);
    draw_tiles(renderer, sheet, fx, &game->map, origin_x, view_w, time);
    draw_snowmen(renderer, sheet, fx, &game->snowmen, origin_x, view_w);
    const bool down = game_player_down(game);      /* fallen: out of the game */
    if (!down) {
        draw_player_shadow(renderer, sheet, game, origin_x);
    }
    draw_enemies(renderer, sheet, game, fx, origin_x, view_w);
    draw_projectiles(renderer, sheet, &game->projectiles, origin_x);
    draw_projectiles(renderer, sheet, &game->foe_balls, origin_x);
    /* Just shoved, he blinks (and cannot be shoved again until it stops). */
    const bool blink = down ||
                       (((int)(game->player.invulnerable_timer * 16.0f) & 1) != 0 &&
                        game->player.invulnerable_timer > 0.0f);
    const int ride = game->player.on_ground
        ? to_pixel(fx_support_lift(fx, &game->map,
                                   body_rect(&game->player.body))) : 0;
    if (!blink) {
        lift_begin(renderer, ride, view_w);
        draw_held_cane(renderer, sheet, &game->player, &fx->bernie, origin_x, true);
        draw_player(renderer, sheet, &game->player, &fx->bernie, origin_x);
        lift_end(renderer, ride);
    }
    draw_debris(renderer, sheet, &game->debris, fx, origin_x);
    draw_coins(renderer, sheet, game, fx, origin_x, view_w);
    /* The blade in his hand cuts through the pieces it has just made. */
    if (!blink) {
        lift_begin(renderer, ride, view_w);
        draw_held_cane(renderer, sheet, &game->player, &fx->bernie, origin_x, false);
        /* Always in front: of him, and of any cane drawn just before it. */
        draw_held_boomerang(renderer, sheet, &game->player, &fx->bernie, origin_x,
                            time);
        lift_end(renderer, ride);
    }
    /* In the air it is in front of him, and of the pieces it has made. */
    draw_boomerang_flight(renderer, sheet, game, fx, origin_x);
    /* A cane planted in the snow is in front of him and of the one in his hand. */
    draw_canes(renderer, sheet, &game->canes, origin_x, view_w);
    draw_boomerang_item(renderer, sheet, &game->boomerang_item, origin_x, view_w, time);
    /*
     * Trees in front go over everything of his, the cane in his hand and the
     * pieces his blows make included: all of it is behind the tree with him.
     */
    draw_trees(renderer, sheet, &game->map, &game->trees, origin_x, view_w, true);
    draw_particles(renderer, sheet, fx, origin_x);
    if (game->has_goal) {
        draw_goal_glow(renderer, sheet, game, origin_x, time);
    }

    draw_snowfall(renderer, fx, camera_px, SNOW_IN_FRONT);
    draw_respawn_countdown(renderer, game, view_w);
    draw_money(renderer, sheet, fx, view_w);

    if (debug_overlay) {
        draw_debug(renderer, game, origin_x, view_w);
    }
}
