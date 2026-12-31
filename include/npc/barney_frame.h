/*
 * barney_frame.h - The pictures of Barney there are (drawn by sprite_barney.c, in this order in the atlas) and the size of their cell.
 */
#ifndef BERNIE_BARNEY_FRAME_H
#define BERNIE_BARNEY_FRAME_H

#define BARNEY_CELL_W 30
#define BARNEY_CELL_H 24

typedef enum BarneyFrame {
    BARNEY_STAND_0, BARNEY_STAND_1, BARNEY_STAND_2,     /* standing, the tail at three points of its wag */
    BARNEY_BLINK,
    BARNEY_TROT_0, BARNEY_TROT_1, BARNEY_TROT_2, BARNEY_TROT_3,
    BARNEY_RUN_0, BARNEY_RUN_1, BARNEY_RUN_2, BARNEY_RUN_3,     /* the gallop: stretched out, front paws down, gathered, hind paws down */
    BARNEY_JUMP, BARNEY_FALL,
    BARNEY_BARK_0, BARNEY_BARK_1,                       /* "Woof, woof!": drawing breath, then the head thrown up */
    BARNEY_SIT_0, BARNEY_SIT_1, BARNEY_SIT_BLINK,
    BARNEY_SIT_SAD                                      /* shut in the cell */
} BarneyFrame;

#endif /* BERNIE_BARNEY_FRAME_H */
