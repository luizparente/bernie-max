/*
 * draw_tank_meter.c - See draw_tank_meter.h.
 */
#include "render/draw_tank_meter.h"

#include "npc/tank.h"
#include "render/draw_boss_meter.h"

void draw_tank_meter(SDL_Renderer *renderer, const Game *game, int view_w, float time)
{
    const Tank *tank = &game->tank;
    if (!tank->present || game->indoors || tank->mode == TANK_ASLEEP || tank->mode == TANK_DYING || tank->mode == TANK_WRECKED) {
        return;
    }
    const BossMeter meter = { "THE CANNON TANK", TANK_HP / TANK_HITS_PER_PHASE, TANK_HITS_PER_PHASE, tank->hp, tank_exposed(tank),
                              "ARMOURED - WAIT TILL IT VENTS", "VENTING! HIT THE HATCH NOW!" };
    draw_boss_meter(renderer, &meter, view_w, time);
}
