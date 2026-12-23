/*
 * elf_art.[ch] - Hand-pixelled rows (see elf_art.h).
 */
#include "render/elf_art.h"

static const char *const k_elf_caged_rows[24] = {
    "..........HHCc.....",
    "........HHCCCCcc...",
    "......HHCCCCCcccc..",
    ".....HHCCCCCCCcGG..",
    "....WWWWWWWWWWWwgg.",
    "....wWWWWWWWWWww...",
    ".t..hhtsjtsshjhS..S",
    "..ts.httssssssSh.sS",
    "..tsshtkeSsSkehSsS.",
    "...SshtkkssskksSsS.",
    ".....trssSSssrsS...",
    "......ttsmmmssS....",
    ".......SssssSS.....",
    ".....WWwSSSSwWW....",
    ".ttsTTWUWwwWUWuutss",
    ".SSSWUUUUWWUUUuuwSS",
    ".tts.TUUUUUUUUu.tss",
    ".....GGGGIgGGGg....",
    ".....TTUUUUUUuu....",
    ".....TUUUuUUUuu....",
    "......RRq..RRq.....",
    "......WWw..WWw.....",
    "....A.ABb..ABb.b...",
    "....BBBBb..BBBBb...",
};
const ShapeArt art_elf_caged = { k_elf_caged_rows, 19, 24 };

static const char *const k_elf_free_rows[24] = {
    "..........HHCc.....",
    "........HHCCCCcc...",
    "......HHCCCCCcccc..",
    ".....HHCCCCCCCcGG..",
    "....WWWWWWWWWWWwgg.",
    "....wWWWWWWWWWww...",
    ".t..hhtsjtsshjhS..S",
    "ts.ts.httssssssShsS",
    "SS.tsshtkeSsSkehSsS",
    "WW..SshtkkssskksSsS",
    ".UU..trssSSssrsSuu.",
    "..UU..ttsmWWWmsSuu.",
    "...TU..SsmmmmsSUu..",
    "....TTWWwSSSSwWWuu.",
    ".....TWUWwwWUWu....",
    ".....TUUUWWUUUu....",
    ".....TUUUUUUUUu....",
    ".....GGGGIgGGGg....",
    ".....TTUUUUUUuu....",
    ".....TUUUuUUUuu....",
    "......RRq..RRq.....",
    "......WWw..WWw.....",
    "....A.ABb..ABb.b...",
    "....BBBBb..BBBBb...",
};
const ShapeArt art_elf_free = { k_elf_free_rows, 19, 24 };

static const char *const k_elf_hands_rows[24] = {
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    ".tts............tss",
    ".SSS.............SS",
    ".tts............tss",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
};
const ShapeArt art_elf_hands = { k_elf_hands_rows, 19, 24 };

static const char *const k_elf_roof_rows[3] = {
    "...VVVVVVVVVVNNN...",
    ".VVMMMMMIJKMMMMNn..",
    "VUUGUUUUUGUUUUUGuun",
};
const ShapeArt art_elf_roof = { k_elf_roof_rows, 19, 3 };

static const char *const k_elf_roof_broken_rows[3] = {
    "...VVVVVVV.........",
    ".VVMMMMMIJK........",
    "VUUGUUUUUGUU.......",
};
const ShapeArt art_elf_roof_broken = { k_elf_roof_broken_rows, 19, 3 };

static const char *const k_elf_crate_rows[25] = {
    "NMDDDDDDDDDDDDDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "NMDDDdddddddddDDDVN",
    "MGMMMMMMMGMMMMMMMGN",
};
const ShapeArt art_elf_crate = { k_elf_crate_rows, 19, 25 };

static const char *const k_elf_bars_rows[25] = {
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "..J.............J..",
    "...................",
};
const ShapeArt art_elf_bars = { k_elf_bars_rows, 19, 25 };

static const char *const k_elf_rail_rows[25] = {
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "..IJJJJJJJJJJJJJI..",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
};
const ShapeArt art_elf_rail = { k_elf_rail_rows, 19, 25 };

static const char *const k_elf_lock_rows[25] = {
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    "...................",
    ".........K.........",
    "........IJK........",
    "........JkK........",
    "...................",
    "...................",
};
const ShapeArt art_elf_lock = { k_elf_lock_rows, 19, 25 };

