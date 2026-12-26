/*
 * track_switches.c: the sequence commands that switch something on or off for
 * a track's voice: echo, noise, pitch modulation, drum kit, slur, roll.
 *
 * Music and effects each have a mask. What the DSP gets is the music's, less
 * the voices effects have taken, and the effects'.
 */
#include "driver.h"

enum {
    NOISE_FREQUENCY = 0x1F, OTHER_FLAGS = 0xE0,
    FIRST_OF_A_PAIR = 0x50          /* the lower voice of either pair of effect voices */
};

/* Voices the music plays on: all that no effect has. */
static u8 music_voices(void)
{
    return (u8)~rd8(zEffectVoices);
}

/* One of a pair of masks, the music's first, by the track that asks. */
static u16 mask_of(u8 track, u16 masks)
{
    return track < FIRST_EFFECT_TRACK ? masks : (u16)(masks + 1);
}

/*
 * @routine SPC:1A15 EchoOn
 * WHAT IT DOES: Sequence command $D4: gives a track echo.
 * HOW: Its voice goes into its mask; falls into UpdateEcho.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void EchoOn(u8 track)
{
    set_bits(mask_of(track, zMusicEcho), rd8(zVoiceBit));
    UpdateEcho();
}

/*
 * @routine SPC:1A21 UpdateEcho
 * WHAT IT DOES: Works out which voices have echo.
 * HOW: The music's on its own voices, and the effects'.
 * WAITS: no.
 * Entry: nothing. Exit: X kept, zEchoOn.
 */
void UpdateEcho(void)
{
    u8 voices = music_voices();

    voices &= rd8(zMusicEcho);
    voices |= rd8(zEffectEcho);
    wr8(zEchoOn, voices);
}

/*
 * @routine SPC:1A2C EchoOff
 * WHAT IT DOES: Sequence command $D5: takes a track's echo away.
 * HOW: Its voice leaves its mask; then UpdateEcho.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void EchoOff(u8 track)
{
    clear_bits(mask_of(track, zMusicEcho), rd8(zVoiceBit));
    UpdateEcho();
}

/*
 * @routine SPC:1A3C NoiseOn
 * WHAT IT DOES: Sequence command $D0: makes a track play noise instead of its sample.
 * HOW: Its voice goes into its mask; falls into UpdateNoise.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void NoiseOn(u8 track)
{
    set_bits(mask_of(track, zMusicNoise), rd8(zVoiceBit));
    UpdateNoise();
}

/*
 * @routine SPC:1A48 UpdateNoise
 * WHAT IT DOES: Works out which voices play noise, and how high it is.
 * HOW: The DSP has one noise frequency: the effects' while one of them plays noise, else
 * the song's. Voice 0 is dropped from the effects' mask, which none of them can be.
 * WAITS: no.
 * Entry: nothing. Exit: X kept, zNoiseOn, zDspFlags.
 */
void UpdateNoise(void)
{
    u8 flags, voices;

    copy8(zTemp, zEffectNoise);
    clear_bits(zTemp, 1);
    flags = rd8(zDspFlags) & OTHER_FLAGS;
    if (rd8(zEffectNoise) != 0)
        flags |= rd8(zEffectNoiseClock);
    else
        flags |= rd8(zMusicNoiseClock);
    wr8(zDspFlags, flags);
    voices = music_voices();
    voices &= rd8(zMusicNoise);
    voices |= rd8(zTemp);
    wr8(zNoiseOn, voices);
}

/*
 * @routine SPC:1A68 NoiseOff
 * WHAT IT DOES: Sequence command $D1: makes a track play its sample again.
 * HOW: Its voice leaves its mask; then UpdateNoise.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void NoiseOff(u8 track)
{
    clear_bits(mask_of(track, zMusicNoise), rd8(zVoiceBit));
    UpdateNoise();
}

/*
 * @routine SPC:1A78 SetNoiseFrequency
 * WHAT IT DOES: Sequence command $CF: sets how high the noise is.
 * HOW: One frequency for the song and one for the effects; then UpdateNoise. A byte over
 * 31 is added to the frequency there is, so that it can be moved up or down.
 * WAITS: no.
 * Entry: X the track, A the frequency, 0 to 31, or 32 up a change; also in zParam. Exit:
 * X kept.
 */
