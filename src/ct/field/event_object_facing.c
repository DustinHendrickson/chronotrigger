/* Event commands that turn an object: to one of the four sides, or towards another object. */
#include "ct.h"

enum { FACE_UP, FACE_DOWN, FACE_LEFT, FACE_RIGHT };

static u8 operand(u16 command, u8 n)
{
    return rd8(script_data + (u16)(command + n));
}

/*
 * @routine C0:5535 EventFaceUp
 * WHAT IT DOES: Event command $0F: the object turns to face up.
 * HOW: The common part with the side.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
 */
struct r_x16_c EventFaceUp(u16 y)
{
    return EventFaceSide(FACE_UP, y);
}

/*
 * @routine C0:5539 EventFaceDown
 * WHAT IT DOES: Event command $17: the object turns to face down.
 * HOW: The common part with the side.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
 */
struct r_x16_c EventFaceDown(u16 y)
{
    return EventFaceSide(FACE_DOWN, y);
}

/*
 * @routine C0:553D EventFaceLeft
 * WHAT IT DOES: Event command $1B: the object turns to face left.
 * HOW: The common part with the side.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
 */
struct r_x16_c EventFaceLeft(u16 y)
{
    return EventFaceSide(FACE_LEFT, y);
}

/*
 * @routine C0:5541 EventFaceRight
 * WHAT IT DOES: Event command $1D: the object turns to face right.
 * HOW: The common part with the side.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
 */
struct r_x16_c EventFaceRight(u16 y)
{
    return EventFaceSide(FACE_RIGHT, y);
}

/*
 * @routine C0:5545 EventFace
 * WHAT IT DOES: Event command $A6: the object turns to the side the command gives.
 * HOW: The byte is the side, 0 up, 1 down, 2 left, 3 right.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
 * this frame.
 */
struct r_x16_y8_c EventFace(u16 y)
{
    u16 last = (u16)(y + 1);
    struct r_x16_c next = EventFaceSide(operand(y, 1), last);

    return (struct r_x16_y8_c){ next.x, (u8)last, next.c };
}

/*
 * @routine C0:554B EventFaceSide
 * WHAT IT DOES: Turns the object at work.
 * HOW: Fetches the object and goes on to the part for any object.
 * WAITS: no.
 * Entry: a = the side, y = the command's last byte. Exit: x = the next command, carry clear: the object
 * is done for this frame.
 */
struct r_x16_c EventFaceSide(u8 a, u16 y)
{
    return EventTurnObject(a, rd16(current_object), y);
}

/*
 * @routine C0:554D EventTurnObject
 * WHAT IT DOES: Turns an object to one of the four sides.
 * HOW: Sets the side, and the animation's countdown to 0 so that the new picture comes at once.
 * WAITS: no.
 * Entry: a = the side, x = the object, y = the command's last byte. Exit: x = the next command, carry
 * clear: the object at work is done for this frame.
 */
struct r_x16_c EventTurnObject(u8 a, u16 x, u16 y)
{
    wr8(object_facing + x, a);
    wr8(object_pose_ticks + x, 0);
    return (struct r_x16_c){ (u16)(y + 1), false };
}

/*
 * @routine C0:5557 EventFaceByVariable
 * WHAT IT DOES: Event command $A7: the object turns to the side that one of the script's variables gives.
 * HOW: The command's byte is the variable's number.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
 * this frame.
 */
struct r_x16_y8_c EventFaceByVariable(u16 y)
{
    u16 last = (u16)(y + 1);
    u16 number = operand(y, 1);
    struct r_x16_c next = EventFaceSide(rd8(event_script_variables + (u16)(number * 2)), last);

    return (struct r_x16_y8_c){ next.x, (u8)last, next.c };
}

/* The four commands that turn an object which the command names, by twice its number. */
static struct r_x16_y8_c turn_other(u16 command, u8 side)
{
    u16 last = (u16)(command + 1);
    struct r_x16_c next = EventTurnObject(side, operand(command, 1), last);

    return (struct r_x16_y8_c){ next.x, (u8)last, next.c };
}

