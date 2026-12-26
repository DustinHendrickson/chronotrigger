/* Event commands that set the script's variables and the story's flags, and reckon with them. The variables
   are 256 words; the flags lie at the start of the same bank of work RAM, and the first byte of them is how
   far the story has come. */
#include "ct.h"

/* An entry of a table of bytes that the original reads in bank 0. */
static u8 table_byte(u32 table, u8 number)
{
    return rd8(AT(0x00, PTR(table)) + number);
}

/* The script byte at a position. */
static u8 script_byte(u16 at)
{
    return rd8(script_data + at);
}

/* The variable whose number is the byte at a script position. */
static u32 variable_at(u16 at)
{
    return event_script_variables + script_byte(at) * 2;
}

/* The same, where the original reads a whole word and drops its upper half. */
static u32 variable_at_word(u16 at)
{
    return event_script_variables + (rd16(script_data + at) & 0x00FF) * 2;
}

/* The flag byte whose offset is the word at a script position. */
static u32 flags_at(u16 at)
{
    return story_progress + rd16(script_data + at);
}

/* The next command's position, with the register the command read from when that is the same. */
static struct r_x16_y8_c go_on_at(u16 at)
{
    return (struct r_x16_y8_c){ at, LO(at), true };
}

/*
 * @routine C0:68A5 EventSetByte
 * WHAT IT DOES: Event command $4F: sets a variable's low byte to a number.
 * HOW: Number, variable.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = the low byte of the last
 * position that register held; c = true.
 */
struct r_x16_y8_c EventSetByte(u16 y)
{
    u32 variable;

    wr8(field_scratch_word, script_byte((u16)(y + 1)));
    variable = variable_at((u16)(y + 2));
    wr8(variable, rd8(field_scratch_word));
    return (struct r_x16_y8_c){ (u16)(y + 3), LO(y + 1), true };
}

/*
 * @routine C0:68C6 EventSetWord
 * WHAT IT DOES: Event command $50: sets a variable to a 16-bit number.
 * HOW: Number, variable.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = the low byte of the last
 * position that register held; c = true.
 */
struct r_x16_y8_c EventSetWord(u16 y)
{
    u32 variable;

    wr16(field_scratch_word, rd16(script_data + (u16)(y + 1)));
    variable = variable_at_word((u16)(y + 3));
    wr16(variable, rd16(field_scratch_word));
    return (struct r_x16_y8_c){ (u16)(y + 4), LO(y + 1), true };
}

/*
 * @routine C0:68E9 EventCopyByte
 * WHAT IT DOES: Event command $51: copies one variable's low byte to another.
 * HOW: From, to.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = the low byte of the last
 * position that register held; c = true.
 */
struct r_x16_y8_c EventCopyByte(u16 y)
{
    u32 variable;

    wr16(field_scratch_word, rd16(variable_at((u16)(y + 1))));
    variable = variable_at_word((u16)(y + 2));
    wr8(variable, rd8(field_scratch_word));
    return (struct r_x16_y8_c){ (u16)(y + 3), LO(y + 2), true };
}

/*
 * @routine C0:6913 EventCopyWord
 * WHAT IT DOES: Event command $52: copies one variable to another.
 * HOW: From, to.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = the low byte of the last
 * position that register held; c = true.
 */
struct r_x16_y8_c EventCopyWord(u16 y)
{
    u32 variable;

    wr16(field_scratch_word, rd16(variable_at((u16)(y + 1))));
    variable = variable_at_word((u16)(y + 2));
    wr16(variable, rd16(field_scratch_word));
    return (struct r_x16_y8_c){ (u16)(y + 3), LO(y + 2), true };
}

/*
 * @routine C0:693D EventGetFlagByte
 * WHAT IT DOES: Event command $53: puts a byte of the story's flags into a variable.
 * HOW: 16-bit offset, variable. The offset reaches everything in that bank of work RAM.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = the low byte of the last
 * position that register held; c = true.
 */
struct r_x16_y8_c EventGetFlagByte(u16 y)
{
    u32 variable;

    wr16(field_scratch_word, rd16(flags_at((u16)(y + 1))));
    variable = variable_at_word((u16)(y + 3));
    wr8(variable, rd8(field_scratch_word));
    return (struct r_x16_y8_c){ (u16)(y + 4), LO(y + 3), true };
}

/*
 * @routine C0:6964 EventGetFlagWord
 * WHAT IT DOES: Event command $54: puts a word of the story's flags into a variable.
 * HOW: 16-bit offset, variable. The offset reaches everything in that bank of work RAM.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = the low byte of the last
 * position that register held; c = true.
 */
