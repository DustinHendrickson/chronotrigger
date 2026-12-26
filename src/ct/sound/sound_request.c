/* The game's requests to the sound program: four bytes in work RAM, and who looks after which. */
#include "ct.h"

/*
 * @routine C7:0004 SoundDoorRequest
 * WHAT IT DOES: Door for all of the game's sound: carries out the request at $7E:1E00.
 * HOW: A jump at a fixed place at the head of the bank.
 * WAITS: for the sound program, as the request needs.
 * Entry: the request, four bytes. Exit: nothing.
 */
void SoundDoorRequest(void)
{
    SoundRequest();
}

/*
 * @routine C7:0140 SoundRequest
 * WHAT IT DOES: Carries out the sound request at $7E:1E00, with every register kept for the caller.
 * HOW: Saves the registers, turns to its own direct page at $1E00 and data bank 0, and goes on into the
 * choice. The registers are pulled again where every path ends.
 * WAITS: for the sound program, as the request needs.
 * Entry: the request, four bytes. Exit: nothing.
 */
void SoundRequest(void)
{
    /* The saved Y, X and A, which go back as they were; nothing looks at them on the way. */
    SoundTakeRequest(0, 0, 0);
}

/*
 * @routine C7:0155 SoundTakeRequest
 * WHAT IT DOES: Looks at the command of a sound request and hands it to the routine for its kind.
 * HOW: Nothing is done while a song is being loaded. $10 to $17 go through a table: $10, $11, $14 and $15
 * play a song, the others do nothing. $18 to $2F (effects) and $80 up (settings) are sent as they are. $30 to
 * $3F are short for a song at full volume. $70 loads another set of effects and $71 another sample into the
 * song that plays. All others do nothing.
 * WAITS: for the sound program, as the request needs.
 * Entry: the request; the caller's Y, X and A, saved before. Exit: nothing.
 */
void SoundTakeRequest(u16 s1, u16 s2, u16 s3)
{
    enum { SONGS = 0x10, PLAIN = 0x18, SHORT_SONGS = 0x30, SHORT_SONGS_END = 0x40 };
    enum { EFFECT_SET = 0x70, OTHER_SAMPLE = 0x71, SETTINGS = 0x80 };
    u8 command;

    if ((rd8(sound_song_loading) & 0x80) == 0) {
        SoundRequestDone(s1, s2, s3);
        return;
    }
    command = rd8(sound_command);
    if (command >= SETTINGS) {
        SoundSendCommand(s1, s2, s3);
    } else if (command < SONGS) {
        SoundRequestDone(s1, s2, s3);
    } else if (command < PLAIN) {
        SoundSongRequestTable((u16)((command & 0x0F) * 2), s1, s2, s3);
    } else if (command < SHORT_SONGS) {
        SoundSendCommand(s1, s2, s3);
    } else if (command < SHORT_SONGS_END) {
        SoundSongByNumber(command, s1, s2, s3);
    } else if (command == EFFECT_SET) {
        SoundChangeEffects(s1, s2, s3);
    } else if (command == OTHER_SAMPLE) {
        SoundOtherSample(s1, s2, s3);
    } else {
        SoundRequestDone(s1, s2, s3);
    }
}

/*
 * @routine C7:0192 SoundRequestDone
 * WHAT IT DOES: The end of every sound request: marks it as done and gives the caller its registers back.
 * HOW: Clears the command, so that the same request is not carried out twice, and pulls what was pushed at
 * the start.
 * WAITS: no.
 * Entry: the caller's Y, X and A. Exit: nothing; every register is as the caller had it.
 */
void SoundRequestDone(u16 s1, u16 s2, u16 s3)
{
    (void)s1;
    (void)s2;
    (void)s3;
    wr8(sound_command, 0);
}

/*
 * @routine C7:061C SoundSendCommand
 * WHAT IT DOES: Sends a command that needs no data with it: an effect, a fade, a setting.
 * HOW: Parameters go into ports 3, 2 and 1, then the command into port 0. When no answer has come after 1024
 * looks all is sent again, unless the command has become 0 meanwhile. After $FC, another echo delay, the
 * limit of the samples is worked out again and samples the longer echo buffer has overwritten are forgotten.
 * WAITS: until the sound program has answered.
 * Entry: the request; the caller's Y, X and A. Exit: nothing.
 */
