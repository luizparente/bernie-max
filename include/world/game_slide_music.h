/*
 * game_slide_music.[ch] - Which intensity of Glacier Slide's score the run is at: the music reads it (sound/music_tracks.c) and the tool that renders the soundtracks links this
 * small file and the course alone, not the whole slide's rules. No SDL.
 */
#ifndef BERNIE_GAME_SLIDE_MUSIC_H
#define BERNIE_GAME_SLIDE_MUSIC_H

#include "world/game.h"

/* How loud the music is to be: 0 the slopes up to the Pine Ridge, 1 the steep middle (the Icefall on), 2 the avalanche's run. 0 for a game that is not the slide. */
int slide_music_level(const Game *game);

#endif /* BERNIE_GAME_SLIDE_MUSIC_H */
