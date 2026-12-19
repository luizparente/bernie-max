/*
 * draw_wreck_props.[ch] - The Icebound Wreck's props (see draw_wreck_props.h).
 */
#include "render/draw_wreck_props.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "render/wreck_art.h"

static const WreckKey k_keys[] = {
    { '#', 0x120c0a }, { 'w', 0x6e5238 }, { 'W', 0xa8865a }, { 'd', 0x3e2a1e }, { 'i', 0x4a4e5a }, { 'h', 0x8a93a6 }, { 'D', 0x2a2e38 },
    { 'g', 0xe0b040 }, { 'G', 0xfff0a0 }, { 'r', 0x9a6a1c }, { 'f', 0xe4f6fc }, { 'F', 0x93c6dc }, { 'p', 0xd8c898 }, { 'P', 0xa8946a },
    { 'R', 0xc83a48 }, { 'k', 0x1a1c22 }, { 'e', 0x4ad8a0 }, { 'c', 0xc8e4ee }, { 's', 0xe8e2cc }, { 'S', 0xb4ae98 }, { 'j', 0x58c8e8 }, { 'J', 0xd8344c }, { 0, 0 } };

static const char *const k_coins[4] = { "....gG..", "..gGgrg.", ".gGrgGgr", "rgrgrgrg" };
static const char *const k_goblet[8] = { ".#####.", "#GgJgG#", "#gJjJg#", ".#ggg#.", "..#g#..", "..#r#..", ".#rrr#.", ".#####." };
static const char *const k_cutlass[12] = { "..hh", "..hi", "..hi", "..hi", "..hD", "..hD", "..hD", ".#gg", "..rr", "..ww", "..dd", "...." };
static const char *const k_pistol[6] = { "..#####..", ".#iiihD#.", "#wwwi###.", "#ww#D....", ".#wwd....", "..####..." };
static const char *const k_cask[12] = { "..######..", ".#WWwwwd#.", "#WwwwwwwD#", "#hhhhhhhh#", "#WwwwwwwD#", "#WwwwwwwD#", "#WwwwwwwD#", "#hhhhhhhh#", "#WwwwwwwD#", ".#WwwwwdD#", "..#dddd#..", "...####..." };
static const char *const k_chest[11] = { "....######....", "..##WWwwww##..", ".#WWwwwwwwdd#.", "#gWwwwwwwwddg#", "#iiiiiiiiiiii#", "#iGgGgGgGgGgi#", "#igGgGgGgGGgi#", "#wwwwwggwwwwd#", "#WwwwwggwwwwD#", "#wwwwwwwwwwwD#", ".############." };
static const char *const k_lantern[14] = { "..##..", ".#ii#.", "#iggi#", "#gGGg#", "#gGGg#", "#iggi#", ".####.", "..ww..", "..ww..", "..wd..", "..wd..", "..wd..", ".#wdd.", ".#####" };
static const char *const k_map[5] = { "#ppPpp#", "#pPRpP#", "#ppPpp#", "#PpppP#", ".######" };
static const char *const k_rope[6] = { "..#PPP#..", ".#pPpPP#.", "#PppFpPP#", "#pPpPpPf#", ".#PPpPP#.", "..#####.." };
static const char *const k_sail[8] = { "##########..", "#ssssssSSS#.", "#ssSssssSSS#", ".#sssSsSSsS#", "..#ssSsssSS#", "...#sSsSS#..", "....#sSSS#..", ".....####..." };
static const char *const k_flag[10] = { "#dd###########", "#dw#kkkkkkkkk#", "#dw#kkssskkkk#", "#dw#kksksskkk#", "#dw#kkssskkkk#", "#dw#kssksskkk#", "#dw#.kkkkkkk##", "#dw#..#######.", "#dw#..........", "#dd#.........." };
static const char *const k_bell_post[4] = { "#dwwwwwwwwd#", "#d........d#", "#d........d#", "#d........d#" };
static const char *const k_bell[9] = { "...##..", "..#gg#.", "..#gG#.", ".#gGGg#", ".#gGgr#", "#ggggr#", "#gggrr#", "#rrrrr#", ".#####." };
static const char *const k_cannon[10] = { ".........#######", "......###iiihhhi", "#####iiiiiiiiihi", "#ggiiiiiiiiiDDD#", "#iiiDiiiiiiDgg#.", ".#ddddDDDDD###..", ".#wwwwwwwwwd#...", "..#d#hhh#d#.....", "..#d#hhh#d#.....", "...###hhh###...." };
static const char *const k_wheel[13] = { "....#gg#....", "..#ggwwgg#..", ".#gw#ww#wg#.", ".gw#.ww.#wg.", "#gw..ww..wg#", "gwwwwwwwwwwg", "#gw..ww..wg#", ".gw#.ww.#wg.", ".#gw#ww#wg#.", "..#ggwwgg#..", "....#ww#....", "....#dd#....", "...#dddd#..." };

