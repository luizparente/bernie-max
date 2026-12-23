/*
 * game_time_stop.[ch] - See game_time_stop.h.
 */
#include "world/game_time_stop.h"
#include "world/foe_shots.h"

#include <string.h>

#include "core/config.h"
#include "npc/freeze.h"
#include "world/clock_machines.h"
#include "world/game_watch.h"

bool game_time_stopped(const Game *game, Rect box)
{
    return clock_in_ring(box, game->clocktower.pulse_at, game_watch_stop_radius(game));
}

/* Keeps a copy of a thing as it stands, to be put back at the end of the tick unless something happens to it. */
static void keep(TimeHold *hold, float *frozen, void *item, size_t size, void *events, size_t events_size)
{
    if (hold->kept_count >= MAX_HELD || hold->kept_used + size > TIME_HOLD_BYTES) {
        return;
    }
    const int at = hold->kept_count++;
    hold->kept_things[at].frozen = frozen;
    hold->kept_things[at].item = item;
    hold->kept_things[at].at = hold->kept_used;
    hold->kept_things[at].size = size;
    hold->kept_things[at].events = events;
    hold->kept_things[at].events_size = events_size;
    hold->kept_things[at].was = frozen != NULL ? *frozen : 0.0f;
    memcpy(hold->kept + hold->kept_used, item, size);
    hold->kept_used += size;
    if (frozen != NULL) {
        *frozen = FREEZE_HELD;
    }
}

static void hide_shot(TimeHold *hold, bool *active, void *events, size_t events_size)
{
    if (hold->shot_count < MAX_HELD) {
        const int at = hold->shot_count++;
        hold->shots[at].active = active;
        hold->shots[at].events = events;
        hold->shots[at].events_size = events_size;
        *active = false;
    }
}

/* A rect about a point, for the things that are only a place. */
static Rect about(float x, float y)
{
    return (Rect){ x - 4.0f, y - 4.0f, 8.0f, 8.0f };
}

/* One line a kind. `live` says it is there and has not been struck away (a struck one flies on: it has been thrown). */
#define CREATURES(Type, list, count, box, live)                                                              \
    for (int i = 0; i < (count); i++) {                                                                             \
        Type *c = &(list)[i];                                                                                       \
        if (c->active && (live) && game_time_stopped(game, (box))) {                                                \
            keep(hold, &c->frozen, c, sizeof *c, &c->events, sizeof c->events);                                         \
        }                                                                                                           \
    }

