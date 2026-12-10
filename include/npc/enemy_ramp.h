/*
 * enemy_ramp.[ch] - How the crowd of enemies thickens as the stage goes on: the gaps between one enemy and the next are
 * the same as ever at the start of the stretch they are placed in, and shrink steadily so that at its end there are
 * ENEMY_END_GAIN (50%) more of them to the tile. The extra grows in direct proportion to how far along he is (a density
 * of 1 + gain * progress), so half way there are 25% more than at the start. The penguins and worms, the bats and the
 * worms in the floor all place themselves by it (the snowmen do not). No SDL.
 */
#ifndef BERNIE_ENEMY_RAMP_H
#define BERNIE_ENEMY_RAMP_H

/*
 * `gap` (tiles) as it is at column `col` of the stretch `first_col`..`last_col`: gap / (1 + ENEMY_END_GAIN * progress),
 * progress being 0 at `first_col`, 1 at `last_col`, clamped between; rounded, never under one tile. A stretch of no
 * length has no progress: the gap is untouched.
 */
int enemy_ramp_gap(int gap, int col, int first_col, int last_col);

#endif /* BERNIE_ENEMY_RAMP_H */
