/*
 * game_chamber.c - See game_chamber.h.
 */
#include "world/game_chamber.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "world/game_finale.h"
#include "world/game_player.h"
#include "world/game_stage_clear.h"
#include "world/game_thing_blows.h"

#define CAGE_W 68.0f
#define CAGE_H 80.0f
#define CAGE_SHAKE_TIME 0.6f
#define FOUND_TIME 1.2f             /* Santa lifts his head */
#define PASSAGE_REACH_PX 12.0f
#define SANTA_OUT_PX 58.0f          /* how far out of the cage he steps */
#define STAND_BACK_BERNIE 104.0f    /* the bursting door sends them this far back from the cage: his room */
#define STAND_BACK_CLAIRE 124.0f
#define STAND_BACK_HOP 14.0f
#define STORY_WORRY_FROM 4          /* from this message on he is telling of the trance: his worried pose */

Rect game_cage_rect(const Game *game)
{
    return (Rect){ game->finale.cage_x - CAGE_W / 2.0f, game->finale.floor_y - CAGE_H, CAGE_W, CAGE_H };
}

typedef struct CageBlow {
    Rect cage;
    int struck;
} CageBlow;

static int strike_cage(void *field, Rect box, int dir)
{
    CageBlow *blow = field;
    (void)dir;
    if (!rect_overlaps(box, blow->cage)) {
        return 0;
    }
    blow->struck++;
    return 1;
}

/* Has any blow of his (or hers) landed on the cage this tick? */
static bool cage_struck(Game *game)
{
    CageBlow blow = { game_cage_rect(game), 0 };
    game_strike_things(game, strike_cage, &blow);
    return blow.struck > 0;
}

static void santa(Finale *f, SantaAct act)
{
    if (f->santa_act != act) {
        f->santa_act = act;
        f->santa_t = 0.0f;
    }
}

static void stand_back(Player *player, Vec2 from, float to_x, float floor_y, float u)
{
    const float x = minf(from.x + player->body.size.x / 2.0f, to_x);       /* one already further off only turns to look */
    game_finale_hop(player, from, (Vec2){ x, floor_y }, u, STAND_BACK_HOP);
}

/* His face and hands while he speaks. */
static void santa_speaks(Game *game, SantaAct worried_or_not, int worry_from)
{
    Finale *f = &game->finale;
    if (dialog_speaker(&game->dialog) != DIALOG_SANTA) {
        santa(f, SANTA_ACT_STAND);
    } else {
        santa(f, worry_from >= 0 && game->dialog.page >= worry_from ? worried_or_not : SANTA_ACT_TALK);
    }
}

static void next(Finale *f, FinalePhase phase, SantaAct act)
{
    finale_go(f, phase);
    santa(f, act);
}

