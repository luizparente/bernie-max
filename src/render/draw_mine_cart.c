/*
 * draw_mine_cart.c - The Rail Run's minecart and track (see draw_mine_cart.h).
 */
#include "render/draw_mine_cart.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "world/game_cart.h"
#include "world/game_player.h"

#define RAIL_LIT    0x8a94a6
#define RAIL        0x56606e
#define RAIL_DARK   0x262c36
#define SLEEPER     0x4a3a26
#define SLEEPER_DARK 0x2a2016
#define TUB_LIT     0x7d8798
#define TUB         0x5a6474
#define TUB_DARK    0x363e4c
#define TUB_INK     0x161a22
#define RUST        0x8a5a30
#define RIVET       0xa8b0c0
#define LAMP_BRASS  0xc89a3a
#define FLAME_HOT   0xfff0a8
#define FLAME       0xffb83a

void draw_mine_rails(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w)
{
    const MineLayout *lay = &game->mine.layout;
    if (!game->mine.present || lay->rail_first == 0) {
        return;
    }
    const TileMap *map = &game->map;
    int first = lay->rail_first;
    int last = lay->bay_first;
    first = first > (-origin_x) / TILE_SIZE - 1 ? first : (-origin_x) / TILE_SIZE - 1;
    last = mini(last, (view_w - origin_x) / TILE_SIZE + 1);
    for (int col = first; col < last; col++) {
        int row = -1;
        for (int r = CAVE_ROOF_ROWS; r < map->rows; r++) {
            if (tilemap_is_solid(map, col, r)) {
                row = r;
                break;
            }
        }
        if (row < 0 || tilemap_is_solid(map, col, row - 1)) {
            continue;                                                  /* a pit or a block: no track here */
        }
        const int x = origin_x + col * TILE_SIZE;
        const int top = row * TILE_SIZE;
        fill_row(renderer, x + 1, top, 4, SLEEPER);                    /* two sleepers a tile, the light from the right on each */
        fill_row(renderer, x + 9, top, 4, SLEEPER);
        fill_row(renderer, x + 1, top + 1, 4, SLEEPER_DARK);
        fill_row(renderer, x + 9, top + 1, 4, SLEEPER_DARK);
        fill_row(renderer, x, top - 1, TILE_SIZE, RAIL_LIT);           /* the rail's top, and the web under it */
        fill_row(renderer, x, top, TILE_SIZE, RAIL);
        fill_row(renderer, x, top + 1, TILE_SIZE, RAIL_DARK);
        if (col % 4 == 0) {
            fill_square(renderer, RIVET, x + 1, top - 1, 1);           /* a fishplate joint */
        }
    }
}

static bool ride_pose(const Game *game, MineRider rider, int origin_x, int *cx, int *feet, bool *on_ground)
{
    const Player *who = rider == MINE_RIDER_CLAIRE ? &game->claire.player : &game->player;
    if (!(rider == MINE_RIDER_CLAIRE ? game_cart_claire_riding(game) : game_cart_riding(game))) {
        return false;
    }
    *cx = origin_x + to_pixel(who->body.pos.x + who->body.size.x / 2.0f);
    *feet = to_pixel(who->body.pos.y + who->body.size.y);
    *on_ground = who->on_ground;
    return true;
}

void draw_mine_cart_back(SDL_Renderer *renderer, const Game *game, MineRider rider, int origin_x, float time)
{
    int cx;
    int feet;
    bool grounded;
    if (!ride_pose(game, rider, origin_x, &cx, &feet, &grounded)) {
        return;
    }
    const int bounce = ((int)(time * 22.0f) & 1) && grounded ? 1 : 0;              /* the rattle of the wheels over the joints */
    const int top = feet - 11 - bounce;
    fill_row(renderer, cx - 14, top, 29, TUB_INK);                                              /* the far wall of the tub, seen over the near one: the rim */
    fill_row(renderer, cx - 13, top + 1, 27, TUB_DARK);
    fill_row(renderer, cx - 13, top + 2, 27, TUB_DARK);
    fill_row(renderer, cx - 12, top + 1, 25, RUST);                                              /* rust at the lip */
    for (int row = 3; row < 9; row++) {
        fill_row(renderer, cx - 13 + (row > 6 ? 1 : 0), top + row, 27 - (row > 6 ? 2 : 0), TUB_DARK);
    }
    for (int w = -1; w <= 1; w += 2) {                                                          /* the wheels, under the tub */
        const int wx = cx + w * 8;
        fill_square(renderer, TUB_INK, wx - 3, feet - 4 - bounce, 6);
        fill_square(renderer, RAIL, wx - 2, feet - 3 - bounce, 4);
        fill_square(renderer, RAIL_LIT, wx - 1 + ((int)(time * 30.0f) + w) % 2, feet - 2 - bounce, 1);   /* a spoke turning */
    }
}

void draw_mine_cart_front(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, MineRider rider, int origin_x, float time)
{
    int cx;
    int feet;
    bool grounded;
    if (!ride_pose(game, rider, origin_x, &cx, &feet, &grounded)) {
        return;
    }
    const int bounce = ((int)(time * 22.0f) & 1) && grounded ? 1 : 0;
    const int top = feet - 8 - bounce;
    for (int row = 0; row < 7; row++) {                                                          /* the near wall: a plate banded with iron, lit on its right */
        const int inset = row > 4 ? row - 4 : 0;
        fill_row(renderer, cx - 14 + inset, top + row, 29 - 2 * inset, row == 0 ? TUB_LIT : TUB);
        fill_row(renderer, cx - 14 + inset, top + row, 1, TUB_INK);
        fill_row(renderer, cx + 14 - inset, top + row, 1, row < 2 ? TUB_LIT : TUB_INK);
    }
    fill_row(renderer, cx - 14, top - 1, 29, TUB_INK);
    fill_row(renderer, cx - 14, top + 3, 29, TUB_DARK);                                          /* an iron band across */
    for (int rivet = -11; rivet <= 11; rivet += 5) {
        fill_square(renderer, RIVET, cx + rivet, top + 1, 1);
    }
    fill_square(renderer, RUST, cx - 6, top + 4, 3);
    fill_square(renderer, RUST, cx + 4, top + 2, 2);
    /* The headlamp on the nose: a brass cup with a flame. */
    const int lx = cx + 16;
    fill_row(renderer, lx - 2, top + 1, 5, TUB_INK);
    fill_row(renderer, lx - 1, top + 2, 4, LAMP_BRASS);
    fill_square(renderer, FLAME, lx, top - 1, 2);
    fill_square(renderer, FLAME_HOT, lx, top, 1);
    if (rider == MINE_RIDER_BERNIE) {                                                            /* (only his lamp throws light: the mine's light is his, mine_light.c) */
        lighting_glow(renderer, &sheet->lighting, GLOW_WARM, lx, top, 170 + (int)(30.0f * sinf(time * 13.0f)));
    }
}
