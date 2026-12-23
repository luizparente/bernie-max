/*
 * draw_halls_props.[ch] - What stands and lies on the floor of the halls (see draw_halls_props.h).
 */
#include "render/draw_halls_props.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "render/draw_sunlight_mirror.h"
#include "render/draw_halls_balustrade.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "render/wreck_art.h"

#define INK 0x1c1640

/*
 * G g d gold; S s t silver; W white; I i j n ice from lit to deep; P p q rose; L l lilac; F f flame blues; C c wax; R r red lacquer; M m porcelain; H h frost rime.
 */
static const WreckKey k_keys[] = {
    { 'G', 0xfff0a0 }, { 'g', 0xe6ae32 }, { 'd', 0x94601a }, { 'S', 0xf6f9ff }, { 's', 0xb8c4e0 }, { 't', 0x6c76a2 }, { 'W', 0xffffff },
    { 'I', 0xe4faff }, { 'i', 0xa4e0fa }, { 'j', 0x64aee8 }, { 'n', 0x4476c0 }, { 'P', 0xffc8e0 }, { 'p', 0xf072a8 }, { 'q', 0xa82c70 },
    { 'L', 0xe0d0ff }, { 'l', 0xa890e4 }, { 'F', 0x9ceaff }, { 'f', 0x3c90ff }, { 'C', 0xf6f2ff }, { 'c', 0xbcb4dc }, { 'R', 0xff6a60 },
    { 'r', 0xcc1c34 }, { 'M', 0xfff6f0 }, { 'm', 0xd4bcd0 }, { 'k', INK }, { 0, 0 }
};

static const char *const k_candelabra[] = {
    ".......F.......",
    "......FWF......",
    "..F...FWF...F..",
    ".FWF..fFf..FWF.",
    ".FWF...k...FWF.",
    ".fFf..CCc..fFf.",
    "..k...CCc...k..",
    ".CCc..CCc..CCc.",
    ".CCc..CCc..CCc.",
    ".CCc..CCc..CCc.",
    "GGGgd.CCc.GGGgd",
    ".sSt.GGGgd.sSt.",
    ".sSt..sSt..sSt.",
    "..sSS.sSt.SSt..",
    "...tsSSSSSst...",
    ".....tsSst.....",
    "......gGd......",
    "......sSt......",
    "......sSt......",
    ".....gGGgd.....",
    "......sSt......",
    "......sSt......",
    "......sSt......",
    ".....sSSSt.....",
    "...ssSSSSSst...",
    "..GGGGGGGGGgd.."
};

static const char *const k_spikes[] = {
    "..........W...........",
    ".........WIi..........",
    ".........WIi.....W....",
    "....P....IIij....Ii...",
    "....Pp...IIij...WIj...",
    "....Ppq..IIij...IIj...",
    "...PPpq.WIiij..WIij...",
    "...Ppppq.IIij..IIj..L.",
    "W..PPpq.WIiijn.Iij.Ll.",
    "Ii..Ppq.IIiijnWIij.Ll.",
    "IIj.PPpqIIiijnIIjnLLl.",
    ".IijPppqIiijjnIijnLll.",
    ".IIiijPpqiijjnIjjLLlln",
    "sIIijjPpqijjnnjjnLllns",
    "ssSSsssssSSssssSSsssst"
};

static const char *const k_petals[] = {
    "...PPW.......LLW......PW..",
    ".hPPPPphHhWPphLlLhHhLWhPPh",
    "hHHpphHHHHhpPphHllhHHllhHh"
};

static const char *const k_shards[] = {
    "........W...............",
    ".......WIj.......P......",
    "..W...WIij.....W.Pp...L.",
    ".WIj..Iijj....WIjPpq.LLl",
    "HIijHhHjjnHHhHIjjnqHhHll",
    "hHHHHHHHHHHHHHHHHHHHHHhh"
};

static const char *const k_mask_art[] = {
    "...gGGGGGGg.....",
    ".gMMMMMMMMMMg...",
    "gMkkkMMMMkkkMg..",
    "gMMMMMMmMMMMMmpq",
    ".mmmmmmmmmmmm..p"
};

static const char *const k_fan[] = {
    "gPPPPg.............",
    "gLPLPPPPPPg........",
    "PpLpPLpPLPPPPPg....",
    "..PpLlpPLlpPLlPPg..",
    "....ggLlpPLlpPLlsGg",
    ".......ggggggggsSGg"
};

