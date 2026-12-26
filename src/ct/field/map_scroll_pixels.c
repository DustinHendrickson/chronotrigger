/* The three map layers moving by whole pixels: each routine takes one layer one way, pixel by pixel, keeps
   its place and notes when a new row or column of 8-pixel tiles comes into view. */
#include "ct.h"

enum {
    LAYER_1 = 0x01,             /* in the notes of new edges and in the layers' switches */
    LAYER_2 = 0x02,
    LAYER_3 = 0x04,
    TILE_END = 0x0F,            /* the last pixel of a map tile of 16, */
    HALF_END = 0x07,            /* and of its first half */
    SLOW_TILE_END = 0x1F,       /* the same where a layer takes two steps for a pixel */
    SLOW_HALF_END = 0x0F
};

/* Layer 1's view has gone half a tile right or down: both of its edges, and the note of a new one. */
static void lead_edges_on(u32 first_edge, u32 last_edge, u32 new_edges)
{
    inc8(first_edge);
    inc8(last_edge);
    wr8(new_edges, LAYER_1);
}

/* And left or up. */
static void lead_edges_back(u32 first_edge, u32 last_edge, u32 new_edges)
{
    dec8(first_edge);
    dec8(last_edge);
    wr8(new_edges, LAYER_1);
}

/* A pixel right or down for layer 1: its place, its pixel in the tile, and the edges when half a tile is
   over. */
static void lead_pixel_on(u32 place, u32 in_tile, u32 first_edge, u32 last_edge, u32 new_edges)
{
    u8 pixel;

    inc16(place);
    pixel = rd8(in_tile);
    if (pixel == TILE_END) {
        lead_edges_on(first_edge, last_edge, new_edges);
        pixel = 0xFF;
    }
    if (pixel == HALF_END) {
        lead_edges_on(first_edge, last_edge, new_edges);
    }
    wr8(in_tile, (u8)(pixel + 1));
}

/* A pixel left or up for layer 1. */
static void lead_pixel_back(u32 place, u32 in_tile, u32 first_edge, u32 last_edge, u32 new_edges)
{
    u8 pixel;

    dec16(place);
    pixel = rd8(in_tile);
    if (pixel == 0) {
        lead_edges_back(first_edge, last_edge, new_edges);
        pixel = TILE_END + 1;
    }
    if (pixel == HALF_END + 1) {
        lead_edges_back(first_edge, last_edge, new_edges);
    }
    wr8(in_tile, (u8)(pixel - 1));
}

/* Notes a new edge of layer 2 or 3, unless the layer moves by itself: then all of it is in video memory. */
static void note_edge(u32 new_edges, u8 layer)
{
    if (!(rd8(layers_drawn_whole) & layer)) {
        set8(new_edges, layer);
    }
}

/* A pixel right or down for layer 2 or 3 at the full speed. */
static void pixel_on(u32 place, u32 in_tile, u32 new_edges, u8 layer)
{
    u8 pixel;

    inc16(place);
    pixel = rd8(in_tile);
    if (pixel == TILE_END) {
        note_edge(new_edges, layer);
        pixel = 0xFF;
    }
    if (pixel == HALF_END) {
        note_edge(new_edges, layer);
    }
    wr8(in_tile, (u8)(pixel + 1));
}

/* A pixel left or up for layer 2 or 3 at the full speed. */
static void pixel_back(u32 place, u32 in_tile, u32 new_edges, u8 layer)
{
    u8 pixel;

    dec16(place);
    pixel = rd8(in_tile);
    if (pixel == 0) {
        note_edge(new_edges, layer);
        pixel = TILE_END + 1;
    }
    if (pixel == HALF_END + 1) {
        note_edge(new_edges, layer);
    }
    wr8(in_tile, (u8)(pixel - 1));
}

/* Half a pixel right or down for layer 2 on a map where it goes at half the speed. The edges have their own
   order in each routine. */
static void half_pixel_on(u32 place, u32 in_tile, u32 edge, u32 other_edge, u32 new_edges)
{
    u8 step = rd8(in_tile);

    if (step == SLOW_TILE_END) {
        inc8(edge);
        inc8(other_edge);
        set8(new_edges, LAYER_2);
        step = 0xFF;
    }
    if (step == SLOW_HALF_END) {
        inc8(edge);
        inc8(other_edge);
        set8(new_edges, LAYER_2);
    }
    step = (u8)(step + 1);
    wr8(in_tile, step);
    if (!(step & 1)) {
        inc16(place);
    }
}

