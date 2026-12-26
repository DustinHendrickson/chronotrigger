/* World script commands that jump if a byte is this or that: a byte of the object's slot, or of low
   work RAM. */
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

/* The field of the slot named by the command's first byte. The high byte that A came with
   (0 or 1, from the command's number) joins it. */
static u16 script_field(u16 a)
{
    return W(HI(a), script_byte(1));
}

/* A field in the slot of the object that runs. The pointer is read for each access. */
static u8 read_field(u16 field)
{
    return rd8(AT(0x00, rd16(world_current_object)) + field);
}

/* The jump: the distance from this command, a signed byte at `at`. A distance back is a
   negative word whatever `high` is; one forward keeps `high` as its high byte. A distance
   of 0 leaves the zero flag set, which stops the script at this command for the frame. */
static struct r_a16_x16_c_z jump(u16 at, u8 high, u16 x)
{
    u8 distance = script_byte(at);
    u16 a = W(high, distance);

    if (distance & 0x80) {
        a |= 0xFF00;
    }
    return (struct r_a16_x16_c_z){ a, x, false, distance == 0 };
}

static struct r_a16_x16_c_z go_on(u16 bytes, u16 x, bool c)
{
    return (struct r_a16_x16_c_z){ bytes, x, c, false };
}

/* The same without an x that anybody reads. */
static struct r_a16_c_z without_x(struct r_a16_x16_c_z next)
{
    return (struct r_a16_c_z){ next.a, next.c, next.z };
}

/*
 * @routine C2:1375 WorldScriptLoop
 * WHAT IT DOES: World script command 27: takes 1 from a byte of the object's slot and jumps
 * until it is 0.
 * HOW: The command holds the place in the slot and the distance, counted from the command. As in
 * all these commands a distance of 0 would stop the script for the frame.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; c, handed on if it does not jump; the
 * script at $58, the slot at $4E. Exit: a, the distance or 3; carry clear after a jump.
 */
struct r_a16_c_z WorldScriptLoop(u16 a, bool c)
{
    u16 field = script_field(a);
    u8 left = (u8)(read_field(field) - 1);

    wr8(AT(0x00, rd16(world_current_object)) + field, left);
    if (left != 0) {
        return without_x(jump(2, HI(a), 0));
    }
    return without_x(go_on(3, 0, c));
}

/*
 * @routine C2:1398 WorldScriptIfFieldZero
 * WHAT IT DOES: World script command 28: jumps if a byte of the object's slot is 0.
 * HOW: The command holds the place in the slot and the distance.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; c, handed on if it does not jump; the
 * script at $58, the slot at $4E. Exit: a, the distance or 3; carry clear after a jump.
 */
struct r_a16_c_z WorldScriptIfFieldZero(u16 a, bool c)
{
    if (read_field(script_field(a)) == 0) {
        return without_x(jump(2, HI(a), 0));
    }
    return without_x(go_on(3, 0, c));
}

/*
 * @routine C2:13B8 WorldScriptIfFieldNotZero
 * WHAT IT DOES: World script command 29: jumps if a byte of the object's slot is not 0.
 * HOW: The command holds the place in the slot and the distance.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; c, handed on if it does not jump; the
 * script at $58, the slot at $4E. Exit: a, the distance or 3; carry clear after a jump.
 */
struct r_a16_c_z WorldScriptIfFieldNotZero(u16 a, bool c)
{
    if (read_field(script_field(a)) != 0) {
        return without_x(jump(2, HI(a), 0));
    }
    return without_x(go_on(3, 0, c));
}

/*
 * @routine C2:13D8 WorldScriptIfFieldNot
 * WHAT IT DOES: World script command 30: jumps if a byte of the object's slot is not a value.
 * HOW: The command holds the place in the slot, the value and the distance.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
 * Exit: a, the distance or 4; x, the place in the slot; carry set if it does not jump.
 */
struct r_a16_x16_c_z WorldScriptIfFieldNot(u16 a)
{
    u16 field = script_field(a);
    u8 value = script_byte(2);

    if (value != read_field(field)) {
        return jump(3, HI(a), field);
    }
    return go_on(4, field, true);
}

/*
 * @routine C2:13FC WorldScriptIfField
 * WHAT IT DOES: World script command 31: jumps if a byte of the object's slot is a value.
 * HOW: The command holds the place in the slot, the value and the distance.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
 * Exit: a, the distance or 4; x, the place in the slot; carry clear after a jump, otherwise
 * set if the value is the larger.
 */
struct r_a16_x16_c_z WorldScriptIfField(u16 a)
{
    u16 field = script_field(a);
    u8 value = script_byte(2);
    u8 found = read_field(field);

    if (value == found) {
        return jump(3, HI(a), field);
    }
    return go_on(4, field, value >= found);
}

/*
 * @routine C2:1420 WorldScriptIfFieldBits
 * WHAT IT DOES: World script command 32: jumps if any of some bits is set in a byte of the
 * object's slot.
 * HOW: The command holds the place in the slot, the bits and the distance.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; c, handed on if it does not jump; the
 * script at $58, the slot at $4E. Exit: a, the distance or 4; x, the place in the slot;
 * carry clear after a jump.
 */
struct r_a16_x16_c_z WorldScriptIfFieldBits(u16 a, bool c)
{
    u16 field = script_field(a);
    u8 bits = script_byte(2);

    if ((bits & read_field(field)) != 0) {
        return jump(3, HI(a), field);
    }
    return go_on(4, field, c);
}