void SetNoiseFrequency(u8 track, u8 param)
{
    u16 clock = mask_of(track, zMusicNoiseClock);
    u8 frequency = param & NOISE_FREQUENCY;

    if (frequency != rd8(zParam))
        frequency = (u8)(frequency + rd8(clock)) & NOISE_FREQUENCY;
    wr8(clock, frequency);
    UpdateNoise();
}

/*
 * @routine SPC:1A98 PitchModOn
 * WHAT IT DOES: Sequence command $D2: lets the voice below a track bend its pitch.
 * HOW: Its voice goes into its mask; falls into UpdatePitchMod. Effects can have it on
 * voices 5 and 7 alone: the voice below 4 or 6 is not of their pair.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void PitchModOn(u8 track)
{
    if (track < FIRST_EFFECT_TRACK)
        set_bits(zMusicPitchMod, rd8(zVoiceBit));
    else if ((rd8(zVoiceBit) & FIRST_OF_A_PAIR) == 0)
        set_bits(zEffectPitchMod, rd8(zVoiceBit));
    UpdatePitchMod();
}

/*
 * @routine SPC:1AAA UpdatePitchMod
 * WHAT IT DOES: Works out which voices have pitch modulation.
 * HOW: The music's on its own voices, and the effects'.
 * WAITS: no.
 * Entry: nothing. Exit: X kept, zPitchModOn.
 */
void UpdatePitchMod(void)
{
    u8 voices = music_voices();

    voices &= rd8(zMusicPitchMod);
    voices |= rd8(zEffectPitchMod);
    wr8(zPitchModOn, voices);
}

/*
 * @routine SPC:1AB5 PitchModOff
 * WHAT IT DOES: Sequence command $D3: ends a track's pitch modulation.
 * HOW: Its voice leaves its mask; then UpdatePitchMod.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void PitchModOff(u8 track)
{
    clear_bits(mask_of(track, zMusicPitchMod), rd8(zVoiceBit));
    UpdatePitchMod();
}

/*
 * @routine SPC:1AC5 PercussionOn
 * WHAT IT DOES: Sequence command $FB: makes a track play the song's drum kit: each note
 * is another drum.
 * HOW: The voice goes into zPercussion, which StepTrack looks at.
 * WAITS: no.
 * Entry: zVoiceBit the voice. Exit: A, X and Y kept.
 */
void PercussionOn(void)
{
    set_bits(zPercussion, rd8(zVoiceBit));
}

/*
 * @routine SPC:1AC9 PercussionOff
 * WHAT IT DOES: Sequence command $FC: makes a track play notes again.
 * HOW: The voice leaves zPercussion. The last drum's instrument stays.
 * WAITS: no.
 * Entry: zVoiceBit the voice. Exit: X kept.
 */
void PercussionOff(void)
{
    clear_bits(zPercussion, rd8(zVoiceBit));
}

/*
 * @routine SPC:1B72 SlurOn
 * WHAT IT DOES: Sequence command $E4: starts a slur: the notes run into each other and
 * only the first is struck.
 * HOW: The voice goes into the slur mask, its first note not yet had.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void SlurOn(u8 track)
{
    u8 voice = rd8(zVoiceBit);

    set_bits(mask_of(track, zMusicSlur), voice);
    clear_bits(mask_of(track, zMusicSlurred), voice);
}

/*
 * @routine SPC:1B86 EndSlurAndRoll
 * WHAT IT DOES: Ends a slur and a roll. FindNextNote does this when it sees one of
 * sequence commands $E4 to $E7 or an instrument change ahead, so that the last note is
 * let go.
 * HOW: The voice leaves both masks.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void EndSlurAndRoll(u8 track)
{
    u8 voice = rd8(zVoiceBit);

    clear_bits(mask_of(track, zMusicSlur), voice);
    clear_bits(mask_of(track, zMusicRoll), voice);
}

/*
 * @routine SPC:1B9A RollOn
 * WHAT IT DOES: Sequence command $E6: starts a roll: every note is struck while the one
 * before still sounds.
 * HOW: The voice goes into the roll mask.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void RollOn(u8 track)
{
    set_bits(mask_of(track, zMusicRoll), rd8(zVoiceBit));
}
