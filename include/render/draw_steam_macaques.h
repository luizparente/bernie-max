/*
 * draw_steam_macaques.[ch] - The Hot Springs' Steam Macaques: hand-shaded frames (steam_macaque_art.h), one drawing per pose and none stretched: the knuckle scamper (6), the crouch, leap,
 * apex and landing of a hop (4), sitting to push the towel back up (3), and reeling from a blow (2), in three towel colours. Painted through the shape canvas, so it can be flung and tumble
 * and goes ice-blue when frozen. The box is MACAQUE_RADIUS px either side of its middle (border-tested). The curls of steam off its fur are a painter of their own.
 */
#ifndef BERNIE_DRAW_STEAM_MACAQUES_H
#define BERNIE_DRAW_STEAM_MACAQUES_H

#include <SDL.h>

#include "npc/steam_macaque.h"
#include "render/sprites.h"
#include "world/game.h"

/* One macaque with its feet at screen pixel (sx, sy). */
void draw_steam_macaque_at(SDL_Renderer *renderer, const SteamMacaque *macaque, int sx, int sy);

void draw_steam_macaques(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

/* The steam that clings to their fur, drifting up: drawn after them. */
void draw_steam_macaque_curls(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_STEAM_MACAQUES_H */
