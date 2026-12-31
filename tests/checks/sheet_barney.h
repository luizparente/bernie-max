/*
 * sheet_barney.h - Barney's art sheet (`make art-sheet STAGE=barney`): him beside the family and the pups at one scale, every frame, and him in two real places.
 */
#ifndef BERNIE_CHECKS_SHEET_BARNEY_H
#define BERNIE_CHECKS_SHEET_BARNEY_H

#include <stdbool.h>

/* Writes <dir>/barney.bmp. False when nothing can be drawn. */
bool draw_barney_sheet(const char *dir);

#endif /* BERNIE_CHECKS_SHEET_BARNEY_H */
