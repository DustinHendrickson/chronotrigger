/* The view of the ending flight, and of the craft scene before it: when the ground's line tables are made
   anew, where the ground scrolls to and turns about, and how these get into the picture registers. */
#include "ct.h"

/* A scroll, centre or scale register takes its two bytes one after the other. */
static void write_twice(u32 reg, u32 place)
{
    wr8(reg, rd8(place));
    wr8(reg, rd8(place + 1));
}

/* Notes a number the view depends on if it is not the one last shown. Once one has changed, those after it
   are noted without being compared. */
static bool note_change(u32 now, u32 shown, bool changed)
{
    u16 value = rd16(now);

    if (!changed && value == rd16(shown)) {
        return false;
    }
    wr16(shown, value);
    return true;
}

/* A number from the sine table times the length of the view, whole part. */
static u16 along_view(u16 wave)
{
    wr16(object_a_scratch, wave);
    wr16(object_a_scratch + 2, rd16(view_length));
    SceneMultiplySignedWords(0x0A00);
    return rd16(object_a_scratch + 5);
}

/* Two colors change places. */
static void swap_colors(u32 one, u32 other)
{
    u16 first = rd16(one);
    u16 second = rd16(other);

    wr16(one, second);
    wr16(other, first);
}

/*
 * @routine 7E:82D1 SceneCraftRefreshView
 * WHAT IT DOES: Makes the ground's line tables anew when the view has changed. Nothing is known to reach it.
 * HOW: Compares the scale, the angle and the horizon with those the tables were last made for; when one
 * differs, it and those after it are noted and the table maker runs.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneCraftRefreshView(void)
{
    bool changed;

    changed = note_change(view_size, shown_view_size, false);
    changed = note_change(view_angle, shown_view_angle, changed);
    changed = note_change(view_backdrop_scroll, shown_horizon, changed);
    if (changed) {
        SceneGroundBuild();
    }
}

/*
 * @routine 7E:8E88 SceneFlightShowScroll
 * WHAT IT DOES: Scrolls the second layer down to the object's place in the last part of the ending flight.
 * HOW: Writes the register a byte at a time.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightShowScroll(void)
{
    write_twice(BG2VOFS, view_scroll_y);
}

/*
 * @routine 7E:9080 SceneFlightSetHorizon
 * WHAT IT DOES: Puts the horizon at the line the object asks for, in every line table that is split there.
 * HOW: A table counts at most 127 lines at once, so the number goes in as two halves; the second has the odd
 * line.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightSetHorizon(void)
{
    u8 line = rd8(horizon_line_or_title_wave);
    u8 half = line >> 1;

    wr8(horizon_table_1_upper, half);
    wr8(horizon_table_4_upper, half);
    wr8(horizon_table_3_upper, half);
    wr8(split_layers_upper, half);
    half = (u8)(half + (line & 1));
    wr8(horizon_table_4_lower, half);
    wr8(horizon_table_1_lower, half);
    wr8(horizon_table_3_lower, half);
    wr8(split_layers_lower, half);
}

/*
 * @routine 7E:90C1 SceneFlightFlyOn
 * WHAT IT DOES: Moves the ground on under the flight by the flyer's speed.
 * HOW: The place stays between 0 and 1023, the size of the map.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightFlyOn(void)
{
    u16 place = rd16(view_scroll_y);

    wr16(view_scroll_y, (u16)(place + rd16(object_b_speed)) & 0x03FF);
}

/*
 * @routine 7E:9702 SceneFlightTakeColors
 * WHAT IT DOES: Shows the first set of the landscape's colors at once, without a fade.
 * HOW: Copies them over the colors in use, one byte more than the 256 there are.
 * WAITS: no.
 * Entry: nothing. Exit: the address behind what was copied.
 */
u16 SceneFlightTakeColors(void)
{
    move_up(shown_palettes, AT(0x7E, VER(0xC995, 0xC8AD)), 0x0101);
    return PTR(shown_palettes) + 0x0101;
}

/*
 * @routine 7E:9ABD SceneFlightRefreshView
 * WHAT IT DOES: Makes the ground's line tables anew when the view of the ending flight has changed.
 * HOW: Compares the scale, the angle, the horizon and the start of the scales with those the tables were last
 * made for; when one differs, it and those after it are noted and the table maker runs. In the parts where
 * the whole picture turns, one set of turning numbers is worked out instead.
 * WAITS: no.
 * Entry: y a register that is handed on. Exit: y, or what the table maker left in it.
 */
u16 SceneFlightRefreshView(u16 y)
{
    bool changed;

    if (rd16(flyer_is_large) != 0) {
        ScenePictureMatrix();
        return y;
    }
    changed = note_change(view_size, shown_view_size, false);
    changed = note_change(view_angle, shown_view_angle, changed);
    changed = note_change(horizon_line_or_title_wave, shown_horizon, changed);
    changed = note_change(ground_nearness, shown_nearness, changed);
    return changed ? SceneGroundBuild() : y;
}

