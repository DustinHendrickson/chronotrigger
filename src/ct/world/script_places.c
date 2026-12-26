/* World script commands that change bytes: in the object's own slot and anywhere in low work RAM. */
#include "ct.h"

/* The bytes that follow the command. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(world_script) + at);
}

static u16 script_word(u16 at)
{
    return rd16(rd24(world_script) + at);
}

/* The field of the slot named by the byte at `at`. The high byte that A came with (0 or 1,
   from the command's number) joins it. */
static u16 script_field(u16 a, u16 at)
{
    return W(HI(a), script_byte(at));
}

/* A field in the slot of the object that runs. The pointer is read for each access. */
static u8 read_field(u16 field)
{
    return rd8(AT(0x00, rd16(world_current_object)) + field);
}

static void write_field(u16 field, u8 value)
{
    wr8(AT(0x00, rd16(world_current_object)) + field, value);
}

/* What the commands hand back: how far the script goes on, x, and a clear zero flag. */
static struct r_a16_x16_z go_on(u16 bytes, u16 x)
{
    return (struct r_a16_x16_z){ bytes, x, false };
}

/*
 * @routine C2:120C WorldScriptClearField
 * WHAT IT DOES: World script command 10: sets a byte of the object's slot to 0.
 * HOW: The command's byte is the place in the slot.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
 * Exit: a, 2 bytes on; zero clear.
 */
struct r_a16_z WorldScriptClearField(u16 a)
{
    u16 field = script_field(a, 1);

    write_field(field, 0);
    return (struct r_a16_z){ 2, false };
}

/*
 * @routine C2:121D WorldScriptCountFieldUp
 * WHAT IT DOES: World script command 11: adds 1 to a byte of the object's slot.
 * HOW: The command's byte is the place in the slot.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
 * Exit: a, 2 bytes on; zero clear.
 */
struct r_a16_z WorldScriptCountFieldUp(u16 a)
{
    u16 field = script_field(a, 1);
    u8 value = read_field(field);

    write_field(field, (u8)(value + 1));
    return (struct r_a16_z){ 2, false };
}

/*
 * @routine C2:1230 WorldScriptCountFieldDown
 * WHAT IT DOES: World script command 12: takes 1 from a byte of the object's slot.
 * HOW: The command's byte is the place in the slot.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
 * Exit: a, 2 bytes on; zero clear.
 */
struct r_a16_z WorldScriptCountFieldDown(u16 a)
{
    u16 field = script_field(a, 1);
    u8 value = read_field(field);

    write_field(field, (u8)(value - 1));
    return (struct r_a16_z){ 2, false };
}

/*
 * @routine C2:1243 WorldScriptSetField
 * WHAT IT DOES: World script command 13: sets a byte of the object's slot.
 * HOW: The command holds the place in the slot and the value.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
 * Exit: a, 3 bytes on; x, the place in the slot; zero clear.
 */
struct r_a16_x16_z WorldScriptSetField(u16 a)
{
    u16 field = script_field(a, 1);
    u8 value = script_byte(2);

    write_field(field, value);
    return go_on(3, field);
}

/*
 * @routine C2:1257 WorldScriptSetFieldBits
 * WHAT IT DOES: World script command 14: sets bits in a byte of the object's slot.
 * HOW: The command holds the place in the slot and the bits.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
 * Exit: a, 3 bytes on; x, the place in the slot; zero clear.
 */
struct r_a16_x16_z WorldScriptSetFieldBits(u16 a)
{
    u16 field = script_field(a, 1);
    u8 bits = script_byte(2);

    bits |= read_field(field);
    write_field(field, bits);
    return go_on(3, field);
}

/*
 * @routine C2:126D WorldScriptClearFieldBits
 * WHAT IT DOES: World script command 15: clears bits in a byte of the object's slot.
 * HOW: The command holds the place in the slot and the bits.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
 * Exit: a, 3 bytes on; x, the place in the slot; zero clear.
 */
