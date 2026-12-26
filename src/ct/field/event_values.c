/* Event commands that fetch values for the script: the answer of the last question, the party's leader,
   where an object stands and which way it faces, and any byte of memory. */
#include "ct.h"

/* The script byte at a position. */
static u8 script_byte(u16 at)
{
    return rd8(script_data + at);
}

/* Stores a byte in the variable whose number stands at a script position. */
static void set_variable(u16 at, u32 value_place)
{
    u16 variable = (u16)(script_byte(at) * 2);

    wr8(event_script_variables + variable, rd8(value_place));
}

/* Goes on after the byte at `y`, the last one used. */
static struct r_x16_y8_c next_after(u16 y)
{
    y++;
    return (struct r_x16_y8_c){ y, LO(y), true };
}

/*
 * @routine C0:653B EventResultFromVariable
 * WHAT IT DOES: Event command $19: makes a variable the object's result, as if a question had been answered
 * with it.
 * HOW: Copies the whole word.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = the low byte it was read with;
 * c = true.
 */
struct r_x16_y8_c EventResultFromVariable(u16 y)
{
    struct r_x16_c next;
    u16 value;

    y++;
    value = rd16(event_script_variables + script_byte(y) * 2);
    next = EventSetResult(value, y);
    return (struct r_x16_y8_c){ next.x, LO(y), next.c };
}

/*
 * @routine C0:654E EventResultFromFlags
 * WHAT IT DOES: Event command $1C: makes a word of the story's flags the object's result.
 * HOW: The command holds a 16-bit offset, so it reaches everything in that bank of work RAM.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = the low byte it was read with;
 * c = true.
 */
struct r_x16_y8_c EventResultFromFlags(u16 y)
{
    struct r_x16_c next;
    u16 value = rd16(story_progress + rd16(script_data + (u16)(y + 1)));

    y = (u16)(y + 2);
    next = EventSetResult(value, y);
    return (struct r_x16_y8_c){ next.x, LO(y), next.c };
}

/*
 * @routine C0:655C EventSetResult
 * WHAT IT DOES: Stores the result of the object at work.
 * HOW: Shared end of the two commands before it.
 * WAITS: no.
 * Entry: a = the value; y = the script position of the last byte used. Exit: x = the next one; c = true.
 */
struct r_x16_c EventSetResult(u16 a, u16 y)
{
    wr16(object_result + rd16(current_object), a);
    return (struct r_x16_c){ (u16)(y + 1), true };
}

/*
 * @routine C0:6568 EventIfResult
 * WHAT IT DOES: Event command $1A: goes on if the object's result is the number given; jumps if not.
 * Scripts use it after a question.
 * HOW: Number, distance; the distance is counted from the byte that holds it.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte it
 * was read with; c = true.
 */
struct r_x16_y8_c EventIfResult(u16 y)
{
    u8 result = rd8(object_result + rd16(current_object));

    y++;
    if (result == script_byte(y)) {
        return (struct r_x16_y8_c){ (u16)(y + 2), LO(y), true };
    }
    wr16(field_scratch_word, script_byte((u16)(y + 1)));
    return (struct r_x16_y8_c){ (u16)(y + 1 + rd16(field_scratch_word)), LO(y), true };
}

/*
 * @routine C0:658F EventGetLeader
 * WHAT IT DOES: Event command $20: puts the party's first character into a variable.
 * HOW: The character's number, 0 to 6.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventGetLeader(u16 y)
{
    y++;
    set_variable(y, party_members);
    return next_after(y);
}

/*
 * @routine C0:65AA EventGetPlace
 * WHAT IT DOES: Event command $21: puts the tile an object stands on into two variables.
 * HOW: Object, variable for the column, variable for the row.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventGetPlace(u16 y)
{
    y++;
    return EventStorePlace(script_byte(y), y);
}

/*
 * @routine C0:65B2 EventStorePlace
 * WHAT IT DOES: Puts the tile an object stands on into the two variables a command names.
 * HOW: Column and row are read first and kept in scratch memory.
 * WAITS: no.
 * Entry: a = the object; y = the script position of the byte that named it. Exit: x = the next command's; y
 * = its low byte; c = true.
 */
