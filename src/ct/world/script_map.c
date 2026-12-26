/* World script commands about the map: changing its tiles, its exits and places, sending tiles, and
   leaving it. */
#include "ct.h"

/* Bytes in one row of the stored map. */
enum { BIG_COLUMNS = 0x60 };

/* The two stored maps. */
enum { MAP_BANK = 0x7E, FIRST_MAP = 0x4000, SECOND_MAP = 0x5800 };

/* The main loop's state that opens the map the party goes to. */
enum { MAIN_LEAVE = 2 };

/* The character whose script place is kept apart. */
enum { LAST_CHARACTER = 7 };

/* The records of the map's exits and places, copied to work RAM when it opens. */
enum { EXITS = 0x7E00, EVENT_PLACES = 0x8300, THIRD_PLACES = 0x8180, PLACE_ON = 0x80 };

/* The list of transfers to video memory, 8 bytes each. */
enum {
    TRANSFER_SOURCE = world_transfers, TRANSFER_BANK = world_transfers + 2,
        TRANSFER_TARGET = world_transfers + 3,
    TRANSFER_LENGTH = world_transfers + 5, TRANSFER_STEP = world_transfers + 7,
    SECOND_SOURCE = world_transfers + 8, SECOND_BANK = world_transfers + 10,
        SECOND_TARGET = world_transfers + 11,
    SECOND_LENGTH = world_transfers + 13, SECOND_STEP = world_transfers + 15
};

/* The bytes that follow the command. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(world_script) + at);
}

static u16 script_word(u16 at)
{
    return rd16(rd24(world_script) + at);
}

static struct r_a16_x16_c_z go_on(u16 bytes, u16 x, bool c)
{
    return (struct r_a16_x16_c_z){ bytes, x, c, false };
}

/*
 * @routine C2:1100 WorldScriptOpenMap
 * WHAT IT DOES: World script command 5: leaves the world map for another map.
 * HOW: The map that is left and the place of the picture's middle are noted twice, for coming
 * back. The command holds the map's number (9 bits) with the way to look above it, and the
 * place to arrive at. The main loop does the rest when it sees its new state.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 5 bytes on; x, the way to look; carry, the lowest bit
 * of the command's second byte; zero clear.
 */
struct r_a16_x16_c_z WorldScriptOpenMap(void)
{
    u16 value = rd16(place_number);
    u16 way;
    u8 high;

    wr16(left_place_number, value);
    wr16(world_return_number, value);
    value = (u16)(rd16(world_layer2_column) + 0x10);
    if (value >= 0xC0) {
        value -= 0xC0;
    }
    wr16(left_x, value);
    wr16(world_return_x, value);
    value = (u16)(rd16(world_layer2_row) + 0x10) & 0x7F;
    wr8(left_y, LO(value));
    wr8(world_return_y, LO(value));
    wr16(place_number, script_word(1) & 0x1FF);
    high = script_byte(2);
    wr8(party_way, high >> 1);
    wr8(party_tile_x, script_byte(3));
    wr8(party_tile_y, script_byte(4));
    way = rd8(party_way) & 3;
    wr8(left_facing, rd8(world_way_to_look + way));
    wr8(world_main_state, MAIN_LEAVE);
    return go_on(5, way, high & 1);
}

/*
 * @routine C2:116B WorldScriptSetTile
 * WHAT IT DOES: World script command 7: changes one big tile of the stored map.
 * HOW: The command holds the layer, x, y and the tile. The row is multiplied by 96 in the
 * processor's multiplier. The picture is not redrawn here.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 5 bytes on; x, the layer's offset; the carry of the
 * address sum; zero clear.
 */
struct r_a16_x16_c_z WorldScriptSetTile(void)
{
    u16 layer = (u16)(((script_word(1) - 1) & 0xFF) * 2);
    u16 place;
    bool carry = false;

    wr16(world_object_tiles, rd16(world_layer_maps + layer));
    wr8(world_object_x_fraction, MAP_BANK);
    wr8(WRMPYA, script_byte(3));
    wr8(WRMPYB, BIG_COLUMNS);
    place = script_word(2) & 0xFF;
    place += rd16(RDMPYL);
    wr16(world_object_tiles, add16(place, rd16(world_object_tiles), &carry));
    place = script_byte(4);
    wr8(rd24(world_object_tiles), LO(place));
    return go_on(5, layer, carry);
}

