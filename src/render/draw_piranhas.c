/*
 * draw_piranhas.[ch] - Arctic Falls' Icefang Piranhas (see draw_piranhas.h).
 */
#include "render/draw_piranhas.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/paint.h"
#include "render/part_shapes.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"

#define OUTLINE  0x08141f
#define MID_UP   5              /* the box's middle is this far above its bottom */
#define BACK     0x2c5f8c
#define SIDE     0x86bcd8
#define BELLY_C  0xe6f4fa
#define FIN      0x4f90c0
#define EYE_RED  0xff4a3a
#define TOOTH    0xffffff
#define SHADOW   0x0b3a52
#define RIPPLE   0xcdf4ff

static int colour_at(float arc, float x, float up, int *depth, int *group)
{
    const float sample = up + arc * 0.5f * x;                          /* the nose follows the arc: rising lifts it */
    *depth = 0;
    *group = 0;
    if (part_in_ellipse(x, sample, 3.6f, 6.3f, 1.5f, 1.5f)) {
        return x > 3.9f && sample > 6.5f ? 0xffffff : (part_in_ellipse(x, sample, 3.9f, 6.3f, 0.7f, 0.8f) ? 0x120808 : EYE_RED);       /* the eye: red, with a black pupil and a glint */
    }
    *depth = 1;
    *group = 1;
    /* The jaw: open, a row of icicle teeth top and bottom. */
    if (part_in_rect(x, sample, 5.4f, 2.6f, 8.2f, 5.0f)) {
        const bool tooth = (((int)floorf(x * 1.5f + 8.0f)) & 1) == 0;
        return tooth && (sample > 4.2f || sample < 3.4f) ? TOOTH : 0x5a1020;
    }
    *depth = 2;
    *group = 2;
    if (part_in_ellipse(x, sample, 0.0f, 4.6f, 7.0f, 3.9f)) {
        const float edge = (sample - 4.6f) / 3.9f;
        return edge > 0.35f ? (int)part_tone(BACK, x, sample, 0.0f, 4.6f, 7.0f, 3.9f) : (edge < -0.4f ? BELLY_C : (int)part_tone(SIDE, x, sample, 0.0f, 4.6f, 7.0f, 3.9f));
    }
    *depth = 3;
    *group = 3;
    /* The dorsal fin, three spikes; the tail, a forked fan behind; the belly fin. */
    if (part_near_stroke(x, sample, -1.0f, 8.0f, -2.0f, 10.4f, 0.7f) || part_near_stroke(x, sample, 1.2f, 8.2f, 1.2f, 10.8f, 0.7f) || part_near_stroke(x, sample, 3.0f, 8.0f, 4.0f, 10.0f, 0.6f)) {
        return FIN;
    }
    if (part_near_stroke(x, sample, -6.6f, 4.6f, -10.2f, 8.4f, 1.0f) || part_near_stroke(x, sample, -6.6f, 4.6f, -10.2f, 1.0f, 1.0f)) {
        return FIN;
    }
    if (part_near_stroke(x, sample, 0.0f, 1.2f, -2.0f, -0.6f, 0.7f)) {
        return FIN;
    }
    return SHAPE_NO_COLOUR;
}

void draw_piranha_at(SDL_Renderer *renderer, const Piranha *piranha, int sx, int sy)
{
    const PiranhaPose pose = piranha_pose(piranha);
    const int dir = piranha->facing;
    const SDL_Rect box = { sx - PIRANHA_RADIUS, sy - MID_UP - PIRANHA_RADIUS, 2 * PIRANHA_RADIUS + 1, 2 * PIRANHA_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, piranha->home_x);
    }
    shape_begin(PIRANHA_RADIUS);
    for (int iy = -PIRANHA_RADIUS; iy <= PIRANHA_RADIUS; iy++) {
        for (int ix = -PIRANHA_RADIUS; ix <= PIRANHA_RADIUS; ix++) {
            int depth;
            int group;
            const int colour = colour_at(pose.arc, ((float)ix + 0.5f) * (float)dir, (float)(MID_UP - iy) - 0.5f, &depth, &group);
            if (colour != SHAPE_NO_COLOUR) {
                shape_set(ix, iy, colour, depth, group);
                /* Where the fins grow out of the body: no line of the body's across their roots. */
                const float x = ((float)ix + 0.5f) * (float)dir;
                const float sample = (float)(MID_UP - iy) - 0.5f + pose.arc * 0.5f * x;
                if (group == 2 && (part_in_ellipse(x, sample, -0.4f, 8.2f, 3.6f, 1.4f) || part_in_ellipse(x, sample, -6.6f, 4.6f, 1.8f, 1.8f) || part_in_ellipse(x, sample, 0.0f, 1.2f, 1.2f, 1.2f))) {
                    shape_joint(ix, iy, group);
                }
            }
        }
    }
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 46);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, 1u, piranha->home_x);
    }
}

void draw_piranha_ripple(SDL_Renderer *renderer, const Piranha *piranha, int sx, int sy)
{
    const PiranhaPose pose = piranha_pose(piranha);
    for (int dx = -9; dx <= 9; dx++) {                                              /* the shadow swimming up under the surface: a dithered dark oval that grows */
        const float shape = 1.0f - (float)(dx * dx) / 100.0f;
        for (int dy = 1; dy <= 6; dy++) {
            const float depth = (float)dy / 7.0f;
            if (shape > depth * 1.2f && (float)bayer4(sx + dx, sy + dy) < pose.ripple * 14.0f * (1.0f - depth)) {
                fill_square(renderer, SHADOW, sx + dx, sy + dy, 1);
            }
        }
    }
    for (int ring = 0; ring < 2; ring++) {                                          /* rings spread on the surface */
        const float r = 3.0f + pose.ripple * 9.0f + (float)ring * 4.0f;
        if (r > 4.0f + (float)ring * 4.0f) {
            for (int dx = -(int)r; dx <= (int)r; dx++) {
                if (abs(dx) >= (int)r - 1 || ((dx + ring) & 1) == 0) {
                    fill_square(renderer, RIPPLE, sx + dx, sy + (abs(dx) >= (int)r - 1 ? 0 : -1), 1);
                }
            }
        }
    }
}

void draw_piranhas(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_PIRANHAS; i++) {
        const Piranha *piranha = &game->falls.piranhas.items[i];
        if (!piranha->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(piranha->body.pos.x + piranha->body.size.x / 2.0f);
        if (sx < -PIRANHA_RADIUS - 2 || sx > view_w + PIRANHA_RADIUS + 2) {
            continue;
        }
        if (piranha->state == PIRANHA_RIPPLING) {
            draw_piranha_ripple(renderer, piranha, sx, to_pixel(piranha->water_y));
        } else if (piranha->state == PIRANHA_LEAPING || piranha->state == PIRANHA_FLUNG) {
            if (piranha->state == PIRANHA_FLUNG) {
                tumble_begin(sx, to_pixel(piranha->body.pos.y + piranha->body.size.y / 2.0f), tumble_quarters(piranha->timer, piranha->body.vel.x));
            }
            draw_piranha_at(renderer, piranha, sx, to_pixel(piranha->body.pos.y + piranha->body.size.y));
            tumble_end();
        }
    }
}
