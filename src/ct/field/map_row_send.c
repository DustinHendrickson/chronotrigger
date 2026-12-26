/* The new rows of the map's three layers on their way to video memory. A row is one, two or three
   transfers, because the layer's tile map there is two pages side by side that are used round and round.
   The interrupt of the vertical blank calls these. */
#include "ct.h"

enum { PIECE = 2 };             /* the pieces' lengths and places are words, one after the other */

/* A row in its pieces, each left out if its length is 0. `lengths` and `places` are the first of three
   words each. */
static void send_row(u32 lengths, u32 places, u16 buffer)
{
    bool carry = false;
    u16 from;

    if (rd16(lengths) != 0) {
        wr16(DAS7L, rd16(lengths));
        wr16(VMADDL, rd16(places));
        wr16(A1T7L, buffer);
        MapRowDmaStart();
    }
    if (rd16(lengths + PIECE) != 0) {
        wr16(DAS7L, rd16(lengths + PIECE));
        wr16(VMADDL, rd16(places + PIECE));
        wr16(A1T7L, (u16)(rd16(lengths) + buffer));
        MapRowDmaStart();
    }
    if (rd16(lengths + 2 * PIECE) != 0) {
        wr16(DAS7L, rd16(lengths + 2 * PIECE));
        wr16(VMADDL, rd16(places + 2 * PIECE));
        from = rd16(lengths);
        from = add16(from, rd16(lengths + PIECE), &carry);
        wr16(A1T7L, add16(from, buffer, &carry));
        MapRowDmaStart();
    }
}

/*
 * @routine C0:84A7 MapRowDmaStart
 * WHAT IT DOES: Sends one stretch of a map row to video memory.
 * HOW: Channel 7, whose size, source and target the caller has set, writes words one after the other.
 * WAITS: no; the transfer holds the processor until it is over.
 * Entry: the size, the source offset and the video address are in their registers. Exit: nothing.
 */
void MapRowDmaStart(void)
{
    wr8(VMAIN, 0x80);
    wr8(DMAP7, 0x01);
    wr8(BBAD7, 0x18);
    wr8(A1B7, 0x7E);
    wr8(MDMAEN, 0x80);
}

/*
 * @routine C0:8445 MapSendLayer1LowerRow
 * WHAT IT DOES: Puts the row that came into view at the bottom of layer 1 into video memory.
 * HOW: Up to three transfers, one for each piece that has a length.
 * WAITS: no.
 * Entry: the lengths and video addresses were worked out with the scrolling. Exit: nothing.
 */
void MapSendLayer1LowerRow(void)
{
    send_row(layer1_row_lengths, layer1_lower_row_places, PTR(layer1_strip_buffer));
}

/*
 * @routine C0:84C1 MapSendLayer2LowerRow
 * WHAT IT DOES: Puts the row that came into view at the bottom of layer 2 into video memory.
 * HOW: Up to three transfers, one for each piece that has a length.
 * WAITS: no.
 * Entry: the lengths and video addresses were worked out with the scrolling. Exit: nothing.
 */
void MapSendLayer2LowerRow(void)
{
    send_row(layer2_row_lengths, layer2_lower_row_places, PTR(layer2_strip_buffer));
}

/*
 * @routine C0:8523 MapSendLayer3LowerRow
 * WHAT IT DOES: Puts the row that came into view at the bottom of layer 3 into video memory.
 * HOW: Up to three transfers, one for each piece that has a length.
 * WAITS: no.
 * Entry: the lengths and video addresses were worked out with the scrolling. Exit: nothing.
 */
void MapSendLayer3LowerRow(void)
{
    send_row(layer3_row_lengths, layer3_lower_row_places, PTR(layer3_row_or_credits_tiles));
}

/*
 * @routine C0:8585 MapSendLayer1UpperRow
 * WHAT IT DOES: Puts the row that came into view at the top of layer 1 into video memory.
 * HOW: Up to three transfers, one for each piece that has a length.
 * WAITS: no.
 * Entry: the lengths and video addresses were worked out with the scrolling. Exit: nothing.
 */
void MapSendLayer1UpperRow(void)
{
    send_row(layer1_row_lengths, layer1_upper_row_places, PTR(layer1_strip_buffer));
}

/*
 * @routine C0:85E7 MapSendLayer2UpperRow
 * WHAT IT DOES: Puts the row that came into view at the top of layer 2 into video memory.
 * HOW: Up to three transfers, one for each piece that has a length.
 * WAITS: no.
 * Entry: the lengths and video addresses were worked out with the scrolling. Exit: nothing.
 */
void MapSendLayer2UpperRow(void)
{
    send_row(layer2_row_lengths, layer2_upper_row_places, PTR(layer2_strip_buffer));
}

/*
 * @routine C0:8649 MapSendLayer3UpperRow
 * WHAT IT DOES: Puts the row that came into view at the top of layer 3 into video memory.
 * HOW: Up to three transfers, one for each piece that has a length.
 * WAITS: no.
 * Entry: the lengths and video addresses were worked out with the scrolling. Exit: nothing.
 */
void MapSendLayer3UpperRow(void)
{
    send_row(layer3_row_lengths, layer3_upper_row_places, PTR(layer3_row_or_credits_tiles));
}

/*
 * @routine C0:86AB MapSendLayer1RightColumn
 * WHAT IT DOES: Puts the column that came into view at the right of layer 1 into video memory.
 * HOW: Two transfers, each left out when its length is zero: down to the tile map's lower edge, and on from
 * its upper one.
 * WAITS: no.
 * Entry: the lengths and video addresses were worked out with the scrolling. Exit: nothing.
 */
void MapSendLayer1RightColumn(void)
{
    u16 length = rd16(layer1_column_length);

    if (length != 0) {
        wr16(DAS7L, length);
        wr16(VMADDL, rd16(layer1_right_column_place));
        wr16(A1T7L, PTR(layer1_column_buffer));
        MapColumnDmaStart();
    }
    length = rd16(layer1_column_rest_length);
    if (length != 0) {
        wr16(DAS7L, length);
        wr16(VMADDL, rd16(layer1_right_column_rest_place));
        wr16(A1T7L, (u16)(rd16(layer1_column_length) + PTR(layer1_column_buffer)));
        MapColumnDmaStart();
    }
}
