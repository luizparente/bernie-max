/*
 * painters.c - See painters.h.
 */
#include <string.h>

#include "../foes.h"
#include "core/tuning.h"
#include "painters.h"
#include "presentation/fx.h"
#include "render/draw_archers.h"
#include "render/draw_bats.h"
#include "render/draw_brutes.h"
#include "render/draw_burrowers.h"
#include "render/draw_cannoneers.h"
#include "render/draw_chuggers.h"
#include "render/draw_crows.h"
#include "render/draw_crushers.h"
#include "render/draw_golems.h"
#include "render/draw_gremlins.h"
#include "render/draw_grunts.h"
#include "render/draw_gulls.h"
#include "render/draw_ice_knights.h"
#include "render/draw_jumpers.h"
#include "render/draw_kite_scouts.h"
#include "render/draw_parrots.h"
#include "render/draw_penguins.h"
#include "render/draw_piranhas.h"
#include "render/draw_rollers.h"
#include "render/draw_scarecrows.h"
#include "render/draw_scuttlers.h"
#include "render/draw_sealions.h"
#include "render/draw_snipers.h"
#include "render/draw_snowlings.h"
#include "render/draw_swoopers.h"
#include "render/draw_swordsmen.h"
#include "render/draw_troopers.h"
#include "render/draw_trundlers.h"
#include "render/draw_walruses.h"
#include "render/draw_wanderers.h"

#define STAND_X 300.0f

void pose_creature(Game *game, int kind, Pose pose, int ticks)
{
    foe_world(game, kind);
    game->claire.present = false;
    Rect box = { STAND_X, FOE_FLOOR_Y - 18.0f, 10.0f, 10.0f };
    if (pose != POSE_IDLE) {                                    /* he has to be beside it to strike it */
        if (pose == POSE_FROZEN) {
            game->player.sword_hits = ICY_SWORD_HITS;
        }
        game->player.facing = FACING_RIGHT;
        game->player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
        (void)player_fist_rect(&game->player, &box);
    } else {
        game->player.body.pos.x = 40.0f;                        /* far off: it minds its own business */
    }
    put_foe_under_fist(game, kind, box);
    /* A toy is placed by its struck part: stand it back on the floor. */
    if (kind == FOE_JUMPER) {
        game->workshop.jumpers.items[0].feet.y = FOE_FLOOR_Y;
    } else if (kind == FOE_ROLLER) {
        memset(game->workshop.rollers.chutes, 0, sizeof game->workshop.rollers.chutes);     /* the ball alone, not the pipe it drops from */
    } else if (kind == FOE_CHUGGER) {
        game->workshop.chuggers.items[0].body.pos.y = FOE_FLOOR_Y - game->workshop.chuggers.items[0].body.size.y;
    }
    for (int i = 0; i < ticks; i++) {
        game_update(game, &(Input){ 0 });
    }
}

typedef struct Subject {
    int kind;
    const Game *game;
    int ox;
} Subject;

static void paint_creature(Shot *shot, const void *context)
{
    const Subject *subject = context;
    const Game *game = subject->game;
    SDL_Renderer *r = shot->renderer;
    const SpriteSheet *s = &shot->sheet;
    static Fx fx;
    fx_init(&fx, SHOT_W, 1u);
    const int ox = subject->ox;
    switch (subject->kind) {
    case FOE_PENGUIN: draw_penguins(r, s, game, &fx, ox, SHOT_W); break;
    case FOE_BAT: draw_bats(r, s, game, ox, SHOT_W); break;
    case FOE_BURROWER: draw_burrowers(r, s, game, ox, SHOT_W); break;
    case FOE_GULL: draw_gulls(r, s, game, ox, SHOT_W); break;
    case FOE_SEALION: draw_sealions(r, s, game, ox, SHOT_W, 0.0f); break;
    case FOE_GRUNT: draw_grunts(r, s, game, ox, SHOT_W); break;
    case FOE_SNIPER: draw_snipers(r, s, game, ox, SHOT_W); break;
    case FOE_CRUSHER: draw_crushers(r, s, game, ox, SHOT_W); break;
    case FOE_WANDERER: draw_wanderers(r, s, game, ox, SHOT_W); break;
    case FOE_SWORDSMAN: draw_swordsmen(r, s, game, ox, SHOT_W); break;
    case FOE_ARCHER: draw_archers(r, s, game, ox, SHOT_W); break;
    case FOE_SCUTTLER: draw_scuttlers(r, s, game, ox, SHOT_W); break;
    case FOE_PARROT: draw_parrots(r, s, game, ox, SHOT_W); break;
    case FOE_CANNONEER: draw_cannoneers(r, s, game, ox, SHOT_W); break;
    case FOE_GREMLIN: draw_gremlins(r, s, game, ox, SHOT_W); break;
    case FOE_SWOOPER: draw_swoopers(r, s, game, ox, SHOT_W); break;
    case FOE_GOLEM: draw_golems(r, s, game, ox, SHOT_W, 0.0f); break;
    case FOE_SNOWLING: draw_snowlings(r, s, game, ox, SHOT_W); break;
    case FOE_KITE: draw_kite_scouts(r, s, game, ox, SHOT_W); break;
    case FOE_KNIGHT: draw_ice_knights(r, s, game, ox, SHOT_W); break;
    case FOE_SCARECROW: draw_scarecrows(r, s, game, ox, SHOT_W); break;
    case FOE_CROW: draw_crows(r, s, game, ox, SHOT_W); break;
    case FOE_BRUTE: draw_brutes(r, s, game, ox, SHOT_W); break;
    case FOE_TROOPER: draw_troopers(r, s, game, ox, SHOT_W); break;
    case FOE_PIRANHA: draw_piranhas(r, s, game, ox, SHOT_W); break;
    case FOE_WALRUS: draw_walruses(r, s, game, ox, SHOT_W); break;
    case FOE_TRUNDLER: draw_trundlers(r, s, game, ox, SHOT_W); break;
    case FOE_JUMPER: draw_jumpers(r, s, game, ox, SHOT_W); break;
    case FOE_CHUGGER: draw_chuggers(r, s, game, ox, SHOT_W); break;
    default: draw_rollers(r, s, game, ox, SHOT_W, 0.0f); break;
    }
}

void creature_mask(Shot *shot, int kind, const Game *game, Mask *mask)
{
    const Subject subject = { kind, game, -(int)STAND_X + SHOT_W / 2 };
    shot_mask(shot, paint_creature, &subject, mask);
}

void creature_on_screen(Shot *shot, int kind, const Game *game, Mask *mask)
{
    const Subject subject = { kind, game, -(int)lroundf(game->camera.x) };
    shot_mask(shot, paint_creature, &subject, mask);
}
