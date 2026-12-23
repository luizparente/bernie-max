/*
 * sfx_ice.[ch] - The lake's ice and water, and the freeze (see sfx_ice.h).
 */
#include "sound/sfx_ice.h"

#include "core/config.h"
#include "sound/sfx_emit.h"

#define SFX_ICE_PITCH_SPREAD 0.10f

/* Freeze and thaw, from any creature: where it is, and which. */
static void freeze_cue(Sfx *sfx, const Game *game, float x, bool frozen, bool thawed)
{
    if (frozen) {
        sfx_emit(sfx, game, SOUND_ICE_FREEZE, x, SFX_ICE_PITCH_SPREAD);
    }
    if (thawed) {
        sfx_emit(sfx, game, SOUND_ICE_THAW, x, SFX_ICE_PITCH_SPREAD);
    }
}

void sfx_observe_ice(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < game->thin_ice.count; i++) {
        const ThinPatch *patch = &game->thin_ice.items[i];
        const float x = (float)(patch->col * TILE_SIZE + patch->cols * TILE_SIZE / 2);
        if (patch->events & THIN_ICE_EVENT_CRACK) {
            sfx_emit(sfx, game, game->halls.present ? SOUND_HALLS_ICICLE : game->hotsprings.present ? SOUND_PLANK_CREAK : game->mine.present ? SOUND_TIMBER_CRACK : SOUND_ICE_CRACK, x, SFX_ICE_PITCH_SPREAD);
        }
        if ((patch->events & THIN_ICE_EVENT_BREAK) && !(patch->events & THIN_ICE_EVENT_SHATTER)) {
            sfx_emit(sfx, game, game->halls.present ? SOUND_HALLS_CRUMBLE : game->hotsprings.present ? SOUND_PLANK_BREAK : game->mine.present ? SOUND_TIMBER_CRACK : SOUND_ICE_BREAK, x, SFX_ICE_PITCH_SPREAD);
        }
    }
    if (game->water_falls > sfx->last_water_falls) {
        sfx_emit(sfx, game, game->hotsprings.present ? SOUND_SCALD_SPLASH : SOUND_WATER_SPLASH, game->water_x, 0.0f);
    }
    sfx->last_water_falls = game->water_falls;
    for (int i = 0; i < MAX_PENGUINS; i++) {
        const Penguin *p = &game->penguins.items[i];
        freeze_cue(sfx, game, p->body.pos.x, p->events & PENGUIN_EVENT_FROZEN, p->events & PENGUIN_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_BATS; i++) {
        const Bat *b = &game->bats.items[i];
        freeze_cue(sfx, game, b->pos.x, b->events & BAT_EVENT_FROZEN, b->events & BAT_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_BURROWERS; i++) {
        const Burrower *b = &game->burrowers.items[i];
        freeze_cue(sfx, game, b->spot.x, b->events & BURROWER_EVENT_FROZEN, b->events & BURROWER_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_WANDERERS; i++) {
        const Wanderer *w = &game->pass.wanderers.items[i];
        freeze_cue(sfx, game, w->body.pos.x, w->events & WANDERER_EVENT_FROZEN, w->events & WANDERER_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_SWORDSMEN; i++) {
        const Swordsman *s = &game->pass.swordsmen.items[i];
        freeze_cue(sfx, game, s->body.pos.x, s->events & SWORDSMAN_EVENT_FROZEN, s->events & SWORDSMAN_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_ARCHERS; i++) {
        const Archer *a = &game->pass.archers.items[i];
        freeze_cue(sfx, game, a->feet.x, a->events & ARCHER_EVENT_FROZEN, a->events & ARCHER_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_GULLS; i++) {
        const Gull *g = &game->gulls.items[i];
        freeze_cue(sfx, game, g->pos.x, g->events & GULL_EVENT_FROZEN, g->events & GULL_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_SEALIONS; i++) {
        const Sealion *s = &game->sealions.items[i];
        freeze_cue(sfx, game, s->body.pos.x, s->events & SEALION_EVENT_FROZEN, s->events & SEALION_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_GRUNTS; i++) {
        const Grunt *g = &game->grunts.items[i];
        freeze_cue(sfx, game, g->body.pos.x, g->events & GRUNT_EVENT_FROZEN, g->events & GRUNT_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_SNIPERS; i++) {
        const Sniper *s = &game->snipers.items[i];
        freeze_cue(sfx, game, s->feet.x, s->events & SNIPER_EVENT_FROZEN, s->events & SNIPER_EVENT_THAWED);
    }
    freeze_cue(sfx, game, game->tank.pos.x, (game->tank.events & TANK_EVENT_FROZEN) != 0, (game->tank.events & TANK_EVENT_THAWED) != 0);
    for (int i = 0; i < MAX_CRUSHERS; i++) {
        const Crusher *c = &game->crushers.items[i];
        freeze_cue(sfx, game, c->body.pos.x, c->events & CRUSHER_EVENT_FROZEN, c->events & CRUSHER_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_SCUTTLERS; i++) {
        const Scuttler *s = &game->wreck.scuttlers.items[i];
        freeze_cue(sfx, game, s->body.pos.x, s->events & SCUTTLER_EVENT_FROZEN, s->events & SCUTTLER_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_SCARECROWS; i++) {
        const Scarecrow *s = &game->stables.scarecrows.items[i];
        freeze_cue(sfx, game, s->body.pos.x, s->events & SCARECROW_EVENT_FROZEN, s->events & SCARECROW_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_CROWS; i++) {
        const Crow *c = &game->stables.crows.items[i];
        freeze_cue(sfx, game, c->body.pos.x, c->events & CROW_EVENT_FROZEN, c->events & CROW_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_WANDERERS; i++) {
        const Wanderer *w = &game->finale.skeletons.items[i];
        freeze_cue(sfx, game, w->body.pos.x, w->events & WANDERER_EVENT_FROZEN, w->events & WANDERER_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_CROWS; i++) {
        const Crow *c = &game->finale.crows.items[i];
        freeze_cue(sfx, game, c->body.pos.x, c->events & CROW_EVENT_FROZEN, c->events & CROW_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        const Zombie *z = &game->finale.zombies.items[i];
        freeze_cue(sfx, game, z->body.pos.x, z->events & ZOMBIE_EVENT_FROZEN, z->events & ZOMBIE_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_GHOSTS; i++) {
        const Ghost *g = &game->finale.ghosts.items[i];
        freeze_cue(sfx, game, g->body.pos.x, g->events & GHOST_EVENT_FROZEN, g->events & GHOST_EVENT_THAWED);
    }
    freeze_cue(sfx, game, game->finale.witch.pos.x, (game->finale.witch.events & BOSS_EVENT_FROZEN) != 0u, (game->finale.witch.events & BOSS_EVENT_THAWED) != 0u);
    for (int i = 0; i < MAX_BRUTES; i++) {
        const Brute *b = &game->stables.brutes.items[i];
        freeze_cue(sfx, game, b->body.pos.x, b->events & BRUTE_EVENT_FROZEN, b->events & BRUTE_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_PARROTS; i++) {
        const Parrot *p = &game->wreck.parrots.items[i];
        freeze_cue(sfx, game, p->body.pos.x, p->events & PARROT_EVENT_FROZEN, p->events & PARROT_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_CANNONEERS; i++) {
        const Cannoneer *c = &game->wreck.cannoneers.items[i];
        freeze_cue(sfx, game, c->body.pos.x, c->events & CANNONEER_EVENT_FROZEN, c->events & CANNONEER_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_TROOPERS; i++) {
        const Trooper *t = &game->falls.troopers.items[i];
        freeze_cue(sfx, game, t->body.pos.x, t->events & TROOPER_EVENT_FROZEN, t->events & TROOPER_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_PIRANHAS; i++) {
        const Piranha *p = &game->falls.piranhas.items[i];
        freeze_cue(sfx, game, p->body.pos.x, p->events & PIRANHA_EVENT_FROZEN, p->events & PIRANHA_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_WALRUSES; i++) {
        const Walrus *w = &game->falls.walruses.items[i];
        freeze_cue(sfx, game, w->body.pos.x, w->events & WALRUS_EVENT_FROZEN, w->events & WALRUS_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_COG_BEETLES; i++) {
        const CogBeetle *b = &game->clocktower.beetles.items[i];
        freeze_cue(sfx, game, b->body.pos.x, b->events & BEETLE_EVENT_FROZEN, b->events & BEETLE_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_CUCKOOS; i++) {
        const Cuckoo *c = &game->clocktower.cuckoos.items[i];
        freeze_cue(sfx, game, c->body.pos.x, c->events & CUCKOO_EVENT_FROZEN, c->events & CUCKOO_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_GARGOYLES; i++) {
        const Gargoyle *g = &game->clocktower.gargoyles.items[i];
        freeze_cue(sfx, game, g->body.pos.x, g->events & GARGOYLE_EVENT_FROZEN, g->events & GARGOYLE_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_MACAQUES; i++) {
        const SteamMacaque *m = &game->hotsprings.macaques.items[i];
        freeze_cue(sfx, game, m->body.pos.x, m->events & MACAQUE_EVENT_FROZEN, m->events & MACAQUE_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_WISPS; i++) {
        const KettleWisp *w = &game->hotsprings.wisps.items[i];
        freeze_cue(sfx, game, w->body.pos.x, w->events & WISP_EVENT_FROZEN, w->events & WISP_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_TOADS; i++) {
        const GeyserToad *t = &game->hotsprings.toads.items[i];
        freeze_cue(sfx, game, t->body.pos.x, t->events & TOAD_EVENT_FROZEN, t->events & TOAD_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_COURTIERS; i++) {
        const Courtier *c = &game->halls.courtiers.items[i];
        freeze_cue(sfx, game, c->body.pos.x, c->events & COURTIER_EVENT_FROZEN, c->events & COURTIER_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_PRISM_SPRITES; i++) {
        const PrismSprite *s = &game->halls.prisms.items[i];
        freeze_cue(sfx, game, s->body.pos.x, s->events & PRISM_EVENT_FROZEN, s->events & PRISM_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_GLASS_SENTINELS; i++) {
        const GlassSentinel *g = &game->halls.sentinels.items[i];
        freeze_cue(sfx, game, g->body.pos.x, g->events & SENTINEL_EVENT_FROZEN, g->events & SENTINEL_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_GREMLINS; i++) {
        const Gremlin *g = &game->mine.gremlins.items[i];
        freeze_cue(sfx, game, g->body.pos.x, g->events & GREMLIN_EVENT_FROZEN, g->events & GREMLIN_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_SWOOPERS; i++) {
        const Swooper *s = &game->mine.swoopers.items[i];
        freeze_cue(sfx, game, s->body.pos.x, s->events & SWOOPER_EVENT_FROZEN, s->events & SWOOPER_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_GOLEMS; i++) {
        const Golem *g = &game->mine.golems.items[i];
        freeze_cue(sfx, game, g->body.pos.x, g->events & GOLEM_EVENT_FROZEN, g->events & GOLEM_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_SNOWLINGS; i++) {
        const Snowling *s = &game->fort.snowlings.items[i];
        freeze_cue(sfx, game, s->body.pos.x, s->events & SNOWLING_EVENT_FROZEN, s->events & SNOWLING_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_KITE_SCOUTS; i++) {
        const KiteScout *k = &game->fort.kites.items[i];
        freeze_cue(sfx, game, k->body.pos.x, k->events & KITE_EVENT_FROZEN, k->events & KITE_EVENT_THAWED);
    }
    for (int i = 0; i < MAX_ICE_KNIGHTS; i++) {
        const IceKnight *k = &game->fort.knights.items[i];
        freeze_cue(sfx, game, k->body.pos.x, k->events & KNIGHT_EVENT_FROZEN, k->events & KNIGHT_EVENT_THAWED);
    }
}
