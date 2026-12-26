/* What the ending flight's scripts work with: the names shown over the picture, the changes of the
   landscape's colors, the course of the flyer, its sway, and the light that opens at the end. */
#include "ct.h"

enum {
    COLORS_ONE = VER(0xC995, 0xC8AD),
    COLORS_TWO = VER(0xCA95, 0xC9AD),
    COLORS_THREE = VER(0xCB95, 0xCAAD),
    NAMES_END = VER(0xAB1A, 0xAAAA),        /* behind the last of the names */
    LIST_STANDING = VER(0xA1A1, 0xA131),
    LIST_AT_LIGHT = VER(0xA1E2, 0xA172),
    FULL_BRIGHTNESS = 0x0F,
    LIGHT_OPEN = 0x0390,                    /* how far the corners of the light go, in quarters of a line */
    SCREEN_EDGE = 0xFF
};

/* Whether a number has not yet come to the other. */
static bool is_before(u16 number, u16 goal)
{
    return ((u16)(number - goal) & 0x8000) != 0;
}

/* A number from the sine table times the sway's strength, the sign kept apart from the multiplication. */
static u16 times_sway(struct r_a16_c_n wave)
{
    u16 part;

    wr16(scene_scratch, wave.n ? (u16)-wave.a : wave.a);
    wr16(scene_scratch + 2, rd16(rival_screen_x_or_sway_strength));
    SceneMultiply(0x0000);
    part = rd16(scene_scratch + 5);
    return wave.n ? (u16)-part : part;
}

/* A number from the sine table times the radius of the flyer's course, before the last shifts. */
static u16 along_course(u16 wave)
{
    wr16(object_b_scratch, wave);
    wr16(object_b_scratch + 2, rd16(object_b_speed));
    SceneMultiplySignedWords(0x0B00);
    return rd16(object_b_scratch + 5);
}

/*
 * @routine 7E:98F6 SceneFlightFadeToColorsOne
 * WHAT IT DOES: Lets the landscape go over into its first set of colors.
 * HOW: Goes on into the routine that starts such a change.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightFadeToColorsOne(void)
{
    SceneFlightFadeToColors(COLORS_ONE);
}

/*
 * @routine 7E:98FB SceneFlightFadeToColorsTwo
 * WHAT IT DOES: Lets the landscape go over into its second set of colors.
 * HOW: Goes on into the routine that starts such a change.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightFadeToColorsTwo(void)
{
    SceneFlightFadeToColors(COLORS_TWO);
}

/*
 * @routine 7E:9900 SceneFlightFadeToColorsThree
 * WHAT IT DOES: Lets the landscape go over into its third set of colors.
 * HOW: Goes on into the routine that starts such a change.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightFadeToColorsThree(void)
{
    SceneFlightFadeToColors(COLORS_THREE);
}

/*
 * @routine 7E:9903 SceneFlightFadeToColors
 * WHAT IT DOES: Starts the slow change of the first 112 colors in use into another set.
 * HOW: Notes the set, where the colors are, how many, and the 32 steps it takes; a task of the frame does the
 * rest.
 * WAITS: no.
 * Entry: colors where the set lies. Exit: nothing.
 */
void SceneFlightFadeToColors(u16 colors)
{
    wr16(colours_goal, colors);
    wr16(colours_changing, PTR(shown_palettes));
    wr16(colours_steps_left, 0x0020);
    wr16(colours_changing_count, 0x0070);
}

/*
 * @routine 7E:9919 SceneNamesSetPlace
 * WHAT IT DOES: Sets where on the screen the next names begin.
 * HOW: Writes the column and the row the script has given into the instructions of the routine that draws the
 * names.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneNamesSetPlace(void)
{
    wr8(text_column, rd8(names_column));
    wr8(text_line, rd8(scene_work_65));
}

/*
 * @routine 7E:992A SceneFlyerCircle
 * WHAT IT DOES: Lets the flyer go round in a flat oval, and picks the picture that fits its course.
 * HOW: The radius times the sine and the cosine of the angle, added to the middle of the screen; the oval is
 * half as high as it is wide. The picture's angle runs the other way and starts three quarters on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlyerCircle(void)
{
    u16 part;

    part = along_course(SceneSine(rd16(object_b_growing_or_flyer_angle)).a);
    wr16(object_b_work_02, (u16)((part >> 4) + 0x0080));
    part = along_course(SceneCosine(rd16(object_b_growing_or_flyer_angle)).a);
    wr16(object_b_work_04, (u16)((part >> 5) + 0x0070));
    SceneFlyerSetPicture((u16)(0 - rd16(object_b_growing_or_flyer_angle) - 0x0301));
}

/*
 * @routine 7E:997D SceneFlightStarCourse
 * WHAT IT DOES: Turns the direction the flight takes among the stars into the stars' speeds.
 * HOW: A 64th of the sine moves them down and a 64th of the cosine towards the viewer.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightStarCourse(void)
{
    wr16(object_b_work_04, SceneSine(rd16(object_b_growing_or_flyer_angle)).a >> 6);
    wr16(object_b_work_00, SceneCosine(rd16(object_b_growing_or_flyer_angle)).a >> 6);
}

/*
 * @routine 7E:99B5 SceneFlyerSway
 * WHAT IT DOES: Lets the flyer sway a little, across and up and down.
 * HOW: The frame counter gives the angles: up and down goes through the sine at half the speed of across, so
 * the flyer draws an eight. The script sets the strength.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlyerSway(void)
{
    u16 angle = (u16)(rd16(frame_count) << 1);

    wr16(scene_scratch + 14, angle);
    wr16(rival_screen_y_or_sway_x, times_sway(SceneSine((u16)(angle << 1))));
    wr16(rival_speed_or_sway_y, times_sway(SceneCosine(rd16(scene_scratch + 14))));
}

/*
 * @routine 7E:99FA SceneFlightDrawStanding
 * WHAT IT DOES: Draws the picture made of sprites that stands at the left during the last part.
 * HOW: One list of sprites at a fixed place.
 * WAITS: no.
 * Entry: nothing. Exit: the Y register as the sprite routine left it.
 */