void SoundSendCommand(u16 s1, u16 s2, u16 s3)
{
    enum { TRIES = 0x0400, ECHO_DELAY = 0xFC };
    u8 command;
    bool answered;

    do {
        u16 tries = TRIES;

        wr8(APUIO3, rd8(sound_value_3));
        wr8(APUIO2, rd8(sound_value_2));
        wr8(APUIO1, rd8(sound_value_1));
        command = rd8(sound_command);
        wr8(APUIO0, command);
        do {
            answered = rd8(APUIO0) == command;
            tries--;
        } while (!answered && tries != 0);
    } while (!answered && rd8(sound_command) != 0);

    if (answered && command == ECHO_DELAY) {
        u8 delay = rd8(sound_value_1) & 0x0F;

        if (delay != rd8(sound_echo_delay)) {
            SoundEchoDelay(delay);
        }
    }
    SoundRequestDone(s1, s2, s3);
}

/*
 * @routine C7:071D SoundSongByNumber
 * WHAT IT DOES: Commands $30 to $3F: turns the short form into the full request for one of the first sixteen
 * songs.
 * HOW: A table gives the four bytes of the request; then the choice begins anew with them.
 * WAITS: for the sound program, as playing a song does.
 * Entry: the command; the caller's Y, X and A. Exit: nothing.
 */
void SoundSongByNumber(u8 command, u16 s1, u16 s2, u16 s3)
{
    u16 entry = (u16)((command & 0x0F) * 4);

    wr16(sound_value_2, rd16(sound_short_songs + 2 + entry));
    wr16(sound_command, rd16(sound_short_songs + entry));
    SoundTakeRequest(s1, s2, s3);
}

/*
 * @routine C7:0734 SoundSongKeepsOther
 * WHAT IT DOES: Sees to it that songs of a list keep the song before them aside: $10 becomes $14, $11 becomes
 * $15.
 * HOW: Looks the song up in a list that ends with a byte from $80 up. In this game the list is empty.
 * Commands from $14 up have the bit already.
 * WAITS: no.
 * Entry: the request. Exit: the command may have bit 2.
 */
void SoundSongKeepsOther(void)
{
    enum { KEEP_ASIDE = 0x04, KEEPING_ALREADY = 0x14 };

    if (rd8(sound_command) < KEEPING_ALREADY) {
        u16 i = 0;

        for (;;) {
            u8 song = rd8(sound_songs_keeping_other + i);

            if (song & 0x80) {
                return;
            }
            if (song == rd8(sound_value_1)) {
                break;
            }
            i++;
        }
    }
    set8(sound_command, KEEP_ASIDE);
}

/*
 * @routine C7:09FD SoundEchoDelay
 * WHAT IT DOES: Notes another echo delay and what it leaves for the samples.
 * HOW: The echo buffer ends at $F100 and takes 2 KB for each step of the delay; where it begins is the
 * samples' limit. Samples beyond it are then forgotten.
 * WAITS: no.
 * Entry: the delay, 0 to 15. Exit: nothing.
 */
void SoundEchoDelay(u8 delay)
{
    enum { MEMORY_END = 0xF1 };

    wr8(sound_echo_delay, delay);
    wr8(sound_sample_limit, (u8)(MEMORY_END - (u8)(delay * 8)));
    SoundForgetSamples();
}

/*
 * @routine C7:0A12 SoundForgetSamples
 * WHAT IT DOES: Forgets the samples that the echo buffer has overwritten.
 * HOW: Looks for the first sample whose end lies at or beyond the limit; this one and all behind it lose
 * number, length and place, so that they are sent again when a song needs them.
 * WAITS: no.
 * Entry: the limit. Exit: the record is right again.
 */
void SoundForgetSamples(void)
{
    enum { SLOTS_END = 16 * 2 };
    u16 i = 0;

    for (;;) {
        u8 end = rd8(sound_slot_places + 3 + i);

        if (end == 0) {
            return;
        }
        if (end >= rd8(sound_sample_limit)) {
            break;
        }
        i += 2;
        if (i == SLOTS_END) {
            return;
        }
    }
    do {
        wr8(sound_slot_samples + i, 0);
        wr8(sound_slot_lengths + i, 0);
        wr8(sound_slot_places + 2 + i, 0);
        i++;
    } while (i != SLOTS_END);
}