/*
 * @routine 7E:9AF3 SceneFlightPlaceView
 * WHAT IT DOES: Works out where the ground scrolls to and which point it turns about, so that the view goes
 * round the place it looks from.
 * HOW: The length of the view times the cosine and the sine of the angle is added to the object's place; the
 * point to turn about lies half a screen across and a whole one down from there.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightPlaceView(void)
{
    u16 place;

    wr16(view_length, rd16(object_b_work_0c));
    wr16(flight_offset_y, along_view(SceneCosine(rd16(view_angle)).a));
    wr16(flight_offset_x, along_view(SceneSine(rd16(view_angle)).a));
    place = rd16(view_scroll_x);
    place = (u16)(place + rd16(flight_offset_x));
    wr16(scene_buffer_two, place);
    wr16(flight_centre_x, (u16)(place + 0x0080));
    place = rd16(view_scroll_y);
    place = (u16)(place + rd16(flight_offset_y));
    wr16(flight_scroll_y, place);
    wr16(flight_centre_y, (u16)(place + 0x00E0));
}

/*
 * @routine 7E:9B46 SceneFlightScales
 * WHAT IT DOES: Gives the builder of the lines' scales its start for the landscape of the ending flight.
 * HOW: The first line is the one over the horizon, four bytes a line; the first scale is the object's.
 * WAITS: no.
 * Entry: nothing. Exit: x the first scale, y the first line's offset.
 */
struct r_x16_y16 SceneFlightScales(void)
{
    u16 line = (u16)((u16)(rd16(horizon_line_or_title_wave) - 1) << 2);

    return (struct r_x16_y16){ rd16(ground_nearness), line };
}

/*
 * @routine 7E:9D45 SceneFlightTurnGlitter
 * WHAT IT DOES: Turns the ending flight's view a step a frame, and lets the ground glitter.
 * HOW: Goes on into the routine that changes the colors.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightTurnGlitter(void)
{
    dec16(view_angle);
    SceneFlightGlitter();
}

/*
 * @routine 7E:9D48 SceneFlightGlitter
 * WHAT IT DOES: Lets the ground glitter: every eighth frame four pairs of colors change places.
 * HOW: First among the colors in use, then the same pairs among the colors a fade leads to.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightGlitter(void)
{
    if (rd16(frame_count) & 7) {
        return;
    }
    swap_colors(shown_palettes + 40, shown_palettes + 42);
    swap_colors(shown_palettes + 34, shown_palettes + 36);
    swap_colors(shown_palettes + 26, shown_palettes + 90);
    swap_colors(shown_palettes + 28, shown_palettes + 92);
    swap_colors(screen_palettes + 40, screen_palettes + 42);
    swap_colors(screen_palettes + 34, screen_palettes + 36);
    swap_colors(screen_palettes + 26, screen_palettes + 90);
    swap_colors(screen_palettes + 28, screen_palettes + 92);
}

/*
 * @routine 7E:9DB2 SceneFlightDriftAcross
 * WHAT IT DOES: Counts a place on by two and moves the ground across by one dot a frame. Nothing is known to
 * reach it.
 * HOW: Three words are counted up.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightDriftAcross(void)
{
    inc16(drift_count);
    inc16(drift_count);
    inc16(view_scroll_x);
}

/*
 * @routine 7E:9DBC SceneFlightShowView
 * WHAT IT DOES: Puts the ending flight's view on the screen: the point the ground turns about at once, the
 * scroll places into the tables the line transfers read.
 * HOW: The sky's scroll goes against the angle and the horizon. In the parts where the whole picture turns,
 * the point lies half a screen from the object's place and a routine shared with another scene writes all the
 * registers.
 * WAITS: no; it runs in the vertical blank.
 * Entry: carry goes into the first sum of those parts. Exit: nothing.
 */
void SceneFlightShowView(bool carry)
{
    if (rd8(flyer_is_large) != 0) {
        wr16(view_centre_x, add16(rd16(view_scroll_x), 0x0080, &carry));
        wr16(view_centre_y, add16(rd16(view_scroll_y), 0x0080, &carry));
        ScenePictureShow();
        return;
    }
    write_twice(M7X, flight_centre_x);
    write_twice(M7Y, flight_centre_y);
    wr16(line_scroll_ground_x, rd16(scene_buffer_two));
    wr16(line_scroll_ground_y, rd16(flight_scroll_y));
    wr16(line_scroll_sky_x, (u16)-rd16(view_angle));
    wr16(rival_request_or_sky_scroll_y, (u16)(0x0027 - rd16(horizon_line_or_title_wave)));
}

/*
 * @routine 7E:9E19 SceneFlightShowGroundAndSky
 * WHAT IT DOES: Puts the scroll of the second layer and then the whole ground on the screen.
 * HOW: Also hands the ground's scroll to the table the line transfers read. Goes on into the routine for the
 * ground.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightShowGroundAndSky(void)
{
    write_twice(BG2HOFS, view_backdrop_scroll);
    wr16(line_scroll_ground_x, rd16(view_scroll_x));
    SceneFlightShowGround();
}

/*
 * @routine 7E:9E2B SceneFlightShowGround
 * WHAT IT DOES: Puts a ground that is scaled but not turned on the screen: scale, the point it is scaled
 * about, and scroll.
 * HOW: The two numbers that would turn it are zero; the scale is the same across and down.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightShowGround(void)
{
    wr8(M7B, 0);
    wr8(M7B, 0);
    wr8(M7C, 0);
    wr8(M7C, 0);
    write_twice(M7A, view_size);
    write_twice(M7D, view_size);
    write_twice(M7X, view_centre_x);
    write_twice(M7Y, view_centre_y);
    write_twice(BG1HOFS, view_scroll_x);
    write_twice(BG1VOFS, view_scroll_y);
}
