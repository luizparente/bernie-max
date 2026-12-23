/*
 * test_draw.c - The drawing code's rarer states, drawn for real and compared.
 *
 * Each case builds the state (a coin about to vanish, a burst snowball, a brick that broke, a
 * map walked in every direction...) draws it on SDL's dummy renderer next to the state without
 * it, and checks that the frame is not the same. Also the art that is wrong on purpose and the
 * screens that cannot be built (a texture that will not be made).
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "items/coins.h"
#include "platform/platform.h"
#include "presentation/fx.h"
#include "render/backdrop.h"
#include "render/draw_biplane.h"
#include "render/draw_coins.h"
#include "render/draw_debris.h"
#include "render/draw_money.h"
#include "render/draw_plane_trim.h"
#include "render/draw_propeller.h"
#include "render/draw_projectiles.h"
#include "render/draw_transition.h"
#include "render/draw_trees.h"
#include "render/lighting.h"
#include "render/map_bernie.h"
#include "render/map_props.h"
#include "render/map_scenery.h"
#include "render/paint.h"
#include "render/render_menu.h"
#include "render/render_worldmap.h"
#include "render/sprite_art.h"
#include "render/sprite_biplane.h"
#include "render/sprites.h"
#include "render/text.h"
#include "sdl_check.h"
#include "sdl_harness.h"
#include "ui/menu.h"
#include "ui/worldmap.h"
#include "world/game.h"
#include "world/plane.h"
#include "world/progress.h"
#include "world/stage.h"
#include "world/worlds.h"

typedef struct Rig {
    Platform platform;
    SpriteSheet sheet;
    Game game;
    Fx fx;
    bool open;
} Rig;

static bool rig_open(Rig *rig)
{
    memset(rig, 0, sizeof *rig);
    fault_reset();
    script_set(NULL, 0, 0);
    if (!platform_init(&rig->platform)) {
        return false;
    }
    const int view_w = rig->platform.view.width;
    const LevelParams params = level_params_for_difficulty(0.5f);
    if (!sprites_create(&rig->sheet, rig->platform.renderer, view_w)) {
        platform_shutdown(&rig->platform);
        return false;
    }
    if (!game_init(&rig->game, view_w, 5, &params)) {
        sprites_destroy(&rig->sheet);
        platform_shutdown(&rig->platform);
        return false;
    }
    fx_init(&rig->fx, view_w, 5);
    rig->open = true;
    return true;
}

static void rig_close(Rig *rig)
{
    game_free(&rig->game);
    sprites_destroy(&rig->sheet);
    platform_shutdown(&rig->platform);
    rig->open = false;
}

/* A hash of everything on the screen. */
static uint32_t screen_hash(SDL_Renderer *renderer)
{
    int w = 0;
    int h = 0;
    SDL_GetRendererOutputSize(renderer, &w, &h);
    Uint32 *pixels = malloc((size_t)w * (size_t)h * sizeof *pixels);
    if (pixels == NULL) {
        return 0;
    }
    SDL_RenderReadPixels(renderer, NULL, SDL_PIXELFORMAT_ARGB8888, pixels, w * 4);
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < (size_t)w * (size_t)h; i++) {
        hash = (hash ^ pixels[i]) * 16777619u;
    }
    free(pixels);
    return hash;
}

static void blank(SDL_Renderer *renderer)
{
    SDL_SetRenderDrawColor(renderer, 24, 30, 60, 255);
    SDL_RenderClear(renderer);
}

/* ---- Things drawn over the level ----------------------------------------------------------------- */

static void test_the_money_counter_glints(Rig *rig)
{
    SDL_Renderer *r = rig->platform.renderer;
    const int view_w = rig->platform.view.width;
    rig->fx.money_pop = 0.0f;
    blank(r);
    draw_money(r, &rig->sheet, &rig->fx, view_w);
    const uint32_t calm = screen_hash(r);
    rig->fx.money_pop = 0.4f;                       /* a coin has just landed: flash and glints */
    blank(r);
    draw_money(r, &rig->sheet, &rig->fx, view_w);
    CHECK(screen_hash(r) != calm);
    rig->fx.money_pop = 0.0f;
}

