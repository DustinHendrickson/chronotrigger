/* Drawing the strips of the map that come into view when the picture moves: a row below or above, a column
   at the right or the left, for each of the three layers. Each is drawn into its layer's own buffer, and a
   bit tells the vertical blank to send it. */
#include "ct.h"

enum {
    ROW_TILES = 0x12,           /* 18 tiles of 16 dots: the picture's width and some more */
    COLUMN_TILES = 0x0F,
    LAYER_1 = 0x01, LAYER_2 = 0x02, LAYER_3 = 0x04
};

/* What a row strip needs: the buffer, and the row it is on. It starts one column before the picture's first
   one. */
static void begin_row(u16 buffer, u32 first_column, u32 row)
{
    wr16(WMADDL, buffer);
    wr8(WMADDH, 0);
    wr8(strip_column_or_ground_shape, (u8)(rd8(first_column) - 1));
    wr8(strip_tiles_or_ground_heights, ROW_TILES);
    wr8(strip_row_or_ground_properties, rd8(row));
}

/* What a column strip needs: the buffer, and the column it is on. It starts one row before the picture's
   first one. */
static void begin_column(u16 buffer, u32 column, u32 first_row)
{
    wr16(WMADDL, buffer);
    wr8(WMADDH, 0);
    wr8(strip_column_or_ground_shape, rd8(column));
    wr8(strip_tiles_or_ground_heights, COLUMN_TILES);
    wr8(strip_row_or_ground_properties, (u8)(rd8(first_row) - 1));
}

/*
 * @routine C0:8243 MapDrawLayer1LowerRowStrip
 * WHAT IT DOES: Draws the row of layer 1 below the picture, which comes into view next.
 * HOW: 18 tiles from one column before the picture on.
 * WAITS: no.
 * Entry: the picture's edges on the map. Exit: nothing.
 */
void MapDrawLayer1LowerRowStrip(void)
{
    begin_row(PTR(layer1_strip_buffer), view_left, view_bottom);
    MapDrawLayer1Row();
    set8(lower_rows_wanted, LAYER_1);
}

/*
 * @routine C0:8263 MapDrawLayer2LowerRowStrip
 * WHAT IT DOES: Draws the row of layer 2 below the picture, which comes into view next.
 * HOW: The same for layer 2, where it moves together with layer 1.
 * WAITS: no.
 * Entry: the picture's edges on the map. Exit: nothing.
 */
void MapDrawLayer2LowerRowStrip(void)
{
    begin_row(PTR(layer2_strip_buffer), view_left, view_bottom);
    MapDrawLayer2Row();
    set8(lower_rows_wanted, LAYER_2);
}

/*
 * @routine C0:8285 MapDrawSlowLayer2LowerRowStrip
 * WHAT IT DOES: Draws the row of layer 2 below the picture, which comes into view next.
 * HOW: As the one before it, but by layer 2's own place on the map, for places where that layer scrolls at
 * half of layer 1's speed.
 * WAITS: no.
 * Entry: the picture's edges on the map. Exit: nothing.
 */
void MapDrawSlowLayer2LowerRowStrip(void)
{
    begin_row(PTR(layer2_strip_buffer), slow_view_left, slow_view_bottom);
    MapDrawLayer2Row();
    set8(lower_rows_wanted, LAYER_2);
}

/*
 * @routine C0:82A5 MapDrawLayer3LowerRowStrip
 * WHAT IT DOES: Draws the row of layer 3 below the picture, which comes into view next.
 * HOW: The same for layer 3, which moves together with layer 1.
 * WAITS: no.
 * Entry: the picture's edges on the map. Exit: nothing.
 */
void MapDrawLayer3LowerRowStrip(void)
{
    begin_row(PTR(layer3_row_or_credits_tiles), view_left, view_bottom);
    MapDrawLayer3Row();
    set8(lower_rows_wanted, LAYER_3);
}

/*
 * @routine C0:82C5 MapDrawLayer1UpperRowStrip
 * WHAT IT DOES: Draws the row of layer 1 at the top of the picture, which comes into view next.
 * HOW: 18 tiles from one column before the picture on.
 * WAITS: no.
 * Entry: the picture's edges on the map. Exit: nothing.
 */
void MapDrawLayer1UpperRowStrip(void)
{
    begin_row(PTR(layer1_strip_buffer), view_left, view_top);
    MapDrawLayer1Row();
    set8(upper_rows_wanted, LAYER_1);
}

/*
 * @routine C0:82E5 MapDrawLayer2UpperRowStrip
 * WHAT IT DOES: Draws the row of layer 2 at the top of the picture, which comes into view next.
 * HOW: The same for layer 2, where it moves together with layer 1.
 * WAITS: no.
 * Entry: the picture's edges on the map. Exit: nothing.
 */
void MapDrawLayer2UpperRowStrip(void)
{
    begin_row(PTR(layer2_strip_buffer), view_left, view_top);
    MapDrawLayer2Row();
    set8(upper_rows_wanted, LAYER_2);
}

/*
 * @routine C0:8305 MapDrawSlowLayer2UpperRowStrip
 * WHAT IT DOES: Draws the row of layer 2 at the top of the picture, which comes into view next.
 * HOW: As the one before it, but by layer 2's own place on the map, for places where that layer scrolls at
 * half of layer 1's speed.
 * WAITS: no.
 * Entry: the picture's edges on the map. Exit: nothing.
 */
