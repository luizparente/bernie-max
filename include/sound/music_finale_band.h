/*
 * music_finale_band.[ch] - The instruments the ending's six soundtracks share (music_crypt.h, music_cemetery.h, music_sleigh.h), and the desk that turns an arrangement into a loop: a celesta, a
 * glass-and-bronze bell, a plucked harp, a round bass, a timpani, a soft heartbeat drum, a snare brush and sleigh bells. Each tone is made once per pitch. No SDL.
 */
#ifndef BERNIE_MUSIC_FINALE_BAND_H
#define BERNIE_MUSIC_FINALE_BAND_H

#include <stdbool.h>

#include "sound/music.h"
#include "sound/music_kit.h"

typedef struct Band {
    Tone celesta[128];
    Tone bell[128];
    Tone harp[128];
    Tone bass[128];
    Tone timpani;
    Tone heart;
    Tone brush;
    Tone shake;
    bool failed;            /* memory ran out: the render gives up */
} Band;

typedef enum BandVoice {
    BAND_CELESTA,
    BAND_BELL,
    BAND_HARP,
    BAND_BASS
} BandVoice;

/* Places one note of `voice` at frame `at`. */
void band_play(Mix *mix, Band *band, BandVoice voice, long at, int midi, float gain, float pan, float send);

/* The room a track is heard in and how it is levelled. */
typedef struct BandRoom {
    ReverbSpec reverb;
    float wet;
    MasterSpec master;
} BandRoom;

/* Makes a loop of `frames`: the drums, then whatever `arrange` writes, the room, the master. False (`out` empty) when memory runs out. */
bool band_render(Music *out, int frames, void (*arrange)(Mix *mix, Band *band), const BandRoom *room);

#endif /* BERNIE_MUSIC_FINALE_BAND_H */
