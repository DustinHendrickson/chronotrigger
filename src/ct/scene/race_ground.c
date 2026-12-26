/* The bike race's road: how the view swings, and where the road, the hills and the sky stand on the screen.
   */
#include "ct.h"

enum {
    MOST_SWING = 12,            /* how far a held button can build up the swing of the view */
    BUTTON_R = 0x0010,
    BUTTON_L = 0x0020,
    /* what the road's line builder runs to go on to the next line */
    STEP_ONE_LINE = 0xE8EA      /* a pause and a step of one */
};

/* The swing grows by one a frame while the button is held, up to the most, and dies away by one when not. */
static void swing(u32 place, bool held)
{
    u16 force = rd16(place);

    if (held) {
        force++;
        if (!((u16)(force - MOST_SWING) & 0x8000)) {
            force = MOST_SWING;
        }
    } else if (force != 0) {
        force--;
    }
    wr16(place, force);
}

/* A scroll or centre register takes its two bytes one after the other. */
static void write_twice(u32 reg, u32 place)
{
    wr8(reg, rd8(place));
    wr8(reg, rd8(place + 1));
}

/* A number from the sine table times the length of the view, whole part. */
static u16 along_view(u16 part)
{
    wr16(object_a_scratch, part);
    wr16(object_a_scratch + 2, rd16(view_scroll_y));
    SceneMultiplySignedWords(0x0A00);
    return rd16(object_a_scratch + 5);
}

/*
 * @routine 7E:43B8 SceneRaceSwingRight
 * WHAT IT DOES: Builds up the turn of the race's view while the R button is held, and lets it die away after.
 * HOW: One step a frame, 0 to 12.
 * WAITS: no.
 * Entry: buttons the held buttons. Exit: nothing; the caller's buttons are kept.
 */
void SceneRaceSwingRight(u16 buttons)
{
    swing(swing_right, (buttons & BUTTON_R) != 0);
}

/*
 * @routine 7E:43D5 SceneRaceSwingLeft
 * WHAT IT DOES: Builds up the turn of the race's view the other way while the L button is held, and lets it
 * die away after.
 * HOW: One step a frame, 0 to 12.
 * WAITS: no.
 * Entry: buttons the held buttons. Exit: nothing; the caller's buttons are kept.
 */
void SceneRaceSwingLeft(u16 buttons)
{
    swing(swing_left, (buttons & BUTTON_L) != 0);
}

/*
 * @routine 7E:43F2 SceneRaceShowScroll
 * WHAT IT DOES: Puts the race's view on the screen: the point the road turns about, and the places of the two
 * layers behind it.
 * HOW: Writes the registers a byte at a time, then copies the road's own two scroll places to where the line
 * table for the scroll registers reads them.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceShowScroll(void)
{
    write_twice(M7X, road_centre_x);
    write_twice(M7Y, road_centre_y);
    write_twice(BG2HOFS, far_layer_x);
    write_twice(BG3HOFS, near_layer_x);
    write_twice(BG3VOFS, near_layer_y);
    wr16(road_scroll_shown, rd16(road_scroll));
    wr16(road_scroll_shown + 4, rd16(road_scroll + 4));
    wr16(road_scroll_shown + 2, rd16(road_scroll + 2));
    wr16(road_scroll_shown + 6, rd16(road_scroll + 6));
}

/*
 * @routine 7E:4447 SceneRacePlaceView
 * WHAT IT DOES: Works out, from the way the view faces, where the road's centre and the two layers behind it
 * stand.
 * HOW: The view's length times the cosine and the sine of its direction gives the offset of the point looked
 * at. The layers scroll by the direction itself, the nearest at full speed, the next at half and the last at
 * a quarter; their height follows the horizon.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneRacePlaceView(void)
{
    u16 heading, line, scroll;
    struct r_a16_c_n part;

    heading = rd16(view_angle);
    part = SceneCosine(heading);
    wr16(view_offset_y, along_view(part.a));
    heading = rd16(view_angle);
    part = SceneSine(heading);
    wr16(view_offset_x, along_view(part.a));

    line = (u16)(0x17 - rd16(horizon_line_or_title_wave));
    wr16(road_scroll + 2, line);
    wr16(near_layer_y, (u16)(line - 2));

    scroll = (u16)-rd16(view_angle);
    wr16(road_scroll, scroll);
    wr16(near_layer_x, scroll >> 1);
    wr16(far_layer_x, scroll >> 2);
}

/*
 * @routine 7E:449C SceneRaceScrollBackdrop
 * WHAT IT DOES: Moves the layers behind the road by how far the bikes have come, for the view after the race
 * is lost.
 * HOW: Middle bytes of the bikes' mean place over four, half the road's scroll and $88 are taken from the
 * base scroll. The far layers go at a quarter of it, and at three eighths. The odd bits shifted out are
 * carried into the sums.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceScrollBackdrop(void)
{
    u16 road, sum, scroll;
    bool c;

    wr16(scene_scratch, rd16(bikes_middle + 1) >> 2);
    road = rd16(view_scroll_x);
    c = road & 1;
    sum = add16(road >> 1, rd16(scene_scratch), &c);
    sum = add16(sum, 0x0088, &c);
    wr16(scene_scratch, (u16)-sum);
    scroll = rd16(scene_scratch);
    scroll = (u16)(scroll + rd16(backdrop_base));
    wr16(road_scroll, scroll);
    wr16(far_layer_x, scroll >> 2);
    scroll = rd16(road_scroll);
    wr16(scene_scratch, scroll >> 2);
    c = (scroll >> 2) & 1;
    wr16(near_layer_x, add16(scroll >> 3, rd16(scene_scratch), &c));
}

/*
 * @routine 7E:45B0 SceneRaceRoadStart
 * WHAT IT DOES: Says where on the screen the race's road begins, before its lines are worked out.
 * HOW: The horizon is at least line 1; each line has 4 bytes in the table. It also puts in place the
 * instruction that takes the line builder from one line to the next: one line at a time, or, when the view
 * asks for it, a branch to the short way that is kept in a table.
 * WAITS: no.
 * Entry: nothing. Exit: x the nearness of the first line, y its place in the line table.
 */
struct r_x16_y16 SceneRaceRoadStart(void)
{
    u16 horizon = rd16(horizon_line_or_title_wave);
    u16 nearness;

    if (horizon < 1) {
        horizon = 1;
        wr16(horizon_line_or_title_wave, horizon);
    }
    nearness = rd16(ground_nearness);
    if (rd16(matrix_b_or_line_step) != 0) {
        wr16(next_line_opcode, rd16(short_way_opcode));
    } else {
        wr16(next_line_opcode, STEP_ONE_LINE);
    }
    return (struct r_x16_y16){ nearness, (u16)(horizon << 2) };
}
