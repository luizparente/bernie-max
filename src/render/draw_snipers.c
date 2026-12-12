/*
 * draw_snipers.[ch] - Gingerbread Village's Icing Snipers (see draw_snipers.h).
 */
#include "render/draw_snipers.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"

#define COOKIE        0xb9762f
#define COOKIE_LIGHT  0xdc9d4c
#define COOKIE_SHADE  0x8a4f20
#define OUTLINE       0x3a1d0d
#define ICING         0xfff4e2
#define ICING_SHADE   0xdac7b4
#define CANDY_RED     0xe0383c
#define CANDY_RED_LO  0xa8242c
#define RAISIN        0x2a1420
#define TIP_GOLD      0xf0b238

#define GOO           0xffc4e2     /* the blobs' and patches' icing: pink, so it shows on the white street */
#define GOO_SHADE     0xe58ab6
#define GOO_DARK      0xa8487a

#define NONE (-1)

/* A rectangle of the picture, x right of the middle and y up from the feet (negative: above), in a colour. */
typedef struct Block {
    int x, y, w, h;
    uint32_t colour;
} Block;

/* The soldier, front to back: the first block with the pixel in it gives the colour. `kick` pulls the bag back a pixel or two. */
static int colour_at(int x, int y, int kick, int leg)
{
    const Block blocks[] = {
        /* the shako: a red cap with a white band and a gold button on top */
        { -2, -22, 4, 1, TIP_GOLD }, { -4, -21, 8, 2, CANDY_RED }, { -4, -19, 8, 1, ICING },
        /* the eyes (raisins) and the smile, on the side he faces */
        { 0, -17, 2, 2, RAISIN }, { 3, -17, 1, 2, RAISIN }, { 0, -14, 4, 1, ICING },
        /* the head */
        { 0, -18, 3, 1, RAISIN },
        { -4, -18, 8, 6, COOKIE_LIGHT },
        /* the icing bag: a tube held out front, with its tip */
        { 3 - kick, -12, 7, 3, ICING }, { 3 - kick, -9, 7, 1, ICING_SHADE }, { 10 - kick, -12, 2, 2, TIP_GOLD },
        /* the near arm across the chest, in a white cuff */
        { 0, -11, 4, 3, COOKIE }, { 3, -11, 1, 3, ICING },
        /* the buttons and the belt of the coat */
        { -1, -11, 1, 1, CANDY_RED }, { -1, -9, 1, 1, CANDY_RED }, { -5, -7, 10, 1, ICING }, { -5, -6, 10, 1, CANDY_RED_LO },
        /* the coat */
        { -5, -12, 10, 8, COOKIE },
        /* the legs: one lifts a little as it shifts its weight */
        { -4, -4 - leg, 3, 4 + leg, COOKIE_SHADE }, { 1, -4, 3, 4, COOKIE_SHADE },
        { -4, -3 - leg, 3, 1, ICING }, { 1, -3, 3, 1, ICING },
    };
    for (size_t i = 0; i < sizeof blocks / sizeof blocks[0]; i++) {
        const Block *b = &blocks[i];
        if (x >= b->x && x < b->x + b->w && y >= b->y && y < b->y + b->h) {
            return (int)b->colour;
        }
    }
    return NONE;
}

/* Which picture pixel a screen offset (dx, dy) is: the picture faces right, a soldier that faces left is its mirror. */
static int pixel(int facing, int dx, int dy, int kick, int leg, bool outline)
{
    const int x = facing > 0 ? dx : -dx - 1;
    if (!outline) {
        return colour_at(x, dy, kick, leg);
    }
    const int near = colour_at(x - 1, dy, kick, leg) != NONE || colour_at(x + 1, dy, kick, leg) != NONE ||
                     colour_at(x, dy - 1, kick, leg) != NONE || colour_at(x, dy + 1, kick, leg) != NONE;
    return near ? OUTLINE : NONE;
}

static uint32_t shade(uint32_t rgb, int dx, int dy)
{
    /* The light is at the upper right: a lighter edge up and to the right, darker down and to the left. */
    if ((dx + dy) % 5 == 0 && rgb == COOKIE) {
        return COOKIE_SHADE;
    }
    return rgb;
}

