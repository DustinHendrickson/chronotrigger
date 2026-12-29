/*
 * synth.c: the voices and their mix (synth.h). A voice reads its sample at a
 * place between two values by the engine's curve, which has the soft top the
 * samples were made for. It does so three times in each frame, so that a high
 * note is heard with all that is in its sample. It starts at a sample's second
 * value, as the original did. It goes into
 * the mix and, if it is routed there, into the echo. That puts it down for as
 * many frames later as the echo is long. What a frame has waiting passes a
 * filter of eight taps, is heard at a volume of its own and goes in again.
 */
#include "sound/synth.h"

#include <math.h>
#include <string.h>

#include "nshvc/nshvc.h"
#include "sound/loudness.h"
#include "system/state.h"

typedef enum Stage { SILENT, RISING, FALLING, SUSTAINED, LET_GO } Stage;

typedef struct SynthVoice {
    SynthSample sample;
    u32 at;                     /* the place in the sample, and how far on to the next value */
    float between;
    bool looped;                /* it has been round: what lies before the loop is its end */
    float ahead;                /* how far it is past the start of the last four values it took (held_rate) */
    float rate, next_rate;
    u32 rate_after;             /* frames until the next rate takes the place of this one; 0: there is none */
    float volume[2];
    SynthEnvelope envelope;
    float level;                /* the envelope's now */
    Stage stage;
    bool noise, echo, bent;
} SynthVoice;

enum { AROUND = NSHVC_SOUND_CURVE, AROUND_BEFORE = NSHVC_SOUND_CURVE_BEFORE };
enum { ECHO_LONGEST = 15 * 512, ECHO_ROOM = ECHO_LONGEST + 1, ECHO_TAPPED = 8 };
#define LET_GO_STEP (1.0f / 256.0f)     /* 8 ms, for a note and for all of it */
#define HOLD_STEP LET_GO_STEP

static SynthVoice voices[SYNTH_VOICES];
STATE_LINKS(voices, sample.values);
static bool group_sounds[SYNTH_GROUPS];         /* a voice of it may still sound */
static float main_volume;
static bool held;
static float open;                              /* 1, or on the way to 0 when it is held and back */

static float loud[2];                           /* the song and the effects, on the way to what the player wants */

typedef struct Noise {
    u32 bits;                                   /* 15 that feed on themselves */
    float step, due;
    float past[2 * AROUND];                     /* its values, twice over, the oldest from `newest` on */
    u32 newest;
} Noise;
static Noise noises[SYNTH_GROUPS];

static float echo_line[ECHO_ROOM][SYNTH_FINE][2];       /* what is to be heard, a ring from echo_at on */
static u32 echo_frames, echo_at;
static float echo_heard[ECHO_TAPPED][SYNTH_FINE][2];    /* the line's last eight frames, from echo_newest back */
static unsigned echo_newest;
static float echo_taps[ECHO_TAPPED], echo_volume, echo_feedback;

/* How many frames lie between two steps of an envelope or of the noise, by rate; 0 for never. */
static const u16 rate_frames[32] = {
    0, 2048, 1536, 1280, 1024, 768, 640, 512, 384, 320, 256, 192, 160, 128, 96, 80,
    64, 48, 40, 32, 24, 20, 16, 12, 10, 8, 6, 5, 4, 3, 2, 1
};

/* A fall takes a 256th of the level at each step of its rate. */
static float fall_at(unsigned rate)
{
    return rate_frames[rate] == 0 ? 0.0f : 1.0f / (256.0f * rate_frames[rate]);
}

SynthEnvelope synth_envelope_of(u8 attack, u8 decay, u8 sustain_level, u8 sustain_rate)
{
    enum { FASTEST_ATTACK = 15 };
    SynthEnvelope envelope;

    envelope.rise = attack == FASTEST_ATTACK ? 0.5f : 1.0f / (64.0f * rate_frames[attack * 2 + 1]);
    envelope.fall = fall_at(decay * 2u + 16);
    envelope.sustain = (float)(sustain_level + 1) / 8.0f;
    envelope.held_fall = fall_at(sustain_rate);
    return envelope;
}

