/*
 * draw_cannon.[ch] - The Peppermint Pop Cannon (see draw_cannon.h).
 */
#include "render/draw_cannon.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "player/player_boomerang.h"
#include "presentation/fx_fireball.h"
#include "render/draw_util.h"

#define OUTLINE      0x40101e
#define PAPER_RED    0xe0303a
#define PAPER_LIGHT  0xff6b6e
#define PAPER_DARK   0x9c1c2e
#define CREAM        0xfff6ea
#define CREAM_DARK   0xd9c4bd
#define MINT         0x8fe3b0
#define MINT_DARK    0x3fae78
#define MINT_LIGHT   0xd8ffe8
#define PINK         0xffc4e2

/* ---- The gift box ----------------------------------------------------------------------- */

static void paint_box(SDL_Renderer *renderer, int cx, int foot, float time)
{
    const int w = 12;
    const int h = 10;
    const int x = cx - w / 2;
    const int y = foot - h;
    fill_row(renderer, x - 1, y - 1, w + 2, OUTLINE);
    for (int row = 0; row < h; row++) {
        fill_row(renderer, x - 1, y + row, w + 2, OUTLINE);
        fill_row(renderer, x, y + row, w, PAPER_RED);
        fill_square(renderer, PAPER_LIGHT, x + w - 2, y + row, 1);                 /* the lit right edge */
        fill_square(renderer, PAPER_DARK, x, y + row, 1);
    }
    fill_row(renderer, x - 1, y + h, w + 2, OUTLINE);
    for (int row = 1; row < h; row += 3) {                                         /* cream dots on the paper */
        for (int col = 2 + (row / 3) % 2 * 2; col < w - 2; col += 4) {
            fill_square(renderer, CREAM, x + col, y + row + 1, 1);
        }
    }
    fill_row(renderer, x, y + h / 2 - 1, w, MINT);                                 /* the ribbon, round and down */
    fill_row(renderer, x, y + h / 2, w, MINT_DARK);
    for (int row = 0; row < h; row++) {
        fill_square(renderer, MINT, cx - 1, y + row, 1);
        fill_square(renderer, MINT_DARK, cx, y + row, 1);
    }
    /* The bow. */
    fill_row(renderer, cx - 4, y - 4, 3, OUTLINE);
    fill_row(renderer, cx + 1, y - 4, 3, OUTLINE);
    fill_row(renderer, cx - 3, y - 3, 2, MINT);
    fill_row(renderer, cx + 1, y - 3, 2, MINT);
    fill_row(renderer, cx - 4, y - 2, 8, OUTLINE);
    fill_row(renderer, cx - 3, y - 2, 6, MINT_LIGHT);
    fill_square(renderer, MINT_DARK, cx - 1, y - 1, 2);
    /* A twinkle that comes and goes over it. */
    const int phase = (int)floorf(time * 3.0f) % 3;
    const int sx = cx + (phase == 0 ? -6 : phase == 1 ? 6 : 0);
    const int sy = y - 6 - (phase == 2 ? 2 : 0);
    fill_square(renderer, CREAM, sx, sy, 1);
    fill_square(renderer, MINT_LIGHT, sx - 1, sy, 1);
    fill_square(renderer, MINT_LIGHT, sx + 1, sy, 1);
    fill_square(renderer, MINT_LIGHT, sx, sy - 1, 1);
    fill_square(renderer, MINT_LIGHT, sx, sy + 1, 1);
}

void draw_cannon_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time)
{
    if (!item->active || !item->cannon) {
        return;
    }
    const int x = origin_x + to_pixel(item->base.x);
    if (x > view_w + 12 || x < -12) {
        return;
    }
    const int floor_y = to_pixel(item->base.y);
    const int hover = (int)floorf(1.5f + 1.5f * sinf(time * 2.4f + item->base.x));
    const float shimmer = 0.5f + 0.5f * sinf(time * 3.1f);
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, x, floor_y - 12 - hover, (int)(150.0f + 40.0f * shimmer));
    fill_row(renderer, x - 5, floor_y - 2, 10, 0x6a4a3a);                         /* the cocoa stone it hovers over */
    fill_row(renderer, x - 4, floor_y - 3, 8, 0x8a6650);
    fill_row(renderer, x - 3, floor_y - 3, 3, 0xb08a68);
    paint_box(renderer, x, floor_y - 3 - hover, time);
}

