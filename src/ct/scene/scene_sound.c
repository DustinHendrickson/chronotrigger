/* The scenes' way to the sound program: the start of a piece of music, and commands that wait for their
   answer. */
#include "ct.h"

enum {
    SOUND_MUSIC = 0x10,
    TRIES = 0x0400
};

/*
 * @routine 7E:375F SceneStartMusic
 * WHAT IT DOES: Starts a piece of music when a scene is set up.
 * HOW: Notes it both as wanted and as started, so that the frame's work does not start it again, and gives
 * the command.
 * WAITS: no.
 * Entry: music the piece. Exit: nothing.
 */
void SceneStartMusic(u8 music)
{
    wr8(scene_music, music);
    wr8(scene_music_started, music);
    wr8(sound_value_1, music);
    wr8(sound_command, SOUND_MUSIC);
    wr16(sound_value_2, 0xFFFF);
    SoundDoorRequest();
}

/*
 * @routine 7E:377A SceneSoundDirectEntry
 * WHAT IT DOES: The door through which the pause gives its sound command.
 * HOW: A call to the routine below.
 * WAITS: for the sound program's answer.
 * Entry: the command in work RAM. Exit: the last carry, always set.
 */
bool SceneSoundDirectEntry(void)
{
    return SceneSoundDirect().c;
}

/*
 * @routine 7E:377E SceneSoundDirect
 * WHAT IT DOES: Gives a command straight to the sound program, past the sound system.
 * HOW: Puts its four bytes on the ports, the order itself last, and looks until the first port shows it back;
 * after 1024 looks it puts them there again.
 * WAITS: for the sound program's answer.
 * Entry: the command in work RAM. Exit: the order, carry set.
 */
struct r_a8_c SceneSoundDirect(void)
{
    for (;;) {
        u8 order;

        wr8(APUIO3, rd8(sound_value_3));
        wr8(APUIO2, rd8(sound_value_2));
        wr8(APUIO1, rd8(sound_value_1));
        order = rd8(sound_command);
        wr8(APUIO0, order);
        for (int left = TRIES; left != 0; left--) {
            if (order == rd8(APUIO0)) {
                return (struct r_a8_c){ order, true };
            }
        }
    }
}
