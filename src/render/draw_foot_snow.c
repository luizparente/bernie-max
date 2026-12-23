/*
 * draw_foot_snow.[ch] - Covered feet under what stands on the ground (see draw_foot_snow.h).
 */
#include "render/draw_foot_snow.h"

#include "core/config.h"
#include "render/draw_shadow.h"
#include "render/draw_tiles.h"
#include "render/draw_util.h"

#define FOOT_ROWS    4                          /* a creature's feet reach two rows into the floor */
#define SPRING_HALF  7                          /* the base plate and its outline */
#define CAPTIVE_HALF (TILE_SIZE / 2)            /* a block of ice, a cage, a pup */
#define CANE_HALF    2
#define POSTS_HALF   6                          /* the wreck's flag pole and the bell's two posts */

typedef struct Cover {
    SDL_Renderer *renderer;
    const SpriteSheet *sheet;
    const Game *game;
    int origin_x;
    int view_w;
    bool shadow;
} Cover;

/* The ground again over world pixels [from, to) of the floor whose top is at world pixel `floor_y`. */
static void cover(const Cover *c, int from, int to, int floor_y)
{
    if (c->origin_x + to <= 0 || c->origin_x + from >= c->view_w) {
        return;
    }
    draw_ground_rows(c->renderer, c->sheet, &c->game->map, c->game->params.theme, floor_y / TILE_SIZE, from, to, 0, FOOT_ROWS, c->origin_x);
    if (c->shadow) {
        const SDL_Rect patch = { c->origin_x + from, floor_y, to - from, FOOT_ROWS };
        SDL_RenderSetClipRect(c->renderer, &patch);
        draw_player_shadow(c->renderer, c->sheet, c->game, c->origin_x);
        SDL_RenderSetClipRect(c->renderer, NULL);
    }
}

static void cover_round(const Cover *c, Vec2 feet, int half)
{
    const int x = to_pixel(feet.x);
    cover(c, x - half, x + half + 1, to_pixel(feet.y));
}

void draw_foot_snow(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, bool shadow)
{
    const Cover c = { renderer, sheet, game, origin_x, view_w, shadow };
    for (int i = 0; i < MAX_SPIKES; i++) {
        const Spike *spike = &game->spikes.items[i];
        if (spike->active) {
            const int x = to_pixel(spike->feet.x);
            cover(&c, x - 1, x + spike->tiles * TILE_SIZE + 1, to_pixel(spike->feet.y));
        }
    }
    for (int i = 0; i < MAX_SPRINGS; i++) {
        if (game->springs.items[i].active) {
            cover_round(&c, game->springs.items[i].feet, SPRING_HALF);
        }
    }
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (game->villagers.items[i].active) {
            cover_round(&c, game->villagers.items[i].feet, CAPTIVE_HALF);
        }
    }
    for (int i = 0; i < MAX_CANES; i++) {
        if (game->canes.items[i].active) {
            cover_round(&c, game->canes.items[i].base, CANE_HALF);
        }
    }
    for (int i = 0; i < game->wreck.props.count; i++) {
        const WreckProp *prop = &game->wreck.props.items[i];
        if (prop->active && (prop->kind == WPROP_FLAG || prop->kind == WPROP_BELL)) {
            cover_round(&c, (Vec2){ prop->x, prop->y }, POSTS_HALF);
        }
    }
}