u16 SceneFlightDrawStanding(void)
{
    wr16(sprite_offset_x, 0x003C);
    wr16(sprite_offset_y, 0x0090);
    return SceneDrawLargeParts(LIST_STANDING);
}

/*
 * @routine 7E:9A0C SceneFlightOpenLight
 * WHAT IT DOES: Opens the light of the last part: a point runs in from the right, drawing a beam behind it,
 * and then the beam grows until it covers the screen.
 * HOW: The window with four corners is made anew each frame; two corners are at the point and two at the
 * right end of the screen. The heights are kept in quarters of a line. A sprite is drawn at the point while
 * it runs. When the upper right corner is through, the fixed color is cleared and the task ends itself. The
 * ground scrolls in every second field.
 * WAITS: no.
 * Entry: y a register that is handed on, task the offset in the list the loop had saved. Exit: y as the
 * window, the sprite or the rest of the loop left it; drop true at the end: the loop's return address is
 * dropped.
 */
struct r_y16_drop SceneFlightOpenLight(u16 y, u16 task)
{
    u16 value;
    u8 column;

    wr16(window_shape_work_51, 0x7E00);
    wr16(window_shape_work_50, 0xE000);
    wr16(light_corner_4_y, rd16(light_corner_4_height) >> 2);
    wr16(light_corner_3_y, rd16(light_corner_3_height) >> 2);
    wr16(light_corner_2_y, (u16)((rd16(light_corner_2_height) >> 2) + 9));
    wr16(light_corner_1_y, (u16)((rd16(rival_side_or_light_height) >> 2) + 8));
    wr8(colours_changing_count, SCREEN_EDGE);
    wr8(colours_steps_left, SCREEN_EDGE);
    column = rd8(rival_gain_or_light_point_x);
    wr8(colours_goal, column);
    wr8(colours_changing, column);
    SystemFourCornerWindow();
    /* the window routine leaves Y behind the last line it has filled */
    y = (u16)(rd16(window_shape_work_50) + 2);
    y = (u16)(y + (rd16(light_top_line) << 1));
    if (rd16(rival_gain_or_light_point_x) != 0) {
        struct r_a16_y16_c drawn;

        value = rd16(rival_gain_or_light_point_x);
        wr16(sprite_offset_x, (u16)(value - 0x000C));
        value = rd16(rival_side_or_light_height);
        wr16(sprite_offset_y, value >> 2);
        drawn = SceneDrawPartsClipped(LIST_AT_LIGHT, (value & 2) != 0);
        y = drawn.y;
        dec16(rival_gain_or_light_point_x);
        dec16(rival_gain_or_light_point_x);
        value = (u16)(rd16(rival_side_or_light_height) + 4);
        wr16(rival_side_or_light_height, value);
        wr16(light_corner_2_height, value);
    } else {
        value = rd16(rival_side_or_light_height);
        if (is_before(value, LIGHT_OPEN)) {
            wr16(rival_side_or_light_height, (u16)(value + 1));
        }
        value = rd16(light_corner_2_height);
        if (is_before(value, LIGHT_OPEN)) {
            wr16(light_corner_2_height, (u16)(value + 3));
        }
    }
    value = rd16(light_corner_4_height);
    if (!is_before(value, LIGHT_OPEN)) {
        wr16(COLDATA, 0x0000);
        y = SceneEndFrameTask(y, task);
        return (struct r_y16_drop){ y, true };
    }
    wr16(light_corner_4_height, (u16)(value + 1));
    value = rd16(light_corner_3_height);
    if (is_before(value, LIGHT_OPEN)) {
        wr16(light_corner_3_height, (u16)(value + 3));
    }
    if (rd8(STAT78) & 0x80) {
        dec8(view_scroll_y);
    }
    return (struct r_y16_drop){ y, false };
}

