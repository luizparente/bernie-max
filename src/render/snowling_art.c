/*
 * snowling_art.[ch] - The Bucket-Helm Snowling's hand-pixelled frames (see snowling_art.h). Generated once from a preview tool and kept as data.
 */
#include "render/snowling_art.h"

static const char *const k_snowling_walk_a_rows[22] = {
    "........................................",
    ".....ttttttTTTTTTTTTTT..................",
    ".....uuuuuuuuutttttttt..................",
    "......UUuuuutttttTTTT...................",
    "....U.UUUuUUtttttTWTT.u.................",
    "....U.URrRRrRRrRRrRWT.u.................",
    ".......UUuuuttttUUTT..U.................",
    ".......UUUuuttttTTTT....................",
    ".......UUUUUUUUUuuuu....................",
    "........wwwWWkkWWkk.....................",
    ".......swwwWWWEWWWEW..........PPP.......",
    "......SsswwwWWEEWWEEW........pPPPP......",
    "......SsswwwwWWWWWWWOOOo....PPpPP.......",
    "......CcccccccCCCCCCoo....PPpp..........",
    ".....cccccccccccccCCC.BPPppp............",
    "...cccbSSsssswwwwwwwwPPpp...............",
    "...bCbddSSsssswwkwwwwpp.................",
    "...cb..ddSSSssssssss....................",
    "........ddSSSSsskss.....................",
    "........sdddSSSSSSsss...................",
    "........SsdddddddSSss...................",
    ".........dSS.....ddd...................."
};
const ShapeArt art_snowling_walk_a = { k_snowling_walk_a_rows, 40, 22 };

static const char *const k_snowling_walk_b_rows[22] = {
    "........................................",
    ".....ttttttTTTTTTTTTTT..................",
    ".....uuuuuuuuutttttttt..................",
    "......UUuuuutttttTTTT...................",
    "....U.UUUuUUtttttTWTT.u.................",
    "....U.URrRRrRRrRRrRWT.u.................",
    ".......UUuuuttttUUTT..U.................",
    ".......UUUuuttttTTTT....................",
    ".......UUUUUUUUUuuuu....................",
    "........wwwWWkkWWkk.....................",
    ".......swwwWWWEWWWEW..........PPP.......",
    "......SsswwwWWEEWWEEW........pPPPP......",
    "......SsswwwwWWWWWWWOOOo....PPpPP.......",
    "......CcccccccCCCCCCoo....PPpp..........",
    "....CcccccccccccccCCC.BPPppp............",
    "...cc.bSSsssswwwwwwwwPPpp...............",
    "..cbcbddSSsssswwkwwwwpp.................",
    "....b..ddSSSssssssss....................",
    "........ddSSSSsskss.....................",
    ".........dddSSSSSSs.....................",
    "..........dddddddss.....................",
    "...........dSS.ddd......................"
};
const ShapeArt art_snowling_walk_b = { k_snowling_walk_b_rows, 40, 22 };

static const char *const k_snowling_windup_rows[22] = {
    "........................................",
    "PPP.ttttttTTTTTTTTTTT...................",
    "PPPPuuuuuuuuutttttttt...................",
    "pPPPUUUuuuutttttTTTTT...................",
    "...UPUUUuUUtttttTWTT.u..................",
    "...UpUrRRrRRrRRrRRWT.u..................",
    "......UUuuuttttUUTT..U..................",
    "......UUUuuttttTTTT.....................",
    "......UUUUUUUUUuuuu.....................",
    ".......wwwWWkkWWkk......................",
    "......swwwWWWWWWWEW.....................",
    ".....SsswwwWWEWWWEEW....................",
    "..b..SsswwwwWWWWWWWOOOo.................",
    "...b.CcccccccCCCCCCoo...................",
    "....bcccccccccccccCC....................",
    "..cccbSSsssswwwwwwww....................",
    "...CcddSSsssswwkwwww....................",
    "..cc..ddSSSssssssss.....................",
    ".......ddSSSSsskss......................",
    ".......sdddSSSSSSsss....................",
    ".......SsdddddddSSss....................",
    "........dSS.....ddd....................."
};
const ShapeArt art_snowling_windup = { k_snowling_windup_rows, 40, 22 };

