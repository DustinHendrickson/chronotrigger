/* Far routines world scripts call to draw shapes into lists of window edges, and to put sparks on
   their rims. A line of a list is two bytes: the window's left edge and its right one. */
#include "ct.h"

enum { WORK_BANK = 0x7E, HALF_LIST = 0xE0, EMPTY_LINE = 0x0001 };

/* Two lists each for the first and the second window. */
enum { FIRST_ONE = 0x8B56, FIRST_TWO = 0x8DF6, SECOND_ONE = 0x9176, SECOND_TWO = 0x9416 };

/*
 * @routine C6:E101 WorldPlaceOnRim
 * WHAT IT DOES: Puts the running object somewhere by chance on the left or right rim of a shape.
 * HOW: A chance byte times the shape's height, the object's first own byte, picks a line below
 * the screen's middle. The list of window edges the caller points at gives that line's two edges, and
 * another chance byte says which of them is taken.
 * WAITS: no.
 * Entry: the list's place and bank at $10. Exit: X, the object; carry clear.
 */
struct r_x16_c WorldPlaceOnRim(void)
{
    enum { MIDDLE = 0x88, LIST_ABOVE = 8, RIGHT = 0x80 };
    u8 at = rd8(world_chance_place);
    u8 height, line;
    u16 object, edges, y;
    bool right;

    wr8(world_argument_1, rd8(random_numbers_next + at));
    height = rd8(random_numbers + at);
    wr8(world_chance_place, (u8)(at + 2));
    wr8(WRMPYA, height);
    object = rd16(world_current_object);
    wr8(WRMPYB, rd8(world_object_tiles_above + object));
    if ((rd8(RDMPYL) & 0x80) != 0) {
        line = (u8)(rd8(RDMPYH) + 1);
    } else {
        line = rd8(RDMPYH);
    }
    if (line >= rd8(world_object_tiles_above + object)) {
        line--;
    }
    y = (u16)(line + MIDDLE);
    wr16(world_object_y + object, y);
    wr16(world_look_x, (u16)((y - LIST_ABOVE) * 2));
    right = (rd16(world_argument_1) & RIGHT) != 0;
    y = rd16(world_look_x);
    object = rd16(world_current_object);
    edges = rd16(rd24(world_object_tiles) + y);
    wr16(world_object_x + object, right ? HI(edges) : LO(edges));
    return (struct r_x16_c){ object, false };
}

/* Counts the object's frames on and names the list that is due, or the other for the second. */
static u16 count_and_choose(u16 object, u16 one, u16 two)
{
    (void)inc16(world_object_member_or_tiles + object);
    return (rd16(world_object_member_or_tiles + object) & 1) != 0 ? two : one;
}

/*
 * @routine C6:E368 WorldFlatCircleWindow1
 * WHAT IT DOES: Draws a flattened circle round the running object into the edges of the first window.
 * HOW: Two lists take turns, by a count in the object. The common part draws.
 * WAITS: no.
 * Entry: nothing. Exit: X is 0; carry, the lowest bit of the radius.
 */
struct r_x16_c WorldFlatCircleWindow1(void)
{
    u16 object = rd16(world_current_object);
    u16 list = count_and_choose(object, FIRST_ONE, FIRST_TWO);

    wr16(world_lines_upper_1, list);
    wr16(round_window_table, list);
    wr16(world_lines_lower_1, (u16)(list + HALF_LIST));
    return WorldDrawFlatCircle(object);
}

/*
 * @routine C6:E391 WorldFlatCircleWindow2
 * WHAT IT DOES: Draws a flattened circle round the running object into the edges of the second window.
 * HOW: As for the first window, with lists of its own.
 * WAITS: no.
 * Entry: nothing. Exit: X is 0; carry, the lowest bit of the radius.
 */
struct r_x16_c WorldFlatCircleWindow2(void)
{
    u16 object = rd16(world_current_object);
    u16 list = count_and_choose(object, SECOND_ONE, SECOND_TWO);

