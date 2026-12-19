/*
 * draw_mine_glints.c - What the dark of Abandoned Mine does not quite hide (see draw_mine_glints.h).
 */
#include "render/draw_mine_glints.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_mine_darkness.h"
#include "render/paint.h"
#include "world/level_mine.h"

#define GOLD_R 217
#define GOLD_G 180
#define GOLD_B 74

bool mine_crack_is_strong(const Game *game, int col, int row)
{
    const TileType tile = tilemap_get(&game->map, col, row);
    const int hatch0 = mine_hatch_col(&game->mine.layout, 0);
    const int hatch1 = mine_hatch_col(&game->mine.layout, 1);
    const bool at_hatch = hatch0 > 0 && ((col >= hatch0 - 1 && col <= hatch0 + MINE_HATCH_COLS) || (col >= hatch1 - 1 && col <= hatch1 + MINE_HATCH_COLS)) &&
                          row == BASE_SURFACE_ROW - MINE_GILDED_ELEVATION;
    return tile == TILE_PRESENT || at_hatch;
}

bool mine_tile_has_crack(const Game *game, int col, int row)
{
    const TileType tile = tilemap_get(&game->map, col, row);
    if (tile != TILE_GROUND && tile != TILE_ROCK && tile != TILE_BRICK && tile != TILE_PRESENT) {
        return false;
    }
    return mine_crack_is_strong(game, col, row) || hash2(col, row, 0x601dc4acu) % MINE_CRACK_EVERY == 0;
}

/* One hairline crack in the tile at (x, y): a zig-zag of four to six pixels, mirrored by the tile's place. */
static void crack(SDL_Renderer *renderer, int col, int row, int x, int y, int level)
{
    const uint32_t h = hash2(col, row, 0x7f1a5u);
    const int x0 = x + 2 + (int)(h % 9u);
    const int y0 = y + 1 + (int)((h >> 8) % 5u);
    const int dir = (h >> 16) % 2u == 0u ? 1 : -1;
    SDL_SetRenderDrawColor(renderer, (Uint8)(GOLD_R * level / 255), (Uint8)(GOLD_G * level / 255), (Uint8)(GOLD_B * level / 255), 255);
    for (int k = 0; k < 5; k++) {
        SDL_RenderDrawPoint(renderer, x0 + dir * ((k + 1) / 2), y0 + k);
    }
}

/* How much of a glint at world x shows: all of it within his light, fading out over `seen` px beyond it. */
static float seen_at(const Game *game, float x, float y, float seen)
{
    const Body *body = &game->player.body;
    const float dx = x - (body->pos.x + body->size.x / 2.0f);
    const float dy = y - (body->pos.y + body->size.y / 2.0f);
    return clampf(1.0f - (sqrtf(dx * dx + dy * dy) - game->mine.light_radius) / seen, 0.0f, 1.0f);
}

static void pinpoint(SDL_Renderer *renderer, int x, int y, float level, int r, int g, int b)
{
    SDL_SetRenderDrawColor(renderer, (Uint8)((float)r * level), (Uint8)((float)g * level), (Uint8)((float)b * level), 255);
    SDL_RenderDrawPoint(renderer, x, y);
}

