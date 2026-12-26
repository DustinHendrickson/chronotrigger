/* The picture scripts of the world map's objects, their eight commands, and an object's movement. */
#include "ct.h"

/* An object's fields: its slot's address in low work RAM is added. The engine uses the
   same places at the very start of work RAM as scratch. */
enum {
    OBJECT_PICTURES = world_object_animation,         /* 24 bits, where its picture script stands */
    OBJECT_PICTURE_BANK = world_object_animation_bank,
    OBJECT_PICTURE_FRAMES = world_other_y_or_animation_wait,   /* frames left for the command that waits */
    OBJECT_LOOK = world_object_look,
    OBJECT_X_FRACTION = world_object_x_fraction, OBJECT_X = world_object_x,
    OBJECT_Y_FRACTION = world_object_y_fraction, OBJECT_Y = world_object_y,
    OBJECT_X_SPEED_FRACTION = world_object_x_speed_fraction, OBJECT_X_SPEED = world_object_x_speed,
    OBJECT_Y_SPEED_FRACTION = world_object_y_speed_fraction, OBJECT_Y_SPEED = world_object_y_speed
};

/* In OBJECT_LOOK: the picture stays as it is, its time does not run. */
enum { LOOK_STOPPED = 0x40 };

/* The list of transfers to video memory, 8 bytes each. */
enum {
    TRANSFER_SOURCE = world_transfers, TRANSFER_BANK = world_transfers + 2,
        TRANSFER_TARGET = world_transfers + 3,
    TRANSFER_LENGTH = world_transfers + 5, TRANSFER_STEP = world_transfers + 7
};

/* What a command hands back: how many bytes the script goes on, or that it stops here for
   this frame. */
static struct r_a16_z go_on(u16 bytes)
{
    return (struct r_a16_z){ bytes, false };
}

static struct r_a16_z stop_here(void)
{
    return (struct r_a16_z){ 0, true };
}

/* The place in the running object's slot that the command's first byte names. The byte joins
   the high byte that A came with. */
static u16 named_field(u16 a)
{
    return W(HI(a), rd8(rd24(world_picture_step) + 1));
}

/*
 * @routine C2:0E1D WorldPictureScript
 * WHAT IT DOES: Runs the current object's picture script for a frame, which shows its picture.
 * HOW: Commands run one after the other until one says to stop; the script's place goes back
 * into the slot. A command's byte times two is the offset in the table of eight routines.
 * WAITS: no.
 * Entry: the object's slot at $4E. Exit: x, the slot.
 */
u16 WorldPictureScript(void)
{
    u16 object = rd16(world_current_object);

    wr8(world_picture_step + 2, rd8(OBJECT_PICTURE_BANK + object));
    wr16(world_picture_step, rd16(OBJECT_PICTURES + object));
    for (;;) {
        u16 index = (u16)((rd16(rd24(world_picture_step)) & 0xFF) * 2);
        struct r_a16_z next = WorldPictureCommand(index, index);

        if (next.z) {
            break;
        }
        wr16(world_picture_step, (u16)(next.a + rd16(world_picture_step)));
    }
    object = rd16(world_current_object);
    wr16(OBJECT_PICTURES + object, rd16(world_picture_step));
    return object;
}

/*
 * @routine C2:0E5A WorldPictureClearField
 * WHAT IT DOES: Picture command 0: sets a byte of the object's slot to 0.
 * HOW: The command's byte is the place in the slot.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; the script at $52, the slot at $4E.
 * Exit: a, 2 bytes on; not the zero that stops.
 */
struct r_a16_z WorldPictureClearField(u16 a)
{
    u16 field = named_field(a);

    wr8(AT(0x00, rd16(world_current_object)) + field, 0);
    return go_on(2);
}

/*
 * @routine C2:0E6B WorldPictureCountFieldUp
 * WHAT IT DOES: Picture command 1: adds 1 to a byte of the object's slot.
 * HOW: The command's byte is the place in the slot.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; the script at $52, the slot at $4E.
 * Exit: a, 2 bytes on; not the zero that stops.
 */
struct r_a16_z WorldPictureCountFieldUp(u16 a)
{
    u16 field = named_field(a);
    u8 value = rd8(AT(0x00, rd16(world_current_object)) + field);

    wr8(AT(0x00, rd16(world_current_object)) + field, (u8)(value + 1));
    return go_on(2);
}

/*
 * @routine C2:0E7E WorldPictureCountFieldDown
 * WHAT IT DOES: Picture command 2: takes 1 from a byte of the object's slot.
 * HOW: The command's byte is the place in the slot.
 * WAITS: no.
 * Entry: a, whose high byte counts in the place; the script at $52, the slot at $4E.
 * Exit: a, 2 bytes on; not the zero that stops.
 */
struct r_a16_z WorldPictureCountFieldDown(u16 a)
{
    u16 field = named_field(a);
    u8 value = rd8(AT(0x00, rd16(world_current_object)) + field);

    wr8(AT(0x00, rd16(world_current_object)) + field, (u8)(value - 1));
    return go_on(2);
}

/*
 * @routine C2:0E91 WorldPictureGoTo
 * WHAT IT DOES: Picture command 3: goes back in the script, for pictures that repeat.
 * HOW: The command's byte is the distance, with its sign. An original flaw: the zero flag
 * comes from the test of the sign, so a distance forward counts as "stop here" and the
 * script never gets past it. Only distances backward work.
 * WAITS: no.
 * Entry: the script at $52. Exit: a, the distance; zero set if it is not negative.
 */
