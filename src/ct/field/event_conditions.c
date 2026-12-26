/* Event commands that go on or jump by what is so at the moment: whether an object shows, whether it is on
   the screen, and which buttons are down or have been pressed. A jump's distance is one byte, counted from
   that byte itself. */
#include "ct.h"

/* Joypad bits. The field reads the pad both as it is (the two bytes the hardware gives) and with the
   player's own settings worked in, where a button stands for what it does. */
enum {
    PAD_A = 0x80, PAD_X = 0x40, PAD_L = 0x20, PAD_R = 0x10,
    PAD_B = 0x08, PAD_Y = 0x04,
    ACT_CONFIRM = 0x80, ACT_DASH = 0x02
};

/* The distance of a jump, taken from the byte that holds it. */
static u16 jump_from(u16 at)
{
    wr16(field_scratch_word, rd8(script_data + at));
    return (u16)(at + rd16(field_scratch_word));
}

/* Goes on after a condition that holds, or jumps if it does not. `y` is the position of the distance. */
static struct r_x16_y8_c go_on_if(bool holds, u16 y)
{
    struct r_x16_c next;

    if (holds) {
        return EventSkipJump(y);
    }
    next = EventJumpFrom(y);
    return (struct r_x16_y8_c){ next.x, LO(y), next.c };
}

/* The same for a button pressed since the script last asked: its bit is taken off the list. */
static struct r_x16_y8_c go_on_if_pressed(u32 pressed, u8 button, u16 y)
{
    bool holds = (rd8(pressed) & button) != 0;

    if (holds) {
        clear8(pressed, button);
    }
    return go_on_if(holds, y);
}

/* go_on_if_pressed() for the commands that end in the other copy of the same routine. */
static struct r_x16_y8_c go_on_if_struck(u8 button, u16 y)
{
    struct r_x16_c next;

    if ((rd8(script_pad_pressed) & button) != 0) {
        clear8(script_pad_pressed, button);
        return EventSkipJumpAfterPress(y);
    }
    next = EventJumpFrom(y);
    return (struct r_x16_y8_c){ next.x, LO(y), next.c };
}

/*
 * @routine C0:662C EventIfShown
 * WHAT IT DOES: Event command $27: goes on if an object shows; jumps if not.
 * HOW: Object, distance.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte it
 * was read with; c = true.
 */
struct r_x16_y8_c EventIfShown(u16 y)
{
    y++;
    if (rd8(object_on_screen + rd8(script_data + y)) != 0) {
        return (struct r_x16_y8_c){ (u16)(y + 2), LO(y), true };
    }
    return (struct r_x16_y8_c){ jump_from((u16)(y + 1)), LO(y), true };
}

/*
 * @routine C0:6655 EventIfOnScreen
 * WHAT IT DOES: Event command $28: goes on if an object stands well inside the picture, where a battle
 * could be fought with it; jumps if not.
 * HOW: Object, distance. The picture's first tile is half the scrolling's count of 8-dot units. The object
 * must be 2 to 13 columns and 2 to 12 rows from it.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte it
 * was read with; c = true.
 */
struct r_x16_y8_c EventIfOnScreen(u16 y)
{
    u16 object;
    u8 distance;

    y++;
    object = rd8(script_data + y);
    wr8(field_scratch_count, rd8(view_left) >> 1);
    wr8(field_scratch_row, rd8(view_top) >> 1);
    distance = rd8(object_map_column + object);
    distance = (u8)(distance - rd8(field_scratch_count));
    if (distance >= 2 && distance < 0x0E) {
        distance = rd8(object_map_row + object);
        distance = (u8)(distance - rd8(field_scratch_row));
        if (distance >= 2 && distance < 0x0D) {
            return (struct r_x16_y8_c){ (u16)(y + 2), LO(y), true };
        }
    }
    return (struct r_x16_y8_c){ jump_from((u16)(y + 1)), LO(y), true };
}

/*
 * @routine C0:66A5 EventIfAnyButton
 * WHAT IT DOES: Event command $2D: goes on if any button is held down; jumps if none is.
 * HOW: Both bytes of the pad as the player has set it.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfAnyButton(u16 y)
{
    bool held = rd8(action_held) != 0;

    if (!held) {
        held = rd8(action_held_low) != 0;
    }
    return go_on_if(held, (u16)(y + 1));
}

/*
 * @routine C0:66B2 EventIfDashHeld
 * WHAT IT DOES: Event command $30: goes on if the dash button is held down; jumps if not.
 * HOW: One bit of the pad as the player has set it.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfDashHeld(u16 y)
{
    return go_on_if((rd8(action_held) & ACT_DASH) != 0, (u16)(y + 1));
}

/*
 * @routine C0:66BC EventIfConfirmHeld
 * WHAT IT DOES: Event command $31: goes on if the confirm button is held down; jumps if not.
 * HOW: One bit of the pad as the player has set it.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfConfirmHeld(u16 y)
{
    return go_on_if((rd8(action_held) & ACT_CONFIRM) != 0, (u16)(y + 1));
}

/*
 * @routine C0:66C6 EventIfAHeld
 * WHAT IT DOES: Event command $34: goes on if the A button is held down; jumps if not.
 * HOW: One bit of the pad as it is.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfAHeld(u16 y)
{
    return go_on_if((rd8(pad_held) & PAD_A) != 0, (u16)(y + 1));
}

/*
 * @routine C0:66D0 EventJumpFrom
 * WHAT IT DOES: Takes the jump of a condition that is not so.
 * HOW: The distance is counted from the byte that holds it.
 * WAITS: no.
 * Entry: y = the script position of the distance. Exit: x = the position to go on at; c = true.
 */
struct r_x16_c EventJumpFrom(u16 y)
{
    return (struct r_x16_c){ jump_from(y), true };
}

