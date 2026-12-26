/* Where in video memory the next strips of the map go. A layer's tile map there is 64 columns by 32 rows,
   in two pages of 32 by 32, and is used round and round: when the picture moves on, only a row or a column
   is drawn at its edge. For each layer the four strips' places are kept ready: a row above, a row below, a
   column at the left and one at the right. A strip that crosses the end of a page is sent in two or three
   pieces. */
#include "ct.h"

enum {
    PAGE_COLUMNS = 0x20,
    MAP_COLUMN_BITS = 0x3F,
    MAP_ROW_BITS = 0x1F,
    SECOND_PAGE = 0x0400,       /* words from the first page to the second */
    ROW_WORDS = 0x22,           /* a row strip: the picture's 32 columns and one on each side */
    PICTURE_ROWS = 0x1C,
    LAYERS = 3,
    PLACES_BYTES = 0x14,        /* the places of one layer's strips: ten words */
    LENGTHS_BYTES = 0x0A        /* the lengths of their pieces: five words */
};

/* Stores where a piece goes: its place in the tile map, and where that lies in video memory. */
static void store_place(u32 place, u16 in_map, u32 map)
{
    wr16(place, (u16)(in_map + rd16(map)));
}

/*
 * @routine C0:7F9A MapPlaceStrips
 * WHAT IT DOES: Works out where the next row and column strips of all three layers go.
 * HOW: Each layer has its own column and row in its tile map, which move with the scrolling. For the rows
 * above and below, the strip starts one column to the left of the picture; for the columns at the left and
 * at the right, one row above it. The four routines after this one give the pieces' places inside the tile
 * map and their lengths.
 * WAITS: no.
 * Entry: the layers' places in their tile maps. Exit: the row that layer 3's column strips start in.
 */
u16 MapPlaceStrips(void)
{
    u16 row = 0;

    for (int layer = 0; layer < LAYERS; layer++) {
        u32 column_now = layer1_map_column + layer * 2;
        u32 row_now = layer1_map_row + layer * 2;
        u32 map = background_map_places + layer * 2;
        u32 places = layer1_upper_row_places + layer * PLACES_BYTES;
        u32 lengths = layer1_row_lengths + layer * LENGTHS_BYTES;
        struct r_x16_y16 two;
        struct r_a16_x16_y16 three;
        struct r_a16_x16 right;
        u16 column;

        row = rd16(row_now) & MAP_ROW_BITS;
        column = (u16)(rd16(column_now) - 1) & MAP_COLUMN_BITS;
        two = MapPlaceUpperRow(column, row);
        store_place(places, two.x, map);
        store_place(places + 2, two.y, map);
        store_place(places + 4, rd16(strip_rest_or_ground_marks), map);
        wr16(lengths, rd16(strip_first_or_spot_apart));
        wr16(lengths + 2, rd16(strip_second_or_spot_upper_depth));
        wr16(lengths + 4, rd16(strip_third_or_spot_height));

        row = (u16)(rd16(row_now) + PICTURE_ROWS) & MAP_ROW_BITS;
        three = MapPlaceLowerRow(column, row);
        store_place(places + 8, three.a, map);
        store_place(places + 6, three.x, map);
        store_place(places + 10, three.y, map);

        row = (u16)(rd16(row_now) - 1) & MAP_ROW_BITS;
        column = rd16(column_now) & MAP_COLUMN_BITS;
        two = MapPlaceLeftColumn(column, row);
        store_place(places + 12, two.x, map);
        store_place(places + 14, two.y, map);
        wr16(lengths + 6, rd16(strip_first_or_spot_apart));
        wr16(lengths + 8, rd16(strip_second_or_spot_upper_depth));

        column = (u16)(rd16(column_now) + PAGE_COLUMNS) & MAP_COLUMN_BITS;
        right = MapPlaceRightColumn(column, row);
        store_place(places + 18, right.a, map);
        store_place(places + 16, right.x, map);
    }
    return row;
}

/* Keeps the column and the first word of the row in scratch memory, and gives the column again. */
static u16 note_place(u16 column, u16 row)
{
    wr16(strip_column_or_leader_test_x, column);
    wr16(layer_scratch_column, (u16)(row * PAGE_COLUMNS));
    return rd16(strip_column_or_leader_test_x);
}

/* A column's place in its row of the tile map: columns from 32 on are in the second page. */
static u16 place_in_row(u16 column)
{
    if (column < PAGE_COLUMNS) {
        return (u16)(column + rd16(layer_scratch_column));
    }
    column = (u16)(column - PAGE_COLUMNS);
    column = (u16)(column + rd16(layer_scratch_column));
    return (u16)(column + SECOND_PAGE);
}

/*
 * @routine C0:813D MapPlaceUpperRow
 * WHAT IT DOES: Cuts a row strip of 34 tiles into the pieces that fit the pages of the tile map, and gives
 * their places.
 * HOW: The first piece goes from the starting column to its page's end, the second from the start of the
 * other page. If the first has only one tile, the second is a whole page and a third piece of one tile goes
 * back to the first page. Lengths are in bytes, all in scratch memory; the third's is 0 if there is none.
 * WAITS: no.
 * Entry: a = the column, 0 to 63; y = the row. Exit: x and y = the places of the first and the second
 * piece.
 */
