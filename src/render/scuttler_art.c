/*
 * scuttler_art.[ch] - The Barnacle Scuttler's hand-pixelled frames (see scuttler_art.h). Generated once from a preview tool and kept as data.
 */
#include "render/scuttler_art.h"

static const char *const k_walk_a_rows[24] = {
    "...........U......................",
    "..........u.......................",
    ".........gTg......................",
    "........Zggg.......EE...EE........",
    "......zzziiiZZ....EEn..EEn........",
    ".....zziiiiiiiZ...EEn..EEn.....ww.",
    "....AAAjzzzzZjZZ...............ww.",
    "....AAAAzzzzzzZZ...............qw.",
    "...AAAAAAAzzzzzZZ..q....q.....qp..",
    "...aAAAAAAAzzzbzz..q....q....qp...",
    "...aaAAAAAAAAtzzz..q....qqqpqp....",
    "...aaaaaaaaaaadaaapqpp..rqqqpp....",
    "....bGgGGgGGgGGgGGpqpppprrqqqq....",
    "....abaauaAAAAAAqqqqqppprrrrqqqqww",
    ".....taauaaAAAAqqqqqqqqqprrrrrrrww",
    "......aauaaaAArrqqqqqqqqqq.r......",
    "......rraaaarrrrrrrqqqqqqrr.......",
    "........rrrrrrrrrrrrrrqqn.........",
    ".......rr.rrrrrrrrrrrrqrqw........",
    "......r.......r.r......rr.........",
    "......r.......r.r.......r.........",
    "......r.......r.r.......r.........",
    ".....qqq.....qqqqq.....qqq........",
    "..................................",
};
const ShapeArt art_scuttler_walk_a = { k_walk_a_rows, 34, 24 };

static const char *const k_walk_b_rows[24] = {
    "...........U......................",
    "..........u.......................",
    ".........gTg......................",
    "........Zggg.......EE...EE........",
    "......zzziiiZZ....EEn..EEn........",
    ".....zziiiiiiiZ...EEn..EEn........",
    "....AAAjzzzzZjZZ..................",
    "....AAAAzzzzzzZZ..................",
    "...AAAAAAAzzzzzZZ..q....q.........",
    "...aAAAAAAAzzzbzz..q....q.........",
    "...aaAAAAAAAAtzzz..q....qqqpp.....",
    "...aaaaaaaaaaadaaapqpp..rqqqppppww",
    "....bGgGGgGGgGGgGGpqpppprrqqqqqqww",
    "....abaauaAAAAAAqqqqqppprrrrqrrrw.",
    ".....taauaaAAAAqqqqqqqqqprrrr.....",
    "......aauaaaAArrqqqqqqqqqq.r......",
    "......rraaaarrrrrrrqqqqqqrr.......",
    "........rrrrrrrrrrrrrrqqn.........",
    "..........rrrrrrrrrrrrqrqw........",
    "..........r.r.....r.r..r..........",
    "..........r.r.....r.r.............",
    "..........r.r.....r.r.............",
    ".........qqqqq...qqqqq............",
    "..................................",
};
const ShapeArt art_scuttler_walk_b = { k_walk_b_rows, 34, 24 };

static const char *const k_tucked_rows[24] = {
    "..................................",
    "..................................",
    "..................................",
    "...........U......................",
    "..........u.......................",
    ".......zZgTgZ.....................",
    ".....zzzzgggZZZ...................",
    "....zzzzziiiZZZZ..................",
    "...AAAziiiiiiiZZZ.................",
    "...AAAAjzzzzzjZZZ.................",
    "..AAAAAAAzzzzzzZZZ................",
    "..AAAAAAAAzzzzzzzZ................",
    "..aAAAAAAAAzzzbzzz................",
    "..aaAAAAAAAAAtzzzz................",
    "..aaaaaaaaaaaadaaa................",
    "..GgbGgGGgGGgGGgGG................",
    "...babaauAAAAAAAA.................",
    "...dbtaauaAAAAAAA.................",
    "....aaaauaaAAAAA.qqqww............",
    ".....aaaaaaaaAA..qqqqqw...........",
    ".......aaaaaa..rrrrrrrw...........",
    ".......rr..rr..rr..rr.............",
    "..................................",
    "..................................",
};
const ShapeArt art_scuttler_tucked = { k_tucked_rows, 34, 24 };

const WreckKey k_scuttler_keys_0[] = {
    { 'A', 0x464e5e }, { 'E', 0xfffaf0 }, { 'G', 0x9a7424 }, { 'N', 0x14181e }, { 'T', 0xffe080 }, { 'U', 0x5a3220 }, { 'Z', 0xa0aab8 },
    { 'a', 0x2c323e }, { 'b', 0xf0ecd8 }, { 'd', 0xb0ac98 }, { 'g', 0xe0b848 }, { 'i', 0xf4fcff }, { 'j', 0xb8d8e8 }, { 'n', 0x10181c },
    { 'p', 0xff9a74 }, { 'q', 0xe0533a }, { 'r', 0x9a2e28 }, { 't', 0x5ab8a8 }, { 'u', 0x8a5230 }, { 'w', 0xfff4dc }, { 'x', 0x6a7a8a },
    { 'z', 0x6e7888 }, { 0, 0 }
};

const WreckKey k_scuttler_keys_1[] = {
    { 'A', 0x464e5e }, { 'E', 0xfffaf0 }, { 'G', 0x9a7424 }, { 'N', 0x14181e }, { 'T', 0xffe080 }, { 'U', 0x5a3220 }, { 'Z', 0xa0aab8 },
    { 'a', 0x2c323e }, { 'b', 0xf0ecd8 }, { 'd', 0xb0ac98 }, { 'g', 0xe0b848 }, { 'i', 0xf4fcff }, { 'j', 0xb8d8e8 }, { 'n', 0x10181c },
    { 'p', 0x8ae8c0 }, { 'q', 0x3cb88c }, { 'r', 0x1f7458 }, { 't', 0x5ab8a8 }, { 'u', 0x8a5230 }, { 'w', 0xfff4dc }, { 'x', 0x6a7a8a },
    { 'z', 0x6e7888 }, { 0, 0 }
};