/*
 * @routine C2:1444 WorldScriptIfNoFieldBits
 * WHAT IT DOES: World script command 33: jumps if none of some bits is set in a byte of the
 * object's slot.
 * HOW: The command holds the place in the slot, the bits and the distance.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; c, handed on if it does not jump; the
 * script at $58, the slot at $4E. Exit: a, the distance or 4; x, the place in the slot;
 * carry clear after a jump.
 */
struct r_a16_x16_c_z WorldScriptIfNoFieldBits(u16 a, bool c)
{
    u16 field = script_field(a);
    u8 bits = script_byte(2);

    if ((bits & read_field(field)) == 0) {
        return jump(3, 0, field);
    }
    return go_on(4, field, c);
}

/*
 * @routine C2:1469 WorldScriptIfByteZero
 * WHAT IT DOES: World script command 34: jumps if a byte of low work RAM is 0.
 * HOW: The command holds its address and the distance.
 * WAITS: no.
 * Entry: the script at $58; c, handed on if it does not jump.
 * Exit: a, the distance or 4; x, the address; carry clear after a jump.
 */
struct r_a16_x16_c_z WorldScriptIfByteZero(bool c)
{
    u16 address = script_word(1);

    if (rd8(AT(0x00, address)) == 0) {
        return jump(3, 0, address);
    }
    return go_on(4, address, c);
}

/*
 * @routine C2:148B WorldScriptIfByteNotZero
 * WHAT IT DOES: World script command 35: jumps if a byte of low work RAM is not 0.
 * HOW: The command holds its address and the distance.
 * WAITS: no.
 * Entry: the script at $58; c, handed on if it does not jump.
 * Exit: a, the distance or 4; x, the address; carry clear after a jump.
 */
struct r_a16_x16_c_z WorldScriptIfByteNotZero(bool c)
{
    u16 address = script_word(1);

    if (rd8(AT(0x00, address)) != 0) {
        return jump(3, 0, address);
    }
    return go_on(4, address, c);
}

/*
 * @routine C2:14AD WorldScriptIfByteNot
 * WHAT IT DOES: World script command 36: jumps if a byte of low work RAM is not a value.
 * HOW: The command holds its address, the value and the distance.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, the distance or 5; x, the address; carry set if it does
 * not jump.
 */
struct r_a16_x16_c_z WorldScriptIfByteNot(void)
{
    u16 address = script_word(1);
    u8 value = script_byte(3);

    if (value != rd8(AT(0x00, address))) {
        return jump(4, 0, address);
    }
    return go_on(5, address, true);
}

/*
 * @routine C2:14D2 WorldScriptIfByte
 * WHAT IT DOES: World script command 37: jumps if a byte of low work RAM is a value.
 * HOW: The command holds its address, the value and the distance.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, the distance or 5; x, the address; carry clear after a
 * jump, otherwise set if the value is the larger.
 */
struct r_a16_x16_c_z WorldScriptIfByte(void)
{
    u16 address = script_word(1);
    u8 value = script_byte(3);
    u8 found = rd8(AT(0x00, address));

    if (value == found) {
        return jump(4, 0, address);
    }
    return go_on(5, address, value >= found);
}

/*
 * @routine C2:14F7 WorldScriptIfByteBits
 * WHAT IT DOES: World script command 38: jumps if any of some bits is set in a byte of low
 * work RAM.
 * HOW: The command holds its address, the bits and the distance.
 * WAITS: no.
 * Entry: the script at $58; c, handed on if it does not jump.
 * Exit: a, the distance or 5; x, the address; carry clear after a jump.
 */
struct r_a16_x16_c_z WorldScriptIfByteBits(bool c)
{
    u16 address = script_word(1);
    u8 bits = script_byte(3);

    if ((bits & rd8(AT(0x00, address))) != 0) {
        return jump(4, 0, address);
    }
    return go_on(5, address, c);
}

/*
 * @routine C2:151C WorldScriptIfNoByteBits
 * WHAT IT DOES: World script command 39: jumps if none of some bits is set in a byte of low
 * work RAM.
 * HOW: The command holds its address, the bits and the distance.
 * WAITS: no.
 * Entry: the script at $58; c, handed on if it does not jump.
 * Exit: a, the distance or 5; x, the address; carry clear after a jump.
 */
struct r_a16_x16_c_z WorldScriptIfNoByteBits(bool c)
{
    u16 address = script_word(1);
    u8 bits = script_byte(3);

    if ((bits & rd8(AT(0x00, address))) == 0) {
        return jump(4, 0, address);
    }
    return go_on(5, address, c);
}

/*
 * @routine C2:1541 WorldScriptIfByteBelow
 * WHAT IT DOES: World script command 76: jumps if a byte of low work RAM is less than a value.
 * HOW: The command holds its address, the value and the distance. The byte is read as a word.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, the distance or 5; x, the address; carry set if it does
 * not jump.
 */
struct r_a16_x16_c_z WorldScriptIfByteBelow(void)
{
    u16 address = script_word(1);
    u8 found = LO(rd16(AT(0x00, address)));

    if (found < script_byte(3)) {
        return jump(4, 0, address);
    }
    return go_on(5, address, true);
}

/*
 * @routine C2:1566 WorldScriptIfByteFrom
 * WHAT IT DOES: World script command 77: jumps if a byte of low work RAM is a value or more.
 * HOW: The command holds its address, the value and the distance. The byte is read as a word.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, the distance or 5; x, the address; carry clear either way.
 */
struct r_a16_x16_c_z WorldScriptIfByteFrom(void)
{
    u16 address = script_word(1);
    u8 found = LO(rd16(AT(0x00, address)));

    if (found >= script_byte(3)) {
        return jump(4, 0, address);
    }
    return go_on(5, address, false);
}