/*
 * @routine C0:556C EventFaceOtherUp
 * WHAT IT DOES: Event command $1E: turns another object to face up.
 * HOW: The command's byte is twice the object's number.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
 * this frame.
 */
struct r_x16_y8_c EventFaceOtherUp(u16 y)
{
    return turn_other(y, FACE_UP);
}

/*
 * @routine C0:5579 EventFaceOtherDown
 * WHAT IT DOES: Event command $1F: turns another object to face down.
 * HOW: The command's byte is twice the object's number.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
 * this frame.
 */
struct r_x16_y8_c EventFaceOtherDown(u16 y)
{
    return turn_other(y, FACE_DOWN);
}

/*
 * @routine C0:5586 EventFaceOtherLeft
 * WHAT IT DOES: Event command $25: turns another object to face left.
 * HOW: The command's byte is twice the object's number.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
 * this frame.
 */
struct r_x16_y8_c EventFaceOtherLeft(u16 y)
{
    return turn_other(y, FACE_LEFT);
}

/*
 * @routine C0:5593 EventFaceOtherRight
 * WHAT IT DOES: Event command $26: turns another object to face right.
 * HOW: The command's byte is twice the object's number.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
 * this frame.
 */
struct r_x16_y8_c EventFaceOtherRight(u16 y)
{
    return turn_other(y, FACE_RIGHT);
}

/*
 * @routine C0:55A0 EventFaceObject
 * WHAT IT DOES: Event command $A8: the object turns towards another object.
 * HOW: The command's byte is twice the other object's number.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command; carry clear: the object is done for this frame; set
 * if the other is out of play.
 */
struct r_x16_c EventFaceObject(u16 y)
{
    return EventTurnTowards(operand(y, 1), y);
}

/*
 * @routine C0:55A9 EventTurnTowards
 * WHAT IT DOES: Turns the object at work towards another one.
 * HOW: The direction is worked out from tile to tile, or from their places within the tile if both stand
 * on the same one, and a table makes one of the four sides out of the 256 directions. Nothing happens if
 * the other object is out of play.
 * WAITS: no.
 * Entry: x = the other object, y = the command, of two bytes. Exit: x = the next command; carry clear:
 * the object is done for this frame; set if the other is out of play.
 */
struct r_x16_c EventTurnTowards(u16 x, u16 y)
{
    u16 object, next = (u16)(y + 2);
    u8 row, column, side;

    if (rd8(object_type + x) & 0x80) {
        return (struct r_x16_c){ next, true };
    }
    wr8(way_to_column, rd8(object_map_column + x));
    wr8(way_to_row, rd8(object_map_row + x));
    wr16(field_scratch_word, x);
    object = rd16(current_object);
    wr8(way_from_column, rd8(object_map_column + object));
    row = rd8(object_map_row + object);
    wr8(way_from_row, row);
    if (row == rd8(way_to_row)) {
        column = rd8(way_from_column);
        if (column == rd8(way_to_column)) {
            wr8(way_from_column, rd8(object_map_x + object));
            wr8(way_from_row, rd8(object_map_y + object));
            x = rd16(field_scratch_word);
            wr8(way_to_column, rd8(object_map_x + x));
            wr8(way_to_row, rd8(object_map_y + x));
        }
    }
    ObjectDirectionTo();
    side = rd8(facing_of_angle + rd16(direction_or_pose_wanted));
    object = rd16(current_object);
    wr8(object_facing + object, side);
    wr8(object_pose_ticks + object, 0);
    return (struct r_x16_c){ next, false };
}

/*
 * @routine C0:5605 EventFaceMember
 * WHAT IT DOES: Event command $A9: the object turns towards a member of the party.
 * HOW: The command's byte is twice the member's place in the party, which gives the object.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command; carry clear: the object is done for this frame; set
 * if the place is that of an object out of play.
 */
struct r_x16_c EventFaceMember(u16 y)
{
    u8 place = operand(y, 1);

    return EventTurnTowards(rd8(DP(leader_object, place)), y);
}