static u32 next_noise_bits(u32 bits)
{
    return bits >> 1 | ((bits ^ bits >> 1) & 1) << 14;
}

/* Each group's noise starts at another place of the long row that all of them go round, and none at its beginning: the
   first values there only grow smaller, and a short effect would be over before there is much to hear. The original
   had one noise that never stopped, so that an effect came upon it anywhere. */
static void start_noises(void)
{
    enum { APART = 61 };
    u32 bits = 0x4000;

    for (unsigned group = 0; group < SYNTH_GROUPS; group++) {
        for (unsigned i = 0; i < APART; i++) {
            bits = next_noise_bits(bits);
        }
        noises[group] = (Noise){ .bits = bits };
    }
}

void synth_reset(void)
{
    memset(voices, 0, sizeof voices);
    memset(group_sounds, 0, sizeof group_sounds);
    main_volume = 0.0f;
    held = false;
    open = 1.0f;
    loud[0] = loudness_of(LOUD_MUSIC);
    loud[1] = loudness_of(LOUD_EFFECTS);
    start_noises();
    echo_volume = 0.0f;
    echo_feedback = 0.0f;
    memset(echo_taps, 0, sizeof echo_taps);
    memset(echo_line, 0, sizeof echo_line);
    memset(echo_heard, 0, sizeof echo_heard);
    echo_at = 0;
    synth_echo_length(0);
}

/* The voices of a group, from the first to before the last. */
static unsigned first_voice(unsigned group)
{
    return group == 0 ? 0 : SYNTH_SONG_VOICES + (group - 1) * SYNTH_EFFECT_VOICES;
}

static unsigned group_of(unsigned v)
{
    return v < SYNTH_SONG_VOICES ? 0 : 1 + (v - SYNTH_SONG_VOICES) / SYNTH_EFFECT_VOICES;
}

/* The next rate becomes the present one, if there is one. */
static void take_next_rate(SynthVoice *voice)
{
    if (voice->rate_after != 0) {
        voice->rate_after = 0;
        voice->rate = voice->next_rate;
    }
}

void synth_key_on(unsigned v, SynthSample sample)
{
    SynthVoice *voice = &voices[v];

    voice->sample = sample;
    voice->at = sample.length > 1 ? 1 : 0;
    voice->between = 0.0f;
    voice->looped = false;
    voice->ahead = 0.0f;
    take_next_rate(voice);
    voice->level = 0.0f;
    voice->stage = sample.values == NULL ? SILENT : RISING;
    group_sounds[group_of(v)] = true;
}

void synth_key_off(unsigned v)
{
    if (voices[v].stage != SILENT) {
        voices[v].stage = LET_GO;
    }
}

void synth_envelope(unsigned v, SynthEnvelope envelope)
{
    voices[v].envelope = envelope;
}

bool synth_sounds(unsigned v)
{
    return voices[v].stage != SILENT;
}

void synth_hold(bool on)
{
    held = on;
}

void synth_shut(void)
{
    open = 0.0f;
}

void synth_rate(unsigned v, float rate, u32 after)
{
    SynthVoice *voice = &voices[v];

    take_next_rate(voice);
    if (after == 0 || voice->stage == SILENT) {
        voice->rate = rate;
    } else {
        voice->next_rate = rate;
        voice->rate_after = after;
    }
}

void synth_volume(unsigned v, float left, float right)
{
    voices[v].volume[0] = left;
    voices[v].volume[1] = right;
}

void synth_route(unsigned v, bool noise, bool echo, bool bent)
{
    voices[v].noise = noise;
    voices[v].echo = echo;
    voices[v].bent = bent;
}

