/*
 * commands.c: the commands the S-CPU gives through the four ports, but for
 * those that start songs and effects or send data.
 */
#include "driver.h"

enum {
    COMMAND_SONGS = 0x10, COMMAND_SONGS_END = 0x18, COMMAND_UNUSED = 0x20,
    CONTROL_LOW_END = 0x90, CONTROL_HIGH = 0xF0, COMMAND_TRANSFER = 0xFE,
    QUEUE_SIZE = 0x40,
    LOWER_EFFECTS_ONLY = 0x01, VOICE_5_BIT = 0x20, VOICE_3_BIT = 0x08,
    STOPPED_WAIT = 2,
    TICK_PERIOD = 0x2A, TICK_PERIOD_FAST = 0x01,
    MODE_COMMAND_REPORT = 1, MODE_COMMAND_RESET = 0xF0
};

/*
 * @routine SPC:07A8 ClearPorts
 * WHAT IT DOES: Empties the ports the S-CPU writes, so that a command is taken once.
 * HOW: Bit 4 of the control register clears ports 0 and 1; the timers stay on.
 * WAITS: no.
 * Entry: nothing. Exit: A, X and Y kept.
 */
void ClearPorts(void)
{
    wr8(CONTROL, 0x13);
    wr8(CONTROL, 0x03);
}

/*
 * @routine SPC:0892 QueueCommand
 * WHAT IT DOES: Takes a command from the S-CPU while the driver is busy with a tick, to
 * be run when it is done, so that the S-CPU does not have to wait.
 * HOW: Port 0 not 0 is a command, read until two reads agree. The songs' commands ($10
 * to $17) and a transfer ($FE) stay in the ports for PollCommand, since the S-CPU sends
 * data after them. Any other is copied with its three parameters to the end of
 * vCommandQueue, the ports are cleared and the command answered in port 0. The sixteenth
 * place is used again and again once the queue is full.
 * WAITS: no.
 * Entry: nothing. Exit: X kept.
 */
void QueueCommand(void)
{
    u8 command, end;

    do {
        command = rd8(PORT0);
        if (command == 0)
            return;
    } while (rd8(PORT0) != command);
    if (command == COMMAND_TRANSFER || (command >= COMMAND_SONGS && command < COMMAND_SONGS_END))
        return;

    end = rd8(zQueueEnd);
    wr8(vCommandQueue + end, command);
    copy8(vCommandQueue + 1 + end, PORT1);
    copy8(vCommandQueue + 2 + end, PORT2);
    copy8(vCommandQueue + 3 + end, PORT3);
    end += 4;
    if (end < QUEUE_SIZE)
        wr8(zQueueEnd, end);
    ClearPorts();
    wr8(PORT0, command);
}

/*
 * @routine SPC:08CD RunQueuedCommands
 * WHAT IT DOES: Runs the commands QueueCommand has kept, in their order.
 * HOW: Each goes to zCommand on, where RunCommand expects it, up to the first 0; then
 * the queue is emptied. A song command, which would go to MainLoop from here, is never
 * in it.
 * WAITS: as long as the commands do.
 * Entry: nothing. Exit: nothing kept.
 */
void RunQueuedCommands(void)
{
    u8 at = 0;

    do {
        u8 command = rd8(vCommandQueue + at);

        if (command == 0)
            break;
        wr8(zCommand, command);
        copy8(zParam1, vCommandQueue + 1 + at);
        copy8(zParam2, vCommandQueue + 2 + at);
        copy8(zParam2 + 1, vCommandQueue + 3 + at);
        (void)RunCommand();
        at += 4;
    } while (at != QUEUE_SIZE);
    for (; at != 0; at -= 4)
        wr8(vCommandQueue - 4 + at, 0);
    wr8(zQueueEnd, 0);
}

/*
 * @routine SPC:0B96 PollCommand
 * WHAT IT DOES: Looks for a command from the S-CPU and carries it out.
 * HOW: Port 0 not 0 is a command, read until two reads agree; all four ports are kept in
 * zCommand on and the ports cleared. Falls into RunCommand.
 * WAITS: as long as the command does.
 * Entry: nothing. Exit: true when the command goes to MainLoop, having started a song,
 * instead of returning.
 */
bool PollCommand(void)
{
    u8 command = rd8(PORT0);

    if (command == 0)
        return false;
    while (rd8(PORT0) != command)
        command = rd8(PORT0);
    wr16(zParam2, rd16(PORT2));
    wr16(zCommand, rd16(PORT0));
    ClearPorts();
    return RunCommand();
}

