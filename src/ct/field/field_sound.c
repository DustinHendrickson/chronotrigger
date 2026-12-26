/* What the map itself asks of the sound program: a place's music, doors and chests, and the change of
   music around a battle. */
#include "ct.h"

enum {
    PLAY_SONG = 0x10,
    RESUME_SONG = 0x11,
    PLAY_BATTLE_SONG = 0x14,
    PLAY_EFFECT = 0x19,
    SIGNAL_SONG = 0x70,        /* the song goes on and is only told a number */
    MUSIC_VOLUME = 0x81,       /* a time and the volume to reach in it */
    UPPER_EFFECT_VOLUME = 0x82,
    LOWER_EFFECT_VOLUME = 0x83,
    MUSIC_GOES_ON = 0x40,      /* in the battle's second byte of flags */
    LOSING_IS_ALLOWED = 0x20,
    BATTLE_LOST = 1
};

/* A command with one value. */
static void command_1(u8 command, u8 first)
{
    wr8(sound_value_1, first);
    wr8(sound_command, command);
    SoundDoorRequest();
}

/* With two. */
static void command_2(u8 command, u8 first, u8 second)
{
    wr8(sound_value_1, first);
    wr8(sound_value_2, second);
    wr8(sound_command, command);
    SoundDoorRequest();
}

/* With three. */
static void command_3(u8 command, u8 first, u8 second, u8 third)
{
    wr8(sound_value_1, first);
    wr8(sound_value_2, second);
    wr8(sound_value_3, third);
    wr8(sound_command, command);
    SoundDoorRequest();
}

/*
 * @routine C0:1B53 FieldStartMusic
 * WHAT IT DOES: Starts the music of the place that is being entered.
 * HOW: The place's record names the song; a number with the top bit set leaves the music as it is. The
 * music's volume is set to full first. If the flag for keeping the music is set, the song that was
 * playing is asked for again.
 * WAITS: only as the sound commands do.
 * Entry: the record's offset, in work RAM. Exit: nothing.
 */
void FieldStartMusic(void)
{
    u8 song;

    if (rd8(battle_song_off) != 0) {
        song = rd8(song_playing);
    } else {
        command_3(MUSIC_VOLUME, 0, 0xFF, 0xFF);
        song = rd8(place_records + rd16(place_record_offset));
        if (song & 0x80) {
            return;
        }
        wr8(song_playing, song);
    }
    command_1(PLAY_SONG, song);
}

/*
 * @routine C0:1B90 FieldPlayDoorSound
 * WHAT IT DOES: Plays the sound of an opening door.
 * HOW: The number of the sound is in work RAM, so a place can have its own.
 * WAITS: only as the sound commands do.
 * Entry: nothing. Exit: nothing.
 */
void FieldPlayDoorSound(void)
{
    FieldPlaySoundAtLeader(rd8(door_sound));
}

/*
 * @routine C0:1B92 FieldPlaySoundAtLeader
 * WHAT IT DOES: Plays a sound that comes from where the party's leader stands on the screen.
 * HOW: The leader's pixel column, its low byte, is the place between left and right.
 * WAITS: only as the sound commands do.
 * Entry: a: the sound's number. Exit: nothing.
 */
void FieldPlaySoundAtLeader(u8 a)
{
    wr8(sound_value_1, a);
    wr8(sound_value_2, rd8(object_screen_x + rd16(leader_object)));
    wr8(sound_command, PLAY_EFFECT);
    SoundDoorRequest();
}

/*
 * @routine C0:1BA7 FieldPlayChestSound
 * WHAT IT DOES: Plays the sound of an opening treasure chest.
 * HOW: The number of the sound is in work RAM, so a place can have its own.
 * WAITS: only as the sound commands do.
 * Entry: nothing. Exit: nothing.
 */
void FieldPlayChestSound(void)
{
    FieldPlaySoundAtLeader(rd8(chest_sound));
}

/*
 * @routine C0:1BAB FieldStartBattleMusic
 * WHAT IT DOES: Changes from the place's music to the battle's.
 * HOW: Usually the battle song is played with a command of its own, which lets the place's song be taken
 * up again later. A battle whose flags keep the music only signals the song that a battle has begun.
 * WAITS: only as the sound commands do.
 * Entry: nothing. Exit: nothing.
 */
void FieldStartBattleMusic(void)
{
    if (rd8(battle_options) & MUSIC_GOES_ON) {
        command_1(SIGNAL_SONG, 1);
        return;
    }
    wr8(song_change_mark, 0xFF);
    command_1(PLAY_BATTLE_SONG, rd8(battle_song));
}

/* The two pairs of voices for effects go back to full volume. */
static void effects_full(void)
{
    command_2(UPPER_EFFECT_VOLUME, 0, 0xFF);
    command_2(LOWER_EFFECT_VOLUME, 0, 0xFF);
}

/*
 * @routine C0:1BE6 FieldBringMusicBack
 * WHAT IT DOES: Changes the music after a battle: back to the place's song, or to the song of defeat.
 * HOW: The music is silenced at once, the other song is started, and the volume rises again. The place's
 * song is taken up where it was left. After a lost battle that is not allowed, song $26 is played instead
 * and rises more slowly. When the battle kept the music, the song is only told that the battle is over.
 * The original takes the data bank and the direct page back from the stack in the wrong order, so both
 * come back wrong; its caller has put away its own.
 * WAITS: only as the sound commands do.
 * Entry: nothing. Exit: nothing.
 */
void FieldBringMusicBack(void)
{
    enum { SONG_OF_DEFEAT = 0x26 };

    if (rd8(battle_result) == BATTLE_LOST && !(rd8(battle_options) & LOSING_IS_ALLOWED)) {
        wr8(song_change_mark, 0);
        command_3(MUSIC_VOLUME, 0, 0, 0xFF);
        command_1(PLAY_BATTLE_SONG, SONG_OF_DEFEAT);
        command_3(MUSIC_VOLUME, 0x80, 0xFF, 0xFF);
        effects_full();
        return;
    }
    if (rd8(battle_options) & MUSIC_GOES_ON) {
        command_1(SIGNAL_SONG, 0);
        return;
    }
    wr8(song_change_mark, 0);
    command_3(MUSIC_VOLUME, 0, 0, 0xFF);
    command_1(RESUME_SONG, rd8(song_playing));
    command_3(MUSIC_VOLUME, 0x40, 0xFF, 0xFF);
    effects_full();
}