void game_update_chamber(Game *game, const Input *input)
{
    Finale *f = &game->finale;
    const float him = game_player_center_x(game);
    f->cage_shake = maxf(f->cage_shake - TICK_DT / CAGE_SHAKE_TIME, 0.0f);
    switch (f->phase) {
    case FIN_WALK:
        if (him >= f->left + (float)(FINALE_FOUND_COLS * TILE_SIZE) && !game_player_down(game)) {
            f->locked = true;
            f->camera_floor = game->camera.x;
            f->events |= FINEV_SANTA;
            next(f, FIN_FOUND, SANTA_ACT_WAKE);
        }
        break;
    case FIN_FOUND:
        if (f->t >= FOUND_TIME && game->player.on_ground) {
            game_finale_talk(game, TALK_STORY);
            next(f, FIN_STORY, SANTA_ACT_STAND);
        }
        break;
    case FIN_STORY:
        santa_speaks(game, SANTA_ACT_WARN, STORY_WORRY_FROM);
        if (game_finale_talk_over(game, input)) {
            next(f, FIN_CAGE, SANTA_ACT_STAND);
        }
        break;
    case FIN_CAGE:
        if (cage_struck(game)) {
            f->cage_shake = 1.0f;
            f->events |= FINEV_CAGE_HIT;
            witch_boss_enter(&f->witch);
            next(f, FIN_ARRIVE, SANTA_ACT_WARN);
        }
        break;
    case FIN_ARRIVE:
        if (f->t >= FINALE_ARRIVE_TIME && game->player.on_ground) {
            game_finale_talk(game, TALK_THREAT);
            next(f, FIN_THREAT, SANTA_ACT_WARN);
        }
        break;
    case FIN_THREAT:
        if (game_finale_talk_over(game, input)) {
            witch_boss_fight(&f->witch);
            next(f, FIN_FIGHT, SANTA_ACT_STAND);
        }
        break;
    case FIN_FIGHT:
        if (witch_boss_defeated(&f->witch)) {
            next(f, FIN_BEATEN, SANTA_ACT_STAND);
        }
        break;
    case FIN_BEATEN:
        if (f->t >= FINALE_BEATEN_TIME && game->player.on_ground) {
            game_finale_talk(game, TALK_WARNING);
            next(f, FIN_WARNING, SANTA_ACT_STAND);
        }
        break;
    case FIN_WARNING:
        if (game_finale_talk_over(game, input)) {
            witch_boss_flee(&f->witch);
            next(f, FIN_LEAVE, SANTA_ACT_WARN);
        }
        break;
    case FIN_LEAVE:
        if (f->t >= FINALE_LEAVE_TIME) {
            next(f, FIN_FREE, SANTA_ACT_STAND);
        }
        break;
    case FIN_FREE:
        if (cage_struck(game)) {
            f->cage_shake = 1.0f;
            f->events |= FINEV_CAGE_BREAK;
            f->board_from = game->player.body.pos;
            f->board_from_claire = game->claire.player.body.pos;
            next(f, FIN_BREAK, SANTA_ACT_JOLLY);
        }
        break;
    case FIN_BREAK:
        f->cage_broken = clampf(f->t / FINALE_BREAK_TIME, 0.0f, 1.0f);
        f->santa_x = f->cage_x - 4.0f - SANTA_OUT_PX * clampf(2.0f * f->cage_broken - 1.0f, 0.0f, 1.0f);      /* the door off, he steps out */
        stand_back(&game->player, f->board_from, f->cage_x - STAND_BACK_BERNIE, f->floor_y, f->cage_broken * 2.0f);
        if (game->claire.present) {
            stand_back(&game->claire.player, f->board_from_claire, f->cage_x - STAND_BACK_CLAIRE, f->floor_y, f->cage_broken * 2.0f);
        }
        if (f->t >= FINALE_BREAK_TIME && game->player.on_ground) {
            f->events |= FINEV_SANTA;
            game_finale_talk(game, TALK_THANKS);
            next(f, FIN_THANKS, SANTA_ACT_JOLLY);
        }
        break;
    case FIN_THANKS:
        santa_speaks(game, SANTA_ACT_WARN, 1);
        if (game_finale_talk_over(game, input)) {
            f->santa_dir = -1;
            f->events |= FINEV_SANTA_RUNS;
            next(f, FIN_RUNS, SANTA_ACT_RUN);
        }
        break;
    case FIN_RUNS:
        f->santa_x -= SANTA_RUN_SPEED * TICK_DT;
        if (f->t >= FINALE_RUN_TIME || f->santa_x < game->camera.x - CAGE_W) {
            f->santa_gone = true;
            f->events |= FINEV_PASSAGE;
            finale_go(f, FIN_PASSAGE);
        }
        break;
    case FIN_PASSAGE:
        f->passage_open = clampf(f->t / FINALE_PASSAGE_TIME, 0.0f, 1.0f);
        if (f->passage_open >= 1.0f && game->player.on_ground && fabsf(him - f->passage_x) < PASSAGE_REACH_PX) {
            f->events |= FINEV_ENTER;
            finale_go(f, FIN_ENTER);
        }
        break;
    default:                                    /* FIN_ENTER, the last there is down here */
        if (f->t >= FINALE_ENTER_TIME) {
            game_finish_stage(game);            /* on into the Cold Cemetery */
        }
        break;
    }
}
