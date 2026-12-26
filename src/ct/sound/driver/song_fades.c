/*
 * song_fades.c: what a song sets for itself as a whole: tempo, volume and the
 * echo, at once or as fades that run in music ticks.
 */
#include "driver.h"

enum {
    ECHO_TAPS = 8,
    TEMPO_MADE_UP = 20              /* parts of 256 added to a tempo */
};

/* Adds a fade's step to its word. */
static void add_step(u16 level, u16 step)
{
    u16 sum = rd16(step);

    sum += rd16(level);
    wr16(level, sum);
}

/*
 * @routine SPC:04C7 StepSongFades
 * WHAT IT DOES: One music tick of the song's fades: tempo, echo volume, echo feedback,
 * echo filter.
 * HOW: Each with ticks left adds its step. The filter's eight taps share one count.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept.
 */
void StepSongFades(void)
{
    if (rd8(zTempoFadeTime) != 0) {
        (void)decrease(zTempoFadeTime);
        add_step(zTempo, zTempoStep);
    }
    if (rd8(zEchoVolumeFadeTime) != 0) {
        (void)decrease(zEchoVolumeFadeTime);
        add_step(zEchoVolume, zEchoVolumeStep);
    }
    if (rd8(zEchoFeedbackFadeTime) != 0) {
        (void)decrease(zEchoFeedbackFadeTime);
        add_step(zEchoFeedback, zEchoFeedbackStep);
    }
    if (rd8(zEchoFilterFadeTime) != 0) {
        (void)decrease(zEchoFilterFadeTime);
        for (u8 tap = 2 * ECHO_TAPS; tap != 0; tap -= 2) {
            u16 low = rd8(zEchoFilter - 2 + tap);
            u8 high;

            low += rd8(vEchoFilterStep - 2 + tap);
            wr8(zEchoFilter - 2 + tap, low_byte(low));
            high = rd8(zEchoFilter - 1 + tap);
            high += rd8(vEchoFilterStep - 1 + tap);
            wr8(zEchoFilter - 1 + tap, high + high_byte(low));
        }
    }
}

/* A tempo as this driver counts it: the byte in zParam and 20/256 more. */
static u8 made_up_tempo(u8 param)
{
    u8 more = scale(param, TEMPO_MADE_UP);

    return more + rd8(zParam);
}

/*
 * @routine SPC:1722 SetTempo
 * WHAT IT DOES: Sequence command $F0: sets the song's tempo.
 * HOW: The tempo and 20/256 of it more, which makes up for a timer that ticks every 5.25
 * ms where the tempos were written for 4.875. Past $ED the sum wraps to a very slow one.
 * A fade under way ends.
 * WAITS: no.
 * Entry: A the tempo, also in zParam. Exit: X kept.
 */
void SetTempo(u8 param)
{
    wr8(zTempo + 1, made_up_tempo(param));
    wr8(zTempo, 0);
    wr8(zTempoFadeTime, 0);
}

/*
 * @routine SPC:1732 FadeTempo
 * WHAT IT DOES: Sequence command $F1: fades the tempo to a new one.
 * HOW: FadeStep's step over the ticks given, to the tempo SetTempo would make. With 0
 * ticks SetTempo; when it is already the tempo, the fade is dropped.
 * WAITS: no.
 * Entry: X the track, A the ticks. Exit: X kept.
 */
void FadeTempo(u8 track, u8 param)
{
    u8 target = read_fade(track, zTempoFadeTime, param);
    u8 now;
    u16 step;

    if (rd8(zParam1) == 0) {
        SetTempo(target);
        return;
    }
    target = made_up_tempo(target);
    now = rd8(zTempo + 1);
    if (target == now) {
        wr8(zTempoFadeTime, 0);
        return;
    }
    step = FadeStep((u8)(target - now), target > now);
    (void)rd8(zTrack);
    wr16(zTempoStep, step);
}

/*
 * @routine SPC:1751 SetSongVolume
 * WHAT IT DOES: Sequence command $F4: sets the volume of the whole song.
 * HOW: WriteVoice scales the music voices by it; all of them are marked. It takes the
 * place of the volume the song was started with.
 * WAITS: no.
 * Entry: A the volume. Exit: X kept.
 */
void SetSongVolume(u8 param)
{
    wr8(zSongVolume, param);
    set_bits(zVolumeChanged, rd8(zMusicVoices));
}

/* Signed values are compared with the top bit turned round, for which the
   one in memory is turned round and back. */
