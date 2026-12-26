/* Far routines world scripts call to unpack pictures, to read and set what the game remembers, and
   to draw the whole world small. */
#include "ct.h"

enum { WORK_BANK = 0x7E, UNPACK_BANK = 0x7F };

/* Unpacks what a record of three bytes points at to a place in the second half of work RAM, and
   hands the record's offset back. */
static u16 unpack_record(u16 target, u32 addresses, u32 banks, u16 record)
{
    wr16(unpack_target, target);
    wr8(unpack_target_bank, UNPACK_BANK);
    wr16(unpack_source, rd16(addresses + record));
    wr8(unpack_source_bank, rd8(banks + record));
    SystemUnpackDataEntry();
    return record;
}

/*
 * @routine C6:E028 WorldUnpackThirdSprites
 * WHAT IT DOES: Unpacks the third block of the worlds' sprite tiles to $7F:9000.
 * HOW: The list has three bytes for each block, so its record begins at 6.
 * WAITS: no.
 * Entry: nothing. Exit: X, the record's offset.
 */
u16 WorldUnpackThirdSprites(void)
{
    return unpack_record(0x9000, world_packed_sprite_tiles, world_packed_sprites_banks, 0x06);
}

/*
 * @routine C6:E04D WorldUnpackSecondColours
 * WHAT IT DOES: Unpacks the second block of the worlds' colours to $7F:8C00.
 * HOW: The list has three bytes for each block, so its record begins at 3.
 * WAITS: no.
 * Entry: nothing. Exit: X, the record's offset.
 */
u16 WorldUnpackSecondColours(void)
{
    return unpack_record(0x8C00, world_packed_colours, world_packed_colours_banks, 0x03);
}

/*
 * @routine C6:E64A WorldUnpackFourteenthSprites
 * WHAT IT DOES: Unpacks the fourteenth block of the worlds' sprite tiles to $7F:9000.
 * HOW: The list has three bytes for each block, so its record begins at $27.
 * WAITS: no.
 * Entry: nothing. Exit: X, the record's offset.
 */
u16 WorldUnpackFourteenthSprites(void)
{
    return unpack_record(0x9000, world_packed_sprite_tiles, world_packed_sprites_banks, 0x27);
}

/*
 * @routine C6:E66F WorldUnpackThirdColours
 * WHAT IT DOES: Unpacks the third block of the worlds' colours to $7F:8C00.
 * HOW: The list has three bytes for each block, so its record begins at 6.
 * WAITS: no.
 * Entry: nothing. Exit: X, the record's offset.
 */
u16 WorldUnpackThirdColours(void)
{
    return unpack_record(0x8C00, world_packed_colours, world_packed_colours_banks, 0x06);
}

/*
 * @routine C6:E237 WorldAskStoryNumber
 * WHAT IT DOES: Gives a script the number from 0 to 15 that four bits of the game's memory hold.
 * HOW: The bits are 2 to 5 of the third of the sixteen bytes that are copied from $7F:01F0 when the
 * world map starts.
 * WAITS: no.
 * Entry: nothing. Exit: the number at $00; carry clear.
 */
bool WorldAskStoryNumber(void)
{
    wr8(world_argument_1, (rd8(world_story_number_bits) & 0x3C) >> 2);
    return false;
}

/*
 * @routine C6:E2AF WorldClearSharedByte
 * WHAT IT DOES: Sets the byte at $7F:0062 to 0. What it is for is not to be seen here.
 * HOW: One byte is written.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldClearSharedByte(void)
{
    wr8(world_shared_byte_cleared, 0);
}

/*
 * @routine C6:E63D WorldKeepSongInBattle
 * WHAT IT DOES: Lets the song go on when a battle begins.
 * HOW: Sets the byte that the start of a battle looks at to 1.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldKeepSongInBattle(void)
{
    wr8(battle_song_off, 1);
}

/*
 * @routine C6:E644 WorldChangeSongInBattle
 * WHAT IT DOES: Lets battles have their own song again.
 * HOW: Sets the same byte to 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldChangeSongInBattle(void)
{
    wr8(battle_song_off, 0);
}

/*
 * @routine C6:EE31 WorldSetStoryByte
 * WHAT IT DOES: Stores a script's number in a byte of the story's memory.
 * HOW: Copies the byte at $00 to $7F:00CD.
 * WAITS: no.
 * Entry: the number at $00. Exit: nothing.
 */
void WorldSetStoryByte(void)
{
    wr8(story_byte_epoch_arrival, rd8(world_argument_1));
}

/*
 * @routine C6:EE38 WorldClearStoryBit
 * WHAT IT DOES: Clears the lowest bit of the byte at $7F:01F5. Nothing is known to call it.
 * HOW: The other bits stay; bit 1 of the same byte keeps the world map from starting its song.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldClearStoryBit(void)
{
    clear8(story_flags_world_song, 0x01);
}

/* The small picture: 12 by 16 tiles of 64 bytes, from tile 1 on. */
enum { PICTURE = 0x9000, PICTURE_BYTES = 0x3000, TILE_BYTES = 0x40, FIRST_WORD = 0x40 };
enum { BLOCKS_ACROSS = 96, BLOCKS_DOWN = 64, DOT_ROW = 8, TILE_ROW = 12 * TILE_BYTES };