struct r_a16_z WorldPictureGoTo(void)
{
    u16 distance = rd16(rd24(world_picture_step) + 1) & 0xFF;

    if (distance & 0x80) {
        return (struct r_a16_z){ distance | 0xFF00, false };
    }
    return (struct r_a16_z){ distance, true };
}

/*
 * @routine C2:0EA3 WorldPictureShow
 * WHAT IT DOES: Picture command 4: shows a picture for a number of frames.
 * HOW: The first time the number goes into the slot; after that it counts down, and when it
 * is at 0 the script goes on, all in the same frame. With the "stopped" flag set the picture
 * stays and the count rests. The picture's data lies in the script's own bank.
 * WAITS: no.
 * Entry: the script at $52, the slot at $4E. Exit: a, 4 bytes on when the time is over;
 * otherwise 0 and zero set.
 */
struct r_a16_z WorldPictureShow(void)
{
    u16 object = rd16(world_current_object);

    if (!(rd8(OBJECT_LOOK + object) & LOOK_STOPPED)) {
        if (rd8(OBJECT_PICTURE_FRAMES + object) == 0) {
            wr8(OBJECT_PICTURE_FRAMES + object, rd8(rd24(world_picture_step) + 3));
        } else if (dec8(OBJECT_PICTURE_FRAMES + object) == 0) {
            return go_on(4);
        }
    }
    wr8(world_picture + 2, rd8(world_picture_step + 2));
    wr16(world_picture, rd16(rd24(world_picture_step) + 1));
    WorldShowPicture();
    return stop_here();
}

/*
 * @routine C2:0EDC WorldPictureWait
 * WHAT IT DOES: Picture command 5: shows nothing for a number of frames.
 * HOW: The same count in the slot as for a picture, without its "stopped" flag.
 * WAITS: no.
 * Entry: the script at $52, the slot at $4E. Exit: a, 2 bytes on when the time is over;
 * otherwise 0 and zero set.
 */
struct r_a16_z WorldPictureWait(void)
{
    u16 object = rd16(world_current_object);

    if (rd8(OBJECT_PICTURE_FRAMES + object) == 0) {
        wr8(OBJECT_PICTURE_FRAMES + object, rd8(rd24(world_picture_step) + 1));
    } else if (dec8(OBJECT_PICTURE_FRAMES + object) == 0) {
        return go_on(2);
    }
    return stop_here();
}

/*
 * @routine C2:0F00 WorldPictureSendTiles
 * WHAT IT DOES: Picture command 6: has tiles sent to video memory in the next vertical blank.
 * HOW: The command holds the source's bank, its address, the place in video memory and the
 * length. They become the next entry of the list, which is locked meanwhile.
 * WAITS: no.
 * Entry: the script at $52. Exit: a, 8 bytes on; not the zero that stops.
 */
struct r_a16_z WorldPictureSendTiles(void)
{
    u8 entry = rd8(world_transfers_end);

    inc8(world_transfers_being_listed);
    wr8(TRANSFER_BANK + entry, rd8(rd24(world_picture_step) + 1));
    wr8(DP(TRANSFER_STEP, entry), 0x80);
    wr16(DP(TRANSFER_SOURCE, entry), rd16(rd24(world_picture_step) + 2));
    wr16(DP(TRANSFER_TARGET, entry), rd16(rd24(world_picture_step) + 4));
    wr16(DP(TRANSFER_LENGTH, entry), rd16(rd24(world_picture_step) + 6));
    wr8(world_transfers_end, (u8)(entry + 8));
    wr8(world_transfers_being_listed, 0);
    return go_on(8);
}

/*
 * @routine C2:0F35 WorldPictureEnd
 * WHAT IT DOES: Picture command 7: the script ends; nothing is shown.
 * HOW: It stops here every frame. The carry it sets is read by nobody.
 * WAITS: no.
 * Entry: nothing. Exit: a is 0 and zero set.
 */
struct r_a16_z WorldPictureEnd(void)
{
    return stop_here();
}

/*
 * @routine C2:0F38 WorldMoveObject
 * WHAT IT DOES: Moves the current object by its speed.
 * HOW: x and y are 32 bits each, 16 of them for the parts of a pixel, and so are the speeds.
 * WAITS: no.
 * Entry: the object's slot at $4E. Exit: x, the slot.
 */
u16 WorldMoveObject(void)
{
    u16 object = rd16(world_current_object);
    bool carry = false;
    u16 value;

    value = rd16(OBJECT_X_FRACTION + object);
    wr16(OBJECT_X_FRACTION + object, add16(value, rd16(OBJECT_X_SPEED_FRACTION + object), &carry));
    value = rd16(OBJECT_X + object);
    wr16(OBJECT_X + object, add16(value, rd16(OBJECT_X_SPEED + object), &carry));
    carry = false;
    value = rd16(OBJECT_Y_FRACTION + object);
    wr16(OBJECT_Y_FRACTION + object, add16(value, rd16(OBJECT_Y_SPEED_FRACTION + object), &carry));
    value = rd16(OBJECT_Y + object);
    wr16(OBJECT_Y + object, add16(value, rd16(OBJECT_Y_SPEED + object), &carry));
    return object;
}