void synth_main_volume(float volume)
{
    main_volume = volume;
}

void synth_noise_rate(unsigned group, u8 rate)
{
    noises[group].step = rate_frames[rate] == 0 ? 0.0f : 1.0f / rate_frames[rate];
}

void synth_echo_length(u32 frames)
{
    echo_frames = frames > ECHO_LONGEST ? ECHO_LONGEST : frames == 0 ? 1 : frames;
}

void synth_echo(float volume, float feedback, const float taps[8])
{
    echo_volume = volume;
    echo_feedback = feedback;
    memcpy(echo_taps, taps, sizeof echo_taps);
}

static float within_one(float value)
{
    return value < -1.0f ? -1.0f : value > 1.0f ? 1.0f : value;
}

/* The next value of the noise, or the same one again until its rate asks for another. */
static void next_noise(Noise *noise)
{
    noise->due += noise->step;
    if (noise->due >= 1.0f) {
        noise->due -= 1.0f;
        noise->bits = next_noise_bits(noise->bits);
    }
    noise->past[noise->newest] = noise->past[noise->newest + AROUND]
        = (float)(noise->bits >= 0x4000 ? (s32)noise->bits - 0x8000 : (s32)noise->bits) / 0x4000;
    noise->newest = (noise->newest + 1) % AROUND;
}

/* The noise in this frame. There is nothing between two of its values to find: this is a wave through them, half a
   millisecond behind. */
static void noise_now(const Noise *noise, float fine[SYNTH_FINE])
{
    for (unsigned part = 0; part < SYNTH_FINE; part++) {
        const float *weight = nshvc_sound_curve_flat((float)part / SYNTH_FINE);

        fine[part] = 0.0f;
        for (unsigned i = 0; i < AROUND; i++) {
            fine[part] += weight[i] * noise->past[noise->newest + i];
        }
    }
}

/* What a fall takes off a level in one frame. The quieter a note, the more even its fall, so that it does end. */
static float fallen(float level, float part)
{
    return level - (level + 1.0f / 16.0f) * part;
}

/* One frame of a voice's envelope. */
static void step_envelope(SynthVoice *voice)
{
    if (voice->stage == LET_GO) {
        voice->level -= LET_GO_STEP;
        if (voice->level <= 0.0f) {
            voice->level = 0.0f;
            voice->stage = SILENT;
        }
        return;
    }
    switch (voice->stage) {
    case RISING:
        voice->level += voice->envelope.rise;
        if (voice->level >= 1.0f) {
            voice->level = 1.0f;
            voice->stage = FALLING;
        }
        break;
    case FALLING:
        if (voice->level <= voice->envelope.sustain) {
            voice->stage = SUSTAINED;
        }
        voice->level = fallen(voice->level, voice->stage == FALLING ? voice->envelope.fall : voice->envelope.held_fall);
        break;
    default:
        voice->level = fallen(voice->level, voice->envelope.held_fall);
        break;
    }
    if (voice->level < 0.0f) {
        voice->level = 0.0f;
    }
}

/* Moves a voice on in its sample; one that does not loop falls silent at its end, noise or not. */
static void step_place(SynthVoice *voice, float rate)
{
    const SynthSample *sample = &voice->sample;
    u32 whole;

    voice->between += rate;
    whole = (u32)voice->between;
    voice->between -= (float)whole;
    voice->at += whole;
    if (voice->at < sample->length) {
        return;
    }
    if (sample->loop < sample->length) {
        voice->looped = true;
        voice->at = sample->loop + (voice->at - sample->length) % (sample->length - sample->loop);
    } else {
        voice->at = 0;
        voice->stage = SILENT;
    }
}

/* The rate of a voice bent by what the one below gives: as far down as to stand still, and up to twice as fast. The
   bend goes in steps, each rounded down. That is a little flat on the whole, and two voices at the same pitch drift
   apart by it, which is the sound of some effects. */
