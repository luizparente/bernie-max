/*
 * render_sounds.c - Writes every sound effect to a WAV file, to audition them
 * (or look at them in an audio editor) without starting the game.
 *
 *   build/render-sounds [output-dir]       (default build/sounds)
 */
#include <stdio.h>
#include <stdlib.h>

#include "synth.h"

static const char *const names[SOUND_COUNT] = {
    [SOUND_JUMP] = "jump",
    [SOUND_PUNCH] = "punch",
    [SOUND_SNOWMAN_AWAKE] = "snowman_awake",
    [SOUND_PRESENT_BREAK] = "present_break",
    [SOUND_CANE_BREAK] = "cane_break",
    [SOUND_PICKUP] = "pickup",
    [SOUND_HURT] = "hurt",
    [SOUND_CANE_THROW] = "cane_throw",
    [SOUND_ENEMY_HIT] = "enemy_hit",
    [SOUND_ENEMY_BANISH] = "enemy_banish",
    [SOUND_SNOW_SCOOP] = "snow_scoop",
    [SOUND_SNOWBALL_THROW] = "snowball_throw",
    [SOUND_SNOWBALL_HIT] = "snowball_hit"
};

static void put_u16(FILE *file, unsigned value)
{
    fputc((int)(value & 0xff), file);
    fputc((int)((value >> 8) & 0xff), file);
}

static void put_u32(FILE *file, unsigned long value)
{
    put_u16(file, (unsigned)(value & 0xffff));
    put_u16(file, (unsigned)((value >> 16) & 0xffff));
}

/* A 16-bit mono PCM WAV file. */
static bool write_wav(const char *path, const Sample *sample)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL) {
        return false;
    }
    const unsigned long bytes = (unsigned long)sample->length * 2u;
    fputs("RIFF", file);
    put_u32(file, 36u + bytes);
    fputs("WAVEfmt ", file);
    put_u32(file, 16u);
    put_u16(file, 1u);                      /* PCM */
    put_u16(file, 1u);                      /* mono */
    put_u32(file, SYNTH_RATE);
    put_u32(file, SYNTH_RATE * 2u);
    put_u16(file, 2u);
    put_u16(file, 16u);
    fputs("data", file);
    put_u32(file, bytes);
    for (int i = 0; i < sample->length; i++) {
        put_u16(file, (unsigned)(uint16_t)sample->data[i]);
    }
    return fclose(file) == 0;
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : "build/sounds";
    int status = EXIT_SUCCESS;

    for (int id = 0; id < SOUND_COUNT; id++) {
        Sample sample;
        char path[512];
        if (!synth_render((SoundId)id, &sample)) {
            fprintf(stderr, "could not render %s\n", names[id]);
            return EXIT_FAILURE;
        }
        snprintf(path, sizeof path, "%s/%s.wav", dir, names[id]);
        if (write_wav(path, &sample)) {
            printf("%s (%.2f s)\n", path, (double)synth_duration((SoundId)id));
        } else {
            fprintf(stderr, "could not write %s\n", path);
            status = EXIT_FAILURE;
        }
        sample_free(&sample);
    }
    return status;
}
