/* The menus' own sound effects: a beep for a choice, never more often than every few frames. */
#include "ct.h"

enum {
    PLAY_EFFECT = 0x18,         /* sound command: an effect on the upper pair of voices */
    PLAY_LOWER_EFFECT = 0x19,   /* the same on the lower pair */
    PAN_MIDDLE = 0x80,
    PAUSE_FRAMES = 3
};

/*
 * @routine C2:EACC MenuSoundOne
 * WHAT IT DOES: Plays the menus' effect number 1.
 * HOW: Goes through the common way for the upper pair of voices.
 * WAITS: for the sound program to take the command, if one is sent.
 * Entry: nothing. Exit: nothing.
 */
void MenuSoundOne(void)
{
    (void)MenuSoundPlay(1);
}

/*
 * @routine C2:EAD6 MenuSoundAsked
 * WHAT IT DOES: Plays the effect that a byte of requests asks for: number 6 for bit 1, number 7 for bit 0.
 * HOW: Bit 1 goes first; one request is answered at a time and its bit is cleared. The pause between two
 * effects is cut short. Nothing found calls it.
 * WAITS: for the sound program to take the command, if one is sent.
 * Entry: the request byte. Exit: the answered bit is clear.
 */
void MenuSoundAsked(void)
{
    enum { ASKS_SIX = 2, ASKS_SEVEN = 1 };
    u8 effect;

    wr8(effect_pause, 0);
    if (rd8(target_can_use) & ASKS_SIX) {
        clear8(target_can_use, ASKS_SIX);
        effect = 6;
    } else if (rd8(target_can_use) & ASKS_SEVEN) {
        clear8(target_can_use, ASKS_SEVEN);
        effect = 7;
    } else {
        return;
    }
    (void)MenuSoundPlay(effect);
}

/*
 * @routine C2:EAF9 MenuSoundLowerVoices
 * WHAT IT DOES: Plays an effect at once on the lower pair of effect voices, beside one on the upper pair.
 * HOW: Sets the command for the lower pair and cuts the pause short, then goes the common way.
 * WAITS: for the sound program to take the command.
 * Entry: the effect's number. Exit: nothing.
 */
void MenuSoundLowerVoices(u8 effect)
{
    wr8(sound_command, PLAY_LOWER_EFFECT);
    wr8(effect_pause, 0);
    (void)MenuSoundRequest(effect);
}

/*
 * @routine C2:EB03 MenuSoundPlay
 * WHAT IT DOES: Plays an effect on the upper pair of effect voices, unless one was just played.
 * HOW: Sets the command and goes on into the common part.
 * WAITS: for the sound program to take the command, if one is sent.
 * Entry: the effect's number in the low byte. Exit: as the common part.
 */
u8 MenuSoundPlay(u16 effect)
{
    wr8(sound_command, PLAY_EFFECT);
    return MenuSoundRequest(effect);
}

/*
 * @routine C2:EB08 MenuSoundRequest
 * WHAT IT DOES: Hands the effect to the sound program, but only when three frames have passed since the last.
 * HOW: The countdown that holds effects back is set to 3 with each one played; while it runs the number is
 * still written down but not sent. The effect sounds in the middle.
 * WAITS: for the sound program to take the command, if one is sent.
 * Entry: the effect's number in the low byte; the command is set. Exit: the frames left of the pause, or the
 * pan $80 when the effect was sent.
 */
u8 MenuSoundRequest(u16 effect)
{
    u8 pause;

    wr8(sound_value_1, LO(effect));
    pause = rd8(effect_pause);
    if (pause != 0) {
        return pause;
    }
    wr8(effect_pause, PAUSE_FRAMES);
    wr8(sound_value_2, PAN_MIDDLE);
    SoundDoorRequest();
    return PAN_MIDDLE;
}
