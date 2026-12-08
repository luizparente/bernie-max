/*
 * room_playroom_window_sticker.c - A Santa Claus sticker on the playroom window's glass (a piece drawn over it, the
 *   same 128 x 112): his face in a red hat with a white pom-pom and brim, a big white beard and moustache, rosy
 *   cheeks, in a white die-cut edge like a vinyl sticker, low in the right-hand pane.
 */
#include "render/paint.h"
#include "render/room_colors.h"
#include "render/room_playroom_painters.h"

#define X 70                    /* the sticker's top left in the piece (the right pane is x 66..103, y 18..87) */
#define Y 50
#define W 28
#define H 34
#define CX (X + W / 2)

void room_playroom_window_sticker_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    pen_round(pen, X, Y, W, H, WHITE);                                      /* the die-cut edge */
    pen_run(pen, X + 2, X + W - 3, Y, WHITE_HI);
    pen_col(pen, X + W - 1, Y + 2, Y + H - 3, WHITE_LO);
    pen_run(pen, X + 2, X + W - 3, Y + H - 1, WHITE_LO);

    /* The hat: a red cone leaning to the left, a white brim and a pom-pom hanging off its tip. */
    pen_round(pen, X + 5, Y + 6, 18, 9, RED);
    pen_box(pen, X + 7, Y + 3, 12, 4, RED);
    pen_box(pen, X + 9, Y + 2, 7, 2, RED);
    pen_run(pen, X + 12, X + 17, Y + 3, RED_HI);
    pen_col(pen, X + 21, Y + 8, Y + 13, RED_LO);
    pen_disc(pen, X + 8, Y + 3, 3, 3, WHITE_HI, WHITE);                      /* the pom-pom */
    pen_round(pen, X + 4, Y + 13, 20, 5, WHITE_HI);                          /* the brim */
    pen_run(pen, X + 5, X + 22, Y + 17, WHITE_LO);

    /* The face, the cheeks and the eyes under the brim. */
    pen_box(pen, X + 7, Y + 18, 14, 7, SANTA_SKIN);
    pen_col(pen, X + 7, Y + 18, Y + 24, SANTA_SKIN_LO);
    pen_box(pen, X + 8, Y + 21, 3, 2, SANTA_CHEEK);
    pen_box(pen, X + 17, Y + 21, 3, 2, SANTA_CHEEK);
    pen_dot(pen, X + 10, Y + 19, BLACK);
    pen_dot(pen, X + 17, Y + 19, BLACK);
    pen_dot(pen, CX - 1, Y + 21, SANTA_SKIN_LO);                       /* the nose */
    pen_dot(pen, CX, Y + 21, SANTA_CHEEK);

    /* The beard: a big white bib to the sticker's foot, parted by the moustache and a little red mouth. */
    pen_round(pen, X + 5, Y + 23, 18, 9, WHITE_HI);
    pen_col(pen, X + 5, Y + 24, Y + 30, WHITE);
    pen_col(pen, X + 22, Y + 24, Y + 30, WHITE_LO);
    pen_run(pen, X + 10, X + 17, Y + 31, WHITE_LO);
    pen_round(pen, X + 8, Y + 22, 12, 3, WHITE_HI);                          /* the moustache */
    pen_run(pen, X + 9, X + 18, Y + 24, WHITE_LO);
    pen_box(pen, CX - 1, Y + 26, 3, 2, RED_LO);                              /* the mouth */
}