static const char *const k_snowling_thrust_rows[22] = {
    "........................................",
    "......ttttttTTTTTTTTTTT.................",
    "......uuuuuuuuutttttttt.................",
    "......UUUuuuutttttTTTTT.................",
    ".....U.UUUuUUtttttTWTT.u................",
    ".....U.URRrRRrRRrRRrWT.u................",
    "........UUuuuttttUUTT..U................",
    "........UUUuuttttTTTT...................",
    "........UUUUUUUUUuuuu...................",
    ".........wwwWWkkWWkk....................",
    "........swwwWWWEEWWEE...................",
    ".......SsswwwWWEEWWEEW..................",
    ".......SsswwwwWWWWWWWOOOo...............",
    ".......CcccccccCCCCCCoo.................",
    "......cccccccccccccCCC......PPPPPP......",
    "....ccbbSSsssswwwwwwwBBPPPPP.ppppp......",
    "....bbcddSSsssswwkwwww.pppppp...........",
    "....cc..ddSSSssssssss...................",
    ".........ddSSSSsskss....................",
    ".........sdddSSSSSSsss..................",
    ".........SsdddddddSSss..................",
    "..........dSS.....ddd..................."
};
const ShapeArt art_snowling_thrust = { k_snowling_thrust_rows, 40, 22 };

const WreckKey k_snowling_keys_0[] = {
    { 'W', 0xf4faff }, { 'w', 0xdce8f4 }, { 's', 0xb4c8e0 }, { 'S', 0x8aa0c4 },
    { 'd', 0x6c7ea8 }, { 'T', 0xe8eef4 }, { 't', 0xaab4c4 }, { 'u', 0x727e94 },
    { 'U', 0x4a546a }, { 'R', 0xb4683c }, { 'r', 0x8a4a2c }, { 'k', 0x1a1a22 },
    { 'O', 0xf08a30 }, { 'o', 0xc05a20 }, { 'B', 0x8a5a30 }, { 'b', 0x5a3a20 },
    { 'E', 0xff3224 }, { 'e', 0xffe566 }, { 'P', 0xe0b878 }, { 'p', 0xa87c44 }, { 'C', 0xe0533a }, { 'c', 0x9a2e28 },
    { 0, 0 }
};

const WreckKey k_snowling_keys_1[] = {
    { 'W', 0xf4faff }, { 'w', 0xdce8f4 }, { 's', 0xb4c8e0 }, { 'S', 0x8aa0c4 },
    { 'd', 0x6c7ea8 }, { 'T', 0xe8eef4 }, { 't', 0xaab4c4 }, { 'u', 0x727e94 },
    { 'U', 0x4a546a }, { 'R', 0xb4683c }, { 'r', 0x8a4a2c }, { 'k', 0x1a1a22 },
    { 'O', 0xf08a30 }, { 'o', 0xc05a20 }, { 'B', 0x8a5a30 }, { 'b', 0x5a3a20 },
    { 'E', 0xff3224 }, { 'e', 0xffe566 }, { 'P', 0xe0b878 }, { 'p', 0xa87c44 }, { 'C', 0x3cb88c }, { 'c', 0x1f7458 },
    { 0, 0 }
};

const WreckKey k_snowling_keys_2[] = {
    { 'W', 0xf4faff }, { 'w', 0xdce8f4 }, { 's', 0xb4c8e0 }, { 'S', 0x8aa0c4 },
    { 'd', 0x6c7ea8 }, { 'T', 0xe8eef4 }, { 't', 0xaab4c4 }, { 'u', 0x727e94 },
    { 'U', 0x4a546a }, { 'R', 0xb4683c }, { 'r', 0x8a4a2c }, { 'k', 0x1a1a22 },
    { 'O', 0xf08a30 }, { 'o', 0xc05a20 }, { 'B', 0x8a5a30 }, { 'b', 0x5a3a20 },
    { 'E', 0xff3224 }, { 'e', 0xffe566 }, { 'P', 0xe0b878 }, { 'p', 0xa87c44 }, { 'C', 0x4a8ae0 }, { 'c', 0x2a52a0 },
    { 0, 0 }
};

