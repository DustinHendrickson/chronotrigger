/* Event commands that jump in the script, always or if a comparison does not hold. A jump's distance is one
   byte, counted from that byte itself. The variables are 256 words that scripts use as they like. */
#include "ct.h"

/* The script byte at a position. */
static u8 script_byte(u16 at)
{
    return rd8(script_data + at);
}

/* A variable's low byte, by its number at a script position. */
static u8 variable_byte(u16 at)
{
    return rd8(event_script_variables + script_byte(at) * 2);
}

/* Compares the two bytes in scratch memory the way asked for, and goes on after the jump's distance or
   jumps. The comparison answers true if it does not hold. `y` is only handed on. */
static struct r_x16_y8_c compare_bytes(u8 way, u8 y)
{
    struct r_x16_c next;

    if (EventCompareBytes((u8)(way * 2))) {
        next = EventJumpUnless();
        return (struct r_x16_y8_c){ next.x, y, next.c };
    }
    return (struct r_x16_y8_c){ (u16)(rd16(field_scratch_c3) + 1), y, true };
}

/* The same for the two words in scratch memory. */
static struct r_x16_y8_c compare_words(u8 way, u8 y)
{
    struct r_x16_c next;

    if (EventCompareWords((u8)(way * 2))) {
        next = EventJumpUnless();
        return (struct r_x16_y8_c){ next.x, y, next.c };
    }
    return (struct r_x16_y8_c){ (u16)(rd16(field_scratch_c3) + 1), y, true };
}

/*
 * @routine C0:62B5 EventJumpForward
 * WHAT IT DOES: Event command $10: jumps ahead in the script.
 * HOW: The distance is counted from the byte that holds it.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte it
 * was read with; c = true.
 */
struct r_x16_y8_c EventJumpForward(u16 y)
{
    struct r_x16_c next;

    y++;
    wr16(field_scratch_word, script_byte(y));
    next = EventGoOnAt((u16)(y + rd16(field_scratch_word)));
    return (struct r_x16_y8_c){ next.x, LO(y), next.c };
}

/*
 * @routine C0:62C6 EventGoOnAt
 * WHAT IT DOES: Goes on with the script at a position worked out.
 * HOW: Shared end of the two plain jumps.
 * WAITS: no.
 * Entry: a = the position. Exit: x = the same; c = true.
 */
struct r_x16_c EventGoOnAt(u16 a)
{
    return (struct r_x16_c){ a, true };
}

/*
 * @routine C0:62CB EventJumpBack
 * WHAT IT DOES: Event command $11: jumps back in the script.
 * HOW: The distance is counted from the byte that holds it.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte it
 * was read with; c = true.
 */
struct r_x16_y8_c EventJumpBack(u16 y)
{
    struct r_x16_c next;

    y++;
    wr16(field_scratch_word, script_byte(y));
    next = EventGoOnAt((u16)(y - rd16(field_scratch_word)));
    return (struct r_x16_y8_c){ next.x, LO(y), next.c };
}

/*
 * @routine C0:62DE EventIfByte
 * WHAT IT DOES: Event command $12: goes on if a variable's low byte compares with a number in the way asked
 * for; jumps if not.
 * HOW: Variable, number, way of comparing, distance. Both values go to scratch memory for the comparison.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfByte(u16 y)
{
    u8 way;

    wr8(field_scratch_word, variable_byte((u16)(y + 1)));
    wr8(field_scratch_count, script_byte((u16)(y + 2)));
    way = script_byte((u16)(y + 3));
    wr16(field_scratch_c3, (u16)(y + 4));
    return compare_bytes(way, LO(y + 2));
}

/*
 * @routine C0:6313 EventIfWord
 * WHAT IT DOES: Event command $13: goes on if a variable compares with a 16-bit number in the way asked
 * for; jumps if not.
 * HOW: Variable, number, way of comparing, distance.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfWord(u16 y)
{
    u8 way;

    wr16(field_scratch_word, rd16(event_script_variables + script_byte((u16)(y + 1)) * 2));
    wr16(field_scratch_count, rd16(script_data + (u16)(y + 2)));
    way = script_byte((u16)(y + 4));
    wr16(field_scratch_c3, (u16)(y + 5));
    return compare_words(way, LO(y + 2));
}

/*
 * @routine C0:6349 EventJumpUnless
 * WHAT IT DOES: Takes the jump of a comparison that does not hold.
 * HOW: The distance is counted from the byte that holds it, whose position the comparison left in scratch
 * memory.
 * WAITS: no.
 * Entry: nothing. Exit: x = the position to go on at; c = true.
 */