struct r_x16_y8_c EventGetFlagWord(u16 y)
{
    u32 variable;

    wr16(field_scratch_word, rd16(flags_at((u16)(y + 1))));
    variable = variable_at_word((u16)(y + 3));
    wr16(variable, rd16(field_scratch_word));
    return (struct r_x16_y8_c){ (u16)(y + 4), LO(y + 3), true };
}

/*
 * @routine C0:698B EventGetStory
 * WHAT IT DOES: Event command $55: puts how far the story has come into a variable.
 * HOW: One byte.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = the low byte of the last
 * position that register held; c = true.
 */
struct r_x16_y8_c EventGetStory(u16 y)
{
    u32 variable = variable_at((u16)(y + 1));

    wr8(variable, rd8(story_progress));
    return (struct r_x16_y8_c){ (u16)(y + 2), LO(y + 1), true };
}

/*
 * @routine C0:69A6 EventSetFlagByte
 * WHAT IT DOES: Event command $56: sets a byte of the story's flags to a number.
 * HOW: Number, 16-bit offset.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventSetFlagByte(u16 y)
{
    u32 flags;

    wr8(field_scratch_word, script_byte((u16)(y + 1)));
    flags = flags_at((u16)(y + 2));
    wr8(flags, rd8(field_scratch_word));
    return go_on_at((u16)(y + 4));
}

/*
 * @routine C0:69C4 EventPutFlagByte
 * WHAT IT DOES: Event command $58: writes a variable's low byte to the story's flags.
 * HOW: Variable, 16-bit offset.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventPutFlagByte(u16 y)
{
    u32 flags;

    wr16(field_scratch_word, rd16(variable_at((u16)(y + 1))));
    flags = flags_at((u16)(y + 2));
    wr8(flags, rd8(field_scratch_word));
    return go_on_at((u16)(y + 4));
}

/*
 * @routine C0:69EB EventPutFlagWord
 * WHAT IT DOES: Event command $59: writes a variable to the story's flags.
 * HOW: Variable, 16-bit offset.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventPutFlagWord(u16 y)
{
    u32 flags;

    wr16(field_scratch_word, rd16(variable_at((u16)(y + 1))));
    flags = flags_at((u16)(y + 2));
    wr16(flags, rd16(field_scratch_word));
    return go_on_at((u16)(y + 4));
}

/*
 * @routine C0:6A12 EventSetStory
 * WHAT IT DOES: Event command $5A: sets how far the story has come.
 * HOW: One byte.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = the low byte of the last
 * position that register held; c = true.
 */
struct r_x16_y8_c EventSetStory(u16 y)
{
    wr8(story_progress, script_byte((u16)(y + 1)));
    return (struct r_x16_y8_c){ (u16)(y + 2), LO(y + 1), true };
}

