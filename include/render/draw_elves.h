/*
 * draw_elves.[ch] - The Elf Workshop's locked-up elves: each gripping the bars of a toy-shop crate with a domed wooden roof, brass bars and a padlock (the lock
 *   flies off, the rail snaps, the roof splinters and the bars go as a blow cracks it), and once free an elf in a green tunic, a fur-trimmed cap with a bell,
 *   curled boots and striped stockings, both arms up and hopping for joy (the pictures are in elf_art.[ch]). The villagers' rules, a workshop's paint (the
 *   gingerbread folk in their icing are draw_villagers.c).
 */
#ifndef BERNIE_DRAW_ELVES_H
#define BERNIE_DRAW_ELVES_H

#include "render/draw_villagers.h"
#include "render/sprites.h"
#include "world/game.h"

/* The elf's picture box: its crate and the shake of its cracking, inked. Upward it is a villager's (VILLAGER_REACH_UP). */
#define ELF_REACH_X 12

/* One elf with its feet-middle at screen pixel (sx, sy), inside ELF_REACH_X either side and VILLAGER_REACH_UP above. */
void draw_elf_at(SDL_Renderer *renderer, const Villager *elf, int sx, int sy, float time);

void draw_elves(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_ELVES_H */
