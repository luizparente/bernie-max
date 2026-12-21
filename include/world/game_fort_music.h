/*
 * game_fort_music.[ch] - Which intensity of the Snow Fort's score he is at: the music reads it (sound/music_tracks.c) and the tool that renders the soundtracks links this small file alone. No SDL.
 */
#ifndef BERNIE_GAME_FORT_MUSIC_H
#define BERNIE_GAME_FORT_MUSIC_H

#include "world/game.h"

/* How loud the music is to be: 0 the march (the ramparts, the courtyard and the maze), 1 the tense battlement run, 2 the fanfare (from the keep's stair to the roof). 0 for a game that is not the fort. */
int fort_music_level(const Game *game);

#endif /* BERNIE_GAME_FORT_MUSIC_H */
