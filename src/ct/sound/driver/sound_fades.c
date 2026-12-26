/*
 * sound_fades.c: the volumes, and the tempo and pitch ratios the S-CPU sets,
 * at once or as a fade.
 *
 * Each is a word in 1/256 with a step and a time. The two bytes of a command
 * are the time and the target; time 0 sets the target at once. There are three
 * volumes, one for each layer of voices: music, upper effects, lower effects.
 */
#include "driver.h"

enum { LAYER_MUSIC = 0, LAYER_UPPER = 2, LAYER_LOWER = 4, ALL_BUT_VOICE_7 = 0x7F };

/*
 * @routine SPC:0E11 SetAllVolumes
 * WHAT IT DOES: Command $80: sets or fades the volume of the music and of both pairs of
 * effect voices together.
 * HOW: The three commands that follow, one after the other.
 * WAITS: no.
 * Entry: zParam1 the time, zParam2 the volume. Exit: nothing kept.
 */
void SetAllVolumes(void)
{
    SetMusicVolume();
    SetUpperVolume();
    SetLowerVolume();
}

/*
 * @routine SPC:0E1A SetMusicVolume
 * WHAT IT DOES: Command $81: sets or fades the volume of the music.
 * HOW: Marks the voices and goes to SetLayerVolume. The mark leaves voice 7 out, an
 * original slip: a volume set at once reaches that voice only with its next change.
 * WAITS: no.
 * Entry: zParam1 the time, zParam2 the volume. Exit: nothing kept.
 */
void SetMusicVolume(void)
{
    set_bits(zVolumeChanged, ALL_BUT_VOICE_7);
    SetLayerVolume(LAYER_MUSIC);
}

/*
 * @routine SPC:0E22 SetUpperVolume
 * WHAT IT DOES: Command $82: sets or fades the volume of the upper pair of effect
 * voices, 6 and 7.
 * HOW: Marks them and goes to SetLayerVolume.
 * WAITS: no.
 * Entry: zParam1 the time, zParam2 the volume. Exit: nothing kept.
 */
void SetUpperVolume(void)
{
    set_bits(zVolumeChanged, UPPER_VOICES);
    SetLayerVolume(LAYER_UPPER);
}

/*
 * @routine SPC:0E2A SetLowerVolume
 * WHAT IT DOES: Command $83: sets or fades the volume of the lower pair of effect
 * voices, 4 and 5.
 * HOW: Marks them and falls into SetLayerVolume.
 * WAITS: no.
 * Entry: zParam1 the time, zParam2 the volume. Exit: nothing kept.
 */
void SetLowerVolume(void)
{
    set_bits(zVolumeChanged, LOWER_VOICES);
    SetLayerVolume(LAYER_LOWER);
}

/* A layer's volume is set, and any fade of it ends. */
static void set_volume_now(u8 layer, u8 volume)
{
    wr8(vLayerFadeTime + layer, 0);
    wr8(vLayerVolume + layer, 0);
    wr16(vLayerVolumeStep + layer, 0);
    wr8(vLayerVolume + 1 + layer, volume);
}

/*
 * @routine SPC:0E2F SetLayerVolume
 * WHAT IT DOES: Sets one of the three volumes, or starts its fade.
 * HOW: With time 0, or when the volume is there already, at once; else FadeStep gives
 * the step. StepSoundFades does the rest.
 * WAITS: no.
 * Entry: X 0 the music, 2 the upper effects, 4 the lower; zParam1 the time, zParam2 the
 * volume. Exit: nothing kept.
 */
void SetLayerVolume(u8 layer)
{
    u8 target = rd8(zParam2);
    u8 ticks = rd8(zParam1);
    u8 now;

    if (ticks == 0) {
        set_volume_now(layer, target);
        return;
    }
    wr8(vLayerFadeTime + layer, ticks);
    now = rd8(vLayerVolume + 1 + layer);
    if (target == now) {
        set_volume_now(layer, target);
        return;
    }
    wr16(vLayerVolumeStep + layer, FadeStep((u8)(target - now), target > now));
    wr8(vLayerVolume + layer, 0);
}

/*
 * @routine SPC:0E5F FadeStep
 * WHAT IT DOES: Works out what a fade has to add each tick to cover its way in its time.
 * Every fade of the driver uses it.
 * HOW: The distance divided by zParam1, eight bits before and eight behind the point,
 * negated for a way down.
 * WAITS: no.
 * Entry: A the distance as a subtraction leaves it, C set when the way is up; zParam1
 * the time, not 0. Exit: YA the step, also in zMath.
 */
u16 FadeStep(u8 distance, bool up)
{
    u8 ticks;
    Division d;

    if (!up)
        distance = (u8)-distance;
    ticks = rd8(zParam1);
    d = divide(distance, ticks);
    wr8(zMath + 1, d.quotient);
    d = divide(word(0, d.remainder), ticks);
    wr8(zMath, d.quotient);
    if (!up)
        negate16(zMath);
    return rd16(zMath);
}

/* A ratio is set, and any fade of it ends. */
static void set_ratio_now(u16 ratio, u16 step, u16 time, u8 target)
{
    wr8(time, 0);
    wr8(ratio + 1, target);
    wr8(ratio, 0);
    wr8(step + 1, 0);
    wr8(step, 0);
}

