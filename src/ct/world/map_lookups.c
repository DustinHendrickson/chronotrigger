/* Looking things up on the world map: what an exit or an event place holds,
   and what lies at a spot of the map. */
#include "ct.h"

enum { BLOCKS_PER_ROW = 0x60, WORK_BANK = 0x7E, AREA_MAP = 0x7200, AREAS_PER_ROW = 0x30 };

/*
 * @routine C2:6263 WorldReadExitName
 * WHAT IT DOES: Notes which place name the exit under the leader shows.
 * HOW: A byte of the exit's record.
 * WAITS: no.
 * Entry: the record's offset is noted. Exit: nothing.
 */
void WorldReadExitName(void)
{
    u16 exit = rd16(world_exit_found);

    wr8(world_place_name, rd8(world_exit_names + exit));
}

/*
 * @routine C2:626E WorldReadEventScript
 * WHAT IT DOES: Notes the script that the event place under the leader starts.
 * HOW: The place's record has a number; a table of the world has the script's address.
 * WAITS: no.
 * Entry: the record's offset is noted. The high byte of A takes part in the index; it is 0 in
 * the game. Exit: nothing.
 */
void WorldReadEventScript(u16 a)
{
    u16 place = rd16(world_event_found);
    u16 index = W(HI(a), rd8(world_event_numbers + place) << 1);

    wr8(world_event_script, rd8(world_event_scripts + index));
    wr8(world_event_script_high, rd8(world_event_scripts_high + index));
}

/*
 * @routine C2:6286 WorldReadThirdRecord
 * WHAT IT DOES: Notes the byte that the third kind of place under the leader holds.
 * HOW: A byte of the place's record.
 * WAITS: no.
 * Entry: the record's offset is noted. Exit: nothing.
 */
void WorldReadThirdRecord(void)
{
    u16 place = rd16(world_mark_found);

    wr8(world_mark_value, rd8(world_mark_values + place));
}

/* The offset of a block of the map: 96 blocks a row, the column at $0000 and the row at $0001. */
static u16 block_offset(void)
{
    u16 column;

    wr8(WRMPYA, rd8(world_argument_2));
    wr8(WRMPYB, BLOCKS_PER_ROW);
    column = rd16(world_argument_1) & 0xFF;
    return (u16)(column + rd16(RDMPYL));
}

/*
 * @routine C2:6291 WorldReadBlock
 * WHAT IT DOES: Reads the map at a block, and does nothing with it. Nothing is known to call it.
 * HOW: Row times 96 plus column, through a pointer. Two bytes are read; they stay in A.
 * WAITS: no.
 * Entry: the column, the row and the map's place are noted. Exit: nothing anybody reads.
 */
void WorldReadBlock(void)
{
    u16 at = block_offset();

    (void)rd16(rd24(world_object_tiles) + at);
}

/*
 * @routine C2:62AE WorldReadGround
 * WHAT IT DOES: Says what kind of ground a spot of the map has: whether one can walk, land or stand there.
 * HOW: The spot counts half blocks. The halves of its column and row are the block, whose number
 * picks two bytes of a table, one for its upper and one for its lower half. Each half byte
 * is a corner: the high one the left, the low one the right.
 * WAITS: no.
 * Entry: the spot's column and row; the places of the map and the table. Exit: A, the ground, 0 to 15.
 */
u8 WorldReadGround(void)
{
    u8 column, row, right, ground;
    u16 at, block;

    wr8(world_object_state, 0);
    wr8(world_object_frames, 0);
    wr8(world_sprite_x_or_work_word, 0);
    column = rd8(world_argument_1);
    wr8(world_argument_1, column >> 1);
    wr8(world_object_state, (u8)(rd8(world_object_state) << 1 | (column & 1)));
    row = rd8(world_argument_2);
    wr8(world_argument_2, row >> 1);
    wr8(world_object_frames, (u8)(rd8(world_object_frames) << 1 | (row & 1)));
    at = block_offset();
    block = rd16(rd24(world_object_tiles) + at) & 0xFF;
    at = (u16)((block << 1) + rd16(world_object_frames));
    ground = rd8(rd24(world_tile_kinds_pointer) + at);
    right = rd8(world_object_state);
    wr8(world_object_state, right >> 1);
    if (right & 1) {
        return ground & 0x0F;
    }
    return ground >> 4;
}

/*
 * @routine C2:62ED WorldReadArea
 * WHAT IT DOES: Reads the number, 0 to 15, that a spot has in a second map laid over the world.
 * HOW: The map has 48 bytes a row and two spots a byte, the left one in the high half.
 * WAITS: no.
 * Entry: the spot's column and row. Exit: A, the number; carry, for a left spot the top bit of
 * its right neighbour's number, for a right one always set.
 */
struct r_a16_c WorldReadArea(void)
{
    u16 row, at;
    u8 pair, column;

    wr8(world_object_x_fraction, WORK_BANK);
    wr8(WRMPYA, rd8(world_argument_2));
    wr8(WRMPYB, AREAS_PER_ROW);
    row = rd16(RDMPYL);
    wr16(world_object_tiles, (u16)(AREA_MAP + row));
    at = (rd16(world_argument_1) & 0xFF) >> 1;
    pair = rd8(rd24(world_object_tiles) + at);
    column = rd8(world_argument_1);
    wr8(world_argument_1, column >> 1);
    if (column & 1) {
        return (struct r_a16_c){ pair & 0x0F, true };
    }
    return (struct r_a16_c){ pair >> 4, (pair & 0x08) != 0 };
}