/*
 * @routine C2:11B2 WorldScriptTakeOver
 * WHAT IT DOES: World script command 8: names the script that is to lead a member of the party.
 * HOW: The command holds the script's address and the character. The address goes to the
 * place of whichever of the three members that is; character 7 has a place of its own. If the
 * character is not in the party nothing happens.
 * WAITS: no.
 * Entry: the script at $58; x, handed on if nothing happens. Exit: a, 4 bytes on; x, the
 * script's address if it was taken; the carry of the last compare; zero clear.
 */
struct r_a16_x16_c_z WorldScriptTakeOver(u16 x)
{
    u8 character, member;
    u16 address;

    wr16(world_look_x, script_word(1));
    character = script_byte(3);
    if (character == LAST_CHARACTER) {
        address = rd16(world_look_x);
        wr16(world_last_character_script, address);
        return go_on(4, address, true);
    }
    if (character == rd8(party_members)) {
        address = rd16(world_look_x);
        wr16(world_walker_scripts, address);
        return go_on(4, address, true);
    }
    if (character == rd8(party_members + 1)) {
        address = rd16(world_look_x);
        wr16(world_walker_scripts + 2, address);
        return go_on(4, address, true);
    }
    member = rd8(party_members + 2);
    if (character == member) {
        address = rd16(world_look_x);
        wr16(world_walker_scripts + 4, address);
        return go_on(4, address, true);
    }
    return go_on(4, x, character >= member);
}

/*
 * @routine C2:17D2 WorldScriptSendTiles
 * WHAT IT DOES: World script command 51: has tiles sent to video memory in the next vertical
 * blank.
 * HOW: The command holds the source's bank, its address, the place in video memory and the
 * length. They become the next entry of the list, which is locked meanwhile.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 8 bytes on; x, the entry; carry clear unless the list
 * wrapped; zero clear.
 */
struct r_a16_x16_c_z WorldScriptSendTiles(void)
{
    u8 entry = rd8(world_transfers_end);

    inc8(world_transfers_being_listed);
    wr8(TRANSFER_BANK + entry, script_byte(1));
    wr8(DP(TRANSFER_STEP, entry), 0x80);
    wr16(DP(TRANSFER_SOURCE, entry), script_word(2));
    wr16(DP(TRANSFER_TARGET, entry), script_word(4));
    wr16(DP(TRANSFER_LENGTH, entry), script_word(6));
    wr8(world_transfers_end, (u8)(entry + 8));
    wr8(world_transfers_being_listed, 0);
    return go_on(8, entry, entry + 8 > 0xFF);
}

/*
 * @routine C2:1947 WorldScriptDrawLayer
 * WHAT IT DOES: World script command 62: draws a whole layer of the map again.
 * HOW: The command's byte is the layer. It writes to video memory at once, so the screen has to
 * be off.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 2 bytes on; x and carry as the drawing leaves them.
 */
struct r_a16_x16_c_z WorldScriptDrawLayer(void)
{
    struct r_x16_c drawn;

    wr8(world_argument_1, script_byte(1));
    drawn = WorldDrawLayer();
    return go_on(2, drawn.x, drawn.c);
}

/*
 * @routine C2:1A52 WorldScriptPlaceOn
 * WHAT IT DOES: World script command 68: makes an exit or a place of the map work.
 * HOW: The command holds which of the three lists and the number in it. The top bit of a
 * record's first byte says that it counts.
 * WAITS: no.
 * Entry: a, whose high byte counts in the list's offset; the script at $58. Exit: a, 3 bytes
 * on; x, the list's offset; the carry of the address sum; zero clear.
 */
struct r_a16_x16_c_z WorldScriptPlaceOn(u16 a)
{
    u16 list = W(HI(a), script_byte(1) << 1);
    bool carry = WorldPlaceListKind(list, list, 1);
    u8 first;

    wr8(world_object_x_fraction, MAP_BANK);
    first = rd8(rd24(world_object_tiles)) | PLACE_ON;
    wr8(rd24(world_object_tiles), first);
    return go_on(3, list, carry);
}

