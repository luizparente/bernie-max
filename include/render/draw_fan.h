/*
 * draw_fan.[ch] - The Silver Crane Fan, the Hot Springs' item (the Fire Lantern's slot): at rest it lies open on a flat rock beside a pool, glinting; in his hand it is folded; a cast snaps it open
 * and flicks it forward (3 frames) and sends a gust whose curling wind lines part the steam (5 frames), a charged one a wide sweep; falling with jump held he glides under it, held overhead. The pictures are
 * fan_art.h's (hand-laid: silver sticks, ivory guards, indigo silk with a crane, a red tassel); the gust is painted here. On the ITEMS page it is shown open.
 */
#ifndef BERNIE_DRAW_FAN_H
#define BERNIE_DRAW_FAN_H

#include <SDL.h>

#include "items/fire_lantern.h"
#include "render/sprites.h"
#include "world/game.h"

/* The one lying on its rock (nothing when `item` is not the fan). */
void draw_fan_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time);


/* The fan in his hand: folded, snapping open, or held overhead as he glides. */
void draw_held_fan(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time);

/* The fan open, for its square on the ITEMS page (item_icons.h), its pivot on screen pixel (x, y). (The widest picture of it is wider than a square.) */
void draw_open_fan(SDL_Renderer *renderer, int x, int y);

/* The gust it has sent (game->hotsprings.gust). */
void draw_fan_gust(SDL_Renderer *renderer, const Game *game, int origin_x, float time);

#endif /* BERNIE_DRAW_FAN_H */
