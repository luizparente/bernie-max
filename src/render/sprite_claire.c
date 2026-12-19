/*
 * sprite_claire.[ch] - Claire's hand-drawn frames (npc/claire.h): Bernie's little sister, 20% shorter (20 rows against his 24), in a pink dress and red shoes, with bangs and two
 *   pigtails, of which the one behind her (the side she is not facing) shows. Built the way his are: a head, a torso, legs and an arm, stacked per pose; the poses are his (same
 *   PlayerFrame, same gait, same timing), so her animation is `bernie_anim`'s and she can be played one day with nothing new to learn.
 *
 * Only the frames she can be in are drawn (standing, the walk, the jump, the punch, the duck); the rest of his poses (the snow and boomerang throws, climbing, the somersault) show
 * the nearest of these (claire_sprite_for) until she is given hands for them.
 */
#include "render/sprite_claire.h"

#include "render/sprite_art.h"

/* Everything is drawn facing right, in a 24 x 24 cell with her feet on the last row (as his are): the hitbox is 17.6 px tall and her hair rises 2 rows above it. */

/* ---- The head (14 x 11): bangs over the forehead, hair to the shoulders behind; the face is overlaid with eyes and a mouth as his is. */
BITMAP(c_head,
       "....KKKKKK....",
       "..KKHHjjHHKK..",
       ".KHHjjHHHHHHK.",
       "KHHjHHHHHHHHHK",
       "KHHHHHHHhHHHHK",
       "KHHHHhHHHHSSHK",
       "KHHsSSSSSSSSSK",
       "KHsSSSSSSSSSSK",
       "KHssSSSSSSSSsK",
       ".KHHSSSSSSpSK.",
       "..KKSSSSSSSKK.");
/* The pigtail behind her (5 x 6), drawn first: a red tie, then a short tail; the head covers its inner two columns. */
BITMAP(c_pigtail,
       "..KKK",
       ".KRRK",
       "KHHHh",
       "KHHhK",
       ".KHK.",
       "..K..");
BITMAP(c_eye_blink,
       "..",
       "EE",
       "..");
BITMAP(c_eye_open,
       "WE",
       "EE",
       "EE");
BITMAP(c_eye_squint,
       "..",
       "EE",
       "EK");
BITMAP(c_eye_wide,
       "WW",
       "WE",
       "WE");
BITMAP(c_mouth_grit,
       "..",
       "KK");
BITMAP(c_mouth_open,
       "oo",
       "oM");
BITMAP(c_mouth_smile,
       "..",
       "MM");
BITMAP(c_torso_idle,
       ".KQQWQQWQQK.",
       "KOPPPPPPPPQK",
       "KSSOOOWOOSSK",
       "KSSPPPPPPSSK",
       "KOPPPPPPPPOK");
BITMAP(c_torso_jump,
       ".KQQWQQWQQK.",
       "KSKPPPPPPKSK",
       ".KOOOWOOOOK.",
       ".KPPPPPPPPK.",
       "KOPPPPPPPPOK");
BITMAP(c_torso_punch,
       ".KQQWQQWQQK.",
       "KPPPPPPPPPQK",
       ".KOOOWOOOOK.",
       ".KPPPPPPPPK.",
       "KOPPPPPPPPOK");
BITMAP(c_torso_swing_a,
       ".KQQWQQWQQK.",
       "KOPPPPPPPPQK",
       "KSSOOOWOOPPK",
       "KKKPPPPPPSSK",
       "...OPPPPOSSK",
       ".........KK.");
BITMAP(c_torso_swing_b,
       ".KQQWQQWQQK.",
       "KOPPPPPPPPQK",
       "KPPOOOWOOSSK",
       "KSSPPPPPPKKK",
       "KSSOPPPPO...",
       ".KK.........");
BITMAP(c_torso_up,
       ".KQQWQQWQQK.",
       "KSKPPPPPPPPK",
       ".KOOOWOOOOK.",
       ".KPPPPPPPPK.",
       "KOPPPPPPPPOK");
