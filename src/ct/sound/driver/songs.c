/*
 * songs.c: starting a song, and keeping one aside to go back to.
 */
#include "driver.h"

enum {
    FIRST_PART = 0x10, SECOND_PART = 0x20,      /* the end of each set in the song's header */
    START_TEMPO = 0x01,
    SONG_NOISE = 0xE0,                          /* the other bits of zDspFlags */
    ALREADY_PLAYING = 0xFF,
    RESTORE_STEPS = 16, RESTORE_FROM = 0x10, RESTORE_STEP = 0x0EF0,
    PITCH_ONLY = 0x10,                          /* vVibratoRange of a track that has had no note */
    ZERO_PAGE_KEPT = 0x80, PAGE_ONE_KEPT = 0x90
};

/*
 * @routine SPC:0BD8 SaveAndPlaySong
 * WHAT IT DOES: Command $14: keeps the song now playing aside and starts another.
 * HOW: SaveSong, then falls into PlaySong.
 * WAITS: for the S-CPU's upload.
 * Entry: X the command; zParam1 the song, zParam2 its volume, zParam2 + 1 the echo
 * delay. Exit: to MainLoop.
 */
void SaveAndPlaySong(u8 command)
{
    SaveSong();
    PlaySong(command);
}

/*
 * @routine SPC:0BDB PlaySong
 * WHAT IT DOES: Command $10: starts a song.
 * HOW: The first set of tracks in its header, then StartSong.
 * WAITS: for the S-CPU's upload.
 * Entry: X the command; zParam1 the song, zParam2 its volume, zParam2 + 1 the echo
 * delay. Exit: to MainLoop.
 */
void PlaySong(u8 command)
{
    wr8(zSongPart, FIRST_PART);
    StartSong(command);
}

/*
 * @routine SPC:0BE0 SaveAndPlaySongPart2
 * WHAT IT DOES: Command $15: keeps the song now playing aside and starts another from
 * its second set of tracks.
 * HOW: SaveSong, then falls into PlaySongPart2.
 * WAITS: for the S-CPU's upload.
 * Entry: X the command; zParam1 the song, zParam2 its volume, zParam2 + 1 the echo
 * delay. Exit: to MainLoop.
 */
void SaveAndPlaySongPart2(u8 command)
{
    SaveSong();
    PlaySongPart2(command);
}

/*
 * @routine SPC:0BE3 PlaySongPart2
 * WHAT IT DOES: Command $11: starts a song from its second set of tracks, another way
 * into the same music.
 * HOW: The second set in its header, then falls into StartSong.
 * WAITS: for the S-CPU's upload.
 * Entry: X the command; zParam1 the song, zParam2 its volume, zParam2 + 1 the echo
 * delay. Exit: to MainLoop.
 */
void PlaySongPart2(u8 command)
{
    wr8(zSongPart, SECOND_PART);
    StartSong(command);
}

/* The kept song goes on where it was: its voices are silent until the volume
   fade that RestoreSong starts brings them back. */
static void resume_song(void)
{
    u8 track = 0;

    wr8(zDspFlags, rd8(zDspFlags) & SONG_NOISE);
    set_bits(zDspFlags, rd8(zMusicNoiseClock));
    wr8(zVoiceBit, 1);
    do {
        u8 dsp_register;

        (void)increase(zTrackWait + track);
        wr8(zTrack, track);
        WriteInstrument(track);
        dsp_register = (u8)(track << 4 | track >> 4) >> 1;
        WriteDsp(dsp_register + DSP_VOLUME_LEFT, 0);
        WriteDsp(dsp_register + DSP_VOLUME_RIGHT, 0);
        wr8(zTemp + 1, dsp_register + DSP_PITCH);
        WriteVoicePitch(track);
        track += 2;
    } while ((u8)(shift_up(zVoiceBit) << 1) != 0);
    wr8(zEffectEcho, 0);
    wr8(zEffectNoise, 0);
    wr8(zEffectPitchMod, 0);
    copy8(zKeyOn, zMusicStarted);
    wr8(zKeyOff, 0);
    wr8(zEffectStarted, 0);
    copy8(zVolumeChanged, zMusicVoices);
}

