#include "render.h"

#include <math.h>

#include "config.h"
#include "debris.h"
#include "player.h"
#include "projectile.h"
#include "tilemap.h"

/*
 * Walk cycles: step -> frame. Two strides (left foot back, right foot back)
 * alternate with the standing "passing" pose. In the plain walk the head only
 * dips on the first passing step, so it bobs once a cycle instead of twice.
 */
#define CYCLE_LENGTH 4
typedef struct Cycle {
    SpriteId frames[CYCLE_LENGTH];
} Cycle;

static const Cycle k_walk = { {
    SPRITE_PLAYER_WALK_0, SPRITE_PLAYER_WALK_1,
    SPRITE_PLAYER_WALK_2, SPRITE_PLAYER_IDLE } };
static const Cycle k_duck_walk = { {
    SPRITE_PLAYER_DUCK_WALK_0, SPRITE_PLAYER_DUCK,
    SPRITE_PLAYER_DUCK_WALK_1, SPRITE_PLAYER_DUCK } };
static const Cycle k_punch_walk = { {
    SPRITE_PLAYER_PUNCH_WALK_0, SPRITE_PLAYER_PUNCH,
    SPRITE_PLAYER_PUNCH_WALK_1, SPRITE_PLAYER_PUNCH } };
static const Cycle k_punch_duck_walk = { {
    SPRITE_PLAYER_PUNCH_DUCK_WALK_0, SPRITE_PLAYER_PUNCH_DUCK,
    SPRITE_PLAYER_PUNCH_DUCK_WALK_1, SPRITE_PLAYER_PUNCH_DUCK } };

/* Rounds a world coordinate to the nearest screen pixel. */
static int to_pixel(float value)
{
    return (int)floorf(value + 0.5f);
}

/*
 * The camera scrolls the world sideways: `origin_x` is the screen x of the
 * map's left edge, i.e. minus the camera's whole-pixel position (positive when
 * a map narrower than the screen sits centred). Everything below draws in world
 * coordinates plus origin_x.
 */
static void draw_sprite(SDL_Renderer *renderer, const SpriteSheet *sheet,
                        SpriteId id, int x, int y, bool flip)
{
    const SDL_Rect *src = &sheet->rects[id];
    const SDL_Rect dst = { x, y, src->w, src->h };
    SDL_RenderCopyEx(renderer, sheet->atlas, src, &dst, 0.0, NULL,
                     flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

static SpriteId tile_sprite(const TileMap *map, int col, int row)
{
    switch (tilemap_get(map, col, row)) {
    case TILE_GROUND:
        /* Snow settles on open-topped ground, not under more ground. */
        return tilemap_is_snowy(map, col, row) ? SPRITE_TILE_GROUND_TOP
                                               : SPRITE_TILE_GROUND;
    case TILE_BRICK:
        return SPRITE_TILE_BRICK;
    case TILE_PRESENT:
        return SPRITE_TILE_PRESENT;
    default:
        return SPRITE_COUNT;    /* nothing to draw */
    }
}

/* Draws only the columns that can be on screen. */
static void draw_tiles(SDL_Renderer *renderer, const SpriteSheet *sheet,
                       const TileMap *map, int origin_x, int view_w)
{
    int first = (int)floorf((float)(-origin_x) / (float)TILE_SIZE);
    int last = (int)floorf((float)(view_w - origin_x - 1) / (float)TILE_SIZE);
    first = first < 0 ? 0 : first;
    last = last >= map->cols ? map->cols - 1 : last;

    for (int row = 0; row < map->rows; row++) {
        for (int col = first; col <= last; col++) {
            const SpriteId id = tile_sprite(map, col, row);
            if (id != SPRITE_COUNT) {
                draw_sprite(renderer, sheet, id, origin_x + col * TILE_SIZE,
                            row * TILE_SIZE, false);
            }
        }
    }
}

/* The candy-cane pole that ends the level, standing on the ground. */
static void draw_goal(SDL_Renderer *renderer, const SpriteSheet *sheet,
                      const Game *game, int origin_x)
{
    const int x = origin_x + game->goal_col * TILE_SIZE;
    const int top_row = game->goal_row - LEVEL_GOAL_POLE_ROWS;

    draw_sprite(renderer, sheet, SPRITE_GOAL_TOP, x, top_row * TILE_SIZE,
                false);
    for (int row = top_row + 1; row < game->goal_row; row++) {
        draw_sprite(renderer, sheet, SPRITE_GOAL_POLE, x, row * TILE_SIZE,
                    false);
    }
}

static void draw_projectiles(SDL_Renderer *renderer, const SpriteSheet *sheet,
                             const ProjectilePool *pool, int origin_x)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *p = &pool->items[i];
        if (p->state == PROJECTILE_INACTIVE) {
            continue;
        }

        /* The 8px art is centred on the 6px hitbox. */
        const int x = origin_x +
                      to_pixel(p->body.pos.x + p->body.size.x / 2.0f) - 4;
        const int y = to_pixel(p->body.pos.y + p->body.size.y / 2.0f) - 4;
        SpriteId id = SPRITE_SNOWBALL;
        if (p->state == PROJECTILE_BURST) {
            id = p->timer < SNOWBALL_BURST_TIME / 2.0f ? SPRITE_BURST_0
                                                       : SPRITE_BURST_1;
        }
        draw_sprite(renderer, sheet, id, x, y, false);
    }
}

