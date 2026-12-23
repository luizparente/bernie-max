/*
 * player_punch.[ch] - Punching and swinging the sword: the fist, what a blow
 *   breaks and what a head bumps.
 */
#include "player/player_punch.h"

#include <string.h>

#include "core/config.h"
#include "player/player_body.h"
#include "player/player_recoil.h"

bool player_fist_rect(const Player *player, Rect *out)
{
    return !player->lantern_cast && player_swing_rect(player, out);       /* (a cast is a punch that strikes nothing) */
}

bool player_swing_rect(const Player *player, Rect *out)
{
    const float elapsed = PLAYER_PUNCH_DURATION - player->punch_timer;
    if (player->punch_timer <= 0.0f ||
        elapsed < PLAYER_PUNCH_ACTIVE_START ||
        elapsed > PLAYER_PUNCH_ACTIVE_END) {
        return false;
    }

    const Body *body = &player->body;
    const float top = (player->ducking ? PLAYER_FIST_TOP_DUCK : PLAYER_FIST_TOP_STAND) *
                      (player->stature > 0.0f ? player->stature : 1.0f);    /* a shorter fighter swings lower */
    out->w = player_has_sword(player) ? PLAYER_SWORD_REACH : PLAYER_FIST_REACH;
    out->h = PLAYER_FIST_HEIGHT;
    out->y = player_feet_y(player) - top;
    out->x = player->facing == FACING_RIGHT ? body->pos.x + body->size.x
                                            : body->pos.x - out->w;
    return true;
}

bool player_stomp_rect(const Player *player, Rect *out)
{
    const float fall = player->body.vel.y * TICK_DT;
    if (!player->somersaulting || fall <= 0.0f) {
        return false;
    }
    *out = (Rect){ player->body.pos.x, player_feet_y(player), player->body.size.x,
                   fall + PLAYER_SOMERSAULT_REACH };
    return true;
}

/* Most tiles one hit can break: a fist or a head touches at most four. */
#define MAX_BROKEN_PER_HIT 4

int player_break_tiles(TileMap *map, Rect area, DebrisPool *debris)
{
    TileCell broken[MAX_BROKEN_PER_HIT];
    const int count = tilemap_break_in_rect(map, area, broken,
                                            MAX_BROKEN_PER_HIT);
    for (int i = 0; i < count && i < MAX_BROKEN_PER_HIT; i++) {
        debris_burst_tile(debris, broken[i].col, broken[i].row,
                          broken[i].type);
    }
    return count;
}

void player_bump_head(Player *player, TileMap *map, DebrisPool *debris)
{
    const Body *body = &player->body;
    const Rect above = { body->pos.x, body->pos.y - PLAYER_HEAD_BUMP_REACH,
                         body->size.x, PLAYER_HEAD_BUMP_REACH };
    if (player_break_tiles(map, above, debris) > 0) {
        player->uppercut_timer = PLAYER_UPPERCUT_HOLD;
    }
}

/*
 * A sword wears with every swing that smashes something; the last one breaks
 * the cane itself, in the same shower of pieces a present makes.
 */
static void wear_sword(Player *player, Rect fist, DebrisPool *debris)
{
    if (!player_has_sword(player) || player_sword_is_icy(player)) {
        return;                                     /* (the Icy Sword never wears) */
    }
    player->sword_hits--;
    if (player->sword_hits == 0) {
        (void)debris_burst_cane(debris, (Vec2){ fist.x + fist.w / 2.0f,
                                                fist.y + fist.h / 2.0f });
    }
}

void player_try_punch(Player *player, const Input *input, TileMap *map,
                      PenguinField *penguins, DebrisPool *debris)
{
    /* With the lantern in hand Ctrl and Alt cast a fireball instead (X and J still punch); the Holly Shield casts nothing, so Ctrl and Alt still punch with it (Shift raises it). */
    const bool casting = player->has_lantern && !player->lantern_is_shield && input_was_pressed(input, BUTTON_FIRE);
    if (input_was_pressed(input, BUTTON_PUNCH) && !casting && !player_is_busy(player)) {
        player->punch_timer = PLAYER_PUNCH_DURATION;
    }

    /* A swing that smashes a block or throws a penguin is a hit. */
    Rect fist;
    if (player_fist_rect(player, &fist)) {
        int hits = player_break_tiles(map, fist, debris);
        if (penguins != NULL && !player_sword_is_icy(player)) {      /* (the Icy Sword freezes them instead: game_icy_sword.h) */
            const int struck = penguins_strike(penguins, fist, (int)player->facing);
            if (struck > 0) {
                player_recoil_from_blow(player);                     /* he bounces: every hit is felt (the class rule) */
            }
            hits += struck;
        }
        if (hits > 0) {
            wear_sword(player, fist, debris);
        }
    }
}
