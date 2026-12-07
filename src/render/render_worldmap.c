#include "render/render_worldmap.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_canes.h"
#include "render/draw_particles.h"
#include "render/draw_player.h"
#include "render/draw_snowfall.h"
#include "render/draw_snowman.h"
#include "render/draw_tiles.h"
#include "render/draw_trees.h"
#include "render/draw_util.h"
#include "render/menu_style.h"
#include "render/paint.h"
#include "render/render.h"
#include "render/render_menu.h"
#include "render/text.h"

/* ---- The board ----------------------------------------------------------------- */

enum {
    BOARD_X = 3,            /* the snow inside the frame, on the MAP_BOARD_W wide board */
    BOARD_Y = 26,
    BOARD_W = MAP_BOARD_W - 2 * BOARD_X,
    BOARD_H = 160,
    SLAB_W = 2 * TILE_SIZE,
    TITLE_Y = 4,
    PANEL_Y = 195,
    PANEL_H = 26
};

#define SNOW_LEVELS 4

/* Moonlit snow, lightest first. */
static const uint32_t k_snow[SNOW_LEVELS] = { 0xd6e3fb, 0xc2d3f3, 0xaec2ea, 0x9bb0df };

#define TRAIL_RED       0xd62b3cu
#define TRAIL_WHITE     0xffffffu
#define TRAIL_SHADE     0x7388c9u
#define TRAIL_DOTS      0x93a8ddu
#define FLAG_POLE       0xfff6e9u
#define CLEARED_GREEN   0x6bff9au
#define LOCK_DARK       0x2b3558u

/* Smooth-ish noise in 0..1: random values on a coarse grid, blended between. */
static float soft_noise(float x, float y, float cell, uint32_t salt)
{
    const float gx = x / cell;
    const float gy = y / cell;
    const int ix = (int)floorf(gx);
    const int iy = (int)floorf(gy);
    const float fx = gx - (float)ix;
    const float fy = gy - (float)iy;
    const float sx = fx * fx * (3.0f - 2.0f * fx);
    const float sy = fy * fy * (3.0f - 2.0f * fy);
    const float a = (float)(hash2(ix, iy, salt) & 0xffffu) / 65535.0f;
    const float b = (float)(hash2(ix + 1, iy, salt) & 0xffffu) / 65535.0f;
    const float c = (float)(hash2(ix, iy + 1, salt) & 0xffffu) / 65535.0f;
    const float d = (float)(hash2(ix + 1, iy + 1, salt) & 0xffffu) / 65535.0f;
    return (a + (b - a) * sx) * (1.0f - sy) + (c + (d - c) * sx) * sy;
}

bool worldmap_art_create(WorldMapArt *art, SDL_Renderer *renderer)
{
    memset(art, 0, sizeof *art);
    art->board_w = BOARD_W;
    art->board_h = BOARD_H;
    SDL_Surface *surface = paint_surface(BOARD_W, BOARD_H);
    if (surface == NULL) {
        return false;
    }
    for (int y = 0; y < BOARD_H; y++) {
        for (int x = 0; x < BOARD_W; x++) {
            /* Lightest in the middle, darker toward the frame, in broad drifts. */
            const float u = ((float)x + 0.5f) / (float)BOARD_W * 2.0f - 1.0f;
            const float v = ((float)y + 0.5f) / (float)BOARD_H * 2.0f - 1.0f;
            const float edge = clampf((u * u + v * v) * 0.75f, 0.0f, 1.4f);
            const float drift = soft_noise((float)x, (float)y, 22.0f, 0x51u) * 0.9f +
                                soft_noise((float)x, (float)y, 9.0f, 0x77u) * 0.45f;
            const float level = 0.15f + edge * 1.35f + drift;
            int index = dither_banded(level, x, y, 0.55f);
            index = index < 0 ? 0 : (index >= SNOW_LEVELS ? SNOW_LEVELS - 1 : index);
            uint32_t rgb = k_snow[index];
            const uint32_t h = hash2(x, y, 0x5a17u);
            if ((h & 0x7fu) == 0u) {
                rgb = 0xffffff;                       /* a glint of frost */
            } else if (((h >> 8) & 0xffu) == 7u) {
                rgb = 0x8fa6dd;                       /* a fleck of shade */
            }
            paint_put(surface, x, y, rgb, 255);
        }
    }
    art->board = paint_texture(renderer, surface);
    return art->board != NULL;
}