struct r_x16_c EventJumpUnless(void)
{
    u16 at = rd16(field_scratch_c3);

    wr16(field_scratch_word, script_byte(at));
    return (struct r_x16_c){ (u16)(at + rd16(field_scratch_word)), true };
}

/*
 * @routine C0:6361 EventIfVariableByte
 * WHAT IT DOES: Event command $14: goes on if the low bytes of two variables compare in the way asked for;
 * jumps if not.
 * HOW: Two variables, way of comparing, distance.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfVariableByte(u16 y)
{
    u8 way;

    wr8(field_scratch_word, variable_byte((u16)(y + 1)));
    wr8(field_scratch_count, variable_byte((u16)(y + 2)));
    way = script_byte((u16)(y + 3));
    wr16(field_scratch_c3, (u16)(y + 4));
    return compare_bytes(way, LO(y + 3));
}

/*
 * @routine C0:63A4 EventIfVariableWord
 * WHAT IT DOES: Event command $15: goes on if two variables compare in the way asked for; jumps if not.
 * HOW: Two variables, way of comparing, distance.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
 * the last position that register held; c = true.
 */
struct r_x16_y8_c EventIfVariableWord(u16 y)
{
    u16 second;
    u8 way;

    wr16(field_scratch_word, rd16(event_script_variables + script_byte((u16)(y + 1)) * 2));
    second = rd16(script_data + (u16)(y + 2)) & 0x00FF;
    wr16(field_scratch_count, rd16(event_script_variables + second * 2));
    way = script_byte((u16)(y + 3));
    wr16(field_scratch_c3, (u16)(y + 4));
    return compare_words(way, LO(y + 3));
}

/*
 * @routine C0:63E6 EventIfFlags
 * WHAT IT DOES: Event command $16: goes on if a byte of the story's flags compares with a number in the way
 * asked for; jumps if not.
 * HOW: Number of the byte, number to compare with, way of comparing, distance. The way's top bit picks the
 * second 256 bytes of flags. The byte's number is replaced in scratch memory by the byte.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte it
 * was read with; c = true.
 */
struct r_x16_y8_c EventIfFlags(u16 y)
{
    u16 flags = 0;
    u8 way;

    wr8(field_scratch_word, script_byte((u16)(y + 1)));
    wr8(field_scratch_count, script_byte((u16)(y + 2)));
    way = script_byte((u16)(y + 3));
    wr16(field_scratch_c3, (u16)(y + 4));
    if (way & 0x80) {
        way &= 0x7F;
        flags = 0x0100;
    }
    wr8(field_scratch_row, way);
    flags |= rd8(field_scratch_word);
    wr8(field_scratch_word, rd8(story_progress + flags));
    return compare_bytes(rd8(field_scratch_row), LO(y + 1));
}

/*
 * @routine C0:6442 EventIfStoryBefore
 * WHAT IT DOES: Event command $18: goes on if the story has not yet come to a point; jumps if it has.
 * HOW: The story's progress is the first byte of the flags. Point, distance.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte it
 * was read with; c = true.
 */
struct r_x16_y8_c EventIfStoryBefore(u16 y)
{
    u8 progress = rd8(story_progress);

    if (progress < script_byte((u16)(y + 1))) {
        return (struct r_x16_y8_c){ (u16)(y + 3), LO(y + 1), true };
    }
    wr16(field_scratch_word, script_byte((u16)(y + 2)));
    return (struct r_x16_y8_c){ (u16)(y + 2 + rd16(field_scratch_word)), LO(y + 1), true };
}
