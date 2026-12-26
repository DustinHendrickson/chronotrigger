/* Routines world scripts call to unpack pictures, to make a pattern,
   and to read and set what the game remembers. */
#include "ct.h"

enum { WORK_BANK = 0x7E, UNPACK_BANK = 0x7F, UNPACK_PLACE = 0x9000, NOBODY = 0x80 };

/* Unpacks what a record of three bytes points at, and hands the record's offset back. */
static u16 unpack_record(u32 addresses, u32 banks, u16 record)
{
    wr16(unpack_source, rd16(addresses + record));
    wr8(unpack_source_bank, rd8(banks + record));
    SystemUnpackDataEntry();
    return record;
}

/*
 * @routine C2:7860 WorldEmptyParty
 * WHAT IT DOES: Takes all three members out of the party. Nothing is known to call it.
 * HOW: $80 stands for an empty place.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldEmptyParty(void)
{
    wr8(party_members, NOBODY);
    wr8(party_members + 1, NOBODY);
    wr8(party_members + 2, NOBODY);
}

/*
 * @routine C2:786F WorldKeepParty
 * WHAT IT DOES: Notes who is in the party.
 * HOW: Three bytes are copied.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldKeepParty(void)
{
    wr8(world_party_kept, rd8(party_members));
    wr8(world_party_kept + 1, rd8(party_members + 1));
    wr8(world_party_kept + 2, rd8(party_members + 2));
}

/*
 * @routine C2:7888 WorldRestoreParty
 * WHAT IT DOES: Puts the party back as it was noted. Nothing is known to call it.
 * HOW: Three bytes are copied.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRestoreParty(void)
{
    wr8(party_members, rd8(world_party_kept));
    wr8(party_members + 1, rd8(world_party_kept + 1));
    wr8(party_members + 2, rd8(world_party_kept + 2));
}

/*
 * @routine C2:7AFC WorldUnpackTiles
 * WHAT IT DOES: Unpacks one of the worlds' blocks of tiles into the second half of work RAM.
 * HOW: The list has three bytes for each.
 * WAITS: no.
 * Entry: the offset in the list at $0008. Exit: X, the record's offset.
 */
u16 WorldUnpackTiles(void)
{
    wr16(unpack_target, UNPACK_PLACE);
    wr8(unpack_target_bank, UNPACK_BANK);
    return unpack_record(world_packed_tiles, world_packed_tiles_banks, rd16(world_look_x));
}

/*
 * @routine C2:7B20 WorldUnpackSecondList
 * WHAT IT DOES: Unpacks a block of another list into the second half of work RAM.
 * HOW: That list too has three bytes for each.
 * WAITS: no.
 * Entry: the offset in the list at $0008. Exit: X, the record's offset.
 */
u16 WorldUnpackSecondList(void)
{
    wr8(unpack_target_bank, UNPACK_BANK);
    wr16(unpack_target, UNPACK_PLACE);
    return unpack_record(world_packed_layer_3, world_packed_second_list_banks, rd16(world_look_x));
}

/*
 * @routine C2:7B44 WorldSetFieldFlagA
 * WHAT IT DOES: Sets bit 0 of byte $AA of what the game remembers.
 * HOW: Read, set, written back. What the bit means is not to be seen here.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSetFieldFlagA(void)
{
    set8(story_flags_world_script_a, 0x01);
}

/*
 * @routine C2:7B4F WorldSetFieldFlagB
 * WHAT IT DOES: Sets bit 3 of byte $19A of what the game remembers.
 * HOW: Read, set, written back. What the bit means is not to be seen here.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSetFieldFlagB(void)
{
    set8(story_flags_world_script_b, 0x08);
}

/*
 * @routine C2:7B5A WorldUnpackFourthSprites
 * WHAT IT DOES: Unpacks the fourth block of sprite tiles into the second half of work RAM.
 * HOW: The list has three bytes for each block, so its record begins at 9.
 * WAITS: no.
 * Entry: nothing. Exit: X, the record's offset.
 */
u16 WorldUnpackFourthSprites(void)
{
    wr16(unpack_target, UNPACK_PLACE);
    wr8(unpack_target_bank, UNPACK_BANK);
    return unpack_record(world_packed_sprite_tiles, world_packed_sprites_banks, 9);
}

