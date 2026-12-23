/*
 * game_sleigh_ride.c - See game_sleigh_ride.h.
 */
#include "world/game_sleigh_ride.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "world/game_finale.h"
#include "world/game_stage_clear.h"
#include "world/sleigh_team.h"

#define SCROLL_SPEED 70.0f          /* px/s the sky goes by */
#define RIDE_AT 0.36f               /* the sleigh's middle, this far across the screen... */
#define RIDE_MIN_X 62.0f
#define RIDE_Y 132.0f
#define ENTER_TIME 1.6f             /* flying in */
#define TALK_AT 1.8f
#define BOB_PX 4.0f
#define HAND_UP 22.0f               /* a thrower's hand over the sleigh's floor */
#define SEAT_BERNIE_X -20.0f
#define SEAT_CLAIRE_X -3.0f
#define LAND_Y 14.0f                /* this far above the screen's foot a present is down */

static float ride_x(const Game *game)
{
    const float room = (float)(game->view_w - SLEIGH_TEAM_EDGE - sleigh_team_reach(game->view_w));     /* ...but with room for the reindeer ahead of it */
    return maxf(minf((float)game->view_w * RIDE_AT, room), RIDE_MIN_X);
}

void game_sleigh_ride_begin(Game *game)
{
    Finale *f = &game->finale;
    /* Nothing of the level comes along. */
    zombies_clear(&f->zombies);
    ghosts_clear(&f->ghosts);
    crows_clear(&f->crows);
    wanderers_clear(&f->skeletons);
    projectile_pool_clear(&game->projectiles);
    debris_pool_clear(&game->debris);
    coins_pool_clear(&game->coins);
    fireball_clear(&game->fireball);
    for (int i = 0; i < MAX_GIFTS; i++) {
        f->gifts[i].active = false;
    }
    f->thrown = 0;
    f->scroll = 0.0f;
    f->throw_bernie = f->throw_claire = -1.0f;
    f->claire_next = SLEIGH_CLAIRE_EVERY;
    f->sleigh = (Vec2){ -(float)sleigh_team_reach(game->view_w), RIDE_Y };
    f->talk_opened = false;
    finale_go(f, FIN_GIFT_TALK);
}

static void toss(Game *game, float seat_x)
{
    Finale *f = &game->finale;
    Gift *gift = &f->gifts[f->gift_next];
    f->gift_next = (f->gift_next + 1) % MAX_GIFTS;
    *gift = (Gift){ .active = true,
                    .pos = { f->sleigh.x + seat_x, f->sleigh.y - SLEIGH_FLOOR_UP - HAND_UP },
                    .vel = { rng_float(&f->rng, -130.0f, -40.0f), rng_float(&f->rng, -100.0f, -30.0f) },
                    .turning = rng_float(&f->rng, -5.0f, 5.0f),
                    .look = rng_range(&f->rng, 0, 3) };
    f->thrown++;
    f->events |= FINEV_THROW;
}

static void move_gifts(Game *game)
{
    Finale *f = &game->finale;
    f->landing_count = 0;
    for (int i = 0; i < MAX_GIFTS; i++) {
        Gift *gift = &f->gifts[i];
        if (!gift->active) {
            continue;
        }
        gift->vel.y += GIFT_GRAVITY * TICK_DT;
        gift->pos.x += gift->vel.x * TICK_DT;
        gift->pos.y += gift->vel.y * TICK_DT;
        gift->spin += gift->turning * TICK_DT;
        if (gift->pos.y >= (float)SCREEN_H - LAND_Y) {
            gift->active = false;
            f->events |= FINEV_LAND;
            if (f->landing_count < MAX_GIFT_LANDINGS) {
                f->landing[f->landing_count++] = (Vec2){ gift->pos.x, (float)SCREEN_H - LAND_Y };
            }
        }
    }
}