/*
 * @routine SPC:0BAC RunCommand
 * WHAT IT DOES: Runs the command in zCommand.
 * HOW: $80 up is answered in port 0 and goes to RunControlCommand. $10 to $1F go through
 * SongCommands by RET, with the routine SongChecks names, if any, pushed on top so that
 * it runs first: AnswerSong for the songs. Those answer for themselves; the numbers
 * among them without a meaning are never answered. The rest is answered and does
 * nothing.
 * WAITS: as long as the command does.
 * Entry: zCommand on, the command and its three parameters. Exit: true when the command
 * goes to MainLoop, having started a song, instead of returning.
 */
bool RunCommand(void)
{
    u8 command = rd8(zCommand);
    u8 entry;

    if (command & 0x80) {
        wr8(PORT0, command);
        RunControlCommand(command);
        return false;
    }
    if (command < COMMAND_SONGS || command >= COMMAND_UNUSED) {
        wr8(PORT0, command);
        return false;
    }
    entry = (u8)((command & 0x0F) * 2);
    (void)rd16_high_first(SongCommands + entry);
    if (rd8(SongChecks + 1 + entry) != 0) {
        (void)rd8(SongChecks + entry);
        if (!AnswerSong(command))
            return false;
    }
    switch (command) {
    case 0x10: PlaySong(command); return true;
    case 0x11: PlaySongPart2(command); return true;
    case 0x14: SaveAndPlaySong(command); return true;
    case 0x15: SaveAndPlaySongPart2(command); return true;
    case 0x18: PlayUpperEffect(command); return false;
    case 0x19: PlayLowerEffect(command); return false;
    default: NoCommand(); return false;
    }
}

/*
 * @routine SPC:0DFB RunControlCommand
 * WHAT IT DOES: Runs a command from $80 up: volumes, tempo, pitch, pause, stop, echo,
 * transfers.
 * HOW: $80 to $8F and $F0 to $FF share ControlCommands, entered by RET; $90 to $EF do
 * nothing.
 * WAITS: as long as the command does.
 * Entry: X the command. Exit: nothing kept.
 */
void RunControlCommand(u8 command)
{
    if (command < CONTROL_HIGH && command >= CONTROL_LOW_END)
        return;
    (void)rd16_high_first(ControlCommands + 2 * (command & 0x1F));
    switch (command) {
    case 0x80: SetAllVolumes(); break;
    case 0x81: SetMusicVolume(); break;
    case 0x82: SetUpperVolume(); break;
    case 0x83: SetLowerVolume(); break;
    case 0x85: SetTempoAndPitchScale(); break;
    case 0x86: SetTempoScale(); break;
    case 0x87: SetPitchScale(); break;
    case 0x88: SetSongLevel(); break;
    case 0x89: SetEffectPitch(); break;
    case 0x8E: SetLoudness(); break;
    case 0xF0: StopSounds(); break;
    case 0xF1: StopMusic(); break;
    case 0xF2: StopEffects(); break;
    case 0xF3: SetMono(); break;
    case 0xF4: SetMutedVoices(); break;
    case 0xF5: PauseSounds(); break;
    case 0xF6: SetFastForward(); break;
    case 0xF8: UnmuteVoices(); break;
    case 0xF9: MuteVoices(); break;
    case 0xFC: SetEchoDelay(); break;
    case 0xFD: WriteDspDirect(); break;
    case COMMAND_TRANSFER: ReceiveTransfer(command); break;
    case 0xFF: SetDriverMode(); break;
    default: NoCommand(); break;
    }
}

/*
 * @routine SPC:0EE6 SetLoudness
 * WHAT IT DOES: Command $8E: makes everything about twice as loud, or as loud as usual
 * again.
 * HOW: The DSP's main volume goes to $7F instead of $40, and MainLoop doubles the
 * echo's.
 * WAITS: no.
 * Entry: zParam1 0 for usual, else loud. Exit: nothing kept.
 */
void SetLoudness(void)
{
    bool loud = rd8(zParam1) != 0;
    u8 volume = loud ? VOLUME_FULL : MAIN_VOLUME;

    put_bit(zSoundFlags, SOUND_LOUD, loud);
    WriteDsp(DSP_MAIN_LEFT, volume);
    WriteDsp(DSP_MAIN_RIGHT, volume);
}

/*
 * @routine SPC:0F00 SetMono
 * WHAT IT DOES: Command $F3: chooses mono or stereo sound, the player's setting.
 * HOW: A bit that WriteVoice looks at; every volume is worked out again.
 * WAITS: no.
 * Entry: zParam1 0 for stereo, else mono. Exit: nothing kept.
 */
void SetMono(void)
{
    if (rd8(zParam1) == 0)
        clear_bits(zSoundFlags, SOUND_MONO);
    else
        set_bits(zSoundFlags, SOUND_MONO);
    wr8(zVolumeChanged, ALL);
}

