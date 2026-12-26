/*
 * voices.c: what a voice sounds like between its notes: volume, pan and
 * pitch as fades, slides, vibrato, tremolo and pan loops move them.
 */
#include "driver.h"

enum { PAN_MIDDLE = 0x80 };

/* One tick of a volume or pan fade; time is its counter's address. */
static void step_fade(u16 time, u16 level, u16 step)
{
    u8 left = rd8(time);
    bool moved;

    if (left == 0)
        return;
    wr8(time, left - 1);
    (void)step_level(level, step, &moved);
    if (moved)
        set_bits(zVolumeChanged, rd8(zVoiceBit));
}

/* One tick of a pitch slide: a 24-bit step on a 16-bit pitch and its fraction. */
static void step_slide(u8 track)
{
    u8 left, low;
    u16 fraction;
    uint32_t sum;

    copy8(zTemp, vSlideStepLow + track);
    copy16(zTemp + 1, vSlideStep + track);
    if (rd16(zTemp) == 0 && rd8(zTemp + 2) == 0)
        return;
    left = rd8(vSlideTime + track) - 1;
    if (left == 0) {
        wr16(vSlideStep + track, 0);
        wr8(vSlideStepLow + track, 0);
    }
    wr8(vSlideTime + track, left);
    low = rd8(vPitch + track);
    fraction = word(rd8(vSlideFraction + track), low);
    sum = (uint32_t)fraction + rd16(zTemp);
    wr8(vSlideFraction + track, (u8)sum);
    wr8(vPitch + track, (u8)(sum >> 8));
    sum = (sum >> 16) + rd8(zTemp + 2);
    sum += rd8(vPitch + 1 + track);
    wr8(vPitch + 1 + track, (u8)sum);
    set_bits(zPitchChanged, rd8(zVoiceBit));
}

/* One tick of the pan loop, which turns round at the end of its time. */
static void step_pan_loop(u8 track)
{
    u16 level;
    u8 high, before, left;

    if (rd8(vPanLoopDepth + track) == 0)
        return;
    copy16(zTemp, vPanLoopStep + track);
    high = rd8(vPanLoopLevel + 1 + track);
    wr8(zTemp + 2, high);
    level = word(rd8(vPanLoopLevel + track), high);
    level += rd16(zTemp);
    wr8(vPanLoopLevel + track, low_byte(level));
    before = rd8(vPanLoopLevel + 1 + track);
    wr8(vPanLoopLevel + 1 + track, high_byte(level));
    if (high_byte(level) != before)
        set_bits(zVolumeChanged, rd8(zVoiceBit));
    left = rd8(vPanLoopTimer + track) - 1;
    if (left == 0) {
        negate16(zTemp);
        copy16(vPanLoopStep + track, zTemp);
        left = rd8(vPanLoopRate + track);
    }
    wr8(vPanLoopTimer + track, left);
}

/*
 * @routine SPC:07AF StepTrackFades
 * WHAT IT DOES: One tick of everything that moves in a track by itself: vibrato and
 * tremolo delays, volume and pan fades, the pitch slide, the pan loop.
 * HOW: The two delays count down with the direct page moved to page one. A fade adds its
 * step while it has ticks left, and marks the voice only when the high byte changes. The
 * slide adds 24 bits to the pitch and its fraction and clears its step when its time is
 * up. The pan loop negates its step every time its timer runs out.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void StepTrackFades(u8 track)
{
    if (rd8(vVibratoDelayLeft + track) != 0)
        (void)decrease(vVibratoDelayLeft + track);
    if (rd8(vTremoloDelayLeft + track) != 0)
        (void)decrease(vTremoloDelayLeft + track);
    step_fade(vVolumeFadeTime + track, vVolume + track, vVolumeStep + track);
    step_fade(vPanFadeTime + track, vPan + track, vPanStep + track);
    step_slide(track);
    step_pan_loop(track);
}

/* The next turn of a vibrato or tremolo: its new step and what is left of
   its growth, which sits in one nibble of vLfoGrowth with the other LFO's in the other. */
static u16 turn(u8 track, u16 step, u8 other_growth, bool high_nibble)
{
    u8 growth;

    wr16(zTemp, rd16_high_first(step));
    if (!high_nibble)
        copy8(zMath2, zMath + 1);
    growth = rd8(vLfoGrowth + track);
    wr8(zTemp + 3, growth);
    wr8(zTemp + 3, rd8(zTemp + 3) & other_growth);
    if (high_nibble)
        growth >>= 4;
    return TurnLfo(growth & 0x07);
}