static void creatures(Game *game, TimeHold *hold)
{
    CREATURES(Penguin, game->penguins.items, MAX_PENGUINS, penguin_rect(c), c->state != PENGUIN_FLYING)
    CREATURES(Bat, game->bats.items, MAX_BATS, bat_rect(c), c->phase != BAT_STRUCK)
    CREATURES(Burrower, game->burrowers.items, MAX_BURROWERS, burrower_rect(c), c->phase != BURROWER_HIDDEN)
    CREATURES(Gull, game->gulls.items, MAX_GULLS, gull_rect(c), c->phase != GULL_STRUCK)
    CREATURES(Sealion, game->sealions.items, MAX_SEALIONS, sealion_rect(c), c->phase != SEALION_STUNNED)
    CREATURES(Grunt, game->grunts.items, MAX_GRUNTS, grunt_rect(c), c->state != GRUNT_FLUNG)
    CREATURES(Sniper, game->snipers.items, MAX_SNIPERS, sniper_rect(c), c->state != SNIPER_FLUNG)
    CREATURES(Crusher, game->crushers.items, MAX_CRUSHERS, crusher_rect(c), c->state != CRUSHER_FLUNG)
    CREATURES(Trundler, game->workshop.trundlers.items, MAX_TRUNDLERS, trundler_rect(c), c->state != TRUNDLER_FLUNG)
    CREATURES(Jumper, game->workshop.jumpers.items, MAX_JUMPERS, jumper_head_rect(c), c->state != JUMPER_KNOCKED)
    CREATURES(Chugger, game->workshop.chuggers.items, MAX_CHUGGERS, chugger_rect(c), c->state != CHUGGER_DOWN && c->state != CHUGGER_STUNNED)
    CREATURES(Wanderer, game->pass.wanderers.items, MAX_WANDERERS, wanderer_rect(c), c->state != WANDERER_COLLAPSED)
    CREATURES(Swordsman, game->pass.swordsmen.items, MAX_SWORDSMEN, swordsman_rect(c), c->state != SWORDSMAN_COLLAPSED)
    CREATURES(Archer, game->pass.archers.items, MAX_ARCHERS, archer_rect(c), c->state != ARCHER_COLLAPSED)
    CREATURES(Scuttler, game->wreck.scuttlers.items, MAX_SCUTTLERS, scuttler_rect(c), c->state != SCUTTLER_FLUNG)
    CREATURES(Parrot, game->wreck.parrots.items, MAX_PARROTS, parrot_rect(c), c->state != PARROT_FLUNG)
    CREATURES(Cannoneer, game->wreck.cannoneers.items, MAX_CANNONEERS, cannoneer_rect(c), c->state != CANNONEER_FLUNG && c->state != CANNONEER_STAGGERED)
    CREATURES(Gremlin, game->mine.gremlins.items, MAX_GREMLINS, gremlin_rect(c), c->state != GREMLIN_FLUNG)
    CREATURES(Swooper, game->mine.swoopers.items, MAX_SWOOPERS, swooper_rect(c), c->state != SWOOPER_FLUNG)
    CREATURES(Golem, game->mine.golems.items, MAX_GOLEMS, golem_rect(c), c->state != GOLEM_FLUNG)
    CREATURES(Snowling, game->fort.snowlings.items, MAX_SNOWLINGS, snowling_rect(c), c->state != SNOWLING_FLUNG)
    CREATURES(KiteScout, game->fort.kites.items, MAX_KITE_SCOUTS, kite_scout_rect(c), c->state != KITE_FLUNG)
    CREATURES(IceKnight, game->fort.knights.items, MAX_ICE_KNIGHTS, ice_knight_rect(c), c->state != KNIGHT_FLUNG && c->state != KNIGHT_STAGGERED)
    CREATURES(Scarecrow, game->stables.scarecrows.items, MAX_SCARECROWS, scarecrow_rect(c), c->state != SCARECROW_FLUNG)
    CREATURES(Crow, game->stables.crows.items, MAX_CROWS, crow_rect(c), c->state != CROW_FLUNG)
    CREATURES(Brute, game->stables.brutes.items, MAX_BRUTES, brute_rect(c), c->state != BRUTE_FLUNG)
    CREATURES(Trooper, game->falls.troopers.items, MAX_TROOPERS, trooper_rect(c), c->state != TROOPER_FLUNG)
    CREATURES(Piranha, game->falls.piranhas.items, MAX_PIRANHAS, piranha_rect(c), c->state != PIRANHA_FLUNG)
    CREATURES(Walrus, game->falls.walruses.items, MAX_WALRUSES, walrus_rect(c), c->state != WALRUS_FLUNG && c->state != WALRUS_STUNNED)
    CREATURES(CogBeetle, game->clocktower.beetles.items, MAX_COG_BEETLES, body_rect(&c->body), c->state != BEETLE_FLUNG)
    CREATURES(Cuckoo, game->clocktower.cuckoos.items, MAX_CUCKOOS, cuckoo_rect(c), c->state != CUCKOO_FLUNG)
    CREATURES(Gargoyle, game->clocktower.gargoyles.items, MAX_GARGOYLES, gargoyle_rect(c), c->state != GARGOYLE_FLUNG && c->state != GARGOYLE_STAGGERED)
    CREATURES(SteamMacaque, game->hotsprings.macaques.items, MAX_MACAQUES, steam_macaque_rect(c), c->state != MACAQUE_FLUNG)
    CREATURES(KettleWisp, game->hotsprings.wisps.items, MAX_WISPS, kettle_wisp_rect(c), c->state != WISP_FLUNG)
    CREATURES(GeyserToad, game->hotsprings.toads.items, MAX_TOADS, geyser_toad_rect(c), c->state != TOAD_FLUNG && c->state != TOAD_STRUCK)
    CREATURES(Courtier, game->halls.courtiers.items, MAX_COURTIERS, courtier_rect(c), c->state != COURTIER_FLUNG && c->state != COURTIER_HURT)
    CREATURES(PrismSprite, game->halls.prisms.items, MAX_PRISM_SPRITES, prism_sprite_rect(c), c->state != PRISM_FLUNG && c->state != PRISM_HURT)
    CREATURES(GlassSentinel, game->halls.sentinels.items, MAX_GLASS_SENTINELS, glass_sentinel_rect(c), c->state != SENTINEL_FLUNG && c->state != SENTINEL_HURT)
    CREATURES(Wanderer, game->finale.skeletons.items, MAX_WANDERERS, wanderer_rect(c), c->state != WANDERER_COLLAPSED)
    CREATURES(Zombie, game->finale.zombies.items, MAX_ZOMBIES, zombie_rect(c), c->state != ZOMBIE_FLUNG && c->state != ZOMBIE_SINKING)
    CREATURES(Ghost, game->finale.ghosts.items, MAX_GHOSTS, ghost_rect(c), c->state != GHOST_FLUNG)
    CREATURES(Crow, game->finale.crows.items, MAX_CROWS, crow_rect(c), c->state != CROW_FLUNG)
    if (witch_boss_fighting(&game->finale.witch) && game_time_stopped(game, witch_boss_rect(&game->finale.witch))) {
        keep(hold, &game->finale.witch.frozen, &game->finale.witch, sizeof game->finale.witch, &game->finale.witch.events, sizeof game->finale.witch.events);
    }
    CREATURES(Roller, game->workshop.rollers.items, MAX_ROLLERS, roller_rect(c), c->popped <= 0.0f)
    CREATURES(Barrel, game->wreck.barrels.items, MAX_BARRELS, barrel_rect(c), c->state == BARREL_ROLLING)
    CREATURES(Snowball, game->pass.avalanche.items, MAX_SNOWBALLS, snowball_rect(c), c->state != SNOWBALL_BURSTING && c->state != SNOWBALL_WARNING)
    CREATURES(Catapult, game->fort.catapults.items, MAX_CATAPULTS, catapult_rect(c), true)
    if (game->tank.present && game->tank.mode != TANK_DYING && game->tank.mode != TANK_WRECKED && game_time_stopped(game, tank_rect(&game->tank))) {
        keep(hold, &game->tank.frozen, &game->tank, sizeof game->tank, &game->tank.events, sizeof game->tank.events);
    }
}