static float bent_rate(float rate, float below)
{
    const float bend_steps = 1024.0f, rate_steps = 4096.0f;
    float bend = floorf(below * bend_steps) / bend_steps;

    return rate + floorf(rate * bend * rate_steps) / rate_steps;
}

/* How far a voice goes on in this frame. Its sample came in fours, one four a frame at the most, and it could run ahead
   into the next: so a bend may take it past four values in a frame, but not for long. */
static float held_rate(SynthVoice *voice, float rate)
{
    const float four = 4.0f, most = 8.0f - 1.0f / 4096.0f;
    float from = voice->ahead >= four ? voice->ahead - four : voice->ahead;

    voice->ahead = from + rate > most ? most : from + rate;
    return voice->ahead - from;
}

/* A sample's value so far from its start as the voice comes by there: round its loop, and nothing beyond its ends. */
static float value_by(const SynthVoice *voice, s32 at)
{
    const SynthSample *sample = &voice->sample;
    s32 length = (s32)sample->length, loop = (s32)sample->loop, round = length - loop;

    if (at >= length) {
        return round > 0 ? sample->values[loop + (at - length) % round] : 0.0f;
    }
    if (voice->looped && at < loop) {
        return sample->values[length - 1 - (loop - 1 - at) % round];
    }
    return at < 0 ? 0.0f : sample->values[at];
}

