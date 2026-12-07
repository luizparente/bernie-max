/*
 * draw_held_cane.[ch] - The candy cane in Bernie's hand, and the streak and
 *   star of its sword strike.
 */
#include "render/draw_held_cane.h"

#include "render/draw_util.h"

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
