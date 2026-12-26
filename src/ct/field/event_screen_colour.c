/* Event commands for the brightness of the screen, for the colour mixed into it, and for shaking it. */
#include "ct.h"

/* Bits of the main loop's second byte of flags. */
enum { BRIGHTNESS_CHANGING = 0x02, COLOUR_CHANGING = 0x08, COLOUR_CHANGE_WANTED = 0x18 };

/* The colour that is mixed in: the top three bits say into which of red, green and blue, the rest how much.
   */
enum { COLOUR_CHOICE = 0xE0, COLOUR_AMOUNT = 0x1F };

/* What is mixed: all layers and the backdrop; the top bit makes it subtract. */
enum { MIX_ADD = 0x17, MIX_SUBTRACT = 0x97 };

static u8 operand(u16 command, u8 n)
{
    return rd8(script_data + (u16)(command + n));
}

/* The script goes on there at once. */
static struct r_x16_c go_on(u16 at)
{
    return (struct r_x16_c){ at, true };
}

/* The object is done for this frame, and goes on there. */
static struct r_x16_c stop_at(u16 at)
{
    return (struct r_x16_c){ at, false };
}

/*
 * @routine C0:3CD0 EventScreenBrightness
 * WHAT IT DOES: Event command $F0: makes the screen brighter or darker, over some time or at once.
 * HOW: The high four bits are the brightness to reach, the low four the frames from step to step. With 0
 * frames the brightness is set there and then; otherwise the frame loop is asked to do it.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
 */
struct r_x16_c EventScreenBrightness(u16 y)
{
    u8 value = operand(y, 1);
    u8 frames = value & 0x0F;

    wr8(field_scratch_word, value);
    if (frames != 0) {
        wr8(brightness_step_frames, frames);
        wr8(brightness_step_left, frames);
        wr8(brightness_target, rd8(field_scratch_word) >> 4);
        set8(field_requests_done, BRIGHTNESS_CHANGING);
    } else {
        wr8(field_brightness, rd8(field_scratch_word) >> 4);
    }
    return stop_at((u16)(y + 2));
}

/*
 * @routine C0:3CFD EventWaitBrightness
 * WHAT IT DOES: Event command $F2: waits until the brightness has reached its goal.
 * HOW: The frame loop clears the flag when it is done.
 * WAITS: by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again or the next one, carry clear.
 */
struct r_x16_c EventWaitBrightness(u16 y)
{
    if (!(rd8(field_requests_done) & BRIGHTNESS_CHANGING)) {
        y++;
    }
    return stop_at(y);
}

/* The choice of red, green and blue comes from the goal; the amount that is on the screen now stays. */
static void take_colour_choice(void)
{
    u8 amount = rd8(field_fixed_colour) & COLOUR_AMOUNT;

    wr8(field_fixed_colour, amount | rd8(field_scratch_word));
}

/*
 * @routine C0:3D07 EventTintScreen
 * WHAT IT DOES: Event command $F1: mixes a colour into the whole screen, over some time or at once, or
 * takes it away.
 * HOW: The second byte is the colour to reach; 0 takes the colour away and ends the command after two
 * bytes. The low seven bits of the third byte are the frames from step to step, its top bit makes the
 * colour darken instead of lighten. With 0 frames the colour is set at once and the script goes on;
 * otherwise the frame loop is asked to do it.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command; carry clear if the change takes time: the object is
 * done for this frame.
 */
struct r_x16_c EventTintScreen(u16 y)
{
    u8 value = operand(y, 1);
    u8 frames, mix;

    if (value == 0) {
        wr8(fixed_colour_target, COLOUR_CHOICE);
        wr8(field_fixed_colour, COLOUR_CHOICE);
        wr8(field_colour_mixing, rd8(place_colour_mixing));
        return go_on((u16)(y + 2));
    }
    wr8(fixed_colour_target, value);
    wr8(field_scratch_word, value & COLOUR_CHOICE);
    take_colour_choice();
    frames = operand(y, 2);
    mix = (frames & 0x80) ? MIX_SUBTRACT : MIX_ADD;
    frames &= 0x7F;
    if (frames == 0) {
        wr8(field_fixed_colour, rd8(fixed_colour_target));
        wr8(field_colour_mixing, mix);
        return go_on((u16)(y + 3));
    }
    wr8(fixed_colour_step_frames, frames);
    wr8(fixed_colour_step_left, frames);
    wr8(field_colour_mixing, mix);
    wr8(field_scratch_word, rd8(fixed_colour_target) & COLOUR_CHOICE);
    take_colour_choice();
    set8(field_requests_done, COLOUR_CHANGE_WANTED);
    return stop_at((u16)(y + 3));
}

/*
 * @routine C0:3D7A EventWaitTint
 * WHAT IT DOES: Event command $F3: waits until the colour mixed into the screen has reached its goal.
 * HOW: The frame loop clears the flag when it is done.
 * WAITS: by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again or the next one, carry clear.
 */
struct r_x16_c EventWaitTint(u16 y)
{
    if (!(rd8(field_requests_done) & COLOUR_CHANGING)) {
        y++;
    }
    return stop_at(y);
}

/*
 * @routine C0:3D84 EventShakeScreen
 * WHAT IT DOES: Event command $F4: starts or stops the shaking of the screen.
 * HOW: The byte of the command is the switch. Stopping also puts the offset of the shaking back to 0.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry set.
 */
struct r_x16_c EventShakeScreen(u16 y)
{
    u8 on = operand(y, 1);

    wr8(map_shaking, on);
    if (on == 0) {
        wr8(shake_x, 0);
        wr8(shake_y, 0);
    }
    return go_on((u16)(y + 2));
}