/* ---- On his fist ------------------------------------------------------------------------- */

static void paint_barrel(SDL_Renderer *renderer, int hx, int hy, int dir, float recoil, float charge, float time)
{
    const int length = 12;
    const int rows = 6;
    const int back = (int)floorf((float)dir * -recoil + 0.5f);
    for (int i = -1; i <= length; i++) {                                           /* the outline, the whole barrel round */
        for (int r = -1; r <= rows; r++) {
            const bool edge = i < 0 || i >= length || r < 0 || r >= rows;
            const int x = hx + back + dir * (i - 4);
            if (edge && !((i < 0 || i >= length) && (r < 0 || r >= rows))) {
                fill_square(renderer, OUTLINE, x, hy + r - 3, 1);
            }
        }
    }
    for (int i = 0; i < length; i++) {
        const int x = hx + back + dir * (i - 4);
        for (int r = 0; r < rows; r++) {
            uint32_t colour = ((i + r) / 3) % 2 == 0 ? PAPER_RED : CREAM;
            if (i >= length - 2) {
                colour = r == 0 || r == rows - 1 ? MINT_DARK : MINT;                 /* the muzzle ring */
            } else if (r == 0) {
                colour = colour == PAPER_RED ? PAPER_LIGHT : CREAM;                  /* lit from the top */
            } else if (r >= rows - 1) {
                colour = colour == PAPER_RED ? PAPER_DARK : CREAM_DARK;
            }
            fill_square(renderer, colour, x, hy + r - 3, 1);
        }
    }
    /* The muzzle flares a pixel over and under the barrel, and a cream cap closes the back. */
    for (int i = length - 2; i < length; i++) {
        const int x = hx + back + dir * (i - 4);
        fill_square(renderer, OUTLINE, x, hy - 5, 1);
        fill_square(renderer, OUTLINE, x, hy + rows - 3 + 1, 1);
        fill_square(renderer, i == length - 2 ? MINT : MINT_LIGHT, x, hy - 4, 1);
        fill_square(renderer, MINT_DARK, x, hy + rows - 3, 1);
    }
    for (int r = 0; r < rows; r++) {
        fill_square(renderer, r < 2 ? CREAM : CREAM_DARK, hx + back + dir * -4, hy + r - 3, 1);
    }
    /* The charge: sparkle gathering at the muzzle, tighter as it fills, a flash when it is full. */
    if (charge > 0.0f) {
        const int mx = hx + back + dir * (length - 4);
        const int radius = 7 - (int)(5.0f * clampf(charge, 0.0f, 1.0f));
        const int count = 4 + (int)(4.0f * charge);
        for (int k = 0; k < count; k++) {
            const float angle = time * 9.0f + (float)k * 6.2832f / (float)count;
            fill_square(renderer, k % 2 == 0 ? MINT_LIGHT : PINK, mx + (int)(cosf(angle) * (float)radius), hy + (int)(sinf(angle) * (float)radius), 1);
        }
        if (charge >= 1.0f) {
            fill_square(renderer, CREAM, mx + dir, hy - 1, 3);
            fill_square(renderer, MINT_LIGHT, mx + dir + 1, hy, 1);
        }
    }
}

void draw_held_cannon(SDL_Renderer *renderer, const SpriteSheet *sheet, const Player *player, int origin_x, float time)
{
    if (!player->has_lantern || !player->lantern_is_cannon) {
        return;
    }
    const Vec2 hand = player_boomerang_hand(player);
    float recoil = 0.0f;
    if (player->lantern_cast) {
        const float elapsed = PLAYER_PUNCH_DURATION - player->punch_timer;
        recoil = 3.0f * sinf(3.14159f * fminf(elapsed / 0.2f, 1.0f));
    }
    const float charge = player->cannon_charging ? clampf(player->cannon_charge / CANNON_CHARGE_TIME, 0.0f, 1.0f) : 0.0f;
    const int hx = origin_x + to_pixel(hand.x);
    const int hy = to_pixel(hand.y);
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, hx + (int)player->facing * 5, hy, player->lantern_cast ? 150 : 70 + (int)(110.0f * charge));
    paint_barrel(renderer, hx, hy, (int)player->facing, recoil, charge, time);
}

