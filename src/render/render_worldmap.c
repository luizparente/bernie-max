#include "render/render_worldmap.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "render/draw_map_aurora.h"
#include "render/draw_map_balloon.h"
#include "render/draw_map_banner.h"
#include "render/draw_map_beacon.h"
#include "render/draw_map_birds.h"
#include "render/draw_map_caption.h"
#include "render/draw_map_cloud_shadows.h"
#include "render/draw_map_comet.h"
#include "render/draw_map_dust.h"
#include "render/draw_map_glints.h"
#include "render/draw_map_gusts.h"
#include "render/draw_map_lanterns.h"
#include "render/draw_map_marker.h"
#include "render/draw_map_sea_life.h"
#include "render/draw_map_skaters.h"
#include "render/draw_map_tally.h"
#include "render/draw_map_walkers.h"
#include "render/draw_map_waves.h"
#include "render/draw_money.h"
#include "render/draw_particles.h"
#include "render/draw_snowfall.h"
#include "render/draw_util.h"
#include "render/map_armor.h"
#include "render/map_hat.h"
#include "render/map_aurora.h"
#include "render/menu_style.h"
#include "render/outfit_dye.h"
#include "render/paint.h"
#include "render/render.h"
#include "render/render_menu.h"
#include "render/text.h"
#include "render/soft_glow.h"

enum {
    ATLAS_PAD = 1
};

/* The roads: sand packed down on the snow. */
#define ROAD_EDGE       0x8c6a49u
#define ROAD_SAND       0xdcbf8au
#define ROAD_LIGHT      0xf5e6bfu
#define ROAD_PEBBLE     0x9d7b56u
#define ROAD_CLOSED     0x9fb3e0u

/* ---- The art -------------------------------------------------------------------------- */

bool worldmap_art_create(WorldMapArt *art, SDL_Renderer *renderer, const WorldDef *world,
                         int view_w)
{
    memset(art, 0, sizeof *art);
    art->view_w = view_w;

    SDL_Surface *land = paint_surface(view_w, SCREEN_H);
    if (land == NULL) {
        return false;
    }
    map_land_paint(land, view_w, (view_w - MAP_BOARD_W) / 2, art->sparkles, art->sea_spots);
    art->land = paint_texture(renderer, land);
    if (art->land == NULL) {
        return false;
    }

    /* The northern lights: two periods side by side, so that they can slide without a seam. */
    SDL_Surface *aurora = paint_surface(2 * map_aurora_period(view_w), MAP_AURORA_H);
    if (aurora == NULL) {
        worldmap_art_destroy(art);
        return false;
    }
    map_aurora_paint(aurora, view_w);
    art->aurora = paint_texture(renderer, aurora);
    if (art->aurora == NULL) {
        worldmap_art_destroy(art);
        return false;
    }
    SDL_SetTextureBlendMode(art->aurora, SDL_BLENDMODE_BLEND);

    /* The props, and the little Bernie. */
    SDL_Surface *atlas = paint_surface(MAP_PROPS_ATLAS_W, map_props_layout(art->props));
    if (atlas == NULL) {
        worldmap_art_destroy(art);
        return false;
    }
    map_props_paint(atlas, art->props);
    art->atlas = paint_texture(renderer, atlas);
    const Outfit own = outfit_default();
    if (art->atlas == NULL || !worldmap_art_dress(art, renderer, &own)) {
        worldmap_art_destroy(art);
        return false;
    }
    SDL_SetTextureBlendMode(art->atlas, SDL_BLENDMODE_BLEND);
    art->scenery_count = map_scenery_for(world, art->props, art->scenery);
    return true;
}

