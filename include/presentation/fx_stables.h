/*
 * fx_stables.[ch] - Reindeer Stables' effects: straw and dust where a scarecrow is struck, black feathers where a crow is, sparks and splinters where a brute is staggered or thrown, a clang of sparks where the horseshoe lands,
 * golden sparkles off the Golden Reins (on their peg and in his hand) and a burst of them where the lasso hooks a ring and where he lets go.
 */
#ifndef BERNIE_FX_STABLES_H
#define BERNIE_FX_STABLES_H

#include "presentation/fx.h"

/* A field of crows, wherever it flies (the stables, the cemetery): feathers from a struck one, sparks off a horseshoe. */
void fx_crow_field(Fx *fx, const CrowField *field);

void fx_observe_stables(Fx *fx, const Game *game);

#endif /* BERNIE_FX_STABLES_H */
