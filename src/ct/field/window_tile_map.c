/* The two tile maps of the field's text window, made in a work area before they go to video memory: the
   frame, and the lettering that lies over it. */
#include "ct.h"

enum {
    MAP_BUFFER = 0xF000,        /* in bank $7E */
    FRAME_LOOK = 0x20,          /* drawn in front, first palette */
    FRAME_LOOK_HIGH = 0x23,     /* the same, tile number $300 higher */
    LETTER_LOOK = 0x29          /* drawn in front, third palette, tile number $100 higher */
};

/* One square of the map: the tile's number, then how it is drawn. */
static void put_tile(u8 tile, u8 look)
{
    wr8(WMDATA, tile);
    wr8(WMDATA, look);
}

/* A pair of squares side by side. */
static void put_pair(u8 left, u8 right, u8 look)
{
    put_tile(left, look);
    put_tile(right, look);
}

/* A line through the inside of the window: an edge, fifteen pairs whose look changes from one to the next,
   an edge. */
static void put_inside_line(u8 left_edge, u8 left, u8 right, u8 right_edge, u8 first_look, u8 other_look)
{
    u8 pairs;

    put_tile(left_edge, FRAME_LOOK);
    for (pairs = 7; pairs != 0; pairs--) {
        put_pair(left, right, first_look);
        put_pair(left, right, other_look);
    }
    put_pair(left, right, first_look);
    put_tile(right_edge, FRAME_LOOK);
}

/*
 * @routine C0:29F7 FieldMakeWindowFrame
 * WHAT IT DOES: Makes the tile map of the text window's frame and background, ten lines of 32 squares.
 * HOW: Written through the work RAM port. A top line, twice two pairs of inside lines, and a bottom line.
 * The background's pattern is two by two tiles and comes in two sets, $300 tiles apart; the sets change
 * places like a chessboard.
 * WAITS: no.
 * Entry: nothing. Exit: the map lies at $7E:F000.
 */
void FieldMakeWindowFrame(void)
{
    u8 i;

    wr16(WMADDL, MAP_BUFFER);
    wr8(WMADDH, 0);

    put_tile(0xF0, FRAME_LOOK);
    for (i = 0; i < 15; i++) {
        put_pair(0xF1, 0xF2, FRAME_LOOK);
    }
    put_tile(0xF3, FRAME_LOOK);

    for (i = 0; i < 2; i++) {
        put_inside_line(0xF4, 0xFC, 0xFD, 0xF5, FRAME_LOOK, FRAME_LOOK_HIGH);
        put_inside_line(0xF6, 0xFE, 0xFF, 0xF7, FRAME_LOOK, FRAME_LOOK_HIGH);
        put_inside_line(0xF4, 0xFC, 0xFD, 0xF5, FRAME_LOOK_HIGH, FRAME_LOOK);
        put_inside_line(0xF6, 0xFE, 0xFF, 0xF7, FRAME_LOOK_HIGH, FRAME_LOOK);
    }

    put_tile(0xF8, FRAME_LOOK);
    for (i = 0; i < 15; i++) {
        put_pair(0xF9, 0xFA, FRAME_LOOK);
    }
    put_tile(0xFB, FRAME_LOOK);
}

/*
 * @routine C0:2B78 FieldMakeLetterMap
 * WHAT IT DOES: Makes the tile map in which the letters of the text window appear, eight lines of 32
 * squares.
 * HOW: Every square has a tile of its own, so that letters can be drawn anywhere in them. The first line
 * has the tiles $00 to $0F and $20 to $2F, the second $10 to $1F and $30 to $3F, and so on: under each tile
 * lies the one that is 16 further.
 * WAITS: no.
 * Entry: nothing. Exit: the map lies at $7E:F000.
 */
void FieldMakeLetterMap(void)
{
    static const u8 first_tiles[16] = {
        0x00, 0x20, 0x10, 0x30, 0x40, 0x60, 0x50, 0x70, 0x80, 0xA0, 0x90, 0xB0, 0xC0, 0xE0, 0xD0, 0xF0
    };
    u8 i;

    wr16(WMADDL, MAP_BUFFER);
    wr8(WMADDH, 0);
    for (i = 0; i < 16; i++) {
        wr8(field_scratch_word, (u8)(first_tiles[i] + 15));
        FieldPutTileRun(first_tiles[i], LETTER_LOOK);
    }
}

/*
 * @routine C0:2C32 FieldPutTileRun
 * WHAT IT DOES: Writes tiles with rising numbers into a tile map, all drawn the same way.
 * HOW: Through the work RAM port, up to and with the last number; the last is written after the loop.
 * WAITS: no.
 * Entry: a = the first tile, y = how they are drawn; the last tile in the scratch byte.
 * Exit: nothing.
 */
void FieldPutTileRun(u8 a, u8 y)
{
    u8 tile = a;

    do {
        put_tile(tile, y);
        tile++;
    } while (tile != rd8(field_scratch_word));
    put_tile(tile, y);
}