/* What a voice gives so far on from its place. */
static float value_on(const SynthVoice *voice, float rate, float on)
{
    float place = voice->between + on, values[AROUND], sums[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    u32 whole = (u32)place;
    const float *weight = nshvc_sound_curve(rate, place - (float)whole);
    s32 first = (s32)(voice->at + whole) - AROUND_BEFORE;

    if (first >= (voice->looped ? (s32)voice->sample.loop : 0) && first + AROUND <= (s32)voice->sample.length) {
        for (s32 i = 0; i < AROUND; i++) {
            values[i] = voice->sample.values[first + i];
        }
    } else {
        for (s32 i = 0; i < AROUND; i++) {
            values[i] = value_by(voice, first + i);
        }
    }
    for (unsigned i = 0; i < AROUND; i += 4) {
        for (unsigned k = 0; k < 4; k++) {
            sums[k] += weight[i + k] * values[i + k];
        }
    }
    return (sums[0] + sums[1] + sums[2] + sums[3]) / 32768.0f;
}

/* One frame of a voice before its volumes. `below` is what the voice below gave at the start of this frame. */
static void step_voice(SynthVoice *voice, const float noise[SYNTH_FINE], float below, float out[SYNTH_FINE])
{
    float rate;

    if (voice->rate_after == 1) {
        take_next_rate(voice);
    } else if (voice->rate_after != 0) {
        voice->rate_after--;
    }
    step_envelope(voice);
    rate = held_rate(voice, voice->bent ? bent_rate(voice->rate, below) : voice->rate);
    for (unsigned part = 0; part < SYNTH_FINE; part++) {
        out[part] = voice->level
                    * (voice->noise ? noise[part] : value_on(voice, rate, rate * (float)part / SYNTH_FINE));
    }
    step_place(voice, rate);
}

/* One part of a frame of the echo on one side: what is heard of it. `in` is what the voices send it. The filter's taps
   are a frame apart, whatever is heard between them. */
static float step_echo(unsigned part, unsigned side, float in)
{
    float *later = &echo_line[(echo_at + echo_frames) % ECHO_ROOM][part][side];
    float heard = 0.0f;

    echo_heard[echo_newest][part][side] = echo_line[echo_at][part][side];
    echo_line[echo_at][part][side] = 0.0f;
    for (unsigned tap = 0; tap < ECHO_TAPPED; tap++) {
        heard += echo_heard[(echo_newest + 1 + tap) % ECHO_TAPPED][part][side] * echo_taps[tap];
    }
    heard = within_one(heard);
    *later = within_one(*later + in + heard * echo_feedback);     /* there is something when it was longer before */
    return heard;
}

static bool still_sounds(unsigned group)
{
    for (unsigned v = first_voice(group); v < first_voice(group + 1); v++) {
        if (voices[v].stage != SILENT) {
            return true;
        }
    }
    return false;
}

typedef float Frame[SYNTH_FINE][2];

/* One frame of a group, added to the mix and to what goes into the echo. */
static void step_group(unsigned group, Frame mix, Frame into_echo)
{
    Frame dry = { { 0.0f } }, wet = { { 0.0f } };
    float noise[SYNTH_FINE], out[SYNTH_FINE] = { 0.0f };
    float below = 0.0f;         /* of the voice before in this frame, for the one it bends */

    next_noise(&noises[group]);
    for (unsigned v = first_voice(group); v < first_voice(group + 1); v++) {
        SynthVoice *voice = &voices[v];

        if (voice->stage == SILENT) {
            below = 0.0f;
            continue;
        }
        if (voice->noise) {
            noise_now(&noises[group], noise);
        }
        step_voice(voice, noise, below, out);
        below = out[0];
        for (unsigned part = 0; part < SYNTH_FINE; part++) {
            for (unsigned side = 0; side < 2; side++) {
                float add = out[part] * voice->volume[side];

                dry[part][side] = within_one(dry[part][side] + add);
                if (voice->echo) {
                    wet[part][side] = within_one(wet[part][side] + add);
                }
            }
        }
    }
    for (unsigned part = 0; part < SYNTH_FINE; part++) {
        for (unsigned side = 0; side < 2; side++) {
            mix[part][side] += dry[part][side] * loud[group != 0];
            into_echo[part][side] += wet[part][side] * loud[group != 0];
        }
    }
}

/* One frame of the fade that holds it or lets it go on. False when all stands still. */
static bool step_hold(void)
{
    if (held) {
        open = open > HOLD_STEP ? open - HOLD_STEP : 0.0f;
        return open > 0.0f;
    }
    open = open < 1.0f ? open + HOLD_STEP : 1.0f;
    return true;
}

/* A frame nearer to how loud the player wants it, in a time that nothing clicks in. */
static void step_loudness(const float wanted[2])
{
    const float step = 1.0f / 1024.0f;

    for (unsigned part = 0; part < 2; part++) {
        float left = wanted[part] - loud[part];

        loud[part] = left > step ? loud[part] + step : left < -step ? loud[part] - step : wanted[part];
    }
}

void synth_render(float *lr, u32 frames)
{
    const float wanted[2] = { loudness_of(LOUD_MUSIC), loudness_of(LOUD_EFFECTS) };
    u16 sounding[SYNTH_GROUPS]; /* a note only starts between two calls */
    unsigned count = 0;

    for (unsigned group = 0; group < SYNTH_GROUPS; group++) {
        group_sounds[group] = group_sounds[group] && still_sounds(group);
        if (group_sounds[group]) {
            sounding[count] = (u16)group;
            count++;
        }
    }
    for (u32 frame = 0; frame < frames; frame++) {
        Frame mix = { { 0.0f } }, into_echo = { { 0.0f } };

        if (!step_hold()) {
            return;
        }
        step_loudness(wanted);
        for (unsigned i = 0; i < count; i++) {
            step_group(sounding[i], mix, into_echo);
        }
        echo_newest = (echo_newest + 1) % ECHO_TAPPED;
        for (unsigned part = 0; part < SYNTH_FINE; part++) {
            for (unsigned side = 0; side < 2; side++) {
                float out = mix[part][side] * main_volume
                            + step_echo(part, side, into_echo[part][side]) * echo_volume;

                *lr++ += out * open;
            }
        }
        echo_at = (echo_at + 1) % ECHO_ROOM;
    }
}
