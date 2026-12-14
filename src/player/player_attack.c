#include "player/player_attack.h"

#include <stddef.h>

#include "core/input.h"

/* What Shift presses: snow, and fire for what is in his hand. */
#define SHIFT_BUTTONS ((uint32_t)BUTTON_SNOW | (uint32_t)BUTTON_FIRE)

static uint32_t attack_for(const Player *player)
{
    if (player == NULL || player_has_sword(player)) {
        return BUTTON_PUNCH;                /* (a sword is swung with a punch; Shift would throw it away) */
    }
    if (player->has_lantern || player_boomerang_in_hand(player)) {
        return SHIFT_BUTTONS;
    }
    if (player->on_snow) {
        return BUTTON_SNOW;
    }
    return BUTTON_PUNCH;
}

uint32_t attack_resolve(AttackPad *pad, const Player *player, uint32_t held)
{
    const uint32_t rest = held & ~(uint32_t)BUTTON_ATTACK;
    if ((held & BUTTON_ATTACK) == 0u) {
        pad->down = 0;
        pad->mode = 0u;
        return rest;
    }
    if (!pad->down) {
        pad->down = 1;
        pad->mode = attack_for(player);
    }
    return rest | pad->mode;
}
