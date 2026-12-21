/*
 * foes.c - Every creature that can be struck, one row each, and how to stand one in front of him and tell that a blow reached it (see foes.h).
 * Shared by test_claire.c and by `make checks` (tests/checks/), so a creature is described once.
 */
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/bat.h"
#include "npc/burrower.h"
#include "npc/chugger.h"
#include "npc/crusher.h"
#include "npc/grunt.h"
#include "npc/gull.h"
#include "npc/jumper.h"
#include "npc/penguin.h"
#include "npc/sealion.h"
#include "npc/archer.h"
#include "npc/sniper.h"
#include "npc/swordsman.h"
#include "npc/golem.h"
#include "npc/gremlin.h"
#include "npc/swooper.h"
#include "npc/wanderer.h"
#include "npc/scuttler.h"
#include "npc/scarecrow.h"
#include "npc/crow.h"
#include "npc/brute.h"
#include "npc/parrot.h"
#include "npc/cannoneer.h"
#include "npc/piranha.h"
#include "npc/trooper.h"
#include "npc/walrus.h"
#include "npc/tank.h"
#include "npc/trundler.h"
#include "world/game_player.h"
#include "world/levelgen.h"
#include "world/roller.h"
#include "foes.h"
#include "test.h"

#define VIEW_W 480
#define FLOOR_Y FOE_FLOOR_Y
#define FLOOR_ROW FOE_FLOOR_ROW

static const Foe k_foes[FOE_ALL] = {
    [FOE_PENGUIN] = { "penguin", LEVEL_THEME_FOREST },      [FOE_BAT] = { "bat", LEVEL_THEME_CAVE },
    [FOE_BURROWER] = { "burrower", LEVEL_THEME_CAVE },      [FOE_GULL] = { "gull", LEVEL_THEME_LAKE },
    [FOE_SEALION] = { "sealion", LEVEL_THEME_LAKE },        [FOE_GRUNT] = { "grunt", LEVEL_THEME_VILLAGE },
    [FOE_SNIPER] = { "sniper", LEVEL_THEME_VILLAGE },       [FOE_CRUSHER] = { "crusher", LEVEL_THEME_VILLAGE },
    [FOE_WANDERER] = { "wanderer", LEVEL_THEME_PASS },      [FOE_SWORDSMAN] = { "swordsman", LEVEL_THEME_PASS },
    [FOE_ARCHER] = { "archer", LEVEL_THEME_PASS },          [FOE_SCUTTLER] = { "scuttler", LEVEL_THEME_WRECK },
    [FOE_PARROT] = { "parrot", LEVEL_THEME_WRECK },         [FOE_CANNONEER] = { "cannoneer", LEVEL_THEME_WRECK },
    [FOE_GREMLIN] = { "gremlin", LEVEL_THEME_MINE },        [FOE_SWOOPER] = { "swooper", LEVEL_THEME_MINE },
    [FOE_GOLEM] = { "golem", LEVEL_THEME_MINE },            [FOE_SNOWLING] = { "snowling", LEVEL_THEME_FORT },
    [FOE_KITE] = { "kite_scout", LEVEL_THEME_FORT },        [FOE_KNIGHT] = { "ice_knight", LEVEL_THEME_FORT },
    [FOE_SCARECROW] = { "scarecrow", LEVEL_THEME_STABLES }, [FOE_CROW] = { "crow", LEVEL_THEME_STABLES },
    [FOE_BRUTE] = { "brute", LEVEL_THEME_STABLES },         [FOE_TROOPER] = { "trooper", LEVEL_THEME_FALLS },
    [FOE_PIRANHA] = { "piranha", LEVEL_THEME_FALLS },       [FOE_WALRUS] = { "walrus", LEVEL_THEME_FALLS },
    [FOE_TRUNDLER] = { "trundler", LEVEL_THEME_WORKSHOP },  [FOE_JUMPER] = { "jumper", LEVEL_THEME_WORKSHOP },
    [FOE_CHUGGER] = { "chugger", LEVEL_THEME_WORKSHOP },    [FOE_ROLLER] = { "roller", LEVEL_THEME_WORKSHOP },
};

const Foe *foe_info(int kind)
{
    return &k_foes[kind];
}