static Coin *free_coin(Rig *rig)
{
    memset(&rig->game.coins, 0, sizeof rig->game.coins);
    Coin *coin = &rig->game.coins.items[0];
    coin->active = true;
    coin->body.size = (Vec2){ COIN_SIZE, COIN_SIZE };
    coin->body.pos = (Vec2){ rig->game.player.body.pos.x + 20.0f,
                             rig->game.player.body.pos.y + 4.0f };
    return coin;
}

static void test_coins_that_are_off_screen_or_blinking(Rig *rig)
{
    SDL_Renderer *r = rig->platform.renderer;
    const int view_w = rig->platform.view.width;
    memset(&rig->game.coins, 0, sizeof rig->game.coins);
    blank(r);
    draw_coins(r, &rig->sheet, &rig->game, &rig->fx, 0, view_w);
    const uint32_t none = screen_hash(r);

    Coin *coin = free_coin(rig);
    blank(r);
    draw_coins(r, &rig->sheet, &rig->game, &rig->fx, 0, view_w);
    CHECK(screen_hash(r) != none);                  /* on screen: it is there */

    coin->body.pos.x = -300.0f;                     /* far off to the left: not drawn at all */
    blank(r);
    draw_coins(r, &rig->sheet, &rig->game, &rig->fx, 0, view_w);
    CHECK(screen_hash(r) == none);

    coin = free_coin(rig);                          /* blinking: off for half of each blink */
    bool found_off = false;
    for (int i = 0; i < 400 && !found_off; i++) {
        coin->age = COIN_STAY_TIME + 0.01f * (float)i;
        found_off = !coin_is_shown(coin);
    }
    CHECK(found_off);
    blank(r);
    draw_coins(r, &rig->sheet, &rig->game, &rig->fx, 0, view_w);
    const uint32_t off = screen_hash(r);
    coin->age = 0.0f;
    blank(r);
    draw_coins(r, &rig->sheet, &rig->game, &rig->fx, 0, view_w);
    CHECK(screen_hash(r) != off);                   /* on: the coin, and not just its shadow */
    memset(&rig->game.coins, 0, sizeof rig->game.coins);
}

static void test_broken_bricks_and_earth_fly_apart(Rig *rig)
{
    SDL_Renderer *r = rig->platform.renderer;
    DebrisPool pool;
    memset(&pool, 0, sizeof pool);
    blank(r);
    draw_debris(r, &rig->sheet, &pool, &rig->fx, 0, LEVEL_THEME_FOREST);
    const uint32_t none = screen_hash(r);
    const TileType kinds[] = { TILE_BRICK, TILE_GROUND };
    for (int i = 0; i < COUNT(kinds); i++) {
        memset(&pool, 0, sizeof pool);
        pool.items[0].active = true;
        pool.items[0].source = DEBRIS_FROM_TILE;
        pool.items[0].tile = kinds[i];
        pool.items[0].pos = (Vec2){ 80.0f, 60.0f };
        blank(r);
        draw_debris(r, &rig->sheet, &pool, &rig->fx, 0, LEVEL_THEME_FOREST);
        CHECK(screen_hash(r) != none);
    }
}

static void test_snowballs_bursting(Rig *rig)
{
    SDL_Renderer *r = rig->platform.renderer;
    ProjectilePool pool;
    memset(&pool, 0, sizeof pool);
    blank(r);
    draw_projectiles(r, &rig->sheet, &pool, 0);
    const uint32_t none = screen_hash(r);
    const ProjectileKind kinds[] = { PROJECTILE_SNOWBALL, PROJECTILE_FOE_BALL };
    const float timers[] = { 0.0f, SNOWBALL_BURST_TIME * 0.9f };       /* first and second half */
    uint32_t seen[4];
    int n = 0;
    for (int k = 0; k < COUNT(kinds); k++) {
        for (int t = 0; t < COUNT(timers); t++) {
            memset(&pool, 0, sizeof pool);
            pool.items[0].state = PROJECTILE_BURST;
            pool.items[0].kind = kinds[k];
            pool.items[0].timer = timers[t];
            pool.items[0].body.size = (Vec2){ 6.0f, 6.0f };
            pool.items[0].body.pos = (Vec2){ 90.0f, 70.0f };
            blank(r);
            draw_projectiles(r, &rig->sheet, &pool, 0);
            seen[n] = screen_hash(r);
            CHECK(seen[n] != none);
            n++;
        }
    }
    CHECK(seen[0] != seen[1] && seen[2] != seen[3]);    /* the two puffs differ */
}