BITMAP(c_legs_contact,
       "..KssssSSSSK..",
       ".KsssK..KSSSSK",
       "KrrrrrK.KRRRRK",
       "KgggggK.KrrrrK");
BITMAP(c_legs_down,
       "..KssssSSSSK..",
       "KrrrrrrKRRRRRK",
       "KggggggKrrrrrK");
BITMAP(c_legs_jump,
       ".KSSSSSSSSK.",
       "KSSSK..KSSSK",
       "KRRRK..KrrrK",
       "KrrrK.......");
BITMAP(c_legs_land_0,
       "KSSSSSSSSSSSSK",
       "KRRRRRKKRRRRRK",
       "KrrrrrKKrrrrrK");
BITMAP(c_legs_land_1,
       ".KSSSSSSSSK.",
       "KRRRRKKRRRRK",
       "KrrrrKKrrrrK");
BITMAP(c_legs_pass,
       "..KssssSSSSK..",
       "..KssssKSSSK..",
       "..KrrrrKrrrrrK",
       "..KggggKKKKKK.");
BITMAP(c_legs_push,
       ".KSSSKKSSSK.",
       ".KSSSKKSSSK.",
       ".KvRRKKRRRK.",
       "..KrrKKrrK..");
BITMAP(c_legs_reach,
       "..KSSSSSSK..",
       "KSSK....KSSK",
       "KRRRK...KrrK",
       "KrrrK.......");
BITMAP(c_legs_skid,
       "...KSSSSSSK...",
       "...KSSSK.KSSSK",
       "...KRRRK.KRRRK",
       "...KrrrK.KrrrK");
BITMAP(c_legs_stand,
       ".KSSSKKSSSK.",
       ".KSSSKKSSSK.",
       "KRRRRKKRRRRK",
       "KrrrrKKrrrrK");
BITMAP(c_legs_stride_a,
       "..KSSSKKSSSK..",
       ".KRRRK..KSSSK.",
       "KrrrrK..KRRRRK",
       "........KrrrrK");
BITMAP(c_legs_stride_b,
       "..KSSSKKSSSK..",
       ".KSSSK..KRRRK.",
       "KRRRRK..KrrrrK",
       "KrrrrK........");
BITMAP(c_legs_tap,
       ".KSSSKKSSSK.",
       ".KSSSKKRRRK.",
       "KRRRRKKrrrK.",
       "KrrrrK.KKKK.");
BITMAP(c_legs_up,
       "..KSSSSssssK..",
       ".KSSSK.KssssK.",
       "KRRRRRK.KrrrrK",
       "KrrrrrK.KggggK");
BITMAP(c_duck_duca,
       ".KQQWQQWQQK.",
       "KPPPPPPPPPQK",
       "KPPPPPPPPPPK",
       "KRRRRKKRRRRK",
       "......KrrrrK");
BITMAP(c_duck_ducb,
       ".KQQWQQWQQK.",
       "KPPPPPPPPPQK",
       "KPPPPPPPPPPK",
       "KRRRRKKRRRRK",
       "KrrrrK......");
BITMAP(c_duck_duck,
       ".KQQWQQWQQK.",
       "KPPPPPPPPPQK",
       "KPPPPPPPPPPK",
       "KRRRRKKRRRRK",
       "KrrrrKKrrrrK");
BITMAP(c_arm_fwd,
       "........KKKK",
       "...KKKKKSSSK",
       "PPPSSSSSSsSK",
       "PPPsssssSSSK",
       "OOOKKKKKKKKK");
BITMAP(c_arm_up,
       "KKKKK",
       "KSSSK",
       "KSsSK",
       "KSSSK",
       ".KSsK",
       ".KSsK",
       ".KSsK",
       ".KPOK",
       ".KPOK",
       ".KPOK");

#define CLAIRE_CELL 24