/* The creature of kind `kind` where the fist is, in a state in which it can be struck. */
void put_foe_under_fist(Game *game, int kind, Rect fist)
{
    const Vec2 middle = { fist.x + fist.w / 2.0f, fist.y + fist.h / 2.0f };
    const Vec2 feet = { middle.x, FLOOR_Y };
    switch (kind) {
    case FOE_PENGUIN: CHECK(penguins_add(&game->penguins, feet, 1, FACING_LEFT) >= 0); break;
    case FOE_BAT:
        CHECK(bats_add(&game->bats, middle, 3u));
        game->bats.items[0].phase = BAT_FLUTTER;
        game->bats.items[0].centre = middle;                    /* (it flutters about its centre, and begins on it) */
        game->bats.items[0].pos = middle;
        game->bats.items[0].time = 0.0f;
        break;
    case FOE_BURROWER:
        CHECK(burrowers_add(&game->burrowers, feet, 3u));
        game->burrowers.items[0].phase = BURROWER_GRAB;
        break;
    case FOE_GULL:
        CHECK(gulls_add(&game->gulls, middle, 3u));
        game->gulls.items[0].phase = GULL_PECK;                 /* (hanging there jabbing, at the end of its dive) */
        game->gulls.items[0].to = middle;
        game->gulls.items[0].pos = middle;
        game->gulls.items[0].time = 0.0f;
        break;
    case FOE_SEALION:
        CHECK(sealions_add_sleeper(&game->sealions, feet, 3u) >= 0);
        game->sealions.items[0].phase = SEALION_CHARGING;
        game->sealions.items[0].body.pos = (Vec2){ middle.x - game->sealions.items[0].body.size.x / 2.0f, FLOOR_Y - game->sealions.items[0].body.size.y };
        break;
    case FOE_GRUNT: CHECK(grunts_add(&game->grunts, feet, FACING_LEFT, 3u)); break;
    case FOE_SNIPER: CHECK(snipers_add(&game->snipers, feet, FACING_LEFT, 3u)); break;
    case FOE_WANDERER: CHECK(wanderers_add(&game->pass.wanderers, feet, FACING_LEFT, false)); break;
    case FOE_SWORDSMAN: CHECK(swordsmen_add(&game->pass.swordsmen, feet, FACING_LEFT)); break;
    case FOE_ARCHER: CHECK(archers_add(&game->pass.archers, feet, FACING_LEFT, 3u)); break;
    case FOE_SCUTTLER: CHECK(scuttlers_add(&game->wreck.scuttlers, feet, FACING_LEFT, 3u)); break;
    case FOE_PARROT:
        CHECK(parrots_add(&game->wreck.parrots, middle, FACING_LEFT));
        game->wreck.parrots.items[0].state = PARROT_DIVING;                 /* (a perched one is no threat: it is the dive she must see) */
        game->wreck.parrots.items[0].to = middle;
        break;
    case FOE_CANNONEER: CHECK(cannoneers_add(&game->wreck.cannoneers, feet, FACING_LEFT, 3u)); break;
    case FOE_GREMLIN: CHECK(gremlins_add(&game->mine.gremlins, feet, FACING_LEFT, 3u)); break;
    case FOE_SWOOPER:
        CHECK(swoopers_add(&game->mine.swoopers, middle.x, 0.0f, FACING_LEFT));
        game->mine.swoopers.items[0].state = SWOOPER_DIVING;                /* (on the level part of a dive, right where her fist is) */
        game->mine.swoopers.items[0].start_x = middle.x;
        game->mine.swoopers.items[0].end_x = middle.x;
        game->mine.swoopers.items[0].hang_y = middle.y - SWOOPER_HEIGHT / 2.0f;
        game->mine.swoopers.items[0].depth = 0.0f;
        game->mine.swoopers.items[0].body.pos = (Vec2){ middle.x - SWOOPER_WIDTH / 2.0f, middle.y - SWOOPER_HEIGHT / 2.0f };
        break;
    case FOE_GOLEM:
        CHECK(golems_add(&game->mine.golems, feet, FACING_LEFT));
        game->mine.golems.items[0].state = GOLEM_PULSING;                   /* (only the glowing weak point takes a blow) */
        break;
    case FOE_SNOWLING: CHECK(snowlings_add(&game->fort.snowlings, feet, FACING_LEFT, 3u)); break;
    case FOE_KITE:
        CHECK(kite_scouts_add(&game->fort.kites, middle.x, middle.y + KITE_ALTITUDE_PX + KITE_HEIGHT / 2.0f, 3u));
        game->fort.kites.items[0].phase = 0.0f;                  /* (it sweeps about its place: begin in the middle of the sweep, level) */
        game->fort.kites.items[0].body.pos = (Vec2){ middle.x - KITE_WIDTH / 2.0f, middle.y - KITE_HEIGHT / 2.0f };
        break;
    case FOE_KNIGHT: CHECK(ice_knights_add(&game->fort.knights, feet, FACING_LEFT)); break;
    case FOE_SCARECROW: CHECK(scarecrows_add(&game->stables.scarecrows, feet, FACING_LEFT, 3u)); break;
    case FOE_CROW: CHECK(crows_add(&game->stables.crows, feet, FACING_LEFT)); break;
    case FOE_BRUTE: CHECK(brutes_add(&game->stables.brutes, feet, FACING_LEFT)); break;
    case FOE_TROOPER: CHECK(troopers_add(&game->falls.troopers, feet, FACING_LEFT, 3u)); break;
    case FOE_PIRANHA:
        CHECK(piranhas_add(&game->falls.piranhas, middle.x, middle.y, 0.0f));
        game->falls.piranhas.items[0].state = PIRANHA_LEAPING;              /* (only one that has leapt out of the water can be hit) */
        game->falls.piranhas.items[0].body.pos = (Vec2){ middle.x - PIRANHA_WIDTH / 2.0f, middle.y - PIRANHA_HEIGHT / 2.0f };
        break;
    case FOE_WALRUS: CHECK(walruses_add(&game->falls.walruses, feet, FACING_LEFT, 3u)); break;
    case FOE_TRUNDLER: CHECK(trundlers_add(&game->workshop.trundlers, (Vec2){ middle.x, FLOOR_Y }, FACING_LEFT, 3u)); break;
    case FOE_JUMPER: {                                                          /* risen out of its box: only then is it struck */
        CHECK(jumpers_add(&game->workshop.jumpers, (Vec2){ middle.x, FLOOR_Y }, 3u));
        Jumper *jumper = &game->workshop.jumpers.items[0];
        jumper->state = JUMPER_HOLDING;
        const Rect head = jumper_head_rect(jumper);
        jumper->feet.x += middle.x - (head.x + head.w / 2.0f);
        jumper->feet.y += middle.y - (head.y + head.h / 2.0f);
        break;
    }
    case FOE_CHUGGER: {                                                         /* a blow on the roof, not the clank on its body */
        CHECK(chuggers_add(&game->workshop.chuggers, middle.x, FLOOR_Y, FACING_LEFT, 3u));
        Chugger *chugger = &game->workshop.chuggers.items[0];
        const Rect roof = chugger_roof_rect(chugger);
        chugger->body.pos.x += middle.x - (roof.x + roof.w / 2.0f);
        chugger->body.pos.y += middle.y - (roof.y + roof.h / 2.0f);
        break;
    }
    case FOE_ROLLER: {
        CHECK(rollers_add_chute(&game->workshop.rollers, (Vec2){ middle.x, FLOOR_Y - 20.0f }, -1, 0.0f));
        CHECK(rollers_drop(&game->workshop.rollers, 0, 3u));
        Roller *roller = &game->workshop.rollers.items[0];
        roller->body.pos.x += middle.x - (roller_rect(roller).x + roller_rect(roller).w / 2.0f);
        roller->body.pos.y += middle.y - (roller_rect(roller).y + roller_rect(roller).h / 2.0f);
        break;
    }
    default: CHECK(crushers_add(&game->crushers, feet, FACING_LEFT)); break;
    }
}