/*
 * @routine SPC:0F0E StopSounds
 * WHAT IT DOES: Command $F0: stops everything.
 * HOW: StopMusic, StopUpperEffects, StopLowerEffects.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept.
 */
void StopSounds(void)
{
    StopMusic();
    StopUpperEffects();
    StopLowerEffects();
}

/*
 * @routine SPC:0F17 StopMusic
 * WHAT IT DOES: Command $F1: stops the music. Also the end of a fade to silence.
 * HOW: The voices no effect has are keyed off and lose echo, pitch modulation and noise.
 * No song plays or is kept aside from here on.
 * WAITS: no.
 * Entry: nothing. Exit: X kept.
 */
void StopMusic(void)
{
    u8 voices = (u8)~rd8(zEffectVoices);

    set_bits(zKeyOff, voices);
    clear_bits(zKeyOn, voices);
    clear_bits(zEchoOn, voices);
    clear_bits(zPitchModOn, voices);
    clear_bits(zNoiseOn, voices);
    wr8(zMusicVoices, 0);
    wr8(zMusicEcho, 0);
    wr8(zMusicPitchMod, 0);
    wr8(zMusicNoise, 0);
    wr8(zSongNow, NO_SONG);
    wr8(zSavedSong, NO_SONG);
    wr8(zSong, NO_SONG);
}

/* Silences one pair of effect voices: keyed off, and each one's track sent to
   its end, which it reads two ticks on. */
static void stop_pair(u8 track, u8 voice, u8 pair, u8 shift, u8 last)
{
    u8 voices = rd8(zEffectVoices) & pair;

    set_bits(zKeyOff, voices);
    clear_bits(zKeyOn, voices);
    clear_bits(zEffectStarted, voices);
    clear_bits(zVolumeChanged, voices);
    clear_bits(zPitchChanged, voices);
    wr8(zTemp2, (u8)(voices << shift));
    wr8(zVoiceBit, voice);
    do {
        if (shift_up(zTemp2) & 0x80) {
            wr16(zTrackPos + track, StoppedTrack);
            wr8(zTrackWait + track, STOPPED_WAIT);
        }
        track -= 2;
        (void)shift_down(zVoiceBit);
    } while (!(rd8(zVoiceBit) & last));
}

/*
 * @routine SPC:0F3C StopEffects
 * WHAT IT DOES: Command $F2: stops the effect on one of the two pairs of voices.
 * HOW: Bit 0 of the parameter says which: 1 goes to StopLowerEffects, 0 falls into
 * StopUpperEffects.
 * WAITS: no.
 * Entry: zParam1. Exit: nothing kept.
 */
void StopEffects(void)
{
    if (rd8(zParam1) & LOWER_EFFECTS_ONLY)
        StopLowerEffects();
    else
        StopUpperEffects();
}

/*
 * @routine SPC:0F3F StopUpperEffects
 * WHAT IT DOES: Stops the effect on voices 6 and 7.
 * HOW: The voices are keyed off, and their tracks go on at StoppedTrack, whose only byte
 * ends them two ticks later: EndTrack then gives the voices back to the music.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept.
 */
void StopUpperEffects(void)
{
    stop_pair(LAST_TRACK, LAST_TRACK_BIT, UPPER_VOICES, 0, VOICE_5_BIT);
}

/*
 * @routine SPC:0F71 StopLowerEffects
 * WHAT IT DOES: Stops the effect on voices 4 and 5.
 * HOW: As StopUpperEffects.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept.
 */
void StopLowerEffects(void)
{
    stop_pair(LOWER_TRACK, LOWER_TRACK_BIT, LOWER_VOICES, 2, VOICE_3_BIT);
}

/*
 * @routine SPC:0FA5 SetMutedVoices
 * WHAT IT DOES: Command $F4: silences the music voices of a mask, and only those, while
 * they play on.
 * HOW: WriteVoice writes 0 for them; every volume is worked out again.
 * WAITS: no.
 * Entry: zParam1 the voices. Exit: nothing kept.
 */
void SetMutedVoices(void)
{
    copy8(zMutedVoices, zParam1);
    wr8(zVolumeChanged, ALL);
}

/*
 * @routine SPC:0FAC UnmuteVoices
 * WHAT IT DOES: Command $F8: lets silenced music voices be heard again.
 * HOW: They leave zMutedVoices and are marked.
 * WAITS: no.
 * Entry: zParam1 the voices. Exit: nothing kept.
 */
void UnmuteVoices(void)
{
    u8 voices = rd8(zParam1);

    clear_bits(zMutedVoices, voices);
    set_bits(zVolumeChanged, voices);
}

