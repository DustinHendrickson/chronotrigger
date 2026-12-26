/* Where the view has to stop: at the map's limits, and while the leader is away from the middle of the
   screen. */
#include "ct.h"

enum {
    MIDDLE_X = 0x80,            /* the leader's place on the screen when the view goes along with it */
    MIDDLE_Y = 0x88,
    TILE = 0x10
};

/*
 * @routine C0:99DE MapViewStepAtLimits
 * WHAT IT DOES: Takes away the part of the frame's step that the view must not make.
 * HOW: The whole pixels of each half of the step go to one of four tests; when the test says so, that half of
 * the step is cleared. A step down that was cleared runs on into the test for a step up, with what the first
 * test left in the register: an oversight that can only clear the same half once more.
 * WAITS: no.
 * Entry: the step. Exit: nothing.
 */
void MapViewStepAtLimits(void)
{
    u8 step = rd8(frame_step_x);

    if (step != 0) {
        bool stop = (step & 0x80) ? MapViewStopsLeft((u8)(-step) >> 4) : MapViewStopsRight(step >> 4);

        if (stop) {
            wr8(frame_step_x, 0);
        }
    }
    step = rd8(frame_step_y);
    if (step == 0) {
        return;
    }
    if (!(step & 0x80)) {
        struct r_a8_c down = MapViewStopsDown(step >> 4);

        if (!down.c) {
            return;
        }
        wr8(frame_step_y, 0);
        step = down.a;
    }
    if (MapViewStopsUp((u8)(-step) >> 4)) {
        wr8(frame_step_y, 0);
    }
}

/*
 * @routine C0:9A1F MapViewStopsDown
 * WHAT IT DOES: Tells whether the view must not go down.
 * HOW: Past the lower limit it must not. In the limit's own tile it must not go beyond the tile's end. Above
 * it, it waits until the leader has come down to the middle of the screen.
 * WAITS: no.
 * Entry: a = the pixels to go. Exit: c = true if the view must stay; a is what the last compare had in hand.
 */
struct r_a8_c MapViewStopsDown(u8 a)
{
    u8 row;

    wr8(layer_scratch_column, a);
    row = rd8(view_bottom) >> 1;
    a = rd8(scroll_limit_bottom);
    if (row > a) {
        return (struct r_a8_c){ row, true };
    }
    if (row == a) {
        u8 pixel = rd8(layer1_pixel_y);

        pixel = (u8)(pixel + rd8(layer_scratch_column));
        return (struct r_a8_c){ pixel, pixel >= TILE };
    }
    return (struct r_a8_c){ MIDDLE_Y, MIDDLE_Y >= rd8(object_screen_y + rd16(leader_object)) };
}

/*
 * @routine C0:9A3D MapViewStopsUp
 * WHAT IT DOES: Tells whether the view must not go up.
 * HOW: Before the upper limit it must not. In the limit's own tile it must not go beyond the tile's
 * beginning. Below it, it waits until the leader has come up to the middle of the screen.
 * WAITS: no.
 * Entry: a = the pixels to go. Exit: true if the view must stay.
 */
bool MapViewStopsUp(u8 a)
{
    u8 limit, row;

    wr8(layer_scratch_row, a);
    wr8(layer_scratch_column, rd8(view_top) >> 1);
    limit = rd8(scroll_limit_top);
    row = rd8(layer_scratch_column);
    if (limit > row) {
        return true;
    }
    if (limit == row) {
        u8 pixel = rd8(layer1_pixel_y);

        return ((u8)(pixel - rd8(layer_scratch_row)) & 0x80) != 0;
    }
    return rd8(object_screen_y + rd16(leader_object)) >= MIDDLE_Y;
}

/*
 * @routine C0:9A60 MapViewStopsRight
 * WHAT IT DOES: Tells whether the view must not go right.
 * HOW: As for down, with the right limit and the columns.
 * WAITS: no.
 * Entry: a = the pixels to go. Exit: true if the view must stay.
 */
bool MapViewStopsRight(u8 a)
{
    u8 column, limit;

    wr8(layer_scratch_column, a);
    column = rd8(view_right) >> 1;
    limit = rd8(scroll_limit_right);
    if (column > limit) {
        return true;
    }
    if (column == limit) {
        u8 pixel = rd8(layer1_pixel_x);

        pixel = (u8)(pixel + rd8(layer_scratch_column));
        return pixel >= TILE;
    }
    return MIDDLE_X >= rd8(object_screen_x + rd16(leader_object));
}

/*
 * @routine C0:9A7E MapViewStopsLeft
 * WHAT IT DOES: Tells whether the view must not go left.
 * HOW: As for up, with the left limit and the columns.
 * WAITS: no.
 * Entry: a = the pixels to go. Exit: true if the view must stay.
 */
bool MapViewStopsLeft(u8 a)
{
    u8 limit, column;

    wr8(layer_scratch_row, a);
    wr8(layer_scratch_column, rd8(view_left) >> 1);
    limit = rd8(scroll_limit_left);
    column = rd8(layer_scratch_column);
    if (limit > column) {
        return true;
    }
    if (limit == column) {
        u8 pixel = rd8(layer1_pixel_x);

        return ((u8)(pixel - rd8(layer_scratch_row)) & 0x80) != 0;
    }
    return rd8(object_screen_x + rd16(leader_object)) >= MIDDLE_X;
}
