/*
 * sprite_barney.[ch] - Barney's hand-drawn frames (see sprite_barney.h). After the user's picture of a jack russell: brown ears folded over, a tan mask split by a white blaze,
 *   a white muzzle with a black nose, a smile with the tongue out, a white coat with one tan saddle, and a tan tail held up and curling toward his head.
 *
 * Built the way Bernie and Claire are: a tail, legs, a body and a head stacked per pose, so every pose is the same dog. The far legs are the near ones' bitmaps with their
 * glyphs swapped. His paws have no ink under them (what stands on the snow never has).
 */
#include "render/sprite_barney.h"

/* ---- The head (17 x 13): three quarters to the right, the near ear big and folded over at the back, the far one small over the brow. */
BITMAP(b_head,
       "..KKKK....KKK....",
       ".K1111KKKK111K...",
       "K111112WW44112K..",
       "K111K33WW334K12K.",
       "K111K33WW333K12K.",
       "K11K433WW3334KK..",
       "K12K433WW33333K..",
       ".KKK333WWW3334K..",
       "...K333WWWWWWWKK.",
       "...K33WWWWWWWWbbK",
       "...K5WWWWWWWWWbbK",
       "....K5WWWWWWWWWK.",
       ".....KK55WWWWKK..");
BITMAP(b_eyes_open,
       ".2....2.",
       "........",
       "Wb...Wb.",
       "bb...bb.",
       "bb...bb.");
BITMAP(b_eyes_blink,
       ".2....2.",
       "........",
       "........",
       "22...22.",
       "........");
BITMAP(b_eyes_sad,
       ".2...2..",
       "2.....2.",
       "Wb...Wb.",
       "bb...bb.",
       "........");
/* The mouth, over the foot of the head: a smile, the tongue hanging out of it. */
BITMAP(b_mouth_smile,
       "K....K",
       ".KKKK.",
       "..77K.",
       "..77..");
BITMAP(b_mouth_shut,
       ".....K",
       "KKKKK.");
BITMAP(b_mouth_bark,
       ".KKKKKK",
       ".KooooK",
       ".Ko777K",
       "..KKKK.");

/* ---- The tail (6 x 8), its root at the foot of the picture on the right. */
BITMAP(b_tail_up,
       "..KKK.",
       ".K444K",
       "K433K.",
       "K43K..",
       "K33K..",
       "K33K..",
       ".K33KK",
       "..K333");
BITMAP(b_tail_back,
       "......",
       "KKK...",
       "K44K..",
       "K433K.",
       ".K33K.",
       ".K33K.",
       "..K33K",
       "..K333");
BITMAP(b_tail_fore,
       "...KK.",
       "..K44K",
       "..K43K",
       ".K43K.",
       ".K33K.",
       ".K33K.",
       ".K333K",
       "..K333");
BITMAP(b_tail_low,
       "KK......",
       "K44KK...",
       ".K3334KK",
       "..KK3333",
       "....KKKK");

/* ---- The body (17 x 8): the rump on the left, the deep chest on the right. */
BITMAP(b_body,
       "..KKKKKKKKKK.....",
       ".KW443333WWWK....",
       "KWW433333WWW5K...",
       "KWWW33333WWW55K..",
       "KWWWW333WWWWWWK..",
       "K5WWWWWWWWWWWWK..",
       "K555W5555WWWW5K..",
       ".K555KKK55555K...");

/* ---- The legs (17 wide), one hind and one front leg to a picture. */
BITMAP(b_legs_stand,
       "K888K......K88K..",
       "K88K.......K88K..",
       ".K8K.......K88K..",
       ".K8K.......K88K..",
       ".K88K......K888K.",
       ".K898K.....K898K.");
BITMAP(b_legs_apart,
       "..K88K....K88K...",
       ".K88K......K88K..",
       "K88K........K88K.",
       "K8K..........K88K",
       "K88K.........K88K",
       "K98K.........K98K");
BITMAP(b_legs_under,
       ".K888K....K88K...",
       "..K88K....K88K...",
       "..K8K....K88K....",
       "..K88K...K8K.....",
       "...K88K..K88K....",
       "...K98K..K98K....");
BITMAP(b_legs_lift,
       "K888K......K888K.",
       ".K88K.......K88K.",
       "..K88K.....K88K..",
       "..K89K.....K89K..",
       "...KK.......KK...");
BITMAP(b_legs_flat,
       "...K888K..K888KKK..",
       ".KK888K....K88888K.",
       "K8888K......KK8898K",
       "K98KK.........KKKK.",
       ".KK................");
BITMAP(b_legs_gather,
       "..K888K..K88K....",
       "...K888KK88K.....",
       "....K888K88K.....",
       ".....K89K89K.....",
       "......KK.KK......");

BITMAP(b_legs_front,
       "..K888K....K88K..",
       "...K888K...K88K..",
       "....K88K...K88K..",
       "....K89K...K88K..",
       ".....KK....K888K.",
       "...........K898K.");

BITMAP(b_legs_hind,
       "K888K......K888K.",
       "K88K........K888K",
       ".K8K.........K89K",
       ".K8K..........KK.",
       ".K88K............",
       ".K898K...........");

/* ---- Sitting (16 x 11): the haunch behind, the chest upright, the front legs straight. */
BITMAP(b_sit,
       ".....KKKW55WWWK..",
       "....K443WWWWWWK..",
       "...K4333WWWWWWK..",
       "..K43333WWWWWWK..",
       ".KW43333WWWWWWK..",
       ".KWW333W5WWWWWK..",
       "KWWWWWWW5K8K8K...",
       "KWWWWWWW5K8K8K...",
       "K5WWWWWW5K8K8K...",
       "K55WWWW5KK8K88K..",
       ".K58888K.K89K89K.");
