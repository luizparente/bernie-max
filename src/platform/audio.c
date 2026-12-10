#include "platform/audio.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "core/mathutil.h"

/* Mixed sounds are scaled down so several together do not clip. */
#define MASTER_VOLUME 0.7f

/* The soundtrack sits well under the effects. */
#define MUSIC_VOLUME 0.50f

/* How long the soundtrack takes to fade in from silence once it has been rendered (the user's choice, 0.1 s: longer was disliked). */
#define MUSIC_FADE_IN_SECONDS 0.1f

/* How long a soundtrack takes to give way to another: the one asked for comes in at once (MUSIC_FADE_IN_SECONDS), the one
 * before fades out under it (the user wanted the cave music to start immediately, not to wait out a slow crossfade). */
#define MUSIC_FADE_OUT_SECONDS 0.3f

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

/* The next frame of the soundtracks: the one wanted comes in quickly and the others fade out; silent until one is rendered. */
static void music_frame(Audio *audio, float *left, float *right)
{
    *left = 0.0f;
    *right = 0.0f;
    const float fade_out = 1.0f / (MUSIC_FADE_OUT_SECONDS * (float)audio->rate);
    const float fade_in = 1.0f / (MUSIC_FADE_IN_SECONDS * (float)audio->rate);
    for (int t = 0; t < MUSIC_TRACK_COUNT; t++) {
        if (!audio->track_ready[t]) {
            continue;
        }
        const bool wanted = (int)audio->music_wanted == t;
        audio->track_gain[t] = approachf(audio->track_gain[t], wanted ? 1.0f : 0.0f, wanted ? fade_in : fade_out);
        if (audio->track_gain[t] <= 0.0f) {
            audio->track_position[t] = 0;       /* silent: the next time it begins at the top */
            continue;
        }
        const int16_t *frame = &audio->tracks[t].data[2 * audio->track_position[t]];
        const float level = audio->track_gain[t] * MUSIC_VOLUME / 32768.0f;
        *left += (float)frame[0] * level;
        *right += (float)frame[1] * level;
        if (++audio->track_position[t] >= audio->tracks[t].frames) {
            audio->track_position[t] = 0;       /* the seam: straight back to the start */
        }
    }
}

/* How long a loop takes to glide to a new gain, pan or pitch, in seconds. */
#define LOOP_GLIDE_SECONDS 0.04f

/* The next frame of every loop: glide to the targets, then read and wrap. */
static void loops_frame(Audio *audio, float *left, float *right)
{
    const float rate = 1.0f / (LOOP_GLIDE_SECONDS * (float)audio->rate);
    for (int v = 0; v < AUDIO_MAX_LOOPS; v++) {
        LoopVoice *loop = &audio->loops[v];
        if (loop->sample == NULL ||
            (loop->gain <= 0.0f && loop->gain_target <= 0.0f)) {
            continue;
        }
        loop->gain = approachf(loop->gain, loop->gain_target, rate);
        loop->pan = approachf(loop->pan, loop->pan_target, rate * 2.0f);
        loop->step = approachf(loop->step, loop->step_target, rate * 0.5f);

        const int length = loop->sample->length;
        const int at = (int)loop->position % length;
        const int next = at + 1 < length ? at + 1 : 0;     /* the seam is seamless */
        const float frac = loop->position - floorf(loop->position);
        const float value = ((float)loop->sample->data[at] * (1.0f - frac) +
                             (float)loop->sample->data[next] * frac) / 32768.0f;
        const float angle = (clampf(loop->pan, -1.0f, 1.0f) + 1.0f) * 0.78539816f;
        *left += value * loop->gain * cosf(angle);
        *right += value * loop->gain * sinf(angle);
        loop->position += loop->step;
        if (loop->position >= (float)length) {
            loop->position -= (float)length;
        }
    }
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
        loops_frame(audio, &left, &right);
        float music_left;
        float music_right;
        music_frame(audio, &music_left, &music_right);
        left = left * MASTER_VOLUME + music_left + dither(audio);
        right = right * MASTER_VOLUME + music_right + dither(audio);
        out[2 * i] = (int16_t)(clampf(left, -1.0f, 1.0f) * 32767.0f);
        out[2 * i + 1] = (int16_t)(clampf(right, -1.0f, 1.0f) * 32767.0f);
    }
}

static void SDLCALL fill(void *userdata, Uint8 *stream, int bytes)
{
    Audio *audio = userdata;
    mix(audio, (int16_t *)(void *)stream, bytes / (int)(2 * sizeof(int16_t)));
}

