/*
 * foe_shots.[ch] - See foe_shots.h.
 */
#include "world/foe_shots.h"

#include "world/lava_spit.h"

#define SHOT_HALF_PX 4.0f           /* a shot that is only a point */

static Rect about(Vec2 at)
{
    return (Rect){ at.x - SHOT_HALF_PX, at.y - SHOT_HALF_PX, 2.0f * SHOT_HALF_PX, 2.0f * SHOT_HALF_PX };
}

#define EACH(Type, list, count, live, what, told, told_size, where)                 \
    for (int i = 0; i < (count); i++) {                                             \
        Type *s = &(list)[i];                                                       \
        if (s->live) {                                                              \
            const FoeShot shot = { (what), &s->live, (told), (told_size), (where) };\
            visit(context, &shot);                                                  \
        }                                                                           \
    }

void foe_shots_each(Game *game, FoeShotFn visit, void *context)
{
    EACH(Arrow, game->pass.archers.arrows, MAX_ARROWS, active, FOE_SHOT_ARROW, &s->events, sizeof s->events, about(s->pos))
    EACH(IcingBlob, game->snipers.blobs, MAX_ICING_BLOBS, active, FOE_SHOT_ICING, &s->events, sizeof s->events, about(s->pos))
    EACH(TankShell, game->tank.shells, MAX_TANK_SHELLS, active, FOE_SHOT_SHELL, &s->events, sizeof s->events, about(s->pos))
    EACH(Cannonball, game->wreck.cannoneers.balls, MAX_CANNONBALLS, active, FOE_SHOT_CANNONBALL, &s->events, sizeof s->events, about(s->pos))
    EACH(KiteBomb, game->fort.kites.bombs, MAX_KITE_BOMBS, active, FOE_SHOT_KITE_BOMB, &s->events, sizeof s->events, about(s->pos))
    EACH(Crow, game->stables.crows.items, MAX_CROWS, shoe_active, FOE_SHOT_SHOE, &s->events, sizeof s->events, crow_shoe_rect(s))
    EACH(Crow, game->finale.crows.items, MAX_CROWS, shoe_active, FOE_SHOT_SHOE, &s->events, sizeof s->events, crow_shoe_rect(s))
    EACH(Hex, game->finale.witch.hexes, MAX_BOSS_HEXES, active, FOE_SHOT_HEX, NULL, 0, witch_boss_hex_rect(s))
    EACH(BossSkull, game->finale.witch.skulls, MAX_BOSS_SKULLS, active, FOE_SHOT_SKULL, NULL, 0, witch_boss_skull_rect(s))
    EACH(ToadGlob, game->hotsprings.toads.globs, MAX_TOAD_GLOBS, active, FOE_SHOT_GLOB, NULL, 0, about(s->pos))
    EACH(LavaSpit, game->lava_spits.items, MAX_LAVA_SPITS, active, FOE_SHOT_LAVA, NULL, 0, lava_spit_rect(s))
}
