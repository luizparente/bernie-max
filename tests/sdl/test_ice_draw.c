/*
 * test_ice_draw.c - Two things the user asked for on 2026-12-18, painted: the splinters an icicle blows up into (render/draw_particles.c, PARTICLE_SHARD), and the ground that must show its
 * snow (or icing, or its iron strip) even where a block or a box stands on it (render/draw_tiles.c, every theme).
 */
#include <string.h>

#include "core/config.h"
#include "presentation/fx.h"
#include "presentation/fx_emit.h"
#include "render/draw_particles.h"
#include "render/draw_tiles.h"
#include "render/sprites.h"
#include "sdl_check.h"
#include "world/tilemap.h"

#define W 480
#define H 80
#define BACKGROUND 0x0e1636u

typedef struct Pad {
    SDL_Surface *surface;
    SDL_Renderer *renderer;
    SpriteSheet sheet;
    Fx fx;
} Pad;

static bool pad_open(Pad *p)
{
    memset(p, 0, sizeof *p);
    p->surface = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    p->renderer = p->surface != NULL ? SDL_CreateSoftwareRenderer(p->surface) : NULL;
    if (p->renderer == NULL || !sprites_create(&p->sheet, p->renderer, W)) {
        return false;
    }
    fx_init(&p->fx, W, 1);
    return true;
}

static void pad_close(Pad *p)
{
    sprites_destroy(&p->sheet);
    SDL_DestroyRenderer(p->renderer);
    SDL_FreeSurface(p->surface);
}

static void pad_clear(Pad *p)
{
    SDL_SetRenderDrawColor(p->renderer, 14, 22, 54, 255);
    SDL_RenderClear(p->renderer);
}

static Uint32 pixel(const Pad *p, int x, int y)
{
    return ((const Uint32 *)p->surface->pixels)[y * W + x] & 0xffffffu;
}

static void test_the_splinters_turn_over_fall_and_thin_away(void)
{
    Pad p;
    CHECK(pad_open(&p));
    for (int slot = 0; slot < 4; slot++) {                                       /* the slot is the splinter's own seed: every turn, chunk and splinter */
        fx_emit(&p.fx, PARTICLE_SHARD, TINT_ICE, (Vec2){ 20.0f + 24.0f * (float)slot, 40.0f }, (Vec2){ 0.0f, 0.0f }, 1.0f);
    }
    pad_clear(&p);
    draw_particles(p.renderer, &p.sheet, &p.fx, 0);
    for (int slot = 0; slot < 4; slot++) {
        int ink = 0;
        int outside = 0;
        const int cx = 20 + 24 * slot;
        for (int y = 0; y < H; y++) {
            for (int x = 0; x < W; x++) {
                if (pixel(&p, x, y) != BACKGROUND) {
                    const bool mine = x >= cx - 5 && x <= cx + 5 && y >= 35 && y <= 45;
                    ink += mine ? 1 : 0;
                    outside += !mine && x >= cx - 12 && x < cx + 12 ? 1 : 0;
                }
            }
        }
        CHECK(ink >= 6 && ink <= 48);                                             /* a splinter, not a speck and not a block */
        CHECK(outside == 0);
    }
    unsigned long first = 0;
    for (int y = 35; y <= 45; y++) {
        for (int x = 15; x <= 25; x++) {
            first = first * 31u + (unsigned long)pixel(&p, x, y);
        }
    }
    for (int i = 0; i < 4; i++) {                                                /* a moment later it has turned over: not the same picture */
        p.fx.particles[i].age = 0.2f;
    }
    pad_clear(&p);
    draw_particles(p.renderer, &p.sheet, &p.fx, 0);
    unsigned long later = 0;
    for (int y = 35; y <= 45; y++) {
        for (int x = 15; x <= 25; x++) {
            later = later * 31u + (unsigned long)pixel(&p, x, y);
        }
    }
    CHECK(later != first);

    for (int i = 0; i < 4; i++) {                                                /* in its last moments it is thinned away to nothing */
        p.fx.particles[i].age = 0.995f;
    }
    pad_clear(&p);
    draw_particles(p.renderer, &p.sheet, &p.fx, 0);
    int ink = 0;
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            ink += pixel(&p, x, y) != BACKGROUND ? 1 : 0;
        }
    }
    CHECK(ink == 0);
    pad_close(&p);
}

/* The 16 x 16 pixels of the tile (col, row) as a sum that changes with any pixel. */
static unsigned long tile_checksum(const Pad *p, int col, int row)
{
    unsigned long sum = 0;
    for (int y = 0; y < TILE_SIZE; y++) {
        for (int x = 0; x < TILE_SIZE; x++) {
            sum = sum * 31u + (unsigned long)pixel(p, col * TILE_SIZE + x, row * TILE_SIZE + y);
        }
    }
    return sum;
}

static void test_ground_shows_its_top_under_a_block_and_under_a_box_in_every_theme(void)
{
    static const LevelTheme k_themes[] = { LEVEL_THEME_FOREST, LEVEL_THEME_CAVE, LEVEL_THEME_VILLAGE, LEVEL_THEME_WORKSHOP, LEVEL_THEME_PASS };      /* (the wreck has its own test: its bare ground is hull) */
    static const TileType k_over[] = { TILE_BRICK, TILE_PRESENT };
    Pad p;
    CHECK(pad_open(&p));
    for (size_t t = 0; t < sizeof k_themes / sizeof k_themes[0]; t++) {
        for (size_t o = 0; o < sizeof k_over / sizeof k_over[0]; o++) {
            TileMap bare;
            TileMap loaded;
            CHECK(tilemap_init(&bare, 4, 4) && tilemap_init(&loaded, 4, 4));
            for (int col = 0; col < 4; col++) {
                for (int row = 2; row < 4; row++) {
                    tilemap_set(&bare, col, row, TILE_GROUND);
                    tilemap_set(&loaded, col, row, TILE_GROUND);
                }
            }
            tilemap_set(&loaded, 1, 1, k_over[o]);                               /* the ground of column 1 now has a block (or a box) standing on it */
            pad_clear(&p);
            draw_tiles(p.renderer, &p.sheet, &p.fx, &bare, 0, W, 0.0f, k_themes[t]);
            const unsigned long open_top = tile_checksum(&p, 1, 2);
            const unsigned long open_below = tile_checksum(&p, 1, 3);
            pad_clear(&p);
            draw_tiles(p.renderer, &p.sheet, &p.fx, &loaded, 0, W, 0.0f, k_themes[t]);
            CHECK(tile_checksum(&p, 1, 2) == open_top);                          /* the very same top (snow, icing, strip) with the block over it */
            CHECK(tile_checksum(&p, 1, 3) == open_below);
            CHECK(tile_checksum(&p, 1, 1) != 0);                                 /* (and the block itself is there) */
            tilemap_free(&bare);
            tilemap_free(&loaded);
        }
    }
    pad_close(&p);
}

void test_the_ice_shards_and_ground_tops_drawn(void)
{
    test_the_splinters_turn_over_fall_and_thin_away();
    test_ground_shows_its_top_under_a_block_and_under_a_box_in_every_theme();
}
