/*
 * draw_harpoon.[ch] - The Narwhal Harpoon (see draw_harpoon.h).
 */
#include "render/draw_harpoon.h"

#include <math.h>
#include <stdlib.h>

#include "core/config.h"
#include "player/player_lantern.h"
#include "render/draw_util.h"
#include "render/harpoon_art.h"
#include "render/lighting.h"
#include "render/paint.h"
#include "render/wreck_art.h"

#define ITEM_BEAM_HEIGHT 70
#define INK        0x0c1822
#define ICE_CORE   0xe8ffff
#define ICE_GLOW   0x6fe4ff

/* The pillar of light over the pickup: dithered icy cyan, widest at the foot, fading and flickering as it climbs. */
static void beacon(SDL_Renderer *renderer, int cx, int base_y, float time)
{
    for (int dy = 0; dy < ITEM_BEAM_HEIGHT; dy++) {
        const float t = (float)dy / (float)ITEM_BEAM_HEIGHT;
        const int half = 7 - (int)(t * 3.0f);
        const float strength = (1.0f - t) * (0.62f + 0.18f * sinf(time * 3.1f + t * 7.0f));
        for (int dx = -half; dx <= half; dx++) {
            const float edge = 1.0f - (float)abs(dx) / (float)(half + 1);
            if ((float)bayer4(cx + dx, base_y - dy) < strength * edge * 16.0f * 1.6f) {
                fill_square(renderer, ((dx + dy) & 3) == 0 ? ICE_CORE : ICE_GLOW, cx + dx, base_y - dy, 1);
            }
        }
    }
}

void draw_harpoon_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time)
{
    if (!item->active || !item->harpoon) {
        return;
    }
    const int cx = origin_x + to_pixel(item->base.x);
    if (cx > view_w + 24 || cx < -24) {
        return;
    }
    const int floor_y = to_pixel(item->base.y);
    const int hover = (int)floorf(1.0f + 1.0f * sinf(time * 2.4f + item->base.x));
    const int top = floor_y - art_harpoon_sled.height - hover;
    beacon(renderer, cx, top + 2, time);
    lighting_glow(renderer, &sheet->lighting, GLOW_SPIRIT, cx, top + 5, (int)(110.0f + 20.0f * sinf(time * 1.9f)));
    wreck_art_draw_inked(renderer, cx - art_harpoon_sled.width / 2, top, art_harpoon_sled.rows, art_harpoon_sled.height, false, k_harpoon_keys, INK);
    for (int k = 0; k < 4; k++) {                                                              /* four glints of frost circle it */
        const float a = time * 1.6f + (float)k * 1.5708f;
        const int x = cx + (int)lroundf(cosf(a) * (19.0f + 2.0f * sinf(time * 2.0f + (float)k)));
        const int y = top + 5 + (int)lroundf(sinf(a) * 8.0f);
        if (((int)floorf(time * 5.0f + (float)k * 1.3f) % 3) != 0) {
            fill_square(renderer, 0xffffff, x, y, 1);
            fill_square(renderer, ICE_GLOW, x + 1, y, 1);
            fill_square(renderer, ICE_GLOW, x - 1, y, 1);
            fill_square(renderer, ICE_GLOW, x, y + 1, 1);
            fill_square(renderer, ICE_GLOW, x, y - 1, 1);
        }
    }
    static const char *const k_marker[6] = { ".NNNNNNN.", "NTTTTTTTN", ".NgggggN.", "..NgggN..", "...NgN...", "....N...." };
    static const WreckKey k_marker_keys[] = { { 'N', 0x0c2a3c }, { 'T', 0xe8ffff }, { 'g', 0x6fe4ff }, { 0, 0 } };
    const int bob = (int)floorf(1.5f + 1.5f * sinf(time * 4.2f));
    wreck_art_draw(renderer, cx - 4, top - 11 - bob, k_marker, 6, false, k_marker_keys);       /* a bobbing arrow: take it */
}

void draw_held_harpoon(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time)
{
    const Player *player = &game->player;
    if (!player->has_lantern || !player->lantern_is_harpoon || fireball_present(&game->fireball)) {
        return;
    }
    const Vec2 hand = player_lantern_hand(player);
    const int x = origin_x + to_pixel(hand.x);
    const int y = to_pixel(hand.y);
    const bool left = player->facing < 0;
    const float charge = player->cannon_charging ? player->cannon_charge / HARPOON_CHARGE_TIME : 0.0f;
    if (charge >= 1.0f) {
        lighting_glow(renderer, &sheet->lighting, GLOW_SPIRIT, x + player->facing * 8, y, (int)(120.0f + 30.0f * sinf(time * 14.0f)));      /* charged: it hums with light */
    }
    wreck_art_draw_inked(renderer, left ? x - art_harpoon.width + 6 : x - 6, y - art_harpoon.height / 2, art_harpoon.rows, art_harpoon.height, left, k_harpoon_keys, INK);
}

void draw_harpoon_flight(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time)
{
    const Fireball *ball = &game->fireball;
    const Rect box = fireball_rect(ball);
    const int cx = origin_x + to_pixel(box.x + box.w / 2.0f);
    const int cy = to_pixel(box.y + box.h / 2.0f);
    const bool left = ball->dir < 0;
    const bool charged = ball->kind == FIREBALL_HARPOON_LONG;
    wreck_art_draw_inked(renderer, cx - art_harpoon.width / 2, cy - art_harpoon.height / 2, art_harpoon.rows, art_harpoon.height, left, k_harpoon_keys, INK);
    lighting_glow(renderer, &sheet->lighting, GLOW_SPIRIT, cx + ball->dir * 6, cy, (int)((charged ? 120.0f : 60.0f) + 14.0f * sinf(time * 9.0f)));
}