struct r_x16_y8_c EventStorePlace(u16 a, u16 y)
{
    wr8(field_scratch_word, rd8(object_map_column + a));
    wr8(field_scratch_count, rd8(object_map_row + a));
    set_variable((u16)(y + 1), field_scratch_word);
    set_variable((u16)(y + 2), field_scratch_count);
    return next_after((u16)(y + 2));
}

/*
 * @routine C0:65EB EventGetMemberPlace
 * WHAT IT DOES: Event command $22: puts the tile one of the party's three members stands on into two
 * variables.
 * HOW: Twice the member's place in the party, variable for the column, variable for the row. An empty place
 * is not noticed: what is then read belongs to no object.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventGetMemberPlace(u16 y)
{
    y++;
    return EventStorePlace(rd8(DP(leader_object, script_byte(y))), y);
}

/*
 * @routine C0:65F8 EventGetFacing
 * WHAT IT DOES: Event command $23: puts the way an object faces into a variable.
 * HOW: Object, variable. 0 is up, 1 down, 2 left, 3 right.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventGetFacing(u16 y)
{
    y++;
    return EventStoreFacing(script_byte(y), y);
}

/*
 * @routine C0:6600 EventStoreFacing
 * WHAT IT DOES: Puts the way an object faces into the variable a command names.
 * HOW: By way of scratch memory.
 * WAITS: no.
 * Entry: a = the object; y = the script position of the byte that named it. Exit: x = the next command's; y
 * = its low byte; c = true.
 */
struct r_x16_y8_c EventStoreFacing(u16 a, u16 y)
{
    wr8(field_scratch_word, rd8(object_facing + a));
    set_variable((u16)(y + 1), field_scratch_word);
    return next_after((u16)(y + 1));
}

/*
 * @routine C0:661F EventGetMemberFacing
 * WHAT IT DOES: Event command $24: puts the way one of the party's three members faces into a variable.
 * HOW: Twice the member's place in the party, variable. An empty place is not noticed.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventGetMemberFacing(u16 y)
{
    y++;
    return EventStoreFacing(rd8(DP(leader_object, script_byte(y))), y);
}

/*
 * @routine C0:6788 EventSetSpriteTime
 * WHAT IT DOES: Event command $47: sets how long the field may take in a frame to draw new poses of
 * characters.
 * HOW: The byte is the screen line up to which that work goes on.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventSetSpriteTime(u16 y)
{
    y++;
    wr8(pose_line_limit, script_byte(y));
    return EventSkipJumpAfterPress(y);
}

/*
 * @routine C0:6792 EventReadByte
 * WHAT IT DOES: Event command $48: puts a byte from anywhere in memory into a variable.
 * HOW: A 24-bit address, then the variable.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; c = true.
 */
struct r_x16_c EventReadByte(u16 y)
{
    u16 variable = EventReadAddressAndVariable(y);

    wr8(event_script_variables + variable, rd8(rd24(field_source_pointer)));
    return (struct r_x16_c){ (u16)(rd16(field_scratch_word) + 1), true };
}

/*
 * @routine C0:67A2 EventReadAddressAndVariable
 * WHAT IT DOES: Takes the 24-bit address and the variable that a command to read or write memory names.
 * HOW: The address goes to a pointer in the direct page, a byte at a time; the script position of the last
 * byte to scratch memory.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: twice the variable's number.
 */
u16 EventReadAddressAndVariable(u16 y)
{
    u8 variable;

    wr8(field_source_pointer, script_byte((u16)(y + 1)));
    wr8(field_source_pointer_page, script_byte((u16)(y + 2)));
    wr8(field_source_pointer_bank, script_byte((u16)(y + 3)));
    variable = script_byte((u16)(y + 4));
    wr16(field_scratch_word, (u16)(y + 4));
    return (u16)(variable * 2);
}
