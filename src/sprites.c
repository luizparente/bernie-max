#include "sprites.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "config.h"

/* ------------------------------------------------------------------------
 * Palette. Every art glyph maps to one colour; '.' is transparent.
 * ---------------------------------------------------------------------- */

typedef struct PaletteEntry {
    char key;
    uint32_t rgb;
} PaletteEntry;

static const PaletteEntry k_palette[] = {
    { 'K', 0x1b1018 },  /* outline */
    { 'H', 0x8a5a2b },  /* hair, brown */
    { 'h', 0x58341a },  /* hair shadow */
    { 'S', 0xffe9dc },  /* skin, white */
    { 's', 0xe9b8a2 },  /* skin shade */
    { 'E', 0x5b3414 },  /* eyes, brown */
    { 'W', 0xffffff },  /* white */
    { 'M', 0xc65f58 },  /* mouth */
    { 'R', 0xe0352b },  /* red (presents, flag) */
    { 'r', 0x9c1f27 },  /* red shade */
    { 'N', 0x2e8b40 },  /* Bernie's shirt, green */
    { 'n', 0x1d5e2f },  /* shirt shade */
    { 'L', 0x45434d },  /* Bernie's belt, dark grey */
    { 'T', 0xc8b27c },  /* Bernie's pants, khaki */
    { 't', 0x9c8856 },  /* pants shade */
    { 'Y', 0xffd23f },  /* yellow (ribbons, goal star) */
    { 'y', 0xc8922a },  /* yellow shade */
    { 'B', 0x38343f },  /* shoes, black (lifted a little off the outline) */
    { 'b', 0x1f1b25 },  /* shoe soles */

    { 'w', 0xf1f6ff },  /* snow */
    { 'c', 0xb4cdee },  /* snow shade */
    { 'd', 0x7b5036 },  /* dirt */
    { 'D', 0x57361f },  /* dirt dark */
    { 'e', 0x97683f },  /* dirt light */
    { 'i', 0xa9c4e6 },  /* ice brick light */
    { 'I', 0x7fa0cc },  /* ice brick */
    { 'J', 0x4a6592 },  /* ice brick mortar */
    { 'G', 0x2f9a4a },  /* ribbon / holly green */
};

static bool palette_lookup(char key, uint32_t *rgb)
{
    for (size_t i = 0; i < sizeof k_palette / sizeof k_palette[0]; i++) {
        if (k_palette[i].key == key) {
            *rgb = k_palette[i].rgb;
            return true;
        }
    }
    return false;
}

/* ------------------------------------------------------------------------
 * ASCII bitmaps
 * ---------------------------------------------------------------------- */

typedef struct Bitmap {
    int rows;
    const char *const *lines;   /* all the same length */
} Bitmap;