/* Runs one thrower's throw; true on the tick the present leaves the hand. */
static bool throwing(float *clock)
{
    if (*clock < 0.0f) {
        return false;
    }
    const float was = *clock;
    *clock += TICK_DT;
    const bool released = was < SLEIGH_THROW_RELEASE && *clock >= SLEIGH_THROW_RELEASE;
    if (*clock >= SLEIGH_THROW_TIME) {
        *clock = -1.0f;
    }
    return released;
}

static void presents(Game *game, const Input *input)
{
    Finale *f = &game->finale;
    f->claire_next -= TICK_DT;
    if (f->claire_next <= 0.0f && game->claire.present) {
        f->claire_next = SLEIGH_CLAIRE_EVERY;
        f->throw_claire = 0.0f;
    }
    const uint32_t attack = BUTTON_JUMP | BUTTON_PUNCH | BUTTON_SNOW | BUTTON_FIRE;
    const bool alone = fmodf(f->t, SLEIGH_BERNIE_IDLE) < TICK_DT && f->t > TICK_DT;       /* nobody at the keys: the scene still plays */
    if (f->throw_bernie < 0.0f && ((input->held & attack) != 0 || alone)) {
        f->throw_bernie = 0.0f;
    }
}

/* The sleigh goes on its way: bobbing while they throw, then off the top of the screen. */
static void fly(Game *game)
{
    Finale *f = &game->finale;
    f->sleigh.y = RIDE_Y + sinf(f->clock * 2.1f) * BOB_PX;
}

void game_update_sleigh_ride(Game *game, const Input *input)
{
    Finale *f = &game->finale;
    f->t += TICK_DT;
    f->clock += TICK_DT;
    f->witch.events = 0;
    f->scroll += SCROLL_SPEED * TICK_DT;
    const bool let_go = f->phase == FIN_RIDE || f->phase == FIN_FLY_OFF;
    if (let_go) {
        if (throwing(&f->throw_bernie)) {
            toss(game, SEAT_BERNIE_X);
        }
        if (throwing(&f->throw_claire)) {
            toss(game, SEAT_CLAIRE_X);
        }
    }
    move_gifts(game);
    switch (f->phase) {
    case FIN_GIFT_TALK: {
        const float u = clampf(f->t / ENTER_TIME, 0.0f, 1.0f);
        const float to = ride_x(game);
        const float off = (float)sleigh_team_reach(game->view_w);
        fly(game);
        f->sleigh.x = -off + (to + off) * u * (2.0f - u);
        if (!f->talk_opened && f->t >= TALK_AT) {
            f->talk_opened = true;
            game_finale_talk(game, TALK_GIFTS);
        } else if (f->talk_opened && game_finale_talk_over(game, input)) {
            finale_go(f, FIN_RIDE);
        }
        break;
    }
    case FIN_RIDE:
        fly(game);
        presents(game, input);
        if (f->t >= SLEIGH_RIDE_SECONDS) {
            finale_go(f, FIN_FLY_OFF);
        }
        break;
    case FIN_FLY_OFF: {
        const float u = f->t / SLEIGH_AWAY_TIME;
        f->sleigh.x = ride_x(game) + u * u * (float)(game->view_w + sleigh_team_reach(game->view_w));
        f->sleigh.y = RIDE_Y - u * u * RIDE_Y;
        if (f->t >= SLEIGH_AWAY_TIME) {
            f->events |= FINEV_THE_END;
            finale_go(f, FIN_THE_END);
        }
        break;
    }
    case FIN_THE_END:
        if (f->t >= THE_END_SECONDS) {
            finale_go(f, FIN_FADE);
        }
        break;
    case FIN_FADE:
        if (f->t >= THE_END_FADE_SECONDS) {
            f->events |= FINEV_DEDICATION;
            finale_go(f, FIN_DEDICATION);
        }
        break;
    case FIN_DEDICATION:
        if (f->t >= DEDICATION_HOLD_SECONDS && dialog_is_advance(input)) {
            finale_go(f, FIN_DONE);
            game_end_stage_now(game);
        }
        break;
    default:
        break;
    }
}
