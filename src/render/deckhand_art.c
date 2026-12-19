/*
 * deckhand_art.[ch] - The trapped deckhands' hand-pixelled frames (see deckhand_art.h). Generated once from a preview tool and kept as data.
 */
#include "render/deckhand_art.h"

static const char *const k_sailor_trapped_rows[28] = {
    ".....NNNNNNN....",
    "....NBBBBBbBN...",
    "...NBBBBBBbbbN..",
    "..NNBBBBBBbbbN..",
    ".NbBBBBBBBBbBN..",
    ".NBNhoosssooNdN.",
    "..NhhSosssosNdN.",
    "..NhhSEessEeNN..",
    "...NhSEessEeN...",
    "....NSssSssNN...",
    "...NSNssSlNNSN..",
    "...NVVuSSSUUNN..",
    "..NuurwwwwwrUUN.",
    "..NVuRruuurUUUN.",
    "..NvvvRrwrwwwwN.",
    "..NVuVuRruUUUUN.",
    "..NVuvwrRrwwwwN.",
    "..NVuVruuRrUUUN.",
    "..NrrrrrqrrrrrN.",
    "..NssVuuruURssN.",
    "..NrrtttTrttrrN.",
    "...NNtqqTtttNN..",
    "....NtTtTtttN...",
    "....NrqrrRrrN...",
    "....NtttTtttN...",
    "...NOooooooOON..",
    "...NoooooooooN..",
    "....NNNNNNNNN...",
};
const ShapeArt art_sailor_trapped = { k_sailor_trapped_rows, 16, 28 };

static const char *const k_sailor_free_a_rows[28] = {
    ".....NNNNNNN....",
    "....NBBBBBbBN...",
    "..NNBBBBBBbbbNN.",
    ".NsNBBBBBBbbbNsN",
    "NsssBBBBBBBbBsss",
    "NssshhssssssNsss",
    "NssshSsessseNsss",
    ".NuVhSesesesNuUN",
    ".NuVhSssssssuUN.",
    "..NuVlssSssNuUN.",
    "..NuVNsmEEmuUN..",
    "...NuVuSSSUuUN..",
    "...NuVwwwwuUN...",
    "...NVVuuuuUUN...",
    "...NvvwwwwwwN...",
    "...NVVuuuuUUN...",
    "...NvvwwwwwwN...",
    "...NVVuuuuUUN...",
    "...NvvwwwwwwN...",
    "...NVVuuuuUUN...",
    "....NtttTtttN...",
    "....NtqqTtttN...",
    "....NtTtTtttN...",
    "....NttTTtttN...",
    "....NtttTtttN...",
    "...NOooooooOON..",
    "...NoooooooooN..",
    "....NNNNNNNNN...",
};
const ShapeArt art_sailor_free_a = { k_sailor_free_a_rows, 16, 28 };

static const char *const k_sailor_free_b_rows[28] = {
    ".....NNNNNNN....",
    "....NBBBBBbBN...",
    "..NNBBBBBBbbbN..",
    ".NsNBBBBBBbbbN..",
    "NsssBBBBBBBbBN..",
    "NssshhssssssN...",
    "NssshSsessseN...",
    ".NuVhSesesesN...",
    ".NuVhSssssssN...",
    "..NuVlssSssNlN..",
    "..NuVNsmEEmNN...",
    "...NuVuSSSUUN...",
    "...NuVwwwwwUN...",
    "...NVVuuuuUuUN..",
    "...NvvwwwwwwuN..",
    "...NVVuuuuUUuUN.",
    "...NvvwwwwwwNuN.",
    "...NVVuuuuUUNuUN",
    "...NvvwwwwwwNNss",
    "...NVVuuuuUUNNss",
    "....NtttTtttNNss",
    "....NtqqTtttN.NN",
    "....NtTtTtttN...",
    "....NttTTtttN...",
    "....NtttTtttN...",
    "...NOooooooOON..",
    "...NoooooooooN..",
    "....NNNNNNNNN...",
};
const ShapeArt art_sailor_free_b = { k_sailor_free_b_rows, 16, 28 };

