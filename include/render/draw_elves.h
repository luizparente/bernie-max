/*
 * draw_elves.[ch] - The Elf Workshop's locked-up elves: each in a toy-crate cage of wooden posts and iron bars with a brass padlock (the bars bend and break as
 *   a blow cracks it), and once free a little elf in a green tunic, a pointed red cap with a bell, curled boots and striped stockings, hopping for joy. The
 *   villagers' rules, a workshop's paint (the gingerbread folk in their icing are draw_villagers.c).
 */
#ifndef BERNIE_DRAW_ELVES_H
#define BERNIE_DRAW_ELVES_H

#include "render/draw_villagers.h"
#include "render/sprites.h"
#include "world/game.h"

/* One elf with its feet-middle at screen pixel (sx, sy): the same box as a villager's (VILLAGER_REACH_X, VILLAGER_REACH_UP). */
void draw_elf_at(SDL_Renderer *renderer, const Villager *elf, int sx, int sy, float time);

void draw_elves(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_ELVES_H */
