#include "sprites.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "geometry.h"
#include "paint.h"
#include "enemy.h"
#include "snowman.h"
#include "tree.h"
#include "tuning.h"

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
    { 'E', 0x3e210d },  /* eyes, dark brown */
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
    { 'z', 0x0c1233 },  /* cast shadows */

    { 'j', 0xc48a4a },  /* hair highlight */
    { 'p', 0xf4a79c },  /* blush */
    { 'o', 0x7a2a3a },  /* inside of an open mouth */
    { 'm', 0x4db562 },  /* shirt highlight */
    { 'q', 0x389a4c },  /* a stitch in the knit: a touch lighter than the shirt */
    { 'U', 0xb39f6c },  /* the far leg's khaki, a touch darker */
    { 'F', 0x2f2b38 },  /* the far boot */
    { 'f', 0x1a1720 },  /* the far sole */
    { 'u', 0x5d5870 },  /* a glint on a boot */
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
/*
 * The base head has a blank face; the eyes and mouth are small overlays so one
 * head can look open-eyed, blink, squint or gasp. Light comes from the upper
 * right, so the hair takes a highlight on top and the far side of the face
 * sinks into shade.
 */
BITMAP(k_head,
    "....KKKKKK....",
    "..KKHHjjHHKK..",
    ".KHHjjHHHHHHK.",
    "KHHjHHHHHHHHHK",
    "KHHHHhHHHHHhHK",
    "KHHHssSSShhhSK",
    "KHHsSSSSSSSSSK",
    "KHsSSSSSSSSSSK",
    "KHssSSSSSSSSsK",
    ".KHHSSSSSSpSK.",
    "..KKSSSSSSSKK.",
    "....KKKKKK....");

/* Eyes (2x3, at column 9 row 6 of the head). */
BITMAP(k_eye_open,   "WE", "EE", "EE");
BITMAP(k_eye_blink,  "..", "EE", "..");
BITMAP(k_eye_wide,   "WW", "WE", "WE");
BITMAP(k_eye_squint, "..", "EE", "EK");

/* Mouths (2x2, at column 9 row 9 of the head). */
BITMAP(k_mouth_smile, "..", "MM");
BITMAP(k_mouth_open,  "oo", "oM");
BITMAP(k_mouth_grit,  "..", "KK");

/* ---- Bernie: torsos (12 wide, 6 tall) ---------------------------------- */
/*
 * Every torso starts with the red-and-white scarf wound round the neck (the
 * tails are animated separately, see bernie_anim.h), and ends the belt in a
 * gold buckle. Idle torso: the arms hang down the sides, a short green sleeve
 * at the shoulder, then a 2px skin forearm and hand level with the hips.
 */
BITMAP(k_torso_idle,
    ".KRRWRRWRRK.",
    "KnNNNNNNNNmK",
    "KNqNnNqNNqNK",
    "KSSnLLYLnSSK",
    "KSSTTTTTTSSK",
    ".KKtTTTTtKK.");

/*
 * Walking torsos: the idle torso with its arms swung one pixel, one hand up and
 * the other down, so the arms follow the stride. They are 7 rows tall: the
 * lowered hand's outline dips onto the first row of the legs.
 */
BITMAP(k_torso_swing_a,
    ".KRRWRRWRRK.",
    "KnNNNNNNNNmK",
    "KSSNqNnNNqNK",
    "KSSnLLYLnNNK",
    "KKKTTTTTTSSK",
    "...tTTTTtSSK",
    ".........KK.");

BITMAP(k_torso_swing_b,
    ".KRRWRRWRRK.",
    "KnNNNNNNNNmK",
    "KNqNnNNqNSSK",
    "KNNnLLYLnSSK",
    "KSSTTTTTTKKK",
    "KSStTTTTt...",
    ".KK.........");

BITMAP(k_torso_jump,
    ".KRRWRRWRRK.",
    "KSKNNNNNNKSK",
    "KSKNqNNqNKSK",
    ".KnLLYLLLnK.",
    ".KTTTTTTTTK.",
    ".KttTTTTttK.");

/* Uppercut: the right arm is a separate layer (k_arm_up); this torso has none. */
BITMAP(k_torso_up,
    ".KRRWRRWRRK.",
    "KSKNNNNNNNNK",
    "KSKNqNNNqNNK",
    ".KnLLYLLLnK.",
    ".KTTTTTTTTK.",
    ".KttTTTTttK.");

/*
 * Punch torso: no arms of its own. In profile the far arm is hidden behind the
 * body and the near one is the punching arm (k_arm_fwd), so nothing but the
 * punch may stick out of the shoulders.
 */
BITMAP(k_torso_punch,
    ".KRRWRRWRRK.",
    "KNNNNNNNNNmK",
    "KNqNNNqNNqNK",
    ".KnLLYLLLnK.",
    ".KTTTTTTTTK.",
    ".KttTTTTttK.");

/* ---- Bernie: climbing, seen from behind ---------------------------------- */
/*
 * On a ladder his back is to us: the back of the head (14 wide, like the front
 * one), a torso with the scarf knotted and its tail down the back, and arms and
 * legs that move one at a time, the hand and the foot of opposite sides
 * together: the left hand reaches up while the right foot steps up, then they
 * pass, then the right hand and the left foot. Arms are 4 wide and hang on the
 * outside of the body; the hands are on the rails.
 */
BITMAP(k_head_back,
    "....KKKKKK....",
    "..KKjjjjHHKK..",
    ".KjjjjHHHHHhK.",
    "KjjjHHHhHHHHhK",
    "KjjHHHhHHHHHhK",
    "KHHHHhHHHhHHhK",
    "KSHHhHHHHhHHSK",
    "KSHhHHHHHhHhSK",
    "KHhHHHHHHhhhhK",
    ".KhhHHHhhhhhK.",
    "..KKhhhhhhKK..",
    "....KsSSsK....");

/* The shirt from behind: the scarf wound round the neck (its tail is drawn
 * over it, see draw_player) tied in a knot a little right of his spine,
 * shoulder blades, the belt without its buckle, the seat of his trousers. */
BITMAP(k_torso_back,
    ".KRRWRRWRRK.",
    "KnNNNNRRNNmK",
    "KnNnNNNNnNNK",
    ".KnLLLLLLnK.",
    ".KTTTTttTTK.",
    ".KttTTTTTtK.");

/* The left foot raised to a rung, the right down; and the other way round. The
 * raised boot shows its sole, as it would from behind. */
BITMAP(k_legs_climb_l_up,
    ".KTTTKKTTTK.",
    "KTTTTKKTTTK.",
    "KBBBBKKTTtK.",
    "KbbbbKKTTtK.",
    ".KKKK.KuBBK.",
    "......KbbbbK");

BITMAP(k_legs_climb_r_up,
    ".KTTTKKTTTK.",
    ".KTTTKKTTTTK",
    ".KtTTKKBBBBK",
    ".KtTTKKbbbbK",
    ".KBBuK.KKKK.",
    "KbbbbK......");

/* Both feet on the rung they have reached, passing. */
BITMAP(k_legs_climb_pass,
    ".KTTTKKTTTK.",
    ".KTTTKKTTTK.",
    ".KtTTKKTTtK.",
    ".KtTTKKTTtK.",
    "KBuBBKKBBBBK",
    "KbbbbKKbbbbK");

/*
 * Arms. They are out in front of him, reaching for the rungs, so from behind
 * his body hides most of them (they are drawn first, under the torso and the
 * head): only the elbow and sleeve at the shoulder, and a sliver of fist beside
 * the head, stick out. 5 wide: the hand and forearm a column further out than
 * the sleeve, as if reaching for the rail. The left arm is drawn here, the right
 * is its mirror. By how high the hand reaches.
 */
BITMAP(k_arm_climb_l_high,
    ".KK..", "KSSK.", "KSsK.", "KSsK.", "KSsK.", "KSsK.", ".KNnK", ".KNNK", ".KNNK", ".KNnK", ".KKKK");
BITMAP(k_arm_climb_r_high,
    "..KK.", ".KSSK", ".KsSK", ".KsSK", ".KsSK", ".KsSK", "KnNK.", "KNNK.", "KNNK.", "KnNK.", "KKKK.");
BITMAP(k_arm_climb_l_mid,
    ".KK..", "KSSK.", "KSsK.", "KSsK.", ".KNnK", ".KNNK", ".KNnK", ".KKKK");
BITMAP(k_arm_climb_r_mid,
    "..KK.", ".KSSK", ".KsSK", ".KsSK", "KnNK.", "KNNK.", "KnNK.", "KKKK.");
BITMAP(k_arm_climb_l_low,
    ".KNnK", ".KNNK", ".KNnK", "KSsK.", "KSsK.", "KSSK.", ".KK..");
BITMAP(k_arm_climb_r_low,
    "KnNK.", "KNNK.", "KnNK.", ".KsSK", ".KsSK", ".KSSK", "..KK.");

/* ---- Bernie: arms ------------------------------------------------------- */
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

/* The wound-back arm of the throw, without the snowball: for the cane. */
BITMAP(k_arm_wind_bare,
    ".........",
    ".........",
    ".........",
    ".......KK",
    ".....KSSK",
    "....KSSK.",
    "....KSSK.",
    "....KNNK.",
    ".....KNNK");

/*
 * The golden boomerang throw. The arm swinging back and down as he crouches
 * into it (8x7, at 0,15); cocked right back and up for the wind-up (9x10, at
 * 0,5; drawn before the head); snapped through, up and forward, at the moment
 * of release (9x10, at 14,5); and out long and low after it (12x7, at 10,12).
 */
BITMAP(k_arm_boom_coil,
    ".....KNN",
    "....KNNK",
    "...KSSK.",
    "..KSSK..",
    ".KSSK...",
    "KSSK....",
    "KKK.....");

BITMAP(k_arm_boom_wind,
    "KKKK.....",
    "KSSSK....",
    "KSSSK....",
    ".KSSK....",
    "..KSSK...",
    "...KSSK..",
    "....KSSK.",
    ".....KNNK",
    ".....KNNK",
    "......KKK");

BITMAP(k_arm_boom_snap,
    ".....KKK.",
    ".....KSSK",
    "....KSSSK",
    "....KSSK.",
    "...KSSK..",
    "..KSSK...",
    ".KSSK....",
    "NNSK.....",
    "NNK......",
    "nn.......");

BITMAP(k_arm_boom_follow,
    "NNN.........",
    "NNNKKKKK....",
    "NNSSSSSSKKK.",
    "nnSsssssSSSK",
    "..KKKKKKSSSK",
    ".........KKK",
    "............");

/* ---- Bernie: legs ------------------------------------------------------- */
/*
 * Legs are 12 wide at rest and 14 wide when striding. Where the two legs
 * differ (the near one is khaki T / boot B / sole b, the far one the darker
 * U / F / f) a gait frame can be mirrored by swapping the two sets.
 */
BITMAP(k_legs_stand,
    ".KTTTKKTTTK.",
    ".KTTTKKTTTK.",
    ".KTTTKKTTTK.",
    ".KuBBKKuBBK.",
    "KBBBBKKBBBBK",
    "KbbbbKKbbbbK");

/* Foot-tapping: the near boot lifted a row, toe down. */
BITMAP(k_legs_tap,
    ".KTTTKKTTTK.",
    ".KTTTKKTTTK.",
    ".KTTTKKBBBK.",
    ".KuBBKKBBBK.",
    "KBBBBKKbbbK.",
    "KbbbbK.KKKK.");

/* The stride used while punching (a simple two-pose shuffle). */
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

/* The gait. Contact: legs wide apart, both boots flat. */
BITMAP(k_legs_contact,
    "..KUUUUTTTTK..",
    ".KUUUUKKTTTTK.",
    ".KUUUK..KTTTTK",
    "KUFFFFK.KBBBBK",
    "KFFFFFK.KBBBBK",
    "KfffffK.KbbbbK");

/* Down: the same, one row shorter (the body sinks into its knees). */
BITMAP(k_legs_down,
    "..KUUUUTTTTK..",
    ".KUFFFFKBBBBK.",
    "KFFFFFFKBBBBBK",
    "KffffffKbbbbbK");

/* Passing: the far leg takes the weight, the near knee swings through. */
BITMAP(k_legs_pass,
    "..KUUUUTTTTK..",
    "..KUUUUTTTTK..",
    "..KUUUUKTTTK..",
    "..KFFFFKBBBBBK",
    "..KFFFFKbbbbbK",
    "..KffffKKKKKK.");

/* Up: pushing off. The near leg trails with the toe down, the far one reaches. */
BITMAP(k_legs_up,
    "..KTTTTUUUUK..",
    ".KTTTTKKUUUUK.",
    ".KTTTK.KUUUUK.",
    ".KBBBBK.KFFFFK",
    "KBBBBBK.KFFFFK",
    "KbbbbbK.KffffK");

/* In the air. Pushing off: legs straight, toes pointed. */
BITMAP(k_legs_push,
    ".KTTTKKTTTK.",
    ".KTTTKKTTTK.",
    ".KTTTKKTTTK.",
    ".KTTTKKTTTK.",
    ".KuBBKKBBBK.",
    "..KbbKKbbK..");

BITMAP(k_legs_jump,
    ".KTTTTTTTTK.",
    ".KTTTKKTTTK.",
    "KTTTK..KTTTK",
    "KBBBK..KBBBK",
    "KBBBK..KbbbK",
    "KbbbK.......");

/* Falling: legs reaching down and apart for the ground. */
BITMAP(k_legs_reach,
    "..KTTTTTTK..",
    ".KTTKKKKTTK.",
    "KTTK....KTTK",
    "KBBK....KBBK",
    "KBBK....KbbK",
    "KbbK........");

/* Landing: knees bent. Deep (3 rows), then straightening (4 rows). */
BITMAP(k_legs_land_0,
    "KTTTTTTTTTTTTK",
    "KBBBBBKKBBBBBK",
    "KbbbbbKKbbbbbK");

BITMAP(k_legs_land_1,
    ".KTTTTTTTTK.",
    "KTTTKKKKTTTK",
    "KBBBBKKBBBBK",
    "KbbbbKKbbbbK");

/* Skidding: both feet shoved out ahead. */
BITMAP(k_legs_skid,
    "...KTTTTTTK...",
    "...KTTTKTTTK..",
    "...KTTTK.KTTTK",
    "...KBBBK.KBBBK",
    "...KBBBK.KBBBK",
    "...KbbbK.KbbbK");

/* ---- Bernie: crouched body (12x6) -------------------------------------- */
BITMAP(k_duck_body,
    ".KRRWRRWRRK.",
    "KNNNNNNNNNmK",
    "KNLLLYLLLLNK",
    "KTTTTTTTTTTK",
    "KBBBBKKBBBBK",
    "KbbbbKKbbbbK");

/*
 * Duck shuffle: the crouched body with one boot lifted off its sole, then the
 * other, the same way the walking legs lift a foot.
 */
BITMAP(k_duck_body_a,
    ".KRRWRRWRRK.",
    "KNNNNNNNNNmK",
    "KNLLLYLLLLNK",
    "KTTTTTTTTTTK",
    "KBBBBKKBBBBK",
    "......KbbbbK");

BITMAP(k_duck_body_b,
    ".KRRWRRWRRK.",
    "KNNNNNNNNNmK",
    "KNLLLYLLLLNK",
    "KTTTTTTTTTTK",
    "KBBBBKKBBBBK",
    "KbbbbK......");

/* ---- Bernie: the somersault ball (18x18) --------------------------------- */
/*
 * Tucked up, facing right: his own head on top (so the face stays his), the
 * green back curled on the left with the scarf round the neck, knees under the
 * chin and the boots at the bottom right. Drawn once, facing right and upright;
 * the eight somersault frames are this turned, see paint_somersault().
 */
BITMAP(k_tuck_body,
    "..................",
    "..................",
    "..................",
    "..................",
    "..KKKK............",
    ".KNNNNK...........",
    "KNNNNNNK..........",
    "KRWRWRRK..........",
    "KNNNNNNNK.........",
    "KmNNNNNNNK........",
    "KNNNNNNNnTK.......",
    "KNNNNNNnnTTTTTK...",
    ".KNNNNnnTTTTTTTK..",
    ".KnNNnnTTTTTTTTTK.",
    "..KnnnnttTTTTTTTK.",
    "...KKnnttBBBBBBBK.",
    ".....KKKtBBBBBBbK.",
    ".......KKKKKKKKKK.");

enum { TUCK_SIZE = 18, TUCK_HEAD_X = 4, TUCK_HEAD_Y = 0 };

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

/* The top: a gold star above the pole. The flag is a separate, animated sprite
 * attached to the right of the pole at (10, 8). */