/* The number in the command, kept at $00, times two. The shift's carry goes on. */
static u16 twice_number(u16 a, u16 y, bool *carry)
{
    u16 number = W(HI(a), script_byte((u16)(y + 1)));

    wr16(world_argument_1, number);
    *carry = number >> 15;
    return (u16)(number << 1);
}

/*
 * @routine C2:1A76 WorldFindExit
 * WHAT IT DOES: Finds an exit's record by its number.
 * HOW: Seven bytes each: eight times the number less once.
 * WAITS: no.
 * Entry: a, whose high byte joins the number; y, the byte before the number in the command;
 * the script at $58. Exit: the address at $10; the carry of the last sum.
 */
bool WorldFindExit(u16 a, u16 y)
{
    u16 number = W(HI(a), script_byte((u16)(y + 1)));
    bool carry = false;
    u16 offset;

    wr16(world_argument_1, number);
    offset = (u16)(number << 3);
    offset -= rd16(world_argument_1);
    wr16(world_object_tiles, add16(offset, EXITS, &carry));
    return carry;
}

/*
 * @routine C2:1A8A WorldFindEventPlace
 * WHAT IT DOES: Finds the record of a place that starts a script, by its number.
 * HOW: Three bytes each.
 * WAITS: no.
 * Entry: a, whose high byte joins the number; y, the byte before the number in the command;
 * the script at $58. Exit: the address at $10; the carry of the last sum.
 */
bool WorldFindEventPlace(u16 a, u16 y)
{
    bool carry;
    u16 offset = twice_number(a, y, &carry);

    offset = add16(offset, rd16(world_argument_1), &carry);
    carry = false;
    wr16(world_object_tiles, add16(offset, EVENT_PLACES, &carry));
    return carry;
}

/*
 * @routine C2:1A9B WorldFindThirdPlace
 * WHAT IT DOES: Finds a record of the third list of places by its number.
 * HOW: Three bytes each.
 * WAITS: no.
 * Entry: a, whose high byte joins the number; y, the byte before the number in the command;
 * the script at $58. Exit: the address at $10; the carry of the last sum.
 */
bool WorldFindThirdPlace(u16 a, u16 y)
{
    bool carry;
    u16 offset = twice_number(a, y, &carry);

    offset = add16(offset, rd16(world_argument_1), &carry);
    carry = false;
    wr16(world_object_tiles, add16(offset, THIRD_PLACES, &carry));
    return carry;
}

/*
 * @routine C2:1AAC WorldScriptPlaceOff
 * WHAT IT DOES: World script command 69: makes an exit or a place of the map do nothing.
 * HOW: As for making one work, with the top bit taken away.
 * WAITS: no.
 * Entry: a, whose high byte counts in the list's offset; the script at $58. Exit: a, 3 bytes
 * on; x, the list's offset; the carry of the address sum; zero clear.
 */
struct r_a16_x16_c_z WorldScriptPlaceOff(u16 a)
{
    u16 list = W(HI(a), script_byte(1) << 1);
    bool carry = WorldPlaceListKind(list, list, 1);
    u8 first;

    wr8(world_object_x_fraction, MAP_BANK);
    first = rd8(rd24(world_object_tiles)) & (u8)~PLACE_ON;
    wr8(rd24(world_object_tiles), first);
    return go_on(3, list, carry);
}

/* The address in a stored map that the command names from `at` on by layer, x and y, goes to
   `pointer`. */
static void find_big_tile(u16 at, u32 pointer)
{
    u16 place;

    wr16(pointer, script_byte(at) == 1 ? FIRST_MAP : SECOND_MAP);
    wr8(WRMPYA, script_byte(at + 2));
    wr8(WRMPYB, BIG_COLUMNS);
    place = script_byte(at + 1);
    place += rd16(RDMPYL);
    wr16(pointer, (u16)(place + rd16(pointer)));
}

/*
 * @routine C2:1B2F WorldScriptCopyTiles
 * WHAT IT DOES: World script command 79: copies a rectangle of big tiles from one place of the
 * stored maps to another, even from one layer to the other.
 * HOW: The command holds layer, x and y of the source, the same of the goal, then width and
 * height. Row by row through the port to work RAM; a width or height of 0 would be 256.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 9 bytes on; x, the goal of the last row; the carry of
 * the last address sum; zero clear.
 */
