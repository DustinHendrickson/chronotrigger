/* The vertical blank of the scene program: its interrupts, the joypads, the pause and the change of music. */
#include "ct.h"

enum {
    FRAME_NMI_AT = VER(0x08B3, 0x08F4),
    BUSY_NMI_AT = VER(0x08C9, 0x090A),  /* put in its place while a frame's work is going on */
    LIGHT_OFF = 0x80,
    PADS_BUSY = 0x01,
    TASK_LIST_BYTES = 0x20,
    NO_MUSIC = 0x20,                    /* the scene's number, bit 5 */
    SOUND_MUSIC = 0x10,
    RESET_BUTTONS = 0x3030,             /* L, R, Start and Select, and nothing else */
    START_BUTTON = 0x10
};

/*
 * @routine C3:08B3 SceneFrameNmi
 * WHAT IT DOES: The scenes' frame interrupt: runs the frame's work, then changes the music if another is
 * wanted.
 * HOW: Calls the two in turn; the original keeps all registers.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFrameNmi(void)
{
    (void)SceneFrameWork();
    SceneChangeMusic();
}

/*
 * @routine C3:08C9 SceneBusyNmi
 * WHAT IT DOES: The frame interrupt while the work of the frame before still goes on: it lets this frame
 * pass.
 * HOW: Reading the register answers the interrupt.
 * WAITS: no.
 * Entry: anything, not used. Exit: nothing.
 */
void SceneBusyNmi(u8 anything)
{
    (void)anything;
    (void)rd8(RDNMI);
}

/*
 * @routine C3:08D0 SceneFrameWork
 * WHAT IT DOES: The work of one frame of a scene: first what must happen in the vertical blank, then the
 * moving things.
 * HOW: With the light off it runs the list of vertical blank tasks, unless the scene is paused, then sets the
 * line transfers and the light for the new frame (0 counts as off), counts the frame and copies the list of
 * frame tasks to the one that is run, so that a task may change the list. After the joypads it runs that
 * list; if paused, it halves the light instead. Meanwhile the frame interrupt points at a handler that does
 * nothing. If the scene keeps interrupts on, they are let in again at the start.
 * WAITS: for the joypads to be read, by the routine it calls.
 * Entry: nothing. Exit: the last carry.
 */
bool SceneFrameWork(void)
{
    bool carry;
    u8 light;

    carry = rd8(RDNMI) == 0;
    wr8(HDMAEN, 0);
    wr16(blank_interrupt_jump + 1, BUSY_NMI_AT);
    (void)rd8(scene_number);
    wr8(INIDISP, LIGHT_OFF);
    if (rd8(scene_paused) == 0) {
        SceneRunBlankTasks(carry);
    }
    wr8(HDMAEN, rd8(line_table_channels));
    light = rd8(screen_brightness);
    wr8(INIDISP, light != 0 ? light : LIGHT_OFF);
    (void)inc16(frame_count);
    move_up(frame_tasks_running, frame_tasks, TASK_LIST_BYTES);
    carry = SceneReadPads(LO(frame_tasks_running + TASK_LIST_BYTES));
    if (rd16(scene_paused) != 0) {
        light = rd8(screen_brightness);
        carry = light & 1;
        light >>= 1;
        wr8(INIDISP, light != 0 ? light : LIGHT_OFF);
    } else {
        carry = SceneRunFrameTasks(PTR(frame_tasks_running + TASK_LIST_BYTES), carry);
    }
    wr16(blank_interrupt_jump + 1, FRAME_NMI_AT);
    return carry;
}

/*
 * @routine C3:0945 SceneIdleIrq
 * WHAT IT DOES: A line interrupt that does nothing. Nothing found points at it.
 * HOW: Reading the register answers the interrupt.
 * WAITS: no.
 * Entry: anything, not used. Exit: nothing.
 */
void SceneIdleIrq(u8 anything)
{
    (void)anything;
    (void)rd8(TIMEUP);
}

/*
 * @routine C3:09A4 SceneChangeMusic
 * WHAT IT DOES: Starts another piece of music when the scene has asked for one.
 * HOW: Compares the piece wanted with the one last started. Nothing is done while a sound command is under
 * way or in a scene that leaves the music alone.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneChangeMusic(void)
{
    u8 wanted;

    if (rd8(scene_without_sound) != 0 || rd8(scene_number) & NO_MUSIC) {
        return;
    }
    wanted = rd8(scene_music);
    if (wanted == rd8(scene_music_started)) {
        return;
    }
    wr8(scene_music_started, wanted);
    (void)inc8(scene_without_sound);
    wr8(sound_command, SOUND_MUSIC);
    wr8(sound_value_1, rd8(scene_music));
    wr16(sound_value_2, 0xFFFF);
    SoundDoorRequest();
    wr8(scene_without_sound, 0);
}

/*
 * @routine C3:0A8E SceneReadPads
 * WHAT IT DOES: Reads the joypad, restarts the game on L, R, Start and Select, and pauses the race with
 * Start.
 * HOW: The restart needs exactly those four buttons and can be switched off by the scene. Where the scene
 * allows a pause, each new press of Start turns it on or off, with a sound command for either; a mark keeps a
 * held button from counting twice.
 * WAITS: for the hardware to have read the joypads, and for the sound program to take a pause command.
 * Entry: list the low byte of where the task list ends, handed on to the restart. Exit: the last carry.
 */
bool SceneReadPads(u8 list)
{
    bool carry;
    u16 buttons, paused;

    while (rd8(HVBJOY) & PADS_BUSY) {
    }
    buttons = rd16(JOY1L);
    wr16(pad_buttons, buttons);
    carry = buttons >= RESET_BUTTONS;
    if (buttons == RESET_BUTTONS && rd8(reset_by_buttons_off) == 0) {
        wr8(INIDISP, LIGHT_OFF);
        wr8(NMITIMEN, 0);
        wr8(HDMAEN, 0);
        SystemReset(list);
        return carry;
    }
    if (rd16(scene_can_pause) == 0) {
        return carry;
    }
    if ((rd16(pad_buttons + 1) & START_BUTTON) == 0) {
        wr16(pause_button_down, 0);
        return carry;
    }
    if (rd16(pause_button_down) != 0) {
        return carry;
    }
    (void)inc16(pause_button_down);
    paused = (u16)(rd16(scene_paused) + 1) & 1;
    wr16(scene_paused, paused);
    if (paused) {
        wr16(sound_command, 0x00F2);
    } else {
        wr16(sound_command, 0x4418);
        wr16(sound_value_2, 0x0080);
    }
    return SceneSoundDirectEntry();
}