/* Sets one of the two ratios or fades it. They count from $80 round to $7F,
   so that a fade passes through 0, the ratio that changes nothing. */
static void set_or_fade_ratio(u16 ratio, u16 step, u16 time)
{
    u8 target = rd8(zParam2);
    u8 ticks = rd8(zParam1);
    u8 now, goal = target ^ 0x80;

    if (ticks == 0) {
        set_ratio_now(ratio, step, time, target);
        return;
    }
    wr8(time, ticks);
    copy8(zParam, ratio + 1);
    flip_bits(zParam, 0x80);
    now = rd8(zParam);
    if (goal == now) {
        set_ratio_now(ratio, step, time, target);
        return;
    }
    wr16(step, FadeStep((u8)(goal - now), goal > now));
    wr8(ratio, 0);
}

/*
 * @routine SPC:0E7F SetTempoAndPitchScale
 * WHAT IT DOES: Command $85: speeds the music up or slows it down with its pitch, as a
 * record player would.
 * HOW: SetPitchScale, then falls into SetTempoScale.
 * WAITS: no.
 * Entry: zParam1 the time, zParam2 the ratio. Exit: nothing kept.
 */
void SetTempoAndPitchScale(void)
{
    SetPitchScale();
    SetTempoScale();
}

/*
 * @routine SPC:0E82 SetTempoScale
 * WHAT IT DOES: Command $86: speeds the music up or slows it down, at once or bit by
 * bit.
 * HOW: As SetLayerVolume, but the way is measured with the top bit turned round, from
 * $80 (half) through 0 (as written) to $7F (nearly double).
 * WAITS: no.
 * Entry: zParam1 the time, zParam2 the ratio. Exit: nothing kept.
 */
void SetTempoScale(void)
{
    set_or_fade_ratio(zTempoScale, zTempoScaleStep, zTempoScaleFadeTime);
}

/*
 * @routine SPC:0EAA SetPitchScale
 * WHAT IT DOES: Command $87: raises or lowers the pitch of all the music, at once or bit
 * by bit.
 * HOW: As SetTempoScale; every pitch is worked out again.
 * WAITS: no.
 * Entry: zParam1 the time, zParam2 the ratio. Exit: nothing kept.
 */
void SetPitchScale(void)
{
    set_or_fade_ratio(zPitchScale, zPitchScaleStep, zPitchScaleFadeTime);
    wr8(zPitchChanged, ALL);
}

/*
 * @routine SPC:0ED6 SetEffectPitch
 * WHAT IT DOES: Command $89: raises the pitch of the effect on the upper pair of voices,
 * for a sound that follows something in the game.
 * HOW: A ratio that WriteVoicePitch uses, 0 for as written, $80 for double. The voices
 * are marked when it is another one than before.
 * WAITS: no.
 * Entry: zParam1 the ratio. Exit: nothing kept.
 */
void SetEffectPitch(void)
{
    u8 ratio = rd8(zParam1);
    u8 before = rd8(zEffectPitchScale);
    u8 voices;

    wr8(zEffectPitchScale, ratio);
    if (ratio == before)
        return;
    voices = UPPER_VOICES & rd8(zEffectVoices);
    set_bits(zPitchChanged, voices);
}

/* One step of a layer's fade. True when it has just reached 0. */
static bool step_layer(u8 layer)
{
    u8 left = rd8(vLayerFadeTime + layer);
    u8 volume;
    bool moved;

    if (left == 0)
        return false;
    left--;
    wr8(vLayerFadeTime + layer, left);
    volume = step_level(vLayerVolume + layer, vLayerVolumeStep + layer, &moved);
    if (moved) {
        if (layer == LAYER_MUSIC)
            set_bits(zVolumeChanged, rd8(zMusicVoices));
        else
            set_bits(zVolumeChanged, layer == LAYER_UPPER ? UPPER_VOICES : LOWER_VOICES);
    }
    return volume == 0 && left == 0;
}

/*
 * @routine SPC:1492 StepSoundFades
 * WHAT IT DOES: One step of every fade the S-CPU has started.
 * HOW: Each with time left adds its step, and marks its voices when the high byte
 * changes. A layer whose fade has ended at 0 is stopped: the music by StopMusic, but so
 * that a song kept aside stays kept, the effects by StopUpperEffects and
 * StopLowerEffects. The tempo ratio needs no mark.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept.
 */
void StepSoundFades(void)
{
    u16 level;
    bool moved;

    if (step_layer(LAYER_MUSIC)) {
        u16 songs = rd16(zSavedSong);

        StopMusic();
        wr16(zSavedSong, songs);
    }
    if (step_layer(LAYER_UPPER))
        StopUpperEffects();
    if (step_layer(LAYER_LOWER))
        StopLowerEffects();

    if (rd8(zTempoScaleFadeTime) != 0) {
        (void)decrease(zTempoScaleFadeTime);
        level = rd16(zTempoScaleStep);
        level += rd16(zTempoScale);
        wr16(zTempoScale, level);
    }
    if (rd8(zPitchScaleFadeTime) != 0) {
        (void)decrease(zPitchScaleFadeTime);
        level = rd16(zPitchScaleStep);
        level += rd16(zPitchScale);
        moved = high_byte(level) != rd8(zPitchScale + 1);
        wr16(zPitchScale, level);
        if (moved)
            set_bits(zPitchChanged, rd8(zMusicVoices));
    }
}
