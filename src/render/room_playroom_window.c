/*
 * room_playroom_window.c - The window on the back wall: two panes of night with a moon and a few stars, a white frame
 *   and sill, and white curtains on a black rod, pleated and tied back.
 */
#include "render/paint.h"
#include "render/room_colors.h"
#include "render/room_playroom_painters.h"

#define ROD_Y 4                 /* the rod, and the rings the curtains hang from */
#define FRAME_X 20              /* the window's frame, inside the piece */
#define FRAME_Y 14
#define FRAME_W 88
#define FRAME_H 78
#define PANE_W 38

static void curtain(const RoomPen *pen, int x, int w)
{
    static const uint32_t k_pleat[5] = { PR_BOARD_HI, PR_BOARD, PR_BOARD, PR_BOARD_LO, PR_BOARD };
    const int bottom = pen->h - 2;
    for (int i = 0; i < w; i++) {
        pen_col(pen, x + i, ROD_Y + 3, bottom, k_pleat[(i + x) % 5]);
    }
    pen_box(pen, x, 62, w, 2, PR_BOARD_LO);                          /* the tie-back */
    pen_box(pen, x, 62, w, 1, PR_WALL_DK);
    pen_run(pen, x, x + w - 1, bottom, PR_WALL_DK);                 /* the hem */
    for (int i = 1; i < w; i += 4) {
        pen_dot(pen, x + i, ROD_Y + 3, BLACK_LO);                 /* the rings on the rod */
    }
}

void room_playroom_window_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    /* The frame, the two panes of night and the mullion between them. */
    pen_box(pen, FRAME_X, FRAME_Y, FRAME_W, FRAME_H, PR_BOARD);
    pen_box(pen, FRAME_X, FRAME_Y, FRAME_W, 1, PR_BOARD_HI);
    pen_col(pen, FRAME_X + FRAME_W - 1, FRAME_Y, FRAME_Y + FRAME_H - 1, PR_BOARD_HI);
    pen_col(pen, FRAME_X, FRAME_Y + 1, FRAME_Y + FRAME_H - 1, PR_BOARD_LO);
    for (int pane = 0; pane < 2; pane++) {
        const int x = FRAME_X + 4 + pane * (PANE_W + 4);
        pen_ramp(pen, x, FRAME_Y + 4, PANE_W, FRAME_H - 8, NIGHT_LO, NIGHT, 5);
        pen_speckle(pen, x, FRAME_Y + 4, PANE_W, 40, SNOW_HI, 4, 0x57b0u + (uint32_t)pane);
    }
    pen_disc(pen, FRAME_X + 62, FRAME_Y + 14, 3, 3, SNOW_HI, SNOW);                 /* the moon, a crescent */
    pen_disc(pen, FRAME_X + 64, FRAME_Y + 13, 3, 3, NIGHT_LO, NIGHT_LO);
    pen_box(pen, FRAME_X + 4, FRAME_Y + FRAME_H - 12, PANE_W * 2 + 4, 1, NIGHT_HI);  /* the glow of the snow */

    /* The sill, which sticks out under the window. */
    pen_box(pen, FRAME_X - 4, FRAME_Y + FRAME_H, FRAME_W + 8, 3, PR_BOARD);
    pen_run(pen, FRAME_X - 4, FRAME_X + FRAME_W + 3, FRAME_Y + FRAME_H, PR_BOARD_HI);
    pen_run(pen, FRAME_X - 4, FRAME_X + FRAME_W + 3, FRAME_Y + FRAME_H + 2, PR_BOARD_LO);

    /* The curtains, drawn over the frame's edges, and the black rod with its knobs. */
    curtain(pen, 8, 20);
    curtain(pen, pen->w - 28, 20);
    pen_box(pen, 2, ROD_Y, pen->w - 4, 2, BLACK);
    pen_run(pen, 2, pen->w - 3, ROD_Y, BLACK_HI);
    pen_box(pen, 0, ROD_Y - 1, 3, 4, BLACK_LO);
    pen_box(pen, pen->w - 3, ROD_Y - 1, 3, 4, BLACK_LO);
}