/*
 * @routine C0:66E5 EventIfBHeld
 * WHAT IT DOES: Event command $35: goes on if the B button is held down; jumps if not.
 * HOW: One bit of the pad as it is.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfBHeld(u16 y)
{
    return go_on_if((rd8(pad_held) & PAD_B) != 0, (u16)(y + 1));
}

/*
 * @routine C0:66EF EventIfXHeld
 * WHAT IT DOES: Event command $36: goes on if the X button is held down; jumps if not.
 * HOW: One bit of the pad as it is.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfXHeld(u16 y)
{
    return go_on_if((rd8(pad_held) & PAD_X) != 0, (u16)(y + 1));
}

/*
 * @routine C0:66F9 EventIfYHeld
 * WHAT IT DOES: Event command $37: goes on if the Y button is held down; jumps if not.
 * HOW: One bit of the pad as it is.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfYHeld(u16 y)
{
    return go_on_if((rd8(pad_held) & PAD_Y) != 0, (u16)(y + 1));
}

/*
 * @routine C0:6701 EventSkipJump
 * WHAT IT DOES: Goes on with the script after a jump that is not taken.
 * HOW: The distance is one byte.
 * WAITS: no.
 * Entry: y = the script position of the distance. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventSkipJump(u16 y)
{
    y++;
    return (struct r_x16_y8_c){ y, LO(y), true };
}

/*
 * @routine C0:6705 EventIfLHeld
 * WHAT IT DOES: Event command $38: goes on if the L button is held down; jumps if not.
 * HOW: One bit of the pad as it is.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfLHeld(u16 y)
{
    return go_on_if((rd8(pad_held) & PAD_L) != 0, (u16)(y + 1));
}

/*
 * @routine C0:670F EventIfRHeld
 * WHAT IT DOES: Event command $39: goes on if the R button is held down; jumps if not.
 * HOW: One bit of the pad as it is.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfRHeld(u16 y)
{
    return go_on_if((rd8(pad_held) & PAD_R) != 0, (u16)(y + 1));
}

/*
 * @routine C0:6719 EventIfDashPressed
 * WHAT IT DOES: Event command $3B: goes on if the dash button has been pressed since a script last asked;
 * jumps if not.
 * HOW: Presses are gathered, for the pad as the player has set it, until a script asks for them; the bit
 * found is cleared.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfDashPressed(u16 y)
{
    return go_on_if_pressed(script_action_pressed, ACT_DASH, (u16)(y + 1));
}

/*
 * @routine C0:6724 EventIfConfirmPressed
 * WHAT IT DOES: Event command $3C: goes on if the confirm button has been pressed since a script last
 * asked; jumps if not.
 * HOW: Presses are gathered, for the pad as the player has set it, until a script asks for them; the bit
 * found is cleared.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfConfirmPressed(u16 y)
{
    return go_on_if_pressed(script_action_pressed, ACT_CONFIRM, (u16)(y + 1));
}

/*
 * @routine C0:6732 EventIfAPressed
 * WHAT IT DOES: Event command $3F: goes on if the A button has been pressed since a script last asked;
 * jumps if not.
 * HOW: Presses are gathered, for the pad as it is, until a script asks for them; the bit found is cleared.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfAPressed(u16 y)
{
    return go_on_if_pressed(script_pad_pressed, PAD_A, (u16)(y + 1));
}

/*
 * @routine C0:6740 EventIfBPressed
 * WHAT IT DOES: Event command $40: goes on if the B button has been pressed since a script last asked;
 * jumps if not.
 * HOW: Presses are gathered, for the pad as it is, until a script asks for them; the bit found is cleared.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfBPressed(u16 y)
{
    return go_on_if_struck(PAD_B, (u16)(y + 1));
}

/*
 * @routine C0:674E EventIfXPressed
 * WHAT IT DOES: Event command $41: goes on if the X button has been pressed since a script last asked;
 * jumps if not.
 * HOW: Presses are gathered, for the pad as it is, until a script asks for them; the bit found is cleared.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfXPressed(u16 y)
{
    return go_on_if_struck(PAD_X, (u16)(y + 1));
}

/*
 * @routine C0:675C EventIfYPressed
 * WHAT IT DOES: Event command $42: goes on if the Y button has been pressed since a script last asked;
 * jumps if not.
 * HOW: Presses are gathered, for the pad as it is, until a script asks for them; the bit found is cleared.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfYPressed(u16 y)
{
    return go_on_if_struck(PAD_Y, (u16)(y + 1));
}

/*
 * @routine C0:676A EventIfLPressed
 * WHAT IT DOES: Event command $43: goes on if the L button has been pressed since a script last asked;
 * jumps if not.
 * HOW: Presses are gathered, for the pad as it is, until a script asks for them; the bit found is cleared.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfLPressed(u16 y)
{
    return go_on_if_struck(PAD_L, (u16)(y + 1));
}

/*
 * @routine C0:6778 EventIfRPressed
 * WHAT IT DOES: Event command $44: goes on if the R button has been pressed since a script last asked;
 * jumps if not.
 * HOW: Presses are gathered, for the pad as it is, until a script asks for them; the bit found is cleared.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfRPressed(u16 y)
{
    return go_on_if_struck(PAD_R, (u16)(y + 1));
}

/*
 * @routine C0:6784 EventSkipJumpAfterPress
 * WHAT IT DOES: Goes on with the script after a jump that is not taken.
 * HOW: A second copy of the routine that does this for the other conditions.
 * WAITS: no.
 * Entry: y = the script position of the last byte used. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventSkipJumpAfterPress(u16 y)
{
    y++;
    return (struct r_x16_y8_c){ y, LO(y), true };
}
