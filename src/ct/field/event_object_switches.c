/* Event commands that switch an object, its script or its functions on and off, and set how it moves. */
#include "ct.h"

/* The object or value a command names, the byte after it. */
static u8 byte_after(u16 y)
{
    return rd8(script_data + (u16)(y + 1));
}

/* The next script position in the shape the command table wants, with the register the commands read from. */
static struct r_x16_y8_c with_y(struct r_x16_c next, u16 y)
{
    return (struct r_x16_y8_c){ next.x, LO(y), next.c };
}

/*
 * @routine C0:6240 EventFunctionsOff
 * WHAT IT DOES: Event command $08: the object no longer answers: it can neither be talked to nor called.
 * HOW: Sets a switch of the object at work.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; c = true.
 */
struct r_x16_c EventFunctionsOff(u16 y)
{
    wr8(object_functions_off + rd16(current_object), 1);
    return EventNextCommand(y);
}

/*
 * @routine C0:6247 EventNextCommand
 * WHAT IT DOES: Goes on with the next byte of the script.
 * HOW: Shared end of several commands.
 * WAITS: no.
 * Entry: y = the script position of the last byte used. Exit: x = the one after it; c = true.
 */
struct r_x16_c EventNextCommand(u16 y)
{
    return (struct r_x16_c){ (u16)(y + 1), true };
}

/*
 * @routine C0:624B EventFunctionsOn
 * WHAT IT DOES: Event command $09: the object answers again when it is talked to or called.
 * HOW: Clears the switch that $08 sets.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; c = true.
 */
struct r_x16_c EventFunctionsOn(u16 y)
{
    wr8(object_functions_off + rd16(current_object), 0);
    return EventNextCommand(y);
}

/*
 * @routine C0:6254 EventRemoveObject
 * WHAT IT DOES: Event command $0A: takes an object out of play for good.
 * HOW: Its type becomes $80, which every part of the field passes over, and it is no longer drawn.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = the low byte it was read with;
 * c = true.
 */
struct r_x16_y8_c EventRemoveObject(u16 y)
{
    u16 object = byte_after(y);

    y++;
    wr8(object_type + object, 0x80);
    wr8(object_drawing_state + object, 0);
    return with_y(EventNextCommand(y), y);
}

/*
 * @routine C0:6269 EventScriptOff
 * WHAT IT DOES: Event command $0B: switches an object's script off.
 * HOW: Sets the top bit of the frames between its turns. An object that switches itself off is done at
 * once.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = the low byte it was read with;
 * c = go on this frame.
 */
struct r_x16_y8_c EventScriptOff(u16 y)
{
    u16 object = byte_after(y);

    y++;
    set8(object_script_delay + object, 0x80);
    if (object != rd16(current_object)) {
        return with_y(EventNextCommand(y), y);
    }
    return (struct r_x16_y8_c){ (u16)(y + 1), LO(y), false };
}

/*
 * @routine C0:6282 EventScriptOn
 * WHAT IT DOES: Event command $0C: switches an object's script on again.
 * HOW: Clears the top bit of the frames between its turns.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = the low byte it was read with;
 * c = true.
 */
struct r_x16_y8_c EventScriptOn(u16 y)
{
    u16 object = byte_after(y);

    y++;
    clear8(object_script_delay + object, 0x80);
    return with_y(EventNextCommandAfterSwitch(y), y);
}

/*
 * @routine C0:6295 EventSetMoveSwitches
 * WHAT IT DOES: Event command $0D: sets what may stop the object when it walks.
 * HOW: The byte goes to the object's movement switches; bit 1 makes other solid objects stop it.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = the low byte it was read with;
 * c = true.
 */
struct r_x16_y8_c EventSetMoveSwitches(u16 y)
{
    u8 switches = byte_after(y);

    y++;
    wr8(object_move_switches + rd16(current_object), switches);
    return with_y(EventNextCommandAfterSwitch(y), y);
}

/*
 * @routine C0:62A4 EventSetArrival
 * WHAT IT DOES: Event command $0E: sets how exactly the object's walks end.
 * HOW: The byte goes to a place of the object that the walking commands ask when it nears its goal.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = the low byte it was read with;
 * c = true.
 */
struct r_x16_y8_c EventSetArrival(u16 y)
{
    u8 how = byte_after(y);

    y++;
    wr8(object_arrival_switches + rd16(current_object), how);
    return with_y(EventNextCommandAfterSwitch(y), y);
}

/*
 * @routine C0:62B1 EventNextCommandAfterSwitch
 * WHAT IT DOES: Goes on with the next byte of the script.
 * HOW: Shared end of the three commands before it.
 * WAITS: no.
 * Entry: y = the script position of the last byte used. Exit: x = the one after it; c = true.
 */
struct r_x16_c EventNextCommandAfterSwitch(u16 y)
{
    return (struct r_x16_c){ (u16)(y + 1), true };
}