static void test_a_tree_that_stands_in_the_air(Rig *rig)
{
    SDL_Renderer *r = rig->platform.renderer;
    const int view_w = rig->platform.view.width;
    TreeField trees;
    memset(&trees, 0, sizeof trees);
    blank(r);
    draw_trees(r, &rig->sheet, &rig->game.map, &trees, 0, view_w, false, LEVEL_THEME_FOREST);
    const uint32_t none = screen_hash(r);
    trees.items[0] = (Tree){ true, { 100.0f, 3.0f * TILE_SIZE }, 1, 0, false, true };
    blank(r);
    draw_trees(r, &rig->sheet, &rig->game.map, &trees, 0, view_w, true, LEVEL_THEME_FOREST);
    CHECK(screen_hash(r) != none);                       /* drawn in front, with no snow to plant it in */
}

static void test_light_and_text_given_nothing_to_draw(Rig *rig)
{
    SDL_Renderer *r = rig->platform.renderer;
    blank(r);
    const uint32_t none = screen_hash(r);
    lighting_glow(r, &rig->sheet.lighting, GLOW_GOLD, 100, 100, 0);
    const TextStyle style = text_style_plain(0x000000, 0xffffff, 0xffffff);
    text_draw_glyph(r, '\x01', 50, 50, 1.0f, &style);    /* a character the font lacks */
    TextStyle clear = style;
    clear.alpha = 0;
    text_draw_glyph(r, 'A', 50, 50, 1.0f, &clear);      /* wholly transparent */
    CHECK(screen_hash(r) == none);
    text_draw_glyph(r, 'A', 50, 50, 1.0f, &style);
    CHECK(screen_hash(r) != none);

    SDL_Surface *s = paint_surface(4, 4);
    CHECK(s != NULL);
    if (s != NULL) {
        uint32_t rgb = 0;
        int alpha = 0;
        paint_put(s, -1, 0, 0xffffff, 255);             /* outside: nothing */
        paint_put(s, 0, 9, 0xffffff, 255);
        CHECK(!paint_get(s, 4, 0, &rgb, &alpha));
        paint_put(s, 1, 1, 0x102030, 255);
        CHECK(paint_get(s, 1, 1, &rgb, &alpha) && rgb == 0x102030 && alpha == 255);
        SDL_FreeSurface(s);
    }
}

/* ---- The start menu ------------------------------------------------------------------------------ */

static void test_the_menu_before_the_title_has_dropped(Rig *rig)
{
    SDL_Renderer *r = rig->platform.renderer;
    const int view_w = rig->platform.view.width;
    Menu menu;
    MenuArt art;
    CHECK(menu_init(&menu, view_w, 3));
    CHECK(menu_art_create(&art, r, view_w));
    Fx fx;
    fx_init(&fx, view_w, 3);
    render_menu(r, &rig->sheet, &menu, &fx, &art);       /* tick 0: no letter has been let go */
    const uint32_t first = screen_hash(r);
    const Input idle = { 0, 0, 0 };
    for (int i = 0; i < 90; i++) {
        menu_update(&menu, &idle, false);
        fx_update(&fx, &menu.world);
    }
    render_menu(r, &rig->sheet, &menu, &fx, &art);
    CHECK(screen_hash(r) != first);
    menu_art_destroy(&art);
    menu_free(&menu);
}

/* The black pixels of a surface (the fade is checked on a picture of its own size, where nothing scales it). */
static int black_in(const SDL_Surface *surface)
{
    int count = 0;
    for (int y = 0; y < surface->h; y++) {
        const Uint32 *row = (const Uint32 *)((const Uint8 *)surface->pixels + (size_t)y * (size_t)surface->pitch);
        for (int x = 0; x < surface->w; x++) {
            count += (row[x] & 0xffffffu) == 0;
        }
    }
    return count;
}

