/*
 * pitch.c: from a semitone number to the pitch a voice's DSP registers get.
 */
#include "driver.h"

enum { OCTAVE_AS_TABLED = 4, FIRST_UPPER_EFFECT_TRACK = 0x1C };

/*
 * @routine SPC:06BD WorkOutPitch
 * WHAT IT DOES: Works out the DSP pitch of a note for the track's instrument.
 * HOW: The note over 12 is octave and semitone. The semitone's frequency is multiplied
 * by the instrument's 16-bit fraction, its high byte moved by the track's detune. A
 * fraction below one half stands for one and that much: the frequency itself is added.
 * The result is doubled or halved until it is in the note's octave, octave 4 being the
 * table's. The test for a negative octave never holds: 255 over 12 is 21.
 * WAITS: no.
 * Entry: A the note, X the track, also in zTrack. Exit: zMath the pitch, X kept.
 */
void WorkOutPitch(u8 track, u8 note)
{
    Division d = divide(note, 12);
    u8 semitone, high, tuning, fine, octave, low, at;
    u16 pitch;

    track = rd8(zTrack);
    wr8(zTemp2, d.quotient);
    semitone = (u8)(d.remainder * 2);
    copy8(zMath2, NoteFrequencies + semitone);
    high = rd8(NoteFrequencies + 1 + semitone);
    wr8(zMath2 + 1, high);

    tuning = rd8(vTuning + track);
    tuning += rd8(vDetune + track);
    wr8(zTemp, tuning);
    wr16(zMath, (u16)(tuning * high));
    low = rd8(zMath2);
    pitch = scale(low, rd8(zTemp));
    pitch += rd16(zMath);
    wr16(zMath, pitch);
    fine = rd8(vTuning + 1 + track);
    if (fine != 0) {
        pitch = scale(high_byte(pitch), fine);
        pitch += rd16(zMath);
    } else {
        pitch = word(rd8(zMath), high_byte(pitch));
    }
    if (!(rd8(zTemp) & 0x80))
        pitch += rd16(zMath2);
    wr16(zMath, pitch);

    at = OCTAVE_AS_TABLED;
    octave = rd8(zTemp2);
    if (octave != 0 && !(octave & 0x80)) {
        if (rd8(zTemp2) > OCTAVE_AS_TABLED) {
            do {
                double16(zMath);
                at++;
            } while (rd8(zTemp2) != at);
            return;
        }
        if (rd8(zTemp2) == OCTAVE_AS_TABLED)
            return;
    }
    do {
        halve16(zMath);
        at--;
    } while (rd8(zTemp2) != at);
}

/* A pitch times one of the S-CPU's ratios, which is at the address given and
   has been read once. */
static u16 part_of(u16 pitch, u8 by, u16 ratio)
{
    u8 low;
    u16 part;

    wr16(zTemp + 4, (u16)(by * high_byte(pitch)));
    by = rd8(ratio);
    low = rd8(zTemp + 2);
    part = scale(by, low);
    part += rd16(zTemp + 4);
    return part;
}

/* The pitch and twice a part of it. */
static u16 raise_by(u16 part)
{
    u16 pitch;

    wr8(zTemp + 6, (u8)(part << 1));
    pitch = word(rd8(zTemp + 6), high_byte((u16)(part << 1)));
    pitch += rd16(zTemp + 2);
    return pitch;
}

/*
 * @routine SPC:0A78 WriteVoicePitch
 * WHAT IT DOES: Writes a voice's pitch to the DSP: the note's, with its vibrato and the
 * S-CPU's pitch ratio, one for the music and one for the upper pair of effect voices.
 * HOW: The music's ratio below $80 adds twice its part of the pitch, $80 and up takes
 * the pitch down to that part. The effects' ratio only adds: $80 doubles the pitch. 0
 * leaves either alone; the lower pair of effect voices has none.
 * WAITS: no.
 * Entry: X the track; zTemp + 1 the voice's DSP_PITCH register. Exit: X kept.
 */
void WriteVoicePitch(u8 track)
{
    u16 sum = rd8(vPitch + track);
    u8 ratio = 0;
    u8 high, dsp_register;
    u16 pitch;

    sum += rd8(vVibratoPitch + track);
    wr8(zTemp + 2, low_byte(sum));
    high = rd8(vPitch + 1 + track);
    high += rd8(vVibratoPitch + 1 + track);
    high += high_byte(sum);
    wr8(zTemp + 3, high);
    pitch = word(low_byte(sum), high);

    if (track < FIRST_EFFECT_TRACK) {
        ratio = rd8(zPitchScale + 1);
        pitch = part_of(pitch, ratio, zPitchScale + 1);
        if (!(rd8(zPitchScale + 1) & 0x80))
            pitch = raise_by(pitch);
    } else {
        if (track >= FIRST_UPPER_EFFECT_TRACK)
            ratio = rd8(zEffectPitchScale);
        if (ratio != 0)
            pitch = raise_by(part_of(pitch, ratio, zEffectPitchScale));
        else
            pitch = rd16(zTemp + 2);
    }

    wr8(zTemp, track);
    dsp_register = rd8(zTemp + 1);
    WriteDsp(dsp_register, low_byte(pitch));
    WriteDsp(dsp_register + 1, high_byte(pitch));
    (void)rd8(zTemp);
}
