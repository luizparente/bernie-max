/*
 * draw_witch_meter.c - See draw_witch_meter.h.
 */
#include "render/draw_witch_meter.h"

#include "npc/witch_boss.h"
#include "render/draw_boss_meter.h"

void draw_witch_meter(SDL_Renderer *renderer, const Game *game, int view_w, float time)
{
    const Finale *f = &game->finale;
    const WitchBoss *witch = &f->witch;
    if (f->kind == FINALE_NONE || f->phase != FIN_FIGHT) {
        return;
    }
    const BossMeter meter = { "THE EVIL WITCH", witch->rounds, BOSS_ROUND_HITS, witch_boss_hits_left(witch), witch_boss_open(witch),
                              "SHIELDED - WAIT TILL SHE IS DIZZY", "DIZZY! HIT HER NOW!" };
    draw_boss_meter(renderer, &meter, view_w, time);
}