static void test_the_fade_between_rooms_thickens_in_steps_to_black(void)
{
    const int view_w = 480;
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, view_w, SCREEN_H, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_Renderer *r = surface != NULL ? SDL_CreateSoftwareRenderer(surface) : NULL;
    CHECK(r != NULL);
    if (r == NULL) {
        SDL_FreeSurface(surface);
        return;
    }
    const int all = view_w * SCREEN_H;
    int last = 0;
    for (int step = 0; step <= TRANSITION_STEPS; step++) {
        blank(r);
        draw_transition(r, view_w, (float)step / (float)TRANSITION_STEPS);
        const int black = black_in(surface);
        CHECK(black == (step == 0 ? 0 : (step == TRANSITION_STEPS ? all : step * 2 * (all / 16))));    /* 2/16, 4/16, ... of the pixels */
        CHECK(step == 0 || black > last);
        last = black;
    }
    blank(r);
    draw_transition(r, view_w, 7.0f);               /* more than dark is dark */
    CHECK(black_in(surface) == all);
    blank(r);
    draw_transition(r, view_w, -1.0f);              /* less than clear is clear */
    CHECK(black_in(surface) == 0);
    SDL_DestroyRenderer(r);
    SDL_FreeSurface(surface);
}

/* ---- The propeller turns with the plane ---- */

/* Draws the propeller (hub at 100, 100) on a blank 200 x 200 software surface and says how far its top leans from its bottom, as a share of its height: positive when
 * the top is to the right of the bottom. What it painted is whatever is not the blank colour; 0 when it painted nothing. */
static double propeller_lean(float time, int step)
{
    enum { SIZE = 200 };
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, SIZE, SIZE, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_Renderer *r = surface != NULL ? SDL_CreateSoftwareRenderer(surface) : NULL;
    double lean = 0.0;
    if (r != NULL) {
        SDL_SetRenderDrawColor(r, 24, 30, 60, 255);
        SDL_RenderClear(r);
        const Uint32 background = ((Uint32 *)surface->pixels)[0];
        draw_propeller(r, 100, 100, time, step);
        const Uint32 *pixels = surface->pixels;
        double sum_y = 0.0;
        int count = 0;
        int top = SIZE;
        int bottom = 0;
        for (int y = 0; y < SIZE; y++) {
            for (int x = 0; x < SIZE; x++) {
                if (pixels[y * SIZE + x] != background) {
                    sum_y += (double)y;
                    count++;
                    top = y < top ? y : top;
                    bottom = y > bottom ? y : bottom;
                }
            }
        }
        const double middle = count > 0 ? sum_y / (double)count : 0.0;
        double upper_x = 0.0;
        double lower_x = 0.0;
        int upper = 0;
        int lower = 0;
        for (int y = 0; y < SIZE; y++) {
            for (int x = 0; x < SIZE; x++) {
                if (pixels[y * SIZE + x] != background) {
                    if ((double)y < middle) {
                        upper_x += (double)x;
                        upper++;
                    } else {
                        lower_x += (double)x;
                        lower++;
                    }
                }
            }
        }
        if (upper > 0 && lower > 0 && bottom > top) {
            lean = (upper_x / (double)upper - lower_x / (double)lower) / (double)(bottom - top);
        }
        SDL_DestroyRenderer(r);
    }
    if (surface != NULL) {
        SDL_FreeSurface(surface);
    }
    return lean;
}

static void test_the_propeller_leans_with_the_planes_nose(void)
{
    for (int i = 0; i < 3; i++) {
        const float time = 0.37f + 0.11f * (float)i;                        /* (the blade swings: at any moment of it) */
        const double level = propeller_lean(time, 0);
        const double up = propeller_lean(time, PLANE_PITCH_STEPS);
        const double down = propeller_lean(time, -PLANE_PITCH_STEPS);
        CHECK(fabs(level) < 0.05);                          /* level: the disc stands straight up... */
        CHECK(up < -0.07);                                  /* nose up: its top leans back, towards the tail... */
        CHECK(down > 0.07);                                 /* ...nose down: its top leans forward */
        CHECK(fabs(up + down) < 0.05);                      /* and the two are mirror images */
    }
    CHECK(propeller_blade_reach(0.0f) == (float)PROPELLER_REACH);
    float least = (float)PROPELLER_REACH;
    for (int i = 0; i < 100; i++) {
        const float reach = propeller_blade_reach((float)i * 0.01f);
        CHECK(reach >= 0.0f && reach <= (float)PROPELLER_REACH);
        least = reach < least ? reach : least;
    }
    CHECK(least < 3.0f);                                    /* the crisp blade swings through the blur: it shortens and grows */
}