BITMAP(b_sit_tail_0,
       "..KK....",
       ".K44K...",
       ".K33K...",
       ".K33K...",
       "..K33KKK",
       "...K3333");
BITMAP(b_sit_tail_1,
       "........",
       ".KK.....",
       "K44K....",
       "K333KK..",
       ".K3333KK",
       "..KK3333");
BITMAP(b_sit_tail_flat,
       ".KKKKKKK",
       "K4433333",
       "K3333333");

#define CELL BARNEY_CELL_W, BARNEY_CELL_H

/* A standing frame: tail, far legs, near legs, body, head, eyes, mouth. `h` moves the head, `b` the body (down is more). */
#define DOG(tail, tx, ty, far, fx, fy, fswap, near, nx, ny, nswap, bx, by, hx, hy, eyes, mouth)                                  \
    { CELL, 7, { { &(tail), tx, ty, false }, { &(far), fx, fy, fswap }, { &(near), nx, ny, nswap }, { &b_body, bx, by, false },          \
                 { &b_head, hx, hy, false }, { &(eyes), (hx) + 5, (hy) + 3, false }, { &(mouth), (hx) + 8, (hy) + 10, false } }, NULL, 0 }

#define STANDING(tail, eyes) DOG(tail, 2, 7, b_legs_stand, 7, 18, true, b_legs_stand, 5, 18, false, 5, 12, 12, 5, eyes, b_mouth_smile)
#define SITTING(tail, tx, ty, eyes, mouth)                                                                                       \
    { CELL, 5, { { &(tail), tx, ty, false }, { &b_sit, 8, 13, false }, { &b_head, 13, 3, false }, { &(eyes), 18, 6, false },             \
                 { &(mouth), 21, 13, false } }, NULL, 0 }

static const SpriteDef k_barney_defs[BARNEY_FRAMES] = {
    [BARNEY_STAND_0] = STANDING(b_tail_up, b_eyes_open),
    [BARNEY_STAND_1] = STANDING(b_tail_back, b_eyes_open),
    [BARNEY_STAND_2] = STANDING(b_tail_fore, b_eyes_open),
    [BARNEY_BLINK] = STANDING(b_tail_up, b_eyes_blink),
    [BARNEY_TROT_0] = DOG(b_tail_up, 2, 7, b_legs_under, 5, 18, true, b_legs_apart, 5, 18, false, 5, 12, 12, 5, b_eyes_open, b_mouth_smile),
    [BARNEY_TROT_1] = DOG(b_tail_back, 2, 6, b_legs_lift, 6, 18, true, b_legs_stand, 5, 18, false, 5, 11, 12, 4, b_eyes_open, b_mouth_smile),
    [BARNEY_TROT_2] = DOG(b_tail_up, 2, 7, b_legs_apart, 5, 18, true, b_legs_under, 5, 18, false, 5, 12, 12, 5, b_eyes_open, b_mouth_smile),
    [BARNEY_TROT_3] = DOG(b_tail_fore, 2, 6, b_legs_stand, 6, 18, true, b_legs_lift, 5, 18, false, 5, 11, 12, 4, b_eyes_open, b_mouth_smile),
    [BARNEY_RUN_0] = DOG(b_tail_low, 0, 11, b_legs_flat, 6, 17, true, b_legs_flat, 4, 18, false, 5, 11, 13, 5, b_eyes_open, b_mouth_smile),
    [BARNEY_RUN_1] = DOG(b_tail_back, 2, 7, b_legs_front, 9, 17, true, b_legs_front, 5, 18, false, 5, 12, 12, 6, b_eyes_open, b_mouth_smile),
    [BARNEY_RUN_2] = DOG(b_tail_up, 2, 5, b_legs_gather, 6, 17, true, b_legs_gather, 4, 17, false, 5, 10, 11, 4, b_eyes_open, b_mouth_smile),
    [BARNEY_RUN_3] = DOG(b_tail_back, 2, 7, b_legs_hind, 8, 17, true, b_legs_hind, 5, 18, false, 5, 12, 12, 4, b_eyes_open, b_mouth_smile),
    [BARNEY_JUMP] = DOG(b_tail_low, 0, 12, b_legs_gather, 6, 16, true, b_legs_flat, 4, 17, false, 5, 11, 12, 3, b_eyes_open, b_mouth_smile),
    [BARNEY_FALL] = DOG(b_tail_up, 2, 5, b_legs_lift, 7, 17, true, b_legs_apart, 5, 17, false, 5, 11, 12, 5, b_eyes_open, b_mouth_smile),
    [BARNEY_BARK_0] = DOG(b_tail_up, 2, 7, b_legs_stand, 7, 18, true, b_legs_stand, 5, 18, false, 5, 12, 12, 6, b_eyes_open, b_mouth_shut),
    [BARNEY_BARK_1] = DOG(b_tail_back, 2, 7, b_legs_stand, 7, 18, true, b_legs_stand, 5, 18, false, 5, 12, 12, 3, b_eyes_open, b_mouth_bark),
    [BARNEY_SIT_0] = SITTING(b_sit_tail_0, 2, 17, b_eyes_open, b_mouth_smile),
    [BARNEY_SIT_1] = SITTING(b_sit_tail_1, 2, 17, b_eyes_open, b_mouth_smile),
    [BARNEY_SIT_BLINK] = SITTING(b_sit_tail_0, 2, 17, b_eyes_blink, b_mouth_smile),
    [BARNEY_SIT_SAD] = SITTING(b_sit_tail_flat, 4, 21, b_eyes_sad, b_mouth_shut),
};

void barney_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < BARNEY_FRAMES; i++) {
        defs[SPRITE_BARNEY_0 + i] = k_barney_defs[i];
    }
}
