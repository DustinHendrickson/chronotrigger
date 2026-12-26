/* Drawing rows and columns of the map: from the numbers of the map's 16-dot tiles to the four 8-dot tiles
   each is made of, written through the work RAM port to where it was pointed before. A row or column is
   asked for in 8-dot units, so it may start with half a tile. The maps of the three layers lie side by side
   in one block of 64 rows of 256 bytes; the last 64 bytes of each row hold a ninth bit for the numbers of
   layers 1 and 2. */
#include "ct.h"

struct layer {
    u32 tiles;          /* 8 bytes a tile: upper left, upper right, lower left, lower right */
    u32 map;
    u32 column_mask;    /* keep a tile's column and row inside the layer's map */
    u32 row_mask;
    bool ninth_bit;     /* the tile's number has a ninth bit, at ... */
    u8 ninth_place;     /* ... this place in its byte */
    bool halves_count;  /* half a tile at the start of a row counts as one, and another half ends the row */
};

static const struct layer layer_1 = { layer_tiles, layer1_map, layer1_column_mask, layer1_row_mask, true, 0,
    true };
static const struct layer layer_2 = { layer_tiles, layer2_map, layer2_column_mask, layer2_row_mask, true, 1,
    true };
static const struct layer layer_3 = { layer3_tiles, layer3_map, layer3_column_mask, layer3_row_mask, false, 0,
    false };

enum { RIGHT_HALF = 2, LOWER_HALF = 4 };

/* Where the four parts of the tile at a place of the map lie, from the start of the layer's tiles. */
static u16 tile_at(const struct layer *layer, u8 row, u8 column)
{
    u16 place = W(row, column);
    u8 high = 0;
    u8 low;

    if (layer->ninth_bit) {
        high = rd8(layer_map_extra_bits + place) >> layer->ninth_place & 0x01;
    }
    low = rd8(layer->map + place);
    return (u16)(W(high, low) * 8);
}

/* One 8-dot tile through the port: a word is read, and its two bytes are written. */
static void send_part(u32 part)
{
    u16 value = rd16(part);

    wr8(WMDATA, LO(value));
    wr8(WMDATA, HI(value));
}

/* Two of them; the second is read a byte at a time. */
static void send_two(u32 first, u32 second)
{
    send_part(first);
    wr8(WMDATA, rd8(second));
    wr8(WMDATA, rd8(second + 1));
}

/* Halves the place asked for into a tile's row and column, and says whether it begins in the tile's lower
   or right half. */
static u8 begin_at(u32 place, u32 mask, u32 kept, u8 half, u8 *offset)
{
    u8 unit = rd8(place);
    u8 tile = (unit >> 1) & rd8(mask);

    wr8(kept, tile);
    *offset = unit & 0x01 ? half : 0;
    return tile;
}

/* The next column or row of the map, round its edge. */
static u8 next_tile(u32 kept, u32 mask)
{
    u8 tile = (u8)(rd8(kept) + 1);

    tile &= rd8(mask);
    wr8(kept, tile);
    return tile;
}

static void draw_row(const struct layer *layer)
{
    u8 lower, right;
    u8 row = begin_at(strip_row_or_ground_properties, layer->row_mask, layer_scratch_row, LOWER_HALF, &lower);
    u8 column = begin_at(strip_column_or_ground_shape, layer->column_mask, layer_scratch_column, RIGHT_HALF,
        &right);
    u32 parts = layer->tiles + lower;

    if (right != 0) {
        send_part(parts + RIGHT_HALF + tile_at(layer, row, column));
        if (layer->halves_count) {
            dec8(strip_tiles_or_ground_heights);
        }
        row = rd8(layer_scratch_row);
        column = next_tile(layer_scratch_column, layer->column_mask);
    }
    for (;;) {
        u16 tile = tile_at(layer, row, column);
        send_two(parts + tile, parts + RIGHT_HALF + tile);
        next_tile(layer_scratch_column, layer->column_mask);
        if (dec8(strip_tiles_or_ground_heights) == 0) {
            break;
        }
        row = rd8(layer_scratch_row);
        column = rd8(layer_scratch_column);
    }
    if (right != 0 && layer->halves_count) {
        row = rd8(layer_scratch_row);
        column = rd8(layer_scratch_column);
        send_part(parts + RIGHT_HALF + tile_at(layer, row, column));
    }
}