static const SpriteDef k_claire_defs[CLAIRE_FRAMES] = {
    [0] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_stand, 6, 20, false },
        { &c_torso_idle, 6, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_smile, 15, 12, false } }, NULL, 0 },   /* PF_IDLE_0 */
    [1] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 9, false },
        { &c_legs_stand, 6, 20, false },
        { &c_torso_idle, 6, 16, false },
        { &c_head, 6, 5, false },
        { &c_eye_open, 15, 10, false },
        { &c_mouth_smile, 15, 13, false } }, NULL, 0 },   /* PF_IDLE_1 */
    [2] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_stand, 6, 20, false },
        { &c_torso_idle, 6, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_blink, 15, 9, false },
        { &c_mouth_smile, 15, 12, false } }, NULL, 0 },   /* PF_IDLE_BLINK_0 */
    [3] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 9, false },
        { &c_legs_stand, 6, 20, false },
        { &c_torso_idle, 6, 16, false },
        { &c_head, 6, 5, false },
        { &c_eye_blink, 15, 10, false },
        { &c_mouth_smile, 15, 13, false } }, NULL, 0 },   /* PF_IDLE_BLINK_1 */
    [4] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_tap, 6, 20, false },
        { &c_torso_idle, 6, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_smile, 15, 12, false } }, NULL, 0 },   /* PF_IDLE_TAP */
    [5] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_pass, 5, 20, true },
        { &c_torso_idle, 6, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_smile, 15, 12, false } }, NULL, 0 },   /* PF_WALK_0 */
    [6] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_up, 5, 20, false },
        { &c_torso_idle, 7, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_smile, 15, 12, false } }, NULL, 0 },   /* PF_WALK_1 */
    [7] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_contact, 5, 20, true },
        { &c_torso_swing_b, 7, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_smile, 15, 12, false } }, NULL, 0 },   /* PF_WALK_2 */
    [8] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_down, 5, 20, true },
        { &c_torso_swing_b, 7, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_smile, 15, 12, false } }, NULL, 0 },   /* PF_WALK_3 */
    [9] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_pass, 5, 20, false },
        { &c_torso_idle, 6, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_smile, 15, 12, false } }, NULL, 0 },   /* PF_WALK_4 */
    [10] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_up, 5, 20, true },
        { &c_torso_idle, 7, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_smile, 15, 12, false } }, NULL, 0 },   /* PF_WALK_5 */
    [11] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_contact, 5, 20, false },
        { &c_torso_swing_a, 7, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_smile, 15, 12, false } }, NULL, 0 },   /* PF_WALK_6 */
    [12] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_down, 5, 20, false },
        { &c_torso_swing_a, 7, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_smile, 15, 12, false } }, NULL, 0 },   /* PF_WALK_7 */
    [13] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 2, 8, false },
        { &c_legs_skid, 5, 20, false },
        { &c_torso_jump, 6, 15, false },
        { &c_head, 5, 4, false },
        { &c_eye_wide, 14, 9, false },
        { &c_mouth_open, 14, 12, false } }, NULL, 0 },   /* PF_SKID */
    [14] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_push, 6, 20, false },
        { &c_torso_jump, 6, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_wide, 15, 9, false },
        { &c_mouth_smile, 15, 12, false } }, NULL, 0 },   /* PF_JUMP_RISE_0 */
    [15] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_push, 6, 20, false },
        { &c_torso_jump, 6, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_smile, 15, 12, false } }, NULL, 0 },   /* PF_JUMP_RISE_1 */
    [16] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_jump, 6, 20, false },
        { &c_torso_jump, 6, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_smile, 15, 12, false } }, NULL, 0 },   /* PF_JUMP_APEX */
    [17] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_jump, 6, 20, false },
        { &c_torso_jump, 6, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_open, 15, 12, false } }, NULL, 0 },   /* PF_JUMP_FALL_0 */
    [18] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_reach, 6, 20, false },
        { &c_torso_jump, 6, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_wide, 15, 9, false },
        { &c_mouth_open, 15, 12, false } }, NULL, 0 },   /* PF_JUMP_FALL_1 */
    [19] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 9, false },
        { &c_legs_land_0, 5, 21, false },
        { &c_torso_idle, 6, 16, false },
        { &c_head, 6, 5, false },
        { &c_eye_squint, 15, 10, false },
        { &c_mouth_smile, 15, 13, false } }, NULL, 0 },   /* PF_LAND_0 */
    [20] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 9, false },
        { &c_legs_land_1, 6, 21, false },
        { &c_torso_idle, 6, 16, false },
        { &c_head, 6, 5, false },
        { &c_eye_open, 15, 10, false },
        { &c_mouth_smile, 15, 13, false } }, NULL, 0 },   /* PF_LAND_1 */
    [21] = { CLAIRE_CELL, CLAIRE_CELL, 7, {
        { &c_pigtail, 3, 11, false },
        { &c_legs_jump, 6, 20, false },
        { &c_torso_up, 6, 15, false },
        { &c_head, 6, 7, false },
        { &c_eye_squint, 15, 12, false },
        { &c_mouth_grit, 15, 15, false },
        { &c_arm_up, 8, 5, false } }, NULL, 0 },   /* PF_UPPERCUT */
    [22] = { CLAIRE_CELL, CLAIRE_CELL, 5, {
        { &c_pigtail, 3, 14, false },
        { &c_duck_duck, 6, 19, false },
        { &c_head, 6, 10, false },
        { &c_eye_open, 15, 15, false },
        { &c_mouth_smile, 15, 18, false } }, NULL, 0 },   /* PF_DUCK */
    [23] = { CLAIRE_CELL, CLAIRE_CELL, 5, {
        { &c_pigtail, 3, 14, false },
        { &c_duck_duca, 6, 19, false },
        { &c_head, 6, 10, false },
        { &c_eye_open, 15, 15, false },
        { &c_mouth_smile, 15, 18, false } }, NULL, 0 },   /* PF_DUCK_WALK_0 */
    [24] = { CLAIRE_CELL, CLAIRE_CELL, 5, {
        { &c_pigtail, 3, 14, false },
        { &c_duck_ducb, 6, 19, false },
        { &c_head, 6, 10, false },
        { &c_eye_open, 15, 15, false },
        { &c_mouth_smile, 15, 18, false } }, NULL, 0 },   /* PF_DUCK_WALK_1 */
    [25] = { CLAIRE_CELL, CLAIRE_CELL, 7, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_stand, 6, 20, false },
        { &c_torso_punch, 6, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_grit, 15, 12, false },
        { &c_arm_fwd, 9, 14, false } }, NULL, 0 },   /* PF_PUNCH */
    [26] = { CLAIRE_CELL, CLAIRE_CELL, 7, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_stride_a, 5, 20, false },
        { &c_torso_punch, 6, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_grit, 15, 12, false },
        { &c_arm_fwd, 9, 14, false } }, NULL, 0 },   /* PF_PUNCH_WALK_0 */
    [27] = { CLAIRE_CELL, CLAIRE_CELL, 7, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_stride_b, 5, 20, false },
        { &c_torso_punch, 6, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_grit, 15, 12, false },
        { &c_arm_fwd, 9, 14, false } }, NULL, 0 },   /* PF_PUNCH_WALK_1 */
    [28] = { CLAIRE_CELL, CLAIRE_CELL, 7, {
        { &c_pigtail, 3, 8, false },
        { &c_legs_jump, 6, 20, false },
        { &c_torso_punch, 6, 15, false },
        { &c_head, 6, 4, false },
        { &c_eye_open, 15, 9, false },
        { &c_mouth_grit, 15, 12, false },
        { &c_arm_fwd, 9, 14, false } }, NULL, 0 },   /* PF_PUNCH_AIR */
    [29] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 14, false },
        { &c_duck_duck, 6, 19, false },
        { &c_head, 6, 10, false },
        { &c_eye_open, 15, 15, false },
        { &c_mouth_grit, 15, 18, false },
        { &c_arm_fwd, 9, 17, false } }, NULL, 0 },   /* PF_PUNCH_DUCK */
    [30] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 14, false },
        { &c_duck_duca, 6, 19, false },
        { &c_head, 6, 10, false },
        { &c_eye_open, 15, 15, false },
        { &c_mouth_grit, 15, 18, false },
        { &c_arm_fwd, 9, 17, false } }, NULL, 0 },   /* PF_PUNCH_DUCK_WALK_0 */
    [31] = { CLAIRE_CELL, CLAIRE_CELL, 6, {
        { &c_pigtail, 3, 14, false },
        { &c_duck_ducb, 6, 19, false },
        { &c_head, 6, 10, false },
        { &c_eye_open, 15, 15, false },
        { &c_mouth_grit, 15, 18, false },
        { &c_arm_fwd, 9, 17, false } }, NULL, 0 },   /* PF_PUNCH_DUCK_WALK_1 */
};