/*
 * @routine C0:6A1F EventAddNumber
 * WHAT IT DOES: Event command $5B: adds a number to a variable's low byte.
 * HOW: Number, variable. The high byte does not change.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventAddNumber(u16 y)
{
    u32 variable;
    u8 value;

    wr8(field_scratch_word, script_byte((u16)(y + 1)));
    variable = variable_at((u16)(y + 2));
    value = rd8(variable);
    wr8(variable, (u8)(value + rd8(field_scratch_word)));
    return go_on_at((u16)(y + 3));
}

/*
 * @routine C0:6A45 EventAddByte
 * WHAT IT DOES: Event command $5D: adds one variable's low byte to another's.
 * HOW: What to add, what to add it to.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventAddByte(u16 y)
{
    u32 variable;
    u8 value;

    wr16(field_scratch_word, rd16(variable_at((u16)(y + 1))));
    variable = variable_at_word((u16)(y + 2));
    value = rd8(variable);
    wr8(variable, (u8)(value + rd8(field_scratch_word)));
    return go_on_at((u16)(y + 3));
}

/*
 * @routine C0:6A74 EventAddWord
 * WHAT IT DOES: Event command $5E: adds one variable to another.
 * HOW: What to add, what to add it to.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventAddWord(u16 y)
{
    u32 variable;
    u16 value;

    wr16(field_scratch_word, rd16(variable_at((u16)(y + 1))));
    variable = variable_at_word((u16)(y + 2));
    value = rd16(variable);
    wr16(variable, (u16)(value + rd16(field_scratch_word)));
    return go_on_at((u16)(y + 3));
}

/*
 * @routine C0:6AA3 EventSubtractNumber
 * WHAT IT DOES: Event command $5F: takes a number away from a variable's low byte.
 * HOW: Number, variable. The high byte does not change.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventSubtractNumber(u16 y)
{
    u32 variable;
    u8 value;

    wr8(field_scratch_word, script_byte((u16)(y + 1)));
    variable = variable_at((u16)(y + 2));
    value = rd8(variable);
    wr8(variable, (u8)(value - rd8(field_scratch_word)));
    return go_on_at((u16)(y + 3));
}

/*
 * @routine C0:6AC9 EventSubtractWord
 * WHAT IT DOES: Event command $60: takes a 16-bit number away from a variable.
 * HOW: Number, variable.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventSubtractWord(u16 y)
{
    u32 variable;
    u16 value;

    wr16(field_scratch_word, rd16(script_data + (u16)(y + 1)));
    variable = variable_at_word((u16)(y + 3));
    value = rd16(variable);
    wr16(variable, (u16)(value - rd16(field_scratch_word)));
    return go_on_at((u16)(y + 4));
}

/*
 * @routine C0:6AF1 EventSubtractByte
 * WHAT IT DOES: Event command $61: takes one variable's low byte away from another's.
 * HOW: What to take away, what to take it from.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventSubtractByte(u16 y)
{
    u32 variable;
    u8 value;

    wr16(field_scratch_word, rd16(variable_at((u16)(y + 1))));
    variable = variable_at_word((u16)(y + 2));
    value = rd8(variable);
    wr8(variable, (u8)(value - rd8(field_scratch_word)));
    return go_on_at((u16)(y + 3));
}

/*
 * @routine C0:6B20 EventSetBit
 * WHAT IT DOES: Event command $63: sets one bit of a variable.
 * HOW: Number of the bit, variable. A table gives the bit.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventSetBit(u16 y)
{
    u8 bit = script_byte((u16)(y + 1));
    u32 variable;
    u8 value;

    wr8(field_scratch_word, table_byte(bit_masks, bit));
    variable = variable_at((u16)(y + 2));
    value = rd8(variable);
    wr8(variable, value | rd8(field_scratch_word));
    return go_on_at((u16)(y + 3));
}

/*
 * @routine C0:6B4B EventClearBit
 * WHAT IT DOES: Event command $64: clears one bit of a variable.
 * HOW: Number of the bit, variable. A table gives the seven bits to keep.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventClearBit(u16 y)
{
    u8 bit = script_byte((u16)(y + 1));
    u32 variable;
    u8 value;

    wr8(field_scratch_word, table_byte(bit_clear_table, bit));
    variable = variable_at((u16)(y + 2));
    value = rd8(variable);
    wr8(variable, value & rd8(field_scratch_word));
    return go_on_at((u16)(y + 3));
}

/*
 * @routine C0:6B76 EventSetFlag
 * WHAT IT DOES: Event command $65: sets one of the story's flags.
 * HOW: Number of the bit, number of the byte. A table gives the bit. The bit's number has its top bit set
 * for the second 256 bytes of flags; that bit is moved down with two turns through the carry, whose first
 * value does not matter.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventSetFlag(u16 y, bool c)
{
    u8 bit = script_byte((u16)(y + 1));
    u16 page, at;
    u8 value;

    (void)c;
    wr8(field_scratch_count, bit);
    wr8(field_scratch_word, rd8(bit_masks + (bit & 0x0F)));
    page = (u16)(rd8(field_scratch_count) >> 7 << 8);
    at = page | script_byte((u16)(y + 2));
    value = rd8(story_progress + at);
    wr8(story_progress + at, value | rd8(field_scratch_word));
    return go_on_at((u16)(y + 3));
}

/*
 * @routine C0:6BA4 EventClearFlag
 * WHAT IT DOES: Event command $66: clears one of the story's flags.
 * HOW: Number of the bit, number of the byte. A table gives the seven bits to keep. The bit's number has
 * its top bit set for the second 256 bytes of flags; that bit is moved down with two turns through the
 * carry, whose first value does not matter.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventClearFlag(u16 y, bool c)
{
    u8 bit = script_byte((u16)(y + 1));
    u16 page, at;
    u8 value;

    (void)c;
    wr8(field_scratch_count, bit);
    wr8(field_scratch_word, rd8(bit_clear_table + (bit & 0x0F)));
    page = (u16)(rd8(field_scratch_count) >> 7 << 8);
    at = page | script_byte((u16)(y + 2));
    value = rd8(story_progress + at);
    wr8(story_progress + at, value & rd8(field_scratch_word));
    return go_on_at((u16)(y + 3));
}

/*
 * @routine C0:6BD2 EventAndNumber
 * WHAT IT DOES: Event command $67: keeps only the given bits of a variable's low byte.
 * HOW: Bits to keep, variable.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventAndNumber(u16 y)
{
    u32 variable;
    u8 value;

    wr8(field_scratch_word, script_byte((u16)(y + 1)));
    variable = variable_at((u16)(y + 2));
    value = rd8(variable);
    wr8(variable, value & rd8(field_scratch_word));
    return go_on_at((u16)(y + 3));
}

/*
 * @routine C0:6BF7 EventOrNumber
 * WHAT IT DOES: Event command $69: sets the given bits of a variable's low byte.
 * HOW: Bits, variable.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventOrNumber(u16 y)
{
    u32 variable;
    u8 value;

    wr8(field_scratch_word, script_byte((u16)(y + 1)));
    variable = variable_at((u16)(y + 2));
    value = rd8(variable);
    wr8(variable, value | rd8(field_scratch_word));
    return go_on_at((u16)(y + 3));
}

/*
 * @routine C0:6C1C EventXorNumber
 * WHAT IT DOES: Event command $6B: turns the given bits of a variable's low byte round.
 * HOW: Bits, variable.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventXorNumber(u16 y)
{
    u32 variable;
    u8 value;

    wr8(field_scratch_word, script_byte((u16)(y + 1)));
    variable = variable_at((u16)(y + 2));
    value = rd8(variable);
    wr8(variable, value ^ rd8(field_scratch_word));
    return go_on_at((u16)(y + 3));
}

/*
 * @routine C0:6C41 EventShiftRight
 * WHAT IT DOES: Event command $6F: moves the bits of a variable's low byte down.
 * HOW: How many places, variable. The count is run down in scratch memory; 0 would mean 256 places and
 * leaves 0.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventShiftRight(u16 y)
{
    u32 variable;
    u8 value;

    wr8(field_scratch_word, script_byte((u16)(y + 1)));
    variable = variable_at((u16)(y + 2));
    value = rd8(variable);
    do {
        value >>= 1;
    } while (dec8(field_scratch_word) != 0);
    wr8(variable, value);
    return go_on_at((u16)(y + 3));
}

/*
 * @routine C0:6C69 EventIncrementByte
 * WHAT IT DOES: Event command $71: adds 1 to a variable's low byte.
 * HOW: The high byte does not change.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventIncrementByte(u16 y)
{
    inc8(variable_at((u16)(y + 1)));
    return go_on_at((u16)(y + 2));
}

/*
 * @routine C0:6C85 EventIncrementWord
 * WHAT IT DOES: Event command $72: adds 1 to a variable.
 * HOW: The whole word.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventIncrementWord(u16 y)
{
    inc16(variable_at((u16)(y + 1)));
    return go_on_at((u16)(y + 2));
}

/*
 * @routine C0:6CA1 EventDecrementByte
 * WHAT IT DOES: Event command $73: takes 1 from a variable's low byte.
 * HOW: The high byte does not change.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventDecrementByte(u16 y)
{
    dec8(variable_at((u16)(y + 1)));
    return go_on_at((u16)(y + 2));
}

/*
 * @routine C0:6CBD EventSetByteToOne
 * WHAT IT DOES: Event command $75: sets a variable's low byte to 1.
 * HOW: The high byte does not change.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventSetByteToOne(u16 y)
{
    wr8(variable_at((u16)(y + 1)), 1);
    return go_on_at((u16)(y + 2));
}

/*
 * @routine C0:6CD6 EventSetWordToOne
 * WHAT IT DOES: Event command $76: sets a variable to 1.
 * HOW: The whole word.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventSetWordToOne(u16 y)
{
    wr16(variable_at((u16)(y + 1)), 1);
    return go_on_at((u16)(y + 2));
}

/*
 * @routine C0:6CF0 EventSetByteToZero
 * WHAT IT DOES: Event command $77: sets a variable's low byte to 0.
 * HOW: The high byte does not change.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventSetByteToZero(u16 y)
{
    wr8(variable_at((u16)(y + 1)), 0);
    return go_on_at((u16)(y + 2));
}

/*
 * @routine C0:6D09 EventRandom
 * WHAT IT DOES: Event command $7F: puts a random number, 0 to 255, into a variable's low byte.
 * HOW: A counter goes on by one and picks the next byte of a table of 256.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventRandom(u16 y)
{
    u8 step = (u8)(rd8(field_random_index) + 1);
    u32 variable;

    wr8(field_random_index, step);
    wr8(field_scratch_word, rd8(random_numbers + step));
    variable = variable_at((u16)(y + 1));
    wr8(variable, rd8(field_scratch_word));
    return go_on_at((u16)(y + 2));
}
