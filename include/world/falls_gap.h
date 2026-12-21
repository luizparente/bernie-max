/*
 * falls_gap.h - A wide gap of water the generator left in Arctic Falls' rapids: where, how wide, and the row of the floor either side of it (its own header so the piranhas, which live in them, need not include the whole falls).
 */
#ifndef BERNIE_FALLS_GAP_H
#define BERNIE_FALLS_GAP_H

typedef struct FallsGap {
    int first_col;
    int cols;
    int surface_row;
} FallsGap;

#endif /* BERNIE_FALLS_GAP_H */
