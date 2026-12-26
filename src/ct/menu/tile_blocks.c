/*
 * Rectangles in the menus' tile maps: finding, filling, copying, swapping and colouring them, and a
 * character's face.
 */
#include "ct.h"

enum { MAP_ROW = 0x40 };        /* bytes of a row of 32 tiles */

/* Copies last + 1 bytes upwards. */
static void copy(u32 to, u32 from, u16 last)
{
    move_up(to, from, (u32)last + 1);
}

/* Moves two places a row down, one after the other, the way the original's sums carry. */
static void row_down(u32 first, u32 second)
{
    bool carry = false;

    wr16(first, add16(rd16(first), MAP_ROW, &carry));
    wr16(second, add16(rd16(second), MAP_ROW, &carry));
}

/*
 * @routine C2:EC38 MenuFaceShow
 * WHAT IT DOES: Puts a character's face into the tile map, six by six tiles, and its colours into the
 * palettes.
 * HOW: A table gives each character's first tile, another the place of the 32 bytes of colours in the bank of
 * the menus' data. The tiles are numbered along the rows. The palette is the one the caller's tile
 * attributes name.
 * WAITS: no.
 * Entry: the character's number; the place in the tile map; the high byte of a tile word in the second work
 * byte. Exit: the palettes are marked as changed.
 */
void MenuFaceShow(void)
{
    enum { SIDE = 6, PALETTE_BITS = 0x001C, COLOUR_BYTES = 0x20 };
    u16 at;
    u16 row;
    u16 tile;
    u16 i;
    u16 colours;

    wr8(menu_work, rd8(face_first_tiles + rd8(face_character)));
    at = rd16(tile_map_place);
    for (row = 0; row < SIDE; row++) {
        tile = rd16(menu_work);
        for (i = 0; i < SIDE * 2; i += 2) {
            wr16(menu_work + at + i, tile);
            tile++;
        }
        wr16(menu_work, tile);
        at += MAP_ROW;
    }
    colours = rd16(face_colours + (u16)((rd16(face_character) & 0x0007) * 2));
    at = (u16)((rd16(menu_work + 1) & PALETTE_BITS) * 8 + 0x9480);
    copy(AT(0x7E, at), AT(0xFF, colours), COLOUR_BYTES - 1);
    inc16(palettes_changed);
}

/*
 * @routine C2:EC93 MenuTextRowsColour
 * WHAT IT DOES: Gives a rectangle of tiles another palette, priority and mirroring.
 * HOW: One row at a time; the place in the tile map is moved down with it.
 * WAITS: no.
 * Entry: shape has the row's length in the low byte and the new high bits of the tile words in the high
 * byte; rows how many. The place in the tile map. Exit: the place is just below the rectangle.
 */
void MenuTextRowsColour(u16 shape, u16 rows)
{
    do {
        MenuTextRowColour(LO(shape), HI(shape));
        wr16(tile_map_place, (u16)(rd16(tile_map_place) + MAP_ROW));
        rows--;
    } while (rows != 0);
}

/*
 * @routine C2:ECAC MenuTextLineAttributes
 * WHAT IT DOES: Sets the attribute byte of all the tiles of a line of text, which is two rows of tiles high.
 * HOW: Writes the high byte of each tile word in both rows, whatever stood there.
 * WAITS: no.
 * Entry: the length in the low byte, the attributes in the high byte; the place in the tile map.
 * Exit: nothing.
 */
void MenuTextLineAttributes(u16 shape)
{
    u16 left = LO(shape);
    u16 at = rd16(tile_map_place);

    do {
        wr8(menu_work + 1 + at, HI(shape));
        wr8(row_below_or_product_middle + 1 + at, HI(shape));
        at += 2;
        left--;
    } while (left != 0);
}

/*
 * @routine C2:ECC2 MenuTextRowColour
 * WHAT IT DOES: Gives a row of tiles another palette, priority and mirroring.
 * HOW: Keeps the low four bits of each attribute byte, which are part of the tile's number and palette, and
 * puts the new bits over the rest.
 * WAITS: no.
 * Entry: the row's length; the new bits, which the original finds on its caller's stack; the place in the
 * tile map. Exit: nothing.
 */
