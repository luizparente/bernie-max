/*
 * game_claire.[ch] - Claire and the world (see game_claire.h).
 */
#include "world/game_claire.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "npc/bat.h"
#include "npc/burrower.h"
#include "npc/chugger.h"
#include "npc/crusher.h"
#include "npc/grunt.h"
#include "npc/gull.h"
#include "npc/jumper.h"
#include "npc/penguin.h"
#include "npc/sealion.h"
#include "npc/sniper.h"
#include "npc/trundler.h"
#include "items/coins.h"
#include "world/game_cart.h"
#include "world/game_flight.h"
#include "world/game_slide.h"
#include "world/game_player.h"
#include "world/roller.h"

static ClaireSenses senses_of_him(const Game *game)
{
    const Body *him = &game->player.body;
    return (ClaireSenses){ .leader_feet = { game_player_center_x(game), him->pos.y + him->size.y }, .leader_facing = (int)game->player.facing,
                           .leader_grounded = game->player.on_ground, .leader_out = game_player_down(game),
                           .view_left = game->camera.x, .view_right = game->camera.x + (float)game->view_w };
}

void game_bring_claire(Game *game)
{
    ClaireSenses senses = senses_of_him(game);
    senses.view_right = senses.view_left;                  /* (placed, not run in: through a door or into a level she is beside him, with no one to see her come) */
    if (!game->claire.present) {
        claire_init(&game->claire, senses.leader_feet, CLAIRE_CPU);
    }
    claire_rejoin(&game->claire, &game->map, &senses);
    game->claire.events = 0;                    /* (she is simply there: the puff and the pips are for hopping back in) */
}

void game_place_claire(Game *game)
{
    game->claire = (Claire){ 0 };
    game->dialog = (Dialog){ 0 };
    game->meeting = MEETING_NONE;
    if (game->params.theme == LEVEL_THEME_WORKSHOP || game->finale.kind != FINALE_NONE) {
        game_bring_claire(game);                /* he finds her at the start of the Elf Workshop: from then on she is with him (carry.h) */
    }
}

bool game_claire_foe_in(const Game *game, Rect zone)
{
    const Workshop *workshop = &game->workshop;
    return penguins_touching(&game->penguins, zone) >= 0 || bats_touching(&game->bats, zone) >= 0 || burrowers_touching(&game->burrowers, zone) >= 0 ||
           gulls_touching(&game->gulls, zone) >= 0 || sealions_touching(&game->sealions, zone) >= 0 || grunts_touching(&game->grunts, zone) >= 0 ||
           snipers_touching(&game->snipers, zone) >= 0 || crushers_touching(&game->crushers, zone) >= 0 ||
           trundlers_touching(&workshop->trundlers, zone) >= 0 || jumpers_touching(&workshop->jumpers, zone) >= 0 ||
           chuggers_touching(&workshop->chuggers, zone) >= 0 || rollers_touching(&workshop->rollers, zone) >= 0 ||
           wanderers_touching(&game->pass.wanderers, zone) >= 0 || swordsmen_touching(&game->pass.swordsmen, zone) >= 0 ||
           archers_touching(&game->pass.archers, zone) >= 0 || scuttlers_touching(&game->wreck.scuttlers, zone) >= 0 ||
           parrots_touching(&game->wreck.parrots, zone) >= 0 || cannoneers_touching(&game->wreck.cannoneers, zone) >= 0 ||
           gremlins_touching(&game->mine.gremlins, zone) >= 0 || swoopers_touching(&game->mine.swoopers, zone) >= 0 || golems_touching(&game->mine.golems, zone) >= 0 ||
           snowlings_touching(&game->fort.snowlings, zone) >= 0 || kite_scouts_touching(&game->fort.kites, zone) >= 0 || ice_knights_touching(&game->fort.knights, zone) >= 0 ||
           scarecrows_touching(&game->stables.scarecrows, zone) >= 0 || crows_touching(&game->stables.crows, zone) >= 0 || brutes_touching(&game->stables.brutes, zone) >= 0 ||
           troopers_touching(&game->falls.troopers, zone) >= 0 || piranhas_touching(&game->falls.piranhas, zone) >= 0 || walruses_touching(&game->falls.walruses, zone) >= 0 ||
           cog_beetles_touching(&game->clocktower.beetles, zone) >= 0 || cuckoos_touching(&game->clocktower.cuckoos, zone) >= 0 || gargoyles_touching(&game->clocktower.gargoyles, zone) >= 0 ||
           steam_macaques_touching(&game->hotsprings.macaques, zone) >= 0 || kettle_wisps_touching(&game->hotsprings.wisps, zone) >= 0 || geyser_toads_touching(&game->hotsprings.toads, zone) >= 0 ||
           courtiers_touching(&game->halls.courtiers, zone) >= 0 || prism_sprites_touching(&game->halls.prisms, &game->map, zone, NULL) >= 0 || glass_sentinels_touching(&game->halls.sentinels, zone, NULL) >= 0 ||
           wanderers_touching(&game->finale.skeletons, zone) >= 0 || zombies_touching(&game->finale.zombies, zone) >= 0 || ghosts_touching(&game->finale.ghosts, zone) >= 0 ||
           crows_touching(&game->finale.crows, zone) >= 0;
}

