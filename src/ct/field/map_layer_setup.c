/* Where the background's three layers start when a place comes up: how large their maps are, how far the
   picture may scroll, and which part of the map is shown first. Places on the map are counted in tiles of
   16 dots, the picture's edges in halves of them. */
#include "ct.h"

enum {
    PICTURE_COLUMNS = 0x20,     /* the picture's width and height in 8-dot units */
    PICTURE_ROWS = 0x1C,
    MIDDLE = 8,                 /* tiles from the picture's edge to its middle */
    TO_LOWER_EDGE = 6
};

/*
 * @routine C0:7399 MapSetSizes
 * WHAT IT DOES: Works out what the layers' sizes and the place's limits mean for drawing and scrolling.
 * HOW: For the width and height of each of the three layers it makes the mask that keeps a tile number
 * inside the map: 16, 32 or 64 tiles; for 48 the mask is that of 64. The place's record gives the first and
 * last column and row that may be seen; with the top bit of the first one set the whole of layer 1 may be.
 * WAITS: no.
 * Entry: the layers' sizes and the place's record. Exit: nothing.
 */
void MapSetSizes(void)
{
    u16 record;
    u8 limit;

    for (int side = 0; side < 6; side++) {
        u8 size = rd8(layer1_width + side * 2);
        u8 mask = 0x0F;

        if (size == 0x40 || size == 0x30) {
            mask = 0x3F;
        } else if (size == 0x20) {
            mask = 0x1F;
        }
        wr8(layer1_column_mask + side, mask);
    }
    record = rd16(place_record_offset);
    limit = rd8(place_limit_left + record);
    if (!(limit & 0x80)) {
        wr8(scroll_limit_left, limit);
        wr8(scroll_limit_top, rd8(place_limit_top + record));
        wr8(scroll_limit_right, rd8(place_limit_right + record));
        wr8(scroll_limit_bottom, rd8(place_limit_bottom + record));
        return;
    }
    wr8(scroll_limit_left, 0);
    wr8(scroll_limit_top, 0);
    wr8(scroll_limit_right, (u8)(rd8(layer1_width) - 1));
    wr8(scroll_limit_bottom, (u8)(rd8(layer1_height) - 1));
}

/*
 * @routine C0:74A6 MapPlacePicture
 * WHAT IT DOES: Chooses the part of the map that is shown when a place comes up, with the player in the
 * middle where the place's limits allow it.
 * HOW: Columns and rows are worked out one after the other. If layer 2 scrolls at half of layer 1's speed,
 * its own edges are half as far along. The three layers start at the top left of their tile maps in video
 * memory, and the strips to be drawn when scrolling begins are placed for that.
 * WAITS: no.
 * Entry: the player's tile and the place's limits. Exit: nothing.
 */
void MapPlacePicture(void)
{
    MapPlacePictureAcross();
    MapPlacePictureDown();
    if (rd8(layer2_at_half_speed) & 0x80) {
        u8 edge = (rd8(view_left) >> 1) & 0xFE;
        wr8(slow_view_left, edge);
        wr8(slow_view_right, (u8)(edge + PICTURE_COLUMNS));
        edge = rd8(view_top) >> 1;
        wr8(slow_view_top, edge);
        wr8(slow_view_bottom, (u8)(edge + PICTURE_ROWS));
    }
    wr16(layer1_map_column, 0);
    wr16(layer2_map_corner, 0);
    wr16(layer3_map_corner, 0);
    MapPlaceStrips();
}