static SpriteId debris_sprite(TileType type)
{
    switch (type) {
    case TILE_PRESENT:
        return SPRITE_TILE_PRESENT;
    case TILE_BRICK:
        return SPRITE_TILE_BRICK;
    default:
        return SPRITE_TILE_GROUND;
    }
}

/* Each fragment is a slice of the broken block's own art, tumbling in 90
 * degree steps so it stays crisp pixel art. */
static void draw_debris(SDL_Renderer *renderer, const SpriteSheet *sheet,
                        const DebrisPool *pool, int origin_x)
{
    const int size = TILE_SIZE / DEBRIS_GRID;

    for (int i = 0; i < MAX_DEBRIS; i++) {
        const Debris *d = &pool->items[i];
        if (!d->active) {
            continue;
        }

        const SDL_Rect *tile = &sheet->rects[debris_sprite(d->tile)];
        const SDL_Rect src = { tile->x + d->piece_col * size,
                               tile->y + d->piece_row * size, size, size };
        const SDL_Rect dst = { origin_x + to_pixel(d->pos.x) - size / 2,
                               to_pixel(d->pos.y) - size / 2, size, size };
        SDL_RenderCopyEx(renderer, sheet->atlas, &src, &dst,
                         90.0 * (double)debris_quarter_turns(d), NULL,
                         SDL_FLIP_NONE);
    }
}

static SpriteId player_sprite(const Player *player)
{
    switch (player_pose(player)) {
    case PLAYER_POSE_WALK:
        return k_walk.frames[player_walk_step(player)];
    case PLAYER_POSE_JUMP:
        return SPRITE_PLAYER_JUMP;
    case PLAYER_POSE_UPPERCUT:
        return SPRITE_PLAYER_UPPERCUT;
    case PLAYER_POSE_DUCK:
        return SPRITE_PLAYER_DUCK;
    case PLAYER_POSE_DUCK_WALK:
        return k_duck_walk.frames[player_walk_step(player)];
    case PLAYER_POSE_PUNCH:
        return SPRITE_PLAYER_PUNCH;
    case PLAYER_POSE_PUNCH_WALK:
        return k_punch_walk.frames[player_walk_step(player)];
    case PLAYER_POSE_PUNCH_AIR:
        return SPRITE_PLAYER_PUNCH_AIR;
    case PLAYER_POSE_PUNCH_DUCK:
        return SPRITE_PLAYER_PUNCH_DUCK;
    case PLAYER_POSE_PUNCH_DUCK_WALK:
        return k_punch_duck_walk.frames[player_walk_step(player)];
    case PLAYER_POSE_SNOW_BEND:
        return SPRITE_PLAYER_SNOW_BEND;
    case PLAYER_POSE_SNOW_SCOOP:
        return SPRITE_PLAYER_SNOW_SCOOP;
    case PLAYER_POSE_SNOW_WIND:
        return SPRITE_PLAYER_SNOW_WIND;
    case PLAYER_POSE_SNOW_SWING:
        return SPRITE_PLAYER_SNOW_SWING;
    case PLAYER_POSE_SNOW_THROW:
        return SPRITE_PLAYER_SNOW_THROW;
    case PLAYER_POSE_IDLE:
    default:
        return SPRITE_PLAYER_IDLE;
    }
}

static void draw_player(SDL_Renderer *renderer, const SpriteSheet *sheet,
                        const Player *player, int origin_x)
{
    const Body *body = &player->body;
    const int x = origin_x + to_pixel(body->pos.x + body->size.x / 2.0f) -
                  SPRITE_PLAYER_SIZE / 2;
    const int y = to_pixel(body->pos.y + body->size.y) - SPRITE_PLAYER_SIZE;

    draw_sprite(renderer, sheet, player_sprite(player), x, y,
                player->facing == FACING_LEFT);
}