#define BITMAP(name, ...)                                                    \
    static const char *const name##_lines[] = { __VA_ARGS__ };               \
    static const Bitmap name = {                                             \
        (int)(sizeof name##_lines / sizeof name##_lines[0]), name##_lines }

/* ---- Bernie: head (14x12), facing right -------------------------------- */
BITMAP(k_head,
    "....KKKKKK....",
    "..KKHHHHHHKK..",
    ".KHHhHHHHHHHK.",
    "KHHHHHHHHHHHHK",
    "KHHHHhHHHHHHHK",
    "KHHHSSSSShhhSK",
    "KHHSSSSSSWESSK",
    "KHsSSSSSSEESSK",
    "KHssSSSSSEESSK",
    ".KHHSSSSSSSSK.",
    "..KKSSSSSMMKK.",
    "....KKKKKK....");

/* ---- Bernie: torsos (12 wide unless noted, 6 tall) --------------------- */
/*
 * Idle torso (also used while walking). The arms hang down the sides: a short
 * green sleeve at the shoulder, then a 2px skin forearm and hand level with
 * the hips. The skin against the green shirt and khaki pants sets them off
 * from the body.
 */
BITMAP(k_torso_idle,
    ".KNNNNNNNNK.",
    "KnNNNNNNNNnK",
    "KNNNNNNNNNNK",
    "KSSnLLLLnSSK",
    "KSSTTTTTTSSK",
    ".KKtTTTTtKK.");

/*
 * Walking torsos: the idle torso with its arms swung one pixel, one hand up and
 * the other down, so the arms follow the stride. They are 7 rows tall: the
 * lowered hand's outline dips onto the first row of the legs.
 */
BITMAP(k_torso_swing_a,
    ".KNNNNNNNNK.",
    "KnNNNNNNNNnK",
    "KSSNNNNNNNNK",
    "KSSnLLLLnNNK",
    "KKKTTTTTTSSK",
    "...tTTTTtSSK",
    ".........KK.");

BITMAP(k_torso_swing_b,
    ".KNNNNNNNNK.",
    "KnNNNNNNNNnK",
    "KNNNNNNNNSSK",
    "KNNnLLLLnSSK",
    "KSSTTTTTTKKK",
    "KSStTTTTt...",
    ".KK.........");

BITMAP(k_torso_jump,
    ".KNNNNNNNNK.",
    "KSKNNNNNNKSK",
    "KSKNNNNNNKSK",
    ".KnLLLLLLnK.",
    ".KTTTTTTTTK.",
    ".KttTTTTttK.");

/* Uppercut: the right arm is a separate layer (k_arm_up); this torso has none. */
BITMAP(k_torso_up,
    ".KNNNNNNNNK.",
    "KSKNNNNNNNNK",
    "KSKNNNNNNNNK",
    ".KnLLLLLLnK.",
    ".KTTTTTTTTK.",
    ".KttTTTTttK.");

/*
 * Uppercut arm, 5 wide and 10 tall, placed at row 2 so its sleeve ends right
 * on top of the torso: a small clenched fist, a slim forearm in front of the
 * head, and a green sleeve at the raised shoulder.
 */
BITMAP(k_arm_up,
    "KKKKK",
    "KSSSK",
    "KSsSK",
    "KSSSK",
    ".KSsK",
    ".KSsK",
    ".KSsK",
    ".KNnK",
    ".KNnK",
    ".KNnK");

/*
 * Punch torso: no arms of its own. In profile the far arm is hidden behind the
 * body and the near one is the punching arm (k_arm_fwd), so nothing but the
 * punch may stick out of the shoulders.
 */
BITMAP(k_torso_punch,
    ".KNNNNNNNNK.",
    "KNNNNNNNNNNK",
    "KNNNNNNNNNNK",
    ".KnLLLLLLnK.",
    ".KTTTTTTTTK.",
    ".KttTTTTttK.");

/*
 * Forward punch arm, 12 wide and 5 tall: the uppercut arm (k_arm_up) turned 90
 * degrees clockwise, with a slightly longer forearm. The sleeve sits at the
 * shoulder on the left and the clenched fist leads on the right. It is a
 * separate layer over the torso, as in the uppercut. Its first three columns
 * have no outline, so the sleeve melts into the chest (its shaded underside
 * also hides the belt) and the arm seems to come out from under the shoulder;
 * the outline starts where it leaves the body.
 */
BITMAP(k_arm_fwd,
    "........KKKK",
    "...KKKKKSSSK",
    "NNNSSSSSSsSK",
    "NNNsssssSSSK",
    "nnnKKKKKKKKK");

/*
 * Snow cycle arms. Bending over, the near arm hangs forward and down from the
 * shoulder toward the snow (k_arm_bend, 9x8, at 14,14); in the scoop it reaches
 * the ground and the hand closes on a lump of snow (k_arm_scoop, 9x9, at 14,15).
 */
BITMAP(k_arm_bend,
    "..KNNK...",
    "..KNNNK..",
    "...KSSK..",
    "...KSsK..",
    "....KSSK.",
    "....KSSK.",
    ".....KSSK",
    "......KKK");

BITMAP(k_arm_scoop,
    "..KNNK...",
    "..KNNNK.c",
    "...KSSK..",
    "...KSsK.w",
    "....KSSK.",
    "....KSSSK",
    "...cKKSKc",
    "..cwwKKcw",
    ".cwWwwwwc");

/*
 * Wind-up: the arm is cocked back, the fist holding the snowball up behind the
 * head (9x9, at 0,5; drawn before the head so the ball tucks in behind it).
 */
BITMAP(k_arm_wind,
    ".cccc....",
    "cwWWwc...",
    "cwWwwwc..",
    "cwwwwwcKK",
    ".ccwwKSSK",
    "...cKSSK.",
    "....KSSK.",
    "....KNNK.",
    ".....KNNK");

/*
 * Throwing arm, 12 wide and 7 tall: the punching arm (k_arm_fwd) with the
 * forearm climbing 2 pixels in 12, about 10 degrees, the way the ball will
 * fly. Its sleeve sits where the punch arm's does (9,9 puts it on the
 * shoulder) and the fist is two rows higher.
 */
BITMAP(k_arm_throw,
    "........KKKK",
    "........SSSK",
    "....KKKKSsSK",
    "...KSSSSSSSK",
    "NNNSssssKKKK",
    "NNNsKKKK....",
    "nnnK........");

/* ---- Bernie: legs (12 wide, 6 tall) ------------------------------------ */
BITMAP(k_legs_stand,
    ".KTTTKKTTTK.",
    ".KTTTKKTTTK.",
    ".KTTTKKTTTK.",
    ".KBBBKKBBBK.",
    "KBBBBKKBBBBK",
    "KbbbbKKbbbbK");

/*
 * Walking legs are the standing legs (same 3px khaki legs, same shoes and soles)
 * pulled one pixel apart in a stride, so a walking Bernie is recognisably the
 * standing one. They are 14 wide, one pixel more than the body on each side.
 * In stride_a the left leg trails with its foot lifted one row; stride_b is its
 * mirror. The passing frame between them is simply the standing legs.
 */
BITMAP(k_legs_stride_a,
    "..KTTTKKTTTK..",
    ".KTTTK..KTTTK.",
    ".KBBBK..KTTTK.",
    "KBBBBK..KBBBK.",
    "KbbbbK..KBBBBK",
    "........KbbbbK");

BITMAP(k_legs_stride_b,
    "..KTTTKKTTTK..",
    ".KTTTK..KTTTK.",
    ".KTTTK..KBBBK.",
    ".KBBBK..KBBBBK",
    "KBBBBK..KbbbbK",
    "KbbbbK........");

BITMAP(k_legs_jump,
    ".KTTTTTTTTK.",
    ".KTTTKKTTTK.",
    "KTTTK..KTTTK",
    "KBBBK..KBBBK",
    "KBBBK..KbbbK",
    "KbbbK.......");

/* ---- Bernie: crouched body (12x6) and low punch arm (8x4) -------------- */
BITMAP(k_duck_body,
    ".KNNNNNNNNK.",
    "KNNNNNNNNNNK",
    "KNLLLLLLLLNK",
    "KTTTTTTTTTTK",
    "KBBBBKKBBBBK",
    "KbbbbKKbbbbK");

/*
 * Duck shuffle: the crouched body with one boot lifted off its sole, then the
 * other, the same way the walking legs lift a foot.
 */
BITMAP(k_duck_body_a,
    ".KNNNNNNNNK.",
    "KNNNNNNNNNNK",
    "KNLLLLLLLLNK",
    "KTTTTTTTTTTK",
    "KBBBBKKBBBBK",
    "......KbbbbK");

BITMAP(k_duck_body_b,
    ".KNNNNNNNNK.",
    "KNNNNNNNNNNK",
    "KNLLLLLLLLNK",
    "KTTTTTTTTTTK",
    "KBBBBKKBBBBK",
    "KbbbbK......");

/* ---- Tiles (16x16) ------------------------------------------------------ */
BITMAP(k_tile_ground_top,
    "wwwwwwwwwwwwwwww",
    "wwwwwwwwwwwwwwww",
    "WWWwwwwwwWWwwwww",
    "wwwwwwwwwwwwwwww",
    "cwwwwcwwwwwwcwww",
    "ccwwccccwwwwccwc",
    "dcccdDddcccdddcc",
    "dddddeddddDdddde",
    "dedddddDdddeddDd",
    "dddDddddedddddDd",
    "DddddedddddDdddd",
    "dddeddddDdddeddd",
    "ddddddedddddddDd",
    "DddDdddddeddddde",
    "dddddDddddddDddd",
    "dedddddeddddddde");

BITMAP(k_tile_ground,
    "dddddeddddDdddde",
    "dedddddDdddeddDd",
    "dddDddddedddddDd",
    "DddddedddddDdddd",
    "dddeddddDdddeddd",
    "ddddddedddddddDd",
    "DddDdddddeddddde",
    "dddddDddddddDddd",
    "dedddddeddddddde",
    "dddDddddedddDddd",
    "ddeddddddDddddDd",
    "DdddddeddddedddD",
    "dddDdddddddddedd",
    "ddddeddDddddddDd",
    "dedddddddeddDddd",
    "dddddeddddDdddde");

BITMAP(k_tile_brick,
    "JJJJJJJJJJJJJJJJ",
    "iiiiiiiJiiiiiiiJ",
    "iIIIIIIJiIIIIIIJ",
    "iIIIIIIJiIIIIIIJ",
    "iIIIIIIJiIIIIIIJ",
    "iIIIIIIJiIIIIIIJ",
    "IIIIIIIJIIIIIIIJ",
    "JJJJJJJJJJJJJJJJ",
    "iiiJiiiiiiiJiiii",
    "iIIJiIIIIIIJiIII",
    "iIIJiIIIIIIJiIII",
    "iIIJiIIIIIIJiIII",
    "iIIJiIIIIIIJiIII",
    "IIIJIIIIIIIJIIII",
    "JJJJJJJJJJJJJJJJ",
    "JJJJJJJJJJJJJJJJ");

BITMAP(k_tile_present,
    "rrrrrrrrrrrrrrrr",
    "rRRRRRYGGYRRRRRr",
    "rRWRRYGyyGYRRRRr",
    "rRRRRRRYYRRRRRRr",
    "rRRRRRRYYRRRRRRr",
    "rRRRRRRYYRRRRRRr",
    "rRRRRRRYYRRRRRRr",
    "rYYYYYYYYYYYYYYr",
    "ryyyyyyyyyyyyyyr",
    "rRRRRRRYyRRRRRRr",
    "rRRRRRRYyRRRRRRr",
    "rRRRRRRYyRRRRRRr",
    "rRRRRRRYyRRRRRrr",
    "rRRRRRRYyRRRRrrr",
    "rRRRRRRYyRRrrrrr",
    "rrrrrrrrrrrrrrrr");

/* ---- Goal pole (16x16 tiles) -------------------------------------------- */
/* A candy-cane pole: two-tile stripes that run diagonally round it. */
BITMAP(k_goal_pole,
    "......KRRK......",
    "......KRWK......",
    "......KWWK......",
    "......KWRK......",
    "......KRRK......",
    "......KRWK......",
    "......KWWK......",
    "......KWRK......",
    "......KRRK......",
    "......KRWK......",
    "......KWWK......",
    "......KWRK......",
    "......KRRK......",
    "......KRWK......",
    "......KWWK......",
    "......KWRK......");

/* The top: a gold star above the pole and a holly-green flag on it. */
BITMAP(k_goal_top,
    ".......KK.......",
    "......KYYK......",
    ".....KYYYYK.....",
    "..KKKYYWYYKKK...",
    "..KYYYYYYYYYYK..",
    "...KYYYYYYYYK...",
    "....KyYYYYyK....",
    ".....KYKKYK.....",
    "......KKKRRKKKK.",
    "......KRRKGGGGKK",
    "......KRWKGGGGGK",
    "......KWWKGGGGKK",
    "......KWRKGGKK..",
    "......KRRKKK....",
    "......KRWK......",
    "......KWWK......");

/* ---- Snowball and its burst (8x8) -------------------------------------- */
BITMAP(k_snowball,
    "..cccc..",
    ".cwWWwc.",
    "cwWWwwwc",
    "cwWwwwwc",
    "cwwwwwcc",
    "cwwwwccc",
    ".ccccce.",
    "..cccc..");

BITMAP(k_burst_0,
    "..w..w..",
    ".w.ww.w.",
    "..wwWw..",
    ".wwWWww.",
    "..wwww..",
    ".w.ww.w.",
    "..w..w..",
    "........");

BITMAP(k_burst_1,
    "w......w",
    "..w..w..",
    "...ww...",
    ".w....w.",
    "...ww...",
    "..w..w..",
    "w......w",
    "........");

/* ------------------------------------------------------------------------
 * Sprite definitions: each sprite is a stack of bitmaps drawn in order.
 * ---------------------------------------------------------------------- */

#define MAX_LAYERS 5

typedef struct Layer {
    const Bitmap *bitmap;
    int x;
    int y;
} Layer;

typedef struct SpriteDef {
    int w;
    int h;
    int layer_count;
    Layer layers[MAX_LAYERS];
} SpriteDef;

/*
 * Bernie's cell is 24x24 with his 12px-wide body in columns 6..17, so a
 * frame lines up with his hitbox when drawn centred on it. The head leans
 * one pixel toward the facing direction (x = 6 -> columns 6..19).
 */
#define PLAYER_CELL SPRITE_PLAYER_SIZE
#define HEAD_X 6
#define BODY_X 6

/* Standing frames: legs at y=18, torso at y=12, head at the top. */
#define STANDING(legs, torso, torso_x, head_y)                               \
    { PLAYER_CELL, PLAYER_CELL, 3, {                                         \
        { &(legs), BODY_X, 18 },                                             \
        { &(torso), (torso_x), 12 },                                         \
        { &k_head, HEAD_X, (head_y) } } }

/* Walking frames: like STANDING, with the 14px-wide stride legs. */
#define WALKING(legs, torso, head_y)                                         \
    { PLAYER_CELL, PLAYER_CELL, 3, {                                         \
        { &(legs), BODY_X - 1, 18 },                                         \
        { &(torso), BODY_X + 1, 12 },                                        \
        { &k_head, HEAD_X, (head_y) } } }

/* Punching while walking: the punch pose over the stride legs. */
#define PUNCH_WALKING(legs)                                                  \
    { PLAYER_CELL, PLAYER_CELL, 4, {                                         \
        { &(legs), BODY_X - 1, 18 },                                         \
        { &k_torso_punch, BODY_X, 12 },                                      \
        { &k_head, HEAD_X, 0 },                                              \
        { &k_arm_fwd, 9, 11 } } }

/* The same, crouched. */
#define PUNCH_DUCK_WALKING(body)                                             \
    { PLAYER_CELL, PLAYER_CELL, 3, {                                         \
        { &(body), BODY_X, 18 },                                             \
        { &k_head, HEAD_X, 8 },                                              \
        { &k_arm_fwd, 9, 16 } } }

static const SpriteDef k_sprite_defs[SPRITE_COUNT] = {
    [SPRITE_PLAYER_IDLE]      = STANDING(k_legs_stand,    k_torso_idle,  BODY_X, 0),
    [SPRITE_PLAYER_WALK_0]    = WALKING(k_legs_stride_a, k_torso_swing_a, 0),
    [SPRITE_PLAYER_WALK_1]    = STANDING(k_legs_stand,    k_torso_idle,  BODY_X, 1),
    [SPRITE_PLAYER_WALK_2]    = WALKING(k_legs_stride_b, k_torso_swing_b, 0),
    [SPRITE_PLAYER_JUMP]      = STANDING(k_legs_jump,     k_torso_jump,  BODY_X, 0),
    /* Punches: the uppercut's construction, with the arm turned to the front
     * and a torso that shows no other arm. */
    [SPRITE_PLAYER_PUNCH]     = { PLAYER_CELL, PLAYER_CELL, 4, {
        { &k_legs_stand, BODY_X, 18 },
        { &k_torso_punch, BODY_X, 12 },
        { &k_head, HEAD_X, 0 },
        { &k_arm_fwd, 9, 11 } } },
    [SPRITE_PLAYER_PUNCH_WALK_0] = PUNCH_WALKING(k_legs_stride_a),
    [SPRITE_PLAYER_PUNCH_WALK_1] = PUNCH_WALKING(k_legs_stride_b),
    [SPRITE_PLAYER_PUNCH_AIR] = { PLAYER_CELL, PLAYER_CELL, 4, {
        { &k_legs_jump, BODY_X, 18 },
        { &k_torso_punch, BODY_X, 12 },
        { &k_head, HEAD_X, 0 },
        { &k_arm_fwd, 9, 11 } } },

    /* Snow cycle. Leaning down the head and torso drop and push forward; the
     * ball is the 8px snowball bitmap just behind the fist, where it will
     * leave. */
    [SPRITE_PLAYER_SNOW_BEND] = { PLAYER_CELL, PLAYER_CELL, 4, {
        { &k_legs_stand, BODY_X, 18 },
        { &k_torso_punch, BODY_X + 1, 13 },
        { &k_head, HEAD_X + 2, 2 },
        { &k_arm_bend, 14, 14 } } },
    [SPRITE_PLAYER_SNOW_SCOOP] = { PLAYER_CELL, PLAYER_CELL, 4, {
        { &k_legs_stand, BODY_X, 18 },
        { &k_torso_punch, BODY_X + 1, 14 },
        { &k_head, HEAD_X + 3, 4 },
        { &k_arm_scoop, 14, 15 } } },
    [SPRITE_PLAYER_SNOW_WIND] = { PLAYER_CELL, PLAYER_CELL, 4, {
        { &k_legs_stand, BODY_X, 18 },
        { &k_torso_punch, BODY_X, 12 },
        { &k_arm_wind, 0, 5 },
        { &k_head, HEAD_X, 0 } } },
    [SPRITE_PLAYER_SNOW_SWING] = { PLAYER_CELL, PLAYER_CELL, 5, {
        { &k_legs_stand, BODY_X, 18 },
        { &k_torso_punch, BODY_X, 12 },
        { &k_head, HEAD_X, 0 },
        { &k_snowball, 16, 8 },
        { &k_arm_throw, 9, 9 } } },
    [SPRITE_PLAYER_SNOW_THROW] = { PLAYER_CELL, PLAYER_CELL, 4, {
        { &k_legs_stand, BODY_X, 18 },
        { &k_torso_punch, BODY_X, 12 },
        { &k_head, HEAD_X, 0 },
        { &k_arm_throw, 9, 9 } } },

    /* Uppercut: the head shrugs 3px down into the raised shoulder and the
     * small fist (drawn last, in front) rises just above it, flush with the
     * top of the hitbox where it meets the block. */
    [SPRITE_PLAYER_UPPERCUT] = { PLAYER_CELL, PLAYER_CELL, 4, {
        { &k_legs_jump, BODY_X, 18 },
        { &k_torso_up, BODY_X, 12 },
        { &k_head, HEAD_X, 3 },
        { &k_arm_up, 8, 2 } } },

    /* Ducking: a 16px-tall box, so everything sits in the bottom 16 rows. */
    [SPRITE_PLAYER_DUCK] = { PLAYER_CELL, PLAYER_CELL, 2, {
        { &k_duck_body, BODY_X, 18 },
        { &k_head, HEAD_X, 8 } } },
    [SPRITE_PLAYER_DUCK_WALK_0] = { PLAYER_CELL, PLAYER_CELL, 2, {
        { &k_duck_body_a, BODY_X, 18 },
        { &k_head, HEAD_X, 8 } } },
    [SPRITE_PLAYER_DUCK_WALK_1] = { PLAYER_CELL, PLAYER_CELL, 2, {
        { &k_duck_body_b, BODY_X, 18 },
        { &k_head, HEAD_X, 8 } } },
    [SPRITE_PLAYER_PUNCH_DUCK_WALK_0] = PUNCH_DUCK_WALKING(k_duck_body_a),
    [SPRITE_PLAYER_PUNCH_DUCK_WALK_1] = PUNCH_DUCK_WALKING(k_duck_body_b),
    [SPRITE_PLAYER_PUNCH_DUCK] = { PLAYER_CELL, PLAYER_CELL, 3, {
        { &k_duck_body, BODY_X, 18 },
        { &k_head, HEAD_X, 8 },
        { &k_arm_fwd, 9, 16 } } },

    [SPRITE_TILE_GROUND_TOP] = { TILE_SIZE, TILE_SIZE, 1, { { &k_tile_ground_top, 0, 0 } } },
    [SPRITE_TILE_GROUND]     = { TILE_SIZE, TILE_SIZE, 1, { { &k_tile_ground, 0, 0 } } },
    [SPRITE_TILE_BRICK]      = { TILE_SIZE, TILE_SIZE, 1, { { &k_tile_brick, 0, 0 } } },
    [SPRITE_TILE_PRESENT]    = { TILE_SIZE, TILE_SIZE, 1, { { &k_tile_present, 0, 0 } } },
    [SPRITE_GOAL_TOP]        = { TILE_SIZE, TILE_SIZE, 1, { { &k_goal_top, 0, 0 } } },
    [SPRITE_GOAL_POLE]       = { TILE_SIZE, TILE_SIZE, 1, { { &k_goal_pole, 0, 0 } } },

    [SPRITE_SNOWBALL] = { 8, 8, 1, { { &k_snowball, 0, 0 } } },
    [SPRITE_BURST_0]  = { 8, 8, 1, { { &k_burst_0, 0, 0 } } },
    [SPRITE_BURST_1]  = { 8, 8, 1, { { &k_burst_1, 0, 0 } } },
};

/* ------------------------------------------------------------------------
 * Software drawing onto SDL surfaces
 * ---------------------------------------------------------------------- */

#define ATLAS_WIDTH 256

static void put_pixel(SDL_Surface *surface, int x, int y, uint32_t rgb)
{
    if (x < 0 || y < 0 || x >= surface->w || y >= surface->h) {
        return;
    }
    Uint8 *row = (Uint8 *)surface->pixels + (size_t)y * (size_t)surface->pitch;
    const Uint32 color = SDL_MapRGBA(surface->format,
                                     (Uint8)(rgb >> 16), (Uint8)(rgb >> 8),
                                     (Uint8)rgb, 255);
    memcpy(row + (size_t)x * sizeof color, &color, sizeof color);
}

static void fill_rect(SDL_Surface *surface, int x, int y, int w, int h,
                      uint32_t rgb)
{
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            put_pixel(surface, px, py, rgb);
        }
    }
}

