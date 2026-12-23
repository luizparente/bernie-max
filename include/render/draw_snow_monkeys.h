/*
 * draw_snow_monkeys.[ch] - The Hot Springs' captives: baby snow monkeys in bamboo cages (the game's villagers, villager.h: iced means caged), the cage breaking while they are being freed,
 * and then hopping for joy and splashing. The pictures are snow_monkey_art.h's.
 */
#ifndef BERNIE_DRAW_SNOW_MONKEYS_H
#define BERNIE_DRAW_SNOW_MONKEYS_H

#include <SDL.h>

#include "npc/villager.h"
#include "render/sprites.h"
#include "world/game.h"

/* One with its foot at screen pixel (sx, floor_y). */
void draw_snow_monkey_at(SDL_Renderer *renderer, const Villager *monkey, int sx, int floor_y, float time);

void draw_snow_monkeys(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_SNOW_MONKEYS_H */