/* Half a pixel left or up. */
static void half_pixel_back(u32 place, u32 in_tile, u32 edge, u32 other_edge, u32 new_edges)
{
    u8 step = rd8(in_tile);

    if (step == 0) {
        dec8(edge);
        dec8(other_edge);
        set8(new_edges, LAYER_2);
        step = SLOW_TILE_END + 1;
    }
    if (step == SLOW_HALF_END + 1) {
        dec8(edge);
        dec8(other_edge);
        set8(new_edges, LAYER_2);
    }
    step = (u8)(step - 1);
    wr8(in_tile, step);
    if (!(step & 1)) {
        dec16(place);
    }
}

/* A count that goes along with layer 3's scrolling up and down, four for each pixel. Nothing in the field
   reads it. */
static void count_layer_3_on(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        inc8(layer3_wave_line);
    }
}

static void count_layer_3_back(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        dec8(layer3_wave_line);
    }
}

/*
 * @routine C0:944B MapLayer1Right
 * WHAT IT DOES: Scrolls the view on layer 1 to the right.
 * HOW: A pixel at a time. Every 8 pixels the view's two edges go on by one, and a new right column is noted
 * to be drawn.
 * WAITS: no.
 * Entry: the number of pixels is set. Exit: nothing.
 */
void MapLayer1Right(void)
{
    u8 left = rd8(layer1_pixels_right);

    if (left == 0) {
        return;
    }
    wr8(spot_x, left);
    do {
        lead_pixel_on(bg1_scroll_across, layer1_pixel_x, view_left, view_right, right_edge_new);
    } while (dec8(spot_x) != 0);
}

/*
 * @routine C0:947D MapLayer1Left
 * WHAT IT DOES: Scrolls the view on layer 1 to the left.
 * HOW: A pixel at a time. Every 8 pixels the view's two edges go on by one, and a new left column is noted to
 * be drawn.
 * WAITS: no.
 * Entry: the number of pixels is set. Exit: nothing.
 */
void MapLayer1Left(void)
{
    u8 left = rd8(layer1_pixels_left);

    if (left == 0) {
        return;
    }
    wr8(spot_x, left);
    do {
        lead_pixel_back(bg1_scroll_across, layer1_pixel_x, view_right, view_left, left_edge_new);
    } while (dec8(spot_x) != 0);
}

/*
 * @routine C0:94AD MapLayer1Down
 * WHAT IT DOES: Scrolls the view on layer 1 down.
 * HOW: A pixel at a time. Every 8 pixels the view's two edges go on by one, and a new lower row is noted to
 * be drawn.
 * WAITS: no.
 * Entry: the number of pixels is set. Exit: nothing.
 */
void MapLayer1Down(void)
{
    u8 left = rd8(layer1_pixels_down);

    if (left == 0) {
        return;
    }
    wr8(spot_x, left);
    do {
        lead_pixel_on(bg1_scroll_down, layer1_pixel_y, view_top, view_bottom, lower_edge_new);
    } while (dec8(spot_x) != 0);
}

/*
 * @routine C0:94DF MapLayer1Up
 * WHAT IT DOES: Scrolls the view on layer 1 up.
 * HOW: A pixel at a time. Every 8 pixels the view's two edges go on by one, and a new upper row is noted to
 * be drawn.
 * WAITS: no.
 * Entry: the number of pixels is set. Exit: nothing.
 */
void MapLayer1Up(void)
{
    u8 left = rd8(layer1_pixels_up);

    if (left == 0) {
        return;
    }
    wr8(spot_x, left);
    do {
        lead_pixel_back(bg1_scroll_down, layer1_pixel_y, view_top, view_bottom, upper_edge_new);
    } while (dec8(spot_x) != 0);
}

/*
 * @routine C0:950F MapLayer2Right
 * WHAT IT DOES: Scrolls the view on layer 2 to the right.
 * HOW: A pixel at a time. Every 8 pixels a new right column is noted to be drawn, unless the layer moves by
 * itself.
 * WAITS: no.
 * Entry: the number of pixels is set. Exit: nothing.
 */