struct r_a16_x16_z WorldScriptClearFieldBits(u16 a)
{
    u16 field = script_field(a, 1);
    u8 kept = (u8)~script_byte(2);

    kept &= read_field(field);
    write_field(field, kept);
    return go_on(3, field);
}

/*
 * @routine C2:1285 WorldScriptClearByte
 * WHAT IT DOES: World script command 16: sets a byte of low work RAM to 0.
 * HOW: The command holds its address.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 3 bytes on; x, the address; zero clear.
 */
struct r_a16_x16_z WorldScriptClearByte(void)
{
    u16 address = script_word(1);

    wr8(AT(0x00, address), 0);
    return go_on(3, address);
}

/*
 * @routine C2:1296 WorldScriptCountByteUp
 * WHAT IT DOES: World script command 17: adds 1 to a byte of low work RAM.
 * HOW: The command holds its address.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 3 bytes on; x, the address; zero clear.
 */
struct r_a16_x16_z WorldScriptCountByteUp(void)
{
    u16 address = script_word(1);

    inc8(AT(0x00, address));
    return go_on(3, address);
}

/*
 * @routine C2:12A7 WorldScriptCountByteDown
 * WHAT IT DOES: World script command 18: takes 1 from a byte of low work RAM.
 * HOW: The command holds its address.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 3 bytes on; x, the address; zero clear.
 */
struct r_a16_x16_z WorldScriptCountByteDown(void)
{
    u16 address = script_word(1);

    dec8(AT(0x00, address));
    return go_on(3, address);
}

/*
 * @routine C2:12B8 WorldScriptSetByte
 * WHAT IT DOES: World script command 19: sets a byte of low work RAM.
 * HOW: The command holds its address and the value.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 4 bytes on; x, the address; zero clear.
 */
struct r_a16_x16_z WorldScriptSetByte(void)
{
    u16 address = script_word(1);

    wr8(AT(0x00, address), script_byte(3));
    return go_on(4, address);
}

/*
 * @routine C2:12CE WorldScriptSetByteBits
 * WHAT IT DOES: World script command 20: sets bits in a byte of low work RAM.
 * HOW: The command holds its address and the bits.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 4 bytes on; x, the address; zero clear.
 */
struct r_a16_x16_z WorldScriptSetByteBits(void)
{
    u16 address = script_word(1);
    u8 bits = script_byte(3);

    bits |= rd8(AT(0x00, address));
    wr8(AT(0x00, address), bits);
    return go_on(4, address);
}

/*
 * @routine C2:12E7 WorldScriptClearByteBits
 * WHAT IT DOES: World script command 21: clears bits in a byte of low work RAM.
 * HOW: The command holds its address and the bits.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 4 bytes on; x, the address; zero clear.
 */
struct r_a16_x16_z WorldScriptClearByteBits(void)
{
    u16 address = script_word(1);
    u8 kept = (u8)~script_byte(3);

    kept &= rd8(AT(0x00, address));
    wr8(AT(0x00, address), kept);
    return go_on(4, address);
}

/*
 * @routine C2:1302 WorldScriptCopyFieldToByte
 * WHAT IT DOES: World script command 22: copies a byte of the object's slot to low work RAM.
 * HOW: The command holds the place in the slot and the address.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E. Exit: a, 4 bytes on; x, the address; zero clear.
 */
struct r_a16_x16_z WorldScriptCopyFieldToByte(void)
{
    u16 address = script_word(2);
    u16 field = script_word(1) & 0xFF;

    wr8(AT(0x00, address), read_field(field));
    return go_on(4, address);
}

/*
 * @routine C2:131C WorldScriptCopyByteToField
 * WHAT IT DOES: World script command 23: copies a byte of low work RAM to the object's slot.
 * HOW: The command holds the place in the slot and the address.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E. Exit: a, 4 bytes on; x, the address; zero clear.
 */
