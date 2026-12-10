/*
 * music_kit.[ch] - What every soundtrack is built from: a looping mix bus, tones, a reverb and a mastering stage.
 */
#include "sound/music_kit.h"

#include <math.h>
#include <stdlib.h>

#include "core/rng.h"
#include "sound/dsp.h"

#define RATE ((float)KIT_RATE)

bool mix_init(Mix *mix, int loop)
{
    mix->loop = loop;
    mix->l = calloc((size_t)loop, sizeof *mix->l);
    mix->r = calloc((size_t)loop, sizeof *mix->r);
    mix->send = calloc((size_t)loop, sizeof *mix->send);
    if (mix->l == NULL || mix->r == NULL || mix->send == NULL) {
        mix_free(mix);
        return false;
    }
    return true;
}

void mix_free(Mix *mix)
{
    free(mix->l);
    free(mix->r);
    free(mix->send);
    *mix = (Mix){ NULL, NULL, NULL, 0 };
}

int mix_wrap(const Mix *mix, long position)
{
    long m = position % mix->loop;
    if (m < 0) {
        m += mix->loop;
    }
    return (int)m;
}

int mix_next(const Mix *mix, int at)
{
    return at + 1 == mix->loop ? 0 : at + 1;
}

bool kit_tone_alloc(Tone *tone, int length)
{
    tone->data = calloc((size_t)length, sizeof *tone->data);
    if (tone->data == NULL) {
        tone->length = 0;
        return false;
    }
    tone->length = length;
    return true;
}

void mix_place(Mix *mix, long start, const Tone *tone, float gain, float pan, float send)
{
    if (tone == NULL || tone->data == NULL) {
        return;
    }
    float gl;
    float gr;
    dsp_pan(pan, &gl, &gr);
    int at = mix_wrap(mix, start);
    for (int i = 0; i < tone->length; i++) {
        const float v = tone->data[i] * gain;
        mix_put(mix, at, v * gl, v * gr, send);
        at = mix_next(mix, at);
    }
}

Rotor rotor_make(float freq)
{
    const double w = 6.283185307179586 * (double)freq / (double)KIT_RATE;
    return (Rotor){ 1.0, 0.0, cos(w), sin(w) };
}

bool kit_additive_tone(Tone *tone, float freq, float seconds, int count, const float *ratio, const float *level,
                       const float *decay, float tau)
{
    const int length = (int)(seconds * RATE);
    if (!kit_tone_alloc(tone, length)) {
        return false;
    }
    for (int p = 0; p < count; p++) {
        const float f = freq * ratio[p];
        if (f > 0.45f * RATE) {
            continue;                       /* would alias */
        }
        const float tau_p = tau * decay[p];
        const float step = expf(-1.0f / (tau_p * RATE));
        const int n = (int)fminf((float)length, tau_p * RATE * 9.2f);
        Rotor rotor = rotor_make(f);
        float env = level[p];
        for (int i = 0; i < n; i++) {
            tone->data[i] += env * rotor_next(&rotor);
            env *= step;
        }
    }
    const int attack = (int)(0.001f * RATE);
    for (int i = 0; i < attack && i < length; i++) {
        tone->data[i] *= (float)i / (float)attack;
    }
    const int taper = (int)(0.25f * RATE);
    for (int j = 0; j < taper && j < length; j++) {
        tone->data[length - 1 - j] *= dsp_smooth((float)j / (float)taper);
    }
    return true;
}

void kit_add_click(Tone *tone, float level, float seconds, uint32_t seed)
{
    Rng rng;
    rng_seed(&rng, seed);
    const int n = (int)(seconds * RATE);
    for (int i = 0; i < n && i < tone->length; i++) {
        const float fade = 1.0f - (float)i / (float)n;
        tone->data[i] += level * rng_float(&rng, -1.0f, 1.0f) * fade * fade;
    }
}