typedef struct Holding {
    Game *game;
    TimeHold *hold;
} Holding;

#define SHOTS(Type, list, count, flag, box)                                                                         \
    for (int i = 0; i < (count); i++) {                                                                             \
        Type *s = &(list)[i];                                                                                       \
        if (s->flag && game_time_stopped(game, (box))) {                                                            \
            hide_shot(hold, &s->flag, &s->events, sizeof s->events);                                                \
        }                                                                                                           \
    }

#define SILENT_SHOTS(Type, list, count, box)                                                                        \
    for (int i = 0; i < (count); i++) {                                                                             \
        Type *s = &(list)[i];                                                                                       \
        if (s->active && game_time_stopped(game, (box))) {                                                          \
            hide_shot(hold, &s->active, NULL, 0);                                                                   \
        }                                                                                                           \
    }

/* What is thrown at him (foe_shots.h)... */
static void hold_thrown(void *context, const FoeShot *shot)
{
    const Holding *holding = context;
    if (game_time_stopped(holding->game, shot->box)) {
        hide_shot(holding->hold, shot->flying, shot->events, shot->events_size);
    }
}

/* ...and what falls or runs along the floor. */
static void shots(Game *game, TimeHold *hold)
{
    Holding holding = { game, hold };
    foe_shots_each(game, hold_thrown, &holding);
    SHOTS(Rock, game->mine.rockfall.items, MAX_ROCKS, active, rock_rect(s))
    SHOTS(Icicle, game->pass.icicles.items, MAX_ICICLES, active, icicle_rect(s))
    SHOTS(Icicle, game->fort.icicles.items, MAX_ICICLES, active, icicle_rect(s))
    SHOTS(Icicle, game->falls.icicles.items, MAX_ICICLES, active, icicle_rect(s))
    SHOTS(Icicle, game->wreck.icicles.items, MAX_ICICLES, active, icicle_rect(s))
    SHOTS(Icicle, game->hotsprings.drips.items, MAX_ICICLES, active, icicle_rect(s))
    SILENT_SHOTS(Shockwave, game->crushers.shocks, MAX_SHOCKWAVES, about(s->x, game->player.body.pos.y + game->player.body.size.y))
    SILENT_SHOTS(Snowman, game->snowmen.items, MAX_SNOWMEN, about(s->base.x, s->base.y - 12.0f))     /* (it throws, and cannot be struck: it simply stands as it stood) */
}

#define TRAPS(Type, list, count, box)                                                                               \
    for (int i = 0; i < (count); i++) {                                                                             \
        Type *t = &(list)[i];                                                                                       \
        if (t->active && game_time_stopped(game, (box))) {                                                          \
            keep(hold, NULL, t, sizeof *t, &t->events, sizeof t->events);                                           \
        }                                                                                                           \
    }