    wr16(world_lines_upper_2, list);
    wr16(round_window_table, list);
    wr16(world_lines_lower_2, (u16)(list + HALF_LIST));
    return WorldDrawFlatCircle(object);
}

/* Pulls every second line towards the middle: `lines` counts at $00, `step` is 2 downwards, -2 upwards.
   Goes on from where it stopped with empty lines, one more than were pulled. */
static void squash_half(u16 from, u16 to, u16 step)
{
    u16 left;

    do {
        wr16(world_argument_1 + to, rd16(world_argument_1 + from));
        from = (u16)(from + 2 * step);
        to = (u16)(to + step);
    } while (dec16(world_argument_1) != 0);
    left = rd16(world_object_state);
    if (step != 2) {
        wr16(world_argument_1, left);
    }
    left++;
    do {
        wr16(world_argument_1 + to, EMPTY_LINE);
        to = (u16)(to + step);
        left--;
    } while (left != 0);
}

/*
 * @routine C6:E3B8 WorldDrawFlatCircle
 * WHAT IT DOES: Draws a circle round an object into the list that was chosen, and squashes it to
 * half its height.
 * HOW: The shared drawing makes the round shape; the object's first own byte is the radius. Then
 * above and below the middle line every second line is moved up to the one before, and the lines left
 * over are emptied. The game runs each loop once before it looks at its count, so a radius
 * below 2 would go through the whole bank.
 * WAITS: no.
 * Entry: X, the object; the list's place at $0356. Exit: X is 0; carry, the lowest bit of the radius.
 */
struct r_x16_c WorldDrawFlatCircle(u16 x)
{
    u16 object, middle, radius, from, to;
    bool c;

    wr8(window_shape_work_50, rd8(world_object_x + x));
    wr8(window_shape_work_52, rd8(world_object_y + x));
    wr8(window_shape_work_54, rd8(world_object_tiles_above + x));
    wr8(round_window_bank, WORK_BANK);
    SystemCircleWindowEntry(0);
    object = rd16(world_current_object);
    middle = rd16(world_object_y + object);
    c = (middle & 0x8000) != 0;
    middle = add16((u16)(middle << 1), rd16(round_window_table), &c);
    wr16(world_trail_try, middle);
    wr16(world_object_y_fraction, (u16)(middle + 2));
    wr16(world_tile_kinds_pointer, (u16)(middle - 2));
    wr16(world_object_tiles, (u16)(middle - 4));
    radius = rd16(world_object_tiles_above + object);
    wr16(world_argument_1, radius >> 1);
    wr16(world_object_state, radius >> 1);
    from = rd16(world_object_tiles);
    to = rd16(world_tile_kinds_pointer);
    squash_half(from, to, 0xFFFE);
    from = rd16(world_object_y_fraction);
    to = rd16(world_trail_try);
    squash_half(from, to, 2);
    return (struct r_x16_c){ 0, (radius & 1) != 0 };
}

/*
 * @routine C6:E498 WorldLongCircleWindow1
 * WHAT IT DOES: Draws a circle pulled long downwards into the edges of the first window.
 * HOW: Two lists take turns, by a count in the object. The common part draws.
 * WAITS: no.
 * Entry: nothing. Exit: X and carry as the common part leaves them.
 */
struct r_x16_c WorldLongCircleWindow1(void)
{
    u16 object = rd16(world_current_object);
    u16 list = (rd16(world_object_foot_or_limit + object) & 1) != 0 ? FIRST_TWO : FIRST_ONE;

    wr16(world_lines_upper_1, list);
    wr16(round_window_table, list);
    wr16(world_lines_lower_1, (u16)(list + HALF_LIST));
    (void)inc16(world_object_foot_or_limit + object);
    return WorldDrawLongCircle(object);
}

