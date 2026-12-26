/*
 * main.c: the driver's start, its endless loop, and the clocks that turn
 * timer ticks into music and effect ticks.
 */
#include "driver.h"

enum {
    ZERO_PAGE_CLEARED = 0xF0,
    TICK_PERIOD = 0x2A,             /* timer 0: 42 times 125 us, 5.25 ms */
    START_ECHO_DELAY = 5,
    GAIN_FIXED = 0xA0,
    QUEUE_SIZE = 0x40,
    ALL_REGISTERS = 17,             /* of DspShadowRegisters */
    FADE_TICKS = 7,                 /* timer ticks to a step of the S-CPU's fades */
    EFFECT_TEMPO = 0x81,
    LAST_WAIT = 2,                  /* ticks before the next event when a note is keyed off */
    FIRST_FREE_EFFECT_TRACK = 0x18, FIRST_FREE_EFFECT_BIT = 0x10, VOICE_5_BIT = 0x20,
    /* the driver's own instrument, the pulse wave */
    PULSE_INSTRUMENT = 16, PULSE_LOOP = 9, PULSE_ENVELOPE = 0xE0FF, PULSE_TUNING = 0x00E1,
    PULSE_FIRST = 2, PULSE_LAST = 0x23
};

/*
 * @routine SPC:0200 DriverStart
 * WHAT IT DOES: Starts the sound driver once the S-CPU has uploaded it: clears its
 * memory, silences the DSP, sets up its own pulse wave instrument, starts the timers,
 * and goes to work.
 * HOW: Zero page $00 to $EF to 0, and no song playing, started or kept ($FF). Echo
 * volumes 0, no command waiting, the sample directory to its page, every voice's gain to
 * a fixed $A0 (the envelopes do the work). Timer 0 runs at 5.25 ms, timer 1 at 16 ms for
 * the echo delay. The echo buffer is set to delay 5, the three volumes to full without a
 * fade, and instrument 16 becomes PulseWave: directory entry, envelope and tuning. The
 * main volume goes up to $40 last. Falls into MainLoop.
 * WAITS: for the echo buffer to turn over (SetEchoDelay).
 * Entry: from the console's boot program after the upload. Exit: never.
 */
_Noreturn void DriverStart(void)
{
    u8 dsp_register;

    for (u8 at = 0; at != ZERO_PAGE_CLEARED; at++)
        wr8(at, 0);
    (void)decrease(zSongNow);
    (void)decrease16(zSavedSong);
    WriteDsp(DSP_ECHO_LEFT, 0);
    WriteDsp(DSP_ECHO_RIGHT, 0);
    for (u8 at = QUEUE_SIZE; at != 0; at -= 4)
        wr8(vCommandQueue - 4 + at, 0);
    WriteDsp(DSP_DIRECTORY, SampleDirectory >> 8);
    for (dsp_register = DSP_GAIN; dsp_register < DSP_END; dsp_register += DSP_VOICE) {
        wr8(DSP_ADDRESS, dsp_register);
        wr8(DSP_DATA, GAIN_FIXED);
    }

    wr8(CONTROL, 0x30);
    wr8(TIMER0, TICK_PERIOD);
    wr8(TIMER1, 0x80);
    wr8(CONTROL, 0x03);
    wr8(zParam1, START_ECHO_DELAY);
    SetEchoDelay();
    (void)decrease(zKeyOff);
    wr8(zFadeDivider, FADE_TICKS);
    for (u8 layer = 6; layer != 0; layer -= 2) {
        wr8(vLayerVolume - 1 + layer, ALL);
        wr8(vLayerFadeTime - 2 + layer, 0);
    }

    wr16(SampleDirectory + 4 * PULSE_INSTRUMENT, PulseWave);
    wr16(SampleDirectory + 4 * PULSE_INSTRUMENT + 2, PulseWave + PULSE_LOOP);
    wr16(InstrumentAdsr + 2 * PULSE_INSTRUMENT, PULSE_ENVELOPE);
    wr16(InstrumentTuning + 2 * PULSE_INSTRUMENT, PULSE_TUNING);
    WriteDsp(DSP_MAIN_LEFT, MAIN_VOLUME);
    WriteDsp(DSP_MAIN_RIGHT, MAIN_VOLUME);
    wr8(zPulseAt, PULSE_FIRST);
    MainLoop();
}

/* The DSP registers that are written every timer tick, from their copies;
   the two masks of keys are used up by that. */
