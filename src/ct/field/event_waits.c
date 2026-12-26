/* Event commands that only let time pass: waits of a set length, the end of a turn, and the end of a
   script. */
#include "ct.h"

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
 * One more turn of a wait. The count is the object's own and must have reached the length for the script to
 * go on. If the count is past the length already, which happens when another wait was cut off, it starts
 * again at 0 and the same command is read once more at once.
 */
static struct r_x16_c wait_turns(u16 command, u8 command_length, u8 turns, u16 object)
{
    u8 count = rd8(object_wait_turns + object);

    if (turns == count) {
        wr8(object_wait_turns + object, 0);
        return go_on((u16)(command + command_length));
    }
    if (turns < count) {
        wr8(object_wait_turns + object, 0);
        return go_on(command);
    }
    count = rd8(object_wait_turns + object);
    wr8(object_wait_turns + object, (u8)(count + 1));
    return stop_at(command);
}

/*
 * @routine C0:2F96 EventWait
 * WHAT IT DOES: Event command $AD: the object's script waits for a number of the object's turns.
 * HOW: Counts one up each time the command is read, until the count is the number in the command.
 * WAITS: by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
 */
struct r_x16_c EventWait(u16 y)
{
    u8 turns = rd8(script_data + (u16)(y + 1));

    return wait_turns(y, 2, turns, rd16(current_object));
}

/*
 * @routine C0:2FC6 EventWait4
 * WHAT IT DOES: Event command $B9: waits for 4 turns.
 * HOW: The common part with a set number.
 * WAITS: by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
 */
struct r_x16_c EventWait4(u16 y)
{
    return EventWaitTurns(4, y);
}

/*
 * @routine C0:2FCA EventWait8
 * WHAT IT DOES: Event command $BA: waits for 8 turns.
 * HOW: The common part with a set number.
 * WAITS: by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
 */
struct r_x16_c EventWait8(u16 y)
{
    return EventWaitTurns(8, y);
}

/*
 * @routine C0:2FCE EventWait32
 * WHAT IT DOES: Event command $BD: waits for 32 turns.
 * HOW: The common part with a set number.
 * WAITS: by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
 */
struct r_x16_c EventWait32(u16 y)
{
    return EventWaitTurns(32, y);
}

/*
 * @routine C0:2FD2 EventWait16
 * WHAT IT DOES: Event command $BC: waits for 16 turns.
 * HOW: The common part with a set number.
 * WAITS: by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
 */
struct r_x16_c EventWait16(u16 y)
{
    return EventWaitTurns(16, y);
}

/*
 * @routine C0:2FD4 EventWaitTurns
 * WHAT IT DOES: The common part of the waits whose length is in the command's own number.
 * HOW: Counts like the wait with a number, for a command of one byte.
 * WAITS: by stopping the script for the frame.
 * Entry: a = how many turns, y = the command. Exit: x = this command again, carry clear; or the next one,
 * carry set.
 */
struct r_x16_c EventWaitTurns(u8 a, u16 y)
{
    return wait_turns(y, 1, a, rd16(current_object));
}

/*
 * @routine C0:353F EventEndTurn
 * WHAT IT DOES: Event command $B1: the object is done for this frame and goes on after the command in the
 * next.
 * HOW: Only hands back where to go on.
 * WAITS: by stopping the script for the frame.
 * Entry: y = the command. Exit: x = the next command, carry clear.
 */
struct r_x16_c EventEndTurn(u16 y)
{
    return stop_at((u16)(y + 1));
}

/*
 * @routine C0:3543 EventStayHere
 * WHAT IT DOES: Event command $B2: the script stays at this command for ever; only another object, or the
 * player, can start another of the object's functions.
 * HOW: Hands back the command's own place.
 * WAITS: by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear.
 */
struct r_x16_c EventStayHere(u16 y)
{
    return stop_at(y);
}