/* Has the creature of kind `kind` been struck? (its own sign of it) */
bool foe_struck(const Game *game, int kind)
{
    switch (kind) {
    case FOE_PENGUIN: return game->penguins.items[0].state != PENGUIN_WALKING;
    case FOE_BAT: return game->bats.items[0].phase == BAT_STRUCK;
    case FOE_BURROWER: return game->burrowers.items[0].phase == BURROWER_RETREAT;
    case FOE_GULL: return game->gulls.items[0].phase == GULL_STRUCK;
    case FOE_SEALION: return game->sealions.items[0].phase == SEALION_STUNNED;
    case FOE_GRUNT: return game->grunts.items[0].state == GRUNT_FLUNG;
    case FOE_SNIPER: return game->snipers.items[0].state == SNIPER_FLUNG;
    case FOE_WANDERER: return game->pass.wanderers.items[0].state == WANDERER_COLLAPSED;
    case FOE_SWORDSMAN: return game->pass.swordsmen.items[0].state == SWORDSMAN_COLLAPSED;
    case FOE_ARCHER: return game->pass.archers.items[0].state == ARCHER_COLLAPSED;
    case FOE_SCUTTLER: return game->wreck.scuttlers.items[0].state == SCUTTLER_FLUNG;
    case FOE_PARROT: return game->wreck.parrots.items[0].state == PARROT_FLUNG;
    case FOE_CANNONEER: return game->wreck.cannoneers.items[0].state == CANNONEER_STAGGERED;
    case FOE_GREMLIN: return game->mine.gremlins.items[0].state == GREMLIN_FLUNG;
    case FOE_SWOOPER: return game->mine.swoopers.items[0].state == SWOOPER_FLUNG;
    case FOE_GOLEM: return game->mine.golems.items[0].hits == 1;
    case FOE_SNOWLING: return game->fort.snowlings.items[0].state == SNOWLING_FLUNG;
    case FOE_KITE: return game->fort.kites.items[0].state == KITE_FLUNG;
    case FOE_KNIGHT: return game->fort.knights.items[0].state == KNIGHT_STAGGERED;                  /* (the first blow cracks its shield; the second flings it) */
    case FOE_SCARECROW: return game->stables.scarecrows.items[0].state == SCARECROW_FLUNG;
    case FOE_CROW: return game->stables.crows.items[0].state == CROW_FLUNG;
    case FOE_BRUTE: return game->stables.brutes.items[0].hits == 1;
    case FOE_TROOPER: return game->falls.troopers.items[0].state == TROOPER_FLUNG;
    case FOE_PIRANHA: return game->falls.piranhas.items[0].state == PIRANHA_FLUNG;
    case FOE_WALRUS: return game->falls.walruses.items[0].state == WALRUS_STUNNED;        /* (the first of its two blows) */
    case FOE_TRUNDLER: return game->workshop.trundlers.items[0].state == TRUNDLER_FLUNG;
    case FOE_JUMPER: return game->workshop.jumpers.items[0].state == JUMPER_KNOCKED;
    case FOE_CHUGGER: return game->workshop.chuggers.items[0].hits_left < CHUGGER_HITS;
    case FOE_ROLLER: return game->workshop.rollers.items[0].popped > 0.0f;
    default: return game->crushers.items[0].hp < CRUSHER_HP || game->crushers.items[0].state == CRUSHER_FLUNG;
    }
}

