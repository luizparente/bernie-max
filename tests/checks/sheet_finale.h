/*
 * sheet_finale.[ch] - The finale's art, to be OK'd before any of it is built (`make art-sheet STAGE=finale`): each sheet is a set of small pictures painted at game size and shown at 3x.
 */
#ifndef BERNIE_CHECKS_SHEET_FINALE_H
#define BERNIE_CHECKS_SHEET_FINALE_H

#include <stdbool.h>

/* Writes <dir>/finale-*.bmp. False (with a message) when nothing can be drawn. */
bool draw_finale_sheets(const char *dir);

#endif /* BERNIE_CHECKS_SHEET_FINALE_H */
