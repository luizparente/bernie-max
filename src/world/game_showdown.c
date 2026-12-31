/*
 * game_showdown.c - See game_showdown.h.
 */
#include "world/game_showdown.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "world/game_barney.h"
#include "world/game_finale.h"
#include "world/game_graveyard.h"
#include "world/game_player.h"
#include "world/game_sleigh_ride.h"
#include "world/sleigh_team.h"

#define ARRIVE_COLS 5               /* this far into the open ground she comes */
#define COLLAPSE_TIME 1.9f          /* she falls, and gets her breath */
#define LEAVE_EXTRA 0.4f
#define FALL_APART 84.0f            /* between her and him when she is down */
#define FALL_EDGE 40.0f
#define SLEIGH_FROM_UP 190.0f
#define STAND_BY_BERNIE 66.0f       /* where the two wait, left of the sleigh */
#define STAND_BY_CLAIRE 84.0f
#define STAND_BY_HOP 16.0f
#define SEAT_BERNIE_X -14.0f        /* where the riders sit in the sleigh (render/draw_sleigh.h) */
#define SEAT_CLAIRE_X 3.0f
#define HOP_HEIGHT 26.0f
#define AWAY_RISE 260.0f

static float ease(float u)
{
    u = clampf(u, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

static void sleigh_comes(Game *game)
{
    Finale *f = &game->finale;
    const float u = ease(f->t / SLEIGH_IN_TIME);
    const float reach = (float)sleigh_team_reach(game->view_w);
    const float stop = game->camera.x + maxf((float)(game->view_w - SLEIGH_TEAM_EDGE) - reach, (float)SLEIGH_STOP_MIN);       /* Rudolph's nose on the screen */
    const float from_x = game->camera.x - reach;                                                          /* off its left edge, the whole team */
    f->sleigh = (Vec2){ from_x + (stop - from_x) * u, f->floor_y - SLEIGH_FROM_UP * (1.0f - u) * (1.0f - u) };
    /* The two of them hop out of its way as it comes down. */
    const float room = game->camera.x + (float)TILE_SIZE;
    game_finale_hop(&game->player, f->board_from, (Vec2){ maxf(stop - STAND_BY_BERNIE, room + 14.0f), f->floor_y }, u * 1.6f, STAND_BY_HOP);
    if (game->claire.present) {
        game_finale_hop(&game->claire.player, f->board_from_claire, (Vec2){ maxf(stop - STAND_BY_CLAIRE, room), f->floor_y }, u * 1.6f, STAND_BY_HOP);
    }
}

/* One of them hops from the ground to his or her place in the sleigh. */
static void hop_in(Player *player, Vec2 from, Vec2 seat_feet, float u)
{
    game_finale_hop(player, from, seat_feet, u, HOP_HEIGHT);
}

static void climb_aboard(Game *game)
{
    const Finale *f = &game->finale;
    const float floor = f->sleigh.y - SLEIGH_FLOOR_UP;
    hop_in(&game->player, f->board_from, (Vec2){ f->sleigh.x + SEAT_BERNIE_X, floor }, f->t / (SLEIGH_BOARD_TIME * 0.7f));
    if (game->claire.present) {
        hop_in(&game->claire.player, f->board_from_claire, (Vec2){ f->sleigh.x + SEAT_CLAIRE_X, floor - SLEIGH_CLAIRE_UP }, (f->t - SLEIGH_BOARD_TIME * 0.3f) / (SLEIGH_BOARD_TIME * 0.7f));
    }
    game_barney_board(game, (f->t - SLEIGH_BOARD_TIME * 0.15f) / (SLEIGH_BOARD_TIME * 0.7f));
}

/* In their seats as the sleigh climbs. */
static void ride_along(Game *game)
{
    Finale *f = &game->finale;
    const float floor = f->sleigh.y - SLEIGH_FLOOR_UP;
    hop_in(&game->player, f->board_from, (Vec2){ f->sleigh.x + SEAT_BERNIE_X, floor }, 1.0f);
    if (game->claire.present) {
        hop_in(&game->claire.player, f->board_from_claire, (Vec2){ f->sleigh.x + SEAT_CLAIRE_X, floor - SLEIGH_CLAIRE_UP }, 1.0f);
    }
    game_barney_board(game, 1.0f);
}

/* She comes down beside them, never on top of them. */
static void fall_clear_of(Game *game)
{
    Finale *f = &game->finale;
    const float him = game_player_center_x(game);
    if (fabsf(f->witch.to.x - him) < FALL_APART) {
        const float right = him + FALL_APART;
        f->witch.to.x = right <= f->right - FALL_EDGE ? right : him - FALL_APART;
    }
}

void game_update_showdown(Game *game, const Input *input)
{
    Finale *f = &game->finale;
    switch (f->phase) {
    case FIN_WALK:
        if (game_player_center_x(game) >= f->left + (float)(ARRIVE_COLS * TILE_SIZE) && !game_player_down(game)) {
            f->locked = true;
            f->camera_floor = game->camera.x;
            witch_boss_enter(&f->witch);
            finale_go(f, FIN_ARRIVE);
        }
        break;
    case FIN_ARRIVE:
        if (f->t >= FINALE_ARRIVE_TIME && game->player.on_ground) {
            game_finale_talk(game, TALK_RETURN);
            finale_go(f, FIN_THREAT);
        }
        break;
    case FIN_THREAT:
        if (game_finale_talk_over(game, input)) {
            witch_boss_fight(&f->witch);
            finale_go(f, FIN_FIGHT);
        }
        break;
    case FIN_FIGHT:
        if ((f->witch.events & BOSS_EVENT_SUMMON) != 0) {
            game_graveyard_summon(game);
        }
        if (witch_boss_defeated(&f->witch)) {
            const uint32_t told = f->witch.events;
            witch_boss_fall(&f->witch);
            f->witch.events |= told;
            fall_clear_of(game);
            game_graveyard_rest(game);
            finale_go(f, FIN_COLLAPSE);
        }
        break;
    case FIN_COLLAPSE:
        if (f->t >= COLLAPSE_TIME && game->player.on_ground) {
            game_finale_talk(game, TALK_CONCEDE);
            finale_go(f, FIN_CONCEDE);
        }
        break;
    case FIN_CONCEDE:
        if (game_finale_talk_over(game, input)) {
            witch_boss_flee(&f->witch);
            finale_go(f, FIN_DEPART);
        }
        break;
    case FIN_DEPART:
        if (f->t >= FINALE_LEAVE_TIME + LEAVE_EXTRA) {
            f->events |= FINEV_SLEIGH | FINEV_SANTA;
            f->board_from = game->player.body.pos;
            f->board_from_claire = game->claire.player.body.pos;
            finale_go(f, FIN_SLEIGH_IN);
            sleigh_comes(game);
        }
        break;
    case FIN_SLEIGH_IN:
        sleigh_comes(game);
        if (f->t >= SLEIGH_IN_TIME && game->player.on_ground) {
            game_finale_talk(game, TALK_PRAISE);
            finale_go(f, FIN_PRAISE);
        }
        break;
    case FIN_PRAISE:
        if (game_finale_talk_over(game, input)) {
            f->board_from = game->player.body.pos;
            f->board_from_claire = game->claire.player.body.pos;
            finale_go(f, FIN_BOARD);
        }
        break;
    case FIN_BOARD:
        climb_aboard(game);
        if (f->t >= SLEIGH_BOARD_TIME) {
            f->events |= FINEV_TAKE_OFF;
            finale_go(f, FIN_AWAY);
        }
        break;
    default: {                                  /* FIN_AWAY: from here the sleigh ride has it */
        const float u = f->t / SLEIGH_OFF_TIME;
        f->sleigh.x += (40.0f + 320.0f * clampf(u, 0.0f, 1.0f)) * TICK_DT;
        f->sleigh.y = f->floor_y - AWAY_RISE * u * u;
        ride_along(game);
        if (f->t >= SLEIGH_OFF_TIME) {
            game_sleigh_ride_begin(game);
        }
        break;
    }
    }
}
