/* The new columns of the map's three layers on their way to video memory: a column is one or two transfers,
   because the layer's tile map in video memory wraps at its lower edge. The interrupt of the vertical blank
   calls these. */
#include "ct.h"

enum {
    COLUMN_BUFFER_BANK = 0x7E,
    LAYER_1_COLUMN = 0xC880,        /* where the drawing routines leave a new column of each layer */
    LAYER_2_COLUMN = 0xD080,
    LAYER_3_COLUMN = 0xD880
};

/*
 * @routine C0:86DD MapColumnDmaStart
 * WHAT IT DOES: Sends one stretch of a map column to video memory.
 * HOW: Channel 7, whose size, source and target the caller has set, writes words downwards: after each one
 * the video address goes on by 32, one row of the tile map.
 * WAITS: no; the transfer holds the processor until it is over.
 * Entry: the size, the source offset and the video address are in their registers. Exit: nothing.
 */
void MapColumnDmaStart(void)
{
    wr8(VMAIN, 0x81);
    wr8(DMAP7, 0x01);
    wr8(BBAD7, 0x18);
    wr8(A1B7, COLUMN_BUFFER_BANK);
    wr8(MDMAEN, 0x80);
}

/* A column in its two parts: down to the tile map's lower edge, and on from its upper one. Either may be
   empty. */
static void send_column(u32 size, u32 rest_size, u32 to, u32 rest_to, u16 column)
{
    u16 bytes = rd16(size);

    if (bytes != 0) {
        wr16(DAS7L, bytes);
        wr16(VMADDL, rd16(to));
        wr16(A1T7L, column);
        MapColumnDmaStart();
    }
    bytes = rd16(rest_size);
    if (bytes != 0) {
        wr16(DAS7L, bytes);
        wr16(VMADDL, rd16(rest_to));
        wr16(A1T7L, (u16)(rd16(size) + column));
        MapColumnDmaStart();
    }
}

/*
 * @routine C0:86F7 MapSendLayer2RightColumn
 * WHAT IT DOES: Puts the column that came into view at the right of layer 2 into video memory.
 * HOW: Two transfers, each left out when its size is zero.
 * WAITS: no.
 * Entry: the sizes and video addresses were worked out with the scrolling. Exit: nothing.
 */
void MapSendLayer2RightColumn(void)
{
    send_column(layer2_column_lengths, layer2_column_lengths + 2, layer2_right_column_places,
        layer2_right_column_places + 2, LAYER_2_COLUMN);
}

/*
 * @routine C0:8729 MapSendLayer3RightColumn
 * WHAT IT DOES: Puts the column that came into view at the right of layer 3 into video memory.
 * HOW: Two transfers, each left out when its size is zero.
 * WAITS: no.
 * Entry: the sizes and video addresses were worked out with the scrolling. Exit: nothing.
 */
void MapSendLayer3RightColumn(void)
{
    send_column(layer3_column_lengths, layer3_column_lengths + 2, layer3_right_column_places,
        layer3_right_column_places + 2, LAYER_3_COLUMN);
}

/*
 * @routine C0:875B MapSendLayer1LeftColumn
 * WHAT IT DOES: Puts the column that came into view at the left of layer 1 into video memory.
 * HOW: Two transfers, each left out when its size is zero.
 * WAITS: no.
 * Entry: the sizes and video addresses were worked out with the scrolling. Exit: nothing.
 */
void MapSendLayer1LeftColumn(void)
{
    send_column(layer1_column_length, layer1_column_rest_length, layer1_left_column_places,
        layer1_left_column_places + 2, LAYER_1_COLUMN);
}

/*
 * @routine C0:878D MapSendLayer2LeftColumn
 * WHAT IT DOES: Puts the column that came into view at the left of layer 2 into video memory.
 * HOW: Two transfers, each left out when its size is zero.
 * WAITS: no.
 * Entry: the sizes and video addresses were worked out with the scrolling. Exit: nothing.
 */
void MapSendLayer2LeftColumn(void)
{
    send_column(layer2_column_lengths, layer2_column_lengths + 2, layer2_left_column_places,
        layer2_left_column_places + 2, LAYER_2_COLUMN);
}

/*
 * @routine C0:87BF MapSendLayer3LeftColumn
 * WHAT IT DOES: Puts the column that came into view at the left of layer 3 into video memory.
 * HOW: Two transfers, each left out when its size is zero.
 * WAITS: no.
 * Entry: the sizes and video addresses were worked out with the scrolling. Exit: nothing.
 */
void MapSendLayer3LeftColumn(void)
{
    send_column(layer3_column_lengths, layer3_column_lengths + 2, layer3_left_column_places,
        layer3_left_column_places + 2, LAYER_3_COLUMN);
}