bool worldmap_art_dress(WorldMapArt *art, SDL_Renderer *renderer, const Outfit *outfit)
{
    const int cell_w = MINI_W + 2 * MINI_HAT_ASIDE, cell_h = MINI_HAT_UP + MINI_H;      /* his frame, with room round it for a hat */
    SDL_Surface *surface = paint_surface(MINI_FRAMES * cell_w, cell_h);
    if (surface == NULL) {
        return false;
    }
    for (int f = 0; f < MINI_FRAMES; f++) {
        art->mini[f] = (SDL_Rect){ f * cell_w, 0, cell_w, cell_h };
        const int x = art->mini[f].x + MINI_HAT_ASIDE, y = art->mini[f].y + MINI_HAT_UP;
        if (!mini_bernie_paint(surface, x, y, (MiniFrame)f)) {
            SDL_FreeSurface(surface);
            return false;
        }
        if (outfit_costume(outfit) == COSTUME_KNIGHT) {
            mini_armor_paint(surface, x, y, (MiniFrame)f);
        }
        outfit_dye(surface, art->mini[f], outfit);
        mini_hat_paint(surface, x, y, outfit_hat(outfit), (MiniFrame)f);
    }
    SDL_Texture *bernie = paint_texture(renderer, surface);
    if (bernie == NULL) {
        return false;
    }
    SDL_SetTextureBlendMode(bernie, SDL_BLENDMODE_BLEND);
    if (art->bernie != NULL) {
        SDL_DestroyTexture(art->bernie);
    }
    art->bernie = bernie;
    return true;
}

void worldmap_art_destroy(WorldMapArt *art)
{
    if (art->bernie != NULL) {
        SDL_DestroyTexture(art->bernie);
    }
    if (art->land != NULL) {
        SDL_DestroyTexture(art->land);
    }
    if (art->atlas != NULL) {
        SDL_DestroyTexture(art->atlas);
    }
    if (art->aurora != NULL) {
        SDL_DestroyTexture(art->aurora);
    }
    memset(art, 0, sizeof *art);
}

/* Draws a prop with the middle of its foot (base row) at (x, y). */
static void draw_prop(SDL_Renderer *renderer, const WorldMapArt *art, MapProp prop, int x, int y)
{
    const MapPropRect *r = &art->props[prop];
    const SDL_Rect src = { r->x, r->y, r->w, r->h };
    const SDL_Rect dst = { x - (r->w - 2) / 2 - ATLAS_PAD, y - (r->h - 2) - ATLAS_PAD + 1, r->w, r->h };
    SDL_RenderCopy(renderer, art->atlas, &src, &dst);
}

/* What is lit on each little building (map_props.c), by the pixels of its picture: each sheds the game's glow. */
static void draw_window_glows(SDL_Renderer *renderer, const WorldMapArt *art, MapProp prop, int x, int y)
{
    static const struct {
        MapProp prop;
        SDL_Rect lit;
    } k_windows[] = {
        { MAP_PROP_HOUSE, { 8, 8, 2, 2 } },    { MAP_PROP_WORKSHOP, { 3, 10, 3, 3 } }, { MAP_PROP_WORKSHOP, { 12, 10, 3, 3 } },
        { MAP_PROP_MINE, { 7, 6, 1, 1 } },     { MAP_PROP_BARN, { 6, 3, 3, 2 } },      { MAP_PROP_FORT, { 2, 8, 1, 1 } },
        { MAP_PROP_FORT, { 18, 8, 1, 1 } },    { MAP_PROP_TOWER, { 6, 15, 3, 4 } },
    };
    const MapPropRect *r = &art->props[prop];
    const int left = x - (r->w - 2) / 2 - ATLAS_PAD + 1, top = y - (r->h - 2) - ATLAS_PAD + 2;
    for (size_t i = 0; i < sizeof k_windows / sizeof k_windows[0]; i++) {
        if (k_windows[i].prop == prop) {
            const SDL_Rect lit = { left + k_windows[i].lit.x, top + k_windows[i].lit.y, k_windows[i].lit.w, k_windows[i].lit.h };
            soft_glow_draw(renderer, lit, 4, 0xffe27au, SOFT_GLOW_PEAK);
        }
    }
}

/* ---- Roads ---------------------------------------------------------------------------------- */

/*
 * A road from (ax, ay) to (bx, by): three pixels of sand with a dark edge
 * beneath, a little light on top and the odd pebble. Drawn out from `a` as far as
 * `shown` (0..1) of its length when it is opening up; closed ones are only a
 * few pale dots, so the shape of the world is there to be seen. On a road that is all open, glints of light run
 * along it, a little way apart, from `a` to `b`.
 */