static const char *const k_net_whole_rows[36] = {
    "..........gfgg..........",
    "...........Rq...........",
    "...........Rr...........",
    "...........Rq...........",
    ".........RrRrr..........",
    "........R..Rqr.r........",
    "......R...qqqq..r.......",
    ".....R.R..RqqR...qr.....",
    "....R...R.r...r.q..r....",
    ".R.R.....q.....q.....qr.",
    ".RR.R...R.r...r.r...q.r.",
    ".R...R.R...r.r...r.q..r.",
    ".R....R.....q.....q...r.",
    ".R...R.R...r.r...q.r..r.",
    ".RR.R...R.r...r.q...r.r.",
    ".R.R.....q.....q.....qr.",
    ".RR.R...R.r...r.r...q.r.",
    ".R...R.R...r.r...r.q..r.",
    ".R....R.....q.....q...r.",
    ".R...R.R...r.r...q.r..r.",
    ".RR.R...R.r...r.q...r.r.",
    ".R.R.....q.....q.....qr.",
    ".RR.R...R.r...r.r...q.r.",
    ".R...R.R...r.r...r.q..r.",
    ".R....R.....q.....q...r.",
    ".R...R.R...r.r...q.r..r.",
    ".RR.R...R.r...r.q...r.r.",
    ".R.R.....q.....q.....qr.",
    ".RR.R...R.r...r.r...q.r.",
    ".R...R.R...r.r...r.q..r.",
    "...R..R.....q.....q.r...",
    "....RR.R...r.r...qr.....",
    "......R.R.r...r.qr......",
    ".......R.q.....r........",
    ".........Rr...r.........",
    "........................",
};
const ShapeArt art_net_whole = { k_net_whole_rows, 24, 36 };

static const char *const k_net_torn_rows[36] = {
    "..........gfgg..........",
    "...........Rq...........",
    "...........Rr...........",
    "...........Rq...........",
    ".........RrRr...........",
    "........R..Rqr..........",
    "......R...qqqq..r.......",
    ".....R.R..RqqR....r.....",
    "....R.....r...r....r....",
    ".R.......q...........qr.",
    ".R..R...R.......r...q.r.",
    ".R.....R...r.......q....",
    ".R....R...........q...r.",
    ".R...R.......r...q....r.",
    ".R..R...R.......q...r.r.",
    ".R.R...........q......r.",
    ".RR.......r...r.......r.",
    ".R...R.......r...r....r.",
    "............q.........r.",
    ".R.....R...r.......r..r.",
    ".RR.......r...r.......rr",
    ".R.......q...........q.r",
    ".R..R...R.......r...q.r.",
    ".R.....R...r.......q..r.",
    ".r....R...........q...r.",
    ".r...R.......r...q....r.",
    "rR..R...R.......q...r.q.",
    "rR.R...........q......r.",
    "r.R.......r...r.......r.",
    ".R...R.......r...r....r.",
    "...R........q...........",
    "....R..R...r......r.....",
    "......R...r...r..r......",
    ".......R.q.....r........",
    ".........R....r.........",
    "........................",
};
const ShapeArt art_net_torn = { k_net_torn_rows, 24, 36 };

static const char *const k_remnants_rows[6] = {
    "......................",
    "......................",
    ".....q................",
    "...q..rrR........rr...",
    "..rrrr..RRR..rqrrq....",
    "......RR...rr..rrrrrr.",
};
const ShapeArt art_remnants = { k_remnants_rows, 22, 6 };

const WreckKey k_deckhand_keys_0[] = {
    { 'B', 0xd0303a }, { 'E', 0xffffff }, { 'N', 0x1a1210 }, { 'O', 0x5a4630 }, { 'R', 0x7a6038 }, { 'S', 0xc88e6c }, { 'T', 0x4a3222 },
    { 'U', 0x4c86c0 }, { 'V', 0x1c3c6c }, { 'b', 0xff6a6a }, { 'd', 0x9ad8ff }, { 'e', 0x1a1210 }, { 'f', 0xfff0c8 }, { 'g', 0xe0b848 },
    { 'h', 0x2a1a10 }, { 'l', 0xff9a8a }, { 'm', 0x7a2a2a }, { 'o', 0x3a2a1e }, { 'q', 0xe8d49a }, { 'r', 0xb89c62 }, { 's', 0xf4c8a0 },
    { 't', 0x6a4a34 }, { 'u', 0x2c5c94 }, { 'v', 0xc8ccc8 }, { 'w', 0xf4f4ec }, { 'x', 0xd0303a }, { 'y', 0xf8e48c }, { 0, 0 }
};