static u8 distance_from(u16 level, u8 target, bool *up)
{
    u8 goal = target ^ 0x80;
    u8 now;

    flip_bits(level, 0x80);
    now = rd8(level);
    flip_bits(level, 0x80);
    *up = goal >= now;
    return (u8)(goal - now);
}

/*
 * @routine SPC:1791 SetEchoVolume
 * WHAT IT DOES: Sequence command $F2: sets the volume of the echo.
 * HOW: The byte as the DSP takes it, signed. A fade under way ends.
 * WAITS: no.
 * Entry: A the volume. Exit: X kept.
 */
void SetEchoVolume(u8 param)
{
    wr8(zEchoVolume + 1, param);
    wr8(zEchoVolume, 0);
    wr8(zEchoVolumeFadeTime, 0);
}

/*
 * @routine SPC:179A FadeEchoVolume
 * WHAT IT DOES: Sequence command $F3: fades the echo's volume to a new one.
 * HOW: As FadeTempo, on signed values.
 * WAITS: no.
 * Entry: X the track, A the ticks. Exit: X kept.
 */
void FadeEchoVolume(u8 track, u8 param)
{
    u8 target = read_fade(track, zEchoVolumeFadeTime, param);
    u8 distance;
    u16 step;
    bool up;

    if (rd8(zParam1) == 0) {
        SetEchoVolume(target);
        return;
    }
    distance = distance_from(zEchoVolume + 1, target, &up);
    if (distance == 0) {
        wr8(zEchoVolumeFadeTime, 0);
        return;
    }
    step = FadeStep(distance, up);
    (void)rd8(zTrack);
    wr16(zEchoVolumeStep, step);
}

/*
 * @routine SPC:1805 FadeEchoFeedback
 * WHAT IT DOES: Sequence command $F7: sets how much of the echo comes back into it, at
 * once or as a fade.
 * HOW: 0 ticks sets it. The value goes to the DSP as it is, signed.
 * WAITS: no.
 * Entry: X the track, A the ticks. Exit: X kept.
 */
void FadeEchoFeedback(u8 track, u8 param)
{
    u8 target = read_fade(track, zEchoFeedbackFadeTime, param);
    u8 distance;
    u16 step;
    bool up;

    if (rd8(zParam1) == 0) {
        wr8(zEchoFeedback + 1, target);
        return;
    }
    distance = distance_from(zEchoFeedback + 1, target, &up);
    step = FadeStep(distance, up);
    (void)rd8(zTrack);
    wr16(zEchoFeedbackStep, step);
}

/*
 * @routine SPC:1826 FadeEchoFilter
 * WHAT IT DOES: Sequence command $F8: chooses one of the four echo filters, at once or
 * as a fade from the one before.
 * HOW: EchoFilters holds eight taps each. 0 ticks sets the taps' high bytes; else each
 * tap gets its own step, with its fraction cleared.
 * WAITS: no.
 * Entry: X the track, A the ticks. Exit: X kept.
 */
void FadeEchoFilter(u8 track, u8 param)
{
    u8 filter = read_fade(track, zEchoFilterFadeTime, param) & 3;
    u8 at = (u8)((filter + 1) * ECHO_TAPS);
    u8 tap = 2 * ECHO_TAPS;

    if (rd8(zParam1) == 0) {
        for (; tap != 0; tap -= 2, at--)
            copy8(zEchoFilter - 1 + tap, EchoFilters - 1 + at);
    } else {
        for (; tap != 0; tap -= 2, at--) {
            u8 goal, now;
            u16 step;

            wr8(zEchoFilter - 2 + tap, 0);
            wr8(zTemp, rd8(zEchoFilter - 1 + tap) ^ 0x80);
            goal = rd8(EchoFilters - 1 + at) ^ 0x80;
            now = rd8(zTemp);
            step = FadeStep((u8)(goal - now), goal >= now);
            wr16(vEchoFilterStep - 2 + tap, step);
        }
    }
    (void)rd8(zTrack);
}

/*
 * @routine SPC:1CF6 SetSongMark
 * WHAT IT DOES: Sequence command $F9: tells the game that the song has reached a place.
 * HOW: Four bits, which MainLoop shows the S-CPU in the low half of port 2.
 * WAITS: no.
 * Entry: A the mark, 0 to 15. Exit: X and Y kept.
 */
void SetSongMark(u8 param)
{
    wr8(zSongMark, param & 0x0F);
}
