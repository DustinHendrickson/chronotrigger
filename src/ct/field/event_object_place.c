/* Event commands that put an object somewhere, say how fast it moves and how it stands in other objects'
   way, and show or hide it. */
#include "ct.h"

enum {
    LOWEST_PRIORITY = 0x20,     /* the priority a sprite gets on ordinary ground */
    PRIORITY_BITS = 0x30,
    BY_GROUND = 0x80,           /* the ground under the object decides which layers it stands before */
    GROUND_BRINGS_FORWARD = 0x40,
    MIDDLE_OF_TILE = 0x80,
    FOOT_OF_TILE = 0xFF
};

enum { HIDDEN = 0x00, SHOWN = 0x01, HIDDEN_80 = 0x80 };

static u8 operand(u16 command, u8 n)
{
    return rd8(script_data + (u16)(command + n));
}

static struct r_x16_y8_c go_on(u16 at, u16 last_y)
{
    return (struct r_x16_y8_c){ at, (u8)last_y, true };
}

/* The value of one of the script's own variables, whose number is a byte of the command. */
static u8 variable_named(u16 command, u8 n)
{
    u16 number = operand(command, n);

    return rd8(event_script_variables + (u16)(number * 2));
}

/*
 * @routine C0:4867 EventSetSolidity
 * WHAT IT DOES: Event command $84: says how the object stands in others' way.
 * HOW: The byte is kept as it is: bit 0 stops others from walking through it, with bit 1 the leader can
 * push it.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
 */
struct r_x16_y8_c EventSetSolidity(u16 y)
{
    u8 value = operand(y, 1);

    wr8(object_solidity + rd16(current_object), value);
    y = (u16)(y + 2);
    return go_on(y, y);
}

/*
 * @routine C0:4876 EventSetScriptSpeed
 * WHAT IT DOES: Event command $87: sets how often the object's script gets a turn.
 * HOW: One more than the byte is the number of frames from turn to turn. The bit that switches the script
 * off is kept, and the countdown that is running starts at the new number, with that bit.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry set.
 */
struct r_x16_y8_c EventSetScriptSpeed(u16 y)
{
    u8 frames = operand(y, 1);
    u16 object = rd16(current_object);

    wr8(field_scratch_word, (u8)(frames + 1));
    frames = rd8(object_script_delay + object) & 0x80;
    frames |= rd8(field_scratch_word);
    wr8(object_script_delay + object, frames);
    wr8(object_script_countdown + object, frames);
    return go_on((u16)(y + 2), (u16)(y + 1));
}

/*
 * @routine C0:4B49 EventSetWalkSpeed
 * WHAT IT DOES: Event command $89: sets how fast the object walks.
 * HOW: Keeps the byte of the command with the object.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry set.
 */
struct r_x16_y8_c EventSetWalkSpeed(u16 y)
{
    u8 speed = operand(y, 1);

    wr8(object_speed + rd16(current_object), speed);
    return go_on((u16)(y + 2), (u16)(y + 1));
}

/*
 * @routine C0:4B58 EventSetWalkSpeedByVariable
 * WHAT IT DOES: Event command $8A: sets how fast the object walks from one of the script's variables.
 * HOW: The command's byte is the variable's number.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry set.
 */
struct r_x16_y8_c EventSetWalkSpeedByVariable(u16 y)
{
    u8 speed = variable_named(y, 1);

    wr8(object_speed + rd16(current_object), speed);
    return go_on((u16)(y + 2), (u16)(y + 1));
}

/* One bit of the ground as the priority of half a sprite. */
static u8 ground_priority(u32 ground)
{
    return (u8)((rd8(ground) & GROUND_BRINGS_FORWARD) >> 2) | LOWEST_PRIORITY;
}

/*
 * Which layers the object stands before, from the ground at its tile: a bit of the tile's first property
 * byte is for the lower half of the object, one of the second for the upper half. Hands back the object.
 */
static u16 set_priority_by_ground(u16 tile)
{
    u16 object;
    u8 priority;

    wr8(field_scratch_word, ground_priority(map_properties + tile));
    priority = ground_priority(map_properties_second + tile);
    object = rd16(current_object);
    wr8(object_upper_depth + object, priority);
    wr8(object_lower_depth + object, rd8(field_scratch_word));
    return object;
}

/*
 * @routine C0:4B74 EventPlaceOnTile
 * WHAT IT DOES: Event command $8B: puts the object on a tile.
 * HOW: It stands in the middle of the tile's lower edge. If the ground decides which layers it stands
 * before, that is looked up for the tile.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry set.
 */
struct r_x16_y8_c EventPlaceOnTile(u16 y)
{
    u8 value = operand(y, 1);
    u16 object = rd16(current_object);

    wr8(object_map_column + object, value);
    wr8(field_scratch_word, value);
    wr8(object_map_x + object, MIDDLE_OF_TILE);
    value = operand(y, 2);
    object = rd16(current_object);
    wr8(object_map_row + object, value);
    wr8(field_scratch_word + 1, value);
    wr8(object_map_y + object, FOOT_OF_TILE);
    if (rd8(object_depth_rule + object) & BY_GROUND) {
        (void)set_priority_by_ground(rd16(field_scratch_word));
    }
    return go_on((u16)(y + 3), (u16)(y + 2));
}