const WreckKey k_deckhand_keys_1[] = {
    { 'B', 0x2a78c0 }, { 'E', 0xffffff }, { 'N', 0x1a1210 }, { 'O', 0x5a4630 }, { 'R', 0x7a6038 }, { 'S', 0xd49a78 }, { 'T', 0x343e4a },
    { 'U', 0x4c86c0 }, { 'V', 0x1c3c6c }, { 'b', 0x5ac8ff }, { 'd', 0x9ad8ff }, { 'e', 0x1a1210 }, { 'f', 0xfff0c8 }, { 'g', 0xe0b848 },
    { 'h', 0xd88a30 }, { 'l', 0xff9a8a }, { 'm', 0x7a2a2a }, { 'o', 0x3a2a1e }, { 'q', 0xe8d49a }, { 'r', 0xb89c62 }, { 's', 0xf8d4b0 },
    { 't', 0x4a5a6a }, { 'u', 0x2c5c94 }, { 'v', 0xc8ccc8 }, { 'w', 0xf4f4ec }, { 'x', 0xd0303a }, { 'y', 0xf8e48c }, { 0, 0 }
};

const WreckKey k_deckhand_keys_2[] = {
    { 'B', 0xd8a020 }, { 'E', 0xffffff }, { 'N', 0x1a1210 }, { 'O', 0x5a4630 }, { 'R', 0x7a6038 }, { 'S', 0xb87c58 }, { 'T', 0x3c2428 },
    { 'U', 0x4c86c0 }, { 'V', 0x1c3c6c }, { 'b', 0xffe070 }, { 'd', 0x9ad8ff }, { 'e', 0x1a1210 }, { 'f', 0xfff0c8 }, { 'g', 0xe0b848 },
    { 'h', 0x9a9aa4 }, { 'l', 0xff9a8a }, { 'm', 0x7a2a2a }, { 'o', 0x3a2a1e }, { 'q', 0xe8d49a }, { 'r', 0xb89c62 }, { 's', 0xe8b890 },
    { 't', 0x5a3a40 }, { 'u', 0x2c5c94 }, { 'v', 0xc8ccc8 }, { 'w', 0xf4f4ec }, { 'x', 0xd0303a }, { 'y', 0xf8e48c }, { 0, 0 }
};

const WreckKey k_deckhand_keys_3[] = {
    { 'B', 0x3a9a5a }, { 'E', 0xffffff }, { 'N', 0x1a1210 }, { 'O', 0x5a4630 }, { 'R', 0x7a6038 }, { 'S', 0xa86e48 }, { 'T', 0x4a3e26 },
    { 'U', 0x4c86c0 }, { 'V', 0x1c3c6c }, { 'b', 0x9af0a0 }, { 'd', 0x9ad8ff }, { 'e', 0x1a1210 }, { 'f', 0xfff0c8 }, { 'g', 0xe0b848 },
    { 'h', 0x5a3820 }, { 'l', 0xff9a8a }, { 'm', 0x7a2a2a }, { 'o', 0x3a2a1e }, { 'q', 0xe8d49a }, { 'r', 0xb89c62 }, { 's', 0xd8a070 },
    { 't', 0x6a5a3a }, { 'u', 0x2c5c94 }, { 'v', 0xc8ccc8 }, { 'w', 0xf4f4ec }, { 'x', 0xd0303a }, { 'y', 0xf8e48c }, { 0, 0 }
};

const WreckKey *const k_deckhand_keys[4] = { k_deckhand_keys_0, k_deckhand_keys_1, k_deckhand_keys_2, k_deckhand_keys_3 };