BITMAP(k_goal_top,
    ".......KK.......",
    "......KYYK......",
    ".....KYYYYK.....",
    "..KKKYYWYYKKK...",
    "..KYYYYWYYYYYK..",
    "...KYYYYYYYYK...",
    "....KyYYYYyK....",
    ".....KYKKYK.....",
    "......KRRK......",
    "......KRWK......",
    "......KWWK......",
    "......KWRK......",
    "......KRRK......",
    "......KRWK......",
    "......KWWK......",
    "......KWRK......");

/* Holly-green flag, three frames of it rippling in the night wind. */
BITMAP(k_flag_0,
    "KKKKK.",
    "GGGGGK",
    "GGGGKK",
    "GGGKK.",
    "KKKK..");

BITMAP(k_flag_1,
    "KKKKKK",
    "GGGGGK",
    "GGGGGK",
    "GGGGK.",
    "KKKK..");

BITMAP(k_flag_2,
    "KKKK..",
    "GGGGK.",
    "GGGGGK",
    "GGGGKK",
    "KKKK..");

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

/* ---- Present: a template, recoloured per variant ------------------------ */
/*
 * o outline   L box light   b box   d box shade
 * Q ribbon light   R ribbon   P ribbon shade
 */
BITMAP(k_present,
    "oooooooooooooooo",
    "oLLLLLQQQQLLLLdo",
    "oLbbbQRPPRQbbbdo",
    "oLbbbbQRRPbbbbdo",
    "oLbbbbQRRPbbbbdo",
    "oLbbbbQRRPbbbbdo",
    "oLbbbbQRRPbbbbdo",
    "oQQQQQQQQQQQQQQo",
    "oRRRRRRRRRRRRRRo",
    "oLbbbbQRRPbbbbdo",
    "oLbbbbQRRPbbbbdo",
    "oLbbbbQRRPbbbbdo",
    "oLbbbbQRRPbbbbdo",
    "oLddddQRRPdddddo",
    "oddddddRRPdddddo",
    "oooooooooooooooo");

/* ---- Shadows: a flat dark blob, in three sizes (alpha set when drawn) --- */
BITMAP(k_shadow_0,
    "..zzzzzzzzzzzz..",
    ".zzzzzzzzzzzzzz.",
    "..zzzzzzzzzzzz..");

BITMAP(k_shadow_1,
    "..zzzzzzzz..",
    ".zzzzzzzzzz.",
    "..zzzzzzzz..");

BITMAP(k_shadow_2,
    ".zzzzzz.",
    "..zzzz..");

/* ------------------------------------------------------------------------
 * Sprite definitions
 *
 * Hand-drawn sprites are a stack of bitmaps drawn in order. Terrain and the
 * small effects are painted by code (`paint`), because they come in many
 * variants that would otherwise be dozens of near-identical bitmaps.
 * ---------------------------------------------------------------------- */

#define MAX_LAYERS 8

typedef struct Layer {
    const Bitmap *bitmap;
    int x;
    int y;
    bool swap_legs;     /* exchange the near and far leg's colours */
} Layer;

/* Paints one sprite whose top-left cell is (x, y) in the atlas. */
typedef void (*PaintFn)(SDL_Surface *s, int x, int y, int arg);

typedef struct SpriteDef {
    int w;
    int h;
    int layer_count;
    Layer layers[MAX_LAYERS];
    PaintFn paint;      /* used instead of the layers when set */
    int arg;
} SpriteDef;

/*
 * Bernie's cell is 24x24 with his 12px-wide body in columns 6..17, so a
 * frame lines up with his hitbox when drawn centred on it. The head leans
 * one pixel toward the facing direction (x = 6 -> columns 6..19).
 */
#define PLAYER_CELL SPRITE_PLAYER_SIZE
#define HEAD_X 6
#define BODY_X 6

/* The head: the blank face, then its eyes and its mouth on top. */
#define HEAD(x, y, eye, mouth)                                               \
    { &k_head, (x), (y), false },                                            \
    { &(eye), (x) + 9, (y) + 6, false },                                     \
    { &(mouth), (x) + 9, (y) + 9, false }

/* A standing figure: legs, then torso, then the head. */
#define FRAME(legs, lx, ly, swap, torso, tx, ty, hx, hy, eye, mouth)         \
    { PLAYER_CELL, PLAYER_CELL, 5, {                                         \
        { &(legs), (lx), (ly), (swap) },                                     \
        { &(torso), (tx), (ty), false },                                     \
        HEAD(hx, hy, eye, mouth) }, NULL, 0 }

/* The same with an arm drawn over it all. */
#define FRAME_ARM(legs, lx, ly, torso, tx, ty, hx, hy, eye, mouth, arm, ax, ay) \
    { PLAYER_CELL, PLAYER_CELL, 6, {                                         \
        { &(legs), (lx), (ly), false },                                      \
        { &(torso), (tx), (ty), false },                                     \
        HEAD(hx, hy, eye, mouth),                                            \
        { &(arm), (ax), (ay), false } }, NULL, 0 }

/* Climbing, from behind: legs, the two arms (out in front of him, so under his
 * body), the torso, then the back of the head (over everything). */
#define CLIMB(legs, ty, hy, arm_l, ly, arm_r, ry)                            \
    { PLAYER_CELL, PLAYER_CELL, 5, {                                         \
        { &(legs), BODY_X, 18, false },                                      \
        { &(arm_l), 2, (ly), false },                                        \
        { &(arm_r), 17, (ry), false },                                       \
        { &k_torso_back, BODY_X, (ty), false },                              \
        { &k_head_back, 5, (hy), false } }, NULL, 0 }

/* A crouched figure: one body bitmap, then the head. */
#define DUCKED(body, eye, mouth)                                             \
    { PLAYER_CELL, PLAYER_CELL, 4, {                                         \
        { &(body), BODY_X, 18, false },                                      \
        HEAD(HEAD_X, 8, eye, mouth) }, NULL, 0 }

#define DUCKED_ARM(body, eye, mouth, arm, ax, ay)                            \
    { PLAYER_CELL, PLAYER_CELL, 5, {                                         \
        { &(body), BODY_X, 18, false },                                      \
        HEAD(HEAD_X, 8, eye, mouth),                                         \
        { &(arm), (ax), (ay), false } }, NULL, 0 }

/* A hand-drawn sprite made of a single bitmap. */
#define SINGLE(bitmap, w_, h_)                                               \
    { (w_), (h_), 1, { { &(bitmap), 0, 0, false } }, NULL, 0 }

/* One stride step: legs (14 wide, at column 5), torso, head. */
#define GAIT(legs, swap, torso, tx, ty, ly, hy)                              \
    FRAME(legs, 5, ly, swap, torso, tx, ty, HEAD_X, hy, k_eye_open,          \
          k_mouth_smile)

static const SpriteDef k_sprite_defs[] = {
    /* Standing: he breathes (head and shoulders a pixel lower), blinks, and
     * taps a foot when left waiting. */
    [PF_IDLE_0] = FRAME(k_legs_stand, BODY_X, 18, false, k_torso_idle, BODY_X, 12,
                        HEAD_X, 0, k_eye_open, k_mouth_smile),
    [PF_IDLE_1] = FRAME(k_legs_stand, BODY_X, 18, false, k_torso_idle, BODY_X, 13,
                        HEAD_X, 1, k_eye_open, k_mouth_smile),
    [PF_IDLE_BLINK_0] = FRAME(k_legs_stand, BODY_X, 18, false, k_torso_idle, BODY_X, 12,
                              HEAD_X, 0, k_eye_blink, k_mouth_smile),
    [PF_IDLE_BLINK_1] = FRAME(k_legs_stand, BODY_X, 18, false, k_torso_idle, BODY_X, 13,
                              HEAD_X, 1, k_eye_blink, k_mouth_smile),
    [PF_IDLE_TAP] = FRAME(k_legs_tap, BODY_X, 18, false, k_torso_idle, BODY_X, 12,
                          HEAD_X, 0, k_eye_open, k_mouth_smile),

    /* The gait. The body sinks a pixel on the "down" frames (legs one row
     * shorter, drawn a row lower, so the feet stay on the ground). */
    [PF_WALK_0] = GAIT(k_legs_pass,    true,  k_torso_idle,    BODY_X,     12, 18, 0),
    [PF_WALK_1] = GAIT(k_legs_up,      false, k_torso_idle,    BODY_X + 1, 12, 18, 0),
    [PF_WALK_2] = GAIT(k_legs_contact, true,  k_torso_swing_b, BODY_X + 1, 12, 18, 0),
    [PF_WALK_3] = GAIT(k_legs_down,    true,  k_torso_swing_b, BODY_X + 1, 13, 19, 1),
    [PF_WALK_4] = GAIT(k_legs_pass,    false, k_torso_idle,    BODY_X,     12, 18, 0),
    [PF_WALK_5] = GAIT(k_legs_up,      true,  k_torso_idle,    BODY_X + 1, 12, 18, 0),
    [PF_WALK_6] = GAIT(k_legs_contact, false, k_torso_swing_a, BODY_X + 1, 12, 18, 0),
    [PF_WALK_7] = GAIT(k_legs_down,    false, k_torso_swing_a, BODY_X + 1, 13, 19, 1),
    [PF_SKID] = FRAME(k_legs_skid, 5, 18, false, k_torso_jump, BODY_X, 12,
                      HEAD_X - 1, 0, k_eye_wide, k_mouth_open),

    /* In the air, by vertical speed. */
    [PF_JUMP_RISE_0] = FRAME(k_legs_push, BODY_X, 18, false, k_torso_jump, BODY_X, 12,
                             HEAD_X, 0, k_eye_wide, k_mouth_smile),
    [PF_JUMP_RISE_1] = FRAME(k_legs_push, BODY_X, 18, false, k_torso_jump, BODY_X, 12,
                             HEAD_X, 0, k_eye_open, k_mouth_smile),
    [PF_JUMP_APEX] = FRAME(k_legs_jump, BODY_X, 18, false, k_torso_jump, BODY_X, 12,
                           HEAD_X, 0, k_eye_open, k_mouth_smile),
    [PF_JUMP_FALL_0] = FRAME(k_legs_jump, BODY_X, 18, false, k_torso_jump, BODY_X, 12,
                             HEAD_X, 0, k_eye_open, k_mouth_open),
    [PF_JUMP_FALL_1] = FRAME(k_legs_reach, BODY_X, 18, false, k_torso_jump, BODY_X, 12,
                             HEAD_X, 0, k_eye_wide, k_mouth_open),
    [PF_LAND_0] = FRAME(k_legs_land_0, 5, 21, false, k_torso_idle, BODY_X, 15,
                        HEAD_X, 3, k_eye_squint, k_mouth_smile),
    [PF_LAND_1] = FRAME(k_legs_land_1, BODY_X, 20, false, k_torso_idle, BODY_X, 14,
                        HEAD_X, 2, k_eye_open, k_mouth_smile),

    /* Uppercut: the head shrugs 3px down into the raised shoulder and the
     * small fist (drawn last, in front) rises just above it, flush with the
     * top of the hitbox where it meets the block. */
    [PF_UPPERCUT] = FRAME_ARM(k_legs_jump, BODY_X, 18, k_torso_up, BODY_X, 12,
                              HEAD_X, 3, k_eye_squint, k_mouth_grit,
                              k_arm_up, 8, 2),

    /* Climbing, from behind. The arms' tops: high 4, mid 7 (their sleeves end on
     * row 14), low 11 (the sleeve, then the arm hangs down toward the rung below). */
    [PF_CLIMB_0] = CLIMB(k_legs_climb_r_up, 12, 0,
                         k_arm_climb_l_high, 4, k_arm_climb_r_low, 11),
    [PF_CLIMB_1] = CLIMB(k_legs_climb_pass, 13, 1,
                         k_arm_climb_l_mid, 7, k_arm_climb_r_mid, 7),
    [PF_CLIMB_2] = CLIMB(k_legs_climb_l_up, 12, 0,
                         k_arm_climb_l_low, 11, k_arm_climb_r_high, 4),
    [PF_CLIMB_3] = CLIMB(k_legs_climb_pass, 13, 1,
                         k_arm_climb_l_mid, 7, k_arm_climb_r_mid, 7),

    /* Ducking: a 16px-tall box, so everything sits in the bottom 16 rows. */
    [PF_DUCK] = DUCKED(k_duck_body, k_eye_open, k_mouth_smile),
    [PF_DUCK_WALK_0] = DUCKED(k_duck_body_a, k_eye_open, k_mouth_smile),
    [PF_DUCK_WALK_1] = DUCKED(k_duck_body_b, k_eye_open, k_mouth_smile),

    /* Punches: the uppercut's construction, with the arm turned to the front
     * and a torso that shows no other arm. */
    [PF_PUNCH] = FRAME_ARM(k_legs_stand, BODY_X, 18, k_torso_punch, BODY_X, 12,
                           HEAD_X, 0, k_eye_open, k_mouth_grit, k_arm_fwd, 9, 11),
    [PF_PUNCH_WALK_0] = FRAME_ARM(k_legs_stride_a, BODY_X - 1, 18, k_torso_punch,
                                  BODY_X, 12, HEAD_X, 0, k_eye_open,
                                  k_mouth_grit, k_arm_fwd, 9, 11),
    [PF_PUNCH_WALK_1] = FRAME_ARM(k_legs_stride_b, BODY_X - 1, 18, k_torso_punch,
                                  BODY_X, 12, HEAD_X, 0, k_eye_open,
                                  k_mouth_grit, k_arm_fwd, 9, 11),
    [PF_PUNCH_AIR] = FRAME_ARM(k_legs_jump, BODY_X, 18, k_torso_punch, BODY_X, 12,
                               HEAD_X, 0, k_eye_open, k_mouth_grit,
                               k_arm_fwd, 9, 11),
    [PF_PUNCH_DUCK] = DUCKED_ARM(k_duck_body, k_eye_open, k_mouth_grit,
                                 k_arm_fwd, 9, 16),
    [PF_PUNCH_DUCK_WALK_0] = DUCKED_ARM(k_duck_body_a, k_eye_open, k_mouth_grit,
                                        k_arm_fwd, 9, 16),
    [PF_PUNCH_DUCK_WALK_1] = DUCKED_ARM(k_duck_body_b, k_eye_open, k_mouth_grit,
                                        k_arm_fwd, 9, 16),

    /* Snow cycle. Leaning down the head and torso drop and push forward; the
     * ball is the 8px snowball bitmap just behind the fist, where it will
     * leave. */
    [PF_SNOW_BEND] = FRAME_ARM(k_legs_stand, BODY_X, 18, k_torso_punch,
                               BODY_X + 1, 13, HEAD_X + 2, 2, k_eye_open,
                               k_mouth_smile, k_arm_bend, 14, 14),
    [PF_SNOW_SCOOP] = FRAME_ARM(k_legs_stand, BODY_X, 18, k_torso_punch,
                                BODY_X + 1, 14, HEAD_X + 3, 4, k_eye_squint,
                                k_mouth_grit, k_arm_scoop, 14, 15),
    /* Wind-up: the arm (with the ball) is cocked back and drawn before the
     * head, so the ball tucks in behind it. */
    [PF_SNOW_WIND] = { PLAYER_CELL, PLAYER_CELL, 6, {
        { &k_legs_stand, BODY_X, 18, false },
        { &k_torso_punch, BODY_X, 12, false },
        { &k_arm_wind, 0, 5, false },
        HEAD(HEAD_X, 0, k_eye_open, k_mouth_grit) }, NULL, 0 },
    [PF_SNOW_SWING] = { PLAYER_CELL, PLAYER_CELL, 7, {
        { &k_legs_stand, BODY_X, 18, false },
        { &k_torso_punch, BODY_X, 12, false },
        HEAD(HEAD_X, 0, k_eye_squint, k_mouth_grit),
        { &k_snowball, 16, 8, false },
        { &k_arm_throw, 9, 9, false } }, NULL, 0 },
    [PF_SNOW_THROW] = FRAME_ARM(k_legs_stand, BODY_X, 18, k_torso_punch, BODY_X, 12,
                                HEAD_X, 0, k_eye_open, k_mouth_smile,
                                k_arm_throw, 9, 9),

    /* With a cane: the same arms, no snowball; the cane is drawn over them. */
    [PF_CANE_WIND] = { PLAYER_CELL, PLAYER_CELL, 6, {
        { &k_legs_stand, BODY_X, 18, false },
        { &k_torso_punch, BODY_X, 12, false },
        { &k_arm_wind_bare, 0, 5, false },
        HEAD(HEAD_X, 0, k_eye_open, k_mouth_grit) }, NULL, 0 },
    [PF_CANE_SWING] = FRAME_ARM(k_legs_stand, BODY_X, 18, k_torso_punch, BODY_X, 12,
                                HEAD_X, 0, k_eye_squint, k_mouth_grit,
                                k_arm_throw, 9, 9),

    /* The golden boomerang throw: crouch with the arm swinging back; wound up
     * with the arm cocked right back and the other pointing at the mark; the
     * lunge as the arm snaps through; the long follow-through; the hand out to
     * catch it. */
    [PF_BOOM_COIL] = { PLAYER_CELL, PLAYER_CELL, 6, {
        { &k_legs_land_1, BODY_X, 20, false },
        { &k_torso_punch, BODY_X, 14, false },
        { &k_arm_boom_coil, 0, 15, false },
        HEAD(HEAD_X - 1, 2, k_eye_squint, k_mouth_grit) }, NULL, 0 },
    [PF_BOOM_WIND] = { PLAYER_CELL, PLAYER_CELL, 7, {
        { &k_legs_contact, BODY_X - 1, 18, false },
        { &k_torso_punch, BODY_X - 1, 13, false },
        { &k_arm_fwd, 8, 13, false },
        { &k_arm_boom_wind, 0, 5, false },
        HEAD(HEAD_X - 2, 1, k_eye_open, k_mouth_grit) }, NULL, 0 },
    [PF_BOOM_SNAP] = { PLAYER_CELL, PLAYER_CELL, 6, {
        { &k_legs_stride_a, BODY_X - 1, 18, false },
        { &k_torso_punch, BODY_X + 1, 12, false },
        HEAD(HEAD_X + 2, 0, k_eye_wide, k_mouth_open),
        { &k_arm_boom_snap, 14, 5, false } }, NULL, 0 },
    [PF_BOOM_FOLLOW] = FRAME_ARM(k_legs_stride_b, BODY_X - 1, 18, k_torso_punch,
                                 BODY_X + 1, 13, HEAD_X + 2, 1, k_eye_open,
                                 k_mouth_smile, k_arm_boom_follow, 10, 13),
    [PF_BOOM_CATCH] = FRAME_ARM(k_legs_stand, BODY_X, 18, k_torso_punch, BODY_X, 12,
                                HEAD_X, 0, k_eye_wide, k_mouth_smile,
                                k_arm_throw, 9, 9),

    /* The throws in mid-air: the same torsos, arms and heads over the legs of a
     * jump (as the punch in the air is the punch with them). */
    [PF_CANE_AIR_WIND] = { PLAYER_CELL, PLAYER_CELL, 6, {
        { &k_legs_jump, BODY_X, 18, false },
        { &k_torso_punch, BODY_X, 12, false },
        { &k_arm_wind_bare, 0, 5, false },
        HEAD(HEAD_X, 0, k_eye_open, k_mouth_grit) }, NULL, 0 },
    [PF_CANE_AIR_SWING] = FRAME_ARM(k_legs_jump, BODY_X, 18, k_torso_punch, BODY_X, 12,
                                    HEAD_X, 0, k_eye_squint, k_mouth_grit,
                                    k_arm_throw, 9, 9),
    [PF_THROW_AIR] = FRAME_ARM(k_legs_jump, BODY_X, 18, k_torso_punch, BODY_X, 12,
                               HEAD_X, 0, k_eye_open, k_mouth_smile,
                               k_arm_throw, 9, 9),
    [PF_BOOM_AIR_WIND] = { PLAYER_CELL, PLAYER_CELL, 7, {
        { &k_legs_jump, BODY_X - 1, 18, false },
        { &k_torso_punch, BODY_X - 1, 13, false },
        { &k_arm_fwd, 8, 13, false },
        { &k_arm_boom_wind, 0, 5, false },
        HEAD(HEAD_X - 2, 1, k_eye_open, k_mouth_grit) }, NULL, 0 },
    [PF_BOOM_AIR_SNAP] = { PLAYER_CELL, PLAYER_CELL, 6, {
        { &k_legs_jump, BODY_X, 18, false },
        { &k_torso_punch, BODY_X + 1, 12, false },
        HEAD(HEAD_X + 2, 0, k_eye_wide, k_mouth_open),
        { &k_arm_boom_snap, 14, 5, false } }, NULL, 0 },
    [PF_BOOM_AIR_FOLLOW] = FRAME_ARM(k_legs_jump, BODY_X, 18, k_torso_punch,
                                     BODY_X + 1, 13, HEAD_X + 2, 1, k_eye_open,
                                     k_mouth_smile, k_arm_boom_follow, 10, 13),

    [SPRITE_GOAL_TOP]      = SINGLE(k_goal_top, TILE_SIZE, TILE_SIZE),
    [SPRITE_GOAL_POLE]     = SINGLE(k_goal_pole, TILE_SIZE, TILE_SIZE),
    [SPRITE_GOAL_FLAG_0]   = SINGLE(k_flag_0, 6, 5),
    [SPRITE_GOAL_FLAG_0 + 1] = SINGLE(k_flag_1, 6, 5),
    [SPRITE_GOAL_FLAG_0 + 2] = SINGLE(k_flag_2, 6, 5),

    [SPRITE_SNOWBALL] = SINGLE(k_snowball, 8, 8),
    [SPRITE_BURST_0]  = SINGLE(k_burst_0, 8, 8),
    [SPRITE_BURST_1]  = SINGLE(k_burst_1, 8, 8),

    [SPRITE_SHADOW_0] = SINGLE(k_shadow_0, 16, 3),
    [SPRITE_SHADOW_0 + 1] = SINGLE(k_shadow_1, 12, 3),
    [SPRITE_SHADOW_0 + 2] = SINGLE(k_shadow_2, 8, 2),
};

