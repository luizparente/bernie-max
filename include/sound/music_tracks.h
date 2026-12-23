/*
 * music_tracks.h - The game's soundtracks and which one plays where.
 *
 * The loops, each composed and mixed in code (nothing is a file) and each its own file:
 *   WINTER  "Winter Magic" (music.h): the title, the menus, the frozen forest and the endless run;
 *   MAP     "Over the Snowfields" (music_map.h): the world map, a bright and bouncy overworld theme;
 *   HOUSE   "Sunday Morning" (music_house.h): the house, calm and warm, in a major key, never sad;
 *   CAVE    "Beneath the Embers" (music_cave.h): Ember Caverns, mysterious and a tad scary;
 *   LAKE    "Glimmer" (music_lake.h): Glimmer Lake, bright and sparkling, a sunny day on the ice;
 *   SKY     "Afterburner" (music_sky.h): Aurora Ridge, upbeat rock, a Top Gun feel, overdriven guitars and a soaring lead;
 *   VILLAGE "Sugar Plum Sleigh" (music_village.h): Gingerbread Village, a jaunty sleigh-bell tune in G major;
 *   FOUNDRY "Caramel Foundry" (music_foundry.h): the village's tune gone dark (F sharp minor, a heavy bass) from VILLAGE_FOUNDRY_MUSIC_LEAD_COLS before the foundry's gate to the boss.
 *   WORKSHOP "Clockwork Carol" (music_workshop.h): the Elf Workshop, a music-box tune over a ticking clockwork beat in C major;
 *   MINE "Deep Quiet" (music_mine.h): Abandoned Mine, sparse and tense (E minor); MINE_RAIL "Runaway": the same score with the cart's rattle on the Rail Run; MINE_WARM "Lamplight": the same score with a warmer line once the torch is found.
 *   PASS "Moonlit Pass" (music_pass.h): Blizzard Pass, sparse and haunting (B minor); PASS_ROLL "Avalanche" (music_pass_roll.h): the same score with a beat, while a giant snowball is announced or rolling.
 *   SLIDE "Downhill Rush" (music_slide.h): Glacier Slide, a fast chiptune with sleigh bells; SLIDE_STEEP and SLIDE_AVALANCHE are the same score at higher intensity (the Icefall on; the last run).
 *   WRECK "Frozen Shanty" (music_wreck.h): the Icebound Wreck, a stately minor sea shanty (D minor, 6/8) on a reedy accordion; WRECK_GUNS "Guns Awake" (music_wreck_guns.h): the same score with the cannons' rhythm, while a fuse burns or cargo rolls.
 *   STABLES "Hay and Lanterns" (music_stables.h): Reindeer Stables, a warm folksy jig on a fiddle with sleigh bells (G major); STABLES_TENSE "Hayloft Gallop" (music_stables_tense.h): the same score with a driving beat, from the hayloft on.
 *   CLOCKTOWER "Midnight Waltz" (music_clocktower.h): the Clocktower, a mechanical waltz in E minor, a music box over a ticking beat; CLOCKTOWER_BELL "Racing Hands": the same score faster, in the Bell Chamber.
 *   HOTSPRINGS "Lantern Bath" (music_hotsprings.h): the Hot Springs, a relaxed bubbly marimba; HOTSPRINGS_BOIL "Rolling Boil": its urgent turn in the geyser field and on the misty cliffs.
 *   HALLS "Waltz of Mirrors" (music_halls.h): the Snow Queen's Halls, a haunting waltz on harpsichord and glass bells (G minor); THRONE "The Queen's Throne": the same score darker, from the Crystal Atrium on.
 *   CATACOMBS "Secret Catacombs" and WITCH "The Witch's Fury" (music_crypt.h); CEMETERY "Cold Cemetery" and SHOWDOWN "The Last Stand" (music_cemetery.h); SLEIGH "Sleigh Ride Home" and
 *   THE_END "To My Dear Ones" (music_sleigh.h): the ending.
 *   BOILER  "Boiler Room" (music_boiler.h): the carol gone industrial (C minor, a driving riff) from WORKSHOP_BOILER_MUSIC_LEAD_COLS before the boiler hall to the end.
 * Every loop is a whole number of bars of a whole number of samples and seamless, as music.h explains. The mixer
 * (platform/audio.c) renders all of them away from the game (the one asked for first), plays the one asked for and moves over to another.
 * No SDL.
 */
#ifndef BERNIE_MUSIC_TRACKS_H
#define BERNIE_MUSIC_TRACKS_H

#include <stdbool.h>

#include "sound/music.h"
#include "world/game.h"

typedef enum MusicTrack {
    MUSIC_TRACK_WINTER,
    MUSIC_TRACK_MAP,
    MUSIC_TRACK_HOUSE,
    MUSIC_TRACK_CAVE,
    MUSIC_TRACK_LAKE,
    MUSIC_TRACK_SKY,
    MUSIC_TRACK_VILLAGE,
    MUSIC_TRACK_FOUNDRY,
    MUSIC_TRACK_WORKSHOP,
    MUSIC_TRACK_BOILER,
    MUSIC_TRACK_PASS,
    MUSIC_TRACK_PASS_ROLL,
    MUSIC_TRACK_SLIDE,
    MUSIC_TRACK_SLIDE_STEEP,
    MUSIC_TRACK_SLIDE_AVALANCHE,
    MUSIC_TRACK_WRECK,
    MUSIC_TRACK_WRECK_GUNS,
    MUSIC_TRACK_MINE,
    MUSIC_TRACK_MINE_RAIL,
    MUSIC_TRACK_MINE_WARM,
    MUSIC_TRACK_FORT,
    MUSIC_TRACK_FORT_TENSE,
    MUSIC_TRACK_FORT_FANFARE,
    MUSIC_TRACK_STABLES,
    MUSIC_TRACK_STABLES_TENSE,
    MUSIC_TRACK_FALLS,
    MUSIC_TRACK_FALLS_RAPIDS,
    MUSIC_TRACK_CLOCKTOWER,
    MUSIC_TRACK_CLOCKTOWER_BELL,
    MUSIC_TRACK_HOTSPRINGS,
    MUSIC_TRACK_HOTSPRINGS_BOIL,
    MUSIC_TRACK_HALLS,
    MUSIC_TRACK_THRONE,
    MUSIC_TRACK_CATACOMBS,
    MUSIC_TRACK_WITCH,
    MUSIC_TRACK_CEMETERY,
    MUSIC_TRACK_SHOWDOWN,
    MUSIC_TRACK_SLEIGH,
    MUSIC_TRACK_THE_END,
    MUSIC_TRACK_COUNT
} MusicTrack;

/* Renders one soundtrack into `out` (release it with music_free). False, `out` empty, when memory runs out
 * or `track` is not one of the six. */
bool music_track_render(MusicTrack track, Music *out);

/* The music for what is being played: the house's inside, the cave's, the lake's, the sky's, else (the forest, a level of the endless
 * run, NULL) the winter one. The menus and the map are chosen by main.c. */
MusicTrack music_track_for_game(const Game *game);

/* The soundtrack's title, for tools and tests ("" for a track that does not exist). */
const char *music_track_name(MusicTrack track);

#endif /* BERNIE_MUSIC_TRACKS_H */
