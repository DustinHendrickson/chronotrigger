/* Drawing a whole layer of the world map at once, with the screen off. */
#include "ct.h"

enum { MAP_BANK = 0x7E };

/* The stored map: 96 by 64 big tiles, a byte each. */
enum { BIG_COLUMNS = 0x60, BIG_ROWS = 0x40, BIG_MAP_BYTES = 0x1800 };

/* A big tile's four words in the table of tiles. */
enum { UPPER_LEFT = world_argument_1, UPPER_RIGHT = world_object_state,
    LOWER_LEFT = world_sprite_x_or_work_word, LOWER_RIGHT = world_try_y };

/* The big tile just before the small tile `place`, around a ring of `size` big tiles. */
static u16 big_tile_before(u16 place, u16 size)
{
    u16 big = place >> 1;

    if (!(place & 1)) {
        big--;
        if (big & 0x8000) {
            big = (u16)(size - 1);
        }
    }
    return big;
}

/* The pixel place where that big tile starts. */
static u16 pixels_before(u16 pixels)
{
    return (u16)(pixels - (pixels & 8 ? 8 : 16));
}

/*
 * @routine C2:09C5 WorldDrawLayer
 * WHAT IT DOES: Draws one layer of the world map from its place on: used when the map opens
 * and after a menu or another screen.
 * HOW: The layer's place in pixels is set from its place in small tiles. Then 18 columns of
 * 16 big tiles, from the one left of the picture on, are built in the strip buffer and sent
 * to video memory at once. With no layer named the original loops for ever.
 * WAITS: no.
 * Entry: the layer (1 or 2) at $00; the screen off. Exit: x is $40, carry clear.
 */
struct r_x16_c WorldDrawLayer(void)
{
    u16 layer = rd16(world_argument_1) & 3;
    u16 pixels, x;

    if (layer == 0) {
        for (;;) { }
    }
    layer = (u16)((layer - 1) * 2);
    wr16(DP(world_object_y_speed, layer), (u16)(rd16(DP(world_layer_columns, layer)) << 3));
    wr16(DP(world_object_foot_or_limit, layer), (u16)(rd16(DP(world_layer_rows, layer)) << 3));
    wr16(world_object_x, rd16(world_big_tile_tables + layer));
    wr16(world_object_y_fraction, rd16(world_layer_maps + layer));
    wr16(world_object_tiles, rd16(world_layer_screens + layer));
    wr16(world_look_x, big_tile_before(rd16(DP(world_layer_columns, layer)), BIG_COLUMNS));
    wr16(world_look_y_or_script_wait, big_tile_before(rd16(DP(world_layer_rows, layer)), BIG_ROWS));
    pixels = pixels_before(rd16(DP(world_object_y_speed, layer)));
    wr16(world_other_x, pixels & 0x1FF);
    pixels = pixels_before(rd16(DP(world_object_foot_or_limit, layer)));
    wr16(world_other_y_or_animation_wait, pixels & 0xFF);
    wr16(world_object_state, 18);
    do {
        u16 column;

        WorldBuildWholeColumn();
        x = WorldSendWholeColumn();
        column = (u16)(rd16(world_look_x) + 1);
        wr16(world_look_x, column >= BIG_COLUMNS ? 0 : column);
        wr16(world_other_x, (rd16(world_other_x) + 16) & 0x1FF);
    } while (dec16(world_object_state) != 0);
    return (struct r_x16_c){ x, false };
}

/*
 * @routine C2:0A6C WorldBuildWholeColumn
 * WHAT IT DOES: Builds the small tiles of 16 big ones, a column from top to bottom.
 * HOW: The map's bottom goes on at its top, and the strip wraps at the screen's 32 lines.
 * WAITS: no.
 * Entry: the column and row in the map at $08 and $0A, the screen's height in pixels at
 * $0E, the tables at $14 and $16. Exit: nothing.
 */
