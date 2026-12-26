/* Drawing a whole layer of the map at once when a place comes up, and sending it to video memory. A layer
   that moves with the player is drawn as far as the picture reaches; one that drifts by itself is drawn
   whole, so that no strips are needed later. */
#include "ct.h"

enum {
    TILES_ACROSS = 0x10,        /* a drawn row: 16 tiles, 32 columns of 8 dots */
    ROWS = 0x20,
    MAP_64_BY_32 = 1,           /* sizes of a tile map in video memory, as the register takes them */
    MAP_32_BY_64 = 2,
    LAYER_2_DRIFTS = 0x02,
    LAYER_3_DRIFTS = 0x04,
    SMALL_SIDE = 0x10           /* a layer 16 tiles wide or high */
};

/* Points the work RAM port at the buffer for a drawn layer. */
static void point_to_buffer(void)
{
    wr16(WMADDL, PTR(layer1_strip_buffer));
    wr8(WMADDH, 0);
}

/* The picture's 32 rows from its first one on, at the columns it shows. */
static void draw_picture(void (*draw_row)(void))
{
    wr8(strip_row_or_ground_properties, rd8(view_top));
    wr8(strip_rest_or_ground_marks, ROWS);
    do {
        wr8(strip_column_or_ground_shape, rd8(view_left));
        wr8(strip_tiles_or_ground_heights, TILES_ACROSS);
        draw_row();
        inc8(strip_row_or_ground_properties);
    } while (dec8(strip_rest_or_ground_marks) != 0);
}

/* The rows from `row` to `last` from a fixed column on. */
static void draw_page(void (*draw_row)(void), u8 column, u8 row, u8 last)
{
    wr8(strip_column_or_ground_shape, column);
    do {
        wr8(strip_row_or_ground_properties, row);
        wr8(strip_tiles_or_ground_heights, TILES_ACROSS);
        draw_row();
        wr8(strip_column_or_ground_shape, column);
        row = (u8)(rd8(strip_row_or_ground_properties) + 1);
    } while (row <= last);
}

/* A whole layer as two pages of 32 by 32: side by side, or one above the other, which needs another size of
   the tile map. A layer of 16 by 16 fills both pages with the same. */
static void draw_whole_map(void (*draw_row)(void), u32 width, u32 height, u32 map_size)
{
    draw_page(draw_row, 0x00, 0x00, 0x1F);
    if (rd8(width) != SMALL_SIDE) {
        draw_page(draw_row, 0x20, 0x00, 0x1F);
    } else if (rd8(height) != SMALL_SIDE) {
        draw_page(draw_row, 0x00, 0x20, 0x3F);
        wr8(map_size, MAP_32_BY_64);
    } else {
        draw_page(draw_row, 0x00, 0x00, 0x1F);
    }
}

/*
 * @routine C0:75A0 MapClearLayerBuffer
 * WHAT IT DOES: Empties the buffer a layer is drawn in, so that it can be sent as a layer with nothing on it.
 * HOW: The first 32 bytes come from the start of the objects' tiles in ROM, which are all 0. Then what is
 * there is copied behind itself six times, twice as much each time, up to 2048 bytes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapClearLayerBuffer(void)
{
    move_up(layer1_strip_buffer, object_tiles_bank_1, 0x20);
    for (u16 done = 0x20; done < 0x0800; done = (u16)(done * 2)) {
        move_up(layer1_strip_buffer + done, layer1_strip_buffer, done);
    }
}

/*
 * @routine C0:75E9 MapDrawLayer1
 * WHAT IT DOES: Draws layer 1 for the part of the map that is shown first.
 * HOW: 32 rows of 16 tiles from the picture's first column and row on, one after the other into a buffer.
 * WAITS: no.
 * Entry: the picture's place on the map is chosen. Exit: nothing.
 */
void MapDrawLayer1(void)
{
    point_to_buffer();
    draw_picture(MapDrawLayer1Row);
}

/*
 * @routine C0:78EC MapDrawLayer2
 * WHAT IT DOES: Draws layer 2 when a place comes up.
 * HOW: Three ways: whole, if the layer drifts by itself; from its own place on the map, if it scrolls at
 * half of layer 1's speed, and then only the rows the picture shows; or from the same place as layer 1. A
 * layer drawn whole that is higher than wide gets a tile map that is higher than wide too.
 * WAITS: no.
 * Entry: the picture's place on the map is chosen. Exit: nothing.
 */
