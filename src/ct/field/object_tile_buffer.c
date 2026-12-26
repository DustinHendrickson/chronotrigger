/*
 * object_tile_buffer.c: the tiles of the objects' new poses. They are put
 * together in a buffer in work RAM with room for eight blocks of 16 tiles, of
 * which four are given out. A block belongs to one object until its picture
 * is shown.
 */
#include "ct.h"

enum {
    TILE_BYTES = 0x20,
    TILE_NUMBER = 0x07FF,
    BLOCK_FREE = 0x80,
    BLOCKS_IN_LIST = 8,
    BLOCKS_USED = 4,
    BUFFER = 0x3800,
    BLOCK_BYTES = 0x0200
};

/*
 * @routine C0:E534 ObjectTileCopyFlipped
 * WHAT IT DOES: Copies one tile of an object to the tile buffer, turned left to right.
 * HOW: 32 bytes through the work RAM port, each by way of a table that has every byte with
 * its bits in the opposite order. The port goes on by itself, so this tile lands right
 * after the last.
 * WAITS: no.
 * Entry: A the tile's word, Y a place in the pose. Exit: Y the same.
 */
u16 ObjectTileCopyFlipped(u16 tile, u16 at)
{
    u16 from = (u16)((tile & TILE_NUMBER) << 5);
    int i;

    wr16(field_scratch_c5, at);
    for (i = 0; i < TILE_BYTES; i++) {
        u8 row = rd8(rd24(field_source_pointer) + from);

        wr8(WMDATA, rd8(mirrored_bytes + row));
        from++;
    }
    return rd16(field_scratch_c5);
}

/*
 * @routine C0:E687 ObjectTileCopy
 * WHAT IT DOES: Copies one tile of an object to the tile buffer as it is.
 * HOW: 16 words. The tiles lie in work RAM, where they were unpacked, or in one of four
 * banks of the ROM; any other bank number means the last of the four. The work RAM port
 * is then set past the tile, for the case that the next one is turned.
 * WAITS: no.
 * Entry: A the tile's word, Y a place in the pose, the buffer place in work RAM.
 * Exit: Y the same.
 */
u16 ObjectTileCopy(u16 tile, u16 at)
{
    u16 from = (u16)((tile & TILE_NUMBER) << 5);
    u32 graphics;
    u16 to;
    u8 bank;
    u32 i;

    wr16(field_scratch_c5, at);
    from = (u16)(from + rd16(field_source_pointer));
    to = rd16(field_target_pointer);
    bank = rd8(field_source_pointer_bank);
    if (bank == BANK(story_progress)) {
        graphics = story_progress;
    } else if (bank == BANK(object_tiles_bank_1)) {
        graphics = object_tiles_bank_1;
    } else if (bank == BANK(object_tiles_bank_2)) {
        graphics = object_tiles_bank_2;
    } else if (bank == BANK(object_tiles_bank_3)) {
        graphics = object_tiles_bank_3;
    } else {
        graphics = object_tiles_bank_4;
    }
    for (i = 0; i < TILE_BYTES; i += 2) {
        wr16(story_progress + to + i, rd16(graphics + from + i));
    }
    wr16(WMADDL, (u16)(to + TILE_BYTES));
    return rd16(field_scratch_c5);
}

/*
 * @routine C0:E935 ObjectTileRoomClear
 * WHAT IT DOES: Marks the whole tile buffer as free.
 * HOW: Eight entries, though only the first four blocks are ever given out.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectTileRoomClear(void)
{
    u32 i;

    for (i = 0; i < BLOCKS_IN_LIST; i++) {
        wr8(tile_block_owners + i, BLOCK_FREE);
    }
}

/* Finds `count` free blocks in a row and gives them to the current object. */
static struct r_x8_c take_blocks(u8 count)
{
    u8 first, i, object;

    for (first = 0; first <= BLOCKS_USED - count; first++) {
        i = 0;
        while (i < count && (rd8(tile_block_owners + first + i) & BLOCK_FREE) != 0) {
            i++;
        }
        if (i < count) {
            continue;
        }
        object = rd8(current_object);
        for (i = 0; i < count; i++) {
            wr8(tile_block_owners + first + i, object);
        }
        object = rd8(current_object);
        wr16(object_buffer_place + object, (u16)(BUFFER + first * BLOCK_BYTES));
        return (struct r_x8_c){ object, true };
    }
    return (struct r_x8_c){ first, false };
}