/* One tick of the vibrato and what it adds to the pitch. */
static void step_vibrato(u8 track)
{
    u16 level, part;
    u8 left;

    wr16(zMath, rd16_high_first(vVibratoStepNow + track));
    level = rd16_high_first(vVibratoLevel + track);
    level += rd16(zMath);
    wr16(zMath2, level);
    wr8(vVibratoLevel + track, low_byte(level));
    if (high_byte(level) != rd8(vVibratoLevel + 1 + track)) {
        wr8(vVibratoLevel + 1 + track, high_byte(level));
        double16(zMath2);

        /* the note's range times the level, a signed fraction */
        part = rd16_high_first(vVibratoRange + track);
        wr16(zTemp, part);
        wr16(zTemp + 2, (u16)(rd8(zMath2 + 1) * high_byte(part)));
        left = rd8(zTemp);
        part = scale(left, rd8(zMath2 + 1));
        part += rd16(zTemp + 2);
        if (rd8(zMath2 + 1) & 0x80)
            part -= rd16(zTemp);
        wr16(vVibratoPitch + track, part);
        set_bits(zPitchChanged, rd8(zVoiceBit));
    }

    left = rd8(vVibratoTimer + track) - 1;
    if (left == 0) {
        u8 growth;

        wr16(vVibratoStepNow + track, turn(track, vVibratoStep + track, 0x70, false));
        growth = rd8(zTemp + 2);
        growth |= rd8(zTemp + 3);
        wr8(vLfoGrowth + track, growth);
        left = rd8(vVibratoRate + track);
    }
    wr8(vVibratoTimer + track, left);
}

/* One tick of the tremolo. */
static void step_tremolo(u8 track)
{
    u16 level;
    u8 left;

    level = rd16_high_first(vTremoloStepNow + track);
    wr16(zMath, level);
    wr8(zMath2, high_byte(level));
    level = rd16_high_first(vTremoloLevel + track);
    level += rd16(zMath);
    wr8(vTremoloLevel + track, low_byte(level));
    if (high_byte(level) != rd8(vTremoloLevel + 1 + track)) {
        wr8(vTremoloLevel + 1 + track, high_byte(level));
        set_bits(zVolumeChanged, rd8(zVoiceBit));
    }
    left = rd8(vTremoloTimer + track) - 1;
    if (left == 0) {
        u8 growth;

        wr16(vTremoloStepNow + track, turn(track, vTremoloStep + track, 0x07, true));
        growth = rd8(zTemp + 2);
        growth = (u8)(growth << 4 | growth >> 4);
        growth |= rd8(zTemp + 3);
        wr8(vLfoGrowth + track, growth);
        left = rd8(vTremoloRate + track);
    }
    wr8(vTremoloTimer + track, left);
}

/*
 * @routine SPC:0903 UpdateVoice
 * WHAT IT DOES: One timer tick of a sounding voice: moves its vibrato and tremolo, and
 * writes its volume and pitch to the DSP if they changed.
 * HOW: Both run once their delay is over; an effect's vibrato has no delay. The
 * vibrato's level climbs by its step; when its high byte changes, the note's
 * vVibratoRange times the level, taken as a signed fraction, is the new vVibratoPitch.
 * When the timer of either runs out, TurnLfo gives the next step and the growth left
 * goes back into its nibble of vLfoGrowth. The tremolo's level is used as it is by
 * WriteVoice, into which this falls.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice, zLayerVolume the S-CPU's volume for it. Exit:
 * X kept.
 */
void UpdateVoice(u8 track)
{
    u8 depth = rd8(vVibratoDepth + track);

    if (depth != 0) {
        wr8(zParam, depth);
        if (track >= FIRST_EFFECT_TRACK || rd8(vVibratoDelayLeft + track) == 0)
            step_vibrato(track);
    }
    depth = rd8(vTremoloDepth + track);
    if (depth != 0) {
        wr8(zParam, depth);
        if (rd8(vTremoloDelayLeft + track) == 0)
            step_tremolo(track);
    }
    WriteVoice(track);
}

/* How loud a voice is: its volume, its tremolo, and the volumes over it. */
static u8 work_out_volume(u8 track)
{
    u8 volume = rd8(vVolume + 1 + track);
    u8 tremolo, muted;

    wr8(zTemp + 3, volume);
    tremolo = rd8(vTremoloLevel + 1 + track);
    if (tremolo != 0) {
        volume = scale((u8)(tremolo << 1), volume);
        if (!(tremolo & 0x80)) {
            u16 sum = (u16)(volume + rd8(zTemp + 3));

            volume = (sum & 0x80) && sum > 0xFF ? VOLUME_FULL : low_byte(sum);
        }
    }
    volume = scale(rd8(zLayerVolume), volume);
    if (track >= FIRST_EFFECT_TRACK)
        return volume;
    muted = rd8(zVoiceBit);
    if (muted & rd8(zMutedVoices))
        return 0;
    volume = scale(rd8(vExpression + track), volume);
    return scale(rd8(zSongVolume), volume);
}

/* Writes a voice's volume, first the left side, which gets the pan's complement,
   then the right. */