struct r_a16_x16_z WorldScriptCopyByteToField(void)
{
    u16 address = script_word(2);
    u16 field = script_word(1) & 0xFF;

    write_field(field, rd8(AT(0x00, address)));
    return go_on(4, address);
}

/*
 * @routine C2:1336 WorldScriptCopyField
 * WHAT IT DOES: World script command 24: copies a byte of the object's slot to another.
 * HOW: The command holds the place written, then the place read.
 * WAITS: no.
 * Entry: a, whose high byte counts in both places; the script at $58, the slot at $4E.
 * Exit: a, 3 bytes on; x, the value copied, under that same high byte; zero clear.
 */
struct r_a16_x16_z WorldScriptCopyField(u16 a)
{
    u16 source = script_field(a, 2);
    u8 value = read_field(source);
    u16 target = script_field(a, 1);

    write_field(target, value);
    return go_on(3, W(HI(a), value));
}

/*
 * @routine C2:1350 WorldScriptCopyByte
 * WHAT IT DOES: World script command 25: copies a byte of low work RAM to another.
 * HOW: The command holds the address written, then the address read.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 5 bytes on; x, the address read; zero clear.
 */
struct r_a16_x16_z WorldScriptCopyByte(void)
{
    u16 source = script_word(3);
    u16 target = script_word(1);

    wr8(AT(0x00, target), rd8(AT(0x00, source)));
    return go_on(5, source);
}

/*
 * @routine C2:1ACA WorldScriptAddToField
 * WHAT IT DOES: World script command 70: adds a number to a byte of the object's slot.
 * HOW: The command holds the place in the slot and the number.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
 * Exit: a, 3 bytes on; x, the place in the slot; the sum's carry; zero clear.
 */
struct r_a16_x16_c_z WorldScriptAddToField(u16 a)
{
    u16 field = script_field(a, 1);
    u8 number = script_byte(2);
    bool carry = false;
    u8 sum = add8(number, read_field(field), &carry);

    write_field(field, sum);
    return (struct r_a16_x16_c_z){ 3, field, carry, false };
}

/*
 * @routine C2:1AE1 WorldScriptTakeFromField
 * WHAT IT DOES: World script command 71: takes a number from a byte of the object's slot.
 * HOW: The command holds the place in the slot and the number.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
 * Exit: a, 3 bytes on; x, the place in the slot; carry clear if it went below 0; zero clear.
 */
struct r_a16_x16_c_z WorldScriptTakeFromField(u16 a)
{
    u16 field = script_field(a, 1);
    u8 value = read_field(field);
    bool carry = true;

    value = sub8(value, script_byte(2), &carry);
    write_field(field, value);
    return (struct r_a16_x16_c_z){ 3, field, carry, false };
}

/*
 * @routine C2:1AFB WorldScriptAddToByte
 * WHAT IT DOES: World script command 72: adds a number to a byte of low work RAM.
 * HOW: The command holds its address and the number.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 4 bytes on; x, the address; the sum's carry; zero clear.
 */
struct r_a16_x16_c_z WorldScriptAddToByte(void)
{
    u16 address = script_word(1);
    u8 number = script_byte(3);
    bool carry = false;

    wr8(AT(0x00, address), add8(number, rd8(AT(0x00, address)), &carry));
    return (struct r_a16_x16_c_z){ 4, address, carry, false };
}

/*
 * @routine C2:1B15 WorldScriptTakeFromByte
 * WHAT IT DOES: World script command 73: takes a number from a byte of low work RAM.
 * HOW: The command holds its address and the number.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 4 bytes on; x, the address; carry clear if it went
 * below 0; zero clear.
 */
struct r_a16_x16_c_z WorldScriptTakeFromByte(void)
{
    u16 address = script_word(1);
    u8 value = rd8(AT(0x00, address));
    bool carry = true;

    wr8(AT(0x00, address), sub8(value, script_byte(3), &carry));
    return (struct r_a16_x16_c_z){ 4, address, carry, false };
}
