/*
 * elf_art.[ch] - The Elf Workshop's elf and its toy-shop crate, hand-pixelled and kept as data (the cage in pieces, so that it can break a piece at a time).
 */
#ifndef BERNIE_ELF_ART_H
#define BERNIE_ELF_ART_H

#include "npc/villager.h"
#include "render/shape_art.h"

#define ELF_ART_X0        (-9)      /* every picture's first column, px from the middle */
#define ELF_ART_ELF_UP    24        /* the elf's top row, its feet on the floor */
#define ELF_ART_CAGE_UP   28        /* the roof's top row */
#define ELF_ART_CRATE_UP  25        /* the first row under the roof */

extern const ShapeArt art_elf_caged;
extern const ShapeArt art_elf_free;
extern const ShapeArt art_elf_hands;
extern const ShapeArt art_elf_roof;
extern const ShapeArt art_elf_roof_broken;
extern const ShapeArt art_elf_crate;
extern const ShapeArt art_elf_bars;
extern const ShapeArt art_elf_rail;
extern const ShapeArt art_elf_lock;

extern const WreckKey *const k_elf_keys[VILLAGER_VARIANTS];     /* one per colour of cap */

#endif /* BERNIE_ELF_ART_H */
