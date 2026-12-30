/*
 * game_rings.[ch] - The Golden Reins' lasso and the swing on a paddock ring (see game_rings.h).
 */
#include "world/game_rings.h"

#include <math.h>

#include "core/config.h"
#include "items/fireball.h"
#include "world/tilemap.h"

static Vec2 hands_of(const Player *player)
{
    return (Vec2){ player->body.pos.x + player->body.size.x / 2.0f, player->body.pos.y + 2.0f };
}

/* Aims a lasso that has just left his fist at the nearest ring ahead of him: it climbs so that it arrives at the ring's height as it arrives at the ring. */
static void aim_lasso(Game *game)
{
    Fireball *ball = &game->fireball;
    const Rect box = fireball_rect(ball);
    const Vec2 middle = { box.x + box.w / 2.0f, box.y + box.h / 2.0f };
    const int index = rings_ahead(&game->stables.rings, middle, ball->dir);
    if (index < 0) {
        return;
    }
    const Ring *ring = &game->stables.rings.items[index];
    const float flight = fabsf(ring->pos.x - middle.x) / REINS_LASSO_SPEED;
    ball->vy = (ring->pos.y - middle.y) / flight;
}

static void let_go(Game *game, Vec2 vel)
{
    Player *player = &game->player;
    rings_release(&game->stables.rings);
    player->swinging = false;
    player->body.vel = vel;
    player->on_ground = false;
}

void game_update_rings(Game *game, const Input *input)
{
    RingField *rings = &game->stables.rings;
    Player *player = &game->player;
    rings_tick(rings);
    if (!game->stables.present) {
        return;
    }
    Fireball *ball = &game->fireball;
    if (!rings->latched) {
        if (ball->kind == FIREBALL_LASSO && ball->state == FIREBALL_FLYING) {
            if (ball->events & FIREBALL_EVENT_LAUNCHED) {
                aim_lasso(game);
            }
            const Rect box = fireball_rect(ball);
            const int index = rings->cooldown > 0.0f ? -1 : rings_near(rings, (Vec2){ box.x + box.w / 2.0f, box.y + box.h / 2.0f });
            if (index >= 0 && rings_latch(rings, index, hands_of(player), player->body.vel)) {
                fireball_clear(ball);
                player->swinging = true;
                player->on_ground = false;
                player->climbing = false;
                player->lantern_cast = false;
                player->punch_timer = 0.0f;
            }
        }
        return;
    }
    if (game_player_down(game) || player->stagger_timer > 0.0f || !player->lantern_is_reins) {
        let_go(game, rings_velocity(rings));                      /* shoved off, fallen, or with something else in his hand: he is off the rope */
        return;
    }
    if (input_was_pressed(input, BUTTON_DOWN)) {
        let_go(game, (Vec2){ 0.0f, 0.0f });                       /* he drops */
        return;
    }
    rings_step(rings, input_axis_x(input));
    const Vec2 hands = rings_hands(rings);
    Body *body = &player->body;
    const Rect next = { hands.x - body->size.x / 2.0f, hands.y - 2.0f, body->size.x, body->size.y };
    if (tilemap_rect_is_blocked(&game->map, next)) {
        const Vec2 v = rings_velocity(rings);
        let_go(game, (Vec2){ v.x * 0.3f, 0.0f });                 /* a wall in the swing's way: he comes off the rope where he is */
        return;
    }
    body->pos = (Vec2){ next.x, next.y };
    body->vel = rings_velocity(rings);
    player->on_ground = false;
    player->walk_distance = 0.0f;
    if (input_was_pressed(input, BUTTON_JUMP)) {
        const Vec2 v = rings_velocity(rings);
        let_go(game, (Vec2){ v.x * SWING_RELEASE_BOOST, v.y * SWING_RELEASE_BOOST - SWING_RELEASE_HOP_PX_S });
    }
}
