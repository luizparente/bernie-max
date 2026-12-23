/*
 * sleigh_team.[ch] - Where Santa's nine reindeer stand ahead of the sleigh (the user, 2026-12-23: "make sure all reindeer are there... especially Rudolph with the red nose at the
 * forefront"): eight in four pairs and Rudolph alone in front. The pairs close up on a narrow screen so that the red nose is always on it. The engine places the sleigh with this and
 * render/draw_sleigh_scene.c draws the team with it. Everything is px ahead of the sleigh's middle.
 */
#ifndef BERNIE_SLEIGH_TEAM_H
#define BERNIE_SLEIGH_TEAM_H

/* From one pair to the next, on a screen `view_w` wide. */
int sleigh_team_step(int view_w);

/* Rudolph's middle. */
int sleigh_team_lead(int view_w);

/* The team's whole length: to just past Rudolph's nose. */
int sleigh_team_reach(int view_w);

#endif /* BERNIE_SLEIGH_TEAM_H */