void MapLayer2Right(void)
{
    u8 left = rd8(layer2_pixels_right);

    if (left == 0) {
        return;
    }
    wr8(spot_x, left);
    do {
        pixel_on(bg2_scroll_across, layer2_pixel_x, right_edge_new, LAYER_2);
    } while (dec8(spot_x) != 0);
}

/*
 * @routine C0:9545 MapLayer2Left
 * WHAT IT DOES: Scrolls the view on layer 2 to the left.
 * HOW: A pixel at a time. Every 8 pixels a new left column is noted to be drawn, unless the layer moves by
 * itself.
 * WAITS: no.
 * Entry: the number of pixels is set. Exit: nothing.
 */
void MapLayer2Left(void)
{
    u8 left = rd8(layer2_pixels_left);

    if (left == 0) {
        return;
    }
    wr8(spot_x, left);
    do {
        pixel_back(bg2_scroll_across, layer2_pixel_x, left_edge_new, LAYER_2);
    } while (dec8(spot_x) != 0);
}

/*
 * @routine C0:9579 MapLayer2Down
 * WHAT IT DOES: Scrolls the view on layer 2 down.
 * HOW: A pixel at a time. Every 8 pixels a new lower row is noted to be drawn, unless the layer moves by
 * itself.
 * WAITS: no.
 * Entry: the number of pixels is set. Exit: nothing.
 */
void MapLayer2Down(void)
{
    u8 left = rd8(layer2_pixels_down);

    if (left == 0) {
        return;
    }
    wr8(spot_x, left);
    do {
        pixel_on(bg2_scroll_down, layer2_pixel_y, lower_edge_new, LAYER_2);
    } while (dec8(spot_x) != 0);
}

/*
 * @routine C0:95AF MapLayer2Up
 * WHAT IT DOES: Scrolls the view on layer 2 up.
 * HOW: A pixel at a time. Every 8 pixels a new upper row is noted to be drawn, unless the layer moves by
 * itself.
 * WAITS: no.
 * Entry: the number of pixels is set. Exit: nothing.
 */
void MapLayer2Up(void)
{
    u8 left = rd8(layer2_pixels_up);

    if (left == 0) {
        return;
    }
    wr8(spot_x, left);
    do {
        pixel_back(bg2_scroll_down, layer2_pixel_y, upper_edge_new, LAYER_2);
    } while (dec8(spot_x) != 0);
}

/*
 * @routine C0:95E3 MapLayer2SlowRight
 * WHAT IT DOES: Scrolls layer 2 to the right on a map where it goes at half the speed of layer 1.
 * HOW: A step at a time, two for a pixel. Every 16 steps the layer's own two edges go on by one, and a new
 * right column is noted to be drawn.
 * WAITS: no.
 * Entry: the number of steps is set. Exit: nothing.
 */
void MapLayer2SlowRight(void)
{
    u8 left = rd8(layer2_pixels_right);

    if (left == 0) {
        return;
    }
    wr8(spot_x, left);
    do {
        half_pixel_on(bg2_scroll_across, layer2_pixel_x, slow_view_left, slow_view_right, right_edge_new);
    } while (dec8(spot_x) != 0);
}

/*
 * @routine C0:9619 MapLayer2SlowLeft
 * WHAT IT DOES: Scrolls layer 2 to the left on a map where it goes at half the speed of layer 1.
 * HOW: A step at a time, two for a pixel. Every 16 steps the layer's own two edges go on by one, and a new
 * left column is noted to be drawn.
 * WAITS: no.
 * Entry: the number of steps is set. Exit: nothing.
 */
void MapLayer2SlowLeft(void)
{
    u8 left = rd8(layer2_pixels_left);

    if (left == 0) {
        return;
    }
    wr8(spot_x, left);
    do {
        half_pixel_back(bg2_scroll_across, layer2_pixel_x, slow_view_right, slow_view_left, left_edge_new);
    } while (dec8(spot_x) != 0);
}

/*
 * @routine C0:964D MapLayer2SlowDown
 * WHAT IT DOES: Scrolls layer 2 down on a map where it goes at half the speed of layer 1.
 * HOW: A step at a time, two for a pixel. Every 16 steps the layer's own two edges go on by one, and a new
 * lower row is noted to be drawn.
 * WAITS: no.
 * Entry: the number of steps is set. Exit: nothing.
 */
