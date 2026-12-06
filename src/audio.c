#include "audio.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "mathutil.h"

/* Mixed sounds are scaled down so several together do not clip. */
#define MASTER_VOLUME 0.7f

/*
 * Size of the keep-alive dither, in 16-bit steps (its peak is twice this, its
 * RMS about 0.8 of it): about -86 dBFS, inaudible, but never exact silence.
 */
#define KEEP_ALIVE_LSB 2.0f

/* Device buffer, in samples: small enough that a punch is heard as it lands. */
#define BUFFER_SAMPLES 512

/* One sample of triangular dither, as a share of full scale. */
static float dither(Audio *audio)
{
    const float step = KEEP_ALIVE_LSB / 32768.0f;
    return (rng_float(&audio->dither, -1.0f, 1.0f) +
            rng_float(&audio->dither, -1.0f, 1.0f)) * step;
}

/* Mixes `frames` stereo frames into `out`, advancing the voices. */
static void mix(Audio *audio, int16_t *out, int frames)
{
    for (int i = 0; i < frames; i++) {
        float left = 0.0f;
        float right = 0.0f;

        for (int v = 0; v < AUDIO_MAX_VOICES; v++) {
            Voice *voice = &audio->voices[v];
            if (voice->sample == NULL) {
                continue;
            }
            const int at = (int)voice->position;
            if (at >= voice->sample->length) {
                voice->sample = NULL;
                continue;
            }
            /* Linear interpolation keeps pitch-shifted sounds smooth. */
            const int next = at + 1 < voice->sample->length ? at + 1 : at;
            const float frac = voice->position - (float)at;
            const float value = ((float)voice->sample->data[at] * (1.0f - frac) +
                                 (float)voice->sample->data[next] * frac) / 32768.0f;
            left += value * voice->left;
            right += value * voice->right;
            voice->position += voice->step;
        }
        left = left * MASTER_VOLUME + dither(audio);
        right = right * MASTER_VOLUME + dither(audio);
        out[2 * i] = (int16_t)(clampf(left, -1.0f, 1.0f) * 32767.0f);
        out[2 * i + 1] = (int16_t)(clampf(right, -1.0f, 1.0f) * 32767.0f);
    }
}

static void SDLCALL fill(void *userdata, Uint8 *stream, int bytes)
{
    Audio *audio = userdata;
    mix(audio, (int16_t *)(void *)stream, bytes / (int)(2 * sizeof(int16_t)));
}

bool audio_init(Audio *audio)
{
    memset(audio, 0, sizeof *audio);

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "no sound: %s\n", SDL_GetError());
        return false;
    }

    SDL_AudioSpec wanted;
    SDL_AudioSpec got;
    SDL_zero(wanted);
    wanted.freq = SYNTH_RATE;
    wanted.format = AUDIO_S16SYS;
    wanted.channels = 2;
    wanted.samples = BUFFER_SAMPLES;
    wanted.callback = fill;
    wanted.userdata = audio;
    audio->device = SDL_OpenAudioDevice(NULL, 0, &wanted, &got, 0);
    if (audio->device == 0) {
        fprintf(stderr, "no sound: %s\n", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return false;
    }
    audio->rate = got.freq;
    rng_seed(&audio->dither, 0x5eed0u);

    for (int id = 0; id < SOUND_COUNT; id++) {
        if (!synth_render((SoundId)id, &audio->bank[id])) {
            fprintf(stderr, "no sound: out of memory\n");
            audio_shutdown(audio);
            return false;
        }
    }
    SDL_PauseAudioDevice(audio->device, 0);
    return true;
}

void audio_shutdown(Audio *audio)
{
    if (audio->device != 0) {
        SDL_CloseAudioDevice(audio->device);   /* stops the mixer thread first */
        audio->device = 0;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
    for (int id = 0; id < SOUND_COUNT; id++) {
        sample_free(&audio->bank[id]);
    }
    memset(audio->voices, 0, sizeof audio->voices);
}

/* The voice to use: a free one, else the one that has played the longest. */
static Voice *pick_voice(Audio *audio)
{
    for (int v = 0; v < AUDIO_MAX_VOICES; v++) {
        if (audio->voices[v].sample == NULL) {
            return &audio->voices[v];
        }
    }
    Voice *taken = &audio->voices[audio->next_voice];
    audio->next_voice = (audio->next_voice + 1) % AUDIO_MAX_VOICES;
    return taken;
}

void audio_play(Audio *audio, const SoundEvent *event)
{
    if (audio->device == 0 || audio->muted || (int)event->sound < 0 ||
        (int)event->sound >= SOUND_COUNT) {
        return;
    }
    /* Equal-power panning: the sound keeps its loudness as it moves. */
    const float angle = (clampf(event->pan, -1.0f, 1.0f) + 1.0f) * 0.78539816f;
    const Voice voice = {
        .sample = &audio->bank[event->sound],
        .position = 0.0f,
        .step = event->pitch * (float)SYNTH_RATE / (float)audio->rate,
        .left = event->gain * cosf(angle),
        .right = event->gain * sinf(angle)
    };

    SDL_LockAudioDevice(audio->device);
    *pick_voice(audio) = voice;
    SDL_UnlockAudioDevice(audio->device);
}

void audio_toggle_mute(Audio *audio)
{
    audio->muted = !audio->muted;
    if (audio->muted && audio->device != 0) {
        SDL_LockAudioDevice(audio->device);
        memset(audio->voices, 0, sizeof audio->voices);
        SDL_UnlockAudioDevice(audio->device);
    }
}