static const char *const k_glove[] = {
    "WWSs...............",
    "..WWWSs.WWWSSSgGGg.",
    "WWSSSSSSSSSSSSsgWgd",
    ".ssssssssssssssggdd"
};

static const char *const k_swan[] = {
    "......................WW........",
    ".....................WIIi.......",
    "....................WIkIij......",
    "....................IIiigGd.....",
    "....................IIij.d......",
    "...................WIij.........",
    "..W...............WIij..........",
    "..Ii....W........WIij...........",
    "..IIi..WIi.......IIij...........",
    "..IIij.IIij......IIij...........",
    "...IIijIIijW.....WIiij..........",
    "...IIiiIIiiIi.WWWWIIiij.........",
    "....IIiiIiiIIiIIIIIIiiij........",
    "....IIIiiiiIIiiiIIIIiiij........",
    ".....IIIiiiiiiiiiiIIIijj........",
    "......jIIIIiiiiiiiiiijj.........",
    ".......njjIIIIIiiiijjn..........",
    ".........nnjjjjjjjnn............",
    "......SSSSSSSSSSSSSSSSss........",
    ".......sttttttttttttst..........",
    ".......sSsSsSsSsSssSst..........",
    "......gGGGGGGGGGGGGGggd.........",
    ".....SSSSSSSSSSSSSSsssst........"
};

static const char *const k_angel[] = {
    "..........GGGg..........",
    ".........g....d.........",
    "..........gggd..........",
    "...........II...........",
    ".W........IIIi........W.",
    ".IW......WIkIij......WI.",
    ".IIW.....IIIiij.....WIi.",
    ".IIIW.....IIij.....WIij.",
    ".IIIIW....jIij....WIiij.",
    ".IjIIIW..WIIiij..WIiiij.",
    ".IIjIIIWWIIIiiijWIiijij.",
    "..IIjIIIIIiIiiiIIiijij..",
    "..IjIIjIIiiiiiiiiijiij..",
    "...IIjIIjIIiiiijijiij...",
    "...IjIIj.IIiiij.jiij....",
    "....IIj..IIiiij..jj.....",
    "....Ij..WIIiiijj........",
    ".........IIiiiij........",
    "........WIIiiiijj.......",
    "........IIIiiiiij.......",
    ".......WIIiijiiijj......",
    ".......IIIiijiiiij......",
    "......WIIiijiiijijj.....",
    "......IIIiijiiijiij.....",
    ".....WIIiiijiiijiijj....",
    ".....jjnnjjjnnjjjnnj....",
    "....SSSSSSSSSSSSSSsst...",
    ".....sSsSsSsSsSsSsst....",
    "....gGGGGGGGGGGGGGggd...",
    "...SSSSSSSSSSSSSSssssst."
};

static const char *const k_roses[] = {
    ".....PPp..........",
    "....PpqPp..LLl....",
    "....PqPpqiLlnLl...",
    "..PPpPpqiiLnLln...",
    ".PpqPpqjj.iLllPPp.",
    ".PqPpjiijiiiiPpqPp",
    ".PpqqjIiijIiiPqPpq",
    "..Ppq.jIijIi.Ppqq.",
    "...ij..jIjIijjqj..",
    "....jiijjIjiiji...",
    "......jjIijjj.....",
    "...gGGGGGGGGGgd...",
    "....sSSSSSSSsst...",
    "...g.SSsSSSss.g...",
    "...g.SSsSSSss.g...",
    "....gSSsSSSssg....",
    ".....sSSSSSst.....",
    "......sSSSst......",
    ".......gGd........",
    ".......sSt........",
    ".....sSSSSst......",
    "...GGGGGGGGGgd...."
};

static const char *const k_lever_off[] = {
    "..RR............",
    ".RWRr...........",
    ".rRrr...........",
    "..rrSs..........",
    "....SSs.........",
    ".....SSs........",
    "......SSs.......",
    "...ggggSSgggg...",
    "..GGGGGGGGGGgd..",
    "..SSSSSSSSSSst..",
    "..SsssSkSsssst..",
    "..SsgsSSSsgsst..",
    "..SsssSSSsssst..",
    "..Ssssssssssst..",
    "..SSSSSSSSSSst..",
    ".GGGGGGGGGGGGgd."
};

