/* Event commands for music and sound effects. */
#include "ct.h"

/* The sound program's commands used here. */
enum {
    SOUND_PLAY_MUSIC = 0x10,
    SOUND_PLAY_EFFECT = 0x18,
    SOUND_MUSIC_VOLUME = 0x81,  /* these three: a time, and the volume to reach in it */
    SOUND_UPPER_EFFECTS = 0x82,
    SOUND_LOWER_EFFECTS = 0x83,
    MIDDLE = 0x80               /* between left and right */
};

static u8 operand(u16 command, u8 n)
{
    return rd8(script_data + (u16)(command + n));
}

/* The command is done, and so is the object for this frame. The next command's place lies in the byte
   before it. */
static struct r_x16_y8_c done(u16 command)
{
    u16 last = rd16(script_position_kept);

    return (struct r_x16_y8_c){ (u16)(last + 1), (u8)(command + 1), false };
}

/*
 * @routine C0:3C11 EventPlayEffect
 * WHAT IT DOES: Event command $E8: plays a sound effect.
 * HOW: Hands the number to the sound bank, with the place between left and right set to the middle.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
 * this frame.
 */
struct r_x16_y8_c EventPlayEffect(u16 y)
{
    wr16(script_position_kept, (u16)(y + 1));
    wr8(sound_value_1, operand(y, 1));
    wr8(sound_value_2, MIDDLE);
    wr8(sound_command, SOUND_PLAY_EFFECT);
    SoundDoorRequest();
    return done(y);
}

/*
 * @routine C0:3C2F EventPlayMusic
 * WHAT IT DOES: Event command $EA: starts a piece of music.
 * HOW: Notes the number as that of the music playing, and hands it to the sound bank.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
 * this frame.
 */
struct r_x16_y8_c EventPlayMusic(u16 y)
{
    u8 music = operand(y, 1);

    wr8(song_playing, music);
    wr8(sound_value_1, music);
    wr8(sound_command, SOUND_PLAY_MUSIC);
    wr16(script_position_kept, (u16)(y + 1));
    SoundDoorRequest();
    return done(y);
}

/*
 * @routine C0:3C4C EventMusicVolume
 * WHAT IT DOES: Event command $EB: changes the volume of the music, over some time.
 * HOW: The command's two bytes are the time and the volume to reach. Both pairs of effect voices are set
 * to full volume at once after it.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
 * this frame.
 */
struct r_x16_y8_c EventMusicVolume(u16 y)
{
    wr8(sound_value_1, operand(y, 1));
    wr8(sound_value_2, operand(y, 2));
    wr8(sound_value_3, 0xFF);
    wr8(sound_command, SOUND_MUSIC_VOLUME);
    wr16(script_position_kept, (u16)(y + 2));
    SoundDoorRequest();
    wr8(sound_value_1, 0);
    wr8(sound_value_2, 0xFF);
    wr8(sound_command, SOUND_UPPER_EFFECTS);
    SoundDoorRequest();
    wr8(sound_value_1, 0);
    wr8(sound_value_2, 0xFF);
    wr8(sound_command, SOUND_LOWER_EFFECTS);
    SoundDoorRequest();
    return done(y);
}

/*
 * @routine C0:3C98 EventSoundCommand
 * WHAT IT DOES: Event command $EC: sends any command to the sound bank.
 * HOW: The command's three bytes are the sound command and its first two values.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
 * this frame.
 */
struct r_x16_y8_c EventSoundCommand(u16 y)
{
    wr8(sound_command, operand(y, 1));
    wr8(sound_value_1, operand(y, 2));
    wr8(sound_value_2, operand(y, 3));
    wr16(script_position_kept, (u16)(y + 4));
    SoundDoorRequest();
    return (struct r_x16_y8_c){ rd16(script_position_kept), (u8)(y + 1), false };
}

/*
 * @routine C0:3CBC EventWaitMusicFade
 * WHAT IT DOES: Event command $ED: waits until the music's change of volume is over.
 * HOW: The sound program says in the second port how many steps are left.
 * WAITS: for the sound program, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again or the next one, carry clear.
 */
struct r_x16_c EventWaitMusicFade(u16 y)
{
    if (rd8(APUIO1) == 0) {
        y++;
    }
    return (struct r_x16_c){ y, false };
}

/*
 * @routine C0:3CC5 EventWaitMusic
 * WHAT IT DOES: Event command $EE: waits until the music is over.
 * HOW: The sound program says in the low four bits of the fourth port which voices the music still uses.
 * WAITS: for the sound program, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again or the next one, carry clear.
 */
struct r_x16_c EventWaitMusic(u16 y)
{
    if ((rd8(APUIO3) & 0x0F) == 0) {
        y++;
    }
    return (struct r_x16_c){ y, false };
}