struct r_x16_y16 MapPlaceUpperRow(u16 a, u16 y)
{
    u16 column = note_place(a, y);
    u16 first = place_in_row(column);
    u16 second, rest;

    if (column < PAGE_COLUMNS) {
        second = (u16)(rd16(layer_scratch_column) + SECOND_PAGE);
        wr16(strip_first_or_spot_apart, (u16)(PAGE_COLUMNS - rd16(strip_column_or_leader_test_x)));
    } else {
        second = rd16(layer_scratch_column);
        wr16(strip_first_or_spot_apart, (u16)(2 * PAGE_COLUMNS - rd16(strip_column_or_leader_test_x)));
    }
    rest = (u16)(ROW_WORDS - rd16(strip_first_or_spot_apart));
    if (rest <= PAGE_COLUMNS) {
        wr16(strip_second_or_spot_upper_depth, (u16)(rest * 2));
        wr16(strip_first_or_spot_apart, (u16)(rd16(strip_first_or_spot_apart) * 2));
        wr16(strip_third_or_spot_height, 0);
    } else {
        wr16(strip_second_or_spot_upper_depth, PAGE_COLUMNS * 2);
        wr16(strip_first_or_spot_apart, (u16)(rd16(strip_first_or_spot_apart) * 2));
        wr16(strip_third_or_spot_height, 2);
        wr16(strip_rest_or_ground_marks, (u16)(first - (PAGE_COLUMNS - 1)));
    }
    return (struct r_x16_y16){ first, second };
}

/*
 * @routine C0:81A1 MapPlaceLowerRow
 * WHAT IT DOES: Gives the places of the pieces of the row strip below the picture.
 * HOW: The pieces are as long as those of the upper row, because both start in the same column.
 * WAITS: no.
 * Entry: a = the column, 0 to 63; y = the row. Exit: x, a and y = the places of the first, the second and
 * the third piece.
 */
struct r_a16_x16_y16 MapPlaceLowerRow(u16 a, u16 y)
{
    u16 column = note_place(a, y);
    u16 first = place_in_row(column);
    u16 third = (u16)(first - (PAGE_COLUMNS - 1));
    u16 second = rd16(layer_scratch_column);

    if (column < PAGE_COLUMNS) {
        second = (u16)(second + SECOND_PAGE);
    }
    return (struct r_a16_x16_y16){ second, first, third };
}

/*
 * @routine C0:81D6 MapPlaceLeftColumn
 * WHAT IT DOES: Cuts a column strip of 32 tiles into two pieces at the tile map's lower edge, and gives
 * their places.
 * HOW: The first piece goes from the starting row down, the second from row 0 on. The lengths, in bytes, go
 * to scratch memory; the second's is 0 for a strip that starts in row 0.
 * WAITS: no.
 * Entry: a = the column, 0 to 63; y = the row. Exit: x and y = the places of the first and the second
 * piece.
 */
struct r_x16_y16 MapPlaceLeftColumn(u16 a, u16 y)
{
    u16 column, first, second;

    wr16(strip_column_or_leader_test_x, a);
    wr16(strip_row_or_leader_test_y, y);
    wr16(layer_scratch_column, (u16)(y * PAGE_COLUMNS));
    column = rd16(strip_column_or_leader_test_x);
    first = place_in_row(column);
    second = rd16(strip_column_or_leader_test_x);
    if (column >= PAGE_COLUMNS) {
        second = (u16)(second + SECOND_PAGE - PAGE_COLUMNS);
    }
    wr16(strip_first_or_spot_apart, (u16)(PAGE_COLUMNS - rd16(strip_row_or_leader_test_y)));
    wr16(strip_second_or_spot_upper_depth, (u16)((PAGE_COLUMNS - rd16(strip_first_or_spot_apart)) * 2));
    wr16(strip_first_or_spot_apart, (u16)(rd16(strip_first_or_spot_apart) * 2));
    return (struct r_x16_y16){ first, second };
}

/*
 * @routine C0:8218 MapPlaceRightColumn
 * WHAT IT DOES: Gives the places of the two pieces of the column strip at the right of the picture.
 * HOW: The pieces are as long as those of the left column, because both start in the same row.
 * WAITS: no.
 * Entry: a = the column, 0 to 63; y = the row. Exit: x and a = the places of the first and the second piece.
 */
struct r_a16_x16 MapPlaceRightColumn(u16 a, u16 y)
{
    u16 column = note_place(a, y);
    u16 first = place_in_row(column);
    u16 second = rd16(strip_column_or_leader_test_x);

    if (column >= PAGE_COLUMNS) {
        second = (u16)(second + SECOND_PAGE - PAGE_COLUMNS);
    }
    return (struct r_a16_x16){ second, first };
}