/*
 * @routine C0:74D4 MapRestartLayer1
 * WHAT IT DOES: Puts layer 1 back to the start of its tile map in video memory.
 * HOW: Its place in the tile map and its scroll position become 0; the shared end works out the strips.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapRestartLayer1(void)
{
    wr16(layer1_map_column, 0);
    wr16(bg1_scroll_across, 0);
    wr16(bg1_scroll_down, 0);
    MapPlaceStripsAfterRestart();
}

/*
 * @routine C0:74E1 MapPlaceStripsAfterRestart
 * WHAT IT DOES: Works out where in video memory the next strips of the layers go, after one of them has
 * been put back.
 * HOW: Shared end of the three routines around it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapPlaceStripsAfterRestart(void)
{
    MapPlaceStrips();
}

/*
 * @routine C0:74E8 MapRestartLayer2
 * WHAT IT DOES: Puts layer 2 back to the start of its tile map in video memory.
 * HOW: Its place in the tile map and its scroll position become 0; the shared end works out the strips.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapRestartLayer2(void)
{
    wr16(layer2_map_corner, 0);
    wr16(bg2_scroll_across, 0);
    wr16(bg2_scroll_down, 0);
    MapPlaceStripsAfterRestart();
}

/*
 * @routine C0:74F7 MapRestartLayer3
 * WHAT IT DOES: Puts layer 3 back to the start of its tile map in video memory.
 * HOW: Its place in the tile map and its scroll position become 0; the shared end works out the strips.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapRestartLayer3(void)
{
    wr16(layer3_map_corner, 0);
    wr16(bg3_scroll_across, 0);
    wr16(bg3_scroll_down, 0);
    MapPlaceStripsAfterRestart();
}

/* One side of the picture's place: the first unit shown (`first`) and the one after the last (`end`), from
   the player's tile and the first and last tile that may be seen. */
static void centre_on_player(u32 player, u32 lowest, u32 highest, u32 first, u32 end, u8 length, u8 to_end)
{
    u8 tile, edge;

    wr8(layer_scratch_column, (u8)(rd8(lowest) + MIDDLE));
    tile = rd8(player);
    if (tile <= rd8(layer_scratch_column)) {
        edge = (u8)(rd8(lowest) * 2);
        wr8(first, edge);
        wr8(end, (u8)(edge + length));
        return;
    }
    wr8(first, (u8)((tile - MIDDLE) * 2));
    edge = (u8)(rd8(highest) - to_end);
    if (edge < rd8(player)) {
        edge = (u8)((rd8(highest) + 1) * 2);
        wr8(end, edge);
        wr8(first, (u8)(edge - length));
        return;
    }
    wr8(end, (u8)(rd8(first) + length));
}

/*
 * @routine C0:7506 MapPlacePictureAcross
 * WHAT IT DOES: Works out the first and last column shown, with the player in the middle unless the map's
 * edge is too near.
 * HOW: Within 8 tiles of the left limit the picture starts there; within 8 of the right one it ends there.
 * WAITS: no.
 * Entry: the player's column and the place's limits. Exit: nothing.
 */
void MapPlacePictureAcross(void)
{
    centre_on_player(arrival_column, scroll_limit_left, scroll_limit_right, view_left, view_right,
        PICTURE_COLUMNS, MIDDLE);
}

/*
 * @routine C0:7553 MapPlacePictureDown
 * WHAT IT DOES: Works out the first and last row shown, with the player in the middle unless the map's edge
 * is too near.
 * HOW: Within 8 tiles of the upper limit the picture starts there; within 6 of the lower one it ends there.
 * WAITS: no.
 * Entry: the player's row and the place's limits. Exit: nothing.
 */
void MapPlacePictureDown(void)
{
    centre_on_player(arrival_row, scroll_limit_top, scroll_limit_bottom, view_top, view_bottom, PICTURE_ROWS,
        TO_LOWER_EDGE);
}

/*
 * @routine C0:7F7E MapClearLayerState
 * WHAT IT DOES: Clears everything that is known about the layers and their scrolling.
 * HOW: Fills the 256 bytes of that direct page with 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapClearLayerState(void)
{
    wr16(video_copy_size, 0x0100);
    wr16(video_copy_from, PTR(scroll_command_state));
    wr8(video_copy_bank, 0);
    FieldClearMemory();
}