bool kit_noise_tone(Tone *tone, float seconds, float low_hz, float high_hz, float attack, float tau, uint32_t seed)
{
    const int length = (int)(seconds * RATE);
    if (!kit_tone_alloc(tone, length)) {
        return false;
    }
    Rng rng;
    rng_seed(&rng, seed);
    Biquad high[2];
    Biquad low[2];
    for (int i = 0; i < 2; i++) {
        biquad_highpass(&high[i], low_hz, 0.707f, RATE);
        biquad_lowpass(&low[i], high_hz, 0.707f, RATE);
    }
    const float decay = expf(-1.0f / (tau * RATE));
    float env = 1.0f;
    for (int i = 0; i < length; i++) {
        float x = rng_float(&rng, -1.0f, 1.0f);
        x = biquad_run(&low[1], biquad_run(&low[0], biquad_run(&high[1], biquad_run(&high[0], x))));
        const float t = (float)i / RATE;
        const float rise = attack > 0.0f ? dsp_smooth(t / attack) : 1.0f;
        if (t >= attack) {
            env *= decay;
        }
        tone->data[i] = x * rise * env;
    }
    const int taper = (int)(0.05f * RATE);
    for (int j = 0; j < taper && j < length; j++) {
        tone->data[length - 1 - j] *= dsp_smooth((float)j / (float)taper);
    }
    return true;
}

bool kit_drum_tone(Tone *tone, float f_start, float f_end, float pitch_tau, float seconds, float tau, float click)
{
    const int length = (int)(seconds * RATE);
    if (!kit_tone_alloc(tone, length)) {
        return false;
    }
    float phase = 0.0f;
    for (int i = 0; i < length; i++) {
        const float t = (float)i / RATE;
        const float freq = f_end + (f_start - f_end) * expf(-t / pitch_tau);
        phase += DSP_TAU * freq / RATE;
        tone->data[i] = sinf(phase) * expf(-t / tau);
    }
    kit_add_click(tone, click, 0.006f, 0xd7a3u);
    const int attack = (int)(0.001f * RATE);
    for (int i = 0; i < attack && i < length; i++) {
        tone->data[i] *= (float)i / (float)attack;
    }
    const int taper = (int)(0.02f * RATE);
    for (int j = 0; j < taper && j < length; j++) {
        tone->data[length - 1 - j] *= dsp_smooth((float)j / (float)taper);
    }
    return true;
}

bool kit_guitar_tone(Tone *tone, float root_hz, float seconds, float drive, float cutoff_hz, float tau)
{
    const int length = (int)(seconds * RATE);
    if (!kit_tone_alloc(tone, length)) {
        return false;
    }
    /* Root, fifth (a tempered 2^(7/12)) and octave, two strings' worth of each, a few cents apart. */
    static const float ratio[6] = { 0.9985f, 1.0015f, 1.4983f * 0.9988f, 1.4983f * 1.0012f, 1.9970f, 2.0030f };
    static const float weight[6] = { 1.0f, 1.0f, 0.8f, 0.8f, 0.55f, 0.55f };
    float phase[6] = { 0.0f, 0.17f, 0.33f, 0.5f, 0.66f, 0.83f };
    Biquad low[2];
    biquad_lowpass(&low[0], cutoff_hz, 0.707f, RATE);
    biquad_lowpass(&low[1], cutoff_hz, 0.707f, RATE);
    const float decay = expf(-1.0f / (tau * RATE));
    float env = 1.0f;
    float before = 0.0f;                    /* the clipper is lopsided, which leaves a standing offset: a blocker takes it off */
    float blocked = 0.0f;
    for (int i = 0; i < length; i++) {
        float x = 0.0f;
        for (int k = 0; k < 6; k++) {
            x += weight[k] * dsp_saw(&phase[k], root_hz * ratio[k], RATE);
        }
        x = tanhf(drive * x * 0.25f);
        blocked = x - before + 0.998f * blocked;
        before = x;
        tone->data[i] = biquad_run(&low[1], biquad_run(&low[0], blocked)) * env;
        env *= decay;
    }
    const int attack = (int)(0.001f * RATE);
    for (int i = 0; i < attack && i < length; i++) {
        tone->data[i] *= (float)i / (float)attack;
    }
    const int taper = (int)(0.02f * RATE);
    for (int j = 0; j < taper && j < length; j++) {
        tone->data[length - 1 - j] *= dsp_smooth((float)j / (float)taper);
    }
    return true;
}