static void write_shadow_registers(void)
{
    for (u8 left = ALL_REGISTERS; left != 0; left--) {
        u8 source;

        copy8(DSP_ADDRESS, DspShadowRegisters - 1 + left);
        source = rd8(DspShadowSources - 1 + left);
        copy8(DSP_DATA, source);
    }
    wr8(zKeyOff, 0);
    wr8(zKeyOn, 0);
}

/* The echo volume for the DSP: the song's, doubled in the loud mode up to $7F. */
static void set_echo_level(void)
{
    u8 level = rd8(zEchoVolume + 1);

    if (rd8(zSoundFlags) & SOUND_LOUD)
        level = level & 0x80 ? VOLUME_FULL : (u8)(level << 1);
    wr8(zEchoLevel, level);
}

/* What the S-CPU can read back: ports 0 to 3. */
static void answer_ports(void)
{
    u8 music = rd8(zMusicVoices);
    u8 voices = (u8)(music << 4 | music >> 4);
    u8 level;

    voices |= rd8(zMusicVoices);
    voices &= LOW_HALF;
    voices |= rd8(zEffectVoices);
    level = rd8(zSongLevelTop);
    level = (u8)(level << 4 | level >> 4);
    level |= rd8(zSongMark);
    wr16(PORT2, word(level, voices));
    wr16(PORT0, word(0, rd8(vLayerFadeTime)));
}

/* Counts the timer ticks to the next step of the S-CPU's fades. */
static void count_fade_step(void)
{
    if (decrease(zFadeDivider) == 0) {
        wr8(zFadeDivider, FADE_TICKS);
        StepSoundFades();
    }
}

/* Puts the music voices that sound and that no effect has into zVoiceQueue. */
static void queue_music_voices(void)
{
    u8 voices;

    wr8(zVoiceBit, 1);
    voices = (u8)~rd8(zEffectVoices);
    voices &= rd8(zMusicVoices);
    voices &= rd8(zMusicStarted);
    wr8(zVoiceQueue, voices);
    copy8(zLayerVolume, vLayerVolume + 1);
}

/* Works out every music voice in the queue, voice 0 on track 0 first. While
   an effect plays, vibrato and tremolo of the music stand still. */
static void update_music_voices(void)
{
    u8 track = 0;

    for (;;) {
        u8 queue = shift_down(zVoiceQueue);

        if (queue & 1) {
            wr8(zTrack, track);
            if (rd8(zEffectVoices) == 0)
                UpdateVoice(track);
            else
                WriteVoice(track);
            QueueCommand();
        } else if (queue >> 1 == 0) {
            return;
        }
        track += 2;
        (void)shift_up(zVoiceBit);
    }
}

/* One effect voice, if the queue's top bit has it. */
static u8 update_effect_voice(u8 track)
{
    u8 queue = shift_up(zVoiceQueue);

    if (queue & 0x80) {
        wr8(zTrack, track);
        UpdateVoice(track);
        QueueCommand();
    }
    return queue;
}

/* The effect voices that sound: 7 and 6 at the upper pair's volume, 5 and 4
   at the lower's. */
static void update_effect_voices(void)
{
    u8 track = LAST_TRACK;
    u8 voices;

    wr8(zVoiceBit, LAST_TRACK_BIT);
    voices = rd8(zEffectVoices);
    voices &= rd8(zEffectStarted);
    wr8(zVoiceQueue, voices);
    copy8(zLayerVolume, vLayerVolume + 3);
    do {
        (void)update_effect_voice(track);
        track -= 2;
        (void)shift_down(zVoiceBit);
    } while (!(rd8(zVoiceBit) & VOICE_5_BIT));

    copy8(zLayerVolume, vLayerVolume + 5);
    for (;;) {
        u8 queue = update_effect_voice(track);

        if (!(queue & 0x80) && (u8)(queue << 1) == 0)
            return;
        track -= 2;
        (void)shift_down(zVoiceBit);
    }
}