/* ------------------------------------------------------------------------
 * Colour helpers for the painters. Shadows lean violet and highlights lean
 * warm or moonlit: shifting the hue as well as the brightness is what keeps
 * pixel art from looking flat.
 * ---------------------------------------------------------------------- */

#define SNOW_HI     0xfbfdff
#define SNOW_LIT    0xe2eefc
#define SNOW_MID    0xc2d5f3
#define SNOW_SHADE  0x9bb3e2
#define SNOW_DEEP   0x7488c4

#define EARTH_LIGHT 0x7d5642
#define EARTH_BASE  0x64443b
#define EARTH_MID   0x4f3637
#define EARTH_DARK  0x3a2a31
#define EARTH_FROST 0xa9c3ea
#define STONE_LIGHT 0x9d96b0
#define STONE_DARK  0x625c7e
#define OVERHANG_SHADOW 0x1f1f4a

static int hash_range(uint32_t hash, int low, int high)
{
    return low + (int)(hash % (uint32_t)(high - low + 1));
}

/* ---- Ground: snow-capped top and frozen earth -------------------------- */

#define TILE_EDGE_LEFT_BIT  1
#define TILE_EDGE_RIGHT_BIT 2

static void paint_earth_pixel(SDL_Surface *s, int tx, int ty, int px, int py,
                              int variant)
{
    const uint32_t salt = (uint32_t)variant * 977u + 5u;
    const uint32_t n = hash2(px / 2, py, salt) >> 8;
    uint32_t rgb = EARTH_BASE;
    switch (n % 11u) {
    case 0: case 1: rgb = EARTH_DARK; break;
    case 2: rgb = EARTH_MID; break;
    case 3: case 4: rgb = EARTH_LIGHT; break;
    default: break;
    }
    paint_put(s, tx + px, ty + py, rgb, 255);
}

/* A small stone: a lit top row over a shaded bottom row, with a dark rim. */
static void paint_stone(SDL_Surface *s, int x, int y)
{
    paint_rect(s, x, y, 3, 1, STONE_LIGHT, 255);
    paint_rect(s, x, y + 1, 3, 1, STONE_DARK, 255);
    paint_put(s, x + 1, y, 0xd4cfe6, 255);
}

static void paint_earth(SDL_Surface *s, int tx, int ty, int arg)
{
    const int variant = arg / 4;
    const int edges = arg % 4;

    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            paint_earth_pixel(s, tx, ty, px, py, variant);
        }
    }

    const uint32_t h = hash2(variant, 31, 0xe47u);
    paint_stone(s, tx + hash_range(h, 1, 10), ty + hash_range(h >> 8, 7, 12));
    if (variant & 1) {
        paint_stone(s, tx + hash_range(h >> 4, 2, 12),
                    ty + hash_range(h >> 12, 12, 14));
    }
    for (int i = 0; i < 3; i++) {   /* frost glinting in the soil */
        const uint32_t f = hash2(variant, i, 0xf20u);
        paint_put(s, tx + hash_range(f, 0, 15), ty + hash_range(f >> 8, 6, 15),
                  EARTH_FROST, 255);
    }
    if (variant & 2) {              /* a dark root crack */
        const int cx = hash_range(h >> 16, 3, 9);
        paint_put(s, tx + cx, ty + 9, EARTH_DARK, 255);
        paint_put(s, tx + cx + 1, ty + 10, EARTH_DARK, 255);
        paint_put(s, tx + cx + 1, ty + 11, EARTH_DARK, 255);
        paint_put(s, tx + cx + 2, ty + 12, EARTH_DARK, 255);
    }

    /* Walls: the face toward the moon (right) catches light; the one away
     * from it sinks into shadow. */
    for (int py = 0; py < TILE_SIZE; py++) {
        if (edges & TILE_EDGE_LEFT_BIT) {
            paint_put(s, tx, ty + py, 0x2a1f2e, 255);
            paint_put(s, tx + 1, ty + py, EARTH_DARK, 255);
        }
        if (edges & TILE_EDGE_RIGHT_BIT) {
            paint_put(s, tx + TILE_SIZE - 1, ty + py, 0x8f6a58, 255);
            paint_put(s, tx + TILE_SIZE - 2, ty + py, EARTH_LIGHT, 255);
        }
    }
}

/*
 * Snow cap. Each column's depth wobbles from a hash, with the occasional drip
 * hanging below; the snow is lit on top, shaded underneath, and throws a
 * violet shadow on the earth below. Open ends are rounded off so a ledge of
 * snow looks like a soft drift, not a cut slab.
 */
static void paint_snow_top(SDL_Surface *s, int tx, int ty, int arg)
{
    const int variant = arg / 4;
    const int edges = arg % 4;
    int depth[TILE_SIZE];
    bool drip[TILE_SIZE];

    paint_earth(s, tx, ty, arg);

    for (int x = 0; x < TILE_SIZE; x++) {
        const uint32_t h = hash2(x, variant, 0x5a0u);
        depth[x] = 5 + (int)(h % 3u);
        drip[x] = (h >> 12) % 5u == 0 && x > 1 && x < TILE_SIZE - 2;
    }
    /* Smooth the profile so the lip does not look like a barcode. */
    for (int x = 1; x < TILE_SIZE - 1; x++) {
        if (depth[x] - depth[x - 1] > 1) {
            depth[x] = depth[x - 1] + 1;
        }
    }

    for (int x = 0; x < TILE_SIZE; x++) {
        const int d = depth[x];
        for (int y = 0; y < d + 1; y++) {       /* shadow on the soil */
            if (y == d) {
                uint32_t rgb;
                int a;
                if (paint_get(s, tx + x, ty + y, &rgb, &a)) {
                    paint_put(s, tx + x, ty + y,
                              rgb_mix(rgb, OVERHANG_SHADOW, 150), 255);
                }
            }
        }
        for (int y = 0; y < d; y++) {
            uint32_t rgb = SNOW_LIT;
            if (y == 0) {
                rgb = SNOW_HI;
            } else if (y >= d - 1) {
                rgb = SNOW_SHADE;
            } else if (y >= d - 2) {
                rgb = SNOW_MID;
            } else if ((hash2(x, y, (uint32_t)variant + 77u) >> 9) % 7u == 0) {
                rgb = SNOW_HI;
            }
            paint_put(s, tx + x, ty + y, rgb, 255);
        }
        if (drip[x]) {                          /* a hanging blob of snow */
            paint_put(s, tx + x, ty + d, SNOW_SHADE, 255);
            paint_put(s, tx + x, ty + d + 1, SNOW_DEEP, 255);
        }
    }

    /* Rounded ends: erase the very corner and cap the next pixel in shade. */
    for (int side = 0; side < 2; side++) {
        const bool open = (edges & (side == 0 ? TILE_EDGE_LEFT_BIT
                                              : TILE_EDGE_RIGHT_BIT)) != 0;
        if (!open) {
            continue;
        }
        const int sx = side == 0 ? 0 : TILE_SIZE - 1;
        const int in = side == 0 ? 1 : -1;
        paint_put(s, tx + sx, ty, 0, 0);
        paint_put(s, tx + sx + in, ty, SNOW_LIT, 255);
        paint_put(s, tx + sx, ty + 1, side == 0 ? SNOW_SHADE : SNOW_HI, 255);
        for (int y = 1; y < depth[sx]; y++) {
            paint_put(s, tx + sx, ty + y, side == 0 ? SNOW_SHADE : SNOW_LIT,
                      255);
        }
        paint_put(s, tx + sx, ty, 0, 0);
    }
}

/* ---- Ice bricks --------------------------------------------------------- */

#define ICE_MORTAR      0x34447f
#define ICE_MORTAR_DARK 0x28356a
#define ICE_TOP         0xd4e6fb
#define ICE_LEFT        0xbad2f2
#define ICE_BASE_HI     0x9dbbe3
#define ICE_BASE_LO     0x89a8d8
#define ICE_RIGHT       0x7b9ad0
#define ICE_BOTTOM      0x6a8cc4
#define ICE_GLOSS       0xbdd4f0

/* Where in the brick pattern a pixel lies: false on mortar. */
static bool brick_cell(int x, int y, int *x0, int *x1, int *y0, int *y1)
{
    if (y == 0 || y == 7 || y >= 14) {
        return false;
    }
    if (y < 7) {
        if (x == 7 || x == 15) {
            return false;
        }
        *x0 = x < 7 ? 0 : 8;
        *x1 = x < 7 ? 6 : 14;
        *y0 = 1;
        *y1 = 6;
        return true;
    }
    if (x == 3 || x == 11) {
        return false;
    }
    *x0 = x < 3 ? 0 : (x < 11 ? 4 : 12);
    *x1 = x < 3 ? 2 : (x < 11 ? 10 : 15);
    *y0 = 8;
    *y1 = 13;
    return true;
}

/* arg: bit 0 = variant, bit 1 = snow on top, bit 2 = icicles underneath. */
static void paint_brick(SDL_Surface *s, int tx, int ty, int arg)
{
    const int variant = arg & 1;
    const bool snow = (arg & 2) != 0;
    const bool icicles = (arg & 4) != 0;

    for (int y = 0; y < TILE_SIZE; y++) {
        for (int x = 0; x < TILE_SIZE; x++) {
            int x0 = 0;
            int x1 = 0;
            int y0 = 0;
            int y1 = 0;
            uint32_t rgb;
            if (!brick_cell(x, y, &x0, &x1, &y0, &y1)) {
                rgb = y == 15 ? ICE_MORTAR_DARK : ICE_MORTAR;
            } else if (y == y0) {
                rgb = ICE_TOP;
            } else if (x == x0) {
                rgb = ICE_LEFT;
            } else if (y == y1) {
                rgb = ICE_BOTTOM;
            } else if (x == x1) {
                rgb = ICE_RIGHT;
            } else {
                rgb = (y - y0) * 2 < (y1 - y0) ? ICE_BASE_HI : ICE_BASE_LO;
                if ((x - y + variant * 5 + 22) % 11 == 0) {
                    rgb = ICE_GLOSS;            /* glassy diagonal sheen */
                }
            }
            paint_put(s, tx + x, ty + y, rgb, 255);
        }
    }

    if (icicles) {
        static const int k_spikes[2][3] = { { 2, 7, 12 }, { 4, 9, 13 } };
        for (int i = 0; i < 3; i++) {
            const int x = k_spikes[variant][i];
            paint_rect(s, tx + x, ty + 11, 2, 2, SNOW_LIT, 255);
            paint_put(s, tx + x, ty + 13, SNOW_MID, 255);
            paint_put(s, tx + x, ty + 14, SNOW_DEEP, 255);
            paint_put(s, tx + x + 1, ty + 11, SNOW_HI, 255);
        }
    }

    if (snow) {
        for (int x = 0; x < TILE_SIZE; x++) {
            const int d = 3 + (int)(hash2(x, variant, 0xb71u) % 2u);
            for (int y = 0; y < d; y++) {
                paint_put(s, tx + x, ty + y,
                          y == 0 ? SNOW_HI : (y == d - 1 ? SNOW_SHADE
                                                         : SNOW_LIT), 255);
            }
            uint32_t rgb;
            int a;
            if (paint_get(s, tx + x, ty + d, &rgb, &a)) {
                paint_put(s, tx + x, ty + d, rgb_mix(rgb, OVERHANG_SHADOW, 110),
                          255);
            }
        }
        paint_put(s, tx, ty, 0, 0);
        paint_put(s, tx + TILE_SIZE - 1, ty, 0, 0);
    }
}

/* ---- Presents ------------------------------------------------------------ */