static const char *const k_lever_on[] = {
    "............GG..",
    "...........GWGg.",
    "...........gGgg.",
    "..........SSgg..",
    ".........SSs....",
    "........SSs.....",
    ".......SSs......",
    "...ggggSSgggg...",
    "..GGGGGGGGGGgd..",
    "..SSSSSSSSSSst..",
    "..SsssSkSsssst..",
    "..SsFsSSSsFsst..",
    "..SsssSSSsssst..",
    "..Ssssssssssst..",
    "..SSSSSSSSSSst..",
    ".GGGGGGGGGGGGgd."
};

/* The socket: a prism held in gold claws on a fluted silver column. The crystal's letters are swapped when it is lit. */
static const char *const k_socket[] = {
    ".......W.......",
    "......WIj......",
    ".....WIIjj.....",
    "....WIIIjjn....",
    "..g.IIIIjjn.g..",
    "..gGIIIijnnGd..",
    "..gG.IIijn.Gd..",
    "...gGgIjnGgd...",
    "....gGGGGgd....",
    "..SSSSSSSSsst..",
    "....sSsSsst....",
    "....sSsSsst....",
    "....sSsSsst....",
    "....sSsSsst....",
    "....sSsSsst....",
    "...gGGGGGGgd...",
    "..SSSSSSSSsst..",
    ".SSSSSSSSSsssst"
};

static const char *const k_coin[] = {
    "....WW....",
    "...WSSs...",
    "..WSIIjs..",
    ".WSIWIijs.",
    ".WSIIiijt.",
    ".SSIiijjt.",
    "..sSijjt..",
    "...sjjt...",
    "....tt...."
};

/* It hovers and bobs over its place, as a thing to be taken does: with a foot, and still, the rows of them in the air were taken for vases that had lost their shelf (the user, 2026-12-23). */
#define COIN_HOVER_PX 3.0f
#define COIN_BOB_PX   1.4f

static int coin_lift(const HallsProp *p, float time)
{
    return to_pixel(COIN_HOVER_PX + COIN_BOB_PX * sinf(time * 3.0f + p->x * 0.05f));
}

#define COUNT(a) ((int)(sizeof (a) / sizeof (a)[0]))

/* Draws art standing on the floor line `floor_y`, inked on every side but underneath. */
static void stand(SDL_Renderer *renderer, int cx, int floor_y, const char *const *rows, int count, const WreckKey *keys)
{
    int width = 0;
    for (int i = 0; i < count; i++) {
        const int n = (int)strlen(rows[i]);
        width = n > width ? n : width;
    }
    const SDL_Rect above = { cx - width, floor_y - count - 2, 2 * width, count + 2 };
    SDL_RenderSetClipRect(renderer, &above);
    wreck_art_draw_inked(renderer, cx - width / 2, floor_y - count, rows, count, false, keys, INK);
    SDL_RenderSetClipRect(renderer, NULL);
}

static void glint(SDL_Renderer *renderer, int x, int y, float time, float phase)
{
    const float beat = fmodf(time * 0.8f + phase, 1.0f);
    if (beat > 0.3f) {
        return;
    }
    const int arm = beat < 0.1f || beat > 0.22f ? 1 : 2;
    for (int i = -arm; i <= arm; i++) {
        fill_square(renderer, 0xffffff, x + i, y, 1);
        fill_square(renderer, 0xffffff, x, y + i, 1);
    }
}

static void socket(SDL_Renderer *renderer, const SpriteSheet *sheet, int state, int sx, int sy, float time)
{
    WreckKey keys[sizeof k_keys / sizeof k_keys[0]];
    memcpy(keys, k_keys, sizeof k_keys);
    for (WreckKey *k = keys; k->key != 0; k++) {                        /* dark: a dead violet stone; lit: it burns white, rose and gold */
        const bool lit = state > 0;
        if (k->key == 'W') { k->rgb = lit ? 0xffffff : 0x9c98cc; }
        if (k->key == 'I') { k->rgb = lit ? 0xfff6c0 : 0x6c68a4; }
        if (k->key == 'i') { k->rgb = lit ? 0xffc8e4 : 0x524e8c; }
        if (k->key == 'j') { k->rgb = lit ? 0xff86c4 : 0x3c3874; }
        if (k->key == 'n') { k->rgb = lit ? 0x8cd8ff : 0x2c285c; }
    }
    if (state > 0) {
        lighting_glow(renderer, &sheet->lighting, GLOW_PRESENT_0, sx, sy - 14, (int)(170.0f + 30.0f * sinf(time * 5.0f)));
    }
    stand(renderer, sx, sy, k_socket, COUNT(k_socket), keys);
    if (state >= 2) {
        draw_prism_burst(renderer, sheet, sx, sy - 14, state - 2);
    } else if (state == 1) {
        glint(renderer, sx + 2, sy - 16, time, 0.0f);
        glint(renderer, sx - 3, sy - 12, time, 0.5f);
    }
}