/* ---- Debug overlay ------------------------------------------------------ */

static void outline_rect(SDL_Renderer *renderer, Rect rect, int origin_x,
                         Uint8 r, Uint8 g, Uint8 b)
{
    const SDL_Rect box = { origin_x + to_pixel(rect.x), to_pixel(rect.y),
                           to_pixel(rect.w), to_pixel(rect.h) };
    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
    SDL_RenderDrawRect(renderer, &box);
}

static void draw_debug(SDL_Renderer *renderer, const Game *game,
                       int origin_x, int view_w)
{
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 28);
    for (int col = 1; col < game->map.cols; col++) {
        const int x = origin_x + col * TILE_SIZE;
        if (x >= 0 && x < view_w) {
            SDL_RenderDrawLine(renderer, x, 0, x, SCREEN_H);
        }
    }
    for (int row = 1; row < game->map.rows; row++) {
        SDL_RenderDrawLine(renderer, 0, row * TILE_SIZE, view_w,
                           row * TILE_SIZE);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    outline_rect(renderer, body_rect(&game->player.body), origin_x, 0, 255, 0);

    Rect fist;
    if (player_fist_rect(&game->player, &fist)) {
        outline_rect(renderer, fist, origin_x, 255, 40, 40);
    }

    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *p = &game->projectiles.items[i];
        if (p->state == PROJECTILE_FLYING) {
            outline_rect(renderer, body_rect(&p->body), origin_x, 255, 230, 0);
        }
    }
}

/*
 * The engine treats everything beyond the map's left and right edges as solid
 * wall. When the map is a few pixels narrower than the screen, draw that wall
 * so the world visibly ends where Bernie stops.
 */
static void draw_side_walls(SDL_Renderer *renderer, const SpriteSheet *sheet,
                            const TileMap *map, int origin_x)
{
    const int left = origin_x - TILE_SIZE;
    const int right = origin_x + map->cols * TILE_SIZE;

    for (int row = 0; row < map->rows; row++) {
        draw_sprite(renderer, sheet, SPRITE_TILE_BRICK, left,
                    row * TILE_SIZE, false);
        draw_sprite(renderer, sheet, SPRITE_TILE_BRICK, right,
                    row * TILE_SIZE, false);
    }
}

/* A strip of scenery repeated across the screen, shifted by the camera. */
static void draw_layer(SDL_Renderer *renderer, const ParallaxLayer *layer,
                       int camera_px, int view_w)
{
    int shift = (camera_px * layer->speed_percent / 100) % layer->width;
    if (shift < 0) {
        shift += layer->width;
    }
    for (int x = -shift; x < view_w; x += layer->width) {
        const SDL_Rect dst = { x, 0, layer->width, SCREEN_H };
        SDL_RenderCopy(renderer, layer->texture, NULL, &dst);
    }
}

static void draw_background(SDL_Renderer *renderer, const SpriteSheet *sheet,
                            int camera_px)
{
    const int view_w = sheet->view_w;
    const SDL_Rect sky = { 0, 0, view_w, SCREEN_H };

    SDL_RenderCopy(renderer, sheet->sky, NULL, &sky);
    for (int i = 0; i < PARALLAX_LAYER_COUNT; i++) {
        draw_layer(renderer, &sheet->layers[i], camera_px, view_w);
    }
}

void render_game(SDL_Renderer *renderer, const SpriteSheet *sheet,
                 const Game *game, bool debug_overlay)
{
    const int view_w = sheet->view_w;
    const int camera_px = to_pixel(game->camera.x);
    const int origin_x = -camera_px;

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    draw_background(renderer, sheet, camera_px);
    if (camera_px < 0) {
        draw_side_walls(renderer, sheet, &game->map, origin_x);
    }
    if (game->has_goal) {
        draw_goal(renderer, sheet, game, origin_x);
    }
    draw_tiles(renderer, sheet, &game->map, origin_x, view_w);
    draw_projectiles(renderer, sheet, &game->projectiles, origin_x);
    draw_player(renderer, sheet, &game->player, origin_x);
    draw_debris(renderer, sheet, &game->debris, origin_x);

    if (debug_overlay) {
        draw_debug(renderer, game, origin_x, view_w);
    }
}