void MapLayer2SlowDown(void)
{
    u8 left = rd8(layer2_pixels_down);

    if (left == 0) {
        return;
    }
    wr8(spot_x, left);
    do {
        half_pixel_on(bg2_scroll_down, layer2_pixel_y, slow_view_top, slow_view_bottom, lower_edge_new);
    } while (dec8(spot_x) != 0);
}

/*
 * @routine C0:9683 MapLayer2SlowUp
 * WHAT IT DOES: Scrolls layer 2 up on a map where it goes at half the speed of layer 1.
 * HOW: A step at a time, two for a pixel. Every 16 steps the layer's own two edges go on by one, and a new
 * upper row is noted to be drawn.
 * WAITS: no.
 * Entry: the number of steps is set. Exit: nothing.
 */
void MapLayer2SlowUp(void)
{
    u8 left = rd8(layer2_pixels_up);

    if (left == 0) {
        return;
    }
    wr8(spot_x, left);
    do {
        half_pixel_back(bg2_scroll_down, layer2_pixel_y, slow_view_top, slow_view_bottom, upper_edge_new);
    } while (dec8(spot_x) != 0);
}

/*
 * @routine C0:96B7 MapLayer3Right
 * WHAT IT DOES: Scrolls the view on layer 3 to the right.
 * HOW: A pixel at a time. Every 8 pixels a new right column is noted to be drawn, unless the layer moves by
 * itself.
 * WAITS: no.
 * Entry: the number of pixels is set. Exit: nothing.
 */
void MapLayer3Right(void)
{
    u8 left = rd8(layer3_pixels_right);

    if (left == 0) {
        return;
    }
    wr8(spot_x, left);
    do {
        pixel_on(bg3_scroll_across, layer3_pixel_x, right_edge_new, LAYER_3);
    } while (dec8(spot_x) != 0);
}

/*
 * @routine C0:96ED MapLayer3Left
 * WHAT IT DOES: Scrolls the view on layer 3 to the left.
 * HOW: A pixel at a time. Every 8 pixels a new left column is noted to be drawn, unless the layer moves by
 * itself.
 * WAITS: no.
 * Entry: the number of pixels is set. Exit: nothing.
 */
void MapLayer3Left(void)
{
    u8 left = rd8(layer3_pixels_left);

    if (left == 0) {
        return;
    }
    wr8(spot_x, left);
    do {
        pixel_back(bg3_scroll_across, layer3_pixel_x, left_edge_new, LAYER_3);
    } while (dec8(spot_x) != 0);
}

/*
 * @routine C0:9721 MapLayer3Down
 * WHAT IT DOES: Scrolls the view on layer 3 down.
 * HOW: A pixel at a time. Every 8 pixels a new lower row is noted to be drawn, unless the layer moves by
 * itself. A count goes along with it, four a pixel, that nothing in the field reads.
 * WAITS: no.
 * Entry: the number of pixels is set. Exit: nothing.
 */
void MapLayer3Down(void)
{
    u8 left = rd8(layer3_pixels_down);

    if (left == 0) {
        return;
    }
    wr8(spot_x, left);
    do {
        count_layer_3_on();
        pixel_on(bg3_scroll_down, layer3_pixel_y, lower_edge_new, LAYER_3);
    } while (dec8(spot_x) != 0);
}

/*
 * @routine C0:975F MapLayer3Up
 * WHAT IT DOES: Scrolls the view on layer 3 up.
 * HOW: A pixel at a time. Every 8 pixels a new upper row is noted to be drawn, unless the layer moves by
 * itself. A count goes along with it, four a pixel, that nothing in the field reads.
 * WAITS: no.
 * Entry: the number of pixels is set. Exit: nothing.
 */
void MapLayer3Up(void)
{
    u8 left = rd8(layer3_pixels_up);

    if (left == 0) {
        return;
    }
    wr8(spot_x, left);
    do {
        count_layer_3_back();
        pixel_back(bg3_scroll_down, layer3_pixel_y, upper_edge_new, LAYER_3);
    } while (dec8(spot_x) != 0);
}