/*
 * @routine SPC:0299 MainLoop
 * WHAT IT DOES: The driver's endless loop: takes the S-CPU's commands at once, and on
 * every timer tick writes the DSP, answers the S-CPU, moves the sequences on and works
 * out what the voices should sound like next.
 * HOW: PollCommand until timer 0 has ticked. Then the shadow registers go to the DSP and
 * the key masks are cleared. Port 1 answers with the steps left of the music's volume
 * fade, port 2 with the song's mark in its low half and the highest level the song has
 * tested for in its high half, port 3 with the voices in use: the effects' in the high
 * half, the music's eight folded into the low half; in report mode ReportLevels answers
 * instead. While paused nothing else happens. Otherwise every seventh tick steps the
 * S-CPU's fades, TickTracks runs the sequences, and the commands that came in meanwhile
 * run. Then each music voice that sounds and is not an effect's is worked out, then the
 * upper pair of effect voices and the lower, each layer with its own volume, with a look
 * at the ports after every voice. To save time the music's vibrato and tremolo are left
 * out while an effect plays. At the end the waiting commands run once more and the pulse
 * wave moves on.
 * WAITS: for timer 0.
 * Entry: jumped to with the stack empty, also by a command that starts a song. Exit:
 * never.
 */
_Noreturn void MainLoop(void)
{
    for (;;) {
        if (PollCommand())
            continue;
        if (rd8(COUNTER0) == 0)
            continue;

        set_echo_level();
        write_shadow_registers();
        if (rd8(zModeFlags) & MODE_REPORT)
            ReportLevels();
        else
            answer_ports();
        if (rd8(zSoundFlags) & SOUND_PAUSED)
            continue;

        count_fade_step();
        TickTracks();
        RunQueuedCommands();
        if (rd8(zSoundFlags) & SOUND_PAUSED)
            continue;

        queue_music_voices();
        update_music_voices();
        update_effect_voices();
        wr16(zVolumeChanged, 0);
        RunQueuedCommands();
        StepPulseWave();
    }
}

/* Adds the tempo to the music clock; true when a music tick is due. */
static bool music_tick_due(void)
{
    u8 tempo = rd8(zTempo + 1);
    u8 ratio = rd8(zTempoScale + 1);
    u16 clock;

    if (ratio != 0) {
        u8 part = scale(tempo, ratio);

        if (rd8(zTempoScale + 1) & 0x80) {
            tempo = part != 0 ? part : 1;
        } else {
            u16 sum = (u16)((u8)(part << 1) + rd8(zTempo + 1));
            tempo = sum > 0xFF ? 0xFF : (u8)sum;
        }
    }
    clock = (u16)(tempo + rd8(zMusicClock));
    wr8(zMusicClock, low_byte(clock));
    return clock > 0xFF;
}

/* One tick of a track's wait, from its next event or to it. A note is keyed off two
   ticks before the next event, unless it is held or an effect has the
   music's voice. False when the track has ended. */
static bool tick_wait(u8 track, u8 effect)
{
    if (decrease(zTrackWait + track) == 0) {
        clear_bits(zModeFlags, MODE_TRACK_ENDED);
        StepTrack(track);
        return !(rd8(zModeFlags) & MODE_TRACK_ENDED);
    }
    if (rd8(zTrackWait + track) == LAST_WAIT) {
        u8 held = rd8(zMusicHold + effect);

        if ((held & rd8(zVoiceBit)) == 0) {
            bool taken = false;

            clear_bits(zMusicStarted + effect, rd8(zVoiceBit));
            if (!effect) {
                held = rd8(zEffectVoices);
                taken = held & rd8(zVoiceBit);
            }
            if (!taken)
                set_bits(zKeyOff, rd8(zVoiceBit));
        }
    }
    return true;
}

/* One tick of every track in zVoiceQueue, from this one up. Ports are looked
   at after each, but not while a transfer has them. */
static void tick_queue(u8 track, bool transfer)
{
    for (;;) {
        u8 queue = shift_down(zVoiceQueue);

        if (queue & 1) {
            wr8(zTrack, track);
            if (tick_wait(track, track >= FIRST_EFFECT_TRACK)) {
                StepTrackFades(track);
                if (!transfer)
                    QueueCommand();
            }
        } else if (queue >> 1 == 0) {
            return;
        }
        track += 2;
        (void)shift_up(zVoiceBit);
    }
}

