/*
 * draw_steam_macaques.[ch] - The Hot Springs' Steam Macaques (see draw_steam_macaques.h).
 */
#include "render/draw_steam_macaques.h"

#include <math.h>

#include "core/mathutil.h"
#include "npc/freeze.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/hot_puff.h"
#include "render/shape_canvas.h"
#include "render/steam_macaque_art.h"
#include "render/tumble.h"

#define OUTLINE     0x0e1622
#define RIM         46
#define MID_UP      19          /* the box's middle is this far above the feet */
#define STRIDE_PX   5.0f        /* px travelled per scamper frame */
#define TOWELS      3
#define APEX_SPEED  45.0f       /* px/s of rise or fall that still counts as the top of the hop */

/* The towel's stripe and its shade, per variant: indigo, lacquer red, pine green. */
/* The towel's cloth, lit to crease: blue, red, jade. */
static const uint32_t k_towel[TOWELS][4] = { { 0x9ad8ff, 0x4c9cdc, 0x2c64ac, 0x1c3c74 }, { 0xecc8ff, 0xb87ce0, 0x8048b0, 0x4c2878 }, { 0xa8f0b4, 0x3cb47c, 0x1f7c60, 0x10504c } };

/* The art's keys with the variant's towel put in. */
static const WreckKey *keys_for(int variant)
{
    static WreckKey keys[96];
    const uint32_t *towel = k_towel[((variant % TOWELS) + TOWELS) % TOWELS];
    int n = 0;
    for (; k_steam_macaque_keys[n].key != 0 && n < (int)(sizeof keys / sizeof keys[0]) - 1; n++) {
        keys[n] = k_steam_macaque_keys[n];
        for (int tone = 0; tone < 4; tone++) {                         /* 't' 's' 'u' 'v': the cloth's lit, mid, shade and crease */
            if (keys[n].key == "tsuv"[tone]) {
                keys[n].rgb = towel[tone];
            }
        }
    }
    keys[n] = (WreckKey){ 0, 0 };
    return keys;
}

static int frame_of(const SteamMacaque *macaque)
{
    switch (macaque->state) {
    case MACAQUE_CROUCHING:
        return MACAQUE_HOP0;
    case MACAQUE_HOPPING:
        return fabsf(macaque->body.vel.y) < APEX_SPEED ? MACAQUE_HOP2 : MACAQUE_HOP1;
    case MACAQUE_LANDING:
        return MACAQUE_HOP3;
    case MACAQUE_ADJUSTING: {
        static const int k_push[] = { MACAQUE_ADJUST0, MACAQUE_ADJUST1, MACAQUE_ADJUST2, MACAQUE_ADJUST2, MACAQUE_ADJUST1 };
        return k_push[(int)(macaque->timer * 5.0f) % 5];
    }
    case MACAQUE_FLUNG:
        return macaque->timer < 0.12f ? MACAQUE_HURT0 : MACAQUE_HURT1;
    case MACAQUE_SCAMPERING:
    default:
        return MACAQUE_SCAMPER0 + (int)(macaque->walk_distance / STRIDE_PX) % 6;
    }
}

void draw_steam_macaque_at(SDL_Renderer *renderer, const SteamMacaque *macaque, int sx, int sy)
{
    const float frozen = freeze_amount(macaque->frozen);
    const SDL_Rect box = { sx - MACAQUE_RADIUS, sy - MID_UP - MACAQUE_RADIUS, 2 * MACAQUE_RADIUS + 1, 2 * MACAQUE_RADIUS + 1 };
    if (frozen > 0.0f) {
        frost_begin(box.x, box.y, frozen, macaque->walk_distance);
    }
    shape_begin(MACAQUE_RADIUS);
    hot_frame_stamp(&k_steam_macaque_frames[macaque->facing < 0 ? 1 : 0][frame_of(macaque)], keys_for(macaque->variant), MID_UP, 0, 0);
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, RIM);
    if (frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, frozen, (uint32_t)macaque->variant, macaque->walk_distance);
    }
}

void draw_steam_macaques(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_MACAQUES; i++) {
        const SteamMacaque *macaque = &game->hotsprings.macaques.items[i];
        if (!macaque->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(macaque->body.pos.x + macaque->body.size.x / 2.0f);
        if (sx < -MACAQUE_RADIUS - 2 || sx > view_w + MACAQUE_RADIUS + 2) {
            continue;
        }
        if (macaque->state == MACAQUE_FLUNG) {
            tumble_begin(sx, to_pixel(macaque->body.pos.y + macaque->body.size.y / 2.0f), tumble_quarters(macaque->timer, macaque->body.vel.x));
        }
        draw_steam_macaque_at(renderer, macaque, sx, to_pixel(macaque->body.pos.y + macaque->body.size.y));
        tumble_end();
    }
}

void draw_steam_macaque_curls(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_MACAQUES; i++) {
        const SteamMacaque *macaque = &game->hotsprings.macaques.items[i];
        if (!macaque->active || macaque->state == MACAQUE_FLUNG || macaque->frozen > 0.0f) {
            continue;
        }
        const int sx = origin_x + to_pixel(macaque->body.pos.x + macaque->body.size.x / 2.0f);
        if (sx < -40 || sx > view_w + 40) {
            continue;
        }
        const int sy = to_pixel(macaque->body.pos.y + macaque->body.size.y);
        for (int k = 0; k < 3; k++) {                                   /* three curls off its back, each rising and thinning on its own beat */
            const float t = fmodf(time * 0.55f + (float)k * 0.37f + (float)i * 0.21f, 1.0f);
            const int x = sx - macaque->facing * (9 - k * 6) + (int)lroundf(sinf(t * 6.0f + (float)k) * 2.0f);
            const int y = sy - 24 - (int)(t * 14.0f);
            hot_puff(renderer, x, y, 2.0f + 2.5f * t, 0.8f, 0.75f * (1.0f - t), &k_hot_steam, (uint32_t)(i * 7 + k));
        }
    }
}