typedef struct Wrapping {
    uint32_t outline, light, box, shade;
    uint32_t ribbon_light, ribbon, ribbon_shade;
} Wrapping;

static const Wrapping k_wrappings[PRESENT_VARIANTS] = {
    { 0x5a1226, 0xff6f60, 0xe0352b, 0xa3212f, 0xfff0a0, 0xffd23f, 0xc8922a },
    { 0x0f3a2a, 0x62d67c, 0x2f9a4a, 0x1f6a3a, 0xff8272, 0xe0352b, 0x9c1f27 },
    { 0x1a2a6a, 0x86b6ff, 0x4a7de0, 0x2f4fa8, 0xffffff, 0xe6eeff, 0xaebfe8 },
    /* the box colours here must stay equal to present_box_rgb() (tilestyle.h) */
};

static void paint_present(SDL_Surface *s, int tx, int ty, int arg)
{
    const Wrapping *w = &k_wrappings[arg];

    for (int y = 0; y < k_present.rows; y++) {
        for (int x = 0; x < TILE_SIZE; x++) {
            uint32_t rgb = w->box;
            switch (k_present.lines[y][x]) {
            case 'o': rgb = w->outline; break;
            case 'L': rgb = w->light; break;
            case 'd': rgb = w->shade; break;
            case 'Q': rgb = w->ribbon_light; break;
            case 'R': rgb = w->ribbon; break;
            case 'P': rgb = w->ribbon_shade; break;
            default: break;
            }
            paint_put(s, tx + x, ty + y, rgb, 255);
        }
    }
    paint_put(s, tx + 2, ty + 2, 0xffffff, 255);    /* a point of shine */
    paint_put(s, tx + 3, ty + 2, w->light, 255);
}

/* ---- Ladders -------------------------------------------------------------- */
/*
 * A wooden ladder. Its tile is 16 px but the ladder is LADDER_SPRITE_W wide,
 * wider than the tile by LADDER_OVERHANG each side (it is drawn that far out;
 * the rails stand beside what is next to it, and Bernie's hands fit on them):
 * two rails with a light edge, a shaded side and a dark outline, and rungs every
 * LADDER_RUNG_GAP rows (two to a tile), so the rungs line up from one tile to the
 * next. The look
 * (0..LADDER_VARIANTS-1) puts snow on a different third of the rungs and rails;
 * the top tile (arg LADDER_VARIANTS) has the rails end three rows down, capped
 * with snow.
 */
static void paint_ladder(SDL_Surface *s, int tx, int ty, int arg)
{
    static const uint32_t k_out = 0x2e1c17, k_lit = 0xc08a45, k_mid = 0x8a5a2b,
                          k_dark = 0x5f3b21, k_rung_lit = 0xd9a45a,
                          k_rung = 0x9a6a37, k_rung_dark = 0x6b4426,
                          k_snow = 0xf4f9ff, k_snow_shade = 0xb4cdee;
    static const int k_rails[2] = { 0, LADDER_SPRITE_W - 4 };
    const bool top = arg == LADDER_VARIANTS;
    const int look = top ? 0 : arg;
    const int first = top ? 3 : 0;

    for (int r = 0; r < 2; r++) {
        const int x0 = k_rails[r];
        for (int y = first; y < TILE_SIZE; y++) {
            const bool grain = hash2(x0, y + 5 * look, 0x1add3u) % 6u == 0u;
            paint_put(s, tx + x0, ty + y, k_out, 255);
            paint_put(s, tx + x0 + 1, ty + y, grain ? k_mid : k_lit, 255);
            paint_put(s, tx + x0 + 2, ty + y, grain ? k_dark : k_mid, 255);
            paint_put(s, tx + x0 + 3, ty + y, k_out, 255);
        }
        if (top) {                              /* the rail tips, rounded, in snow */
            paint_put(s, tx + x0, ty + first, 0, 0);
            paint_put(s, tx + x0 + 3, ty + first, 0, 0);
            paint_put(s, tx + x0 + 1, ty + first - 1, k_out, 255);
            paint_put(s, tx + x0 + 2, ty + first - 1, k_out, 255);
            paint_put(s, tx + x0 + 1, ty + first, k_snow, 255);
            paint_put(s, tx + x0 + 2, ty + first, k_snow_shade, 255);
            paint_put(s, tx + x0 + 1, ty + first + 1, k_snow, 255);
            paint_put(s, tx + x0 + 2, ty + first + 1, k_snow, 255);
            paint_put(s, tx + x0, ty + first + 1, k_snow, 255);
            paint_put(s, tx + x0 + 3, ty + first + 1, k_snow_shade, 255);
        }
    }
    const int inner_first = k_rails[0] + 4;
    const int inner_last = k_rails[1] - 1;
    for (int y = first + (top ? 1 : 0); y < TILE_SIZE; y++) {
        /* A rung is three rows: lit, body, shaded underside. */
        const int in_rung = y % LADDER_RUNG_GAP - LADDER_RUNG_ROW;
        if (in_rung == 0 || in_rung == 1) {
            for (int x = inner_first; x <= inner_last; x++) {
                paint_put(s, tx + x, ty + y, in_rung == 0 ? k_rung_lit : k_rung, 255);
                if (in_rung == 1 && y + 1 < TILE_SIZE) {
                    paint_put(s, tx + x, ty + y + 1, k_rung_dark, 255);
                }
            }
        }
    }
    /* Snow settled on some of the rungs, and a little on the rails. */
    for (int rung = 0; rung < TILE_SIZE / LADDER_RUNG_GAP; rung++) {
        const int y = rung * LADDER_RUNG_GAP + LADDER_RUNG_ROW - 1;   /* above this rung */
        const uint32_t h = hash2(look, rung + (top ? 9 : 0), 0x5a0eu);
        if (y >= first + (top ? 2 : 0) && h % 3u == (uint32_t)look % 3u) {
            const int x = inner_first + 1 + (int)((h >> 4) % 6u);
            paint_put(s, tx + x, ty + y, k_snow, 255);
            paint_put(s, tx + x + 1, ty + y, k_snow, 255);
            paint_put(s, tx + x + 2, ty + y, k_snow_shade, 255);
        }
        if (y >= first + 2 && (h >> 9) % 4u == 0u) {
            paint_put(s, tx + k_rails[(h >> 12) & 1u] + 1, ty + y + 2, k_snow, 255);
        }
    }
}

/* ---- Small effects ------------------------------------------------------- */

/* A ball of snow dust: lit from the upper right, with a feathered edge. */
static void paint_puff(SDL_Surface *s, int tx, int ty, int arg)
{
    const int radius = arg + 1;
    const float centre = (float)radius;
    const float limit = (float)radius + 0.5f;

    for (int y = 0; y <= radius * 2; y++) {
        for (int x = 0; x <= radius * 2; x++) {
            const float dx = (float)x - centre;
            const float dy = (float)y - centre;
            const float dist = sqrtf(dx * dx + dy * dy);
            if (dist > limit) {
                continue;
            }
            if (dist > limit - 1.0f && ((x + y) & 1) != 0 && radius > 1) {
                continue;                       /* feathered rim */
            }
            const bool shaded = (dy - dx) > (float)radius * 0.6f;
            paint_put(s, tx + x, ty + y, shaded ? 0xb4c8ec : 0xf2f8ff, 255);
        }
    }
}

/*
 * ---- The gold coin --------------------------------------------------------
 * A real little cylinder, turned about its upright axis in COIN_SPIN_FRAMES
 * steps, so it reads as solid: the face with a bevel (lit from the top left)
 * and an embossed slot, which narrows as it turns; its thickness showing as a
 * milled rim (alternate light and dark rows, like the edge of a real coin);
 * and, from its back, the same face. A diagonal glint sweeps the face near
 * front-on. Everything is whole pixels, outlined in dark bronze.
 */
#define COIN_OUTLINE   0x5a3300u
#define COIN_FACE      0xf7c21fu
#define COIN_FACE_LIT  0xffe27au
#define COIN_FACE_HI   0xfff4b0u
#define COIN_BEVEL_LIT 0xffe27au
#define COIN_BEVEL_DIM 0xc4830au
#define COIN_SLOT      0xb9780au
#define COIN_SLOT_LIP  0xffe98au
#define COIN_RIM_LIGHT 0xe8ad14u
#define COIN_RIM_DARK  0xa8700au
#define COIN_GLINT     0xfffbe0u

static void paint_coin(SDL_Surface *s, int tx, int ty, int frame)
{
    enum { N = COIN_SPRITE_SIZE };
    const float angle = (float)frame * 6.2831853f / (float)COIN_SPIN_FRAMES;
    const float c = cosf(angle);
    const float sn = sinf(angle);
    const float side = c >= 0.0f ? 1.0f : -1.0f;
    const float radius = (float)N / 2.0f;
    const float half_thick = 1.25f;
    const float visible_x = radius + side * sn * half_thick;   /* the cap we see */
    const float hidden_x = radius - side * sn * half_thick;
    const float lo_x = fminf(visible_x, hidden_x);
    const float hi_x = fmaxf(visible_x, hidden_x);
    const float squash = fabsf(c);

    bool inside[N][N];
    bool on_face[N][N];
    for (int y = 0; y < N; y++) {
        const float dy = (float)y + 0.5f - radius;
        const float row = sqrtf(fmaxf(radius * radius - dy * dy, 0.0f)) * squash;
        for (int x = 0; x < N; x++) {
            const float px = (float)x + 0.5f;
            inside[y][x] = px >= lo_x - row && px <= hi_x + row;
            on_face[y][x] = fabsf(px - visible_x) <= row;
        }
    }

    /* The sweep of the glint, in the frames nearest face-on (front or back). */
    static const int k_glint_frames[6] = { 14, 15, 0, 6, 7, 8 };
    float glint = 99.0f;
    for (int i = 0; i < 6; i++) {
        if (frame == k_glint_frames[i]) {
            glint = (float)((i % 3) - 1) * 3.2f - 0.5f;
        }
    }

    for (int y = 0; y < N; y++) {
        const float dy = (float)y + 0.5f - radius;
        for (int x = 0; x < N; x++) {
            if (!inside[y][x]) {
                continue;
            }
            const bool edge = x == 0 || y == 0 || x == N - 1 || y == N - 1 ||
                              !inside[y][x - 1] || !inside[y][x + 1] ||
                              !inside[y - 1][x] || !inside[y + 1][x];
            uint32_t rgb;
            if (edge) {
                rgb = COIN_OUTLINE;
            } else if (!on_face[y][x]) {
                /* The milled rim: light and dark in turn, brighter up top. */
                rgb = ((y + (dy < 0.0f ? 0 : 1)) & 1) == 0 ? COIN_RIM_LIGHT
                                                           : COIN_RIM_DARK;
            } else {
                const float dx = (float)x + 0.5f - visible_x;
                const float u = squash > 0.2f ? dx / (radius * squash) : 0.0f;
                const float v = dy / radius;
                const float rr = u * u + v * v;
                const bool lit = (dx + dy) < 0.0f;            /* lit from the top left */
                if (rr > 0.5f) {
                    rgb = lit ? COIN_BEVEL_LIT : COIN_BEVEL_DIM;
                } else {
                    rgb = lit && (dx + dy) < -2.2f ? COIN_FACE_LIT : COIN_FACE;
                }
                /* The embossed slot: a dark groove with a bright lip below it. */
                const bool slot = fabsf(dx) <= 0.9f && fabsf(dy) <= 2.6f;
                const bool lip = fabsf(dx - 1.0f) <= 0.9f && fabsf(dy - 1.0f) <= 2.6f;
                if (squash > 0.45f) {
                    if (slot) {
                        rgb = COIN_SLOT;
                    } else if (lip && rr < 0.5f) {
                        rgb = COIN_SLOT_LIP;
                    }
                }
                if (glint < 90.0f && rr < 0.62f && fabsf((dx - dy) - glint) < 0.75f) {
                    rgb = COIN_GLINT;
                }
            }
            paint_put(s, tx + x, ty + y, rgb, 255);
        }
    }
}

SpriteId sprite_coin(float turn)
{
    int step = (int)floorf(turn * (float)COIN_SPIN_FRAMES);
    step = ((step % COIN_SPIN_FRAMES) + COIN_SPIN_FRAMES) % COIN_SPIN_FRAMES;
    return (SpriteId)(SPRITE_COIN_0 + step);
}

/* ------------------------------------------------------------------------
 * The atlas
 * ---------------------------------------------------------------------- */

#define ATLAS_WIDTH 256

/* The upright tucked-up Bernie as one grid of glyphs: body, then his head. */
static void compose_tuck(char grid[TUCK_SIZE][TUCK_SIZE])
{
    memset(grid, '.', (size_t)TUCK_SIZE * TUCK_SIZE);
    const struct { const Bitmap *bitmap; int x; int y; } parts[] = {
        { &k_tuck_body, 0, 0 },
        { &k_head, TUCK_HEAD_X, TUCK_HEAD_Y },
        { &k_eye_open, TUCK_HEAD_X + 9, TUCK_HEAD_Y + 6 },
        { &k_mouth_smile, TUCK_HEAD_X + 9, TUCK_HEAD_Y + 9 },
    };
    for (size_t i = 0; i < sizeof parts / sizeof parts[0]; i++) {
        const Bitmap *bitmap = parts[i].bitmap;
        const int width = (int)strlen(bitmap->lines[0]);
        for (int row = 0; row < bitmap->rows; row++) {
            for (int col = 0; col < width; col++) {
                const int gx = parts[i].x + col;
                const int gy = parts[i].y + row;
                const char glyph = bitmap->lines[row][col];
                if (glyph != '.' && gx < TUCK_SIZE && gy < TUCK_SIZE) {
                    grid[gy][gx] = glyph;
                }
            }
        }
    }
}

/*
 * Paints the tucked-up Bernie turned `arg` eighths of a turn clockwise. The
 * ball is rotated about its centre by sampling the nearest pixel of the art,
 * so every pixel stays a whole, hard-edged square; at the quarter turns this
 * is an exact turn of the art.
 */
static void paint_somersault(SDL_Surface *s, int x, int y, int arg)
{
    char grid[TUCK_SIZE][TUCK_SIZE];
    compose_tuck(grid);

    const float angle = (float)arg * (3.14159265f / 4.0f);
    const float c = cosf(angle);
    const float sn = sinf(angle);
    const float pivot_x = SPRITE_PLAYER_SIZE / 2.0f;
    const float pivot_y = (float)(SPRITE_PLAYER_SIZE - SOMERSAULT_PIVOT_Y);
    const float half = (float)TUCK_SIZE / 2.0f;

    for (int py = 0; py < SPRITE_PLAYER_SIZE; py++) {
        for (int px = 0; px < SPRITE_PLAYER_SIZE; px++) {
            const float u = (float)px + 0.5f - pivot_x;
            const float v = (float)py + 0.5f - pivot_y;
            const int col = (int)floorf(u * c + v * sn + half);
            const int row = (int)floorf(-u * sn + v * c + half);
            uint32_t rgb;
            if (col < 0 || col >= TUCK_SIZE || row < 0 || row >= TUCK_SIZE ||
                grid[row][col] == '.' ||
                !palette_lookup(grid[row][col], &rgb)) {
                continue;
            }
            paint_put(s, x + px, y + py, rgb, 255);
        }
    }
}

/* ---- Candy canes ---------------------------------------------------------- */
/*
 * Every cane sprite is painted from the same description: a path (a straight
 * shaft that ends in a crook) swept 4px wide, with red and white stripes that
 * run diagonally along it, a dark outline round it and a shaded side away from
 * the moon. The variants differ only in where the path starts, which way it
 * points and how big it is, so a cane looks the same planted, carried, swung
 * and flying. Every pixel is a whole square.
 */
typedef struct CaneShape {
    int w, h;               /* the sprite's size */
    float x, y;             /* where the path starts: the foot of the shaft */
    float degrees;          /* the direction it first heads, y down: -90 is up */
    float length;           /* of the straight shaft */
    float radius;           /* of the crook (0 for none) */
    int curl;               /* +1 turns the crook clockwise, -1 the other way */
    float half;             /* half the cane's width */
    float period;           /* length of one stripe */
    bool mound;             /* sunk in a little heap of snow */
} CaneShape;

enum { CANE_VARIANTS = 6, CANE_MAX_POINTS = 160, CANE_MAX_W = SLASH_SIZE, CANE_MAX_H = SLASH_SIZE };