void MapDrawLayer2(void)
{
    u8 row;

    point_to_buffer();
    if (rd8(layers_drawn_whole) & LAYER_2_DRIFTS) {
        draw_whole_map(MapDrawLayer2Row, layer2_width, layer2_height, bg2_map_size);
        return;
    }
    if (!(rd8(layer2_at_half_speed) & 0x80)) {
        draw_picture(MapDrawLayer2Row);
        return;
    }
    wr8(strip_column_or_ground_shape, rd8(slow_view_left));
    row = rd8(slow_view_top);
    do {
        wr8(strip_row_or_ground_properties, row);
        wr8(strip_tiles_or_ground_heights, TILES_ACROSS);
        MapDrawLayer2Row();
        wr8(strip_column_or_ground_shape, rd8(slow_view_left));
        row = (u8)(rd8(strip_row_or_ground_properties) + 1);
    } while (row <= rd8(slow_view_bottom));
}

/*
 * @routine C0:7CB5 MapDrawLayer3
 * WHAT IT DOES: Draws layer 3 when a place comes up.
 * HOW: Whole, if the layer drifts by itself, otherwise from the same place as layer 1. A layer drawn whole
 * that is higher than wide gets a tile map that is higher than wide too.
 * WAITS: no.
 * Entry: the picture's place on the map is chosen. Exit: nothing.
 */
void MapDrawLayer3(void)
{
    point_to_buffer();
    if (rd8(layers_drawn_whole) & LAYER_3_DRIFTS) {
        draw_whole_map(MapDrawLayer3Row, layer3_width, layer3_height, bg3_map_size);
        return;
    }
    draw_picture(MapDrawLayer3Row);
}

/*
 * @routine C0:7F58 MapSendLayer3SecondPage
 * WHAT IT DOES: Sends the buffer to the second half of layer 3's tile map.
 * HOW: Leaves the rest to the common part.
 * WAITS: no.
 * Entry: the buffer is drawn. Exit: nothing.
 */
void MapSendLayer3SecondPage(void)
{
    MapSendPageTo(0x7400);
}

/*
 * @routine C0:7F5D MapSendLayer3FirstPage
 * WHAT IT DOES: Sends the buffer to the start of layer 3's tile map.
 * HOW: Leaves the rest to the common part.
 * WAITS: no.
 * Entry: the buffer is drawn. Exit: nothing.
 */
void MapSendLayer3FirstPage(void)
{
    MapSendPageTo(0x7000);
}

/*
 * @routine C0:7F60 MapSendPageTo
 * WHAT IT DOES: Sends a page of 32 by 32 tiles from the buffer to a place in video memory.
 * HOW: Notes the target and goes on.
 * WAITS: no.
 * Entry: x = the video memory address. Exit: nothing.
 */
void MapSendPageTo(u16 x)
{
    wr16(video_copy_place, x);
    MapSendPage();
}

/*
 * @routine C0:7F62 MapSendPage
 * WHAT IT DOES: Sends a page of 32 by 32 tiles from the buffer to the place in video memory that is set.
 * HOW: 2048 bytes.
 * WAITS: no.
 * Entry: the video memory address, in work RAM. Exit: nothing.
 */
void MapSendPage(void)
{
    wr16(video_copy_size, 0x0800);
    MapSendBuffer();
}

/*
 * @routine C0:7F67 MapSendBuffer
 * WHAT IT DOES: Sends the buffer a layer is drawn in to video memory.
 * HOW: Notes the source and how to transfer, then has channel 7 do it.
 * WAITS: no; the transfer holds the processor until it is over.
 * Entry: the video memory address and the length, in work RAM. Exit: nothing.
 */
void MapSendBuffer(void)
{
    wr8(video_copy_mode, 0x01);
    wr16(video_copy_from, PTR(layer1_strip_buffer));
    wr8(video_copy_bank, BANK(layer1_strip_buffer));
    FieldCopyToVideo();
}

/*
 * @routine C0:7F77 MapSendTwoPages
 * WHAT IT DOES: Sends two pages of 32 by 32 tiles from the buffer, for a layer that was drawn whole.
 * HOW: 4096 bytes.
 * WAITS: no.
 * Entry: the video memory address, in work RAM. Exit: nothing.
 */
void MapSendTwoPages(void)
{
    wr16(video_copy_size, 0x1000);
    MapSendBuffer();
}
