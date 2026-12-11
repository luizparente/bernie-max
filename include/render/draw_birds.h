/*
 * draw_birds.[ch] - Aurora Ridge's evil birds, painted per pixel from shapes at any size and in eight plumages (see npc/bird.h).
 *
 * One painter for every bird: the picture is a bird facing right (a rounded body with a breast, a head with a hooked beak, a scowling brow over a
 * glowing red eye, a crest of spikes, a fan tail, two wings of fingered feathers, talons) in the plumage's colours, scaled by the bird's size and morphed
 * with it (a small bird has a bigger head for its body and short wings, an eagle long wings and a big hook); then turned with the lean and mirrored for the
 * way it looks. Its pose (bird_pose) says the wings, the beak, the glare. Drawn in front of the plane (they come down on it).
 */
#ifndef BERNIE_DRAW_BIRDS_H
#define BERNIE_DRAW_BIRDS_H

#include "npc/bird.h"
#include "render/sprites.h"
#include "world/game.h"

#define BIRD_REACH 28           /* design px from the bird's middle to the farthest pixel of its worst pose (a wing straight up, its feathers and the outline), at size 1 */

/* The painted radius for a bird of `size` (px round its middle): BIRD_REACH scaled and 2 px more. */
int bird_paint_radius(float size);

/* Paints one bird with its middle at screen pixel (cx, cy). */
void draw_bird_at(SDL_Renderer *renderer, const Bird *bird, int cx, int cy);

void draw_birds(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_BIRDS_H */
