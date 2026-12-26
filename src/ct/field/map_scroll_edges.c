/* Drawing the edges the scrolling has brought into view: a row or column of tiles for each layer that needs
   one. The layers' tile maps in video memory are rings of 64 columns and 32 rows, and the view's corner in
   them goes along. */
#include "ct.h"

enum {
    LAYER_1 = 0x01,
    LAYER_2 = 0x02,
    LAYER_3 = 0x04,
    LAST_COLUMN = 0x3F,
    LAST_ROW = 0x1F
};

/* The view's corner goes one on, or one back, around the ring. */
static void corner_on(u32 corner, u8 last)
{
    wr8(corner, (u8)(rd8(corner) + 1) & last);
}

static void corner_back(u32 corner, u8 last)
{
    wr8(corner, (u8)(rd8(corner) - 1) & last);
}

/*
 * @routine C0:979B MapDrawRightEdge
 * WHAT IT DOES: Draws the new right column of each layer that needs one.
 * HOW: The notes the scrolling made say which layers; each drawn one's corner in the ring of video memory
 * goes on by one column.
 * WAITS: no.
 * Entry: the notes. Exit: nothing.
 */
void MapDrawRightEdge(void)
{
    u8 layers = rd8(right_edge_new);

    if (layers & LAYER_1) {
        MapDrawLayer1RightColumnStrip();
        corner_on(layer1_map_column, LAST_COLUMN);
        layers = rd8(right_edge_new);
    }
    if (layers & LAYER_2) {
        MapDrawLayer2RightColumnStrip();
        corner_on(layer2_map_corner, LAST_COLUMN);
        layers = rd8(right_edge_new);
    }
    if (layers & LAYER_3) {
        MapDrawLayer3RightColumnStrip();
        corner_on(layer3_map_corner, LAST_COLUMN);
    }
}

/*
 * @routine C0:97CC MapDrawRightEdgeSlow
 * WHAT IT DOES: Draws the new right column of each layer that needs one, on a map where layer 2 goes at half
 * the speed.
 * HOW: The notes the scrolling made say which layers; each drawn one's corner in the ring of video memory
 * goes on by one column.
 * WAITS: no.
 * Entry: the notes. Exit: nothing.
 */
void MapDrawRightEdgeSlow(void)
{
    u8 layers = rd8(right_edge_new);

    if (layers & LAYER_1) {
        MapDrawLayer1RightColumnStrip();
        corner_on(layer1_map_column, LAST_COLUMN);
        layers = rd8(right_edge_new);
    }
    if (layers & LAYER_2) {
        MapDrawSlowLayer2RightColumnStrip();
        corner_on(layer2_map_corner, LAST_COLUMN);
        layers = rd8(right_edge_new);
    }
    if (layers & LAYER_3) {
        MapDrawLayer3RightColumnStrip();
        corner_on(layer3_map_corner, LAST_COLUMN);
    }
}

/*
 * @routine C0:97FD MapDrawLeftEdge
 * WHAT IT DOES: Draws the new left column of each layer that needs one.
 * HOW: The notes the scrolling made say which layers; each drawn one's corner in the ring of video memory
 * goes back by one column.
 * WAITS: no.
 * Entry: the notes. Exit: nothing.
 */
void MapDrawLeftEdge(void)
{
    u8 layers = rd8(left_edge_new);

    if (layers & LAYER_1) {
        MapDrawLayer1LeftColumnStrip();
        corner_back(layer1_map_column, LAST_COLUMN);
        layers = rd8(left_edge_new);
    }
    if (layers & LAYER_2) {
        MapDrawLayer2LeftColumnStrip();
        corner_back(layer2_map_corner, LAST_COLUMN);
        layers = rd8(left_edge_new);
    }
    if (layers & LAYER_3) {
        MapDrawLayer3LeftColumnStrip();
        corner_back(layer3_map_corner, LAST_COLUMN);
    }
}

/*
 * @routine C0:982E MapDrawLeftEdgeSlow
 * WHAT IT DOES: Draws the new left column of each layer that needs one, on a map where layer 2 goes at half
 * the speed.
 * HOW: The notes the scrolling made say which layers; each drawn one's corner in the ring of video memory
 * goes back by one column.
 * WAITS: no.
 * Entry: the notes. Exit: nothing.
 */