/*
 * @routine SPC:0FB5 MuteVoices
 * WHAT IT DOES: Command $F9: silences more music voices.
 * HOW: They go into zMutedVoices and are marked.
 * WAITS: no.
 * Entry: zParam1 the voices. Exit: nothing kept.
 */
void MuteVoices(void)
{
    u8 voices = rd8(zParam1);

    set_bits(zMutedVoices, voices);
    set_bits(zVolumeChanged, voices);
}

/*
 * @routine SPC:0FBE PauseSounds
 * WHAT IT DOES: Command $F5: holds all sound where it is, or lets it go on.
 * HOW: To pause, every voice's envelope is switched off, so that it stands still, its
 * volumes go to 0 in the DSP and in zVoiceLevels, and a bit makes MainLoop do nothing on
 * a tick but write the DSP and answer. To go on, the envelopes are switched on, the bit
 * is cleared and all volumes are worked out again.
 * WAITS: no.
 * Entry: zParam1 0 to go on, else pause. Exit: nothing kept.
 */
void PauseSounds(void)
{
    u8 dsp_register, at;

    if (rd8(zParam1) == 0) {
        for (dsp_register = DSP_ENVELOPE; dsp_register < DSP_END; dsp_register += DSP_VOICE) {
            wr8(DSP_ADDRESS, dsp_register);
            set_bits(DSP_DATA, 0x80);
        }
        clear_bits(zSoundFlags, SOUND_PAUSED);
        wr8(zVolumeChanged, ALL);
        return;
    }

    for (dsp_register = DSP_ENVELOPE; dsp_register < DSP_END; dsp_register += DSP_VOICE) {
        wr8(DSP_ADDRESS, dsp_register);
        clear_bits(DSP_DATA, 0x80);
    }
    for (dsp_register = DSP_VOLUME_LEFT; dsp_register < DSP_END; dsp_register += DSP_VOICE) {
        WriteDsp(dsp_register, 0);
        WriteDsp(dsp_register + 1, 0);
    }
    set_bits(zSoundFlags, SOUND_PAUSED);
    wr8(zVolumeChanged, 0);
    wr8(zKeyOn, 0);
    for (at = 16; at != 0; at--)
        wr8(zVoiceLevels - 1 + at, 0);
}

/*
 * @routine SPC:129D SetFastForward
 * WHAT IT DOES: Command $F6: runs music and effects as fast as they will go, or at their
 * own speed again.
 * HOW: Timer 0 is set to its shortest period, and TickTracks makes every timer tick a
 * tick of both.
 * WAITS: no.
 * Entry: zParam1 0 for normal, else fast. Exit: nothing kept.
 */
void SetFastForward(void)
{
    bool fast = rd8(zParam1) != 0;

    put_bit(zModeFlags, MODE_FAST, fast);
    wr8(CONTROL, 0x02);
    wr8(TIMER0, fast ? TICK_PERIOD_FAST : TICK_PERIOD);
    wr8(CONTROL, 0x03);
}

/*
 * @routine SPC:12B6 SetSongLevel
 * WHAT IT DOES: Command $88: tells the song how far things have come in the game, for
 * music that follows what happens.
 * HOW: The song's conditional jumps (sequence command $FA) are taken up to this level.
 * WAITS: no.
 * Entry: zParam1 the level, 0 to 15. Exit: nothing kept.
 */
void SetSongLevel(void)
{
    wr8(zSongLevel, rd8(zParam1) & 0x0F);
}

/*
 * @routine SPC:12BD SetDriverMode
 * WHAT IT DOES: Command $FF: switches the level report, or gives the sound processor
 * back to the console.
 * HOW: The first parameter is 1 for the level report, on when the second is not 0; $F0
 * switches the DSP to reset, muted, with echo writes off, and jumps to the boot program.
 * The transfers come here with $F0 when the S-CPU was reset.
 * WAITS: no.
 * Entry: zParam1, zParam2. Exit: nothing kept; never after $F0.
 */
void SetDriverMode(void)
{
    u8 mode = rd8(zParam1);

    if (mode == MODE_COMMAND_REPORT) {
        bool on = rd8(zParam2) != 0;

        put_bit(zModeFlags, MODE_REPORT, on);
    } else if (mode == MODE_COMMAND_RESET) {
        WriteDsp(DSP_FLAGS, 0xE0);
        wr8(CONTROL, 0x80);
        RunBootRom();
    }
}

/*
 * @routine SPC:12DD NoCommand
 * WHAT IT DOES: What a command number without a meaning does: nothing.
 * HOW: A RET. The sequence commands that end a slur and a roll come here too:
 * FindNextNote has done their work.
 * WAITS: no.
 * Entry: nothing. Exit: everything kept.
 */
void NoCommand(void)
{
}