static void traps(Game *game, TimeHold *hold)
{
    TRAPS(Spike, game->spikes.items, MAX_SPIKES, about(t->feet.x + (float)(t->tiles * TILE_SIZE) / 2.0f, t->feet.y))
    TRAPS(Spike, game->hotsprings.spikes.items, MAX_SPIKES, about(t->feet.x + (float)(t->tiles * TILE_SIZE) / 2.0f, t->feet.y))
    TRAPS(Press, game->workshop.presses.items, MAX_PRESSES, about(t->base.x, t->base.y))
    TRAPS(Steam, game->workshop.steams.items, MAX_STEAMS, about(t->base.x, t->base.y))
    TRAPS(Steam, game->hotsprings.vents.items, MAX_STEAMS, about(t->base.x, t->base.y))
    TRAPS(Geyser, game->hotsprings.geysers.items, MAX_GEYSERS, about(t->x, t->floor_y))
    TRAPS(Geyser, game->falls.geysers.items, MAX_GEYSERS, about(t->x, t->floor_y))
    TRAPS(Cog, game->workshop.cogs.items, MAX_COGS, about(t->centre.x, t->centre.y))
    TRAPS(Chute, game->workshop.rollers.chutes, MAX_CHUTES, about(t->mouth.x, t->mouth.y))
    TRAPS(Portcullis, game->fort.gates.items, MAX_PORTCULLISES, ((Rect){ (float)(t->col * TILE_SIZE), (float)(t->top_row * TILE_SIZE), (float)(t->cols * TILE_SIZE), (float)(t->rows * TILE_SIZE) }))
    TRAPS(Portcullis, game->halls.bars.items, MAX_PORTCULLISES, ((Rect){ (float)(t->col * TILE_SIZE), (float)(t->top_row * TILE_SIZE), (float)(t->cols * TILE_SIZE), (float)(t->rows * TILE_SIZE) }))
    TRAPS(Drawbridge, game->fort.bridges.items, MAX_DRAWBRIDGES, ((Rect){ (float)(t->first_col * TILE_SIZE), (float)(t->row * TILE_SIZE), (float)(t->cols * TILE_SIZE), (float)TILE_SIZE }))
    for (int i = 0; i < game->thin_ice.count; i++) {                                     /* cracking ice stops cracking */
        ThinPatch *t = &game->thin_ice.items[i];
        if (!t->broken && game_time_stopped(game, ((Rect){ (float)(t->col * TILE_SIZE), game->player.body.pos.y + game->player.body.size.y, (float)(t->cols * TILE_SIZE), (float)TILE_SIZE }))) {
            keep(hold, NULL, t, sizeof *t, &t->events, sizeof t->events);
        }
    }
    TRAPS(Belt, game->workshop.belts.items, MAX_BELTS, ((Rect){ (float)(t->first_col * TILE_SIZE), game->player.body.pos.y + game->player.body.size.y, (float)((t->last_col - t->first_col + 1) * TILE_SIZE), 2.0f }))
}

void game_time_stop_begin(Game *game, TimeHold *hold)
{
    hold->kept_count = 0;
    hold->shot_count = 0;
    hold->kept_used = 0;
    const float radius = game_watch_stop_radius(game);
    game->workshop.movers.stop_at = game->hotsprings.movers.stop_at = game->clocktower.pulse_at;
    game->workshop.movers.stop_radius = game->hotsprings.movers.stop_radius = radius;
    if (radius <= 0.0f) {
        return;
    }
    creatures(game, hold);
    shots(game, hold);
    traps(game, hold);
}

/* Did nothing happen to it in the tick? (its events say) */
static bool untouched(const unsigned char *events, size_t size)
{
    for (size_t i = 0; i < size; i++) {
        if (events[i] != 0) {
            return false;
        }
    }
    return true;
}

void game_time_stop_end(TimeHold *hold)
{
    for (int i = 0; i < hold->shot_count; i++) {
        *hold->shots[i].active = true;
        if (hold->shots[i].events != NULL) {
            memset(hold->shots[i].events, 0, hold->shots[i].events_size);
        }
    }
    for (int i = 0; i < hold->kept_count; i++) {
        float *frozen = hold->kept_things[i].frozen;
        if (frozen != NULL && *frozen < FREEZE_HELD / 2.0f) {
            continue;                                   /* struck away, or taken by the Icy Sword: what happened stands */
        }
        if (untouched(hold->kept_things[i].events, hold->kept_things[i].events_size)) {
            memcpy(hold->kept_things[i].item, hold->kept + hold->kept_things[i].at, hold->kept_things[i].size);      /* it is as it was, to the byte... */
            memset(hold->kept_things[i].events, 0, hold->kept_things[i].events_size);                              /* ...and what happened before does not happen again */
        } else if (frozen != NULL) {
            *frozen = hold->kept_things[i].was;         /* struck, and still held: the blow stands, the hold does not */
        }
    }
    hold->shot_count = 0;
    hold->kept_count = 0;
}