void worldmap_art_destroy(WorldMapArt *art)
{
    if (art->board != NULL) {
        SDL_DestroyTexture(art->board);
    }
    memset(art, 0, sizeof *art);
}

/* ---- Paths --------------------------------------------------------------------- */

typedef enum TrailKind {
    TRAIL_CLOSED,       /* a path that cannot be walked yet: pale dots */
    TRAIL_OPEN          /* candy stripes */
} TrailKind;

/*
 * A path from (ax, ay) to (bx, by). Open, it is a candy-cane stripe in red and
 * white, drawn out from `a` as far as `shown` (0..1) of its length and pale dots
 * the rest of the way, as it is while it opens up.
 */
static void draw_trail(SDL_Renderer *renderer, int ax, int ay, int bx, int by,
                       TrailKind kind, float shown)
{
    const float length = hypotf((float)(bx - ax), (float)(by - ay));
    const int steps = (int)length;
    if (steps <= 0) {
        return;
    }
    const int lit = kind == TRAIL_OPEN ? (int)((float)steps * shown + 0.5f) : 0;
    for (int pass = 0; pass < 2; pass++) {
        for (int s = 0; s <= steps; s++) {
            const float t = (float)s / (float)steps;
            const int x = to_pixel((float)ax + (float)(bx - ax) * t);
            const int y = to_pixel((float)ay + (float)(by - ay) * t);
            if (s <= lit && kind == TRAIL_OPEN) {
                if (pass == 0) {
                    menu_fill(renderer, x - 1, y - 1, 2, 2, TRAIL_SHADE, 255);
                } else {
                    menu_fill(renderer, x - 1, y - 2, 2, 2,
                              (s / 3) % 2 == 0 ? TRAIL_RED : TRAIL_WHITE, 255);
                }
            } else if (pass == 1 && s % 7 == 3) {
                menu_fill(renderer, x - 1, y - 2, 2, 2, TRAIL_DOTS, 255);
            }
        }
    }
}

/* ---- Nodes --------------------------------------------------------------------- */

static void tint(const SpriteSheet *sheet, int r, int g, int b)
{
    SDL_SetTextureColorMod(sheet->atlas, (Uint8)r, (Uint8)g, (Uint8)b);
}

/* The brick of a slab's tile `i`, snow on its top. */
static SpriteId slab_sprite(int node, int i)
{
    return SPRITE_TILE_BRICK_0 + tile_variant(node, i, BRICK_VARIANTS) + BRICK_SNOWY;
}

static void draw_padlock(SDL_Renderer *renderer, int cx, int top)
{
    menu_fill(renderer, cx - 2, top + 2, 5, 1, LOCK_DARK, 255);        /* the shackle */
    menu_fill(renderer, cx - 2, top + 3, 1, 3, LOCK_DARK, 255);
    menu_fill(renderer, cx + 2, top + 3, 1, 3, LOCK_DARK, 255);
    menu_fill(renderer, cx - 4, top + 5, 9, 7, LOCK_DARK, 255);        /* the body, outlined */
    menu_fill(renderer, cx - 3, top + 6, 7, 5, MENU_GOLD, 255);
    menu_fill(renderer, cx, top + 7, 1, 3, LOCK_DARK, 255);            /* the keyhole */
}

static void draw_flag(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int feet_y,
                      float time)
{
    static const int k_ripple[4] = { 0, 1, 2, 1 };
    const int frame = k_ripple[(int)(time * 6.0f) & 3];
    menu_fill(renderer, x, feet_y - 15, 1, 15, FLAG_POLE, 255);
    draw_sprite(renderer, sheet, SPRITE_GOAL_FLAG_0 + frame, x + 1, feet_y - 15, false);
}

