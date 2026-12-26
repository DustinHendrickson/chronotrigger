/* Loading the pictures of the Epoch's dial and starting its objects. */
#include "ct.h"

enum { ENGINE_BANK = 0xC2, WORK_BANK = 0x7E, UNPACK_BANK = 0x7F, UNPACKED = 0x9000, SIGNS = 7 };

/* Object scripts of this screen. */
enum { SCRIPT_FIRST = VER(0x74B8, 0x740C), SCRIPT_SECOND = VER(0x7504, 0x7458) };
enum { SCRIPT_THIRD = VER(0x74AE, 0x7402) };

/* Which of the unpacked tiles go to the sprites' first 64 places. */
enum { TILE_LIST = VER(0x7321, 0x7275) };

/* Sends `count` bytes from the second half of work RAM to video memory, on channel 7. */
static void send_unpacked(u16 vram, u16 mode, u16 source, u16 count)
{
    wr16(VMADDL, vram);
    wr8(VMAIN, 0x80);
    wr16(DMAP7, mode);
    wr16(A1T7L, source);
    wr8(A1B7, UNPACK_BANK);
    wr16(DAS7L, count);
    wr8(MDMAEN, 0x80);
}

/*
 * @routine C2:71F9 WorldEpochUnpack
 * WHAT IT DOES: Unpacks one of the three packed blocks of the dial's screen.
 * HOW: A table has where each lies and where in work RAM it goes: the tiles, the colours and
 * the tile map.
 * WAITS: no.
 * Entry: A, the bank it lies in; its number, 0 to 2, at $0008. Exit: nothing.
 */
void WorldEpochUnpack(u8 bank)
{
    u16 index;

    wr8(unpack_source_bank, bank);
    index = (u16)((rd16(world_look_x) & 0xFF) << 2);
    wr16(unpack_source, rd16(epoch_dial_packed + index));
    wr16(unpack_target, rd16(epoch_dial_packed_targets + index));
    wr8(unpack_target_bank, UNPACK_BANK);
    SystemUnpackDataEntry();
}

/*
 * @routine C2:722C WorldEpochSendBackground
 * WHAT IT DOES: Sends the dots of the background's mode 7 tiles to video memory.
 * HOW: 2048 bytes, 32 tiles, into the high bytes from the start on.
 * WAITS: no.
 * Entry: the screen is dark. Exit: nothing.
 */
void WorldEpochSendBackground(void)
{
    send_unpacked(0x0000, 0x1900, UNPACKED, 0x800);
}

/*
 * @routine C2:7254 WorldEpochSendTileMap
 * WHAT IT DOES: Fills the mode 7 tile map with 16 copies of one block of 32 by 32 tiles.
 * HOW: A table has where each copy begins. The block goes over row by row, 64 bytes each, as
 * the map's own rows are 128 long.
 * WAITS: no.
 * Entry: the screen is dark; the block is unpacked. Exit: nothing.
 */
void WorldEpochSendTileMap(void)
{
    wr16(world_other_x, 0);
    do {
        wr16(world_look_x, rd16(epoch_dial_map_copies + rd16(world_other_x)));
        wr16(world_look_y_or_script_wait, UNPACKED);
        wr8(world_argument_1, 0x20);
        do {
            wr16(VMADDL, rd16(world_look_x));
            wr8(VMAIN, 0x80);
            wr16(DMAP7, 0x1801);
            wr16(A1T7L, rd16(world_look_y_or_script_wait));
            wr8(A1B7, UNPACK_BANK);
            wr16(DAS7L, 0x40);
            wr8(MDMAEN, 0x80);
            wr16(world_look_x, (u16)(rd16(world_look_x) + 0x80));
            wr16(world_look_y_or_script_wait, (u16)(rd16(world_look_y_or_script_wait) + 0x40));
        } while (dec8(world_argument_1) != 0);
        inc16(world_other_x);
        inc16(world_other_x);
    } while (rd16(world_other_x) != 0x20);
}

/*
 * @routine C2:72D8 WorldSendListedTiles
 * WHAT IT DOES: Sends tiles to video memory in the order of a list.
 * HOW: Each byte of the list is a tile of 32 bytes; they go one behind the other.
 * WAITS: no.
 * Entry: how many at $0000, the place in video memory at $0008, the list at $0010 and the tiles
 * at $0013. The screen is dark. Exit: nothing.
 */
