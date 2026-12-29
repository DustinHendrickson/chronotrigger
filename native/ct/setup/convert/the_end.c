/* the_end.c: the picture of Crono and Marle by night over the words "THE END" (the_end.py).
 *
 * The Japanese cartridge has it in place $058, where the ending's last script goes, and shows it there; the American one
 * has a black room in its stead. The game has it in every language: field_places.c takes the places from the Japanese
 * version, which is the same in all else.
 *
 * In the original the picture and the words stand 8 dots to the right of the screen's middle, as the picture is put
 * together of whole map tiles. Here its map tiles are put together anew, so that it is in the middle of the screen and of
 * the map both, and with that in the middle of a window of any shape. The words go along with it. */
#include "the_end.h"

enum { PLACE = 0x58, SCRIPT = 0x5A, FROM_SCRIPT = 0x58 };   /* the picture's place and its script, and the one leading there */
enum { MAP_CELLS = 32, TILES = MAP_CELLS / 2 };             /* the map is so many cells of 8 dots wide and high */
enum { LEFT = 1, DOWN = 2 };                /* how far the picture goes, in cells: 16 dots down, as the view does */
enum { CELL = 6, TILE = 4 * CELL };         /* the bytes of one, and of the four of a map tile */
enum { RECORD = 14, LAYOUT = 36 };

void the_end_centre(Pack *pack)
{
    const u8 *record = pack_section(pack, "place_records")->data + PLACE * RECORD;
    int set_number = record[1], n, part;
    u32 first = le32(pack_section(pack, "place_layouts")->data + le16(record + 4) * LAYOUT);
    const u8 *numbers = pack_section(pack, "layout_tiles")->data + (size_t)first * 2;
    Blocks sets = pack_blocks_of(pack, "place_tile_sets"), made = { 0 };
    const u8 *set = sets.p[set_number].data;
    size_t room = sets.p[set_number].n;
    Bytes layer = { 0 }, tiles = { 0 };

    block_number(&made, set, TILE);         /* number 0 is empty and stays: the other layers are made of it */
    for (n = 0; n < TILES * TILES; n++) {
        u8 four[TILE];

        for (part = 0; part < 4; part++) {
            int x = mod(n % TILES * 2 + part % 2 + LEFT, MAP_CELLS), y = mod(n / TILES * 2 + part / 2 - DOWN, MAP_CELLS);
            size_t at = (le16(numbers + 2 * (y / 2 * TILES + x / 2)) * 4 + (u32)(y % 2 * 2 + x % 2)) * CELL;

            if (at + CELL > room) {
                fail("the picture of THE END has a map tile that is not there");
            }
            memcpy(four + part * CELL, set + at, CELL);
        }
        put_u16(&layer, block_number(&made, four, TILE));
    }
    for (n = 0; n < made.n; n++) {
        put_bytes(&tiles, made.p[n].data, TILE);
    }
    if (tiles.n > room) {
        fail("more map tiles than a set has");
    }
    put_zeros(&tiles, room - tiles.n);
    sets.p[set_number].data = tiles.p;
    pack_change_blocks(pack, "place_tile_sets", &sets);
    pack_put(pack, "layout_tiles", first, layer.p, layer.n);
}

/* Where the bytes stand, which are there once. */
static size_t only_place(const u8 *data, size_t n, const u8 *of, size_t size)
{
    size_t at, found = 0;
    int times = 0;

    for (at = 0; at + size <= n; at++) {
        if (memcmp(data + at, of, size) == 0) {
            found = at;
            times++;
        }
    }
    if (times != 1) {
        fail("the script of THE END is not as it was");
    }
    return found;
}

void the_end_script(int number, Bytes *block)
{
    if (number == FROM_SCRIPT) {
        /* To tile 8, 9 instead of 8, 8: the view then begins 16 dots down, in the middle of the map. */
        static const u8 to[5] = { 0xDF, PLACE, 0x02, 8, 8 };

        block->p[only_place(block->p, block->n, to, sizeof to) + 4] = 9;
    }
    if (number == SCRIPT) {
        /* The words are object 1. Its first function comes again behind the script, with an exact place instead of the
         * tile 8, 12: 8 dots to the left of that tile's middle and 16 below its edge. */
        static const u8 at_tile[3] = { 0x8B, 0x08, 0x0C }, at_dots[5] = { 0x8D, 0x00, 0x08, 0xF0, 0x0D };
        size_t start = 1 + (size_t)le16(block->p + 1 + 32), end = start, size, place, begins = block->n - 1;
        const u8 *function;

        while (end + 2 <= block->n && !(block->p[end] == 0xB2 && block->p[end + 1] == 0)) {
            end++;
        }
        if (end + 2 > block->n) {
            fail("the script of THE END is not as it was");
        }
        size = end + 2 - start;
        function = get_copy(block->p + start, size);
        place = only_place(function, size, at_tile, sizeof at_tile);
        put_bytes(block, function, place);
        put_bytes(block, at_dots, sizeof at_dots);
        put_bytes(block, function + place + sizeof at_tile, size - place - sizeof at_tile);
        block->p[1 + 32] = (u8)begins;
        block->p[1 + 33] = (u8)(begins >> 8);
    }
}