struct r_a16_x16_c_z WorldScriptCopyTiles(void)
{
    u16 target;
    bool carry;

    wr8(world_object_x_fraction, MAP_BANK);
    wr8(world_tile_kinds_bank, MAP_BANK);
    find_big_tile(1, world_object_tiles);
    find_big_tile(4, world_tile_kinds_pointer);
    wr8(world_argument_1, script_byte(7));
    wr8(world_argument_2, script_byte(8));
    do {
        u16 column = 0;

        wr8(world_object_state, rd8(world_argument_1));
        target = rd16(world_tile_kinds_pointer);
        wr16(WMADDL, target);
        wr8(WMADDH, MAP_BANK);
        do {
            wr8(WMDATA, rd8(rd24(world_object_tiles) + column));
            column++;
        } while (dec8(world_object_state) != 0);
        wr16(world_object_tiles, (u16)(rd16(world_object_tiles) + BIG_COLUMNS));
        carry = false;
        wr16(world_tile_kinds_pointer, add16(rd16(world_tile_kinds_pointer), BIG_COLUMNS, &carry));
    } while (dec8(world_argument_2) != 0);
    return go_on(9, target, carry);
}

/*
 * @routine C2:1BE0 WorldScriptShowTile
 * WHAT IT DOES: World script command 80: changes one big tile in the picture, not in the
 * stored map.
 * HOW: The command holds the layer, x and y on its screen and the tile. The tile's four words
 * go out as two entries of the list for the vertical blank, one for each line. The
 * layer's two screens lie side by side, so x from 16 on is $400 words further.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 5 bytes on; x, the first entry; carry clear unless the
 * list wrapped; zero clear.
 */
struct r_a16_x16_c_z WorldScriptShowTile(void)
{
    u8 column, line, entry;
    u16 tiles, screen, target, source;

    if (script_byte(1) == 1) {
        tiles = 0x3000;
        screen = 0x6000;
    } else {
        tiles = 0x3800;
        screen = 0x6800;
    }
    wr16(world_object_tiles, tiles);
    wr16(world_tile_kinds_pointer, screen);
    column = (u8)(script_byte(2) << 1) & 0x3F;
    wr8(world_argument_1, column);
    wr8(world_argument_2, 0);
    wr8(world_object_state, column & 0x1F);
    wr8(world_object_frames, 0);
    line = (u8)(script_byte(3) << 1) & 0x1F;
    target = (u16)(line << 5);
    target += rd16(world_tile_kinds_pointer);
    target += rd16(world_object_state);
    wr16(world_tile_kinds_pointer, target);
    if (rd16(world_argument_1) & 0x20) {
        wr16(world_tile_kinds_pointer, (u16)(rd16(world_tile_kinds_pointer) + 0x400));
    }
    source = (u16)((script_word(4) & 0xFF) << 3);
    source += rd16(world_object_tiles);
    wr16(world_object_tiles, source);

    entry = rd8(world_transfers_end);
    inc8(world_transfers_being_listed);
    wr8(TRANSFER_BANK + entry, MAP_BANK);
    wr8(SECOND_BANK + entry, MAP_BANK);
    wr8(DP(TRANSFER_STEP, entry), 0x80);
    wr8(DP(SECOND_STEP, entry), 0x80);
    source = rd16(world_object_tiles);
    wr16(DP(TRANSFER_SOURCE, entry), source);
    wr16(DP(SECOND_SOURCE, entry), (u16)(source + 4));
    target = rd16(world_tile_kinds_pointer);
    wr16(DP(TRANSFER_TARGET, entry), target);
    wr16(DP(SECOND_TARGET, entry), (u16)(target + 0x20));
    wr16(DP(TRANSFER_LENGTH, entry), 4);
    wr16(DP(SECOND_LENGTH, entry), 4);
    wr8(world_transfers_end, (u8)(entry + 16));
    wr8(world_transfers_being_listed, 0);
    return go_on(5, entry, entry + 16 > 0xFF);
}