static const WreckKey k_keys_0[] = {
    { 'A', 0xb47440 }, { 'B', 0x80482a }, { 'C', 0xd8323c }, { 'D', 0x2c4668 }, { 'G', 0xffe27a },
    { 'H', 0xff7a70 }, { 'I', 0xfff0b0 }, { 'J', 0xd8a840 }, { 'K', 0x8a6020 }, { 'M', 0x9c6434 },
    { 'N', 0x6c4020 }, { 'R', 0xd8323c }, { 'S', 0xc88a6a }, { 'T', 0x68d884 }, { 'U', 0x2ea058 },
    { 'V', 0xc88c50 }, { 'W', 0xfff8ee }, { 'b', 0x4c2818 }, { 'c', 0x92182c }, { 'd', 0x3e618a },
    { 'e', 0xffffff }, { 'g', 0xc8922c }, { 'h', 0xe08a34 }, { 'j', 0x94501c }, { 'k', 0x2a1420 },
    { 'm', 0x8a2c34 }, { 'n', 0x45260f }, { 'q', 0x92182c }, { 'r', 0xf48890 }, { 's', 0xf4c098 },
    { 't', 0xffdcba }, { 'u', 0x17603c }, { 'w', 0xc8c0d4 },
    { 0, 0 }
};

static const WreckKey k_keys_1[] = {
    { 'A', 0xb47440 }, { 'B', 0x80482a }, { 'C', 0x2c5cc0 }, { 'D', 0x2c4668 }, { 'G', 0xffe27a },
    { 'H', 0x6a9cf0 }, { 'I', 0xfff0b0 }, { 'J', 0xd8a840 }, { 'K', 0x8a6020 }, { 'M', 0x9c6434 },
    { 'N', 0x6c4020 }, { 'R', 0xd8323c }, { 'S', 0xc88a6a }, { 'T', 0x68d884 }, { 'U', 0x2ea058 },
    { 'V', 0xc88c50 }, { 'W', 0xfff8ee }, { 'b', 0x4c2818 }, { 'c', 0x1a3478 }, { 'd', 0x3e618a },
    { 'e', 0xffffff }, { 'g', 0xc8922c }, { 'h', 0xe08a34 }, { 'j', 0x94501c }, { 'k', 0x2a1420 },
    { 'm', 0x8a2c34 }, { 'n', 0x45260f }, { 'q', 0x92182c }, { 'r', 0xf48890 }, { 's', 0xf4c098 },
    { 't', 0xffdcba }, { 'u', 0x17603c }, { 'w', 0xc8c0d4 },
    { 0, 0 }
};

static const WreckKey k_keys_2[] = {
    { 'A', 0xb47440 }, { 'B', 0x80482a }, { 'C', 0x8a50d0 }, { 'D', 0x2c4668 }, { 'G', 0xffe27a },
    { 'H', 0xbc8cf0 }, { 'I', 0xfff0b0 }, { 'J', 0xd8a840 }, { 'K', 0x8a6020 }, { 'M', 0x9c6434 },
    { 'N', 0x6c4020 }, { 'R', 0xd8323c }, { 'S', 0xc88a6a }, { 'T', 0x68d884 }, { 'U', 0x2ea058 },
    { 'V', 0xc88c50 }, { 'W', 0xfff8ee }, { 'b', 0x4c2818 }, { 'c', 0x54288c }, { 'd', 0x3e618a },
    { 'e', 0xffffff }, { 'g', 0xc8922c }, { 'h', 0xe08a34 }, { 'j', 0x94501c }, { 'k', 0x2a1420 },
    { 'm', 0x8a2c34 }, { 'n', 0x45260f }, { 'q', 0x92182c }, { 'r', 0xf48890 }, { 's', 0xf4c098 },
    { 't', 0xffdcba }, { 'u', 0x17603c }, { 'w', 0xc8c0d4 },
    { 0, 0 }
};

static const WreckKey k_keys_3[] = {
    { 'A', 0xb47440 }, { 'B', 0x80482a }, { 'C', 0xe8801c }, { 'D', 0x2c4668 }, { 'G', 0xffe27a },
    { 'H', 0xffb860 }, { 'I', 0xfff0b0 }, { 'J', 0xd8a840 }, { 'K', 0x8a6020 }, { 'M', 0x9c6434 },
    { 'N', 0x6c4020 }, { 'R', 0xd8323c }, { 'S', 0xc88a6a }, { 'T', 0x68d884 }, { 'U', 0x2ea058 },
    { 'V', 0xc88c50 }, { 'W', 0xfff8ee }, { 'b', 0x4c2818 }, { 'c', 0xa04c0c }, { 'd', 0x3e618a },
    { 'e', 0xffffff }, { 'g', 0xc8922c }, { 'h', 0xe08a34 }, { 'j', 0x94501c }, { 'k', 0x2a1420 },
    { 'm', 0x8a2c34 }, { 'n', 0x45260f }, { 'q', 0x92182c }, { 'r', 0xf48890 }, { 's', 0xf4c098 },
    { 't', 0xffdcba }, { 'u', 0x17603c }, { 'w', 0xc8c0d4 },
    { 0, 0 }
};

const WreckKey *const k_elf_keys[VILLAGER_VARIANTS] = { k_keys_0, k_keys_1, k_keys_2, k_keys_3 };