void mix_remove_dc(Mix *mix)
{
    double left = 0.0;
    double right = 0.0;
    for (int i = 0; i < mix->loop; i++) {
        left += (double)mix->l[i];
        right += (double)mix->r[i];
    }
    const float off_left = (float)(left / (double)mix->loop);
    const float off_right = (float)(right / (double)mix->loop);
    for (int i = 0; i < mix->loop; i++) {
        mix->l[i] -= off_left;
        mix->r[i] -= off_right;
    }
}

void mix_pad_note(Mix *mix, long start, int midi, float gain, float bright, float send, int span, int fade_half)
{
    const float freq = dsp_midi_hz((float)midi);
    const int total = span + 2 * fade_half;
    const float a = dsp_onepole_coeff(520.0f + 1500.0f * bright, RATE);
    float phase_l = 0.31f;
    float phase_c = 0.0f;
    float phase_r = 0.67f;
    float l1 = 0.0f, l2 = 0.0f, r1 = 0.0f, r2 = 0.0f;
    int at = mix_wrap(mix, start - fade_half);

    for (int i = 0; i < total; i++) {
        const float rise = dsp_smooth((float)i / (float)(2 * fade_half));
        const float fall = i > span
            ? dsp_smooth(1.0f - (float)(i - span) / (float)(2 * fade_half))
            : 1.0f;
        const float env = rise * fall * gain;
        const float c = 0.6f * dsp_saw(&phase_c, freq, RATE);
        l1 += a * (dsp_saw(&phase_l, freq * 0.9955f, RATE) + c - l1);
        l2 += a * (l1 - l2);
        r1 += a * (dsp_saw(&phase_r, freq * 1.0045f, RATE) + c - r1);
        r2 += a * (r1 - r2);
        mix_put(mix, at, l2 * env, r2 * env, send);
        at = mix_next(mix, at);
    }
}

/*
 * Reverb: eight parallel comb filters into four allpasses on each side (Schroeder/Moorer, as in Freeverb), fed from
 * the mono send after a pre-delay and returned high-passed so the room never rumbles. Run twice around the loop, the
 * second pass kept.
 */
#define COMBS 8
#define ALLPASSES 4
#define MAX_COMB 2600     /* the longest comb: (1617 + 23) * 1.5, with room to spare */
#define MAX_ALLPASS 600

typedef struct Reverb {
    float comb[2][COMBS][MAX_COMB];
    float allpass[2][ALLPASSES][MAX_ALLPASS];
    int comb_len[2][COMBS];
    int allpass_len[2][ALLPASSES];
    int comb_at[2][COMBS];
    int allpass_at[2][ALLPASSES];
    float damp_state[2][COMBS];
} Reverb;

