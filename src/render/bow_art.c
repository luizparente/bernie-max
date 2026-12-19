/*
 * bow_art.[ch] - The Ghost Bow's hand-pixelled art (see bow_art.h). Generated once from a preview tool and kept as data.
 */
#include "render/bow_art.h"

static const char *const k_bow_pickup_rows[26] = {
    "..seg...................",
    "..S.Wwh.................",
    "..S...Wwh...............",
    "..s....Wwh..............",
    "..S.....Wgh.............",
    "..S......Wwh............",
    "..s.......Wwh...........",
    "..S........Wgh..........",
    "..S.........Wwh.........",
    "..s.........Wwh.........",
    "..S..........Wwh........",
    "..SGg.......GDGD...Gg...",
    "..s.gG.............gge..",
    "..SqQqqqQqqqQqqqQqqgeeeg",
    "..S.gG......DGgG...ggg..",
    "..sGg.......GDGD...Gg...",
    "..S.........Wwh.........",
    "..S.........Wwh.........",
    "..s........Wwh..........",
    "..S.......Wgh...........",
    "..S......Wwh............",
    "..s.....Wwh.............",
    "..S....Wgh..............",
    "..S...Wwh...............",
    "..s.Wwh.................",
    "..Seg...................",
};
const ShapeArt art_bow_pickup = { k_bow_pickup_rows, 24, 26 };

static const char *const k_bow_held_rows[18] = {
    "..sg......",
    "..S.Wh....",
    "..S..Wh...",
    "..s...Wh..",
    "..S...Wh..",
    "..S....Wh.",
    "..s....Wh.",
    "..S.....Wh",
    "..S.....DG",
    "..s.....gG",
    "..S.....DG",
    "..S....Wh.",
    "..s....Wh.",
    "..S...Wh..",
    "..S...Wh..",
    "..s..Wh...",
    "..S.Wh....",
    "..Sg......",
};
const ShapeArt art_bow_held = { k_bow_held_rows, 10, 18 };

static const char *const k_bow_arrow_rows[5] = {
    "Gg................",
    ".gG...........Gg..",
    "..qQqqQqqQqqQqgeee",
    ".gG...........Gg..",
    "Gg................",
};
const ShapeArt art_bow_arrow = { k_bow_arrow_rows, 18, 5 };

const WreckKey k_bow_keys[] = {
    { 'D', 0x17583c }, { 'G', 0x2fa070 }, { 'N', 0x14100e }, { 'Q', 0xb8b098 }, { 'S', 0xe4fff0 }, { 'W', 0x6a5038 }, { 'e', 0xd8ffe8 },
    { 'g', 0x6dffa0 }, { 'h', 0xc9a878 }, { 'k', 0x8a8470 }, { 'q', 0xe8e2cc }, { 's', 0xa8e8c8 }, { 'v', 0x44301f }, { 'w', 0x9a7a52 }, { 0, 0 }
};