/*
 * @routine C0:E952 ObjectTileRoomTake1
 * WHAT IT DOES: Takes one block of the tile buffer, 16 tiles, for the current object.
 * HOW: The first free one of the four. The object remembers where the block starts.
 * WAITS: no.
 * Entry: the current object. Exit: carry set: X the object. Carry clear: none was free.
 */
struct r_x8_c ObjectTileRoomTake1(void)
{
    return take_blocks(1);
}

/*
 * @routine C0:E97A ObjectTileRoomTake2
 * WHAT IT DOES: Takes two blocks in a row, 32 tiles, for the current object.
 * HOW: Tries blocks 0, 1 and 2 as the first.
 * WAITS: no.
 * Entry: the current object. Exit: carry set: X the object. Carry clear: no two were free.
 */
struct r_x8_c ObjectTileRoomTake2(void)
{
    return take_blocks(2);
}

/*
 * @routine C0:E9AA ObjectTileRoomTake3
 * WHAT IT DOES: Takes three blocks in a row, 48 tiles, for the current object.
 * HOW: Tries blocks 0 and 1 as the first.
 * WAITS: no.
 * Entry: the current object. Exit: carry set: X the object. Carry clear: no three were free.
 */
struct r_x8_c ObjectTileRoomTake3(void)
{
    return take_blocks(3);
}

/* Gives back the current object's `count` blocks. */
static void free_blocks(u8 count)
{
    u8 first, i;

    (void)rd8(current_object);
    for (first = 0; first <= BLOCKS_USED - count; first++) {
        u8 owner = rd8(tile_block_owners + first);

        if (owner == rd8(current_object)) {
            for (i = 0; i < count; i++) {
                wr8(tile_block_owners + first + i, BLOCK_FREE);
            }
            return;
        }
    }
}

/*
 * @routine C0:E9E2 ObjectTileRoomFree1
 * WHAT IT DOES: Gives back the block of a small object whose picture was taken over.
 * HOW: Looks for the object's number in the four entries.
 * WAITS: no.
 * Entry: the current object. Exit: Y with its high byte 0; its low byte is left as it was
 * and nobody uses it.
 */
u16 ObjectTileRoomFree1(void)
{
    free_blocks(1);
    return 0;
}

/*
 * @routine C0:E9FF ObjectTileRoomFree2
 * WHAT IT DOES: Gives back the two blocks of a middle sized object.
 * HOW: Looks for the object's number in the first three entries.
 * WAITS: no.
 * Entry: the current object. Exit: Y with its high byte 0; its low byte is left as it was
 * and nobody uses it.
 */
u16 ObjectTileRoomFree2(void)
{
    free_blocks(2);
    return 0;
}

/*
 * @routine C0:EA1F ObjectTileRoomFree3
 * WHAT IT DOES: Gives back the three blocks of a large object.
 * HOW: Looks for the object's number in the first two entries.
 * WAITS: no.
 * Entry: the current object. Exit: Y with its high byte 0; its low byte is left as it was
 * and nobody uses it.
 */
u16 ObjectTileRoomFree3(void)
{
    free_blocks(3);
    return 0;
}

/*
 * @routine C0:EA42 ObjectTileRoomFreeAll
 * WHAT IT DOES: Gives back whatever blocks the current object has, for one that is taken
 * off the screen in the middle of its work.
 * HOW: Finds its first block among the four and goes on as long as the next is its own.
 * WAITS: no.
 * Entry: the current object. Exit: nothing.
 */
void ObjectTileRoomFreeAll(void)
{
    u8 block, owner;

    for (block = 0; block < BLOCKS_USED; block++) {
        owner = rd8(tile_block_owners + block);
        if (owner == rd8(current_object)) {
            break;
        }
    }
    while (block < BLOCKS_USED) {
        wr8(tile_block_owners + block, BLOCK_FREE);
        block++;
        if (block == BLOCKS_USED) {
            break;
        }
        owner = rd8(tile_block_owners + block);
        if (owner != rd8(current_object)) {
            break;
        }
    }
}