static const CaneShape k_cane_shapes[CANE_VARIANTS] = {
    { 28, 28, 14.0f, 25.0f, -90.0f, 18.0f, 3.5f, +1, 2.0f, 4.0f, true },   /* stand */
    { 22, 22, 3.0f, 20.0f, -52.0f, 13.0f, 3.5f, -1, 2.0f, 4.0f, false },   /* carry */
    { 22, 22, 19.0f, 20.0f, -118.0f, 14.0f, 3.5f, -1, 2.0f, 4.0f, false }, /* back */
    { 22, 12, 1.0f, 8.0f, 0.0f, 13.0f, 3.0f, -1, 2.0f, 4.0f, false },      /* swing */
    { 24, 24, 15.0f, 20.0f, -90.0f, 13.0f, 3.5f, +1, 2.0f, 4.0f, false },  /* spin */
    { 8, 24, 4.0f, 24.0f, -90.0f, 24.0f, 0.0f, +1, 2.0f, 4.0f, false },    /* bits */
};

/* The path as points half a pixel apart, with how far along each one is. */
static int cane_path(const CaneShape *shape, Vec2 *points, float *along)
{
    const float rad = shape->degrees * (3.14159265f / 180.0f);
    const float step = 0.5f;
    int n = 0;

    for (float d = 0.0f; d <= shape->length && n < CANE_MAX_POINTS; d += step) {
        points[n] = (Vec2){ shape->x + cosf(rad) * d, shape->y + sinf(rad) * d };
        along[n++] = d;
    }
    if (shape->radius > 0.0f) {
        const float curl = (float)shape->curl;
        const Vec2 end = { shape->x + cosf(rad) * shape->length,
                           shape->y + sinf(rad) * shape->length };
        const Vec2 centre = { end.x - curl * shape->radius * -sinf(rad),
                              end.y - curl * shape->radius * cosf(rad) };
        const float start = rad - curl * (3.14159265f / 2.0f);
        const float sweep = 4.0f;               /* a little over 230 degrees */
        for (float t = step / shape->radius; t <= sweep && n < CANE_MAX_POINTS;
             t += step / shape->radius) {
            const float a = start + curl * t;
            points[n] = (Vec2){ centre.x + cosf(a) * shape->radius,
                                centre.y + sinf(a) * shape->radius };
            along[n++] = shape->length + t * shape->radius;
        }
    }
    return n;
}

/* The heap of snow a planted cane stands in, over the foot of the shaft. */
static void cane_mound(char grid[CANE_MAX_H][CANE_MAX_W], const CaneShape *shape)
{
    const int cx = (int)shape->x;
    const int cy = (int)shape->y;
    static const int k_half_width[4] = { 3, 5, 6, 4 };      /* rows cy-1 .. cy+2 */
    for (int i = 0; i < 4; i++) {
        const int y = cy - 1 + i;
        if (y < 0 || y >= shape->h) {
            continue;
        }
        for (int dx = -k_half_width[i]; dx < k_half_width[i]; dx++) {
            const int x = cx + dx;
            if (x >= 0 && x < shape->w) {
                grid[y][x] = (i == 3 || dx < -k_half_width[i] + 2) ? 'c' : 'w';
            }
        }
    }
}

/*
 * Arguments below CANE_VARIANTS are the shapes above. The planted cane comes
 * in CANE_TILT_VARIANTS leans, numbered from CANE_VARIANTS: the same cane with
 * its shaft turned about the foot, painted that way (not a turned picture), so
 * the stripes and edges stay clean.
 */
static CaneShape cane_shape(int arg)
{
    if (arg < CANE_VARIANTS) {
        return k_cane_shapes[arg];
    }
    const int first_slash = CANE_VARIANTS + CANE_TILT_VARIANTS;
    if (arg >= first_slash) {
        /* The blade of a swung sword: the swing's cane, turned about the hand. */
        CaneShape shape = k_cane_shapes[3];
        shape.w = shape.h = SLASH_SIZE;
        shape.x = shape.y = (float)(SLASH_SIZE / 2);
        shape.degrees = (float)(SLASH_FIRST_DEGREES +
                                (arg - first_slash) * SLASH_STEP_DEGREES);
        return shape;
    }
    CaneShape shape = k_cane_shapes[0];
    shape.degrees += (float)(arg - CANE_VARIANTS - CANE_TILT_VARIANTS / 2) *
                     (float)CANE_TILT_STEP_DEGREES;
    return shape;
}

SpriteId sprite_cane_stand(float tilt, bool flipped)
{
    const float lean = flipped ? -tilt : tilt;
    int step = (int)floorf(lean / (float)CANE_TILT_STEP_DEGREES + 0.5f);
    const int limit = CANE_TILT_VARIANTS / 2;
    step = step < -limit ? -limit : (step > limit ? limit : step);
    return (SpriteId)(SPRITE_CANE_STAND_0 + limit + step);
}

SpriteId sprite_cane_slash(float degrees)
{
    int step = (int)floorf((degrees - (float)SLASH_FIRST_DEGREES) /
                           (float)SLASH_STEP_DEGREES + 0.5f);
    step = step < 0 ? 0 : (step >= SLASH_VARIANTS ? SLASH_VARIANTS - 1 : step);
    return (SpriteId)(SPRITE_CANE_SLASH_0 + step);
}

static void paint_cane(SDL_Surface *s, int x, int y, int arg)
{
    const CaneShape shape_value = cane_shape(arg);
    const CaneShape *shape = &shape_value;
    Vec2 points[CANE_MAX_POINTS];
    float along[CANE_MAX_POINTS];
    const int n = cane_path(shape, points, along);
    char grid[CANE_MAX_H][CANE_MAX_W];
    memset(grid, '.', sizeof grid);

    for (int py = 0; py < shape->h; py++) {
        for (int px = 0; px < shape->w; px++) {
            const float cx = (float)px + 0.5f;
            const float cy = (float)py + 0.5f;
            float best = 1e9f;
            int at = 0;
            for (int i = 0; i < n; i++) {
                const float dx = cx - points[i].x;
                const float dy = cy - points[i].y;
                if (dx * dx + dy * dy < best) {
                    best = dx * dx + dy * dy;
                    at = i;
                }
            }
            const float distance = sqrtf(best);
            if (distance > shape->half + 1.0f) {
                continue;
            }
            if (distance > shape->half) {
                grid[py][px] = 'K';
                continue;
            }

            /* Which side of the path: the right-hand side faces the moon. */
            const Vec2 a = points[at > 0 ? at - 1 : 0];
            const Vec2 b = points[at < n - 1 ? at + 1 : n - 1];
            float dirx = b.x - a.x;
            float diry = b.y - a.y;
            const float len = sqrtf(dirx * dirx + diry * diry);
            dirx = len > 0.0f ? dirx / len : 0.0f;
            diry = len > 0.0f ? diry / len : 0.0f;
            const float side = dirx * (cy - points[at].y) -
                               diry * (cx - points[at].x);

            /* Stripes slant: the phase shifts across the width. */
            const int band = (int)floorf((along[at] + side * 0.9f) /
                                         shape->period);
            const bool red = (((band % 2) + 2) % 2) == 1;
            const bool dark = side < -0.5f * shape->half;
            grid[py][px] = red ? (dark ? 'r' : 'R') : (dark ? 'c' : 'W');
        }
    }
    if (shape->mound) {
        cane_mound(grid, shape);
    }

    for (int py = 0; py < shape->h; py++) {
        for (int px = 0; px < shape->w; px++) {
            uint32_t rgb;
            if (grid[py][px] != '.' && palette_lookup(grid[py][px], &rgb)) {
                paint_put(s, x + px, y + py, rgb, 255);
            }
        }
    }
}


/*
 * ---- The golden boomerang ------------------------------------------------------
 * Painted by sampling a shape, so every angle is a clean whole-pixel picture
 * (not a turned one): two tapering arms meeting at an elbow, opening 105
 * degrees, in four golds lit from the upper right, with a dark outline that the
 * moonlit finish (polish_sprite) then tints.
 */
#define BOOM_OPENING_DEGREES 105.0f     /* between the arms */
#define BOOM_ARM_LENGTH 7.5f
#define BOOM_HALF_WIDTH_ELBOW 1.8f
#define BOOM_HALF_WIDTH_TIP 1.25f
#define BOOM_RAD 0.017453293f

enum { BOOM_NONE, BOOM_OUTLINE, BOOM_LIGHT, BOOM_MID, BOOM_SHADE, BOOM_DEEP };

typedef struct BoomShape {
    Vec2 elbow;
    float dir[2];       /* each arm's direction, degrees clockwise from +x */
    float length[2];
} BoomShape;

/* What a point is: BOOM_NONE (empty), the outline, or one of the golds. */
static int boom_tone(const BoomShape *shape, float px, float py)
{
    static const float k_light_x = 0.55f;       /* toward the moon: up and right */
    static const float k_light_y = -0.83f;
    float best = 1e9f;
    float lateral = 0.0f;

    for (int i = 0; i < 2; i++) {
        const float dx = cosf(shape->dir[i] * BOOM_RAD);
        const float dy = sinf(shape->dir[i] * BOOM_RAD);
        const float rx = px - shape->elbow.x;
        const float ry = py - shape->elbow.y;
        float along = rx * dx + ry * dy;
        along = along < 0.0f ? 0.0f : (along > shape->length[i] ? shape->length[i] : along);
        const float qx = shape->elbow.x + dx * along;
        const float qy = shape->elbow.y + dy * along;
        const float ox = px - qx;
        const float oy = py - qy;
        const float t = along / shape->length[i];
        const float half = BOOM_HALF_WIDTH_ELBOW +
                           (BOOM_HALF_WIDTH_TIP - BOOM_HALF_WIDTH_ELBOW) * t;
        const float d = sqrtf(ox * ox + oy * oy) - half;
        if (d < best) {
            best = d;
            lateral = (ox * k_light_x + oy * k_light_y) / half;
        }
    }
    if (best > 0.95f) {
        return BOOM_NONE;
    }
    if (best > 0.0f) {
        return BOOM_OUTLINE;
    }
    if (lateral > 0.35f) {
        return BOOM_LIGHT;
    }
    if (lateral < -0.8f) {
        return BOOM_DEEP;
    }
    return lateral < -0.3f ? BOOM_SHADE : BOOM_MID;
}

static void boom_put(SDL_Surface *s, int x, int y, int tone)
{
    static const uint32_t k_gold[6] = { 0, 0x1b1018, 0xfff0a0, 0xffd23f, 0xc8922a,
                                        0x8f5f1a };
    if (tone != BOOM_NONE) {
        paint_put(s, x, y, k_gold[tone], 255);
    }
}

/* Argument: the spin step (0 .. BOOMERANG_SPIN_FRAMES - 1), or, from there on,
 * a planted one leaning by (arg - BOOMERANG_SPIN_FRAMES) steps. */
static void paint_boomerang(SDL_Surface *s, int x, int y, int arg)
{
    if (arg < BOOMERANG_SPIN_FRAMES) {
        /* Open to the right, then turned about its middle. */
        const float angle = (float)arg * 360.0f / (float)BOOMERANG_SPIN_FRAMES;
        const float half_open = BOOM_OPENING_DEGREES / 2.0f;
        BoomShape shape = { { 0.0f, 0.0f },
                            { angle - half_open, angle + half_open },
                            { BOOM_ARM_LENGTH, BOOM_ARM_LENGTH } };
        /* The middle of the two arms is what stays still. */
        const float centre = BOOM_ARM_LENGTH / 2.0f * cosf(half_open * BOOM_RAD);
        shape.elbow = (Vec2){ -centre * cosf(angle * BOOM_RAD),
                              -centre * sinf(angle * BOOM_RAD) };
        const float mid = (float)BOOMERANG_SPIN_SIZE / 2.0f;
        for (int py = 0; py < BOOMERANG_SPIN_SIZE; py++) {
            for (int px = 0; px < BOOMERANG_SPIN_SIZE; px++) {
                boom_put(s, x + px, y + py,
                         boom_tone(&shape, (float)px + 0.5f - mid,
                                   (float)py + 0.5f - mid));
            }
        }
        return;
    }

    /* Stuck in the snow: one arm buried upright, the other held out to the
     * right and a little up, the whole turned about the foot. */
    const float lean = (float)(arg - BOOMERANG_SPIN_FRAMES - BOOMERANG_TILT_VARIANTS / 2) *
                       (float)BOOMERANG_TILT_STEP_DEGREES;
    const float upright = 11.0f;
    const float foot_x = (float)BOOMERANG_STAND_BASE_X + 0.5f;
    const float foot_y = (float)BOOMERANG_STAND_BASE_Y;
    const float c = cosf(lean * BOOM_RAD);
    const float sn = sinf(lean * BOOM_RAD);
    /* The elbow, `upright` above the foot, turned about it. */
    BoomShape shape = { { foot_x + upright * sn, foot_y - upright * c },
                        { 90.0f + lean, -15.0f + lean },
                        { upright, BOOM_ARM_LENGTH + 1.0f } };
    char grid[BOOMERANG_STAND_H][BOOMERANG_STAND_W];
    memset(grid, 0, sizeof grid);
    for (int py = 0; py < BOOMERANG_STAND_H; py++) {
        for (int px = 0; px < BOOMERANG_STAND_W; px++) {
            grid[py][px] = (char)boom_tone(&shape, (float)px + 0.5f,
                                           (float)py + 0.5f);
        }
    }
    for (int py = 0; py < BOOMERANG_STAND_H; py++) {
        for (int px = 0; px < BOOMERANG_STAND_W; px++) {
            boom_put(s, x + px, y + py, grid[py][px]);
        }
    }
    /* The heap of snow it stands in, over the foot. */
    static const int k_half_width[4] = { 3, 5, 6, 4 };
    const int base_y = BOOMERANG_STAND_BASE_Y;
    for (int i = 0; i < 4; i++) {
        for (int dx = -k_half_width[i]; dx < k_half_width[i]; dx++) {
            const int px = BOOMERANG_STAND_BASE_X + dx;
            const int py = base_y - 1 + i;
            if (px >= 0 && px < BOOMERANG_STAND_W && py < BOOMERANG_STAND_H) {
                paint_put(s, x + px, y + py,
                          (i == 3 || dx < -k_half_width[i] + 2) ? 0xb4cdee : 0xf1f6ff,
                          255);
            }
        }
    }
}

SpriteId sprite_boomerang_spin(float degrees)
{
    int step = (int)floorf(degrees * (float)BOOMERANG_SPIN_FRAMES / 360.0f + 0.5f);
    step = ((step % BOOMERANG_SPIN_FRAMES) + BOOMERANG_SPIN_FRAMES) %
           BOOMERANG_SPIN_FRAMES;
    return (SpriteId)(SPRITE_BOOMERANG_SPIN_0 + step);
}

SpriteId sprite_boomerang_stand(float tilt, bool flipped)
{
    const float lean = flipped ? -tilt : tilt;
    int step = (int)floorf(lean / (float)BOOMERANG_TILT_STEP_DEGREES + 0.5f);
    const int limit = BOOMERANG_TILT_VARIANTS / 2;
    step = step < -limit ? -limit : (step > limit ? limit : step);
    return (SpriteId)(SPRITE_BOOMERANG_STAND_0 + limit + step);
}

/*
 * ---- Evil penguins -----------------------------------------------------------
 * Painted for each size and frame from proportions, so every size is crisp
 * whole pixels (nothing is scaled): an egg of dark moonlit blue with an
 * ice-white belly, white eye patches with red eyes under angry brows, an
 * orange beak and feet, two flippers. The cell is the box plus a margin
 * (PENGUIN_PAD_X sideways, PENGUIN_PAD_Y above) for the beak, the flippers and
 * the dark outline; the penguin faces right.
 */
enum { PENGUIN_MAX_W = 28, PENGUIN_MAX_H = 34 };

#define PENGUIN_NONE (-1)
static const uint32_t k_pg_outline = 0x14122a;
static const uint32_t k_pg_body = 0x2c3160;
static const uint32_t k_pg_body_lit = 0x3f4a86;
static const uint32_t k_pg_rim = 0x6a79bd;
static const uint32_t k_pg_flipper = 0x232852;
static const uint32_t k_pg_belly = 0xe8eefc;
static const uint32_t k_pg_belly_shade = 0xaab8e0;
static const uint32_t k_pg_belly_deep = 0x8394cc;
static const uint32_t k_pg_beak = 0xffb02e;
static const uint32_t k_pg_beak_shade = 0xd9781e;
static const uint32_t k_pg_mouth = 0x8e1c2c;
static const uint32_t k_pg_foot = 0xff9a1f;
static const uint32_t k_pg_foot_shade = 0xc9601a;
static const uint32_t k_pg_eye = 0xe0352b;
static const uint32_t k_pg_eye_glint = 0xffe9a8;

typedef struct PenguinCanvas {
    int w, h;
    int32_t px[PENGUIN_MAX_H][PENGUIN_MAX_W];
} PenguinCanvas;

static void pg_set(PenguinCanvas *c, int x, int y, uint32_t rgb)
{
    if (x >= 0 && y >= 0 && x < c->w && y < c->h) {
        c->px[y][x] = (int32_t)rgb;
    }
}

