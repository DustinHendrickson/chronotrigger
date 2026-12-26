/* The craft scene as it moves: the scroll of the ground, the line tables that follow the craft, the round
   window and the starts of the lines' scales. */
#include "ct.h"

enum {
    GROUND_SPAN = 0x0400,           /* the mode 7 picture is this many dots wide and high */
    BAND_TOP_LINE = 0xA7,           /* the band the craft moves in begins here */
    FADE_KIND = 0x40,
    SCALE_RISES = 0xE8E8,           /* what the line builder runs to go on: the scale up by two, or down */
    SCALE_FALLS = 0xCACA
};

/* A scroll or centre register takes its two bytes one after the other. */
static void write_twice(u32 reg, u32 place)
{
    wr8(reg, rd8(place));
    wr8(reg, rd8(place + 1));
}

/* Moves a scroll place on and keeps it on the picture. Coming in from below, the carry of the test makes it
   one dot too far. */
static u16 scroll_on(u16 place, bool carry)
{
    u16 moved = add16(place, rd16(ground_nearness), &carry);

    if (!((u16)(moved - GROUND_SPAN) & 0x8000)) {
        return (u16)(moved - GROUND_SPAN);
    }
    if (moved & 0x8000) {
        return (u16)(moved + GROUND_SPAN + 1);
    }
    return moved;
}

/*
 * @routine 7E:7BF2 SceneCraftOpenLines
 * WHAT IT DOES: Opens the bands of the ground's line table a little further each frame, until they have their
 * full height.
 * HOW: Changes the line counts in the table itself. First one band shrinks to two lines while two others
 * grow; when it has got there the next pair goes on, and the transfer is pointed behind the band that is used
 * up.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneCraftOpenLines(void)
{
    if (rd8(craft_opening_above) != 2) {
        dec8(craft_opening_above);
        dec8(craft_opening_above);
        inc8(craft_opening_grows);
        inc8(craft_opening_grows);
        inc8(craft_opening_grows_slowly);
        return;
    }
    if (rd8(craft_opening_shown) == 0x1E) {
        return;
    }
    inc8(craft_opening_shown);
    inc8(craft_opening_shown);
    dec8(craft_opening_middle);
    dec8(craft_opening_middle);
    inc8(craft_opening_grows);
    inc8(craft_opening_grows);
    wr16(A1T0L, PTR(craft_opening_middle));
}

/*
 * @routine 7E:7F12 SceneCraftScrollAcross
 * WHAT IT DOES: Scrolls the ground across by the object's speed. Nothing is known to reach it.
 * HOW: The place stays between 0 and 1023, and the point the picture turns about follows half a screen on.
 * When it comes in from below it lands one dot too far, by a carry that is not cleared.
 * WAITS: no.
 * Entry: carry goes into the first sum. Exit: nothing.
 */
void SceneCraftScrollAcross(bool carry)
{
    u16 place = scroll_on(rd16(view_scroll_x), carry);

    wr16(view_scroll_x, place);
    wr16(view_centre_x, (u16)(place + 0x80));
}

/*
 * @routine 7E:7F35 SceneCraftScrollDown
 * WHAT IT DOES: Scrolls the ground down by the object's speed. Nothing is known to reach it.
 * HOW: As the routine for across, but the point the picture turns about lies 129 dots back.
 * WAITS: no.
 * Entry: carry goes into the first sum. Exit: nothing.
 */
void SceneCraftScrollDown(bool carry)
{
    u16 place = scroll_on(rd16(view_scroll_y), carry);

    wr16(view_scroll_y, place);
    wr16(view_centre_y, (u16)(place - 0x81));
}

/*
 * @routine 7E:7F58 SceneCraftSetBand
 * WHAT IT DOES: Fits the line tables to the height the craft flies at.
 * HOW: The craft's row gives the count of the lines below it and the count of the band's own lines, which
 * stands in three tables. The craft's column gives the scroll of the band.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneCraftSetBand(void)
{
    u8 row, lines;

    wr8(craft_band_scroll_y, (u8)(0xFF - rd8(scene_work_46)));
    row = rd8(scene_work_46);
    lines = (u8)(row - BAND_TOP_LINE);
    wr8(craft_band_lines_2, lines);
    wr8(craft_band_lines_3, lines);
    wr8(craft_band_lines_1, lines);
    wr16(craft_band_scroll_x, (u16)(0x0100 - rd16(object_b_work_02) - (row < BAND_TOP_LINE)));
}

/*
 * @routine 7E:7FC4 SceneCraftTakeSize
 * WHAT IT DOES: Makes the round window as large as the craft has been drawn.
 * HOW: Copies the size the drawing routine has worked out.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneCraftTakeSize(void)
{
    wr16(object_b_work_0c, rd16(craft_window_size));
}

/*
 * @routine 7E:7FCB SceneCraftRoundWindow
 * WHAT IT DOES: Cuts the craft out of the picture with a round window that follows it.
 * HOW: The circle routine makes the edges for a circle in the corner of the screen. The line tables get the
 * lines above the circle and its height, twice the size. Then the edges are moved to the craft's column and
 * stop at the left end of the screen; the right edge is always the screen's.
 * WAITS: no.
 * Entry: y a register that is handed on. Exit: y, or 0 when edges were moved.
 */