static void draw_road(SDL_Renderer *renderer, int ax, int ay, int bx, int by, bool open,
                      float shown, float time)
{
    const float length = hypotf((float)(bx - ax), (float)(by - ay));
    const int steps = (int)length;
    if (steps <= 0) {
        return;
    }
    const int lit = open ? (int)((float)steps * shown + 0.5f) : -1;
    /* Where the head of a glint is along the road; it runs off the end and comes round again. */
    const int glint = (int)fmodf(time * 18.0f + (float)((ax * 5 + ay * 3) % 40), (float)(steps + 14));
    for (int pass = 0; pass < 3; pass++) {
        for (int s = 0; s <= steps; s++) {
            const float t = (float)s / (float)steps;
            const int x = to_pixel((float)ax + (float)(bx - ax) * t);
            const int y = to_pixel((float)ay + (float)(by - ay) * t);
            if (s <= lit) {
                if (pass == 0) {
                    menu_fill(renderer, x - 1, y, 3, 2, ROAD_EDGE, 255);
                } else if (pass == 1) {
                    menu_fill(renderer, x - 1, y - 1, 3, 2, ROAD_SAND, 255);
                } else if (s % 4 == 1) {
                    menu_fill(renderer, x, y - 1, 1, 1, ROAD_LIGHT, 255);
                } else if (s % 11 == 5) {
                    menu_fill(renderer, x + ((s / 11) % 2 == 0 ? 1 : -1), y, 1, 1, ROAD_PEBBLE, 255);
                }
                if (pass == 2 && shown >= 1.0f && glint - s >= 0 && glint - s < 4) {
                    menu_fill(renderer, x - 1, y - 1, 3, 1, 0xffffff, 235 - 60 * (glint - s));
                }
            } else if (pass == 2 && !open && s % 7 == 3) {
                menu_fill(renderer, x, y, 1, 1, ROAD_CLOSED, 255);
            }
        }
    }
}

/* ---- What is drawn back to front ---------------------------------------------------------------- */

typedef enum DrawKind {
    DRAW_PROP,
    DRAW_NODE,
    DRAW_BERNIE
} DrawKind;

typedef struct Drawable {
    int key;                    /* the screen row it stands on: lower ones are nearer */
    DrawKind kind;
    int index;
} Drawable;

static int by_key(const void *a, const void *b)
{
    const Drawable *da = a;
    const Drawable *db = b;
    if (da->key != db->key) {
        return da->key - db->key;
    }
    return (int)da->kind - (int)db->kind;
}

/* A thin column of vapour rising from (x, y): a chimney, a hot spring. */
static void draw_vapour(SDL_Renderer *renderer, int x, int y, float time, uint32_t seed)
{
    for (int i = 0; i < 4; i++) {
        const float age = fmodf(time * 0.7f + (float)i * 0.25f + (float)(seed & 7u) * 0.1f, 1.0f);
        const int py = y - (int)(age * 16.0f);
        const int px = x + (int)(sinf(age * 5.0f + (float)i + (float)seed) * 2.0f);
        const int size = age < 0.35f ? 2 : 3;
        menu_fill(renderer, px, py, size, size - 1, 0xf6faff, (int)(190.0f * (1.0f - age)));
    }
}

static void draw_shadow(SDL_Renderer *renderer, int x, int y, int w)
{
    menu_fill(renderer, x - w / 2 + 1, y - 1, w - 2, 1, 0x4a62a8, 70);
    menu_fill(renderer, x - w / 2, y, w, 1, 0x4a62a8, 90);
    menu_fill(renderer, x - w / 2 + 2, y + 1, w - 4, 1, 0x4a62a8, 60);
}

/* Fairy lights on a pine: three bulbs that take turns to glow, in red, gold and ice blue. */
static void draw_pine_lights(SDL_Renderer *renderer, int x, int y, int height, float time, uint32_t seed)
{
    static const uint32_t k_bulb[3] = { 0xff5a4c, 0xffe27a, 0x7fd8ff };
    for (int i = 0; i < 3; i++) {
        const float lit = fmodf(time * 0.8f + (float)i / 3.0f + (float)(seed % 5) * 0.2f, 1.0f);
        const int alpha = lit < 0.5f ? 255 : 70;
        if (alpha == 255) {
            soft_glow_draw(renderer, (SDL_Rect){ x + 1 - i, y - height + 4 + 3 * i, 1, 1 }, 3, k_bulb[i], SOFT_GLOW_PEAK);
        }
        menu_fill(renderer, x + 1 - i, y - height + 4 + 3 * i, 1, 1, k_bulb[i], alpha);
    }
}

