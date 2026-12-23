/*
 * music_finale_band.[ch] - The ending's instruments (see music_finale_band.h).
 */
#include "sound/music_finale_band.h"

#include <stdlib.h>

#include "sound/dsp.h"

static const Tone *note(Band *band, BandVoice voice, int midi)
{
    static const struct {
        float ratio[4], level[4], decay[4], seconds, tau;
    } k_voice[] = {
        [BAND_CELESTA] = { { 1.0f, 2.0f, 3.0f, 5.0f }, { 1.0f, 0.28f, 0.1f, 0.06f }, { 1.0f, 0.6f, 0.4f, 0.2f }, 1.6f, 0.6f },
        [BAND_BELL] = { { 1.0f, 2.76f, 5.4f, 8.93f }, { 1.0f, 0.4f, 0.16f, 0.06f }, { 1.0f, 0.55f, 0.32f, 0.2f }, 2.4f, 1.1f },
        [BAND_HARP] = { { 1.0f, 2.0f, 3.0f, 4.0f }, { 1.0f, 0.6f, 0.34f, 0.2f }, { 1.0f, 0.7f, 0.5f, 0.34f }, 1.1f, 0.4f },
        [BAND_BASS] = { { 1.0f, 2.0f, 3.0f, 4.0f }, { 1.0f, 0.5f, 0.2f, 0.08f }, { 1.0f, 0.7f, 0.5f, 0.35f }, 1.2f, 0.6f },
    };
    Tone *const k_shelf[] = { [BAND_CELESTA] = band->celesta, [BAND_BELL] = band->bell, [BAND_HARP] = band->harp, [BAND_BASS] = band->bass };
    Tone *slot = &k_shelf[voice][midi];
    if (slot->data == NULL) {
        band->failed |= !kit_additive_tone(slot, dsp_midi_hz((float)midi), k_voice[voice].seconds, 4, k_voice[voice].ratio, k_voice[voice].level, k_voice[voice].decay, k_voice[voice].tau);
    }
    return slot;
}

void band_play(Mix *mix, Band *band, BandVoice voice, long at, int midi, float gain, float pan, float send)
{
    mix_place(mix, at, note(band, voice, midi), gain, pan, send);
}

static void band_free(Band *band)
{
    for (int i = 0; i < 128; i++) {
        free(band->celesta[i].data);
        free(band->bell[i].data);
        free(band->harp[i].data);
        free(band->bass[i].data);
    }
    free(band->timpani.data);
    free(band->heart.data);
    free(band->brush.data);
    free(band->shake.data);
}

bool band_render(Music *out, int frames, void (*arrange)(Mix *mix, Band *band), const BandRoom *room)
{
    out->data = NULL;
    out->frames = 0;
    Mix mix = { NULL, NULL, NULL, 0 };
    Band *band = calloc(1, sizeof *band);
    int16_t *data = malloc((size_t)frames * 2 * sizeof *data);
    bool ok = band != NULL && data != NULL && mix_init(&mix, frames);
    if (ok) {
        band->failed |= !kit_drum_tone(&band->timpani, 118.0f, 73.4f, 0.03f, 0.9f, 0.3f, 0.12f);
        band->failed |= !kit_drum_tone(&band->heart, 74.0f, 46.0f, 0.02f, 0.4f, 0.12f, 0.02f);
        band->failed |= !kit_noise_tone(&band->brush, 0.22f, 1800.0f, 7000.0f, 0.0f, 0.05f, 0x51a1u);
        band->failed |= !kit_noise_tone(&band->shake, 0.16f, 5200.0f, 12000.0f, 0.008f, 0.035f, 0x5be1u);
        arrange(&mix, band);
        ok = !band->failed;
    }
    if (ok) {
        mix_remove_dc(&mix);
        mix_reverb(&mix, &room->reverb, room->wet);
        mix_master(&mix, &room->master, data);
    }
    mix_free(&mix);
    if (band != NULL) {
        band_free(band);
        free(band);
    }
    if (!ok) {
        free(data);
        return false;
    }
    out->data = data;
    out->frames = frames;
    return true;
}
