/*
 * draw_snowman.[ch] - Snowmen, put together every frame from sprite parts and
 *   the pose snowman_pose() gives.
 */
#include "render/draw_snowman.h"

#include "render/draw_scarf.h"
#include "render/draw_util.h"
#include "render/paint.h"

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

void draw_snowmen(SDL_Renderer *renderer, const SpriteSheet *sheet,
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