static void draw_scenery(SDL_Renderer *renderer, const SpriteSheet *sheet, const WorldMapArt *art,
                         const WorldMap *map, int index, float time)
{
    const MapPlacement *place = &art->scenery[index];
    const int x = map->offset_x + place->x;
    const int w = art->props[place->prop].w - 2;
    if (place->prop == MAP_PROP_CLOUD) {
        /* A cloud drifts a little and throws its shadow on the water or snow far below. */
        const int drift = (int)(sinf(time * 0.35f + (float)place->x) * 5.0f);
        draw_shadow(renderer, x + drift, place->y + 18, w - 2);
        draw_prop(renderer, art, place->prop, x + drift, place->y);
        return;
    }
    if (place->prop != MAP_PROP_SPRING) {
        draw_shadow(renderer, x, place->y, w);
    }
    /* The wreck is afloat: it rocks on the swell. */
    const int bob = place->prop == MAP_PROP_WRECK ? (int)lroundf(sinf(time * 1.7f)) : 0;
    draw_prop(renderer, art, place->prop, x, place->y + bob);
    draw_window_glows(renderer, art, place->prop, x, place->y + bob);
    if (place->prop == MAP_PROP_PINE_SMALL || place->prop == MAP_PROP_PINE_LARGE) {
        draw_pine_lights(renderer, x, place->y, art->props[place->prop].h - 2, time, (uint32_t)place->x);
    } else if (place->prop == MAP_PROP_HOUSE) {
        draw_vapour(renderer, x + 3, place->y - 11, time, 2u);              /* a chimney */
    } else if (place->prop == MAP_PROP_CAVE) {
        /* Embers glow in the cave's mouth: Ember Caverns. */
        const float flicker = 0.5f + 0.5f * sinf(time * 7.0f + sinf(time * 2.3f) * 2.0f);
        lighting_glow(renderer, &sheet->lighting, GLOW_EMBER, x, place->y - 4, 90 + (int)(100.0f * flicker));
    } else if (place->prop == MAP_PROP_WORKSHOP) {
        draw_vapour(renderer, x + 5, place->y - 17, time, 3u);
    } else if (place->prop == MAP_PROP_SPRING) {
        draw_vapour(renderer, x - 3, place->y - 4, time, 1u);
        draw_vapour(renderer, x + 4, place->y - 3, time, 5u);
    }
}

/* ---- Stages ------------------------------------------------------------------------------------ */

static void draw_node(SDL_Renderer *renderer, const SpriteSheet *sheet, const WorldMapArt *art,
                      const WorldMap *map, int node, float time)
{
    const MapNode *at = &map->def->nodes[node];
    if (at->stage == MAP_NO_STAGE) {
        return;                                     /* a bend: only the road turns */
    }
    const Vec2 feet = worldmap_node_feet(map, node);
    const int x = to_pixel(feet.x);
    const int y = to_pixel(feet.y);
    const Stage *stage = stage_at(&map->stages, at->stage);
    const bool open = map->open[node];
    const bool cleared = progress_cleared(&map->progress, at->stage);
    const bool soon = stage != NULL && stage->coming_soon;
    const bool here = worldmap_focus_node(map) == node;

    /* A node still to be opened is not there until its road has been drawn to it. */
    if (open && worldmap_reveal(map, node) < 1.0f) {
        return;
    }
    if (here && open && !cleared && !soon) {
        const float breathe = 0.5f + 0.5f * sinf(time * 4.0f);
        lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, x, y, 80 + (int)(70.0f * breathe));
    }
    MapProp dot = MAP_PROP_DOT_LOCKED;
    if (open) {
        dot = cleared ? MAP_PROP_DOT_GREEN : (soon ? MAP_PROP_DOT_GREY : MAP_PROP_DOT_GOLD);
    }
    const MapPropRect *r = &art->props[dot];
    const SDL_Rect src = { r->x, r->y, r->w, r->h };
    const SDL_Rect dst = { x - MAP_DOT_CX, y - MAP_DOT_CY, r->w, r->h };
    SDL_RenderCopy(renderer, art->atlas, &src, &dst);

    const MapMarkerState marker = { open, cleared, soon, here };
    draw_map_marker(renderer, x, y, marker, time);
}