void mix_reverb(Mix *mix, const ReverbSpec *room, float wet_gain)
{
    static const int comb_tuning[COMBS] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
    static const int allpass_tuning[ALLPASSES] = { 556, 441, 341, 225 };
    const float feedback = room->feedback;
    const float damp = room->damp;
    const int pre_delay = (int)(room->pre_delay * RATE);
    const float input_gain = room->input_gain;

    Reverb *reverb = calloc(1, sizeof *reverb);
    if (reverb == NULL) {
        return;
    }
    for (int c = 0; c < 2; c++) {
        for (int k = 0; k < COMBS; k++) {
            reverb->comb_len[c][k] = (int)((float)(comb_tuning[k] + 23 * c) * room->room_scale);
        }
        for (int k = 0; k < ALLPASSES; k++) {
            reverb->allpass_len[c][k] = allpass_tuning[k] + 23 * c;
        }
    }
    const float hp = dsp_onepole_coeff(room->highpass_hz, RATE);
    float hp_low[2] = { 0.0f, 0.0f };

    for (int pass = 0; pass < 2; pass++) {
        for (int n = 0; n < mix->loop; n++) {
            const int from = mix_wrap(mix, (long)n - pre_delay);
            const float input = mix->send[from] * input_gain;
            float wet[2];
            for (int c = 0; c < 2; c++) {
                float sum = 0.0f;
                for (int k = 0; k < COMBS; k++) {
                    float *line = reverb->comb[c][k];
                    int *at = &reverb->comb_at[c][k];
                    const float out = line[*at];
                    reverb->damp_state[c][k] = out * (1.0f - damp) + reverb->damp_state[c][k] * damp;
                    line[*at] = input + reverb->damp_state[c][k] * feedback;
                    if (++*at >= reverb->comb_len[c][k]) {
                        *at = 0;
                    }
                    sum += out;
                }
                for (int k = 0; k < ALLPASSES; k++) {
                    float *line = reverb->allpass[c][k];
                    int *at = &reverb->allpass_at[c][k];
                    const float buffered = line[*at];
                    line[*at] = sum + buffered * 0.5f;
                    sum = buffered - sum;
                    if (++*at >= reverb->allpass_len[c][k]) {
                        *at = 0;
                    }
                }
                hp_low[c] += hp * (sum - hp_low[c]);
                wet[c] = sum - hp_low[c];
            }
            if (pass == 1) {
                mix->l[n] += wet[0] * wet_gain;
                mix->r[n] += wet[1] * wet_gain;
            }
        }
    }
    free(reverb);
}

/* Passes everything below the knee untouched and eases the rest toward 1. */
static float soft_limit(float x)
{
    const float knee = 0.72f;
    const float a = fabsf(x);
    if (a <= knee) {
        return x;
    }
    const float y = knee + (1.0f - knee) * tanhf((a - knee) / (1.0f - knee));
    return x < 0.0f ? -y : y;
}

/*
 * Levels the mix to `target_rms`, lifts the air above 5.5 kHz (a shelf), then a gentle, linked compressor (2:1 above
 * the threshold, 12 ms attack, 300 ms release) glues the plucks to the pad, then the limiter. The compressor's
 * envelope runs twice round so it is continuous across the loop's seam as well.
 */
void mix_master(Mix *mix, const MasterSpec *spec, int16_t *out)
{
    const int loop = mix->loop;
    double sum = 0.0;
    for (int n = 0; n < loop; n++) {
        sum += (double)mix->l[n] * (double)mix->l[n] + (double)mix->r[n] * (double)mix->r[n];
    }
    const float rms = (float)sqrt(sum / (2.0 * (double)loop));
    const float scale = rms > 1e-9f ? spec->target_rms / rms : 0.0f;

    const float threshold = spec->threshold;
    const float ratio = 2.0f;
    const float attack = expf(-1.0f / (0.012f * RATE));
    const float release = expf(-1.0f / (0.300f * RATE));
    float env = 0.0f;
    Biquad air[2];
    biquad_highshelf(&air[0], 5500.0f, spec->air_db, RATE);
    biquad_highshelf(&air[1], 5500.0f, spec->air_db, RATE);

    for (int pass = 0; pass < 2; pass++) {
        for (int n = 0; n < loop; n++) {
            const float l = biquad_run(&air[0], mix->l[n] * scale);
            const float r = biquad_run(&air[1], mix->r[n] * scale);
            const float level = fmaxf(fabsf(l), fabsf(r));
            env = level > env ? level + attack * (env - level)
                              : level + release * (env - level);
            if (pass == 1) {
                const float gain = env > threshold
                    ? (threshold + (env - threshold) / ratio) / env
                    : 1.0f;
                out[2 * n] = (int16_t)lrintf(soft_limit(l * gain) * 32767.0f);
                out[2 * n + 1] = (int16_t)lrintf(soft_limit(r * gain) * 32767.0f);
            }
        }
    }
}
