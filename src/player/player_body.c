/*
 * player_body.[ch] - Facts about Bernie's body that more than one ability
 *   asks: where his feet are, his height and headroom, whether his hands are
 *   busy, whether snow or the boomerang holds the buttons.
 */
#include "player/player_body.h"

#include <math.h>

#include "core/config.h"

float player_feet_y(const Player *player)
{
    return player->body.pos.y + player->body.size.y;
}

bool player_standing_on_snow(const Player *player, const TileMap *map)
{
    if (player->snowless) {
        return false;
    }
    const Body *body = &player->body;
    const int col = (int)floorf((body->pos.x + body->size.x / 2.0f) /
                                (float)TILE_SIZE);
    const int row = (int)floorf((player_feet_y(player) + 0.5f) / (float)TILE_SIZE);
    return tilemap_is_snowy(map, col, row);
}

bool player_standing_on_ice(const Player *player, const TileMap *map)
{
    const Body *body = &player->body;
    const int col = (int)floorf((body->pos.x + body->size.x / 2.0f) / (float)TILE_SIZE);
    const int row = (int)floorf((player_feet_y(player) + 0.5f) / (float)TILE_SIZE);
    const TileType under = tilemap_get(map, col, row);
    return under == TILE_ICE || under == TILE_THIN_ICE;
}

bool player_standing_on_solid(const Player *player, const TileMap *map)
{
    const Body *body = &player->body;
    const int row = (int)floorf((player_feet_y(player) + 0.5f) / (float)TILE_SIZE);
    for (int col = tile_first_overlapped(body->pos.x); col <= tile_last_overlapped(body->pos.x + body->size.x); col++) {
        if (tilemap_is_solid(map, col, row)) {
            return true;
        }
    }
    return false;
}

int player_middle_col(const Player *player)
{
    return (int)floorf((player->body.pos.x + player->body.size.x / 2.0f) /
                       (float)TILE_SIZE);
}

bool player_is_busy(const Player *player)
{
    return player->punch_timer > 0.0f || player->snow_active ||
           player->somersaulting || player->boom_active;
}

void player_set_height(Player *player, float height)
{
    player->body.pos.y += player->body.size.y - height;
    player->body.size.y = height;
}

bool player_has_headroom(const Player *player, const TileMap *map)
{
    const Rect standing = {
        player->body.pos.x,
        player_feet_y(player) - player_stand_height(player),
        PLAYER_WIDTH,
        player_stand_height(player)
    };
    return !tilemap_rect_is_blocked(map, standing);
}

void player_update_facing(Player *player, int dir)
{
    if (dir != 0 && player->punch_timer <= 0.0f && !player->snow_active &&
        !player->boom_active) {
        player->facing = (Facing)dir;
    }
}

bool player_snow_key_down(const Player *player, const Input *input)
{
    /* With a sword in hand there is no snow to scoop; Shift throws the sword
     * (a press, not a hold), and he is planted only once that has begun. */
    return !player->throw_airborne &&
           (player->cane_throw ||
            (player->on_snow && !player_has_sword(player) &&
             !player->has_boomerang && !player->has_lantern)) &&
           input_is_held(input, BUTTON_SNOW);
}

bool player_boom_planted(const Player *player)
{
    return player->boom_active && !player->throw_airborne &&
           player->boom_time < PLAYER_BOOM_PLANTED_END;
}

bool player_present_overhead(const Player *player, const TileMap *map)
{
    const Body *body = &player->body;
    const int col_lo = tile_first_overlapped(body->pos.x);
    const int col_hi = tile_last_overlapped(body->pos.x + body->size.x);
    const float limit = body->pos.y - PLAYER_UPPERCUT_REACH;

    for (int row = tile_last_overlapped(body->pos.y);
         (float)((row + 1) * TILE_SIZE) >= limit; row--) {
        bool solid = false;
        bool breakable = false;
        for (int col = col_lo; col <= col_hi; col++) {
            const TileType type = tilemap_get(map, col, row);
            solid = solid || tile_type_is_solid(type);
            breakable = breakable || tile_type_is_breakable(type);
        }
        if (solid) {
            return breakable;
        }
    }
    return false;
}