/* ---- Bernie ------------------------------------------------------------------------------------- */

static MiniFrame mini_frame(const WorldMap *map, bool *flip)
{
    const Player *player = &map->world.player;
    *flip = false;
    if (map->hop_ticks > 0) {
        return player->on_ground ? MINI_FRONT_IDLE : MINI_CHEER;
    }
    if (worldmap_standing(map)) {
        return MINI_FRONT_IDLE;
    }
    const int stride = (int)(player->walk_distance / 9.0f);
    switch (worldmap_heading(map)) {
    case MAP_DIR_LEFT:
        *flip = true;
        return (MiniFrame)(MINI_SIDE_STEP_0 + (stride & 3));
    case MAP_DIR_RIGHT:
        return (MiniFrame)(MINI_SIDE_STEP_0 + (stride & 3));
    case MAP_DIR_UP:
        return (stride & 1) == 0 ? MINI_BACK_STEP_A : MINI_BACK_STEP_B;
    case MAP_DIR_DOWN:
    default:
        return (stride & 1) == 0 ? MINI_FRONT_STEP_A : MINI_FRONT_STEP_B;
    }
}

static void draw_bernie(SDL_Renderer *renderer, const WorldMapArt *art, const WorldMap *map, float time)
{
    const Vec2 ground = worldmap_bernie_feet(map);
    const Body *body = &map->world.player.body;
    bool flip;
    const MiniFrame frame = mini_frame(map, &flip);
    const int x = to_pixel(ground.x);
    /* He bobs a pixel with each step. */
    const int stride = (int)(map->world.player.walk_distance / 9.0f);
    const int bob = !worldmap_standing(map) && map->hop_ticks == 0 && (stride & 1) != 0 ? 1 : 0;
    const int feet_y = to_pixel(body->pos.y + body->size.y) - bob;

    draw_map_dust(renderer, x, to_pixel(ground.y), worldmap_heading(map), !worldmap_standing(map) && map->hop_ticks == 0, time);
    draw_shadow(renderer, x, to_pixel(ground.y) + 1, 8);
    const SDL_Rect src = art->mini[frame];
    const SDL_Rect dst = { x - src.w / 2, feet_y + 1 - src.h, src.w, src.h };
    SDL_RenderCopyEx(renderer, art->bernie, &src, &dst, 0.0, NULL,
                     flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

/* ---- The frame ------------------------------------------------------------------------------------ */

void render_worldmap(SDL_Renderer *renderer, const SpriteSheet *sheet,
                     const WorldMap *map, const Fx *fx, const WorldMapArt *art)
{
    const float time = fx->time;
    const WorldDef *def = map->def;

    const SDL_Rect whole = { 0, 0, art->view_w, SCREEN_H };
    SDL_RenderCopy(renderer, art->land, NULL, &whole);
    draw_map_aurora(renderer, art->aurora, art->view_w, time);
    draw_map_waves(renderer, art->sparkles, time);
    draw_map_lanterns(renderer, art->view_w, map->offset_x, MAP_BOARD_W, time);
    draw_map_cloud_shadows(renderer, art->view_w, time);
    draw_map_sea_life(renderer, art->sea_spots, time);
    draw_map_skaters(renderer, map->offset_x, time);

    /* Roads under everything on them. */
    for (int i = 0; i < def->path_count; i++) {
        const MapPath *path = &def->paths[i];
        const Vec2 a = worldmap_node_feet(map, path->a);
        const Vec2 b = worldmap_node_feet(map, path->b);
        const bool open = world_path_open(def, &map->progress, map->open, path->a, path->b);
        const float shown_a = worldmap_reveal(map, path->a);
        const float shown_b = worldmap_reveal(map, path->b);
        if (!open) {
            draw_road(renderer, to_pixel(a.x), to_pixel(a.y), to_pixel(b.x), to_pixel(b.y),
                      false, 0.0f, time);
        } else if (shown_b < 1.0f) {
            draw_road(renderer, to_pixel(a.x), to_pixel(a.y), to_pixel(b.x), to_pixel(b.y),
                      true, shown_b, time);                     /* growing towards b */
        } else if (shown_a < 1.0f) {
            draw_road(renderer, to_pixel(b.x), to_pixel(b.y), to_pixel(a.x), to_pixel(a.y),
                      true, shown_a, time);                     /* ...or towards a */
        } else {
            draw_road(renderer, to_pixel(a.x), to_pixel(a.y), to_pixel(b.x), to_pixel(b.y),
                      true, 1.0f, time);
            if (i % 2 == 0) {
                draw_map_walker(renderer, to_pixel(a.x), to_pixel(a.y), to_pixel(b.x), to_pixel(b.y), time, (uint32_t)(i / 2));
            }
        }
    }

    /* Everything that stands on the island, the further up the screen the further back. */
    Drawable items[MAP_SCENERY_MAX + MAP_MAX_NODES + 1];
    int count = 0;
    for (int i = 0; i < art->scenery_count; i++) {
        items[count++] = (Drawable){ art->scenery[i].y, DRAW_PROP, i };
    }
    for (int i = 0; i < def->node_count; i++) {
        items[count++] = (Drawable){ def->nodes[i].y + 6, DRAW_NODE, i };
    }
    items[count++] = (Drawable){ to_pixel(worldmap_bernie_feet(map).y) + 7, DRAW_BERNIE, 0 };
    qsort(items, (size_t)count, sizeof items[0], by_key);
    for (int i = 0; i < count; i++) {
        switch (items[i].kind) {
        case DRAW_PROP:
            draw_scenery(renderer, sheet, art, map, items[i].index, time);
            break;
        case DRAW_NODE:
            draw_node(renderer, sheet, art, map, items[i].index, time);
            break;
        case DRAW_BERNIE:
        default:
            draw_bernie(renderer, art, map, time);
            break;
        }
    }

    draw_map_glints(renderer, art->props, art->scenery, art->scenery_count, map->offset_x, time);

    /* The arrow over the stage he stands on, above everything that stands on the island. */
    const int here = worldmap_focus_node(map);
    const MapNode *focus = &def->nodes[here];
    const Stage *focus_stage = stage_at(&map->stages, focus->stage);
    if (map->open[here] && focus_stage != NULL && !focus_stage->coming_soon && worldmap_standing(map)) {
        const Vec2 feet = worldmap_node_feet(map, here);
        draw_map_pointer(renderer, to_pixel(feet.x), to_pixel(feet.y), time);
    }
    /* A pillar of light over every stage still to play, but the one he stands on (it has the arrow). */
    for (int i = 0; i < def->node_count; i++) {
        const Stage *stage = stage_at(&map->stages, def->nodes[i].stage);
        const bool to_play = stage != NULL && map->open[i] && !stage->coming_soon &&
                             !progress_cleared(&map->progress, def->nodes[i].stage) && worldmap_reveal(map, i) >= 1.0f;
        if (to_play && !(i == here && worldmap_standing(map))) {
            const Vec2 feet = worldmap_node_feet(map, i);
            draw_map_beacon(renderer, to_pixel(feet.x), to_pixel(feet.y), time);
        }
    }
    draw_map_gusts(renderer, art->view_w, time);
    draw_map_birds(renderer, art->view_w, time);
    draw_map_balloon(renderer, art->view_w, time);
    draw_map_comet(renderer, art->view_w, time);

    draw_particles(renderer, sheet, fx, 0);
    draw_snowfall(renderer, fx, 0, SNOW_IN_FRONT);

    draw_money(renderer, sheet, fx, map->view_w);       /* the money he has, as in a stage */
    draw_map_tally(renderer, map, time);
    draw_map_banner(renderer, map->def->name, map->view_w, time);
    draw_map_caption(renderer, map, time);
    render_fade(renderer, map->view_w, worldmap_fade(map));
}
