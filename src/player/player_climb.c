/*
 * player_climb.[ch] - Ladders: mounting, climbing, stepping off at the top and
 *   letting go.
 */
#include "player/player_climb.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "player/player_body.h"

/* True (and the column) when a ladder tile is at the middle of his body. */
static bool ladder_at_body(const Player *player, const TileMap *map, int *col)
{
    const int c = player_middle_col(player);
    const int first = tile_first_overlapped(player->body.pos.y);
    const int last = tile_last_overlapped(player_feet_y(player));
    for (int row = first; row <= last; row++) {
        if (tilemap_get(map, c, row) == TILE_LADDER) {
            *col = c;
            return true;
        }
    }
    return false;
}

static bool solid_under_middle(const Player *player, const TileMap *map)
{
    const int row = (int)floorf((player_feet_y(player) + 0.5f) / (float)TILE_SIZE);
    return tilemap_is_solid(map, player_middle_col(player), row);
}

/*
 * The highest his feet may climb: the bottom edge of the ladder's topmost
 * tile, which is level with the ledge it leads to (the ladder stands one tile
 * above the ledge, as ladders do). A plank in the ladder's column does not end it.
 */
static float ladder_top_feet(const TileMap *map, int col, float feet)
{
    int row = (int)floorf((feet - 0.5f) / (float)TILE_SIZE);
    for (;;) {
        const bool plank = tilemap_get(map, col, row - 1) == TILE_SHELF && tilemap_get(map, col, row - 2) == TILE_LADDER;     /* a ladder through a floor: a one-way plank lies in it (the mine's gallery) and he climbs on through */
        if (tilemap_get(map, col, row - 1) != TILE_LADDER && !plank) {
            break;
        }
        row -= plank ? 2 : 1;
    }
    return (float)((row + 1) * TILE_SIZE);
}

/*
 * Off the ladder, by a jump, a step off at the top, or a shove. The ladder is
 * not grabbed again until he has left it, or let go of Up and Down: with Up
 * still held at the top (to climb out toward a platform) he would otherwise
 * grab it again on the very next tick, and flicker between the two poses.
 */
static void let_go(Player *player)
{
    player->climbing = false;
    player->climb_lock = true;
    player->body.vel = (Vec2){ 0.0f, 0.0f };
}

bool player_update_climb(Player *player, const Input *input,
                         const TileMap *map)
{
    Body *body = &player->body;
    const int dir = input_axis_x(input);
    int col = player->ladder_col;
    bool just_grabbed = false;

    if (!player->climbing) {
        if (player->climb_lock) {
            if (!ladder_at_body(player, map, &col) ||
                (!input_is_held(input, BUTTON_UP) &&
                 !input_is_held(input, BUTTON_DOWN))) {
                player->climb_lock = false;
            } else {
                return false;
            }
        }
        if (player->snow_active || player->punch_timer > 0.0f ||
            player->somersaulting || player->boom_active ||
            player->stagger_timer > 0.0f ||
            !ladder_at_body(player, map, &col)) {
            return false;
        }
        const bool up = input_is_held(input, BUTTON_UP);
        const bool down = input_is_held(input, BUTTON_DOWN) &&
                          !solid_under_middle(player, map);
        if (!up && !down) {
            return false;
        }
        if (player->ducking && player_has_headroom(player, map)) {
            player_set_height(player, player_stand_height(player));
            player->ducking = false;
        }
        player->climbing = true;
        player->ladder_col = col;
        player->on_ground = false;
        player->jumping = false;
        player->coyote_timer = 0.0f;
        player->jump_buffer_timer = 0.0f;           /* the Up key also jumps */
        body->vel = (Vec2){ 0.0f, 0.0f };
        just_grabbed = true;
    }
    if (!ladder_at_body(player, map, &col) || col != player->ladder_col) {
        let_go(player);
        return false;
    }

    player_update_facing(player, dir);
    const float feet = player_feet_y(player);
    const float limit = ladder_top_feet(map, col, feet);

    /* Off with a jump (the Space or Z key; the Up key only climbs). */
    if (!just_grabbed && input_was_pressed(input, BUTTON_JUMP) &&
        !input_is_held(input, BUTTON_UP)) {
        let_go(player);
        body->vel = (Vec2){ (float)dir * PLAYER_MAX_SPEED * 0.6f,
                            -PLAYER_JUMP_SPEED * PLAYER_CLIMB_JUMP_SCALE };
        player->jumping = true;
        player->jump_buffer_timer = 0.0f;
        player->coyote_timer = 0.0f;
        return false;
    }
    /* At the top, a press toward a ledge steps off onto it, with a hop. A ledge is anything he can stand on: a solid tile or a one-way shelf (the
     * workshop's gallery is one: he could climb to it and not get off). */
    const int ledge_row = (int)floorf(limit / (float)TILE_SIZE);
    if (dir != 0 && !just_grabbed && feet <= limit + PLAYER_CLIMB_MOUNT_REACH &&
        tilemap_is_support(map, col + dir, ledge_row)) {
        /* Lifted the last few pixels to the platform's height first: stepping off
         * from below it would run him into its side and stop him dead. */
        body->pos.y -= fmaxf(feet - limit, 0.0f);
        let_go(player);
        body->vel = (Vec2){ (float)dir * PLAYER_CLIMB_MOUNT_SPEED,
                            -PLAYER_CLIMB_MOUNT_HOP };
        player->jump_buffer_timer = 0.0f;
        player->coyote_timer = 0.0f;
        return false;
    }

    float vy = 0.0f;
    if (input_is_held(input, BUTTON_UP)) {
        vy = -PLAYER_CLIMB_SPEED;
    } else if (input_is_held(input, BUTTON_DOWN)) {
        vy = PLAYER_CLIMB_DOWN_SPEED;
    }
    if (vy < 0.0f && feet + vy * TICK_DT < limit) {
        vy = (limit - feet) / TICK_DT;              /* stop exactly at the top */
    }

    /* Drawn onto the middle of the ladder. */
    const float target = (float)(col * TILE_SIZE) +
                         ((float)TILE_SIZE - body->size.x) / 2.0f;
    body->pos.x += clampf(target - body->pos.x, -PLAYER_CLIMB_SNAP * TICK_DT,
                          PLAYER_CLIMB_SNAP * TICK_DT);

    const float before = body->pos.y;
    body->vel = (Vec2){ 0.0f, vy };
    const Contacts contacts = physics_move(map, body, TICK_DT);
    body->vel = (Vec2){ 0.0f, 0.0f };
    player->climb_distance += fabsf(body->pos.y - before);

    player->on_snow = false;
    player->present_overhead = false;
    player->walk_distance = 0.0f;
    if (contacts.bottom && vy > 0.0f) {             /* down on the ground: let go */
        player->climbing = false;
        player->on_ground = true;
        player->on_snow = player_standing_on_snow(player, map);
    }
    return true;
}
