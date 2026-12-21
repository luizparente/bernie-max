/*
 * sheet.h - The art sheet: what a stage's creatures, props and pickups look like beside art the user has already approved, to be OK'd before the stage is
 * built (`make art-sheet STAGE=key`).
 */
#ifndef BERNIE_CHECKS_SHEET_H
#define BERNIE_CHECKS_SHEET_H

#include <stdbool.h>

/* Writes <dir>/<stage>.bmp. False (with a message) when the stage is unknown or nothing can be drawn. */
bool draw_sheet(const char *stage, const char *dir);

#endif /* BERNIE_CHECKS_SHEET_H */