/* Which of her frames shows each of his poses: the same where she has it, else the nearest. */
static const uint8_t k_claire_frame[PF_COUNT] = {
    [PF_IDLE_0] = 0,
    [PF_IDLE_1] = 1,
    [PF_IDLE_BLINK_0] = 2,
    [PF_IDLE_BLINK_1] = 3,
    [PF_IDLE_TAP] = 4,
    [PF_WALK_0] = 5,
    [PF_WALK_1] = 6,
    [PF_WALK_2] = 7,
    [PF_WALK_3] = 8,
    [PF_WALK_4] = 9,
    [PF_WALK_5] = 10,
    [PF_WALK_6] = 11,
    [PF_WALK_7] = 12,
    [PF_SKID] = 13,
    [PF_JUMP_RISE_0] = 14,
    [PF_JUMP_RISE_1] = 15,
    [PF_JUMP_APEX] = 16,
    [PF_JUMP_FALL_0] = 17,
    [PF_JUMP_FALL_1] = 18,
    [PF_LAND_0] = 19,
    [PF_LAND_1] = 20,
    [PF_UPPERCUT] = 21,
    [PF_DUCK] = 22,
    [PF_DUCK_WALK_0] = 23,
    [PF_DUCK_WALK_1] = 24,
    [PF_PUNCH] = 25,
    [PF_PUNCH_WALK_0] = 26,
    [PF_PUNCH_WALK_1] = 27,
    [PF_PUNCH_AIR] = 28,
    [PF_PUNCH_DUCK] = 29,
    [PF_PUNCH_DUCK_WALK_0] = 30,
    [PF_PUNCH_DUCK_WALK_1] = 31,
    [PF_CANE_AIR_WIND] = 16,
    [PF_CANE_AIR_SWING] = 16,
    [PF_THROW_AIR] = 16,
    [PF_BOOM_AIR_WIND] = 16,
    [PF_BOOM_AIR_SNAP] = 16,
    [PF_BOOM_AIR_FOLLOW] = 16,
    [PF_SOMERSAULT_0] = 16,
    [PF_SOMERSAULT_1] = 16,
    [PF_SOMERSAULT_2] = 16,
    [PF_SOMERSAULT_3] = 16,
    [PF_SOMERSAULT_4] = 16,
    [PF_SOMERSAULT_5] = 16,
    [PF_SOMERSAULT_6] = 16,
    [PF_SOMERSAULT_7] = 16,
    [PF_SNOW_SWING] = 25,
    [PF_SNOW_THROW] = 25,
    [PF_CANE_SWING] = 25,
    [PF_BOOM_SNAP] = 25,
    [PF_BOOM_FOLLOW] = 25,
};   /* (every other pose is entry 0, standing) */

