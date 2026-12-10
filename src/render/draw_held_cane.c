/*
 * draw_held_cane.[ch] - The candy cane in Bernie's hand, and the streak and
 *   star of its sword strike.
 */
#include "render/draw_held_cane.h"

#include "render/draw_icy_plasma.h"
#include "render/draw_util.h"
#include "render/lighting.h"

/* The Icy Sword is blade-length 19 from the grip to the tip (sprite_icy_sword.c). */
#define ICY_REACH 19.0f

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
    static const uint32_t k_streak_candy[3] = { 0xf4eef4, 0xb9bfe0, 0x7f93c8 };
    static const uint32_t k_streak_ice[3] = { 0xeafcff, 0x9fe6ff, 0x4fa8ec };
    const bool icy = player_sword_is_icy(player);
    const uint32_t *k_streak = icy ? k_streak_ice : k_streak_candy;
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
    if (icy) {
        lighting_glow(renderer, &sheet->lighting, GLOW_ICE, hx + dir * 8, hy - 2, 40);
    }
    draw_sprite(renderer, sheet, icy ? sprite_icy_slash(strike.degrees) : sprite_cane_slash(strike.degrees),
                hx - SLASH_SIZE / 2, hy - SLASH_SIZE / 2, dir < 0);
    if (icy) {
        const float rad = strike.degrees * (3.14159265f / 180.0f);
        draw_icy_plasma(renderer, hx + dir * (int)(cosf(rad) * 7.0f), hy - (int)(sinf(rad) * 7.0f),
                        hx + dir * (int)(cosf(rad) * ICY_REACH), hy - (int)(sinf(rad) * ICY_REACH), 7u, now * 4.0f);
    }
    /* The sprites face right; a mirrored one is drawn about the same hand. */

    /* The flash at the moment of impact: a star that shrinks as it fades. */
    const float since = fabsf(now - SWORD_STRIKE_IMPACT);
    if (since < 0.045f && !behind) {
        int x, y;
        TIP(SWORD_STRIKE_IMPACT, 19.0f, x, y);
        const int arm = since < 0.012f ? 6 : (since < 0.03f ? 4 : 2);
        fill_square(renderer, 0xf4eef4, x - 1, y - 1, 3);
        for (int i = 2; i <= arm; i++) {
            const uint32_t colour = i <= 3 ? (icy ? 0xeafcff : 0xf4eef4) : (icy ? 0x7fe4ff : 0xb9bfe0);
            fill_square(renderer, colour, x + i - 1, y, 1);
            fill_square(renderer, colour, x - i, y, 1);
            fill_square(renderer, colour, x, y + i - 1, 1);
            fill_square(renderer, colour, x, y - i, 1);
            if (i <= arm - 2) {
                fill_square(renderer, icy ? 0x4fc4ff : 0xe0352b, x + i, y + i, 1);
                fill_square(renderer, icy ? 0x4fc4ff : 0xe0352b, x - i - 1, y - i - 1, 1);
                fill_square(renderer, 0xf4eef4, x + i, y - i - 1, 1);
                fill_square(renderer, 0xf4eef4, x - i - 1, y + i, 1);
            }
        }
    }
    #undef TIP
}

void draw_held_cane(SDL_Renderer *renderer, const SpriteSheet *sheet,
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
    static const struct { SpriteId id; SpriteId icy; int x; int y; float degrees; } k_look[] = {
        [HELD_CARRY] = { SPRITE_CANE_CARRY, SPRITE_ICY_CARRY, CANE_CARRY_GRIP_X, CANE_CARRY_GRIP_Y, -52.0f },
        [HELD_BACK] = { SPRITE_CANE_BACK, SPRITE_ICY_BACK, CANE_BACK_GRIP_X, CANE_BACK_GRIP_Y, -118.0f },
        [HELD_SWING] = { SPRITE_CANE_SWING, SPRITE_ICY_SWING, CANE_SWING_GRIP_X, CANE_SWING_GRIP_Y, 0.0f },
    };
    const bool icy = player_sword_is_icy(player);
    const Body *body = &player->body;
    const bool left = player->facing == FACING_LEFT;
    const int cx = to_pixel(body->pos.x + body->size.x / 2.0f);
    const int feet = to_pixel(body->pos.y + body->size.y);
    const int w = sheet->rects[k_look[held].id].w;
    const int gx = cx + (left ? -1 : 1) * (int)floorf(grip.x + 0.5f);
    const int x = gx - (left ? w - k_look[held].x : k_look[held].x);
    const int y = feet - (int)floorf(grip.y + 0.5f) - k_look[held].y;
    draw_sprite(renderer, sheet, icy ? k_look[held].icy : k_look[held].id, origin_x + x, y, left);
    if (icy) {
        const float rad = k_look[held].degrees * (3.14159265f / 180.0f);
        const int dir = left ? -1 : 1;
        const int hx = origin_x + gx;
        const int hy = feet - (int)floorf(grip.y + 0.5f);
        lighting_glow(renderer, &sheet->lighting, GLOW_ICE, hx + dir * (int)(cosf(rad) * 11.0f), hy + (int)(sinf(rad) * 11.0f), 32);
        draw_icy_plasma(renderer, hx + dir * (int)(cosf(rad) * 7.0f), hy + (int)(sinf(rad) * 7.0f),
                        hx + dir * (int)(cosf(rad) * ICY_REACH), hy + (int)(sinf(rad) * ICY_REACH), 7u, anim->time);
    }
}