void MenuTextRowColour(u8 length, u8 stack6)
{
    u16 left = length;
    u16 at = rd16(tile_map_place);

    do {
        wr8(menu_work + 1 + at, (u8)((rd8(menu_work + 1 + at) & 0x0F) | stack6));
        at += 2;
        left--;
    } while (left != 0);
}

/*
 * @routine C2:ED77 MenuCommandFill
 * WHAT IT DOES: Window command 0: fills a stretch of the tile map with one tile.
 * HOW: Writes the word once and has a block move copy it on over itself.
 * WAITS: no.
 * Entry: the command's record: the length in bytes, then the tile word; the place in the tile map.
 * Exit: the word is also noted as the present text attributes.
 */
void MenuCommandFill(void)
{
    u16 at = rd16(tile_map_place);
    u16 tile = rd16(window_command + 2);

    wr16(text_tile, tile);
    wr16(menu_work + at, tile);
    copy(AT(0x7E, at + 2), AT(0x7E, at), (u16)(rd16(window_command) - 3));
}

/*
 * @routine C2:ED90 MenuTilePlace
 * WHAT IT DOES: Works out where in the tile map a column and row lie.
 * HOW: Row times 64 and column times 2, added to the map's own place.
 * WAITS: no.
 * Entry: the column (5 bits) and row in the command's record. Exit: the address.
 */
void MenuTilePlace(void)
{
    u16 offset;

    wr16(block_place, (rd16(window_command + 2) & 0xFF00) >> 2);
    offset = (u16)((rd16(window_command + 2) & 0x001F) * 2);
    offset |= rd16(block_place);
    wr16(block_place, (u16)(offset + rd16(tile_map_place)));
}

/*
 * @routine C2:EF05 MenuCommandCopy
 * WHAT IT DOES: Window command 2: copies a rectangle of tiles to another place in the tile map.
 * HOW: Works out both places and copies row by row.
 * WAITS: no.
 * Entry: the record: column and row to copy from, column and row to copy to, width and height in tiles.
 * Exit: nothing.
 */
void MenuCommandCopy(void)
{
    wr16(block_height, rd16(window_command + 5) & 0x00FF);
    wr16(block_width, (u16)((rd16(window_command + 4) & 0x00FF) * 2 - 1));
    MenuTilePlace();
    wr16(second_block_place, rd16(block_place));
    wr16(window_command + 2, rd16(window_command));
    MenuTilePlace();
    MenuTileRowsCopy();
}

/*
 * @routine C2:EF2B MenuTileRowsCopy
 * WHAT IT DOES: Copies rows of tiles from one place in the tile map to another.
 * HOW: A block move a row; both places go down a row each time.
 * WAITS: no.
 * Entry: the two places, the bytes of a row less one, the number of rows. Exit: both places are below the
 * rectangles and the number of rows is 0.
 */
void MenuTileRowsCopy(void)
{
    do {
        u16 from = rd16(block_place);
        u16 to = rd16(second_block_place);

        copy(AT(0x7E, to), AT(0x7E, from), rd16(block_width));
        row_down(second_block_place, block_place);
    } while (dec16(block_height) != 0);
}

/*
 * @routine C2:F378 MenuCommandSwap
 * WHAT IT DOES: Window command 16: two rectangles of tiles change places.
 * HOW: Tile by tile, row by row.
 * WAITS: no.
 * Entry: the record: column and row of the one, column and row of the other, width and height in tiles.
 * Exit: nothing.
 */
void MenuCommandSwap(void)
{
    MenuTilePlace();
    wr16(second_block_place, rd16(block_place));
    wr16(window_command + 2, rd16(window_command));
    MenuTilePlace();
    wr16(block_width, rd16(window_command + 4) & 0x001F);
    wr16(block_height, rd16(window_command + 5) & 0x003F);
    do {
        u16 first = rd16(block_place);
        u16 second = rd16(second_block_place);

        wr16(menu_work, rd16(block_width));
        do {
            u16 tile = rd16(menu_work + first);

            wr16(menu_work + first, rd16(menu_work + second));
            wr16(menu_work + second, tile);
            first += 2;
            second += 2;
        } while (dec16(menu_work) != 0);
        row_down(block_place, second_block_place);
    } while (dec16(block_height) != 0);
}