/* ---- The wheel hub and the cowl gleam, shared by both planes ---- */

/* A hash of what draw_plane_trim paints on a blank 200 x 200 software surface (0 when the surface could not be made). */
static uint32_t plane_trim_hash(int step, float time, float wheel_turns)
{
    enum { SIZE = 200 };
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, SIZE, SIZE, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_Renderer *r = surface != NULL ? SDL_CreateSoftwareRenderer(surface) : NULL;
    uint32_t hash = 0;
    if (r != NULL) {
        SDL_SetRenderDrawColor(r, 24, 30, 60, 255);
        SDL_RenderClear(r);
        draw_plane_trim(r, step, 100, 100, time, wheel_turns);
        hash = 2166136261u;
        for (int i = 0; i < SIZE * SIZE; i++) {
            hash = (hash ^ ((const Uint32 *)surface->pixels)[i]) * 16777619u;
        }
        SDL_DestroyRenderer(r);
    }
    if (surface != NULL) {
        SDL_FreeSurface(surface);
    }
    return hash;
}

static void test_the_wheel_and_cowl_trim_is_shared(void)
{
    /* The parked plane's middle (tuning.h, which the smoke uses) is where draw_biplane puts the sprite: the tail tip a few px behind the goal line, the tyres on the ice. */
    CHECK(PLANE_PARKED_MIDDLE_DX == (float)(-BIPLANE_TAIL_BEHIND_PX) - BIPLANE_TAIL_DX);
    CHECK(PLANE_PARKED_MIDDLE_DY == -ceilf(BIPLANE_WHEEL_BOTTOM_DY));
    CHECK(plane_trim_hash(0, 0.2f, 0.0f) != 0);
    CHECK(plane_trim_hash(0, 0.2f, 0.0f) == plane_trim_hash(0, 0.2f, 0.0f));         /* deterministic */
    CHECK(plane_trim_hash(0, 0.2f, 0.0f) != plane_trim_hash(0, 1.0f, 0.0f));         /* the gleam slides over the cowl in its sweep, and is gone after */
    CHECK(plane_trim_hash(0, 1.0f, 0.0f) != plane_trim_hash(0, 1.0f, 0.25f));        /* a quarter turn of the wheel moves its dots */
    CHECK(plane_trim_hash(0, 1.0f, 0.0f) == plane_trim_hash(0, 1.7f, 0.0f));         /* outside the sweep, time alone changes nothing */
    CHECK(plane_trim_hash(PLANE_PITCH_STEPS, 0.2f, 0.0f) != plane_trim_hash(0, 0.2f, 0.0f));   /* it rides the tilt */
}

void test_draw_states(void)
{
    Rig rig;
    CHECK(rig_open(&rig));
    if (!rig.open) {
        return;
    }
    test_the_money_counter_glints(&rig);
    test_coins_that_are_off_screen_or_blinking(&rig);
    test_broken_bricks_and_earth_fly_apart(&rig);
    test_snowballs_bursting(&rig);
    test_a_tree_that_stands_in_the_air(&rig);
    test_light_and_text_given_nothing_to_draw(&rig);
    test_the_menu_before_the_title_has_dropped(&rig);
    test_the_fade_between_rooms_thickens_in_steps_to_black();
    test_the_propeller_leans_with_the_planes_nose();
    test_the_wheel_and_cowl_trim_is_shared();
    rig_close(&rig);
}

/* ---- Art that is wrong --------------------------------------------------------------------------- */