static void art(SDL_Renderer *renderer, int cx, int base, const char *const *rows, int h, bool flip)
{
    const int w = (int)strlen(rows[0]);
    wreck_art_draw(renderer, cx - w / 2, base - h, rows, h, flip, k_keys);
}

void draw_wreck_prop_at(SDL_Renderer *renderer, const SpriteSheet *sheet, const WreckProp *prop, int sx, int sy, float time)
{
    const bool flip = (prop->variant & 1) != 0;
    switch (prop->kind) {
    case WPROP_COINS:
        art(renderer, sx, sy, k_coins, 4, flip);
        if (((int)(time * 1.5f + (float)sx) & 7) == 0) {
            fill_square(renderer, 0xffffff, sx + 1, sy - 4, 1);
        }
        break;
    case WPROP_GOBLET:
        art(renderer, sx, sy, k_goblet, 8, flip);
        break;
    case WPROP_CUTLASS:
        art(renderer, sx, sy, k_cutlass, 11, flip);
        break;
    case WPROP_PISTOL:
        art(renderer, sx, sy, k_pistol, 6, flip);
        break;
    case WPROP_SAIL:
        art(renderer, sx, sy, k_sail, 8, flip);
        break;
    case WPROP_ROPE:
        art(renderer, sx, sy, k_rope, 6, flip);
        break;
    case WPROP_CASK:
        art(renderer, sx, sy, k_cask, 12, flip);
        break;
    case WPROP_MAP:
        art(renderer, sx, sy, k_map, 5, flip);
        break;
    case WPROP_CHEST:
        art(renderer, sx, sy, k_chest, 11, false);
        lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, sx, sy - 7, 36 + (int)(8.0f * sinf(time * 3.0f + (float)sx)));
        break;
    case WPROP_FLAG: {
        const int sway = (int)floorf(1.4f * sinf(time * 3.0f + (float)sx * 0.2f));         /* the cloth ripples; the pole stands */
        art(renderer, sx, sy - 12, k_flag, 10, flip);
        for (int y = 0; y < 12; y++) {                                                    /* the pole runs down to the planks */
            fill_square(renderer, y % 5 == 4 ? 0x3e2a1e : 0x6e5238, flip ? sx + 4 : sx - 6, sy - 12 + y, 1);
            fill_square(renderer, y % 5 == 4 ? 0x2a1c14 : 0xa8865a, flip ? sx + 5 : sx - 5, sy - 12 + y, 1);
        }
        (void)sway;
        break;
    }
    case WPROP_LANTERN:
        art(renderer, sx, sy, k_lantern, 14, false);
        lighting_glow(renderer, &sheet->lighting, GLOW_WARM, sx, sy - 11, 64 + (int)(10.0f * sinf(time * 7.0f + (float)sx)));
        break;
    case WPROP_BELL: {
        const float swing = wreck_bell_swing(prop);
        const int dx = (int)lroundf(swing * 3.0f * sinf(prop->ring * 22.0f));              /* it swings and settles */
        art(renderer, sx, sy - 15, k_bell_post, 4, false);
        for (int y = 0; y < 15; y++) {
            fill_square(renderer, y % 4 == 3 ? 0x3e2a1e : 0x6e5238, sx - 6, sy - 15 + y + 4, 1);
            fill_square(renderer, y % 4 == 3 ? 0x2a1c14 : 0x5a4230, sx + 5, sy - 15 + y + 4, 1);
        }
        art(renderer, sx + dx, sy - 5, k_bell, 9, false);
        break;
    }
    case WPROP_CANNON:
        art(renderer, sx, sy, k_cannon, 10, flip);
        break;
    case WPROP_WHEEL:
        art(renderer, sx, sy, k_wheel, 13, false);
        break;
    default:
        break;
    }
}

void draw_wreck_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time, bool front)
{
    for (int i = 0; i < game->wreck.props.count; i++) {
        const WreckProp *prop = &game->wreck.props.items[i];
        if (!prop->active || (prop->kind == WPROP_FLAG || prop->kind == WPROP_BELL) != front) {
            continue;
        }
        const int sx = origin_x + to_pixel(prop->x);
        if (sx < -WRECK_PROP_REACH_X - 2 || sx > view_w + WRECK_PROP_REACH_X + 2) {
            continue;
        }
        draw_wreck_prop_at(renderer, sheet, prop, sx, to_pixel(prop->y), time);
    }
}