/* Gold eyes (gremlins; a swooper's flash), a golem's seams (brighter while it winds up: the weak point), and the hints of falling rock (dust over a column about to give, a stalactite's wet tip, the seam of a boulder). */
static void creature_hints(SDL_Renderer *renderer, const Game *game, int origin_x, float time)
{
    for (int i = 0; i < MAX_GREMLINS; i++) {
        const Gremlin *g = &game->mine.gremlins.items[i];
        if (g->active && g->state != GREMLIN_FLUNG) {
            const Rect r = gremlin_rect(g);
            const float v = seen_at(game, r.x + r.w / 2.0f, r.y + r.h / 2.0f, GREMLIN_EYE_SEEN_PX);
            const int ex = origin_x + (int)(r.x + r.w / 2.0f) + g->facing * 3;
            pinpoint(renderer, ex, (int)r.y + 3, v, 255, 190, 70);
            pinpoint(renderer, ex - g->facing * 3, (int)r.y + 3, v, 255, 190, 70);
        }
    }
    for (int i = 0; i < MAX_SWOOPERS; i++) {
        const Swooper *s = &game->mine.swoopers.items[i];
        if (s->active && (s->state == SWOOPER_ALERT || s->state == SWOOPER_DIVING)) {
            const Rect r = swooper_rect(s);
            const bool flash = s->state == SWOOPER_DIVING || ((int)(s->timer * 20.0f) & 1) == 0;       /* it flashes before it dives */
            const float v = flash ? seen_at(game, r.x + r.w / 2.0f, r.y + r.h / 2.0f, SWOOPER_SEEN_PX) : 0.0f;
            const int cx = origin_x + (int)(r.x + r.w / 2.0f);
            pinpoint(renderer, cx - 2, (int)r.y + 4, v, 255, 210, 90);
            pinpoint(renderer, cx + 2, (int)r.y + 4, v, 255, 210, 90);
        }
    }
    for (int i = 0; i < MAX_GOLEMS; i++) {
        const Golem *g = &game->mine.golems.items[i];
        if (g->active && g->state != GOLEM_FLUNG) {
            const Rect r = golem_rect(g);
            const float pulse = g->state == GOLEM_PULSING ? 0.7f + 0.3f * sinf(time * 22.0f) : 0.35f + 0.15f * sinf(time * 2.0f + (float)i);
            const float v = seen_at(game, r.x + r.w / 2.0f, r.y + r.h / 2.0f, GOLEM_SEEN_PX) * pulse;
            const int cx = origin_x + (int)(r.x + r.w / 2.0f);
            for (int k = 0; k < 5; k++) {
                pinpoint(renderer, cx - 5 + k * 2 + (k & 1), (int)r.y + 8 + k * 3 - (k & 1), v, 255, 190, 70);       /* the seams across its chest */
            }
        }
    }
    for (int i = 0; i < MAX_ROCKS; i++) {
        const Rock *rock = &game->mine.rockfall.items[i];
        if (!rock->active || rock->state == ROCK_BROKEN) {
            continue;                                                                                   /* (in pieces: nothing wet or golden left to glint) */
        }
        const Rect r = rock_rect(rock);
        const int cx = origin_x + (int)(r.x + r.w / 2.0f);
        const float v = seen_at(game, r.x + r.w / 2.0f, r.y + r.h / 2.0f, ROCK_SEEN_PX);
        if (rock->state == ROCK_WARNING) {
            for (int k = 0; k < 6; k++) {                                                               /* dust sifting down the column: the creak made visible */
                const float phase = fmodf(time * 2.3f + (float)k * 0.31f, 1.0f);
                pinpoint(renderer, cx + (k % 3) - 1, (int)r.y + 1 + (int)(phase * 12.0f), 0.8f * (1.0f - phase) + 0.2f, 150, 160, 185);
            }
        } else if (rock->kind == ROCK_STALACTITE) {
            pinpoint(renderer, cx, (int)(r.y + r.h) - 1, 0.55f * v + 0.2f, 140, 175, 210);              /* the wet tip of a fang */
        } else if (rock->kind == ROCK_BOULDER) {
            pinpoint(renderer, cx + 2, (int)r.y + 4, 0.9f, 255, 190, 70);                                /* a seam of gold rolling in the dark */
            pinpoint(renderer, cx - 3, (int)r.y + 9, 0.6f, 255, 190, 70);
        }
    }
}

void draw_mine_glints(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    MineLight lights[MAX_MINE_LIGHTS];
    const int count = mine_screen_lights(game, -origin_x, time, lights, MAX_MINE_LIGHTS);
    const TileMap *map = &game->map;
    int first = (int)floorf((float)(-origin_x) / (float)TILE_SIZE);
    int last = (int)floorf((float)(view_w - origin_x - 1) / (float)TILE_SIZE);
    first = first < 0 ? 0 : first;
    last = last >= map->cols ? map->cols - 1 : last;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
    for (int row = 0; row < map->rows; row++) {
        for (int col = first; col <= last; col++) {
            const TileType tile = tilemap_get(map, col, row);
            const int x = origin_x + col * TILE_SIZE;
            const int y = row * TILE_SIZE;
            const float lit = mine_lit_at(lights, count, x + TILE_SIZE / 2, y + TILE_SIZE / 2);
            if (tile != TILE_EMPTY && tile != TILE_LADDER && !tile_type_is_solid(tilemap_get(map, col, row - 1)) && tilemap_get(map, col, row - 1) != tile) {
                const int a = (int)(34.0f * (1.0f - lit));                                  /* the edge of a floor or a ledge: a thin cool line, fainter where the light shows the rest */
                SDL_SetRenderDrawColor(renderer, (Uint8)(a * 62 / 100), (Uint8)(a * 78 / 100), (Uint8)a, 255);
                SDL_RenderDrawLine(renderer, x, y, x + TILE_SIZE - 1, y);
            }
            if (mine_tile_has_crack(game, col, row)) {
                const bool strong = mine_crack_is_strong(game, col, row);
                const float twinkle = 0.75f + 0.25f * sinf(time * 1.7f + (float)(col * 7 + row * 3));
                const int level = (int)((strong ? 150.0f : 55.0f) * twinkle + 100.0f * lit * (strong ? 1.0f : 0.8f));
                crack(renderer, col, row, x, y, clampi(level, 0, 255));
            }
        }
    }
    creature_hints(renderer, game, origin_x, time);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