static bool pg_on(const PenguinCanvas *c, int x, int y)
{
    return x >= 0 && y >= 0 && x < c->w && y < c->h &&
           c->px[y][x] != PENGUIN_NONE;
}

/* A flipper: a two-pixel-wide stroke from the shoulder to the tip. */
static void pg_flipper(PenguinCanvas *c, float sx, float sy, float tx, float ty,
                       uint32_t rgb, uint32_t rim)
{
    const int steps = (int)(fmaxf(fabsf(tx - sx), fabsf(ty - sy)) * 2.0f) + 1;
    for (int i = 0; i <= steps; i++) {
        const float t = (float)i / (float)steps;
        const int x = (int)floorf(sx + (tx - sx) * t);
        const int y = (int)floorf(sy + (ty - sy) * t);
        pg_set(c, x, y, rgb);
        pg_set(c, x + 1, y, t < 0.5f ? rgb : rim);
        if (t < 0.7f) {
            pg_set(c, x, y + 1, rgb);
        }
    }
}

static void paint_penguin(SDL_Surface *s, int ox, int oy, int arg)
{
    const int size = arg / PENGUIN_FRAMES;
    const PenguinFrame frame = (PenguinFrame)(arg % PENGUIN_FRAMES);
    const int bw = (int)enemy_width(size);
    const int bh = (int)enemy_height(size);

    PenguinCanvas c;
    c.w = bw + 2 * PENGUIN_PAD_X;
    c.h = bh + 1 + PENGUIN_PAD_Y;
    for (int y = 0; y < PENGUIN_MAX_H; y++) {
        for (int x = 0; x < PENGUIN_MAX_W; x++) {
            c.px[y][x] = PENGUIN_NONE;
        }
    }

    const float lean = frame == PENGUIN_STEP_A ? 1.0f
                     : frame == PENGUIN_STEP_B ? -1.0f
                     : frame == PENGUIN_HURT ? -1.0f : 0.0f;
    const int foot_h = bh >= 24 ? 3 : 2;
    const float top = (float)PENGUIN_PAD_Y;
    const float bottom = (float)(PENGUIN_PAD_Y + bh - foot_h + 1);   /* exclusive */
    const float height = bottom - top;
    const float cx = (float)PENGUIN_PAD_X + (float)bw / 2.0f;
    const float rx = (float)bw / 2.0f;

    /* The head and shoulders sway; the feet stay put. */
    #define SWAY(y) (lean * (1.0f - ((float)(y) + 0.5f - top) / height))
    #define HALF(y) (rx * sqrtf(fmaxf(0.0f, 1.0f - powf(2.0f * (((float)(y) + 0.5f - top) / height) - 1.0f, 2.0f))))

    /* Rear flipper first, so the body covers its root. */
    const float shoulder_y = top + height * 0.40f;
    const float arm = height * 0.40f;
    const float swing = frame == PENGUIN_STEP_A ? -1.0f
                      : frame == PENGUIN_STEP_B ? 1.0f : 0.0f;
    if (frame == PENGUIN_HURT) {
        pg_flipper(&c, cx - rx + 1.0f, shoulder_y + 1.0f, cx - rx - 2.0f,
                   shoulder_y - arm * 0.9f, k_pg_flipper, k_pg_flipper);
    } else {
        pg_flipper(&c, cx - rx + 1.0f + SWAY(shoulder_y), shoulder_y,
                   cx - rx - 1.0f + swing, shoulder_y + arm,
                   k_pg_flipper, k_pg_flipper);
    }

    /* The body: an egg, wide at the belly. */
    for (int y = (int)top; y < (int)bottom; y++) {
        const float t = ((float)y + 0.5f - top) / height;
        const float centre = cx + SWAY(y);
        const float half = HALF(y) * (0.84f + 0.16f * t);
        for (int x = 0; x < c.w; x++) {
            const float dx = (float)x + 0.5f - centre;
            if (fabsf(dx) > half) {
                continue;
            }
            uint32_t rgb = k_pg_body;
            if (dx > half * 0.45f) {
                rgb = k_pg_body_lit;                    /* the moon is up right */
            }
            if (dx > half - 1.0f || t < 0.10f) {
                rgb = k_pg_rim;
            }
            pg_set(&c, x, y, rgb);
        }
    }

    /* The belly. */
    const float belly_y = top + height * 0.64f;
    const float belly_ry = height * 0.33f;
    const float belly_rx = rx * 0.60f;
    for (int y = (int)floorf(belly_y - belly_ry); y <= (int)ceilf(belly_y + belly_ry); y++) {
        const float v = ((float)y + 0.5f - belly_y) / belly_ry;
        if (fabsf(v) > 1.0f) {
            continue;
        }
        const float centre = cx + SWAY(belly_y) + rx * 0.10f;
        const float half = belly_rx * sqrtf(1.0f - v * v);
        for (int x = 0; x < c.w; x++) {
            const float dx = (float)x + 0.5f - centre;
            if (fabsf(dx) > half || !pg_on(&c, x, y)) {
                continue;
            }
            uint32_t rgb = k_pg_belly;
            if (dx < -half * 0.45f || v > 0.55f) {
                rgb = k_pg_belly_shade;
            }
            if (dx < -half * 0.75f && v > 0.1f) {
                rgb = k_pg_belly_deep;
            }
            pg_set(&c, x, y, rgb);
        }
    }

    /* Feet. A foot lifted in a step is drawn a row higher. */
    const int fw = bw >= 15 ? 4 : 3;
    const int foot_top = PENGUIN_PAD_Y + bh - foot_h;           /* first row */
    const bool lift_rear = frame == PENGUIN_STEP_A || frame == PENGUIN_HURT;
    const bool lift_front = frame == PENGUIN_STEP_B || frame == PENGUIN_HURT;
    for (int pass = 0; pass < 2; pass++) {
        const bool front = pass == 1;
        const bool lifted = front ? lift_front : lift_rear;
        const int x0 = (int)floorf(cx + (front ? 0.15f * rx : -0.62f * rx) + 0.5f);
        for (int row = 0; row < foot_h; row++) {
            const int y = foot_top + row - (lifted ? 1 : 0);
            const uint32_t rgb = row == foot_h - 1 ? k_pg_foot_shade : k_pg_foot;
            for (int i = 0; i < fw + (front ? 1 : 0); i++) {
                pg_set(&c, x0 + i, y, rgb);
            }
        }
    }

    /* The front flipper, over the belly. */
    if (frame == PENGUIN_HURT) {
        pg_flipper(&c, cx + rx * 0.55f, shoulder_y + 1.0f, cx + rx + 2.0f,
                   shoulder_y - arm * 0.9f, k_pg_body_lit, k_pg_rim);
    } else {
        pg_flipper(&c, cx + rx * 0.50f + SWAY(shoulder_y), shoulder_y,
                   cx + rx * 0.62f - swing, shoulder_y + arm,
                   k_pg_body_lit, k_pg_rim);
    }

    /* The face: a white patch, red eyes, angry brows, a beak. */
    const int eye_w = bw >= 14 ? 3 : 2;
    const int eye_y = (int)floorf(top + height * 0.21f + 0.5f);
    const float face_x = cx + SWAY(eye_y) + rx * 0.22f;
    const int rear_x = (int)floorf(face_x - (float)(2 * eye_w + 1) / 2.0f + 0.5f);
    const int front_x = rear_x + eye_w + 1;
    for (int y = eye_y - 2; y <= eye_y + 2; y++) {
        for (int x = rear_x - 1; x <= front_x + eye_w; x++) {
            const bool corner = (y == eye_y - 2 || y == eye_y + 2) &&
                                (x == rear_x - 1 || x == front_x + eye_w);
            if (!corner && pg_on(&c, x, y)) {
                pg_set(&c, x, y, k_pg_belly);
            }
        }
    }
    for (int e = 0; e < 2; e++) {
        const int x0 = e == 0 ? rear_x : front_x;
        for (int i = 0; i < eye_w; i++) {
            pg_set(&c, x0 + i, eye_y, i == 0 && frame != PENGUIN_HURT
                                          ? k_pg_eye_glint : k_pg_eye);
            pg_set(&c, x0 + i, eye_y + 1, k_pg_eye);
        }
    }
    /* The brows slope down toward the beak and dip into the inner corner of
     * each eye: a scowl. A hurt penguin's are raised instead. */
    for (int e = 0; e < 2; e++) {
        for (int i = 0; i <= eye_w; i++) {
            const int drop = (int)floorf((float)i * 2.0f / (float)eye_w + 0.5f);
            const int x = e == 0 ? rear_x - 1 + i : front_x + eye_w - i;
            pg_set(&c, x, frame == PENGUIN_HURT ? eye_y - 2 : eye_y - 2 + drop,
                   k_pg_outline);
        }
    }

    /* The beak sticks out of the front of the face, open if it is hurt. */
    const int beak_y = eye_y + 3 + (frame == PENGUIN_HURT ? 0 : 0);
    const float beak_edge = cx + SWAY(beak_y) + HALF(beak_y) * (0.84f + 0.16f * (((float)beak_y + 0.5f - top) / height));
    const int beak_x = (int)floorf(beak_edge) - 2;
    const int beak_len = bh >= 22 ? 5 : 4;
    for (int i = 0; i < beak_len; i++) {
        pg_set(&c, beak_x + i, beak_y, k_pg_beak);
    }
    if (frame == PENGUIN_HURT) {
        for (int i = 0; i < beak_len - 1; i++) {
            pg_set(&c, beak_x + i, beak_y + 1, k_pg_mouth);
        }
        for (int i = 0; i < beak_len - 2; i++) {
            pg_set(&c, beak_x + i, beak_y + 2, k_pg_beak_shade);
        }
    } else {
        for (int i = 0; i < beak_len - 2; i++) {
            pg_set(&c, beak_x + i, beak_y + 1, k_pg_beak_shade);
        }
    }

    /* A dark outline round everything. */
    for (int y = 0; y < c.h; y++) {
        for (int x = 0; x < c.w; x++) {
            if (pg_on(&c, x, y)) {
                continue;
            }
            if (pg_on(&c, x - 1, y) || pg_on(&c, x + 1, y) ||
                pg_on(&c, x, y - 1) || pg_on(&c, x, y + 1)) {
                paint_put(s, ox + x, oy + y, k_pg_outline, 255);
            }
        }
    }
    for (int y = 0; y < c.h; y++) {
        for (int x = 0; x < c.w; x++) {
            if (c.px[y][x] != PENGUIN_NONE) {
                paint_put(s, ox + x, oy + y, (uint32_t)c.px[y][x], 255);
            }
        }
    }
    #undef SWAY
    #undef HALF
}

SpriteId sprite_penguin(int size, PenguinFrame frame)
{
    size = size < 0 ? 0 : (size >= ENEMY_SIZES ? ENEMY_SIZES - 1 : size);
    return (SpriteId)(SPRITE_PENGUIN_0 + size * PENGUIN_FRAMES + (int)frame);
}


/*
 * ---- Pine trees ---------------------------------------------------------------
 * Painted for each size and snow pattern from proportions, so every size is
 * crisp whole pixels. Tiers of boughs, lowest first and each upper tier laid
 * over the one below with its ragged, scalloped edge and a shadow cast under
 * it; the moonlit side (right) is lighter and the left sinks into deep green.
 * Snow lies along the upper edge of every bough, thicker and brighter on the
 * moonlit side, with a few clumps on the tiers, a cap at the tip and a mound
 * round the foot of the trunk. A dark outline goes round the lot. The look
 * (0..TREE_LOOKS-1) changes the raggedness, the width of the tiers and where
 * the clumps sit; the renderer mirrors some trees for more variety.
 */
enum { TREE_MAX_W = 52, TREE_MAX_H = 78 };

#define TREE_NONE (-1)
static const uint32_t k_tr_outline = 0x08191c;
static const uint32_t k_tr_deep = 0x0e2a2a;
static const uint32_t k_tr_body = 0x1a4239;
static const uint32_t k_tr_mid = 0x245a47;
static const uint32_t k_tr_lit = 0x34805a;
static const uint32_t k_tr_high = 0x56a876;
static const uint32_t k_tr_snow = 0xf4f9ff;
static const uint32_t k_tr_snow_lit = 0xffffff;
static const uint32_t k_tr_snow_shade = 0xb6c9ee;
static const uint32_t k_tr_snow_deep = 0x8197cf;
static const uint32_t k_tr_trunk = 0x4b2f24;
static const uint32_t k_tr_trunk_lit = 0x70492f;
static const uint32_t k_tr_trunk_deep = 0x2e1c17;

typedef struct TreeCanvas {
    int w, h;
    int px[TREE_MAX_H][TREE_MAX_W];             /* colour, or TREE_NONE */
    signed char tier[TREE_MAX_H][TREE_MAX_W];   /* which tier, -2 trunk, -3 mound */
} TreeCanvas;

static bool tr_on(const TreeCanvas *c, int x, int y)
{
    return x >= 0 && y >= 0 && x < c->w && y < c->h && c->px[y][x] != TREE_NONE;
}

static void tr_set(TreeCanvas *c, int x, int y, uint32_t rgb, int tier)
{
    if (x >= 0 && y >= 0 && x < c->w && y < c->h) {
        c->px[y][x] = (int)rgb;
        c->tier[y][x] = (signed char)tier;
    }
}

static uint32_t tr_hash(int a, int b, int c, uint32_t salt)
{
    return hash2(a * 131 + c, b, salt);
}

/* One needle-textured bough pixel: `side` is -1 (shaded) .. +1 (moonlit). */
static uint32_t tr_bough_colour(int dx, int y, int side, uint32_t noise)
{
    uint32_t rgb = side > 0 ? k_tr_lit : (side < 0 ? k_tr_deep : k_tr_body);
    if (side == 0 && (noise & 3u) == 0u) {
        rgb = k_tr_mid;                         /* a few lighter needles */
    }
    if (((dx * 2 + y) % 5 + 5) % 5 == 0) {      /* diagonal needle streaks */
        rgb = rgb == k_tr_deep ? k_tr_body
            : (rgb == k_tr_body ? k_tr_mid
            : (rgb == k_tr_mid ? k_tr_lit : k_tr_high));
    }
    return rgb;
}