static void draw_slab(SDL_Renderer *renderer, const SpriteSheet *sheet, const WorldMap *map,
                      int node, float time)
{
    const MapNode *at = &map->def->nodes[node];
    const Vec2 feet = worldmap_node_feet(map, node);
    const int cx = to_pixel(feet.x);
    const int top = to_pixel(feet.y);
    const bool is_stage = at->stage != MAP_NO_STAGE;
    const bool open = map->open[node];
    const bool cleared = is_stage && progress_cleared(&map->progress, at->stage);
    const bool here = worldmap_focus_node(map) == node;
    const float shown = worldmap_reveal(map, node);
    const int width = is_stage ? SLAB_W : TILE_SIZE;
    const int left = cx - width / 2;

    /* A node still to be opened is not there yet while its path is being drawn. */
    if (open && shown <= 0.0f) {
        return;
    }
    /* Its shadow on the snow. */
    menu_fill(renderer, left + 1, top + TILE_SIZE, width - 2, 2, 0x5f74b4, 120);
    menu_fill(renderer, left + 3, top + TILE_SIZE + 2, width - 6, 1, 0x5f74b4, 80);

    if (here && is_stage && !cleared) {
        const float breathe = 0.5f + 0.5f * sinf(time * 4.0f);
        lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, cx, top + 4,
                      90 + (int)(60.0f * breathe));
    }
    if (!open) {
        tint(sheet, 138, 150, 196);
    }
    for (int i = 0; i * TILE_SIZE < width; i++) {
        draw_sprite(renderer, sheet, slab_sprite(node, i), left + i * TILE_SIZE, top, false);
    }
    if (!open) {
        tint(sheet, 255, 255, 255);
    }

    if (!is_stage) {
        return;
    }
    if (!open) {
        draw_padlock(renderer, cx, top + 1);
        return;
    }
    char label[12];
    (void)snprintf(label, sizeof label, "%d", at->stage + 1);
    const TextStyle style = here ? text_style_plain(0x2a0a14, MENU_GOLD, 0xfff3a8)
                                 : text_style_plain(0x14204a, 0xe3f1ff, 0xffffff);
    text_draw(renderer, label, cx - text_width(label, 1) / 2, top + 5, 1, &style);
    if (cleared) {
        draw_flag(renderer, sheet, left + width - 6, top, time);
    }
}

/* ---- The scenery and the captions ---------------------------------------------------- */

static void draw_title(SDL_Renderer *renderer, const WorldMap *map)
{
    const char *name = map->def->name;
    const int scale = text_width(name, 2) + 16 <= map->view_w ? 2 : 1;
    const TextStyle style = menu_gradient(k_menu_gold_rows, MENU_INK, MENU_DARK_RED, 1);
    text_draw(renderer, name, (map->view_w - text_width(name, scale)) / 2, TITLE_Y, scale, &style);
}

static void draw_caption(SDL_Renderer *renderer, const WorldMap *map, float time)
{
    const int node = worldmap_focus_node(map);
    const MapNode *at = &map->def->nodes[node];
    const Stage *stage = stage_at(&map->stages, at->stage);

    char line[48];
    const char *status = "";
    uint32_t status_colour = MENU_CYAN;
    if (stage == NULL) {
        (void)snprintf(line, sizeof line, "%s", map->def->name);
    } else {
        (void)snprintf(line, sizeof line, "%d  %s", at->stage + 1, stage->name);
        if (progress_cleared(&map->progress, at->stage)) {
            status = "CLEARED";
            status_colour = CLEARED_GREEN;
        } else {
            status = "ENTER > PLAY";
        }
    }
    const int wide = text_width(line, 1);
    const int hint = text_width("ENTER > PLAY", 1);
    const int w = (wide > hint ? wide : hint) + 24;
    const int x = (map->view_w - w) / 2;
    menu_panel(renderer, x, PANEL_Y, w, PANEL_H);

    const TextStyle name_style = text_style_plain(0x2a0a14, MENU_GOLD, 0xfff3a8);
    text_draw(renderer, line, (map->view_w - text_width(line, 1)) / 2, PANEL_Y + 5, 1, &name_style);
    const bool show = status_colour == CLEARED_GREEN || menu_blink_on(time, 1.0f);
    if (status[0] != '\0' && show && map->to == MAP_NO_NODE) {
        TextStyle status_style = text_style_plain(MENU_INK, status_colour, status_colour);
        status_style.outlined = false;
        status_style.top_edge = false;
        text_draw(renderer, status, (map->view_w - text_width(status, 1)) / 2, PANEL_Y + 16, 1,
                  &status_style);
    }
}