void test_the_art_that_is_wrong(void)
{
    SDL_Surface *s = paint_surface(40, 40);
    CHECK(s != NULL);
    if (s == NULL) {
        return;
    }
    uint32_t rgb = 0;
    CHECK(palette_lookup('K', &rgb) && rgb == 0x1b1018);
    CHECK(!palette_lookup('~', &rgb));

    static const char *const ragged_lines[] = { "KK", "K" };
    static const Bitmap ragged = { 2, ragged_lines };
    static const char *const strange_lines[] = { "K~~~~~~~~~~~" };      /* MINI_W wide, with a glyph no palette has */
    static const Bitmap strange = { 1, strange_lines };
    static const char *const fine_lines[] = { "KK", ".K" };
    static const Bitmap fine = { 2, fine_lines };
    CHECK(!sprites_blit_bitmap(s, &ragged, 0, 0, false));
    CHECK(!sprites_blit_bitmap(s, &strange, 0, 0, false));
    CHECK(sprites_blit_bitmap(s, &fine, 0, 0, true));

    const SDL_Rect rect = { 0, 0, 8, 8 };
    SpriteDef none = { 8, 8, 0, { { NULL, 0, 0, false } }, NULL, 0 };
    SpriteDef bad = { 8, 8, 1, { { &ragged, 0, 0, false } }, NULL, 0 };
    SpriteDef good = { 8, 8, 1, { { &fine, 0, 0, false } }, NULL, 0 };
    CHECK(!sprites_paint_def(s, rect, SPRITE_SNOWBALL, &none));
    CHECK(!sprites_paint_def(s, rect, SPRITE_SNOWBALL, &bad));
    CHECK(sprites_paint_def(s, rect, SPRITE_SNOWBALL, &good));

    CHECK(!mini_bernie_paint(s, 0, 0, (MiniFrame)-1));
    CHECK(!mini_bernie_paint(s, 0, 0, MINI_FRAMES));
    CHECK(!mini_bernie_blit(s, 0, 0, &ragged));
    CHECK(!mini_bernie_blit(s, 0, 0, &strange));

    int x = 0;
    int y = 0;
    int heads = 0;
    int others = 0;
    for (int id = 0; id < SPRITE_COUNT; id++) {
        if (sprite_head_crown((SpriteId)id, &x, &y)) {
            heads++;
        } else {
            others++;
        }
    }
    CHECK(heads > 0 && others > 0);
    SpriteDef headless = { 8, 8, 0, { { NULL, 0, 0, false } }, NULL, 0 };
    CHECK(!sprite_def_head_crown(&headless, &x, &y));
    static SpriteDef nothing[SPRITE_COUNT];               /* every sprite undefined: no atlas */
    SDL_Rect atlas_rects[SPRITE_COUNT];
    CHECK(sprites_build_atlas(nothing, atlas_rects) == NULL);
    CHECK(!sprite_head_crown((SpriteId)-1, &x, &y));
    CHECK(!sprite_head_crown((SpriteId)(SPRITE_COUNT + 100), &x, &y));

    MapPropRect rects[MAP_PROP_COUNT];
    const int atlas_h = map_props_layout(rects);
    SDL_Surface *atlas = paint_surface(MAP_PROPS_ATLAS_W, atlas_h);
    CHECK(atlas != NULL);
    if (atlas != NULL) {
        rects[0].w = 500;                               /* a cell too big to outline: left alone */
        rects[0].h = 500;
        map_props_paint(atlas, rects);
        SDL_FreeSurface(atlas);
    }
    MapPlacement placed[MAP_SCENERY_MAX];
    const MapNode nodes[] = { { 0, 100, 100 } };
    const WorldDef other = { "elsewhere", "ELSEWHERE", nodes, 1, NULL, 0, 0, NULL, 0 };
    map_props_layout(rects);
    CHECK(map_scenery_for(&other, rects, placed) == 0);
    SDL_FreeSurface(s);
}

/* ---- Screens that cannot be built ------------------------------------------------------------------ */

typedef bool (*BuildFn)(SDL_Renderer *renderer, int view_w);

static bool build_menu_art(SDL_Renderer *renderer, int view_w)
{
    MenuArt art;
    const bool ok = menu_art_create(&art, renderer, view_w);
    if (ok) {
        menu_art_destroy(&art);
    }
    return ok;
}

