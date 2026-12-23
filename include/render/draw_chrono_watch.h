/*
 * draw_chrono_watch.[ch] - The Chrono Pocket Watch: hanging by its chain from the hook of a gear hub on a brass post (with a glow and glints); held in his fist, shut, opening and open.
 */
#ifndef BERNIE_DRAW_CHRONO_WATCH_H
#define BERNIE_DRAW_CHRONO_WATCH_H

#include <SDL.h>

#include "items/fire_lantern.h"
#include "player/player.h"
#include "render/sprites.h"
#include "world/game.h"

void draw_chrono_watch_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time);

/* The watch in his fist at screen (x, y), facing `dir`; `opening` 0 shut, 1 ajar, 2 open. */
void draw_held_chrono_watch_at(SDL_Renderer *renderer, int x, int y, int dir, int opening);

/* The watch in the player's hand, if it is what he holds. */
void draw_held_chrono_watch(SDL_Renderer *renderer, const SpriteSheet *sheet, const Player *player, int origin_x);

#endif /* BERNIE_DRAW_CHRONO_WATCH_H */