/* ---- The frame ------------------------------------------------------------------- */

void render_worldmap(SDL_Renderer *renderer, const SpriteSheet *sheet,
                     const WorldMap *map, const Fx *fx, const WorldMapArt *art)
{
    const Game *world = &map->world;
    const int view_w = map->view_w;
    const float time = fx->time;

    render_sky(renderer, sheet, fx, 0);
    /* The strip of snow along the bottom, and what stands on it beside the board. */
    draw_trees(renderer, sheet, &world->map, &world->trees, 0, view_w, false);
    draw_tiles(renderer, sheet, fx, &world->map, 0, view_w, time);
    draw_snowmen(renderer, sheet, fx, &world->snowmen, 0, view_w);
    draw_canes(renderer, sheet, &world->canes, 0, view_w);

    /* The board. */
    const int bx = map->offset_x + BOARD_X;
    menu_panel(renderer, bx, BOARD_Y, art->board_w, art->board_h);
    const SDL_Rect snow = { bx, BOARD_Y, art->board_w, art->board_h };
    SDL_RenderCopy(renderer, art->board, NULL, &snow);

    /* Paths under everything on them. */
    for (int i = 0; i < map->def->path_count; i++) {
        const MapPath *path = &map->def->paths[i];
        const Vec2 a = worldmap_node_feet(map, path->a);
        const Vec2 b = worldmap_node_feet(map, path->b);
        const bool open = world_path_open(map->def, &map->progress, map->open, path->a, path->b);
        const float shown_a = worldmap_reveal(map, path->a);
        const float shown_b = worldmap_reveal(map, path->b);
        if (!open || (shown_a <= 0.0f && shown_b <= 0.0f)) {
            draw_trail(renderer, to_pixel(a.x), to_pixel(a.y), to_pixel(b.x), to_pixel(b.y),
                       TRAIL_CLOSED, 0.0f);
        } else if (shown_b < 1.0f) {
            draw_trail(renderer, to_pixel(a.x), to_pixel(a.y), to_pixel(b.x), to_pixel(b.y),
                       TRAIL_OPEN, shown_b);                    /* growing towards b */
        } else if (shown_a < 1.0f) {
            draw_trail(renderer, to_pixel(b.x), to_pixel(b.y), to_pixel(a.x), to_pixel(a.y),
                       TRAIL_OPEN, shown_a);                    /* ...or towards a */
        } else {
            draw_trail(renderer, to_pixel(a.x), to_pixel(a.y), to_pixel(b.x), to_pixel(b.y),
                       TRAIL_OPEN, 1.0f);
        }
    }

    /* The nodes, back to front: the lower on the board, the nearer. */
    for (int row = 0; row < MAP_NODE_BOTTOM + 1; row++) {
        for (int i = 0; i < map->def->node_count; i++) {
            if (map->def->nodes[i].y == row) {
                draw_slab(renderer, sheet, map, i, time);
            }
        }
    }

    /* Bernie, on his node or on the path between two. */
    const Vec2 feet = worldmap_bernie_feet(map);
    {
        const SDL_Rect *shadow = &sheet->rects[SPRITE_SHADOW_0 + 1];
        const SDL_Rect dst = { to_pixel(feet.x) - shadow->w / 2, to_pixel(feet.y), shadow->w,
                               shadow->h };
        SDL_SetTextureAlphaMod(sheet->atlas, 110);
        SDL_RenderCopy(renderer, sheet->atlas, shadow, &dst);
        SDL_SetTextureAlphaMod(sheet->atlas, 255);
    }
    draw_player(renderer, sheet, &world->player, &fx->bernie, 0);

    draw_trees(renderer, sheet, &world->map, &world->trees, 0, view_w, true);
    draw_particles(renderer, sheet, fx, 0);
    draw_snowfall(renderer, fx, 0, SNOW_IN_FRONT);

    draw_title(renderer, map);
    draw_caption(renderer, map, time);
    render_fade(renderer, view_w, worldmap_fade(map));
}
