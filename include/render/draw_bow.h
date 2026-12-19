/*
 * draw_bow.[ch] - The Ghost Bow of the Icebound Wreck (the user, 2026-12-18, instead of the Captain's Grappling Hook): a bow and an arrow with a ghostly green glow EXACTLY like a floating present's
 * (the same glow numbers, breathing the same way, with the same rising smoke: fx_bow.h), standing on a plank under a pillar of dithered ghost light with an arrow over it and four twinkling
 * stars (he missed the first pickup, so it is unmissable), in his hand, and as the arrow that flies. Hand-pixelled (bow_art.h). No art files.
 */
#ifndef BERNIE_DRAW_BOW_H
#define BERNIE_DRAW_BOW_H

#include <SDL.h>

#include "presentation/fx.h"
#include "render/sprites.h"
#include "world/game.h"

/* The pickup, if the level's lantern pickup is the bow (nothing otherwise). */
void draw_bow_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time);

/* The bow in his hand, if that is what he holds. */
void draw_held_bow(SDL_Renderer *renderer, const SpriteSheet *sheet, const Player *player, int origin_x, float time);

/* The arrow in flight, or stuck in a wall (the game's fireball when its kind is FIREBALL_ARROW). */
void draw_bow_arrow(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx, int origin_x, float time);

#endif /* BERNIE_DRAW_BOW_H */