static void paint_tree(SDL_Surface *s, int ox, int oy, int arg)
{
    static TreeCanvas c;
    const int size = arg / TREE_LOOKS;
    const int look = arg % TREE_LOOKS;
    const int total = tree_height(size);
    const int width = tree_width(size);

    c.w = width + 2 * TREE_PAD_X;
    c.h = TREE_PAD_TOP + total + TREE_PAD_BELOW;
    for (int y = 0; y < TREE_MAX_H; y++) {
        for (int x = 0; x < TREE_MAX_W; x++) {
            c.px[y][x] = TREE_NONE;
            c.tier[y][x] = (signed char)TREE_NONE;
        }
    }
    const int cx = c.w / 2;
    const int ground = TREE_PAD_TOP + total;            /* the snow line's row */
    const int trunk_h = 4 + size / 2;
    const int trunk_half = size < 4 ? 1 : 2;

    /* The trunk, its foot sunk into the snow. */
    for (int y = ground - trunk_h; y < ground + TREE_PAD_BELOW; y++) {
        for (int dx = -trunk_half; dx <= trunk_half; dx++) {
            tr_set(&c, cx + dx, y,
                   dx == -trunk_half ? k_tr_trunk_deep
                   : (dx == trunk_half ? k_tr_trunk_lit : k_tr_trunk), -2);
        }
    }

    /* The boughs, lowest tier first. */
    const int first_row = TREE_PAD_TOP;
    const int last_row = ground - trunk_h;
    const int rows = last_row - first_row + 1;
    const int tiers = 2 + size / 2;
    int th = (rows * 2 + tiers) / (tiers + 1);          /* a tier's height */
    th = th < 6 ? 6 : th;
    const int max_half = (width - 1) / 2;
    int tier_top[8];
    int tier_half[8];

    for (int i = tiers - 1; i >= 0; i--) {
        const int top = first_row + (tiers > 1 ? i * (rows - th) / (tiers - 1) : 0);
        const float grow = 0.40f + 0.60f * (float)i / (float)(tiers > 1 ? tiers - 1 : 1);
        float reach = (float)max_half * grow * (0.88f + 0.12f * (float)look);
        reach = reach > (float)max_half ? (float)max_half : reach;
        const int bottom_half = (int)(reach + 0.5f);
        tier_top[i] = top;
        tier_half[i] = bottom_half;

        for (int r = 0; r < th; r++) {
            const int y = top + r;
            const int half = bottom_half * (r + 1) / th;
            const uint32_t h = tr_hash(i, r, look, 0x7ee1u);
            const int left = half + ((r >= 2 && (h & 7u) == 0u) ? 1 : 0) +
                             (r == th - 1 ? 1 : 0);
            const int right = half + ((r >= 2 && ((h >> 5) & 7u) == 0u) ? 1 : 0) +
                              (r == th - 1 ? 1 : 0);
            for (int dx = -left; dx <= right; dx++) {
                const int ext = dx < 0 ? left : right;
                int side = 0;
                if (dx > ext / 3 && dx > 0) {
                    side = 1;
                } else if (dx < -ext / 2) {
                    side = -1;
                }
                tr_set(&c, cx + dx, y,
                       tr_bough_colour(dx, y, side, tr_hash(dx, y, look, 0x11u)),
                       i);
            }
        }
        /* Scalloped boughs hanging from the tier's lower edge. */
        for (int dx = -bottom_half + 1; dx <= bottom_half - 1; dx++) {
            if ((((dx + look + i) % 3) + 3) % 3 == 0) {
                tr_set(&c, cx + dx, top + th, dx > 0 ? k_tr_mid : k_tr_body, i);
            }
        }
    }
    /* Shadow cast on a tier by the one above it: two rows under its edge. */
    for (int i = 0; i < tiers - 1; i++) {
        for (int x = 0; x < c.w; x++) {
            int bottom = -1;
            for (int y = 0; y < c.h; y++) {
                if (c.tier[y][x] == i) {
                    bottom = y;
                }
            }
            for (int k = 1; k <= 2 && bottom >= 0; k++) {
                const int y = bottom + k;
                if (y < c.h && c.tier[y][x] > i) {
                    c.px[y][x] = (int)(k == 1 ? k_tr_deep : k_tr_body);
                    if (k == 2 && x > cx) {
                        c.px[y][x] = (int)k_tr_deep;
                    }
                }
            }
        }
    }

    /* Snow along the upper edge of every bough, richer on the moonlit side. */
    for (int y = 0; y < c.h; y++) {
        for (int x = 0; x < c.w; x++) {
            const int t = c.tier[y][x];
            if (t < 0 || (y > 0 && c.tier[y - 1][x] != TREE_NONE)) {
                continue;
            }
            const bool lit = x >= cx;
            const uint32_t h = tr_hash(x, y, look, 0x5a0u);
            const int inward = lit ? -1 : 1;
            tr_set(&c, x, y, lit ? k_tr_snow_lit : k_tr_snow_shade, t);
            /* Underneath, and a pixel or two further in along the bough. */
            if (c.tier[y + 1][x] == t) {
                tr_set(&c, x, y + 1, lit ? k_tr_snow : k_tr_snow_shade, t);
            }
            if (c.tier[y][x + inward] == t && (h & 3u) != 0u) {
                tr_set(&c, x + inward, y, lit ? k_tr_snow : k_tr_snow_shade, t);
            }
            if (c.tier[y][x + 2 * inward] == t && (h & 1u) == 0u) {
                tr_set(&c, x + 2 * inward, y, lit ? k_tr_snow : k_tr_snow_shade, t);
            }
            if (lit && c.tier[y + 2][x] == t && ((h >> 4) & 1u) != 0u) {
                tr_set(&c, x, y + 2, k_tr_snow, t);
            }
        }
    }
    /* A few clumps resting on the tiers, in places that differ per look. */
    for (int i = 0; i < tiers; i++) {
        const int clumps = 2 + (int)(tr_hash(i, size, look, 0xc1u) % 3u);
        for (int k = 0; k < clumps; k++) {
            const uint32_t h = tr_hash(i, k, look + 3 * size, 0xc2u);
            const int span = tier_half[i] > 3 ? tier_half[i] - 2 : 1;
            const int x = cx + (int)(h % (uint32_t)(2 * span + 1)) - span;
            const int y = tier_top[i] + th / 3 + (int)((h >> 9) % (uint32_t)(th / 2 + 1));
            const bool lit = x >= cx;
            for (int dx = 0; dx < 3; dx++) {
                if (c.tier[y][x + dx] == i) {
                    tr_set(&c, x + dx, y, lit ? k_tr_snow : k_tr_snow_shade, i);
                }
            }
            if (c.tier[y + 1][x + 1] == i) {
                tr_set(&c, x + 1, y + 1, lit ? k_tr_snow : k_tr_snow_deep, i);
            }
        }
    }
    /* A snowy cap on the very tip. */
    tr_set(&c, cx, TREE_PAD_TOP, k_tr_snow_lit, 0);
    tr_set(&c, cx, TREE_PAD_TOP + 1, k_tr_snow, 0);
    tr_set(&c, cx + 1, TREE_PAD_TOP + 2, k_tr_snow_lit, 0);

    /* A little bank of snow banked round the foot of the trunk. */
    for (int k = 0; k < 2; k++) {
        const int y = ground - 2 + k;
        const int half = trunk_half + 1 + 2 * k;
        for (int dx = -half; dx <= half; dx++) {
            tr_set(&c, cx + dx, y, dx < -half / 2 ? k_tr_snow_shade : k_tr_snow, -3);
        }
    }

    /* A dark outline round everything, then the pixels themselves. */
    for (int y = 0; y < c.h; y++) {
        for (int x = 0; x < c.w; x++) {
            if (tr_on(&c, x, y)) {
                continue;
            }
            /* The drift of snow has no outline: it melts into the ground. */
            #define TR_EDGE(px, py) (tr_on(&c, (px), (py)) && c.tier[(py)][(px)] != -3)
            if (TR_EDGE(x - 1, y) || TR_EDGE(x + 1, y) ||
                TR_EDGE(x, y - 1) || TR_EDGE(x, y + 1)) {
                paint_put(s, ox + x, oy + y, k_tr_outline, 255);
            }
            #undef TR_EDGE
        }
    }
    for (int y = 0; y < c.h; y++) {
        for (int x = 0; x < c.w; x++) {
            if (c.px[y][x] != TREE_NONE) {
                paint_put(s, ox + x, oy + y, (uint32_t)c.px[y][x], 255);
            }
        }
    }
}

/* ---- Snowmen ---------------------------------------------------------------- */
/*
 * Parts, put together by the renderer (see snowman.h for what moves them).
 * The balls are lit from the upper right like the moon: six tones banded with a
 * short dithered seam, a cool bounce light on the shadow side, a little
 * sparkle, and an outline that is darker where it is in shadow. The head casts
 * a shadow on the bottom ball under the chin. The head comes with a friendly
 * face, an evil one (brows down, a jagged grin, hollow sockets) and a roaring
 * one; the evil eyes are not here, they glow (see render.c).
 */
static const uint32_t k_snow_tone[6] = { 0x6a80b8, 0x8aa2d4, 0xb0c6ea,
                                         0xd2e1f6, 0xedf4ff, 0xffffff };
#define SNOW_BOUNCE 0x93b0e6
#define SNOW_EDGE_LIT 0x5f75b0
#define SNOW_EDGE_DARK 0x3a4a82

typedef struct Ball {
    float cx, cy, rx, ry;
} Ball;

/* A shaded ball of snow; `over` (rx = 0 for none) shades it where it is near. */
static void paint_snowball(SDL_Surface *s, int ox, int oy, Ball b, Ball over)
{
    static const float k_light[3] = { 0.50f, -0.62f, 0.60f };   /* toward the light */
    const float rmin = b.rx < b.ry ? b.rx : b.ry;
    for (int y = (int)(b.cy - b.ry) - 1; y <= (int)(b.cy + b.ry) + 1; y++) {
        for (int x = (int)(b.cx - b.rx) - 1; x <= (int)(b.cx + b.rx) + 1; x++) {
            const float dx = ((float)x + 0.5f - b.cx) / b.rx;
            const float dy = ((float)y + 0.5f - b.cy) / b.ry;
            const float d2 = dx * dx + dy * dy;
            if (d2 > 1.0f) {
                continue;
            }
            const float nz = sqrtf(1.0f - d2);
            const float lum = dx * k_light[0] + dy * k_light[1] + nz * k_light[2];
            if ((1.0f - sqrtf(d2)) * rmin < 1.0f) {
                paint_put(s, ox + x, oy + y,
                          lum > 0.1f ? SNOW_EDGE_LIT : SNOW_EDGE_DARK, 255);
                continue;
            }
            float level = 1.15f + lum * 3.3f;
            if (over.rx > 0.0f) {
                const float hx = (float)x + 0.5f - over.cx;
                const float hy = (float)y + 0.5f - over.cy;
                const float near = sqrtf(hx * hx + hy * hy) - over.rx;
                if (near < 2.5f && hy > 0.0f) {
                    level -= (2.5f - near) * 0.55f;         /* under the chin */
                }
            }
            const uint32_t grain = hash2(x, y, 0x5107u);
            level += (grain % 13u == 0u) ? 0.55f : ((grain % 11u == 0u) ? -0.45f : 0.0f);
            int tone = dither_banded(level, x, y, 0.45f);
            tone = tone < 0 ? 0 : (tone > 5 ? 5 : tone);
            uint32_t rgb = k_snow_tone[tone];
            if (lum < 0.0f && (1.0f - sqrtf(d2)) * rmin < 3.5f && dy > -0.2f) {
                rgb = rgb_mix(rgb, SNOW_BOUNCE, 130);        /* light bounced up */
            }
            paint_put(s, ox + x, oy + y, rgb, 255);
        }
    }
}

#define SM_PUT(x, y, rgb) paint_put(s, ox + (x), oy + (y), (rgb), 255)

static void paint_coal(SDL_Surface *s, int ox, int oy, int x, int y)
{
    SM_PUT(x, y, 0x6b6488);                             /* the glint */
    SM_PUT(x + 1, y, 0x1b1724);
    SM_PUT(x, y + 1, 0x1b1724);
    SM_PUT(x + 1, y + 1, 0x0c0a11);
}

static int snowman_body_w(void)
{
    return snowman_body_diameter() + 2 * SNOWMAN_BODY_PAD_X;
}

static int snowman_head_w(void)
{
    return snowman_head_diameter() + 2 * SNOWMAN_HEAD_PAD;
}

/* The bottom ball at crouch level `arg`: wider and lower the more it crouches. */
static void paint_snowman_body(SDL_Surface *s, int ox, int oy, int arg)
{
    const int d1 = snowman_body_diameter();
    const float rx = snowman_body_rx(arg);
    const float ry = snowman_body_ry(arg);
    const float cx = (float)snowman_body_w() / 2.0f;
    const float cy = (float)d1 - ry;                    /* its base is the row d1 */
    const float d2 = (float)snowman_head_diameter();
    const Ball head = { cx, cy - ry + 2.0f - d2 / 2.0f, d2 / 2.0f, d2 / 2.0f };

    paint_snowball(s, ox, oy, (Ball){ cx, cy, rx, ry }, head);

    /* Coal buttons down the belly, a little forward of the middle. */
    const int mid = snowman_body_w() / 2;
    for (int i = 0; i < 3; i++) {
        const int y = (int)(cy - ry + (9.0f + 4.0f * (float)i) * ry /
                                          ((float)d1 / 2.0f) + 0.5f);
        paint_coal(s, ox, oy, mid + 1 + (i == 1 ? 1 : 0), y);
    }
}

/* The head with face `arg` (a SnowmanFace). */
static void paint_snowman_head(SDL_Surface *s, int ox, int oy, int arg)
{
    const int d2 = snowman_head_diameter();
    const int w = snowman_head_w();
    const int mid = w / 2;
    const int head_top = SNOWMAN_HEAD_PAD;
    const float r = (float)d2 / 2.0f;
    paint_snowball(s, ox, oy, (Ball){ (float)w / 2.0f, (float)head_top + r, r, r },
                   (Ball){ 0, 0, 0, 0 });

    const int face = mid + 1;                           /* looks a little forward */
    const int eye_y = head_top + SNOWMAN_EYE_ROW;
    const int nose_y = eye_y + 3;
    const bool evil = arg != 0;

    if (!evil) {
        paint_coal(s, ox, oy, face - 4, eye_y);
        paint_coal(s, ox, oy, face + 2, eye_y);
        for (int y = 0; y < 2; y++) {                   /* a rosy cheek, dithered */
            for (int x = 0; x < 3; x++) {
                if (bayer4(face - 6 + x, y) < 9) {
                    SM_PUT(face - 6 + x, eye_y + 3 + y, 0xf0a3b8);
                }
            }
        }
    } else {
        /* Hollow sockets for the glowing eyes, deep red-black, with a heavy
         * coal brow slanting down toward the nose over each. */
        static const signed char k_far[][2] = {
            { -4, 0 }, { -3, 0 }, { -3, 1 }, { -2, 1 } };
        static const signed char k_near[][2] = {
            { 3, 0 }, { 4, 0 }, { 2, 1 }, { 3, 1 } };
        for (int i = 0; i < 4; i++) {
            SM_PUT(mid + 1 + k_far[i][0], eye_y + k_far[i][1], 0x2a0a10);
            SM_PUT(mid + 1 + k_near[i][0], eye_y + k_near[i][1], 0x2a0a10);
        }
        static const signed char k_brow_far[][2] = {
            { -6, -2 }, { -5, -2 }, { -4, -2 }, { -3, -1 }, { -2, -1 }, { -1, 0 },
            { -5, -3 }, { -6, -1 } };
        for (int i = 0; i < 8; i++) {
            SM_PUT(mid + 1 + k_brow_far[i][0], eye_y + k_brow_far[i][1], 0x15111b);
            SM_PUT(mid + 1 - k_brow_far[i][0] + 1, eye_y + k_brow_far[i][1], 0x15111b);
        }
    }

    /* The carrot, point forward; evil faces wrinkle it with a ridge or two. */
    for (int x = face - 1; x <= face + 3; x++) {
        SM_PUT(x, nose_y, 0xff9e3a);
    }
    for (int x = face - 1; x <= face + 6; x++) {
        SM_PUT(x, nose_y + 1, x < face + 6 ? 0xf47c1c : 0xd35f12);
    }
    SM_PUT(face + 1, nose_y, 0xffb35c);
    SM_PUT(face + 4, nose_y + 1, 0xd8650f);
    SM_PUT(face + 7, nose_y + 1, 0xa8420b);

    if (arg == 0) {                                     /* a smile of little coals */
        static const signed char k_smile[][2] = {
            { -3, 0 }, { -2, 1 }, { 0, 1 }, { 2, 1 }, { 3, 0 } };
        for (int i = 0; i < 5; i++) {
            SM_PUT(face + k_smile[i][0], nose_y + 3 + k_smile[i][1], 0x1b1724);
        }
    } else if (arg == 1) {                              /* a jagged, toothy grin */
        for (int x = -4; x <= 3; x++) {
            SM_PUT(face + x, nose_y + 3 + ((x & 1) ? 1 : 0), 0x15111b);
        }
        SM_PUT(face - 3, nose_y + 4, 0xf4f8ff);         /* fangs */
        SM_PUT(face - 1, nose_y + 4, 0xf4f8ff);
        SM_PUT(face + 1, nose_y + 4, 0xf4f8ff);
        SM_PUT(face + 3, nose_y + 4, 0xf4f8ff);
    } else {                                            /* roaring */
        for (int y = 0; y < 3; y++) {
            for (int x = -3; x <= 3; x++) {
                const bool edge = y == 2 || x == -3 || x == 3;
                SM_PUT(face + x, nose_y + 3 + y, edge ? 0x15111b : 0x3a0610);
            }
        }
        for (int x = -2; x <= 2; x += 2) {              /* top fangs */
            SM_PUT(face + x, nose_y + 3, 0xf4f8ff);
        }
        SM_PUT(face, nose_y + 5, 0xc4283a);             /* a tongue */
        SM_PUT(face + 1, nose_y + 5, 0xc4283a);
    }
}