void WorldBuildWholeColumn(void)
{
    u16 column, row, times_64;
    bool carry;

    wr16(world_argument_1, 16);
    column = rd16(world_look_x);
    wr16(world_object_y, (u16)(column + rd16(world_object_y_fraction)));
    row = rd16(world_look_y_or_script_wait);
    times_64 = (u16)(W(LO(row), HI(row)) >> 2);
    wr16(world_object_x_speed_fraction, times_64);
    carry = times_64 & 1;
    wr16(world_sprite_x_or_work_word, add16(times_64 >> 1, rd16(world_object_x_speed_fraction), &carry));
    wr16(world_try_y, (rd16(world_other_y_or_animation_wait) & 0xF0) >> 2);
    do {
        u16 along;

        WorldBuildBigTile();
        along = (u16)(rd16(world_sprite_x_or_work_word) + BIG_COLUMNS);
        wr16(world_sprite_x_or_work_word, along >= BIG_MAP_BYTES ? 0 : along);
        wr16(world_try_y, (rd16(world_try_y) + 4) & 0x3F);
    } while (dec16(world_argument_1) != 0);
}

/* Puts one word at `place` in the strip buffer. */
static void put_in_strip(u16 place, u32 word_at)
{
    u16 word = rd16(word_at);
    u16 strip = rd16(world_strip_pointer);

    wr16(AT(MAP_BANK, strip) + place, word);
}

/*
 * @routine C2:0AAE WorldBuildBigTile
 * WHAT IT DOES: Writes one big tile's four small ones into the strip buffer.
 * HOW: The left two go into the buffer's first 64 bytes, the right two into the next 64, so
 * the two halves can be sent as columns.
 * WAITS: no.
 * Entry: the map's column address at $18, the row's offset at $04, the place in the strip at
 * $06, the table of tiles at $14. Exit: nothing.
 */
void WorldBuildBigTile(void)
{
    u16 row = rd16(world_sprite_x_or_work_word);
    u16 column = rd16(world_object_y);
    u16 tile = rd16(AT(MAP_BANK, column) + row) & 0xFF;
    u16 place;

    tile = (u16)(tile * 8 + rd16(world_object_x));
    place = rd16(world_try_y);
    put_in_strip(place, UPPER_LEFT + tile);
    put_in_strip((u16)(place + 2), LOWER_LEFT + tile);
    put_in_strip((u16)(place + 0x40), UPPER_RIGHT + tile);
    put_in_strip((u16)(place + 0x42), LOWER_RIGHT + tile);
}

/*
 * @routine C2:0ADC WorldSendWholeColumn
 * WHAT IT DOES: Sends the two columns of small tiles just built straight to video memory.
 * HOW: Two DMAs of 32 words, down the screen, on channel 7. The two screens lie side by
 * side, the second $400 words on. The second DMA's bank is written as a word, whose high
 * byte (the one after the buffer's bank in work RAM) lands in the length and is then replaced.
 * WAITS: no.
 * Entry: the screen off; the column's place in pixels at $0C, the layer's screen at $10.
 * Exit: x is $40.
 */
u16 WorldSendWholeColumn(void)
{
    u16 column = rd16(world_other_x) >> 3;
    u16 target;

    if (column >= 0x20) {
        column += 0x3E0;
    }
    target = (u16)(column + rd16(world_object_tiles));
    wr16(world_object_x_fraction, target);
    wr16(VMADDL, target);
    wr8(VMAIN, 0x81);
    wr8(DMAP7, 1);
    wr8(BBAD7, LO(VMDATAL));
    wr16(A1T7L, rd16(world_strip_pointer));
    wr8(A1B7, rd8(world_strip_pointer_bank));
    wr16(DAS7L, 0x40);
    wr8(MDMAEN, 0x80);

    wr16(VMADDL, (u16)(rd16(world_object_x_fraction) + 1));
    wr16(A1T7L, (u16)(rd16(world_strip_pointer) + 0x40));
    wr16(A1B7, rd16(world_strip_pointer_bank));
    wr8(VMAIN, 0x81);
    wr8(DMAP7, 1);
    wr8(BBAD7, LO(VMDATAL));
    wr16(DAS7L, 0x40);
    wr8(MDMAEN, 0x80);
    return 0x40;
}