u16 SceneCraftRoundWindow(u16 y)
{
    u16 left, words, at = 0;
    bool carry;
    u8 size, lines;

    size = rd8(object_b_work_0c);
    wr8(window_shape_work_54, size);
    wr8(window_shape_work_50, size);
    wr8(window_shape_work_52, size);
    SystemCircleWindow(0x80);
    lines = rd8(object_b_work_04);
    lines = (u8)(lines - rd8(object_b_work_0c) - 1);
    wr8(craft_window_above_1, lines);
    wr8(craft_window_above_2, lines);
    lines = (u8)(rd8(object_b_work_0c) << 1);
    wr8(craft_window_lines_2, lines);
    wr8(craft_window_lines_1, lines | 0x80);
    words = (u16)(rd16(object_b_work_0c) + 1);
    carry = (words & 0x8000) != 0;
    words = (u16)(words << 1);
    if (words == 0) {
        return y;
    }
    do {
        left = rd16(craft_window_edges + at) & 0xFF;
        left = add16(left, rd16(object_b_work_02), &carry);
        if (left & 0x8000) {
            left = 0;
        }
        wr16(craft_window_edges_shown + at, left | 0xFF00);
        at = (u16)(at + 2);
        words--;
    } while (words != 0);
    return 0;
}

/*
 * @routine 7E:801F SceneCraftGroundScales
 * WHAT IT DOES: Gives the builder of the lines' scales its start for the ground in perspective.
 * HOW: The builder stops at the line whose number is written into its instruction. The first scale is the
 * first byte of the curve that was made at the start of the scene.
 * WAITS: no.
 * Entry: nothing. Exit: x the first scale, y the first line's offset.
 */
struct r_x16_y16 SceneCraftGroundScales(void)
{
    u8 scale;

    wr16(scales_last_line, 0x0318);
    wr16(WMADDL, 0xE260);
    wr8(WMADDH, 0x7E);
    scale = rd8(WMDATA);
    return (struct r_x16_y16){ scale, 0x0068 };
}

/*
 * @routine 7E:8042 SceneCraftSkyScales
 * WHAT IT DOES: Gives the builder of the lines' scales its start for the scene's first picture: the lines of
 * the upper part in one frame, those of the lower part in the next.
 * HOW: On odd frames the scale falls by two a line from 255 and the upper part ends at line 112; the object
 * also counts on. On even frames it rises by two from 32, from line 128 down to where the craft is.
 * WAITS: no.
 * Entry: nothing. Exit: x the first scale, y the first line's offset.
 */
struct r_x16_y16 SceneCraftSkyScales(void)
{
    if (inc16(scene_work_44) & 1) {
        wr16(next_line_opcode, SCALE_FALLS);
        inc16(view_backdrop_scroll);
        wr16(scales_last_line, 0x01C0);
        return (struct r_x16_y16){ 0x00FF, 0x0000 };
    }
    wr16(next_line_opcode, SCALE_RISES);
    wr16(scales_last_line, (u16)(rd16(scene_work_46) << 2));
    return (struct r_x16_y16){ 0x0020, 0x0200 };
}

/*
 * @routine 7E:81C4 SceneCraftShowScroll
 * WHAT IT DOES: Puts the ground's scroll and the point it turns about into the picture registers.
 * HOW: Each register takes its two bytes one after the other.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneCraftShowScroll(void)
{
    write_twice(BG1HOFS, view_scroll_x);
    write_twice(BG1VOFS, view_scroll_y);
    write_twice(M7X, view_centre_x);
    write_twice(M7Y, view_centre_y);
}

/*
 * @routine 7E:81F1 SceneCraftDriftScroll
 * WHAT IT DOES: Scrolls the ground down three dots a frame.
 * HOW: The carry it is entered with is added too.
 * WAITS: no.
 * Entry: carry goes into the sum. Exit: nothing.
 */
void SceneCraftDriftScroll(bool carry)
{
    wr16(view_scroll_y, (u16)(rd16(view_scroll_y) + 3 + carry));
}

/*
 * @routine 7E:81FB SceneCraftDriftCentre
 * WHAT IT DOES: Moves the point the ground turns about up three dots. Nothing is known to reach it.
 * HOW: The carry it is entered with is added too.
 * WAITS: no.
 * Entry: carry goes into the sum. Exit: nothing.
 */
void SceneCraftDriftCentre(bool carry)
{
    wr16(view_centre_y, (u16)(rd16(view_centre_y) - 3 + carry));
}

/*
 * @routine 7E:82F5 SceneCraftStartFade
 * WHAT IT DOES: Starts the change of the background's colors that opens the craft scene, and does its first
 * step.
 * HOW: Fills the first of the slots the color effects work from.
 * WAITS: no.
 * Entry: page the direct page of the object whose script asks. Exit: the Y register as the color effects left
 * it.
 */
u16 SceneCraftStartFade(u16 page)
{
    wr8(colour_effect_kind, FADE_KIND);
    wr16(colour_effect_first, 0x2020);
    wr16(colour_effect_speed, 0x0001);
    wr16(colour_effect_wait, 0x0001);
    wr16(colour_effect_from, 0x00FF);
    return SceneRunSoundSystem(0x7E, page);
}

/*
 * @routine 7E:831F SceneCraftStartTwoFades
 * WHAT IT DOES: Starts two changes of colors at once, those of the background and those of the sprites, and
 * does their first step.
 * HOW: Fills the first two of the slots the color effects work from.
 * WAITS: no.
 * Entry: page the direct page of the object whose script asks. Exit: the Y register as the color effects left
 * it.
 */
u16 SceneCraftStartTwoFades(u16 page)
{
    wr8(colour_effect_kind, FADE_KIND);
    wr8(colour_effect_2_kind, FADE_KIND);
    wr16(colour_effect_first, 0x4080);
    wr16(colour_effect_2_first, 0x3050);
    wr16(colour_effect_speed, 0x0008);
    wr16(colour_effect_2_speed, 0x0008);
    wr16(colour_effect_wait, 0x0001);
    wr16(colour_effect_2_wait, 0x0001);
    wr16(colour_effect_from, 0xFF00);
    wr16(colour_effect_2_from, 0xFF00);
    return SceneRunSoundSystem(0x7E, page);
}