static void write_volume(u8 track)
{
    u8 side, volume, at;

    wr8(zTemp + 2, PAN_MIDDLE);
    if (!(rd8(zSoundFlags) & SOUND_MONO)) {
        u8 pan = rd8(vPan + 1 + track);

        side = AddPan(rd8(vPanLoopLevel + 1 + track), pan);
        wr8(zTemp + 2, (u8)~side);
    }
    volume = work_out_volume(track);
    wr8(zTemp + 3, volume);
    side = rd8(zTemp + 2);
    for (;;) {
        volume = scale(volume, side);
        at = rd8(zTemp);
        wr8(zVoiceLevels + at, volume);
        copy8(DSP_ADDRESS, zTemp + 1);
        wr8(DSP_DATA, volume);
        flip_bits(zTemp, 1);
        (void)increase(zTemp + 1);
        if (rd8(zTemp + 1) & DSP_PITCH)
            return;
        side = (u8)~rd8(zTemp + 2);
        volume = rd8(zTemp + 3);
    }
}

/*
 * @routine SPC:09F6 WriteVoice
 * WHAT IT DOES: Writes a voice's volume and pitch to the DSP if they changed.
 * HOW: Nothing is done when no voice at all has changed. The pan is the track's, moved
 * by the pan loop; mono stands in the middle. The volume is the track's; a positive
 * tremolo level adds its part, a negative one leaves its part; the S-CPU's volume for
 * the layer scales it, and a music voice by its expression and the song's volume too, or
 * makes it 0 when it is muted. The left gets the pan's complement as a fraction of that,
 * the right the pan; zVoiceLevels keeps both. The loop runs until bit 1 of the register
 * number comes on, which makes it the pitch's. Falls into WriteVoicePitch. The voice's
 * marks are left for MainLoop to clear.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice, zLayerVolume the S-CPU's volume for it. Exit:
 * X kept.
 */
void WriteVoice(u8 track)
{
    u8 voice;

    if (rd16(zVolumeChanged) == 0)
        return;
    voice = track & 0x0F;
    wr8(zTemp, voice);
    wr8(zTemp + 1, (u8)(voice << 4) >> 1);
    voice = rd8(zVoiceBit);
    if (voice & rd8(zVolumeChanged))
        write_volume(track);
    voice = rd8(zVoiceBit);
    if (voice & rd8(zPitchChanged)) {
        set_bits(zTemp + 1, DSP_PITCH);
        WriteVoicePitch(track);
    }
}

/*
 * @routine SPC:0ADE TurnLfo
 * WHAT IT DOES: Turns a vibrato or tremolo round at the end of a swing: gives the step
 * for the next one, and lets a delayed one grow to its full depth.
 * HOW: The step is negated. The depth's top bits give the shape: below $80 it swings up
 * from the note and back, $80 to $BF down and back, $C0 up to both sides. While growth
 * is left it counts down, and a quarter of the full step is added: for the first two
 * shapes on the turns that leave the note, so the fourth swing has full depth; for the
 * last on every turn, up to twice the step, which takes the swing from one side to the
 * other. A swing to both sides without a delay has no growth, so it only goes up and
 * back like the first shape, an original bug.
 * WAITS: no.
 * Entry: A growth left, 0 to 7; zMath the step now, zMath2 bit 7 its direction, zTemp
 * the full step, zParam the depth and shape. Exit: YA the new step, zTemp + 2 the growth
 * left; X kept.
 */
u16 TurnLfo(u8 growth)
{
    u16 step;

    wr8(zTemp + 2, 0);
    if (rd8(zParam) >= LFO_BOTH) {
        if (growth != 0) {
            wr8(zTemp + 2, growth - 1);
            if (rd8(zMath + 1) & 0x80)
                negate16(zMath);
            halve16(zTemp);
            halve16(zTemp);
            step = rd16(zTemp);
            step += rd16(zMath);
            wr16(zMath, step);
            if (rd8(zMath2) & 0x80)
                return rd16(zMath);
        }
        negate16(zMath);
        return rd16(zMath);
    }

    if (rd8(zParam) >= LFO_DOWN) {
        negate16(zMath);
        if (growth == 0)
            return rd16(zMath);
        wr8(zTemp + 2, growth - 1);
        if (!(rd8(zMath + 1) & 0x80))
            return rd16(zMath);
        halve16(zTemp);
        halve16(zTemp);
        negate16(zTemp);
    } else {
        negate16(zMath);
        if (growth == 0)
            return rd16(zMath);
        wr8(zTemp + 2, growth - 1);
        if (rd8(zMath + 1) & 0x80)
            return rd16(zMath);
        halve16(zTemp);
        halve16(zTemp);
    }
    step = rd16(zTemp);
    step += rd16(zMath);
    return step;
}

/*
 * @routine SPC:12DE AddPan
 * WHAT IT DOES: Moves a pan by a signed offset and holds it between 0 and $FF.
 * HOW: A carry means past the right end when the offset is positive; none means past the
 * left end when it is negative.
 * WAITS: no.
 * Entry: A the offset, Y the pan. Exit: A the sum; X kept.
 */
u8 AddPan(u8 offset, u8 pan)
{
    u16 sum;

    wr8(zMath, pan);
    sum = (u16)(offset + rd8(zMath));
    if (offset & 0x80)
        return sum > 0xFF ? (u8)sum : 0;
    return sum > 0xFF ? 0xFF : (u8)sum;
}