/* A song from its beginning: the tracks its header names, all else cleared. */
static void begin_song(void)
{
    u8 track, at;
    u16 no_track;

    wr8(zMusicVoices, 0);
    wr16(zMusicEcho, 0);
    wr16(zMusicNoise, 0);
    wr16(zMusicPitchMod, 0);
    wr8(zKeyOn, 0);
    wr8(zKeyOff, 0);
    wr16(zMusicStarted, 0);
    wr8(zMusicHold, 0);
    wr8(zMusicSlur, 0);
    wr8(zMusicRoll, 0);
    wr8(zPercussion, 0);
    wr8(zSongMark, 0);
    wr8(zTempo + 1, START_TEMPO);
    wr8(zMusicClock, 0xFF);

    at = rd8(zSongPart);
    for (track = 16; track != 0; track--, at--)
        copy8(zTrackPos - 1 + track, SongTracks - 1 + at);
    copy8(zSongOffset, SongHeader);
    copy8(zSongOffset + 1, SongHeader + 1);
    wr16(zSongOffset, (u16)(SongData - rd16(zSongOffset)));

    track = FIRST_EFFECT_TRACK - 2;
    wr8(zVoiceBit, 0x80);
    no_track = rd16(SongHeader + 2);
    wr16(zTemp, no_track);
    do {
        u16 start = rd16(zTrackPos + track);

        if (start != rd16(zTemp)) {
            set_bits(zMusicVoices, rd8(zVoiceBit));
            start += rd16(zSongOffset);
            wr16(zTrackPos + track, start);
            ResetTrack(track);
            wr8(vExpression + track, 0xFF);
        }
        track -= 2;
    } while (shift_down(zVoiceBit) >> 1 != 0);
    wr8(zVolumeChanged, 0);
}

/*
 * @routine SPC:0BE6 StartSong
 * WHAT IT DOES: Silences everything, takes the song the S-CPU sends, and starts it, or
 * goes on with the song kept aside when that is the one asked for.
 * HOW: Keys every voice off. A new echo delay is begun by StartEchoChange, so that the
 * time the upload takes counts as waiting. ReceiveTransfer takes the samples and the
 * sequences; effects, fast forward and the song's level are dropped. A kept song comes
 * back through RestoreSong: its noise frequency, instruments and pitches are written
 * again, its volumes start at 0, every wait is one tick longer, since the song was kept
 * inside a tick, and the voices that sounded are keyed on again. If it had no voice
 * left, and for any other song, everything starts fresh: eight track addresses from the
 * header's chosen set, each moved by where the data lies less where it was written for;
 * an address equal to the header's end stands for no track. What is left of the echo's
 * wait follows, then the echo, noise and pitch modulation switches; the stack is
 * emptied, and MainLoop starts again.
 * WAITS: for the S-CPU's upload, and for the echo to go round at a new delay.
 * Entry: X the command; zSongPart, zParam1 the song, zParam2 its volume, zParam2 + 1 the
 * echo delay. Exit: to MainLoop.
 */
void StartSong(u8 command)
{
    u8 delay, song;

    WriteDsp(DSP_KEY_OFF, ALL);
    copy8(zSong, zParam1);
    copy8(zSongVolume, zParam2);
    delay = rd8(zParam2 + 1) & 0x0F;
    if (delay != rd8(zEchoDelay)) {
        wr8(zEchoDelay, delay);
        set_bits(zModeFlags, MODE_ECHO_WAIT);
        set_bits(zModeFlags, MODE_ECHO_FIRST_WAIT);
        StartEchoChange();
    }
    ReceiveTransfer(command);

    wr8(zEffectVoices, 0);
    clear_bits(zModeFlags, MODE_FAST);
    wr16(zSongLevel, 0);
    wr8(zPitchChanged, 0);

    song = rd8(zSong);
    if (rd8(zSavedSong) == song) {
        RestoreSong();
        if (rd8(zMusicVoices) != 0)
            resume_song();
        else
            begin_song();
    } else {
        begin_song();
    }

    if (rd8(zModeFlags) & MODE_ECHO_WAIT) {
        if (rd8(zModeFlags) & MODE_ECHO_FIRST_WAIT) {
            WaitEchoTime(zEchoDelayOld);
            wr8(zEchoWaited, 0);
            FinishEchoDelay();
        }
        WaitEchoTime(zEchoDelay);
        clear_bits(zModeFlags, MODE_ECHO_WAIT);
    }
    copy8(zEchoOn, zMusicEcho);
    copy8(zNoiseOn, zMusicNoise);
    copy8(zPitchModOn, zMusicPitchMod);
    (void)rd8(COUNTER0);
}

/*
 * @routine SPC:0CF6 ResetTrack
 * WHAT IT DOES: Makes a track ready for a new sequence: no loops, slides, vibrato,
 * tremolo or pan loop, no detune or transposition.
 * HOW: The loop slot before its first, zeros, a vibrato range that hardly moves the
 * pitch, and a wait of one tick, so the next tick reads the sequence.
 * WAITS: no.
 * Entry: X the track. Exit: X and Y kept.
 */