static bool blit_bitmap(SDL_Surface *surface, const Bitmap *bitmap,
                        int dst_x, int dst_y)
{
    const size_t width = strlen(bitmap->lines[0]);

    for (int row = 0; row < bitmap->rows; row++) {
        const char *line = bitmap->lines[row];
        if (strlen(line) != width) {
            fprintf(stderr, "sprite art error: row %d is %zu wide, expected %zu"
                    " (\"%s\")\n", row, strlen(line), width, line);
            return false;
        }
        for (size_t col = 0; col < width; col++) {
            uint32_t rgb;
            if (line[col] == '.') {
                continue;
            }
            if (!palette_lookup(line[col], &rgb)) {
                fprintf(stderr, "sprite art error: unknown glyph '%c'\n",
                        line[col]);
                return false;
            }
            put_pixel(surface, dst_x + (int)col, dst_y + row, rgb);
        }
    }
    return true;
}

static SDL_Surface *create_surface(int w, int h)
{
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(
        0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
    if (surface == NULL) {
        fprintf(stderr, "SDL_CreateRGBSurface failed: %s\n", SDL_GetError());
        return NULL;
    }
    SDL_FillRect(surface, NULL, 0);     /* fully transparent */
    return surface;
}

/* Places every sprite left-to-right, wrapping rows; returns atlas height. */
static int layout_atlas(SDL_Rect rects[SPRITE_COUNT])
{
    int x = 0;
    int y = 0;
    int row_height = 0;

    for (int id = 0; id < SPRITE_COUNT; id++) {
        const SpriteDef *def = &k_sprite_defs[id];
        if (x + def->w > ATLAS_WIDTH) {
            x = 0;
            y += row_height;
            row_height = 0;
        }
        rects[id] = (SDL_Rect){ x, y, def->w, def->h };
        x += def->w;
        row_height = def->h > row_height ? def->h : row_height;
    }
    return y + row_height;
}

static SDL_Surface *build_atlas_surface(SDL_Rect rects[SPRITE_COUNT])
{
    SDL_Surface *surface = create_surface(ATLAS_WIDTH, layout_atlas(rects));
    if (surface == NULL) {
        return NULL;
    }

    for (int id = 0; id < SPRITE_COUNT; id++) {
        const SpriteDef *def = &k_sprite_defs[id];
        if (def->layer_count == 0) {
            fprintf(stderr, "sprite %d has no definition\n", id);
            SDL_FreeSurface(surface);
            return NULL;
        }
        for (int i = 0; i < def->layer_count; i++) {
            const Layer *layer = &def->layers[i];
            if (!blit_bitmap(surface, layer->bitmap, rects[id].x + layer->x,
                             rects[id].y + layer->y)) {
                SDL_FreeSurface(surface);
                return NULL;
            }
        }
    }
    return surface;
}

/* ------------------------------------------------------------------------
 * Background: a moonlit snowy night, painted once with plain pixel maths.
 * ---------------------------------------------------------------------- */

#define SKY_BAND_HEIGHT 32
#define SKY_DITHER_ROWS 4

static const uint32_t k_sky_bands[] = {
    0x090d29, 0x0f1a45, 0x172b63, 0x234680, 0x37629c, 0x5380b4, 0x7aa0c6,
};
#define SKY_BAND_COUNT ((int)(sizeof k_sky_bands / sizeof k_sky_bands[0]))

static void paint_sky(SDL_Surface *s)
{
    for (int y = 0; y < s->h; y++) {
        int band = y / SKY_BAND_HEIGHT;
        const int into_band = y % SKY_BAND_HEIGHT;
        if (band >= SKY_BAND_COUNT) {
            band = SKY_BAND_COUNT - 1;
        }
        for (int x = 0; x < s->w; x++) {
            uint32_t rgb = k_sky_bands[band];
            /* Checkerboard dither where one band melts into the next. */
            if (band + 1 < SKY_BAND_COUNT &&
                into_band >= SKY_BAND_HEIGHT - SKY_DITHER_ROWS) {
                const bool solid_next = (into_band >= SKY_BAND_HEIGHT - 2)
                    ? ((x + y) & 1) == 0
                    : (x & 1) == 0 && (y & 1) == 0;
                if (solid_next) {
                    rgb = k_sky_bands[band + 1];
                }
            }
            put_pixel(s, x, y, rgb);
        }
    }
}

static void paint_stars(SDL_Surface *s)
{
    uint32_t seed = 0x2545f491u;    /* fixed seed: the sky never changes */
    const int star_count = 56 * s->w / MIN_SCREEN_W;    /* same density */
    for (int i = 0; i < star_count; i++) {
        seed = seed * 1664525u + 1013904223u;
        const int x = (int)((seed >> 8) % (uint32_t)s->w);
        seed = seed * 1664525u + 1013904223u;
        const int y = (int)((seed >> 8) % 112u);
        const uint32_t rgb = (i % 5 == 0) ? 0xfff2b0 : 0xdce8ff;
        put_pixel(s, x, y, rgb);
        if (i % 7 == 0) {   /* a few twinkle crosses */
            put_pixel(s, x - 1, y, rgb & 0x8f9fbf);
            put_pixel(s, x + 1, y, rgb & 0x8f9fbf);
            put_pixel(s, x, y - 1, rgb & 0x8f9fbf);
            put_pixel(s, x, y + 1, rgb & 0x8f9fbf);
        }
    }
}

static void paint_moon(SDL_Surface *s)
{
    const int cx = s->w * 206 / MIN_SCREEN_W;   /* upper right, at any width */
    const int cy = 38;
    for (int y = -14; y <= 14; y++) {
        for (int x = -14; x <= 14; x++) {
            if (x * x + y * y > 13 * 13) {
                continue;
            }
            const bool crater = (x + 4) * (x + 4) + (y - 3) * (y - 3) < 6 ||
                                (x - 5) * (x - 5) + (y + 4) * (y + 4) < 4;
            const bool shade = (x + 5) * (x + 5) + (y + 4) * (y + 4) > 15 * 15 / 2;
            put_pixel(s, cx + x, cy + y,
                      crater ? 0xd3cfae : (shade ? 0xe6e1bd : 0xf8f4d6));
        }
    }
}

/* Every mountain range carries a small ripple of this period (in x). */
#define RANGE_RIPPLE_PERIOD 22

/* Pines keep this far from both ends of their strip. */
#define PINE_EDGE_MARGIN 10

/* Triangle wave in [0, amplitude] with the given period. */
static int triangle_wave(int x, int period, int amplitude)
{
    const int t = ((x % period) + period) % period;
    const int d = t < period / 2 ? t : period - t;
    return d * amplitude / (period / 2);
}

static void paint_mountains(SDL_Surface *s, int base_y, int phase,
                            int period, int amplitude, int min_height,
                            uint32_t body, uint32_t snow, int snow_line)
{
    for (int x = 0; x < s->w; x++) {
        const int height = min_height +
                           triangle_wave(x + phase, period, amplitude) +
                           triangle_wave(x * 3 + phase, RANGE_RIPPLE_PERIOD, 5);
        const int top = base_y - height;
        for (int y = top; y < base_y; y++) {
            const bool capped = height > snow_line &&
                                y - top < (height - snow_line) / 2 + 2;
            put_pixel(s, x, y, capped ? snow : body);
        }
    }
}

static void paint_pine(SDL_Surface *s, int x, int base_y, int tiers)
{
    const uint32_t body = 0x0c1838;
    const uint32_t snow = 0x6f8cc0;
    const int tier_h = 7;

    fill_rect(s, x - 1, base_y - 3, 3, 3, 0x1d1226);    /* trunk */
    for (int t = 0; t < tiers; t++) {
        const int bottom = base_y - 3 - t * (tier_h - 2);
        const int half_base = 8 - t * 2;
        for (int row = 0; row < tier_h; row++) {
            const int half = 1 + row * half_base / tier_h;
            fill_rect(s, x - half, bottom - tier_h + row, half * 2 + 1, 1,
                      row == 1 ? snow : body);
        }
    }
}

/*
 * Pines spaced irregularly along the whole width, from a fixed seed. They keep
 * clear of both ends so the strip repeats without cutting one in half.
 */
static void paint_pines(SDL_Surface *s, int base_y)
{
    uint32_t seed = 0x9e3779b9u;
    int x = PINE_EDGE_MARGIN;

    while (x < s->w - PINE_EDGE_MARGIN) {
        seed = seed * 1664525u + 1013904223u;
        paint_pine(s, x, base_y, 2 + (int)((seed >> 16) & 1u));
        x += 22 + (int)((seed >> 8) % 20u);
    }
}

/* Where the ground starts: the mountains and pines stand on this line. */
#define HORIZON_Y (SCREEN_H - 2 * TILE_SIZE)

/*
 * Below the horizon is the dark of a pit: wherever the floor is missing, the
 * sky shows a drop into the night, not more sky.
 */
#define ABYSS_RGB 0x070a1c

/*
 * Mountain ranges are sums of triangle waves with periods P and 22, so a strip
 * repeats seamlessly when its width is a multiple of both. These are the
 * smallest such widths for the two ranges below.
 */
#define FAR_RANGE_PERIOD   96
#define NEAR_RANGE_PERIOD  64
#define FAR_STRIP_WIDTH    1056     /* lcm(96, 22) */
#define NEAR_STRIP_WIDTH    704     /* lcm(64, 22) */
#define PINE_STRIP_WIDTH   1056

_Static_assert(FAR_STRIP_WIDTH % FAR_RANGE_PERIOD == 0 &&
               FAR_STRIP_WIDTH % RANGE_RIPPLE_PERIOD == 0,
               "far mountains must tile seamlessly");
_Static_assert(NEAR_STRIP_WIDTH % NEAR_RANGE_PERIOD == 0 &&
               NEAR_STRIP_WIDTH % RANGE_RIPPLE_PERIOD == 0,
               "near mountains must tile seamlessly");

static SDL_Surface *build_sky_surface(int width)
{
    SDL_Surface *s = create_surface(width, SCREEN_H);
    if (s != NULL) {
        paint_sky(s);
        paint_stars(s);
        paint_moon(s);
        fill_rect(s, 0, HORIZON_Y, width, SCREEN_H - HORIZON_Y, ABYSS_RGB);
    }
    return s;
}

static SDL_Surface *build_far_mountains(void)
{
    SDL_Surface *s = create_surface(FAR_STRIP_WIDTH, SCREEN_H);
    if (s != NULL) {
        paint_mountains(s, HORIZON_Y, 30, FAR_RANGE_PERIOD, 40, 28, 0x24396e,
                        0xcfe0f6, 50);
    }
    return s;
}

static SDL_Surface *build_near_mountains(void)
{
    SDL_Surface *s = create_surface(NEAR_STRIP_WIDTH, SCREEN_H);
    if (s != NULL) {
        paint_mountains(s, HORIZON_Y, 0, NEAR_RANGE_PERIOD, 22, 14, 0x182752,
                        0xa9c0e4, 40);
    }
    return s;
}

static SDL_Surface *build_pines(void)
{
    SDL_Surface *s = create_surface(PINE_STRIP_WIDTH, SCREEN_H);
    if (s != NULL) {
        paint_pines(s, HORIZON_Y);
    }
    return s;
}

/* ------------------------------------------------------------------------
 * Public API
 * ---------------------------------------------------------------------- */

static SDL_Texture *texture_from_surface(SDL_Renderer *renderer,
                                         SDL_Surface *surface)
{
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (texture == NULL) {
        fprintf(stderr, "SDL_CreateTextureFromSurface failed: %s\n",
                SDL_GetError());
    }
    SDL_FreeSurface(surface);
    return texture;
}

/* Turns a painted strip into a scrolling layer; false if it was not painted. */
static bool make_layer(ParallaxLayer *layer, SDL_Renderer *renderer,
                       SDL_Surface *surface, int speed_percent)
{
    if (surface == NULL) {
        return false;
    }
    layer->width = surface->w;
    layer->speed_percent = speed_percent;
    layer->texture = texture_from_surface(renderer, surface);
    return layer->texture != NULL;
}

/* Far mountains drift slowest, the pines nearest the ground fastest. */
#define FAR_SPEED_PERCENT   12
#define NEAR_SPEED_PERCENT  25
#define PINE_SPEED_PERCENT  50

static bool build_background(SpriteSheet *sheet, SDL_Renderer *renderer)
{
    SDL_Surface *sky = build_sky_surface(sheet->view_w);
    if (sky == NULL) {
        return false;
    }
    sheet->sky = texture_from_surface(renderer, sky);

    return sheet->sky != NULL &&
           make_layer(&sheet->layers[0], renderer, build_far_mountains(),
                      FAR_SPEED_PERCENT) &&
           make_layer(&sheet->layers[1], renderer, build_near_mountains(),
                      NEAR_SPEED_PERCENT) &&
           make_layer(&sheet->layers[2], renderer, build_pines(),
                      PINE_SPEED_PERCENT);
}

bool sprites_create(SpriteSheet *sheet, SDL_Renderer *renderer, int view_w)
{
    memset(sheet, 0, sizeof *sheet);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    sheet->view_w = view_w;

    SDL_Surface *atlas = build_atlas_surface(sheet->rects);
    if (atlas == NULL) {
        return false;
    }
    sheet->atlas = texture_from_surface(renderer, atlas);

    if (sheet->atlas == NULL || !build_background(sheet, renderer)) {
        sprites_destroy(sheet);
        return false;
    }
    return true;
}

void sprites_destroy(SpriteSheet *sheet)
{
    if (sheet->atlas != NULL) {
        SDL_DestroyTexture(sheet->atlas);
    }
    if (sheet->sky != NULL) {
        SDL_DestroyTexture(sheet->sky);
    }
    for (int i = 0; i < PARALLAX_LAYER_COUNT; i++) {
        if (sheet->layers[i].texture != NULL) {
            SDL_DestroyTexture(sheet->layers[i].texture);
        }
    }
    memset(sheet, 0, sizeof *sheet);
}
