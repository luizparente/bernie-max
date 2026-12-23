/*
 * draw_tombs.[ch] - What stands in the Cold Cemetery: headstones (rounded, a cross, an obelisk, a broken one, a leaning one, a weeping angel), a mausoleum, a dead tree, a run of iron railing and the
 * bones lying about. (x, y) is the middle of its foot on the screen.
 */
#ifndef BERNIE_DRAW_TOMBS_H
#define BERNIE_DRAW_TOMBS_H

#include <SDL.h>

typedef enum TombKind {
    TOMB_ROUNDED,
    TOMB_CROSS,
    TOMB_OBELISK,
    TOMB_BROKEN,
    TOMB_LEANING,
    TOMB_ANGEL,
    TOMB_BONES,         /* a ribcage and a skull half out of the earth */
    TOMB_KINDS
} TombKind;

void draw_tomb(SDL_Renderer *renderer, TombKind kind, int x, int y);

void draw_mausoleum(SDL_Renderer *renderer, int x, int y, float time);
void draw_dead_tree(SDL_Renderer *renderer, int x, int y, int look);
/* Iron railing `w` px long from x, its foot on y. */
void draw_railing(SDL_Renderer *renderer, int x, int y, int w);

#endif /* BERNIE_DRAW_TOMBS_H */