/* ---- The shots --------------------------------------------------------------------------- */

/* The disc: a spinning peppermint wheel, four wedges of red and cream, a dark rim, a mint glint. */
static void paint_disc(SDL_Renderer *renderer, int cx, int cy, float time)
{
    const int radius = 4;
    const float spin = time * 16.0f;
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            const float r = hypotf((float)dx, (float)dy);
            if (r > (float)radius + 0.4f) {
                continue;
            }
            uint32_t colour = OUTLINE;
            if (r <= (float)radius - 0.8f) {
                const float angle = atan2f((float)dy, (float)dx) + spin;
                colour = ((int)floorf(angle / 1.5708f + 64.0f) & 1) ? CREAM : PAPER_RED;
            }
            fill_square(renderer, colour, cx + dx, cy + dy, 1);
        }
    }
    fill_square(renderer, MINT, cx - 1, cy - 1, 2);
    fill_square(renderer, MINT_LIGHT, cx - 2, cy - 2, 1);
}

/* The swirl: a big spiral of mint, cream and pink, turning. */
static void paint_swirl(SDL_Renderer *renderer, int cx, int cy, float time)
{
    const int radius = 7;
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            const float r = hypotf((float)dx, (float)dy);
            if (r > (float)radius + 0.4f) {
                continue;
            }
            uint32_t colour = MINT_DARK;
            if (r <= (float)radius - 1.0f) {
                const float band = r * 0.55f + atan2f((float)dy, (float)dx) * 0.95f - time * 14.0f;
                const int k = ((int)floorf(band + 96.0f)) % 3;
                colour = k == 0 ? MINT : (k == 1 ? CREAM : PINK);
            }
            fill_square(renderer, colour, cx + dx, cy + dy, 1);
        }
    }
    fill_square(renderer, MINT_LIGHT, cx - 3, cy - 4, 2);
}

void draw_cannon_shot(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx, int origin_x, float time)
{
    const Fireball *ball = &game->fireball;
    const Rect box = fireball_rect(ball);
    const int cx = origin_x + to_pixel(box.x + box.w / 2.0f);
    const int cy = to_pixel(box.y + box.h / 2.0f);
    if (ball->state == FIREBALL_FLARE) {
        const float t = ball->age / FIREBALL_BURST_TIME;
        const int radius = 3 + (int)(t * 8.0f);
        for (int i = 0; i < 12; i++) {                                              /* a ring of sparkles, growing as it thins */
            const float angle = (float)i * 0.5236f;
            fill_square(renderer, i % 3 == 0 ? PINK : (i % 3 == 1 ? MINT : CREAM), cx + (int)(cosf(angle) * (float)radius), cy + (int)(sinf(angle) * (float)radius), t < 0.5f ? 2 : 1);
        }
        lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, cx, cy, (int)(180.0f * (1.0f - t)));
        return;
    }
    for (int age = FX_FIRE_TRAIL - 1; age >= 1; age--) {                            /* a trail of glitter */
        Vec2 at;
        if (!fx_fireball_trail(fx, age, &at) || age > 9) {
            continue;
        }
        const int size = age < 3 ? 3 : (age < 6 ? 2 : 1);
        fill_square(renderer, age % 2 == 0 ? MINT : PINK, origin_x + to_pixel(at.x) - size / 2, to_pixel(at.y) - size / 2 + (int)(2.0f * sinf(time * 25.0f + (float)age)), size);
    }
    lighting_glow(renderer, &sheet->lighting, ball->kind == FIREBALL_SWIRL ? GLOW_ICE : GLOW_GOLD, cx, cy, ball->kind == FIREBALL_SWIRL ? 150 : 110);   /* the light first: the shot stays crisp on top of it */
    if (ball->kind == FIREBALL_SWIRL) {
        paint_swirl(renderer, cx, cy, time);
    } else {
        paint_disc(renderer, cx, cy, time);
    }
}
