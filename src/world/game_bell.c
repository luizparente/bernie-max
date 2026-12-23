/*
 * game_bell.[ch] - The Winter Staff and the world (see game_bell.h).
 */
#include "world/game_bell.h"
#include "world/game_ward.h"

#include "items/shot_break.h"
#include "player/player_lantern.h"
#include "player/player_punch.h"
#include "world/game_breaks.h"
#include "world/game_player.h"

void game_update_bell(Game *game)
{
    Player *player = &game->player;
    BellRing *ring = &game->bell_ring;
    ring->events = 0;
    if (ring->spent) {
        bell_ring_stop(ring);                                                                           /* it struck something last tick: it does not go on through */
    }
    if (player->bell_ring) {
        player->bell_ring = false;
        const Vec2 hand = player_lantern_origin(player);
        const bool charged = player->cannon_swirl;
        if (bell_ring_launch(ring, (Vec2){ hand.x, hand.y + FIREBALL_SIZE / 2.0f }, (int)player->facing, charged)) {
            const float calm = charged ? BELL_CHARGED_CALM_TIME : BELL_CALM_TIME;
            wind_calm(&game->pass.wind, game_player_center_x(game), game_player_center_y(game), calm);
        }
    }
    wind_calm_follow(&game->pass.wind, game_player_center_x(game), game_player_center_y(game));         /* the bubble goes where he goes */
    if (!game->pass.present) {
        wind_calm_tick(&game->pass.wind);                               /* (where no wind blows, it runs out here) */
    }
    if (game->pass.wind.calm_left > 0.0f) {                             /* no shot gets through it, in any stage */
        (void)game_ward_circle(game, (Vec2){ game->pass.wind.calm_x, game->pass.wind.calm_y }, game->pass.wind.calm_radius);
    }
    bell_ring_update(ring);
    if (bell_ring_striking(ring)) {
        Rect low;
        Rect high;
        bell_ring_wall_probes(ring, &low, &high);
        if (tilemap_rect_is_blocked(&game->map, low) && tilemap_rect_is_blocked(&game->map, high)) {
            const Rect front = { high.x, high.y, high.w, low.y + low.h - high.y };                      /* what of the wall breaks, breaks: its sound is a weapon too */
            (void)player_break_tiles(&game->map, front, &game->debris);
            if (shot_break_walls(&game->map, front, &game->debris) > 0) {
                game->break_events |= BREAK_EVENT_CRACKED;
            }
            bell_ring_stop(ring);                                                                       /* a wall two tiles tall: the sound breaks against it (a step of the ground is ridden over) */
            ring->events |= BELL_EVENT_HIT;
        }
    }
}