/*
 * @routine C2:7B7F WorldUnpackFourthColours
 * WHAT IT DOES: Unpacks the fourth block of the worlds' list of colours to a place the caller names.
 * HOW: The list has three bytes for each block, so its record begins at 9.
 * WAITS: no.
 * Entry: A and X, the bank and the place it goes to. Exit: nothing.
 */
void WorldUnpackFourthColours(u8 bank, u16 place)
{
    wr16(unpack_target, place);
    wr8(unpack_target_bank, bank);
    (void)unpack_record(world_packed_colours, world_packed_colours_banks, 9);
}

/*
 * @routine C2:7B9F WorldUnpackNineteenthColours
 * WHAT IT DOES: Unpacks the nineteenth block of the same list to a fixed place in work RAM.
 * HOW: Its record begins at 54.
 * WAITS: no.
 * Entry: nothing. Exit: X, the record's offset.
 */
u16 WorldUnpackNineteenthColours(void)
{
    wr8(unpack_target_bank, WORK_BANK);
    wr16(unpack_target, 0xC600);
    return unpack_record(world_packed_colours, world_packed_colours_banks, 54);
}

/*
 * @routine C2:7BC4 WorldAskFieldFlag
 * WHAT IT DOES: Tells a script whether bit 1 of byte $F7 of what the game remembers is set.
 * HOW: The answer is 1 or 0. What the bit means is not to be seen here.
 * WAITS: no.
 * Entry: nothing. Exit: the answer at $0000.
 */
void WorldAskFieldFlag(void)
{
    wr8(world_argument_1, 0);
    if (rd8(story_flags_world_script_ask) & 0x02) {
        inc8(world_argument_1);
    }
}

/*
 * @routine C2:7BD1 WorldSetSharedByte
 * WHAT IT DOES: Copies a script's answer to a byte outside the world map's own memory. What it is for is not
 * to be seen here.
 * HOW: One byte is copied.
 * WAITS: no.
 * Entry: the byte at $0000. Exit: nothing.
 */
void WorldSetSharedByte(void)
{
    wr8(song_playing, rd8(world_argument_1));
}

/*
 * @routine C2:7BD8 WorldMakeBlockPattern
 * WHAT IT DOES: Makes four patterns of dots of growing density, from nearly empty to nearly full.
 * HOW: Eight tiles are cleared and the two behind them filled. Then the 32 bytes of a table go
 * into the first bit plane, eight rows a pattern, each pattern into two tiles side by side.
 * WAITS: no.
 * Entry: nothing. Exit: X is 32, carry set.
 */
struct r_x16_c WorldMakeBlockPattern(void)
{
    u16 at, to;
    u8 row;

    wr8(unpacked_dot_patterns, 0);
    wr8(unpacked_full_tiles, 0xFF);
    move_up(unpacked_dot_patterns + 1, unpacked_dot_patterns, 0xFF);
    move_up(unpacked_full_tiles + 1, unpacked_full_tiles, 0x3F);
    to = UNPACK_PLACE;
    for (at = 0; at < 0x20; at++) {
        row = rd8(world_dot_patterns + at);
        wr8(story_progress + to, row);
        wr8(unpacked_object_tiles_next + to, row);
        to = (u16)(to + 2);
        if ((to & 0x0F) == 0) {
            to = (u16)(to + 0x30);
        }
    }
    return (struct r_x16_c){ 0x20, true };
}

/*
 * @routine C2:7C48 WorldSetFieldByteA
 * WHAT IT DOES: Copies a script's answer to byte $CE of what the game remembers.
 * HOW: One byte is copied.
 * WAITS: no.
 * Entry: the byte at $0000. Exit: nothing.
 */
void WorldSetFieldByteA(void)
{
    wr8(story_byte_world_script_a, rd8(world_argument_1));
}

/*
 * @routine C2:7C4F WorldSetFieldByteB
 * WHAT IT DOES: Copies a script's answer to byte $DA of what the game remembers.
 * HOW: One byte is copied.
 * WAITS: no.
 * Entry: the byte at $0000. Exit: nothing.
 */
void WorldSetFieldByteB(void)
{
    wr8(story_byte_world_script_b, rd8(world_argument_1));
}
