/*
 * harpoon_art.[ch] - The Narwhal Harpoon's hand-pixelled art (see harpoon_art.h). Generated once and kept as data.
 */
#include "render/harpoon_art.h"

static const char *const k_harpoon_rows[5] = {
    "RR........................",
    ".Rr.................nmmn..",
    "RRiIIiIIiIIiIIiIIiMMmmmmmM",
    ".Rr.................nmmn..",
    "RR........................",
};
const ShapeArt art_harpoon = { k_harpoon_rows, 26, 5 };

static const char *const k_harpoon_sled_rows[17] = {
    "..................................",
    "..................................",
    "..................................",
    "..................................",
    "..................................",
    "..R.......Rr...............nmmn..",
    ".rRIiIIiIIiRIiIIiIIiIIiIIiMMmmmmmM",
    "..R.......Rr...............nmmn..",
    "........DW..........DW............",
    "........DW..........DW............",
    "........DW..........DW............",
    "........DW..........DW............",
    ".n..WWwwwWWWwwwWWWwwwWWWwwwWWW....",
    ".nn.DDDDDDDDDDDDDDDDDDDDDDDDDD....",
    "..nMnMMMnMMMnMMMnMMMnMMMnMMMnMMM..",
    "..nnnnnnnnnnnnnnnnnnnnnnnnnnnnnn..",
    "..................................",
};
const ShapeArt art_harpoon_sled = { k_harpoon_sled_rows, 34, 16 };

const WreckKey k_harpoon_keys[] = {
    { 'D', 0x4a2f1c }, { 'I', 0xf4eed8 }, { 'J', 0xa89e7c }, { 'M', 0x8c98a8 }, { 'R', 0xc29a54 }, { 'W', 0x7a5334 }, { 'i', 0xcfc4a0 },
    { 'm', 0xe2eaf4 }, { 'n', 0x4a5262 }, { 'r', 0x85632f }, { 'w', 0xb08050 }, { 0, 0 }
};
