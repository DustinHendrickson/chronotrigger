/*
 * effects.c: game effects, which take voices 6 and 7 or 4 and 5 from the
 * music. The two pairs play at the same time.
 */
#include "driver.h"

enum {
    VOICE_3_BIT = 0x08,
    EFFECT_VOLUME = 0x46, EFFECT_OCTAVE = 6 * 12, EFFECT_INSTRUMENT = 2
};

/*
 * @routine SPC:0D45 PlayUpperEffect
 * WHAT IT DOES: Command $18: plays a game effect on voices 6 and 7, in place of the one
 * that played there.
 * HOW: Answers in port 0, then goes to StartEffect with track 15 and the pair's mask.
 * WAITS: no.
 * Entry: X the command; zParam1 the effect, zParam2 its pan. Exit: nothing kept.
 */
void PlayUpperEffect(u8 command)
{
    wr8(PORT0, command);
    wr8(zVoiceBit, LAST_TRACK_BIT);
    wr8(zParam2 + 1, UPPER_VOICES);
    StartEffect(LAST_TRACK);
}

/*
 * @routine SPC:0D51 PlayLowerEffect
 * WHAT IT DOES: Command $19: plays a game effect on voices 4 and 5, in place of the one
 * that played there.
 * HOW: Answers in port 0, then falls into StartEffect with track 13 and the pair's mask.
 * WAITS: no.
 * Entry: X the command; zParam1 the effect, zParam2 its pan. Exit: nothing kept.
 */
void PlayLowerEffect(u8 command)
{
    wr8(PORT0, command);
    wr8(zVoiceBit, LOWER_TRACK_BIT);
    wr8(zParam2 + 1, LOWER_VOICES);
    StartEffect(LOWER_TRACK);
}

/*
 * @routine SPC:0D5B StartEffect
 * WHAT IT DOES: Starts an effect on one of the two pairs of voices.
 * HOW: The effect's two track addresses are at EffectTracks. The second goes to the
 * pair's upper voice, the first to the next one down, or to the upper when there is no
 * second: an address in page 0 leaves its track out, its skip stepping the table index
 * back through a DEC Y that hides in the operand of a MOV. Each track starts with volume
 * $46, the pan given, octave 6, instrument 2, no fades and a wait of two ticks. Then the
 * voices of the effect before it and of this one are keyed off and lose what was held or
 * marked, the old effect's tracks are stopped, and the voices are the effect's: the
 * music's echo, noise and pitch modulation on them go off.
 * WAITS: no.
 * Entry: X the pair's upper track, zVoiceBit its voice, zParam2 + 1 the pair; zParam1
 * the effect, zParam2 its pan. Exit: nothing kept. Ignored while paused.
 */
void StartEffect(u8 track)
{
    u8 voices;
    int at;

    if (rd8(zSoundFlags) & SOUND_PAUSED)
        return;
    copy8(zPointer, zParam1);
    wr8(zPointer + 1, 0);
    double16(zPointer);
    double16(zPointer);
    wr16(zPointer, (u16)(EffectTracks + rd16(zPointer)));

    wr8(zTemp2, 0);
    for (at = 3; at > 0; at -= 2) {
        u8 part = rd8((u16)(rd16(zPointer) + at));

        if (part == 0)
            continue;
        wr8(zTrackPos + 1 + track, part);
        part = rd8((u16)(rd16(zPointer) + at - 1));
        wr8(zTrackPos + track, part);
        set_bits(zTemp2, rd8(zVoiceBit));
        ResetTrack(track);
        (void)increase(zTrackWait + track);
        wr8(vVolume + 1 + track, EFFECT_VOLUME);
        copy8(vPan + 1 + track, zParam2);
        wr8(vOctave + track, EFFECT_OCTAVE);
        wr8(vVolumeFadeTime + track, 0);
        wr8(vPanFadeTime + track, 0);
        wr8(zTemp, (u8)(at - 1));
        SetInstrument(track, EFFECT_INSTRUMENT);
        at = rd8(zTemp) + 1;
        track -= 2;
        (void)shift_down(zVoiceBit);
    }

    voices = rd8(zEffectVoices);
    voices &= rd8(zParam2 + 1);
    voices |= rd8(zTemp2);
    clear_bits(zKeyOn, voices);
    clear_bits(zEffectHold, voices);
    clear_bits(zEffectSlur, voices);
    clear_bits(zEffectRoll, voices);
    clear_bits(zVolumeChanged, voices);
    clear_bits(zPitchChanged, voices);
    set_bits(zKeyOff, voices);
    clear_bits(zEffectStarted, voices);

    wr8(zParam, voices);
    track = LAST_TRACK;
    wr8(zVoiceBit, LAST_TRACK_BIT);
    do {
        if (shift_up(zParam) & 0x80)
            StopTrack(track);
        track -= 2;
        (void)shift_down(zVoiceBit);
    } while (!(rd8(zVoiceBit) & VOICE_3_BIT));

    voices = rd8(zTemp2);
    set_bits(zEffectVoices, voices);
    clear_bits(zEchoOn, voices);
    clear_bits(zPitchModOn, voices);
    clear_bits(zNoiseOn, voices);
    clear_bits(zMusicStarted, voices);
}