/*
 * @routine C6:E4BE WorldLongCircleWindow2
 * WHAT IT DOES: Draws a circle pulled long downwards into the edges of the second window.
 * HOW: As for the first window, with lists of its own.
 * WAITS: no.
 * Entry: nothing. Exit: as for the first window.
 */
struct r_x16_c WorldLongCircleWindow2(void)
{
    u16 object = rd16(world_current_object);
    u16 list = (rd16(world_object_foot_or_limit + object) & 1) != 0 ? SECOND_TWO : SECOND_ONE;

    wr16(world_lines_upper_2, list);
    wr16(round_window_table, list);
    wr16(world_lines_lower_2, (u16)(list + HALF_LIST));
    (void)inc16(world_object_foot_or_limit + object);
    return WorldDrawLongCircle(object);
}

/* Without a radius the shape is a line one dot wide, `height` lines long. */
static struct r_x16_c draw_upright_line(u16 object)
{
    u16 top, height;
    u32 count;
    bool c;

    wr16(world_look_x, rd16(world_object_member_or_tiles + object));
    top = rd16(world_object_y + object);
    c = (top & 0x8000) != 0;
    top = add16((u16)(top << 1), rd16(round_window_table), &c);
    wr16(world_argument_1 + top, rd16(world_object_x + object));
    height = rd16(world_look_x);
    count = (u32)(u16)(height * 2 - 2) + 1;
    move_up(AT(WORK_BANK, top + 1), AT(WORK_BANK, top), count);
    return (struct r_x16_c){ (u16)(top + count), (height & 0x8000) != 0 };
}

/*
 * @routine C6:E4E2 WorldDrawLongCircle
 * WHAT IT DOES: Draws a circle round an object into the list that was chosen, and pulls it apart at
 * the middle: a round top, straight sides and a round bottom.
 * HOW: The object's first own word is the radius, the second how many lines the shape is made longer.
 * The shared drawing makes the circle. Its upper half is copied, turned over, to below the
 * straight part, and the line above the middle is repeated in between. With radius 0 only an upright
 * line is drawn.
 * WAITS: no.
 * Entry: X, the object; the list's place at $0356. Exit: X, where the last filling stopped; carry, what
 * the last sum left.
 */
struct r_x16_c WorldDrawLongCircle(u16 x)
{
    u16 object, rim, to, length;
    u32 count;
    bool c;

    wr16(window_shape_work_50, rd16(world_object_x + x));
    wr16(window_shape_work_52, rd16(world_object_y + x));
    wr16(window_shape_work_54, rd16(world_object_tiles_above + x));
    wr16(round_window_bank, WORK_BANK);
    SystemCircleWindowEntry(0);
    object = rd16(world_current_object);
    if (rd16(world_object_tiles_above + object) == 0) {
        return draw_upright_line(object);
    }
    rim = (u16)(rd16(window_shape_work_52) - 1);
    c = (rim & 0x8000) != 0;
    rim = add16((u16)(rim << 1), rd16(round_window_table), &c);
    wr16(world_look_x, rim);
    object = rd16(world_current_object);
    length = rd16(world_object_member_or_tiles + object);
    c = (length & 0x8000) != 0;
    to = add16((u16)(length << 1), rd16(world_look_x), &c);
    wr16(world_argument_1, rd16(window_shape_work_54));
    do {
        wr16(world_argument_1 + to, rd16(world_argument_1 + rim));
        rim = (u16)(rim - 2);
        to = (u16)(to + 2);
    } while (dec16(world_argument_1) != 0);
    object = rd16(world_current_object);
    length = rd16(world_object_member_or_tiles + object);
    c = (length & 0x8000) != 0;
    count = (u32)add16((u16)(length << 1), 0xFFFD, &c) + 1;
    rim = rd16(world_look_x);
    move_up(AT(WORK_BANK, rim + 2), AT(WORK_BANK, rim), count);
    return (struct r_x16_c){ (u16)(rim + count), c };
}
