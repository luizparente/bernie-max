/*
 * draw_kite_scouts.[ch] - The Snow Fort's Kite Scouts and their bombs (see draw_kite_scouts.h).
 */
#include "render/draw_kite_scouts.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/kite_art.h"
#include "render/shape_art.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"

#define OUTLINE     0x141830
#define MID_UP      15          /* the box's middle is this far above the soles */
#define X0          (-24)       /* where the art's first column is, px ahead of the middle */
#define UP_TOP      32
#define TILT_SCALE  3.0f        /* rocking: the lean at its fullest (the top moves 2 px a unit) */
#define POUCH_X     4           /* the pouch sits this far ahead of the soldier... */
#define POUCH_UP    3           /* ...and this high over his soles (it is 3 x 3) */
#define POUCH_SWING 3           /* ...and swings this much further out before the drop */

static void draw_pouch(float amount)
{
    const int out = (int)lroundf(amount * (float)POUCH_SWING);
    for (int dy = 0; dy < 3; dy++) {
        for (int dx = 0; dx < 3; dx++) {
            const uint32_t colour = (dx == 0 || dy == 2) ? 0x9a2e28 : ((dx == 1 && dy == 0) ? 0xf0c850 : 0xe0533a);
            shape_art_dot(MID_UP, 1, POUCH_X + out + dx, POUCH_UP + 2 - dy - (amount > 0.0f ? 1 : 0), (int)colour, 0, 0);
        }
    }
}

void draw_kite_scout_at(SDL_Renderer *renderer, const KiteScout *scout, int sx, int sy)
{
    const KitePose pose = kite_pose(scout);
    const int variant = scout->variant % KITE_VARIANTS;
    const SDL_Rect box = { sx - KITE_RADIUS, sy - MID_UP - KITE_RADIUS, 2 * KITE_RADIUS + 1, 2 * KITE_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, pose.glide);
    }
    shape_begin(KITE_RADIUS);
    const ShapeArt *frame = (((int)(pose.glide * 1.2f)) & 1) == 0 ? &art_kite_flutter_a : &art_kite_flutter_b;
    const WreckKey *keys = variant == 0 ? k_kite_keys_0 : (variant == 1 ? k_kite_keys_1 : k_kite_keys_2);
    shape_art_stamp(frame, keys, MID_UP, scout->facing, X0, UP_TOP, pose.rock * TILT_SCALE, 0, 0);
    draw_pouch(pose.pouch);
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 40);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, (uint32_t)variant, pose.glide);
    }
}

void draw_kite_bomb_at(SDL_Renderer *renderer, const KiteBomb *bomb, int sx, int sy)
{
    if (!bomb->burst) {                                                         /* the ball: shaded from the upper right, a spark on its fuse */
        static const char *const rows[8] = { "..wWWw..", ".wWWWws.", "wWWWwwss", "WWWwwsSS", "wWwwsSSd", "wwwsSSdd", ".wsSSdd.", "..sddd.." };
        for (int y = 0; y < 8; y++) {
            for (int x = 0; x < 8; x++) {
                const char ch = rows[y][x];
                const uint32_t rgb = ch == 'W' ? 0xf4faff : (ch == 'w' ? 0xdce8f4 : (ch == 's' ? 0xb4c8e0 : (ch == 'S' ? 0x8aa0c4 : 0x6c7ea8)));
                if (ch != '.') {
                    fill_square(renderer, rgb, sx + x, sy + y, 1);
                }
            }
        }
        const int blink = (int)(bomb->timer * 18.0f) & 1;
        fill_square(renderer, blink ? 0xfff0a0 : 0xf08a30, sx + 5, sy - 1, 1);
        fill_square(renderer, 0x6a4a2c, sx + 4, sy, 1);
        return;
    }
    const float u = bomb->timer / KITE_BOMB_PUFF_TIME;                          /* the puff: flecks of snow thrown out, thinning as they go */
    for (int i = 0; i < 14; i++) {
        const float angle = (float)i * 0.449f + 0.3f * (float)(i % 3);
        const float speed = 3.0f + (float)((i * 5) % 6) * 1.3f;
        const int px = sx + 4 + (int)lroundf(cosf(angle) * speed * (0.35f + u));
        const int py = sy + 4 + (int)lroundf(sinf(angle) * speed * (0.35f + u) * 0.75f) - (int)(6.0f * u);
        if (u < 0.55f || (i + (int)(u * 10.0f)) % 3 != 0) {
            fill_square(renderer, i % 2 == 0 ? 0xf4faff : 0xb4c8e0, px, py, i % 4 == 0 ? 2 : 1);
        }
    }
}

void draw_kite_scouts(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_KITE_SCOUTS; i++) {
        const KiteScout *scout = &game->fort.kites.items[i];
        if (!scout->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(scout->body.pos.x + scout->body.size.x / 2.0f);
        if (sx < -KITE_RADIUS - 2 || sx > view_w + KITE_RADIUS + 2) {
            continue;
        }
        if (scout->state == KITE_FLUNG) {
            tumble_begin(sx, to_pixel(scout->body.pos.y + scout->body.size.y / 2.0f), tumble_quarters(scout->timer, scout->body.vel.x));
        }
        draw_kite_scout_at(renderer, scout, sx, to_pixel(scout->body.pos.y + scout->body.size.y));
        tumble_end();
    }
    for (int i = 0; i < MAX_KITE_BOMBS; i++) {
        const KiteBomb *bomb = &game->fort.kites.bombs[i];
        if (bomb->active) {
            draw_kite_bomb_at(renderer, bomb, origin_x + to_pixel(bomb->pos.x), to_pixel(bomb->pos.y));
        }
    }
}