void draw_halls_prop_at(SDL_Renderer *renderer, const SpriteSheet *sheet, HallsPropKind kind, int state, int sx, int sy, float time)
{
    switch (kind) {
    case QPROP_CANDELABRA: {
        static const int k_dx[3] = { -5, 0, 5 };
        for (int i = 0; i < 3; i++) {
            const int top = i == 1 ? 1 : 3;
            lighting_glow(renderer, &sheet->lighting, GLOW_ICE, sx + k_dx[i], sy - COUNT(k_candelabra) + top + 1, (int)(95.0f + 25.0f * sinf(time * 9.0f + (float)i * 2.0f)));
        }
        stand(renderer, sx, sy, k_candelabra, COUNT(k_candelabra), k_keys);
        break;
    }
    case QPROP_SPIKES:
        stand(renderer, sx, sy, k_spikes, COUNT(k_spikes), k_keys);
        glint(renderer, sx - 1, sy - 15, time, 0.2f);
        break;
    case QPROP_PETALS:
        stand(renderer, sx, sy, k_petals, COUNT(k_petals), k_keys);
        break;
    case QPROP_SHARDS:
        stand(renderer, sx, sy, k_shards, COUNT(k_shards), k_keys);
        glint(renderer, sx - 4, sy - 5, time, 0.7f);
        break;
    case QPROP_MASK:
        stand(renderer, sx, sy, k_mask_art, COUNT(k_mask_art), k_keys);
        break;
    case QPROP_FAN:
        stand(renderer, sx, sy, k_fan, COUNT(k_fan), k_keys);
        break;
    case QPROP_GLOVE:
        stand(renderer, sx, sy, k_glove, COUNT(k_glove), k_keys);
        break;
    case QPROP_SWAN:
        stand(renderer, sx, sy, k_swan, COUNT(k_swan), k_keys);
        glint(renderer, sx + 7, sy - 22, time, 0.1f);
        glint(renderer, sx - 12, sy - 14, time, 0.6f);
        break;
    case QPROP_ANGEL:
        stand(renderer, sx, sy, k_angel, COUNT(k_angel), k_keys);
        glint(renderer, sx + 9, sy - 25, time, 0.4f);
        glint(renderer, sx - 9, sy - 21, time, 0.9f);
        break;
    case QPROP_ROSES:
        stand(renderer, sx, sy, k_roses, COUNT(k_roses), k_keys);
        glint(renderer, sx - 3, sy - 19, time, 0.3f);
        break;
    case QPROP_LEVER:
        stand(renderer, sx, sy, state != 0 ? k_lever_on : k_lever_off, COUNT(k_lever_off), k_keys);
        break;
    case QPROP_SOCKET:
        socket(renderer, sheet, state, sx, sy, time);
        break;
    case QPROP_BALUSTRADE:
        draw_halls_balustrade(renderer, sx - 16, sy, 32, 0, BALUSTRADE_LEVEL);     /* alone, it is a length of landing rail */
        break;
    case QPROP_COIN:
        lighting_glow(renderer, &sheet->lighting, GLOW_ICE, sx, sy - 5, 100);
        stand(renderer, sx, sy, k_coin, COUNT(k_coin), k_keys);
        glint(renderer, sx + 2, sy - 8, time, 0.2f);
        break;
    default:
        break;                                                          /* hung and wall things are other painters' */
    }
}

void draw_halls_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        const HallsProp *p = &game->halls.props.items[i];
        if (!p->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(p->x);
        if (sx < -96 || sx > view_w + 48) {
            continue;
        }
        if (p->kind == QPROP_BALUSTRADE) {                              /* its run, rise and way are its own */
            draw_halls_balustrade(renderer, sx, to_pixel(p->y), to_pixel(p->w), to_pixel(p->h), (BalustradeRun)p->variant);
            continue;
        }
        const int lift = p->kind == QPROP_COIN ? coin_lift(p, time) : 0;
        draw_halls_prop_at(renderer, sheet, p->kind, p->state, sx, to_pixel(p->y) - lift, time);
    }
}