static bool build_map_art(SDL_Renderer *renderer, int view_w)
{
    WorldMapArt art;
    const bool ok = worldmap_art_create(&art, renderer, world_get(0), view_w);
    if (ok) {
        worldmap_art_destroy(&art);
    }
    return ok;
}

static bool build_backdrop(SDL_Renderer *renderer, int view_w)
{
    Backdrop backdrop;
    const bool ok = backdrop_create(&backdrop, renderer, view_w);
    if (ok) {
        backdrop_destroy(&backdrop);
    }
    return ok;
}

static bool build_cave_backdrop(SDL_Renderer *renderer, int view_w)
{
    CaveBackdrop backdrop;
    const bool ok = backdrop_cave_create(&backdrop, renderer, view_w);
    if (ok) {
        backdrop_cave_destroy(&backdrop);
    }
    return ok;
}

static bool build_lake_backdrop(SDL_Renderer *renderer, int view_w)
{
    LakeBackdrop backdrop;
    const bool ok = backdrop_lake_create(&backdrop, renderer, view_w);
    if (ok) {
        backdrop_lake_destroy(&backdrop);
    }
    return ok;
}

static bool build_sky_backdrop(SDL_Renderer *renderer, int view_w)
{
    SkyBackdrop backdrop;
    const bool ok = backdrop_sky_create(&backdrop, renderer, view_w);
    if (ok) {
        backdrop_sky_destroy(&backdrop);
    }
    return ok;
}

static bool build_slide_backdrop(SDL_Renderer *renderer, int view_w)
{
    SlideBackdrop backdrop;
    const bool ok = backdrop_slide_create(&backdrop, renderer, view_w);
    if (ok) {
        backdrop_slide_destroy(&backdrop);
    }
    return ok;
}

static bool build_lighting(SDL_Renderer *renderer, int view_w)
{
    Lighting lighting;
    const bool ok = lighting_create(&lighting, renderer, view_w);
    if (ok) {
        lighting_destroy(&lighting);
    }
    return ok;
}

/* Fails each call of `fault`'s function in turn, in one build after another. */
static void fail_every_call(BuildFn build, SDL_Renderer *renderer, int view_w, Fault fault)
{
    fault_reset();
    CHECK(build(renderer, view_w));
    const long calls = fault_calls(fault);
    for (long nth = 0; nth < calls; nth++) {
        fault_reset();
        fault_arm(fault, nth);
        build(renderer, view_w);
    }
    fault_reset();
}

void test_the_screens_that_fail_to_build(void)
{
    Rig rig;
    CHECK(rig_open(&rig));
    if (!rig.open) {
        return;
    }
    SDL_Renderer *r = rig.platform.renderer;
    const int view_w = rig.platform.view.width;
    static const Fault faults[] = { FAULT_SURFACE, FAULT_TEXTURE_FROM_SURFACE, FAULT_CREATE_TEXTURE,
                                    FAULT_UPDATE_TEXTURE, FAULT_SDL_CALLOC, FAULT_MALLOC,
                                    FAULT_CALLOC, FAULT_MINI_PAINT };
    static const BuildFn builds[] = { build_menu_art, build_map_art, build_backdrop, build_cave_backdrop,
                                      build_lake_backdrop, build_sky_backdrop, build_slide_backdrop, build_lighting };
    for (int b = 0; b < COUNT(builds); b++) {
        for (int f = 0; f < COUNT(faults); f++) {
            fail_every_call(builds[b], r, view_w, faults[f]);
        }
    }
    CHECK(!build_backdrop(r, 10));                      /* a screen too narrow for the backdrop */
    CHECK(!build_cave_backdrop(r, 10));                 /* ...nor for the cave's */
    CHECK(!build_lake_backdrop(r, 10));                 /* ...nor for the lake's */
    CHECK(!build_sky_backdrop(r, 10));                  /* ...nor for the sky's */
    CHECK(!build_slide_backdrop(r, 10));                /* ...nor for the slide's */
    SpriteSheet sheet;
    CHECK(!sprites_create(&sheet, r, 10));
    rig_close(&rig);
}