void ResetTrack(u8 track)
{
    wr8(zLoopDepth + track, (u8)(track << 1));
    wr8(vSlideInterval + track, 0);
    wr16(vSlideStep + track, 0);
    wr8(vSlideStepLow + track, 0);
    wr8(vVibratoDepth + track, 0);
    wr8(vTremoloDepth + track, 0);
    wr8(vPanLoopDepth + track, 0);
    wr16(vPanLoopLevel + track, 0);
    wr8(vDetune + track, 0);
    wr8(vTranspose + track, 0);
    wr8(vVibratoRange + track, 0);
    wr8(zTrackWait + track, 1);
    wr8(vVibratoRange + 1 + track, PITCH_ONLY);
}

/*
 * @routine SPC:0D29 AnswerSong
 * WHAT IT DOES: Answers a song command, and drops it when that song is already playing,
 * so that the music goes on where it is.
 * HOW: Runs before the command's own routine. Port 1 answers with the song's number, or
 * with $FF when it is playing now, port 0 with the command. In the second case the way
 * to the command's routine is dropped off the stack, the S-CPU's next word is waited for
 * and thrown away.
 * WAITS: for the S-CPU, when the song is playing already.
 * Entry: X the command, zParam1 the song. Exit: X kept; false when the song goes on, and
 * the way back is then RunCommand's.
 */
bool AnswerSong(u8 command)
{
    u8 song = rd8(zParam1);
    u8 playing = rd8(zSongNow);

    wr8(zSongNow, song);
    if (song != playing) {
        wr8(PORT1, song);
        wr8(PORT0, command);
        return true;
    }
    wr8(PORT1, ALREADY_PLAYING);
    wr8(PORT0, command);
    while (rd8(PORT0) == 0)
        ;
    ClearPorts();
    return false;
}

/* Copies the 1.5 KB of per-track words, page by page: the source pointer is at
   from, the other at to. */
static void copy_tracks(u16 to, u16 from)
{
    do {
        u8 at = 0;

        do {
            u8 value = rd8((u16)(rd16(from) + at));

            wr8((u16)(rd16(to) + at), value);
        } while (++at != 0);
        (void)increase(zPointer + 1);
        (void)increase(zPointer2 + 1);
    } while (rd8(zPointer + 1) != SavedTracks >> 8);
}

/* zPointer to the per-track words, zPointer2 to their copy. */
static void point_at_tracks(void)
{
    wr8(zPointer, 0);
    wr8(zPointer + 1, vOctave >> 8);
    wr8(zPointer2, 0);
    wr8(zPointer2 + 1, SavedTracks >> 8);
}

/*
 * @routine SPC:13A9 SaveSong
 * WHAT IT DOES: Keeps the song now playing aside, so the one that is about to start (a
 * battle's) can give way to it again.
 * HOW: Copies the driver's per-track words, the first 128 bytes of the zero page and the
 * first 144 of page one to the top of memory. Any song kept before is lost.
 * WAITS: no.
 * Entry: zSong the song. Exit: X kept.
 */
void SaveSong(void)
{
    u8 at;

    copy8(zSavedSong, zSong);
    point_at_tracks();
    copy_tracks(zPointer2, zPointer);

    (void)decrease16(zPointer2);
    for (at = ZERO_PAGE_KEPT; at != 0; at--) {
        u8 value = rd8((u16)(zSongOffset - 1 + at));

        wr8((u16)(rd16(zPointer2) + at), value);
    }
    (void)increase(zPointer2 + 1);
    for (at = PAGE_ONE_KEPT; at != 0; at--) {
        u8 value = rd8(vEchoFilterStep - 1 + at);

        wr8((u16)(rd16(zPointer2) + at), value);
    }
}

/*
 * @routine SPC:13E5 RestoreSong
 * WHAT IT DOES: Brings back the song SaveSong kept, and fades it in.
 * HOW: Copies everything back, then sets up a fade of the S-CPU's music volume from $10
 * to full in 16 steps. No song is kept from here on.
 * WAITS: no.
 * Entry: nothing. Exit: X kept.
 */
void RestoreSong(void)
{
    u8 at;

    wr8(zSavedSong, NO_SONG);
    point_at_tracks();
    copy_tracks(zPointer, zPointer2);

    (void)decrease16(zPointer2);
    for (at = ZERO_PAGE_KEPT; at != 0; at--) {
        u8 value = rd8((u16)(rd16(zPointer2) + at));

        wr8((u16)(zSongOffset - 1 + at), value);
    }
    (void)increase(zPointer2 + 1);
    for (at = PAGE_ONE_KEPT; at != 0; at--) {
        u8 value = rd8((u16)(rd16(zPointer2) + at));

        wr8(vEchoFilterStep - 1 + at, value);
    }

    wr8(vLayerFadeTime, RESTORE_STEPS);
    wr8(vLayerVolume, 0);
    wr16(vLayerVolumeStep, RESTORE_STEP);
    wr8(vLayerVolume + 1, RESTORE_FROM);
}
