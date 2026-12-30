/*
 * sprite_bernie.[ch] - Bernie's hand-drawn frames: head, eyes, mouths, torsos,
 *   arms, legs, climbing, ducking and the somersault ball, and the table that
 *   stacks them into one sprite per pose.
 */
#include "render/sprite_bernie.h"

#include "render/paint.h"
#include "render/sprite_armor.h"
#include "render/sprite_snowball.h"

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



};

const Bitmap *bernie_armored(const Bitmap *bitmap, int *dx)
{
    static const struct { const Bitmap *own, *plate; } k_twins[] = {
        { &k_torso_idle, &k_armor_idle }, { &k_torso_swing_a, &k_armor_swing_a }, { &k_torso_swing_b, &k_armor_swing_b }, { &k_torso_jump, &k_armor_jump },
        { &k_torso_up, &k_armor_up }, { &k_torso_punch, &k_armor_punch }, { &k_torso_back, &k_armor_back },
        { &k_duck_body, &k_armor_duck }, { &k_duck_body_a, &k_armor_duck_a }, { &k_duck_body_b, &k_armor_duck_b },
    };
    static const Bitmap *const k_same[] = { &k_head, &k_head_back, &k_eye_open, &k_eye_blink, &k_eye_wide, &k_eye_squint, &k_mouth_smile, &k_mouth_open, &k_mouth_grit, &k_snowball };
    *dx = 0;
    for (size_t i = 0; i < sizeof k_twins / sizeof k_twins[0]; i++) {
        if (k_twins[i].own == bitmap) {
            *dx = -1;
            return k_twins[i].plate;
        }
    }
    for (size_t i = 0; i < sizeof k_same / sizeof k_same[0]; i++) {
        if (k_same[i] == bitmap) {
            return bitmap;
        }
    }
    return NULL;
}

