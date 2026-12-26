/* Event commands that read and write any place in memory, and the one that copies a block out of the script
   itself. */
#include "ct.h"

enum { BANK_7E = 0x7E, BANK_7F = 0x7F, COPY_HEAD = 3 };

/* The script byte at a position. */
static u8 script_byte(u16 at)
{
    return rd8(script_data + at);
}

/*
 * @routine C0:67C7 EventReadWord
 * WHAT IT DOES: Event command $49: puts a word from anywhere in memory into a variable.
 * HOW: A 24-bit address, then the variable.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; c = true.
 */
struct r_x16_c EventReadWord(u16 y)
{
    u16 variable = EventReadAddressAndVariable(y);

    wr16(event_script_variables + variable, rd16(rd24(field_source_pointer)));
    return (struct r_x16_c){ (u16)(rd16(field_scratch_word) + 1), true };
}

/*
 * @routine C0:67D7 EventWriteByte
 * WHAT IT DOES: Event command $4A: writes a byte to anywhere in memory.
 * HOW: A 24-bit address, then the byte.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; c = true.
 */
struct r_x16_c EventWriteByte(u16 y)
{
    u16 at = EventReadTargetAddress(y);
    u8 value = script_byte(at);

    wr8(rd24(field_target_pointer), value);
    return (struct r_x16_c){ (u16)(at + 1), true };
}

/*
 * @routine C0:67E3 EventReadTargetAddress
 * WHAT IT DOES: Takes the 24-bit address that a command to write memory names.
 * HOW: A byte at a time into a pointer in the direct page.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: the position after the address.
 */
u16 EventReadTargetAddress(u16 y)
{
    wr8(field_target_pointer, script_byte((u16)(y + 1)));
    wr8(field_target_pointer_page, script_byte((u16)(y + 2)));
    wr8(field_target_pointer_bank, script_byte((u16)(y + 3)));
    return (u16)(y + 4);
}

/*
 * @routine C0:67FB EventWriteWord
 * WHAT IT DOES: Event command $4B: writes a word to anywhere in memory.
 * HOW: A 24-bit address, then the word.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; c = true.
 */
struct r_x16_c EventWriteWord(u16 y)
{
    u16 at = EventReadTargetAddress(y);
    u16 value = rd16(script_data + at);

    wr16(rd24(field_target_pointer), value);
    return (struct r_x16_c){ (u16)(at + 2), true };
}

/*
 * @routine C0:680C EventWriteVariableByte
 * WHAT IT DOES: Event command $4C: writes a variable's low byte to anywhere in memory.
 * HOW: A 24-bit address, then the variable.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; c = true.
 */
struct r_x16_c EventWriteVariableByte(u16 y)
{
    u16 at = EventReadTargetAddress(y);
    u8 variable = script_byte(at);
    u8 value;

    wr16(field_scratch_word, at);
    value = rd8(event_script_variables + variable * 2);
    wr8(rd24(field_target_pointer), value);
    return (struct r_x16_c){ (u16)(rd16(field_scratch_word) + 1), true };
}

/*
 * @routine C0:6829 EventWriteVariableWord
 * WHAT IT DOES: Event command $4D: writes a variable to anywhere in memory.
 * HOW: A 24-bit address, then the variable.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; c = true.
 */
struct r_x16_c EventWriteVariableWord(u16 y)
{
    u16 at = EventReadTargetAddress(y);
    u8 variable = script_byte(at);
    u16 value;

    wr16(field_scratch_word, at);
    value = rd16(event_script_variables + variable * 2);
    wr16(rd24(field_target_pointer), value);
    return (struct r_x16_c){ (u16)(rd16(field_scratch_word) + 1), true };
}

/*
 * @routine C0:6846 EventCopyBlock
 * WHAT IT DOES: Event command $4E: copies the bytes that follow in the script to a place in work RAM.
 * Scripts carry colours and the like this way.
 * HOW: Target address, its bank, a length, the bytes. The length counts itself too, so it is 2 more than
 * the bytes. Only the bank $7E is told from others: anything else means $7F.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position after the bytes; y = the low byte
 * of the address after the copy; c = true.
 */
struct r_x16_y8_c EventCopyBlock(u16 y)
{
    u16 target = rd16(script_data + (u16)(y + 1));
    u8 bank = script_byte((u16)(y + 3));
    u16 last, source;
    u32 count;

    wr16(field_scratch_c1, (u16)(rd16(script_data + (u16)(y + 4)) - COPY_HEAD));
    source = (u16)(y + 6 + PTR(script_data));
    last = rd16(field_scratch_c1);
    count = (u32)last + 1;
    if (bank == BANK_7E) {
        move_up(AT(BANK_7E, target), AT(BANK_7F, source), count);
    } else {
        move_up(AT(BANK_7F, target), AT(BANK_7F, source), count);
    }
    return (struct r_x16_y8_c){ (u16)(source + count - PTR(script_data)), LO(target + count), true };
}