void draw_sniper_at(SDL_Renderer *renderer, const Sniper *sniper, int sx, int sy)
{
    const SniperPose pose = sniper_pose(sniper);
    const int kick = (int)(pose.kick * 3.0f + 0.5f);
    const int leg = (int)(sniper->feet.x) % 7 == 0 ? 1 : 0;
    const SDL_Rect box = { sx - SNIPER_REACH_X, sy - SNIPER_REACH_UP, 2 * SNIPER_REACH_X, SNIPER_REACH_UP + 2 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, sniper->feet.x);
    }
    for (int dy = -SNIPER_REACH_UP; dy <= 0; dy++) {
        for (int dx = -SNIPER_REACH_X; dx < SNIPER_REACH_X; dx++) {
            int colour = pixel(pose.facing, dx, dy, kick, leg, false);
            if (colour == NONE) {
                colour = pixel(pose.facing, dx, dy, kick, leg, true);
            } else {
                colour = (int)shade((uint32_t)colour, dx, dy);
            }
            if (colour == NONE) {
                continue;
            }
            int px = sx + dx;
            int py = sy + dy;
            if (pose.crumble > 0.0f) {                     /* it falls to bits: pixels drop away and scatter */
                const uint32_t grain = rng_hash((uint32_t)(dx * 73856093) ^ (uint32_t)(dy * 19349663));
                if ((float)(grain % 100u) < pose.crumble * 92.0f || colour == OUTLINE) {
                    continue;
                }
                px += (int)((grain >> 8) % 3u) - 1;
                py = mini(py + (int)(pose.crumble * (float)((grain >> 16) % 14u)), sy - 1);
            }
            fill_square(renderer, (uint32_t)colour, px, py, 1);
        }
    }
    frost_end();
    if (pose.frozen > 0.0f) {
        draw_frozen(renderer, box, pose.frozen, (uint32_t)sniper->feet.x, sniper->feet.y);
    }
}

/* A blob of icing: a glossy glob with a short trail of drips behind it. */
static void draw_blob(SDL_Renderer *renderer, const IcingBlob *blob, int sx, int sy)
{
    const float speed = hypotf(blob->vel.x, blob->vel.y);
    const float ux = speed > 0.0f ? blob->vel.x / speed : 0.0f;
    const float uy = speed > 0.0f ? blob->vel.y / speed : 0.0f;
    for (int i = 3; i >= 1; i--) {
        fill_square(renderer, i == 1 ? GOO_SHADE : GOO_DARK, sx - (int)lroundf(ux * (float)i * 3.0f), sy - (int)lroundf(uy * (float)i * 3.0f), i == 3 ? 1 : 2);
    }
    fill_square(renderer, GOO_DARK, sx - 3, sy - 3, 6);
    fill_square(renderer, GOO_SHADE, sx - 2, sy - 2, 4);
    fill_square(renderer, GOO, sx - 2, sy - 2, 3);
    fill_square(renderer, 0xffffff, sx - 1, sy - 2, 1);
}

/* A patch of icing on the street: a low white puddle with a rim, a few bubbles; it shrinks as it dries. */
static void draw_patch(SDL_Renderer *renderer, const StickyPatch *patch, int sx, int sy)
{
    const float dry = clampf(patch->life / 1.5f, 0.0f, 1.0f);
    const int half = (int)(STICKY_PATCH_WIDTH / 2.0f * dry);
    for (int dx = -half; dx <= half; dx++) {
        const bool edge = dx == -half || dx == half;
        fill_square(renderer, edge ? GOO_DARK : GOO, sx + dx, sy - (edge ? 1 : 2), 1);
        fill_square(renderer, GOO_SHADE, sx + dx, sy - 1, 1);
        if (!edge) {
            fill_square(renderer, GOO, sx + dx, sy - 1, 1);
            fill_square(renderer, GOO_DARK, sx + dx, sy, 1);
        }
    }
    const uint32_t grain = rng_hash((uint32_t)patch->x);
    fill_square(renderer, 0xffffff, sx - half / 2 + (int)(grain % 3u), sy - 2, 1);
    fill_square(renderer, 0xffffff, sx + half / 3, sy - 3, 1);
}

void draw_snipers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    const SniperField *field = &game->snipers;
    for (int i = 0; i < MAX_STICKY_PATCHES; i++) {
        const StickyPatch *patch = &field->patches[i];
        const int sx = origin_x + to_pixel(patch->x);
        if (patch->active && sx > -16 && sx < view_w + 16) {
            draw_patch(renderer, patch, sx, to_pixel(patch->y));
        }
    }
    for (int i = 0; i < MAX_SNIPERS; i++) {
        const Sniper *sniper = &field->items[i];
        const int sx = origin_x + to_pixel(sniper->feet.x);
        if (sniper->active && sx > -SNIPER_REACH_X - 2 && sx < view_w + SNIPER_REACH_X + 2) {
            draw_sniper_at(renderer, sniper, sx, to_pixel(sniper->feet.y));
        }
    }
    for (int i = 0; i < MAX_ICING_BLOBS; i++) {
        const IcingBlob *blob = &field->blobs[i];
        const int sx = origin_x + to_pixel(blob->pos.x);
        if (blob->active && !blob->dead && sx > -8 && sx < view_w + 8) {
            draw_blob(renderer, blob, sx, to_pixel(blob->pos.y));
        }
    }
}
