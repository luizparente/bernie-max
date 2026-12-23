/*
 * draw_sunlight_mirror.[ch] - The Sunlight Hand Mirror, the Snow Queen's Halls' item (the Fire Lantern's slot): silver in a gold-leaf frame of snowflakes, a polished lens, a long handle wound in red
 * ribbon. Lying in wait it stands on a rose velvet cushion on a silver pedestal; in his hand it is held up by the handle. Its light: the flash at the lens when he casts, a beam of sunlight that
 * flashes at every place it glances off, the wide charged beam, and the burst of rainbow from a prism socket it lights.
 */
#ifndef BERNIE_DRAW_SUNLIGHT_MIRROR_H
#define BERNIE_DRAW_SUNLIGHT_MIRROR_H

#include <SDL.h>

#include "items/fire_lantern.h"
#include "render/sprites.h"
#include "world/game.h"

#define MIRROR_FLASH_FRAMES 4

/* The pickup on its cushion (nothing when the level's item is not the mirror, or is taken). */
void draw_sunlight_mirror_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time);

/* The mirror in his hand. */
void draw_held_sunlight_mirror(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time);

/* The flash at the lens as the beam leaves it, at screen (x, y): `frame` 0 .. MIRROR_FLASH_FRAMES - 1. */
void draw_mirror_flash(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int y, int frame);

/* A beam of sunlight through the screen points `points` (the lens first, then each place it glances off, the end last), with a flash at every glance; `charged` is the wide bright one. */
void draw_sun_beam(SDL_Renderer *renderer, const SpriteSheet *sheet, const SDL_Point *points, int count, bool charged, float time);

/* The beam he has cast: the whole path it has taken, with the flash at the lens as it leaves. */
void draw_sunbeam_cast(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fireball *ball, int origin_x, float time);

/* The rainbow that bursts from a prism socket's crystal at screen (x, y): `step` 0 .. 3. */
void draw_prism_burst(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int y, int step);

#endif /* BERNIE_DRAW_SUNLIGHT_MIRROR_H */