/* Draws the block the caller names, from a list of blocks of eight bytes each. */
static u16 draw_block(u8 block, u32 blocks)
{
    wr16(world_other_y_or_animation_wait, (u16)(block * 8 + rd16(blocks)));
    return WorldDrawSmallBlock();
}

/* One block of the first layer and, over it, the same one of the second. */
static u16 draw_both_layers(void)
{
    u16 across = rd16(world_look_y_or_script_wait);
    u8 block = LO(rd16(AT(WORK_BANK, rd16(world_object_tiles)) + across));

    (void)draw_block(block, world_object_y_fraction);
    across = rd16(world_look_y_or_script_wait);
    block = rd8(AT(WORK_BANK, rd16(world_tile_kinds_pointer)) + across);
    return draw_block(block, world_trail_try);
}

/*
 * @routine C6:E7FA WorldDrawWorldSmall
 * WHAT IT DOES: Draws the whole world as a small mode 7 picture, 96 dots wide and 128 high, and sends
 * it to video memory.
 * HOW: The picture is made at $7F:9000. Every block of the map becomes two dots, one above the
 * other; the second layer is drawn over the first. After eight dots the next tile begins, and after
 * eight rows, which are four rows of blocks, the next row of twelve tiles. Colour 0 is
 * left where neither layer has anything.
 * WAITS: no. It needs a dark screen, as it sends 12288 bytes at once.
 * Entry: the places of the two maps in bank $7E at $10 and $13, and of their blocks at $16 and $19.
 * Exit: X, the last tile that was looked up; carry set.
 */
struct r_x16_c WorldDrawWorldSmall(void)
{
    u16 tile = 0;

    wr16(world_try_x, PICTURE);
    wr16(unpacked_dot_patterns, 0);
    move_up(AT(UNPACK_BANK, PICTURE + 1), AT(UNPACK_BANK, PICTURE), PICTURE_BYTES - 1);
    wr8(world_object_script, UNPACK_BANK);
    wr16(world_look_x, 0);
    do {
        wr16(world_look_y_or_script_wait, 0);
        do {
            tile = draw_both_layers();
            (void)inc16(world_look_y_or_script_wait);
            if ((rd16(world_look_y_or_script_wait) & 7) == 0) {
                wr16(world_try_x, (u16)(rd16(world_try_x) + TILE_BYTES - 7));
            } else {
                (void)inc16(world_try_x);
            }
        } while (rd16(world_look_y_or_script_wait) < BLOCKS_ACROSS);
        wr16(world_object_tiles, (u16)(rd16(world_object_tiles) + BLOCKS_ACROSS));
        wr16(world_tile_kinds_pointer, (u16)(rd16(world_tile_kinds_pointer) + BLOCKS_ACROSS));
        wr16(world_try_x, (u16)(rd16(world_try_x) - (TILE_ROW - 2 * DOT_ROW)));
        (void)inc16(world_look_x);
        if ((rd16(world_look_x) & 3) == 0) {
            wr16(world_try_x, (u16)(rd16(world_try_x) + TILE_ROW - TILE_BYTES));
        }
    } while (rd16(world_look_x) < BLOCKS_DOWN);
    wr16(VMADDL, FIRST_WORD);
    wr16(A1T7L, PICTURE);
    wr16(DAS7L, PICTURE_BYTES);
    wr16(DMAP7, 0x1900);
    wr8(VMAIN, 0x80);
    wr8(A1B7, UNPACK_BANK);
    wr8(MDMAEN, 0x80);
    return (struct r_x16_c){ tile, true };
}

/* The palette of one of a block's tiles, as the high half of a colour's number. */
static u8 tile_palette(u16 high_byte_at)
{
    return (u8)((rd8(AT(WORK_BANK, rd16(world_other_y_or_animation_wait)) + high_byte_at) & 0x1C) << 2);
}

/*
 * @routine C6:E8C7 WorldDrawSmallBlock
 * WHAT IT DOES: Draws one block of the map as two dots of the small picture.
 * HOW: The upper dot stands for the block's upper right tile, the lower one for its lower right one. The
 * colour noted for the tile and the tile's palette make the dot; colour 0 leaves what is there.
 * WAITS: no.
 * Entry: the block's tiles at $0E, the dot's place and bank at $05. Exit: X, the number of the lower tile.
 */
u16 WorldDrawSmallBlock(void)
{
    u16 tile;
    u8 colour;

    wr8(world_argument_1, tile_palette(3));
    wr8(world_argument_2, tile_palette(7));
    tile = rd16(AT(WORK_BANK, rd16(world_other_y_or_animation_wait)) + 2) & 0x3FF;
    colour = rd8(world_tile_colours + tile);
    if (colour != 0) {
        colour |= rd8(world_argument_1);
        wr8(rd24(world_try_x), colour);
    }
    tile = rd16(AT(WORK_BANK, rd16(world_other_y_or_animation_wait)) + 6) & 0x3FF;
    colour = rd8(world_tile_colours + tile);
    if (colour != 0) {
        colour |= rd8(world_argument_2);
        wr8(rd24(world_try_x) + DOT_ROW, colour);
    }
    return tile;
}