/* The top hat: a crown with shine, a band with a buckle, a brim; snow on top. */
static void paint_snowman_hat(SDL_Surface *s, int ox, int oy, int arg)
{
    (void)arg;
    const int hat = snowman_hat_height();
    const int mid = (snowman_head_diameter() + 2 * SNOWMAN_HEAD_PAD) / 2;
    const int crown_left = mid - 5;
    const int crown_right = mid + 4;
    const int crown_rows = hat - 2;                     /* the brim is two rows */
    for (int y = 0; y < crown_rows; y++) {
        for (int x = crown_left; x <= crown_right; x++) {
            uint32_t rgb = 0x26222f;
            if (x >= crown_right - 2) {
                rgb = 0x38334a;                         /* lit side */
            }
            if (x == crown_right - 3) {
                rgb = 0x5b5578;                         /* the shine */
            }
            if (x <= crown_left + 1) {
                rgb = 0x17141d;                         /* shaded side */
            }
            if (y >= crown_rows - 4 && y <= crown_rows - 3) {
                rgb = x >= crown_right - 3 ? 0xd1384e : 0xa42338;   /* the band */
                if (x <= crown_left + 1) {
                    rgb = 0x7a1a2a;
                }
            }
            if (y == 0 || x == crown_left || x == crown_right) {
                rgb = 0x0c0a10;
            }
            SM_PUT(x, y, rgb);
        }
    }
    for (int x = mid + 1; x <= mid + 3; x++) {          /* the gold buckle */
        SM_PUT(x, crown_rows - 4, 0xf6cf45);
        SM_PUT(x, crown_rows - 3, x == mid + 2 ? 0x2b2218 : 0xd0a12e);
    }
    SM_PUT(mid + 2, crown_rows - 4, 0xfff0a0);
    for (int x = crown_left + 1; x < crown_right; x++) {    /* snow on top */
        if (hash2(x, 0, 0x55u) % 3u != 0u) {
            SM_PUT(x, 0, x % 2 == 0 ? 0xffffff : 0xdbe8f8);
        }
    }
    SM_PUT(crown_left + 2, 1, 0xdbe8f8);
    SM_PUT(crown_right - 2, 1, 0xffffff);
    for (int x = mid - 8; x <= mid + 7; x++) {          /* the brim, curving down */
        const bool end = x == mid - 8 || x == mid + 7;
        SM_PUT(x, hat - 2, end ? 0x0c0a10 : (x >= mid + 3 ? 0x3d3752 : 0x221e2b));
        if (!end && x > mid - 7 && x < mid + 6) {
            SM_PUT(x, hat - 1, x > mid + 2 ? 0x15121c : 0x0c0a10);
        }
    }
    SM_PUT(mid - 7, hat - 1, 0x0c0a10);
    SM_PUT(mid + 6, hat - 1, 0x0c0a10);
    SM_PUT(mid - 6, hat - 2, 0xf0f6ff);                 /* a fleck of snow on the brim */
    SM_PUT(mid - 5, hat - 2, 0xc9d9f0);
    SM_PUT(mid + 5, hat - 2, 0xf0f6ff);
}

int snowman_ball_diameter(int size)
{
    return 3 + 2 * (size < 0 ? 0 : (size >= SNOWMAN_BALL_SIZES ? SNOWMAN_BALL_SIZES - 1 : size));
}

/* A packed snowball of size step `arg`, shaded like the rest. */
static void paint_snowman_ball(SDL_Surface *s, int ox, int oy, int arg)
{
    const int d = snowman_ball_diameter(arg);
    const float r = (float)d / 2.0f;
    if (d <= 3) {                                       /* a lump: too small to shade */
        SM_PUT(1, 0, 0xd2e1f6);
        SM_PUT(0, 1, 0xedf4ff);
        SM_PUT(1, 1, 0xffffff);
        SM_PUT(2, 1, 0xb0c6ea);
        SM_PUT(1, 2, 0x8aa2d4);
        return;
    }
    paint_snowball(s, ox, oy, (Ball){ r, r, r, r }, (Ball){ 0, 0, 0, 0 });
}

SpriteId sprite_snowman_body(int squash_level)
{
    squash_level = squash_level < 0 ? 0
        : (squash_level >= SNOWMAN_SQUASH_LEVELS ? SNOWMAN_SQUASH_LEVELS - 1
                                                 : squash_level);
    return (SpriteId)(SPRITE_SNOWMAN_BODY_0 + squash_level);
}

SpriteId sprite_snowman_head(int face)
{
    face = face < 0 ? 0 : (face > 2 ? 2 : face);
    return (SpriteId)(SPRITE_SNOWMAN_HEAD_FRIENDLY + face);
}

SpriteId sprite_snowman_ball(int size)
{
    size = size < 0 ? 0 : (size >= SNOWMAN_BALL_SIZES ? SNOWMAN_BALL_SIZES - 1 : size);
    return (SpriteId)(SPRITE_SNOWMAN_BALL_0 + size);
}

SpriteId sprite_tree(int size, int look)
{
    size = size < 0 ? 0 : (size >= TREE_SIZES ? TREE_SIZES - 1 : size);
    look = look < 0 ? 0 : (look >= TREE_LOOKS ? TREE_LOOKS - 1 : look);
    return (SpriteId)(SPRITE_TREE_0 + size * TREE_LOOKS + look);
}

static SpriteDef g_defs[SPRITE_COUNT];

bool sprite_head_crown(SpriteId id, int *x, int *y)
{
    if (id < 0 || id >= SPRITE_COUNT) {
        return false;
    }
    const SpriteDef *def = &g_defs[id];
    for (int i = 0; i < def->layer_count; i++) {
        if (def->layers[i].bitmap == &k_head || def->layers[i].bitmap == &k_head_back) {
            *x = def->layers[i].x;
            *y = def->layers[i].y;
            return true;
        }
    }
    return false;
}

static void define_painted(SpriteId id, int w, int h, PaintFn paint, int arg)
{
    g_defs[id] = (SpriteDef){ w, h, 0, { { NULL, 0, 0, false } }, paint, arg };
}

/* Fills the table: the hand-drawn entries, then the painted ranges. */
static void define_sprites(void)
{
    memset(g_defs, 0, sizeof g_defs);
    for (size_t i = 0; i < sizeof k_sprite_defs / sizeof k_sprite_defs[0]; i++) {
        g_defs[i] = k_sprite_defs[i];
    }
    for (int level = 0; level < SNOWMAN_SQUASH_LEVELS; level++) {
        define_painted(SPRITE_SNOWMAN_BODY_0 + level, snowman_body_w(),
                       snowman_body_diameter() + SNOWMAN_PAD_BELOW,
                       paint_snowman_body, level);
    }
    for (int face = 0; face < 3; face++) {
        define_painted(SPRITE_SNOWMAN_HEAD_FRIENDLY + face, snowman_head_w(),
                       snowman_head_w(), paint_snowman_head, face);
    }
    define_painted(SPRITE_SNOWMAN_HAT, snowman_head_w(), snowman_hat_height(),
                   paint_snowman_hat, 0);
    for (int size = 0; size < SNOWMAN_BALL_SIZES; size++) {
        define_painted(SPRITE_SNOWMAN_BALL_0 + size, snowman_ball_diameter(size),
                       snowman_ball_diameter(size), paint_snowman_ball, size);
    }
    for (int size = 0; size < TREE_SIZES; size++) {
        for (int look = 0; look < TREE_LOOKS; look++) {
            define_painted(SPRITE_TREE_0 + size * TREE_LOOKS + look,
                           tree_width(size) + 2 * TREE_PAD_X,
                           TREE_PAD_TOP + tree_height(size) + TREE_PAD_BELOW,
                           paint_tree, size * TREE_LOOKS + look);
        }
    }
    for (int i = 0; i < CANE_TILT_VARIANTS; i++) {
        define_painted(SPRITE_CANE_STAND_0 + i, k_cane_shapes[0].w,
                       k_cane_shapes[0].h, paint_cane, CANE_VARIANTS + i);
    }
    for (int size = 0; size < ENEMY_SIZES; size++) {
        for (int frame = 0; frame < PENGUIN_FRAMES; frame++) {
            define_painted(SPRITE_PENGUIN_0 + size * PENGUIN_FRAMES + frame,
                           (int)enemy_width(size) + 2 * PENGUIN_PAD_X,
                           (int)enemy_height(size) + 1 + PENGUIN_PAD_Y,
                           paint_penguin, size * PENGUIN_FRAMES + frame);
        }
    }
    for (int i = 0; i < BOOMERANG_SPIN_FRAMES; i++) {
        define_painted(SPRITE_BOOMERANG_SPIN_0 + i, BOOMERANG_SPIN_SIZE,
                       BOOMERANG_SPIN_SIZE, paint_boomerang, i);
    }
    for (int i = 0; i < BOOMERANG_TILT_VARIANTS; i++) {
        define_painted(SPRITE_BOOMERANG_STAND_0 + i, BOOMERANG_STAND_W,
                       BOOMERANG_STAND_H, paint_boomerang,
                       BOOMERANG_SPIN_FRAMES + i);
    }
    for (int i = 0; i < SLASH_VARIANTS; i++) {
        define_painted(SPRITE_CANE_SLASH_0 + i, SLASH_SIZE, SLASH_SIZE, paint_cane,
                       CANE_VARIANTS + CANE_TILT_VARIANTS + i);
    }
    for (int i = 1; i < CANE_VARIANTS; i++) {
        define_painted(SPRITE_CANE_CARRY + i - 1, k_cane_shapes[i].w,
                       k_cane_shapes[i].h, paint_cane, i);
    }
    for (int i = 0; i < PF_SOMERSAULT_FRAMES; i++) {
        define_painted(PF_SOMERSAULT_0 + i, SPRITE_PLAYER_SIZE,
                       SPRITE_PLAYER_SIZE, paint_somersault, i);
    }
    for (int i = 0; i < GROUND_VARIANTS * 4; i++) {
        define_painted(SPRITE_TILE_SNOW_0 + i, TILE_SIZE, TILE_SIZE,
                       paint_snow_top, i);
        define_painted(SPRITE_TILE_EARTH_0 + i, TILE_SIZE, TILE_SIZE,
                       paint_earth, i);
    }
    for (int i = 0; i < BRICK_VARIANTS * 4; i++) {
        define_painted(SPRITE_TILE_BRICK_0 + i, TILE_SIZE, TILE_SIZE,
                       paint_brick, i);
    }
    for (int i = 0; i < PRESENT_VARIANTS; i++) {
        define_painted(SPRITE_TILE_PRESENT_0 + i, TILE_SIZE, TILE_SIZE,
                       paint_present, i);
    }
    for (int i = 0; i <= LADDER_VARIANTS; i++) {
        define_painted(SPRITE_TILE_LADDER_0 + i, LADDER_SPRITE_W, TILE_SIZE,
                       paint_ladder, i);
    }
    for (int i = 0; i < COIN_SPIN_FRAMES; i++) {
        define_painted(SPRITE_COIN_0 + i, COIN_SPRITE_SIZE, COIN_SPRITE_SIZE,
                       paint_coin, i);
    }
    for (int i = 0; i < PUFF_SIZES; i++) {
        define_painted(SPRITE_PUFF_0 + i, 2 * (i + 1) + 1, 2 * (i + 1) + 1,
                       paint_puff, i);
    }
}

/* Whether a sprite is hand-drawn character art that gets the moonlit finish. */
static bool wants_polish(SpriteId id)
{
    return id < SPRITE_TILE_SNOW_0 ||
           (id >= SPRITE_GOAL_TOP && id <= SPRITE_BOOMERANG_STAND_LAST);
}

/* The near and far leg differ only in colour: swapping them mirrors a step. */
static char swap_leg_glyph(char glyph)
{
    switch (glyph) {
    case 'T': return 'U';
    case 'U': return 'T';
    case 'B': return 'F';
    case 'F': return 'B';
    case 'b': return 'f';
    case 'f': return 'b';
    default: return glyph;
    }
}

static bool blit_bitmap(SDL_Surface *surface, const Bitmap *bitmap,
                        int dst_x, int dst_y, bool swap_legs)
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
            const char glyph = swap_legs ? swap_leg_glyph(line[col]) : line[col];
            if (glyph == '.') {
                continue;
            }
            if (!palette_lookup(glyph, &rgb)) {
                fprintf(stderr, "sprite art error: unknown glyph '%c'\n",
                        glyph);
                return false;
            }
            paint_put(surface, dst_x + (int)col, dst_y + row, rgb, 255);
        }
    }
    return true;
}

/*
 * The moonlit finish for hand-drawn sprites, applied to the finished pixels
 * so every pose gets it without being redrawn:
 *  - "selective outlining": the near-black outline takes a dark shade of the
 *    colour it borders (a plum line round skin, a deep green round the shirt)
 *    instead of one flat black, which is what makes old art feel modern;
 *  - rim light: edges facing the moon (upper right) catch a cool blue-white
 *    glint, and the top edge a warm one;
 *  - edges facing away sink toward violet.
 */
#define OUTLINE_RGB     0x1b1018
#define OUTLINE_FALLBACK 0x160f26
#define OUTLINE_INK     0x140c2e
#define RIM_MOON        0xcfe4ff
#define RIM_TOP         0xfff4d8
#define SHADE_SIDE      0x3a2d6e
#define SHADE_BOTTOM    0x2a2060
#define POLISH_MAX      32

typedef struct Texel {
    uint32_t rgb;
    int alpha;
} Texel;

static void polish_sprite(SDL_Surface *s, SDL_Rect r)
{
    Texel copy[POLISH_MAX][POLISH_MAX];

    if (r.w > POLISH_MAX || r.h > POLISH_MAX) {
        return;
    }
    for (int y = 0; y < r.h; y++) {
        for (int x = 0; x < r.w; x++) {
            copy[y][x] = (Texel){ 0, 0 };
            (void)paint_get(s, r.x + x, r.y + y, &copy[y][x].rgb,
                            &copy[y][x].alpha);
        }
    }

    static const int k_dx[4] = { 0, 1, 0, -1 };    /* up, right, down, left */
    static const int k_dy[4] = { -1, 0, 1, 0 };

    for (int y = 0; y < r.h; y++) {
        for (int x = 0; x < r.w; x++) {
            const Texel t = copy[y][x];
            if (t.alpha == 0) {
                continue;
            }
            bool edge[4];           /* neighbour is empty or outline */
            int sum_r = 0;
            int sum_g = 0;
            int sum_b = 0;
            int fills = 0;
            for (int d = 0; d < 4; d++) {
                const int nx = x + k_dx[d];
                const int ny = y + k_dy[d];
                Texel n = { 0, 0 };
                if (nx >= 0 && ny >= 0 && nx < r.w && ny < r.h) {
                    n = copy[ny][nx];
                }
                edge[d] = n.alpha == 0 || n.rgb == OUTLINE_RGB;
                if (n.alpha != 0 && n.rgb != OUTLINE_RGB) {
                    sum_r += rgb_r(n.rgb);
                    sum_g += rgb_g(n.rgb);
                    sum_b += rgb_b(n.rgb);
                    fills++;
                }
            }

            uint32_t rgb = t.rgb;
            if (t.rgb == OUTLINE_RGB) {
                rgb = OUTLINE_FALLBACK;
                if (fills > 0) {
                    const uint32_t avg = ((uint32_t)(sum_r / fills) << 16) |
                                         ((uint32_t)(sum_g / fills) << 8) |
                                         (uint32_t)(sum_b / fills);
                    rgb = rgb_mix(avg, OUTLINE_INK, 190);
                }
            } else {
                if (edge[1]) {
                    rgb = rgb_mix(rgb, RIM_MOON, 64);
                }
                if (edge[0]) {
                    rgb = rgb_mix(rgb, RIM_TOP, 34);
                }
                if (edge[3] && !edge[1]) {
                    rgb = rgb_mix(rgb, SHADE_SIDE, 38);
                }
                if (edge[2]) {
                    rgb = rgb_mix(rgb, SHADE_BOTTOM, 44);
                }
            }
            paint_put(s, r.x + x, r.y + y, rgb, t.alpha);
        }
    }
}

/* Places every sprite left-to-right, wrapping rows; returns atlas height. */
static int layout_atlas(SDL_Rect rects[SPRITE_COUNT])
{
    int x = 0;
    int y = 0;
    int row_height = 0;

    for (int id = 0; id < SPRITE_COUNT; id++) {
        const SpriteDef *def = &g_defs[id];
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
    define_sprites();
    SDL_Surface *surface = paint_surface(ATLAS_WIDTH, layout_atlas(rects));
    if (surface == NULL) {
        return NULL;
    }

    for (int id = 0; id < SPRITE_COUNT; id++) {
        const SpriteDef *def = &g_defs[id];
        if (def->paint != NULL) {
            def->paint(surface, rects[id].x, rects[id].y, def->arg);
            if (wants_polish((SpriteId)id)) {
                polish_sprite(surface, rects[id]);
            }
            continue;
        }
        if (def->layer_count == 0) {
            fprintf(stderr, "sprite %d has no definition\n", id);
            SDL_FreeSurface(surface);
            return NULL;
        }
        for (int i = 0; i < def->layer_count; i++) {
            const Layer *layer = &def->layers[i];
            if (!blit_bitmap(surface, layer->bitmap, rects[id].x + layer->x,
                             rects[id].y + layer->y, layer->swap_legs)) {
                SDL_FreeSurface(surface);
                return NULL;
            }
        }
        if (wants_polish((SpriteId)id)) {
            polish_sprite(surface, rects[id]);
        }
    }
    return surface;
}

/* ------------------------------------------------------------------------
 * Public API
 * ---------------------------------------------------------------------- */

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
    sheet->atlas = paint_texture(renderer, atlas);

    if (sheet->atlas == NULL ||
        !lighting_create(&sheet->lighting, renderer, view_w) ||
        !backdrop_create(&sheet->backdrop, renderer, view_w)) {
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
    backdrop_destroy(&sheet->backdrop);
    lighting_destroy(&sheet->lighting);
    memset(sheet, 0, sizeof *sheet);
}
