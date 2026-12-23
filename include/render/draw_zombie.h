/*
 * draw_zombie.[ch] - The Cold Cemetery's Grave Crawler: the upper half of a zombie, hauling itself along the ground on its arms (the brief: "zombies that only have the upper half appear crawling out of
 * the ground"). A rig on the toon brush; nothing of it is ever painted under the ground line, where its own heap of earth hides the join.
 */
#ifndef BERNIE_DRAW_ZOMBIE_H
#define BERNIE_DRAW_ZOMBIE_H

#include <SDL.h>
#include <stdbool.h>

typedef struct ZombieRig {
    float rise;         /* 0 only the earth heaving .. 1 wholly out */
    float crawl;        /* the crawl's phase, radians: it grows as it hauls itself along */
    float clock;
    bool loose;         /* knocked clean off the ground: no heap of earth, and nothing cut at the ground line */
} ZombieRig;

/* Paints it with the ground under its middle at screen pixel (x, y), facing `dir` (+1 / -1). */
void draw_zombie(SDL_Renderer *renderer, const ZombieRig *zombie, int x, int y, int dir);

#endif /* BERNIE_DRAW_ZOMBIE_H */
