/* Getting the scenes' pictures and tables out of the ROM and into shape in work RAM. */
#include "ct.h"

enum {
    SECOND_BANK = 0x7F,
    PACKED_AT = 0x0C00,         /* in low work RAM: a picture with two points a byte */
    PICTURE_AT = 0x0200,        /* where pictures are unpacked to in the second bank */
    COPY_AT = 0x2200,           /* and where they are brought into another shape */
    TILE_BYTES = 64,            /* a mode 7 tile */
    TILES = 0x40
};

/* A picture in the second bank to and from the work RAM port, a byte for two points. */
static void port_to_picture(void)
{
    wr16(WMADDL, PICTURE_AT);
    wr8(WMADDH, SECOND_BANK);
}

/*
 * @routine 7E:350E SceneSpreadPoints
 * WHAT IT DOES: Turns a picture of 16 colours, two points a byte, into one of a byte a point.
 * HOW: Pulls the packed bytes from the stack, which it has set to them, and writes both halves of each
 * through the work RAM port, the lower one first. The stack's own place is kept meanwhile.
 * WAITS: no.
 * Entry: count the bytes. Exit: nothing.
 */
void SceneSpreadPoints(u16 count)
{
    u16 from = PACKED_AT;

    wr16(scene_scratch + 14, stack_pointer());
    port_to_picture();
    do {
        u8 points = rd8(AT(0x00, from));

        from++;
        wr8(WMDATA, points & 0x0F);
        wr8(WMDATA, points >> 4);
        count--;
    } while (count != 0);
}

/*
 * @routine 7E:353C SceneSendPointsSpread
 * WHAT IT DOES: Sends a picture of 16 colours, two points a byte, to video memory as a byte a point.
 * HOW: Reads it through the work RAM port and writes both halves of each byte to the high port of video
 * memory, the lower one first.
 * WAITS: no; the light must be off.
 * Entry: count the bytes; the place in video memory is set. Exit: nothing.
 */
void SceneSendPointsSpread(u16 count)
{
    port_to_picture();
    do {
        u8 points = rd8(WMDATA);

        wr8(VMDATAH, points & 0x0F);
        wr8(VMDATAH, points >> 4);
        count--;
    } while (count != 0);
}

/*
 * @routine 7E:3691 SceneUnpack
 * WHAT IT DOES: Unpacks one of the scenes' pieces of packed data.
 * HOW: Takes its 24-bit address from the table at the start of bank $FE and calls the unpacker.
 * WAITS: no.
 * Entry: piece its place in the table, 3 for each; where it goes in work RAM. Exit: its length in work RAM.
 */
void SceneUnpack(u16 piece)
{
    wr16(unpack_source, rd16(scene_data_table + piece));
    wr16(unpack_source + 1, rd16(scene_data_table + 1 + piece));
    SystemUnpackData();
}

/*
 * @routine 7E:36AA SceneCopyPiece
 * WHAT IT DOES: Copies one of the scenes' pieces of data that are not packed to work RAM.
 * HOW: Its address in bank $FE comes from the same table as the packed ones. The bank that is set for the
 * unpacker says which of the two banks of work RAM it goes to.
 * WAITS: no.
 * Entry: piece its place in the table, 3 for each; to where it goes; page the caller's page, on which its
 * length stands. Exit: the place after it.
 */
u16 SceneCopyPiece(u16 piece, u16 to, u16 page)
{
    u16 from = rd16(scene_data_table + piece);
    bool second = rd16(unpack_target_high + 1) & 1;
    u16 count = (u16)(rd16(AT(0x00, page + 0xF0)) - 1);

    if (second) {
        return SceneCopyFromRomToSecondBank(count, from, to);
    }
    return SceneCopyFromRom(count, from, to);
}

/*
 * @routine 7E:37A6 SceneDoubleTiles
 * WHAT IT DOES: Writes each of the first 64 tiles of an unpacked picture twice in a row.
 * HOW: Two block moves of 64 bytes for each, from the same place.
 * WAITS: no.
 * Entry: page the caller's page, on which the count stands. Exit: nothing.
 */
void SceneDoubleTiles(u16 page)
{
    u32 left = AT(0x00, page + 0xF0);
    u16 from = PICTURE_AT, to = COPY_AT;

    wr16(left, TILES);
    do {
        for (int copy = 0; copy < 2; copy++) {
            move_up(AT(SECOND_BANK, to), AT(SECOND_BANK, from), TILE_BYTES);
            to += TILE_BYTES;
        }
        from += TILE_BYTES;
    } while (dec16(left) != 0);
}

/*
 * @routine 7E:37CA SceneSpaceTiles
 * WHAT IT DOES: Writes the first 64 tiles of an unpacked picture with an empty one after each.
 * HOW: A block move of 64 bytes, then a word of 0 that a second block move carries on over 64 bytes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneSpaceTiles(void)
{
    u16 from = PICTURE_AT, to = COPY_AT;

    wr16(scene_scratch, TILES);
    do {
        move_up(AT(SECOND_BANK, to), AT(SECOND_BANK, from), TILE_BYTES);
        from += TILE_BYTES;
        to += TILE_BYTES;
        wr16(second_bank_start + to, 0);
        move_up(AT(SECOND_BANK, to + 1), AT(SECOND_BANK, to), TILE_BYTES - 1);
        to += TILE_BYTES;
    } while (dec16(scene_scratch) != 0);
}

/*
 * @routine 7E:38AF SceneCopyColours
 * WHAT IT DOES: Makes the colours just unpacked those that are shown.
 * HOW: Copies 256 colours to the place the vertical blank sends them from.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the place after the copy.
 */
struct r_a16_y16 SceneCopyColours(void)
{
    move_up(shown_palettes, screen_palettes, 0x0200);
    return (struct r_a16_y16){ 0, PTR(shown_palettes + 0x0200) };
}