/* A flat floor in a forest game with none of the creatures of any stage, and only the stage that kind `kind` lives in "present". */
void foe_world(Game *game, int kind)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(game_init(game, VIEW_W, 21u, &params));
    penguins_clear(&game->penguins);
    bats_clear(&game->bats);
    burrowers_clear(&game->burrowers);
    gulls_clear(&game->gulls);
    sealions_clear(&game->sealions);
    grunts_clear(&game->grunts);
    snipers_clear(&game->snipers);
    crushers_clear(&game->crushers);
    wanderers_clear(&game->pass.wanderers);
    swordsmen_clear(&game->pass.swordsmen);
    archers_clear(&game->pass.archers);
    scuttlers_clear(&game->wreck.scuttlers);
    parrots_clear(&game->wreck.parrots);
    cannoneers_clear(&game->wreck.cannoneers);
    gremlins_clear(&game->mine.gremlins);
    swoopers_clear(&game->mine.swoopers);
    golems_clear(&game->mine.golems);
    snowlings_clear(&game->fort.snowlings);
    kite_scouts_clear(&game->fort.kites);
    ice_knights_clear(&game->fort.knights);
    game->fort.present = kind >= FOE_SNOWLING && kind <= FOE_KNIGHT;      /* (the fort's three only there) */
    memset(&game->stables, 0, sizeof game->stables);
    game->stables.present = kind >= FOE_SCARECROW && kind <= FOE_BRUTE;   /* (the stables' three only there) */
    troopers_clear(&game->falls.troopers);
    piranhas_clear(&game->falls.piranhas);
    walruses_clear(&game->falls.walruses);
    game->falls.present = kind >= FOE_TROOPER && kind <= FOE_WALRUS;     /* (Arctic Falls' three only there) */
    game->mine.present = kind >= FOE_GREMLIN && kind <= FOE_GOLEM;        /* (the mine's three are only heard there) */
    if (kind >= FOE_KINDS) {
        game->params.theme = LEVEL_THEME_WORKSHOP;                        /* (the toys only move in the toy factory) */
        trundlers_clear(&game->workshop.trundlers);
        jumpers_clear(&game->workshop.jumpers);
        chuggers_clear(&game->workshop.chuggers);
    }
    game->pass.present = kind >= FOE_WANDERER && kind <= FOE_ARCHER;     /* (Blizzard Pass's three are only alive there) */
    game->wreck.present = kind >= FOE_SCUTTLER && kind <= FOE_CANNONEER;   /* (the wreck's three only there) */
    for (int col = 0; col < game->map.cols; col++) {
        for (int row = 0; row < game->map.rows; row++) {
            tilemap_set(&game->map, col, row, row >= FLOOR_ROW ? TILE_GROUND : TILE_EMPTY);
        }
    }
    player_init(&game->player, (Vec2){ 400.0f, FLOOR_Y });
    claire_init(&game->claire, (Vec2){ 380.0f, FLOOR_Y }, CLAIRE_CPU);
    game->camera.x = 200.0f;
    for (int i = 0; i < 40; i++) {
        game_update(game, &(Input){ 0 });
    }
}