static void draw_column(const struct layer *layer)
{
    u8 lower, right;
    u8 row = begin_at(strip_row_or_ground_properties, layer->row_mask, layer_scratch_row, LOWER_HALF, &lower);
    u8 column = begin_at(strip_column_or_ground_shape, layer->column_mask, layer_scratch_column, RIGHT_HALF,
        &right);
    u32 parts = layer->tiles + right;

    if (lower != 0) {
        send_part(parts + LOWER_HALF + tile_at(layer, row, column));
        row = next_tile(layer_scratch_row, layer->row_mask);
        column = rd8(layer_scratch_column);
    }
    for (;;) {
        u16 tile = tile_at(layer, row, column);
        send_two(parts + tile, parts + LOWER_HALF + tile);
        row = rd8(layer_scratch_row);
        if (dec8(strip_tiles_or_ground_heights) == 0) {
            return;
        }
        row = (u8)(row + 1) & rd8(layer->row_mask);
        wr8(layer_scratch_row, row);
        column = rd8(layer_scratch_column);
    }
}

/*
 * @routine C0:7612 MapDrawLayer1Row
 * WHAT IT DOES: Draws a row of layer 1, one 8-dot row high.
 * HOW: Takes the upper or the lower halves of the tiles along the map's row, which goes on at its other
 * end. A row that starts in the middle of a tile begins with that tile's right half, which counts as one of
 * the tiles asked for, and ends with half a tile more; that one too is a right half, where the left would
 * belong, but it lies past what is sent to the screen.
 * WAITS: no.
 * Entry: the first column, the row and the count of tiles, in work RAM; the port points to the buffer.
 * Exit: nothing.
 */
void MapDrawLayer1Row(void)
{
    draw_row(&layer_1);
}

/*
 * @routine C0:77E4 MapDrawLayer1Column
 * WHAT IT DOES: Draws a column of layer 1, one 8-dot column wide.
 * HOW: Takes the left or the right halves of the tiles down the map's column, which goes on at its other
 * end. A column that starts in the middle of a tile begins with that tile's lower half, on top of the count
 * asked for.
 * WAITS: no.
 * Entry: the column, the first row and the count of tiles, in work RAM; the port points to the buffer.
 * Exit: nothing.
 */
void MapDrawLayer1Column(void)
{
    draw_column(&layer_1);
}

/*
 * @routine C0:79CF MapDrawLayer2Row
 * WHAT IT DOES: Draws a row of layer 2, one 8-dot row high.
 * HOW: As for layer 1, with layer 2's part of the map, its own size and the second of the added bits; the
 * tiles are the same ones.
 * WAITS: no.
 * Entry: the first column, the row and the count of tiles, in work RAM; the port points to the buffer.
 * Exit: nothing.
 */
void MapDrawLayer2Row(void)
{
    draw_row(&layer_2);
}

/*
 * @routine C0:7BA9 MapDrawLayer2Column
 * WHAT IT DOES: Draws a column of layer 2, one 8-dot column wide.
 * HOW: As for layer 1, with layer 2's part of the map, its own size and the second of the added bits; the
 * tiles are the same ones.
 * WAITS: no.
 * Entry: the column, the first row and the count of tiles, in work RAM; the port points to the buffer.
 * Exit: nothing.
 */
void MapDrawLayer2Column(void)
{
    draw_column(&layer_2);
}

/*
 * @routine C0:7D66 MapDrawLayer3Row
 * WHAT IT DOES: Draws a row of layer 3, one 8-dot row high.
 * HOW: Layer 3 has tiles of its own, at most 256. A row that starts in the middle of a tile begins with
 * that tile's right half on top of the count asked for, and nothing is added at its end.
 * WAITS: no.
 * Entry: the first column, the row and the count of tiles, in work RAM; the port points to the buffer.
 * Exit: nothing.
 */
void MapDrawLayer3Row(void)
{
    draw_row(&layer_3);
}

/*
 * @routine C0:7E60 MapDrawLayer3Column
 * WHAT IT DOES: Draws a column of layer 3, one 8-dot column wide.
 * HOW: As for layer 1, with layer 3's part of the map, its own size and its own tiles, at most 256.
 * WAITS: no.
 * Entry: the column, the first row and the count of tiles, in work RAM; the port points to the buffer.
 * Exit: nothing.
 */
void MapDrawLayer3Column(void)
{
    draw_column(&layer_3);
}
