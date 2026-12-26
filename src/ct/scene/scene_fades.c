/* The scenes' fades: tasks that take the light up or down a step at a time and then end themselves. */
#include "ct.h"

enum {
    FULL_LIGHT = 0x0F,
    SOUND_VOLUME = 0x81,
    SOUND_SILENCE = 0xF0,
    FADE_WITH_SOUND = 0x34C2    /* where the task lies that goes on after the music's fade has begun */
};

/* True once every few frames, when the light is to take its next step. */
static bool step_due(void)
{
    if (dec8(scene_fade_frames + 1) != 0) {
        return false;
    }
    wr8(scene_fade_frames + 1, rd8(scene_fade_frames));
    return true;
}

/*
 * @routine 7E:347A SceneFadeIn
 * WHAT IT DOES: A frame task: brings the light up from black to full.
 * HOW: One step every few frames; at full light it takes itself off the list.
 * WAITS: no.
 * Entry: list carried through; task its place in the list. Exit: the same, and whether the task ended itself.
 */
struct r_y16_drop SceneFadeIn(u16 list, u16 task)
{
    if (step_due()) {
        (void)inc8(screen_brightness);
        if (rd8(screen_brightness) == FULL_LIGHT) {
            return (struct r_y16_drop){ SceneEndFrameTask(list, task), true };
        }
    }
    return (struct r_y16_drop){ list, false };
}

/*
 * @routine 7E:3495 SceneFadeOut
 * WHAT IT DOES: A frame task: takes the light down to black.
 * HOW: One step every few frames; at black it takes itself off the list.
 * WAITS: no.
 * Entry: list carried through; task its place in the list. Exit: the same, and whether the task ended itself.
 */
struct r_y16_drop SceneFadeOut(u16 list, u16 task)
{
    if (step_due() && dec8(screen_brightness) == 0) {
        return (struct r_y16_drop){ SceneEndFrameTask(list, task), true };
    }
    return (struct r_y16_drop){ list, false };
}

/*
 * @routine 7E:34AB SceneFadeOutWithSound
 * WHAT IT DOES: A frame task: begins the last fade of a scene, picture and music together.
 * HOW: Tells the sound system to take the volume down and puts the task below in its own place.
 * WAITS: no.
 * Entry: list carried through; task its place in the list. Exit: the same, and that the task ended itself.
 */
struct r_y16_drop SceneFadeOutWithSound(u16 list, u16 task)
{
    wr16(sound_value_1, 0x0040);
    wr8(sound_command, SOUND_VOLUME);
    SoundDoorRequest();
    return (struct r_y16_drop){ SceneReplaceFrameTask(FADE_WITH_SOUND, list, task), true };
}

/*
 * @routine 7E:34C2 SceneFadeOutSilence
 * WHAT IT DOES: A frame task: takes the light down to black, stops the music and ends the scene.
 * HOW: One step every few frames; at black it gives the sound command, sets the end mark and takes itself off
 * the list.
 * WAITS: no.
 * Entry: list carried through; task its place in the list. Exit: the same, and whether the task ended itself.
 */
struct r_y16_drop SceneFadeOutSilence(u16 list, u16 task)
{
    if (step_due() && dec8(screen_brightness) == 0) {
        wr8(sound_command, SOUND_SILENCE);
        SoundDoorRequest();
        (void)inc8(scene_over_or_bank_start);
        return (struct r_y16_drop){ SceneEndFrameTask(list, task), true };
    }
    return (struct r_y16_drop){ list, false };
}

/*
 * @routine 7E:34E3 SceneFadeOutAndEnd
 * WHAT IT DOES: A frame task: takes the light down to black and ends the scene; the music goes on.
 * HOW: One step every few frames; at black it sets the end mark and takes itself off the list.
 * WAITS: no.
 * Entry: list carried through; task its place in the list. Exit: the same, and whether the task ended itself.
 */
struct r_y16_drop SceneFadeOutAndEnd(u16 list, u16 task)
{
    if (step_due() && dec8(screen_brightness) == 0) {
        (void)inc8(scene_over_or_bank_start);
        return (struct r_y16_drop){ SceneEndFrameTask(list, task), true };
    }
    return (struct r_y16_drop){ list, false };
}