/* The track to render next: the one asked for if it has not been done, else the first that has not. */
static int next_track(Audio *audio, const bool done[])
{
    SDL_LockAudioDevice(audio->device);
    int next = (int)audio->music_wanted;
    SDL_UnlockAudioDevice(audio->device);
    for (int t = 0; done[next]; t++) {
        next = t;
    }
    return next;
}

/* Renders the soundtracks away from the game and the audio thread, the one wanted first and then the rest, handing each
 * to the mixer as it is done. A failure just leaves the game without that music. */
static int render_music(void *userdata)
{
    Audio *audio = userdata;
    int failed = 0;
    bool done[MUSIC_TRACK_COUNT] = { false };
    for (int round = 0; round < MUSIC_TRACK_COUNT; round++) {
        const int t = next_track(audio, done);
        done[t] = true;
        Music music;
        if (!music_track_render((MusicTrack)t, &music)) {
            fprintf(stderr, "no music: out of memory\n");
            failed++;
            continue;
        }
        SDL_LockAudioDevice(audio->device);
        audio->tracks[t] = music;
        audio->track_position[t] = 0;
        audio->track_ready[t] = true;
        SDL_UnlockAudioDevice(audio->device);
    }
    return failed;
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
    if (audio->music_thread != NULL) {
        SDL_WaitThread(audio->music_thread, NULL);      /* it may still be rendering */
        audio->music_thread = NULL;
    }
    if (audio->device != 0) {
        SDL_CloseAudioDevice(audio->device);   /* stops the mixer thread first */
        audio->device = 0;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
    for (int id = 0; id < SOUND_COUNT; id++) {
        sample_free(&audio->bank[id]);
    }
    for (int t = 0; t < MUSIC_TRACK_COUNT; t++) {
        music_free(&audio->tracks[t]);
        audio->track_ready[t] = false;
    }
    memset(audio->voices, 0, sizeof audio->voices);
    memset(audio->loops, 0, sizeof audio->loops);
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
    if (audio->device == 0 || (int)event->sound < 0 ||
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

void audio_set_music(Audio *audio, MusicTrack track)
{
    if (audio->device == 0 || (int)track < 0 || (int)track >= MUSIC_TRACK_COUNT) {
        return;
    }
    SDL_LockAudioDevice(audio->device);
    audio->music_wanted = track;
    SDL_UnlockAudioDevice(audio->device);
    if (!audio->music_started) {
        /* The first request starts the rendering, so that the track the game opens with is the first one made. */
        audio->music_started = true;
        audio->music_thread = SDL_CreateThread(render_music, "music", audio);
        if (audio->music_thread == NULL) {
            fprintf(stderr, "no music: %s\n", SDL_GetError());
        }
    }
}

void audio_set_loop(Audio *audio, const SoundLoop *loop)
{
    if (audio->device == 0 || (int)loop->sound < 0 ||
        (int)loop->sound >= SOUND_COUNT || !synth_is_loop(loop->sound)) {
        return;
    }
    const Sample *sample = &audio->bank[loop->sound];
    const float step = loop->pitch * (float)SYNTH_RATE / (float)audio->rate;

    SDL_LockAudioDevice(audio->device);
    LoopVoice *slot = NULL;
    for (int v = 0; v < AUDIO_MAX_LOOPS && slot == NULL; v++) {
        if (audio->loops[v].sample == sample) {
            slot = &audio->loops[v];
        }
    }
    for (int v = 0; v < AUDIO_MAX_LOOPS && slot == NULL; v++) {
        if (audio->loops[v].sample == NULL) {
            slot = &audio->loops[v];
            slot->sample = sample;
        }
    }
    if (slot != NULL) {
        if (slot->gain <= 0.0f && loop->gain > 0.0f) {
            /* Beginning to sound: from the top, and already in place. */
            slot->position = 0.0f;
            slot->pan = loop->pan;
            slot->step = step;
        }
        slot->gain_target = clampf(loop->gain, 0.0f, 1.0f);
        slot->pan_target = loop->pan;
        slot->step_target = step;
    }
    SDL_UnlockAudioDevice(audio->device);
}

void audio_silence_loops(Audio *audio)
{
    if (audio->device == 0) {
        return;
    }
    SDL_LockAudioDevice(audio->device);
    for (int v = 0; v < AUDIO_MAX_LOOPS; v++) {
        audio->loops[v].gain_target = 0.0f;
    }
    SDL_UnlockAudioDevice(audio->device);
}