/*
 * @routine C0:4BC3 EventPlaceOnTileByVariables
 * WHAT IT DOES: Event command $8C: puts the object on the tile that two of the script's variables name.
 * HOW: Like $8B, except that the place within the tile from left to right stays as it was.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry set.
 */
struct r_x16_y8_c EventPlaceOnTileByVariables(u16 y)
{
    u8 value = variable_named(y, 1);
    u16 object = rd16(current_object);

    wr8(object_map_column + object, value);
    wr8(field_scratch_word, value);
    value = variable_named(y, 2);
    object = rd16(current_object);
    wr8(object_map_row + object, value);
    wr8(field_scratch_word + 1, value);
    wr8(object_map_y + object, FOOT_OF_TILE);
    if (rd8(object_depth_rule + object) & BY_GROUND) {
        (void)set_priority_by_ground(rd16(field_scratch_word));
    }
    return go_on((u16)(y + 3), (u16)(y + 2));
}

/* The tile an object stands on. */
static u16 tile_of(u16 object)
{
    u8 row = rd8(object_map_row + object);

    return W(row, rd8(object_map_column + object));
}

/*
 * @routine C0:4C27 EventPlaceExactly
 * WHAT IT DOES: Event command $8D: puts the object at a position that is exact to the pixel.
 * HOW: Two words, whose high bytes are the tile and whose low bytes are the place in it. If the ground
 * decides which layers the object stands before, that is looked up for the tile.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry set.
 */
struct r_x16_y8_c EventPlaceExactly(u16 y)
{
    u16 value = rd16(script_data + (u16)(y + 1));
    u16 object;

    wr16(object_map_x + rd16(current_object), value);
    value = rd16(script_data + (u16)(y + 3));
    object = rd16(current_object);
    wr16(object_map_y + object, value);
    if (rd8(object_depth_rule + object) & BY_GROUND) {
        (void)set_priority_by_ground(tile_of(object));
    }
    return go_on((u16)(y + 5), (u16)(y + 3));
}

/*
 * @routine C0:4C74 EventSetPriority
 * WHAT IT DOES: Event command $8E: says which layers of the map the object stands before.
 * HOW: With the top bit set the ground decides from now on, beginning with the tile it stands on.
 * Otherwise bits 4 and 5 are the lower half's priority and bits 0 and 1 the upper half's. The sprite is
 * drawn anew in either case.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry set.
 */
struct r_x16_y8_c EventSetPriority(u16 y)
{
    u8 value = operand(y, 1);
    u16 object = rd16(current_object);

    wr8(object_depth_rule + object, value);
    if (value & BY_GROUND) {
        object = set_priority_by_ground(tile_of(object));
    } else {
        wr8(field_scratch_word, value);
        wr8(object_lower_depth + object, value & PRIORITY_BITS);
        wr8(object_upper_depth + object, (u8)(rd8(field_scratch_word) << 4) & PRIORITY_BITS);
    }
    wr8(object_pose + object, 0xFF);
    wr8(object_pose_ticks + object, 0);
    return go_on((u16)(y + 2), (u16)(y + 1));
}

/*
 * @routine C0:4CD5 EventShowObject
 * WHAT IT DOES: Event command $90: shows the object.
 * HOW: The common part with the value 1.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
 */
struct r_x16_c EventShowObject(u16 y)
{
    return EventSetShown(SHOWN, rd16(current_object), y);
}

/*
 * @routine C0:4CD9 EventSetShown
 * WHAT IT DOES: Shows or hides an object; the common part of five commands.
 * HOW: Keeps the value with the object; the parts that draw go by it.
 * WAITS: no.
 * Entry: a = the value, x = the object, y = the command's last byte. Exit: x = the next command, carry
 * clear: the object is done for this frame.
 */
struct r_x16_c EventSetShown(u8 a, u16 x, u16 y)
{
    wr8(object_drawing_state + x, a);
    return (struct r_x16_c){ (u16)(y + 1), false };
}

/*
 * @routine C0:4CE0 EventHideObject
 * WHAT IT DOES: Event command $91: hides the object.
 * HOW: The common part with the value 0.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
 */
struct r_x16_c EventHideObject(u16 y)
{
    return EventSetShown(HIDDEN, rd16(current_object), y);
}

/*
 * @routine C0:4CE6 EventHideObject80
 * WHAT IT DOES: Event command $7E: hides the object in the second way.
 * HOW: The common part with the value $80 instead of 0.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
 */
struct r_x16_c EventHideObject80(u16 y)
{
    return EventSetShown(HIDDEN_80, rd16(current_object), y);
}

/* The same for an object that the command names, by twice its number. */
static struct r_x16_y8_c set_other_shown(u16 command, u8 value)
{
    u16 last = (u16)(command + 1);
    struct r_x16_c next = EventSetShown(value, operand(command, 1), last);

    return (struct r_x16_y8_c){ next.x, (u8)last, next.c };
}

/*
 * @routine C0:4CEC EventShowOther
 * WHAT IT DOES: Event command $7C: shows another object.
 * HOW: The command's byte is twice the object's number.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
 * this frame.
 */
struct r_x16_y8_c EventShowOther(u16 y)
{
    return set_other_shown(y, SHOWN);
}

/*
 * @routine C0:4CF9 EventHideOther
 * WHAT IT DOES: Event command $7D: hides another object.
 * HOW: The command's byte is twice the object's number.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
 * this frame.
 */
struct r_x16_y8_c EventHideOther(u16 y)
{
    return set_other_shown(y, HIDDEN);
}