/*
 * @routine SPC:0377 TickTracks
 * WHAT IT DOES: Turns one timer tick into music and effect ticks: the song runs at its
 * own tempo, the effects at a fixed one.
 * HOW: The song's tempo, scaled by the S-CPU's ratio, is added to zMusicClock and a
 * carry is a music tick. A ratio below $80 speeds up by twice the ratio's part of the
 * tempo, held at $FF; $80 and up slows down to the ratio's part, at least 1; 0 leaves
 * the tempo alone. A music tick runs every music track, then the song's fades, and
 * forgets the changes on voices the effects have. Then $81 is added to zEffectClock the
 * same way for tracks 12 to 15, the only ones the effects use. Fast forward ticks both
 * every time. A tick counts the track's wait down: at 0 StepTrack reads on; at 2 the
 * note is keyed off, unless held for a tie, slur or roll or, for the music, taken by an
 * effect. The table of the two hold masks is indexed through an INC Y that hides in the
 * operand of a MOV. After each track QueueCommand looks at the ports.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept.
 */
void TickTracks(void)
{
    u8 voices;

    if ((rd8(zModeFlags) & MODE_FAST) || music_tick_due()) {
        wr8(zVoiceBit, 1);
        copy8(zVoiceQueue, zMusicVoices);
        tick_queue(0, false);
        StepSongFades();
        voices = rd8(zEffectVoices);
        clear_bits(zVolumeChanged, voices);
        clear_bits(zPitchChanged, voices);
    }

    if (!(rd8(zModeFlags) & MODE_FAST)) {
        u16 clock = (u16)(EFFECT_TEMPO + rd8(zEffectClock));

        wr8(zEffectClock, low_byte(clock));
        if (clock <= 0xFF)
            return;
    }
    wr8(zVoiceBit, FIRST_FREE_EFFECT_BIT);
    voices = rd8(zEffectVoices);
    wr8(zVoiceQueue, (u8)(voices << 4 | voices >> 4));
    tick_queue(FIRST_FREE_EFFECT_TRACK, false);
}

/*
 * @routine SPC:0415 TickInTransfer
 * WHAT IT DOES: One timer tick of the music while the S-CPU sends data, so that a song
 * goes on while sounds are loaded under it.
 * HOW: MainLoop's tick without what needs the ports or the effects: the shadow
 * registers, the S-CPU's fades, the music's tracks, and the music voices that no effect
 * has. Nothing happens while paused.
 * WAITS: no.
 * Entry: from ReceiveWhilePlaying when timer 0 has ticked. Exit: nothing kept.
 */
void TickInTransfer(void)
{
    u8 track = 0;

    if (rd8(zSoundFlags) & SOUND_PAUSED)
        return;
    write_shadow_registers();
    count_fade_step();
    TickMusicInTransfer();
    queue_music_voices();
    for (;;) {
        u8 queue = shift_down(zVoiceQueue);

        if (queue & 1) {
            wr8(zTrack, track);
            UpdateVoice(track);
        } else if (queue >> 1 == 0) {
            break;
        }
        track += 2;
        (void)shift_up(zVoiceBit);
    }
    wr16(zVolumeChanged, 0);
}

/*
 * @routine SPC:0464 TickMusicInTransfer
 * WHAT IT DOES: The music's half of TickTracks, for a tick inside a transfer.
 * HOW: The same tempo and the same tick of each track, but without QueueCommand, since
 * the ports carry the transfer's data, and without fast forward.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept.
 */
void TickMusicInTransfer(void)
{
    if (!music_tick_due())
        return;
    wr8(zVoiceBit, 1);
    copy8(zVoiceQueue, zMusicVoices);
    tick_queue(0, true);
    StepSongFades();
}

/*
 * @routine SPC:0B5C StepPulseWave
 * WHAT IT DOES: Changes the driver's own pulse wave a little every timer tick, so that
 * instrument 16 has a tone that moves by itself.
 * HOW: The wave has 64 samples of four bits. Each tick turns one of the first 32 from
 * high to low, one after the other, and the next time through back to high, so the pulse
 * grows narrower and wider. zPulseAt counts half bytes from the start of the block and
 * steps over the header byte each block begins with. The last sample is done together
 * with the first of the next round, which therefore starts at the second.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept.
 */
void StepPulseWave(void)
{
    u8 at = rd8(zPulseAt);

    if (at == PULSE_LAST) {
        flip_bits(PulseWave + PULSE_LOOP + PULSE_FIRST / 2, 0x70);
        at = rd8(zPulseAt);
    }
    flip_bits(PulseWave + PULSE_LOOP + (at >> 1), at & 1 ? 0x07 : 0x70);
    at = rd8(zPulseAt) + 1;
    if (at == PULSE_LAST + 1)
        at = PULSE_FIRST + 1;
    else if ((at >> 1) % PULSE_LOOP == 0)
        at += 2;
    wr8(zPulseAt, at);
}
