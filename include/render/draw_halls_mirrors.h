/*
 * draw_halls_mirrors.[ch] - The mirrors of the Snow Queen's Halls, and what they show. The room (its ledges, furniture, creatures and the children) is painted once more onto a clear sheet
 * (halls_capture_begin .. halls_capture_end); a mirror then shows the part of it that stands before its glass.
 *
 * A TRUE mirror shows it sharp, bright and still. A FALSE one is told apart at a glance: its picture is dimmer and ripples row by row, the edge of its glass crawls with pink and cyan sparks, and
 * it shows something that is not there (a doorway, a ledge).
 */
#ifndef BERNIE_DRAW_HALLS_MIRRORS_H
#define BERNIE_DRAW_HALLS_MIRRORS_H

#include <SDL.h>
#include <stdbool.h>

#include "render/sprites.h"
#include "world/game.h"

/* From here to halls_capture_end the renderer draws onto the clear reflection sheet. False (and nothing changes) when there is no sheet to draw on. */
bool halls_capture_begin(SDL_Renderer *renderer, const SpriteSheet *sheet);
void halls_capture_end(SDL_Renderer *renderer);

/* Every mirror, sliding panel and warp frame on the wall. */
void draw_halls_mirrors(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

/* The reflection in the polished floor: over the floor's tiles, after them. */
void draw_halls_floor_reflection(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_HALLS_MIRRORS_H */