void WorldSendListedTiles(void)
{
    u16 tile;

    do {
        tile = rd16(rd24(world_object_tiles)) & 0xFF;
        inc16(world_object_tiles);
        wr16(world_look_y_or_script_wait, (u16)((tile << 5) + rd16(world_tile_kinds_pointer)));
        wr16(DMAP7, 0x1801);
        wr8(VMAIN, 0x80);
        wr16(VMADDL, rd16(world_look_x));
        wr16(A1T7L, rd16(world_look_y_or_script_wait));
        wr8(A1B7, rd8(world_tile_kinds_bank));
        wr16(DAS7L, 0x20);
        wr8(MDMAEN, 0x80);
        wr16(world_look_x, (u16)(rd16(world_look_x) + 0x10));
    } while (dec16(world_argument_1) != 0);
}

/*
 * @routine C2:7361 WorldEpochSpreadDots
 * WHAT IT DOES: Makes the background's mode 7 tiles, which have a byte a dot, from
 * a picture with two dots a byte.
 * HOW: The high half of each byte is the first dot. 1024 bytes become 2048.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldEpochSpreadDots(void)
{
    u16 at;
    u8 dots;

    wr16(WMADDL, UNPACKED);
    wr8(WMADDH, UNPACK_BANK);
    for (at = 0; at != 0x400; at++) {
        dots = rd8(epoch_dial_background + at);
        wr8(WMDATA, dots >> 4);
        wr8(WMDATA, dots & 0x0F);
    }
}

/*
 * @routine C2:7389 WorldEpochLoadDial
 * WHAT IT DOES: Loads everything the dial's screen shows and starts its objects.
 * HOW: The sprites' tiles come first, half of them put together from a list. The colours go to
 * $7E:C000 and, with one entry made white, to the palette that is sent in the next vertical blank.
 * Then the background, and the objects: the needle, two scripts, the background's flow, the seven
 * signs and a last script. A new object begins as a copy of the running one, so the running one's
 * own number is counted up between the signs and put back afterwards.
 * WAITS: no.
 * Entry: the screen is dark. Exit: nothing.
 */
void WorldEpochLoadDial(void)
{
    u16 object;

    wr8(world_look_x, 0);
    WorldEpochUnpack(0xC3);
    send_unpacked(0x6400, 0x1801, 0x9800, 0x800);
    wr16(world_look_x, 0x6000);
    wr16(world_object_tiles, TILE_LIST);
    wr8(world_object_x_fraction, ENGINE_BANK);
    wr16(world_tile_kinds_pointer, UNPACKED);
    wr8(world_tile_kinds_bank, UNPACK_BANK);
    wr16(world_argument_1, 0x40);
    WorldSendListedTiles();
    wr8(world_look_x, 1);
    WorldEpochUnpack(0xC6);
    move_up(AT(WORK_BANK, 0xC000), AT(UNPACK_BANK, 0x8C00), 0x200);
    wr16(epoch_dial_colour_209, 0xFFFF);
    move_up(world_colours, AT(UNPACK_BANK, 0x8C00), 0x200);
    inc8(world_look_x);
    WorldEpochUnpack(0xC6);
    WorldEpochSendTileMap();
    WorldEpochSpreadDots();
    WorldEpochSendBackground();
    WorldStartObject(at_WorldEpochNeedle);
    WorldStartScript(ENGINE_BANK, SCRIPT_FIRST);
    WorldStartScript(ENGINE_BANK, SCRIPT_SECOND);
    WorldStartObject(at_WorldEpochRipple);
    object = rd16(world_current_object);
    wr8(world_look_y_or_script_wait, rd8(world_object_tiles_above + object));
    wr8(world_object_tiles_above + object, 0);
    wr8(world_argument_2, SIGNS);
    do {
        WorldStartObject(at_WorldEpochSign);
        object = rd16(world_current_object);
        inc8(world_object_tiles_above + object);
    } while (dec8(world_argument_2) != 0);
    wr8(world_object_tiles_above + object, rd8(world_look_y_or_script_wait));
    WorldStartScript(ENGINE_BANK, SCRIPT_THIRD);
}