void MapDrawLeftEdgeSlow(void)
{
    u8 layers = rd8(left_edge_new);

    if (layers & LAYER_1) {
        MapDrawLayer1LeftColumnStrip();
        corner_back(layer1_map_column, LAST_COLUMN);
        layers = rd8(left_edge_new);
    }
    if (layers & LAYER_2) {
        MapDrawSlowLayer2LeftColumnStrip();
        corner_back(layer2_map_corner, LAST_COLUMN);
        layers = rd8(left_edge_new);
    }
    if (layers & LAYER_3) {
        MapDrawLayer3LeftColumnStrip();
        corner_back(layer3_map_corner, LAST_COLUMN);
    }
}

/*
 * @routine C0:985F MapDrawLowerEdge
 * WHAT IT DOES: Draws the new lower row of each layer that needs one.
 * HOW: The notes the scrolling made say which layers; each drawn one's corner in the ring of video memory
 * goes on by one row.
 * WAITS: no.
 * Entry: the notes. Exit: nothing.
 */
void MapDrawLowerEdge(void)
{
    u8 layers = rd8(lower_edge_new);

    if (layers & LAYER_1) {
        MapDrawLayer1LowerRowStrip();
        corner_on(layer1_map_row, LAST_ROW);
        layers = rd8(lower_edge_new);
    }
    if (layers & LAYER_2) {
        MapDrawLayer2LowerRowStrip();
        corner_on(layer2_map_corner + 1, LAST_ROW);
        layers = rd8(lower_edge_new);
    }
    if (layers & LAYER_3) {
        MapDrawLayer3LowerRowStrip();
        corner_on(layer3_map_corner + 1, LAST_ROW);
    }
}

/*
 * @routine C0:9890 MapDrawLowerEdgeSlow
 * WHAT IT DOES: Draws the new lower row of each layer that needs one, on a map where layer 2 goes at half the
 * speed.
 * HOW: The notes the scrolling made say which layers; each drawn one's corner in the ring of video memory
 * goes on by one row.
 * WAITS: no.
 * Entry: the notes. Exit: nothing.
 */
void MapDrawLowerEdgeSlow(void)
{
    u8 layers = rd8(lower_edge_new);

    if (layers & LAYER_1) {
        MapDrawLayer1LowerRowStrip();
        corner_on(layer1_map_row, LAST_ROW);
        layers = rd8(lower_edge_new);
    }
    if (layers & LAYER_2) {
        MapDrawSlowLayer2LowerRowStrip();
        corner_on(layer2_map_corner + 1, LAST_ROW);
        layers = rd8(lower_edge_new);
    }
    if (layers & LAYER_3) {
        MapDrawLayer3LowerRowStrip();
        corner_on(layer3_map_corner + 1, LAST_ROW);
    }
}

/*
 * @routine C0:98C1 MapDrawUpperEdge
 * WHAT IT DOES: Draws the new upper row of each layer that needs one.
 * HOW: The notes the scrolling made say which layers; each drawn one's corner in the ring of video memory
 * goes back by one row.
 * WAITS: no.
 * Entry: the notes. Exit: nothing.
 */
void MapDrawUpperEdge(void)
{
    u8 layers = rd8(upper_edge_new);

    if (layers & LAYER_1) {
        MapDrawLayer1UpperRowStrip();
        corner_back(layer1_map_row, LAST_ROW);
        layers = rd8(upper_edge_new);
    }
    if (layers & LAYER_2) {
        MapDrawLayer2UpperRowStrip();
        corner_back(layer2_map_corner + 1, LAST_ROW);
        layers = rd8(upper_edge_new);
    }
    if (layers & LAYER_3) {
        MapDrawLayer3UpperRowStrip();
        corner_back(layer3_map_corner + 1, LAST_ROW);
    }
}

/*
 * @routine C0:98F2 MapDrawUpperEdgeSlow
 * WHAT IT DOES: Draws the new upper row of each layer that needs one, on a map where layer 2 goes at half the
 * speed.
 * HOW: The notes the scrolling made say which layers; each drawn one's corner in the ring of video memory
 * goes back by one row.
 * WAITS: no.
 * Entry: the notes. Exit: nothing.
 */
void MapDrawUpperEdgeSlow(void)
{
    u8 layers = rd8(upper_edge_new);

    if (layers & LAYER_1) {
        MapDrawLayer1UpperRowStrip();
        corner_back(layer1_map_row, LAST_ROW);
        layers = rd8(upper_edge_new);
    }
    if (layers & LAYER_2) {
        MapDrawSlowLayer2UpperRowStrip();
        corner_back(layer2_map_corner + 1, LAST_ROW);
        layers = rd8(upper_edge_new);
    }
    if (layers & LAYER_3) {
        MapDrawLayer3UpperRowStrip();
        corner_back(layer3_map_corner + 1, LAST_ROW);
    }
}