/* The upright tucked-up Bernie as one grid of glyphs: body (in plate if `armored`), then his head. */
static void compose_tuck(char grid[TUCK_SIZE][TUCK_SIZE], bool armored)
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
        if (i == 0 && armored) {
            armor_plate(&grid[0][0], TUCK_SIZE, TUCK_SIZE, TUCK_SIZE);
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
    compose_tuck(grid, arg >= ARMOR_ARG);

    const float angle = (float)(arg % ARMOR_ARG) * (3.14159265f / 4.0f);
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

bool sprite_head_crown(SpriteId id, int *x, int *y)
{
    if (id < 0 || (size_t)id >= sizeof k_sprite_defs / sizeof k_sprite_defs[0]) {
        return false;
    }
    return sprite_def_head_crown(&k_sprite_defs[id], x, y);
}

bool sprite_raised_arm(SpriteId id, int *x, int *y)
{
    if (id != (SpriteId)PF_UPPERCUT) {
        return false;
    }
    const Layer *arm = &k_sprite_defs[PF_UPPERCUT].layers[k_sprite_defs[PF_UPPERCUT].layer_count - 1];
    *x = arm->x;
    *y = arm->y;
    return true;
}

bool sprite_def_head_crown(const SpriteDef *def, int *x, int *y)
{
    for (int i = 0; i < def->layer_count; i++) {
        if (def->layers[i].bitmap == &k_head || def->layers[i].bitmap == &k_head_back) {
            *x = def->layers[i].x;
            *y = def->layers[i].y;
            return true;
        }
    }
    return false;
}

void bernie_sprites_define(SpriteDef *defs)
{
    for (size_t i = 0; i < sizeof k_sprite_defs / sizeof k_sprite_defs[0]; i++) {
        defs[i] = k_sprite_defs[i];
    }
    /* His head alone, 14 x 12 (no tuft: it springs, so it is drawn each frame): what comes out of the biplane's cockpit. */
    defs[SPRITE_BERNIE_HEAD] = (SpriteDef){ 14, 12, 3, { HEAD(0, 0, k_eye_open, k_mouth_smile) }, NULL, 0 };
    defs[SPRITE_BERNIE_HEAD_BLINK] = (SpriteDef){ 14, 12, 3, { HEAD(0, 0, k_eye_blink, k_mouth_smile) }, NULL, 0 };
    for (int i = 0; i < PF_SOMERSAULT_FRAMES; i++) {
        sprite_define(defs, PF_SOMERSAULT_0 + i, SPRITE_PLAYER_SIZE,
                      SPRITE_PLAYER_SIZE, paint_somersault, i);
    }
}

/*
 * Bernie on the sledge (Glacier Slide). Not a new drawing: his own torso, head, eyes, mouths, arms and legs (the near and the far one of the standing legs) in new
 * places. The torso sits upright on the seat; the legs are the standing ones turned a quarter, stretched forward along the board; a throw is the throw's arm with the snowball in the fist, a hop the uppercut's arm thrown up. Offsets are from his hip, the middle of the torso's bottom edge.
 */
#define SEAT_LEG_X 5

void bernie_seated_grid(SeatedGrid grid, SeatedLook look, SeatedPart part, bool armored)
{
    seated_clear(grid);
    const bool up = look == SEAT_UP;
    const bool throwing = look == SEAT_THROW;
    const bool tight = look == SEAT_WINCE || throwing;
    const Bitmap *eye = look == SEAT_BLINK ? &k_eye_blink : (look == SEAT_YELL || up) ? &k_eye_wide : tight ? &k_eye_squint : &k_eye_open;
    const Bitmap *mouth = (look == SEAT_YELL || up) ? &k_mouth_open : tight ? &k_mouth_grit : &k_mouth_smile;
    const int tx = SEATED_HIP_X - 6;
    const int ty = SEATED_HIP_Y - 6;
    const int hy = ty - (SEATED_BERNIE_CROWN - 6) + (up ? SEATED_UP_SHRUG : 0);          /* the head shrugs into the shoulders with an arm up, as in the uppercut */

    if (part == SEAT_PART_FAR_LEG) {
        seated_put_leg(grid, &k_legs_stand, 1, 5, SEATED_HIP_X + SEAT_LEG_X - 1, SEATED_HIP_Y - 6, true);
        /* A seat of trousers behind the torso: it turns with the legs about the hip and fills what opens between his waist and his thigh on a slope. */
        for (int col = SEATED_HIP_X - 1; col <= SEATED_HIP_X + 4; col++) {
            grid[SEATED_HIP_Y - 4][col] = 'U';
            grid[SEATED_HIP_Y - 3][col] = 'U';
            grid[SEATED_HIP_Y - 2][col] = 'U';
            grid[SEATED_HIP_Y - 1][col] = 'U';
            grid[SEATED_HIP_Y][col] = 'K';
        }
    } else if (part == SEAT_PART_BODY) {
        if (armored) {
            seated_put(grid, up ? &k_armor_up : &k_armor_idle, tx - 1, ty);
        } else {
            seated_put(grid, up ? &k_torso_up : &k_torso_idle, tx, ty);
        }
        if (!up && !armored) {
            /* The sleeves reach one row lower (shirt where the hands were), so the arms hang from the shoulders into the hands instead of floating beside the belt. */
            grid[ty + 3][tx + 1] = 'n';
            grid[ty + 3][tx + 2] = 'N';
            grid[ty + 3][tx + 9] = 'N';
            grid[ty + 3][tx + 10] = 'm';
        }
        seated_put(grid, &k_head, tx, hy);
        seated_put(grid, eye, tx + 9, hy + 6);
        seated_put(grid, mouth, tx + 9, hy + 9);
        SeatedGrid arm;                 /* on its own first: it is plated, the face behind it is not */
        seated_clear(arm);
        if (up) {
            seated_put_arm_up(arm, &k_arm_up, SEATED_ARM_X, SEATED_ARM_Y, ty + 2);         /* the arm is brought down so the fist is level with his crown, and the sleeve runs on to the shoulder */
        } else if (throwing) {
            seated_put(arm, &k_snowball, tx + 10, ty - 4);
            seated_put(arm, &k_arm_throw, tx + 3, ty - 3);
        }
        if (armored) {
            armor_plate(&arm[0][0], SEATED_GRID, SEATED_GRID, SEATED_GRID);
        }
        for (int i = 0; i < SEATED_GRID * SEATED_GRID; i++) {
            const char glyph = arm[i / SEATED_GRID][i % SEATED_GRID];
            if (glyph != '.') {
                grid[i / SEATED_GRID][i % SEATED_GRID] = glyph;
            }
        }
    } else {
        seated_put_leg(grid, &k_legs_stand, 6, 5, SEATED_HIP_X + SEAT_LEG_X, SEATED_HIP_Y - 4, false);
        /* The thigh runs back under his shirt: the hand and the outline that stood between the trousers and the leg are trousers (khaki), and the outline goes underneath them. */
        for (int col = SEATED_HIP_X + 3; col <= SEATED_HIP_X + 4; col++) {
            grid[SEATED_HIP_Y - 2][col] = 'T';
            grid[SEATED_HIP_Y - 1][col] = 'T';
            grid[SEATED_HIP_Y][col] = 'K';
        }
    }
    if (armored && part != SEAT_PART_BODY) {
        armor_plate(&grid[0][0], SEATED_GRID, SEATED_GRID, SEATED_GRID);
    }
}