SpriteId claire_sprite_for(PlayerFrame frame)
{
    const int index = (int)frame >= 0 && (int)frame < PF_COUNT ? k_claire_frame[frame] : 0;
    return (SpriteId)(SPRITE_CLAIRE_0 + index);
}

void claire_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < CLAIRE_FRAMES; i++) {
        defs[SPRITE_CLAIRE_0 + i] = k_claire_defs[i];
    }
}

/*
 * Claire on the sledge, behind her brother: her own head, bangs, the pigtail behind her, dress, arms and legs (the standing ones, one turned a quarter and drawn in the far
 * leg's colours) in new places, as his are (sprite_bernie.c). Her arm is the uppercut's, thrown up, in a hop. Offsets are from her hip.
 */
#define SEAT_LEG_X 5

void claire_seated_grid(SeatedGrid grid, SeatedLook look, SeatedPart part)
{
    seated_clear(grid);
    const bool up = look == SEAT_UP;
    const bool tight = look == SEAT_WINCE;
    const Bitmap *eye = look == SEAT_BLINK ? &c_eye_blink : (look == SEAT_YELL || up) ? &c_eye_wide : tight ? &c_eye_squint : &c_eye_open;
    const Bitmap *mouth = (look == SEAT_YELL || up) ? &c_mouth_open : tight ? &c_mouth_grit : &c_mouth_smile;
    const int tx = SEATED_HIP_X - 6;
    const int ty = SEATED_HIP_Y - 5;
    const int hy = ty - 11 + (up ? SEATED_UP_SHRUG : 0);

    if (part == SEAT_PART_FAR_LEG) {
        seated_put_leg(grid, &c_legs_stand, 0, 6, SEATED_HIP_X + SEAT_LEG_X - 1, SEATED_HIP_Y - 7, true);
        /* Her thighs behind the dress: they turn with the legs about the hip and fill what opens between her dress and her leg on a slope. */
        for (int col = SEATED_HIP_X - 1; col <= SEATED_HIP_X + 4; col++) {
            grid[SEATED_HIP_Y - 4][col] = 's';
            grid[SEATED_HIP_Y - 3][col] = 's';
            grid[SEATED_HIP_Y - 2][col] = 's';
            grid[SEATED_HIP_Y - 1][col] = 's';
            grid[SEATED_HIP_Y][col] = 'K';
        }
    } else if (part == SEAT_PART_BODY) {
        seated_put(grid, &c_pigtail, tx - 3, hy + 4);
        seated_put(grid, up ? &c_torso_up : &c_torso_idle, tx, ty);
        if (!up) {
            /* The sleeves reach one row lower (dress where the hands were), so the arms hang from the shoulders into the hands. */
            grid[ty + 2][tx + 1] = 'O';
            grid[ty + 2][tx + 2] = 'P';
            grid[ty + 2][tx + 9] = 'P';
            grid[ty + 2][tx + 10] = 'Q';
        }
        seated_put(grid, &c_head, tx, hy);
        seated_put(grid, eye, tx + 9, hy + 5);
        seated_put(grid, mouth, tx + 9, hy + 8);
        if (up) {
            seated_put_arm_up(grid, &c_arm_up, tx + 2, ty - 8, ty + 3);         /* brought down level with her crown, the sleeve running on to the shoulder */
        }
    } else {
        seated_put_leg(grid, &c_legs_stand, 6, 6, SEATED_HIP_X + SEAT_LEG_X, SEATED_HIP_Y - 5, false);
        /* Her leg meets her dress with no dark bar between them: skin where the outline was, the outline moved above it. */
        for (int col = SEATED_HIP_X + SEAT_LEG_X; col <= SEATED_HIP_X + SEAT_LEG_X + 1; col++) {
            grid[SEATED_HIP_Y - 5][col] = 'K';
            grid[SEATED_HIP_Y - 4][col] = 'S';
        }
    }
}