/*
 * @routine 7E:9B4F SceneNamesStep
 * WHAT IT DOES: Shows the names of the ending flight one after the other: each is faded in, stands for a
 * while and is faded out, then the screen is free of names for a while.
 * HOW: The script says how many are to come. An odd phase draws the names at the place in the text; its
 * countdown only runs while the screen is fully bright, and the fade out starts 32 frames before its end. An
 * even phase counts the pause and starts the next fade in. The fades are left to the color effects. When the
 * text is at its end the task ends itself.
 * WAITS: no.
 * Entry: y a register that is handed on, task the offset in the list the loop had saved. Exit: y, or what the
 * drawing of the names or the rest of the loop left in it; drop true at the end of the text: the loop's
 * return address is dropped.
 */
struct r_y16_drop SceneNamesStep(u16 y, u16 task)
{
    u16 fade;

    if (rd16(names_to_come) == 0) {
        return (struct r_y16_drop){ y, false };
    }
    if (rd16(names_phase) & 1) {
        struct r_x16_y16 next = SceneTextDraw(rd16(race_points_or_text_place));

        y = next.y;
        if ((rd16(screen_brightness) & 0x0F) != FULL_BRIGHTNESS) {
            return (struct r_y16_drop){ y, false };
        }
        if (dec16(names_frames_left) == 0) {
            dec16(names_to_come);
            inc16(names_phase);
            wr16(names_frames_left, rd16(names_pause));
            if (is_before(next.x, NAMES_END)) {
                wr16(race_points_or_text_place, next.x);
                return (struct r_y16_drop){ y, false };
            }
            y = SceneEndFrameTask(y, task);
            return (struct r_y16_drop){ y, true };
        }
        if (rd16(names_frames_left) != 0x0020) {
            return (struct r_y16_drop){ y, false };
        }
        fade = 0x00FF;
    } else {
        if (dec16(names_frames_left) != 0) {
            return (struct r_y16_drop){ y, false };
        }
        wr16(names_frames_left, rd16(names_time));
        inc16(names_phase);
        fade = 0xFF00;
    }
    wr16(colour_effect_from, fade);
    wr16(colour_effect_kind, 0x0050);
    wr16(colour_effect_first, 0x04F0);
    wr16(colour_effect_speed, 0x0008);
    wr16(colour_effect_wait, 0x0001);
    return (struct r_y16_drop){ y, false };
}

/*
 * @routine 7E:9F8A SceneFlightFadeText
 * WHAT IT DOES: Starts the slow change of the letters' colors for the last part of the ending flight.
 * HOW: Fills the first of the slots the color effects work from.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightFadeText(void)
{
    wr16(colour_effect_from, 0xFF00);
    wr16(colour_effect_kind, 0x0050);
    wr16(colour_effect_first, 0x0FE1);
    wr16(colour_effect_speed, 0x0001);
    wr16(colour_effect_wait, 0x0001);
}

/*
 * @routine 7E:9FA9 SceneRollFadePicture
 * WHAT IT DOES: Starts the change of the picture's colors after the staff roll over the stars.
 * HOW: Fills the first of the slots the color effects work from.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneRollFadePicture(void)
{
    wr16(colour_effect_from, 0x00E0);
    wr16(colour_effect_kind, 0x0040);
    wr16(colour_effect_first, 0x0F11);
    wr16(colour_effect_speed, 0x0001);
    wr16(colour_effect_wait, 0x0001);
}

/*
 * @routine 7E:9FC8 SceneFlightFadeGround
 * WHAT IT DOES: Starts the first of the two changes of the landscape's colors in the ending flight.
 * HOW: Fills the second of the slots the color effects work from.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightFadeGround(void)
{
    wr16(colour_effect_2_from, 0xFF00);
    wr8(colour_effect_2_kind, 0x50);
    wr16(colour_effect_2_first, 0x4001);
    wr16(colour_effect_2_speed, 0x0001);
    wr16(colour_effect_2_wait, 0x0002);
}

/*
 * @routine 7E:9FEA SceneFlightFadeGroundRest
 * WHAT IT DOES: Starts the second of the two changes of the landscape's colors in the ending flight.
 * HOW: Fills the third of the slots the color effects work from.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightFadeGroundRest(void)
{
    wr16(colour_effect_3_from, 0xFF00);
    wr8(colour_effect_3_kind, 0x50);
    wr16(colour_effect_3_first, 0x3F41);
    wr16(colour_effect_3_speed, 0x0001);
    wr16(colour_effect_3_wait, 0x0002);
}