void MapDrawSlowLayer2UpperRowStrip(void)
{
    begin_row(PTR(layer2_strip_buffer), slow_view_left, slow_view_top);
    MapDrawLayer2Row();
    set8(upper_rows_wanted, LAYER_2);
}

/*
 * @routine C0:8325 MapDrawLayer3UpperRowStrip
 * WHAT IT DOES: Draws the row of layer 3 at the top of the picture, which comes into view next.
 * HOW: The same for layer 3, which moves together with layer 1.
 * WAITS: no.
 * Entry: the picture's edges on the map. Exit: nothing.
 */
void MapDrawLayer3UpperRowStrip(void)
{
    begin_row(PTR(layer3_row_or_credits_tiles), view_left, view_top);
    MapDrawLayer3Row();
    set8(upper_rows_wanted, LAYER_3);
}

/*
 * @routine C0:8345 MapDrawLayer1RightColumnStrip
 * WHAT IT DOES: Draws the column of layer 1 at the right of the picture, which comes into view next.
 * HOW: 15 tiles from one row above the picture down.
 * WAITS: no.
 * Entry: the picture's edges on the map. Exit: nothing.
 */
void MapDrawLayer1RightColumnStrip(void)
{
    begin_column(PTR(layer1_column_buffer), view_right, view_top);
    MapDrawLayer1Column();
    set8(right_columns_wanted, LAYER_1);
}

/*
 * @routine C0:8365 MapDrawLayer2RightColumnStrip
 * WHAT IT DOES: Draws the column of layer 2 at the right of the picture, which comes into view next.
 * HOW: The same for layer 2, where it moves together with layer 1.
 * WAITS: no.
 * Entry: the picture's edges on the map. Exit: nothing.
 */
void MapDrawLayer2RightColumnStrip(void)
{
    begin_column(PTR(layer2_column_buffer), view_right, view_top);
    MapDrawLayer2Column();
    set8(right_columns_wanted, LAYER_2);
}

/*
 * @routine C0:8385 MapDrawSlowLayer2RightColumnStrip
 * WHAT IT DOES: Draws the column of layer 2 at the right of the picture, which comes into view next.
 * HOW: As the one before it, but by layer 2's own place on the map, for places where that layer scrolls at
 * half of layer 1's speed.
 * WAITS: no.
 * Entry: the picture's edges on the map. Exit: nothing.
 */
void MapDrawSlowLayer2RightColumnStrip(void)
{
    begin_column(PTR(layer2_column_buffer), slow_view_right, slow_view_top);
    MapDrawLayer2Column();
    set8(right_columns_wanted, LAYER_2);
}

/*
 * @routine C0:83A5 MapDrawLayer3RightColumnStrip
 * WHAT IT DOES: Draws the column of layer 3 at the right of the picture, which comes into view next.
 * HOW: The same for layer 3, which moves together with layer 1.
 * WAITS: no.
 * Entry: the picture's edges on the map. Exit: nothing.
 */
void MapDrawLayer3RightColumnStrip(void)
{
    begin_column(PTR(layer3_column_buffer), view_right, view_top);
    MapDrawLayer3Column();
    set8(right_columns_wanted, LAYER_3);
}

/*
 * @routine C0:83C5 MapDrawLayer1LeftColumnStrip
 * WHAT IT DOES: Draws the column of layer 1 at the left of the picture, which comes into view next.
 * HOW: 15 tiles from one row above the picture down.
 * WAITS: no.
 * Entry: the picture's edges on the map. Exit: nothing.
 */
void MapDrawLayer1LeftColumnStrip(void)
{
    begin_column(PTR(layer1_column_buffer), view_left, view_top);
    MapDrawLayer1Column();
    set8(left_columns_wanted, LAYER_1);
}

/*
 * @routine C0:83E5 MapDrawLayer2LeftColumnStrip
 * WHAT IT DOES: Draws the column of layer 2 at the left of the picture, which comes into view next.
 * HOW: The same for layer 2, where it moves together with layer 1.
 * WAITS: no.
 * Entry: the picture's edges on the map. Exit: nothing.
 */
void MapDrawLayer2LeftColumnStrip(void)
{
    begin_column(PTR(layer2_column_buffer), view_left, view_top);
    MapDrawLayer2Column();
    set8(left_columns_wanted, LAYER_2);
}

/*
 * @routine C0:8405 MapDrawSlowLayer2LeftColumnStrip
 * WHAT IT DOES: Draws the column of layer 2 at the left of the picture, which comes into view next.
 * HOW: As the one before it, but by layer 2's own place on the map, for places where that layer scrolls at
 * half of layer 1's speed.
 * WAITS: no.
 * Entry: the picture's edges on the map. Exit: nothing.
 */
void MapDrawSlowLayer2LeftColumnStrip(void)
{
    begin_column(PTR(layer2_column_buffer), slow_view_left, slow_view_top);
    MapDrawLayer2Column();
    set8(left_columns_wanted, LAYER_2);
}

/*
 * @routine C0:8425 MapDrawLayer3LeftColumnStrip
 * WHAT IT DOES: Draws the column of layer 3 at the left of the picture, which comes into view next.
 * HOW: The same for layer 3, which moves together with layer 1.
 * WAITS: no.
 * Entry: the picture's edges on the map. Exit: nothing.
 */
void MapDrawLayer3LeftColumnStrip(void)
{
    begin_column(PTR(layer3_column_buffer), view_left, view_top);
    MapDrawLayer3Column();
    set8(left_columns_wanted, LAYER_3);
}