/* The creature within her reach, as the side it is on: the one she is facing first, else the other; 0 for none. */
static int foe_side(const Game *game)
{
    const Body *body = &game->claire.player.body;
    const int facing = (int)game->claire.player.facing;
    for (int i = 0; i < 2; i++) {
        const int side = i == 0 ? facing : -facing;
        const Rect zone = { side > 0 ? body->pos.x + body->size.x : body->pos.x - CLAIRE_FOE_REACH_PX, body->pos.y - 2.0f,
                            CLAIRE_FOE_REACH_PX, body->size.y + 4.0f };
        if (game_claire_foe_in(game, zone)) {
            return side;
        }
    }
    return 0;
}

/* The coin she would run after, if any: the nearest one she can take (out of its pick-up delay, not yet gone) that she can reach and that is not far from him. */
static bool coin_wanted(const Game *game, Vec2 *at)
{
    const Claire *claire = &game->claire;
    const float x = claire_center_x(claire);
    const float feet = claire_feet_y(claire);
    float best = CLAIRE_COIN_REACH_PX;
    bool found = false;
    for (int i = 0; i < MAX_COINS; i++) {
        const Coin *coin = &game->coins.items[i];
        const Vec2 middle = { coin->body.pos.x + coin->body.size.x / 2.0f, coin->body.pos.y + coin->body.size.y / 2.0f };
        if (!coin->active || coin->taken || coin->age < COIN_PICKUP_DELAY || fabsf(middle.x - game_player_center_x(game)) > CLAIRE_COIN_LEASH_PX ||
            middle.y < feet - CLAIRE_COIN_UP_PX || middle.y > feet + CLAIRE_COIN_DOWN_PX || fabsf(middle.x - x) >= best) {
            continue;
        }
        best = fabsf(middle.x - x);
        *at = middle;
        found = true;
    }
    return found;
}

void game_claire_take_coins(Game *game)
{
    if (game->claire.present && !game_flying(game) && !game_sliding(game)) {
        game->money += COIN_VALUE * coins_collect(&game->coins, body_rect(&game->claire.player.body));
    }
}

void game_update_claire(Game *game, uint32_t her_pad)
{
    Claire *claire = &game->claire;
    if (!claire->present || game_flying(game) || game_sliding(game)) {      /* (the plane has one seat: she waits on the ground and hops in beside him when he lands; on the sledge she rides behind him, drawn there) */
        return;
    }
    ClaireSenses senses = senses_of_him(game);
    senses.foe_dir = foe_side(game);
    senses.coin = coin_wanted(game, &senses.coin_at);
    senses.cart = game_cart_claire_riding(game);
    if (claire->control == CLAIRE_CPU) {
        claire_think(claire, &game->map, &senses);
        claire_press(claire, claire->held);
        claire->player.run_scale = senses.cart ? MINE_CART_SPEED_SCALE : (claire->dashing ? CLAIRE_DASH_SCALE : 0.0f);      /* (in her cart she goes at his pace) */
    } else {
        claire->events = 0;
        claire_press(claire, her_pad);
    }
    claire->player.snowless = game->player.snowless;       /* the same ground as his: snow, or none (and she carries nothing) */
    claire->player.polished = game->player.polished;
    player_update(&claire->player, &claire->pad, &game->map, &game->canes, &game->boomerang_item, &game->lantern_item,
                  &game->penguins, &game->projectiles, &game->debris, &game->fireball);
}

bool game_claire_fist(const Game *game, Rect *fist, int *dir)
{
    if (!game->claire.present || !player_fist_rect(&game->claire.player, fist)) {
        return false;
    }
    if (dir != NULL) {
        *dir = (int)game->claire.player.facing;
    }
    return true;
}
