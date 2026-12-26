/* A tilted, turning mode 7 ground for world scripts: far lines are drawn smaller than near ones. Four
   channels write the four numbers of the mode 7 matrix line by line, from lists made anew each
   time. The running object carries what is to be seen: at $22 the angle, 1024 to the circle; $24 the
   size, $80 to begin with; $26 and $28 the distance of the middle line, across and down; $2A and $2C the
   place on the ground; $30 how far ahead of it the turning point lies; $1A how steep the ground is. */
#include "ct.h"

enum { WORK_BANK = 0x7E, CHANNELS_2_TO_5 = 0x3C };

/* The four lists, of 112 pairs of lines each, and how far the second set lies behind the first. */
enum { LIST_A = 0x9176, LIST_B = 0x9796, LIST_C = 0x9DB6, LIST_D = 0xA3D6, SECOND_SET = 0x2A0 };
enum { HALF_LIST = 0xE0, PAIRS = 0x70, HALF_PAIRS = 0x38 };

static u16 minus(u16 v)
{
    return (u16)-v;
}

/* Turns a word of memory round. */
static void turn_word(u32 place)
{
    wr16(place, minus(rd16(place)));
}

/* Makes a word of memory positive and notes in `sign` at $10 that it was not. */
static void split_sign(u32 place, u16 sign)
{
    u16 v = rd16(place);

    if ((v & 0x8000) != 0) {
        wr16(place, minus(v));
        set16(world_object_tiles, sign);
    }
}

/* Notes where the two halves of each of the four lists lie. */
static void show_lists(u16 set, u16 half)
{
    wr16(world_lines_upper_2, (u16)(LIST_A + set));
    wr16(world_lines_lower_2, (u16)(LIST_A + set + half));
    wr16(world_lines_upper_3, (u16)(LIST_B + set));
    wr16(world_lines_lower_3, (u16)(LIST_B + set + half));
    wr16(world_lines_upper_4, (u16)(LIST_C + set));
    wr16(world_lines_lower_4, (u16)(LIST_C + set + half));
    wr16(world_lines_upper_5, (u16)(LIST_D + set));
    wr16(world_lines_lower_5, (u16)(LIST_D + set + half));
}

/* A channel's source and the bank of its lists. */
static void set_banks(u32 table_bank, u32 list_bank)
{
    wr8(table_bank, WORK_BANK);
    wr8(list_bank, WORK_BANK);
}

/*
 * @routine C6:E90F WorldTiltedGroundStart
 * WHAT IT DOES: Starts the tilted ground: four channels, the object's numbers, and the first picture.
 * HOW: Channels 2 to 5 write the matrix numbers A to D, two bytes to the same register in every
 * line. The angle and the tilt begin at 0, the size at $80, the middle line's distances at $A0
 * across and $60 down, the place at $40 and $70, the turning point $70 ahead. The next routine draws,
 * and notes the lists' halves again.
 * WAITS: no.
 * Entry: nothing. Exit: X, the object; carry as the next routine leaves it.
 */
struct r_x16_c WorldTiltedGroundStart(void)
{
    u16 object;

    wr8(world_channel_2_upper_lines, 0xF0);
    wr8(world_channel_2_lower_lines, 0xF0);
    wr8(world_channel_3_upper_lines, 0xF0);
    wr8(world_channel_3_lower_lines, 0xF0);
    wr8(world_channel_4_upper_lines, 0xF0);
    wr8(world_channel_4_lower_lines, 0xF0);
    wr8(world_channel_5_upper_lines, 0xF0);
    wr8(world_channel_5_lower_lines, 0xF0);
    wr8(world_channel_2_end, 0);
    wr8(world_channel_3_end, 0);
    wr8(world_channel_4_end, 0);
    wr8(world_channel_5_end, 0);
    wr8(DMAP2, 0x42);
    wr8(DMAP3, 0x42);
    wr8(DMAP4, 0x42);
    wr8(DMAP5, 0x42);
    wr8(BBAD2, 0x1B);
    wr8(BBAD3, 0x1C);
    wr8(BBAD4, 0x1D);
    wr8(BBAD5, 0x1E);
    wr16(A1T2L, 0x8A42);
    wr16(A1T3L, 0x8A4F);
    wr16(A1T4L, 0x8A5C);
    wr16(A1T5L, 0x8A69);
    set_banks(A1B2, DASB2);
    set_banks(A1B3, DASB3);
    set_banks(A1B4, DASB4);
    set_banks(A1B5, DASB5);
    set8(world_line_channels, CHANNELS_2_TO_5);
    show_lists(0, HALF_LIST / 2);
    object = rd16(world_current_object);
    wr16(world_object_tiles_above + object, 0);
    wr16(world_object_member_or_tiles + object, 0x80);
    wr16(world_object_foot_or_limit + object, 0xA0);
    wr16(world_object_way + object, 0x60);
    wr16(world_object_target_x + object, 0x40);
    wr16(world_object_target_y + object, 0x70);
    wr16(world_object_x_distance_or_tiles + object, 0);
    wr16(world_object_y_distance + object, 0x70);
    wr16(world_object_x_speed_fraction + object, 0);
    return WorldTiltedGroundDraw();
}

/* Sets the distances for the first line: the middle line's, less 56 steps of the tilt. */
static void start_distances(u16 object)
{
    u16 first;
    u8 step;
    bool c = true;

    wr8(world_object_animation_bank, rd8(world_object_foot_or_limit + object));
    wr8(world_other_x, 0);
    wr8(world_object_look, rd8(world_object_way + object));
    wr8(world_other_y_or_animation_wait, 0);
    step = rd8(world_ground_tilts + rd16(world_object_x_speed_fraction + object));
    wr8(world_object_y_fraction, step);
    wr8(world_step_high, 0);
    wr8(WRMPYA, step);
    wr8(WRMPYB, HALF_PAIRS);
    first = rd16(world_other_x);
    wr16(world_other_x, sub16(first, rd16(RDMPYL), &c));
    c = true;
    first = rd16(world_other_y_or_animation_wait);
    wr16(world_other_y_or_animation_wait, sub16(first, rd16(RDMPYL), &c));
}

/*
 * @routine C6:E9F5 WorldTiltedGroundDraw
 * WHAT IT DOES: Makes the matrix numbers of all lines from what the object carries.
 * HOW: Cosine and sine of the angle, without their signs, are multiplied by the size. Two sets of lists
 * take turns, by a count; the one drawn now is noted to be shown. The tilt picks a step from a table, by
 * which the distance grows from line pair to line pair. One of four routines goes on, by the two signs.
 * WAITS: no.
 * Entry: nothing. Exit: X, the object; carry, what the last sum of the scroll left.
 */
struct r_x16_c WorldTiltedGroundDraw(void)
{
    enum { COSINE_BELOW_0 = 1, SINE_BELOW_0 = 2 };
    u16 object = rd16(world_current_object);
    u16 v;
    u8 cosine, size;

    wr16(world_object_tiles, 0);
    v = WorldCosineFine(rd16(world_object_tiles_above + object));
    wr16(world_argument_1, v);
    if ((v & 0x8000) != 0) {
        wr16(world_argument_1, minus(v));
        set16(world_object_tiles, COSINE_BELOW_0);
    }
    v = WorldSineFine(rd16(world_object_tiles_above + object)).a;
    wr16(world_object_state, v);
    if ((v & 0x8000) != 0) {
        wr16(world_object_state, minus(v));
        set16(world_object_tiles, SINE_BELOW_0);
    }
    wr16(world_sprite_x_or_work_word, rd16(world_object_member_or_tiles + object));
    size = rd8(world_sprite_x_or_work_word);
    cosine = rd8(world_argument_1);
    wr8(WRMPYA, size);
    wr8(WRMPYB, cosine);
    cosine = rd8(world_object_state);
    wr16(world_look_x, rd16(RDMPYL));
    wr8(WRMPYB, cosine);
    wr16(world_look_y_or_script_wait, rd16(RDMPYL));
    (void)inc8(world_line_lists_shown);
    if ((rd8(world_line_lists_shown) & 1) != 0) {
        wr16(world_tile_kinds_pointer, 0);
        show_lists(0, HALF_LIST);
    } else {
        wr16(world_tile_kinds_pointer, SECOND_SET);
        show_lists(SECOND_SET, HALF_LIST);
    }
    start_distances(rd16(world_current_object));
    wr8(world_object_x_fraction, PAIRS);
    return WorldTiltedGroundQuarter((u8)(rd8(world_object_tiles) << 1));
}

/* Writes a number for two lines of one list. */
static void write_pair(u32 list, u16 at, u32 number, bool turned)
{
    u16 v = rd16(number);

    if (turned) {
        v = minus(v);
    }
    wr16(list + at, v);
    wr16(list + 2 + at, v);
}

/* Lets a distance grow by the tilt's step. */
static void go_nearer(u32 distance)
{
    u16 v = rd16(distance);

    wr16(distance, (u16)(v + rd16(world_object_y_fraction)));
}

/* Makes all pairs of lines, then the numbers of the middle line once more, and sets the scroll by them. */
static struct r_x16_c draw_ground(bool turn_cosine, bool turn_sine)
{
    u16 at;

    do {
        WorldTiltedGroundLine();
        at = rd16(world_tile_kinds_pointer);
        write_pair(world_line_lists_2, at, world_argument_1, turn_cosine);
        write_pair(world_line_lists_3, at, world_object_state, turn_sine);
        write_pair(world_line_lists_4, at, world_sprite_x_or_work_word, turn_sine);
        write_pair(world_line_lists_5, at, world_try_y, turn_cosine);
        wr16(world_tile_kinds_pointer, (u16)(at + 4));
        go_nearer(world_other_x);
        go_nearer(world_other_y_or_animation_wait);
    } while (dec8(world_object_x_fraction) != 0);
    at = rd16(world_current_object);
    wr8(world_object_animation_bank, rd8(world_object_foot_or_limit + at));
    wr8(world_object_look, rd8(world_object_way + at));
    WorldTiltedGroundLine();
    if (turn_cosine) {
        turn_word(world_argument_1);
    }
    if (turn_sine) {
        turn_word(world_object_state);
        turn_word(world_sprite_x_or_work_word);
    }
    if (turn_cosine) {
        turn_word(world_try_y);
    }
    return WorldTiltedGroundScroll();
}

/*
 * @routine C6:EB3B WorldTiltedGroundQuarter1
 * WHAT IT DOES: Fills the lists for an angle whose sine and cosine are not below 0.
 * HOW: The numbers go in as they come out of the division, each for two lines.
 * WAITS: no.
 * Entry: sine and cosine at $08 and $0A, distances and steps at $0C to $17. Exit: X, the object; carry, what
 * the last sum of the scroll left.
 */
struct r_x16_c WorldTiltedGroundQuarter1(void)
{
    return draw_ground(false, false);
}

/*
 * @routine C6:EB96 WorldTiltedGroundQuarter2
 * WHAT IT DOES: Fills the lists for an angle whose cosine is below 0.
 * HOW: The first and the fourth number of the matrix are turned round.
 * WAITS: no.
 * Entry: as for the first quarter. Exit: the same.
 */
struct r_x16_c WorldTiltedGroundQuarter2(void)
{
    return draw_ground(true, false);
}

/*
 * @routine C6:EC09 WorldTiltedGroundQuarter4
 * WHAT IT DOES: Fills the lists for an angle whose sine is below 0.
 * HOW: The second and the third number of the matrix are turned round.
 * WAITS: no.
 * Entry: as for the first quarter. Exit: the same.
 */
struct r_x16_c WorldTiltedGroundQuarter4(void)
{
    return draw_ground(false, true);
}

/*
 * @routine C6:EC7C WorldTiltedGroundQuarter3
 * WHAT IT DOES: Fills the lists for an angle whose sine and cosine are both below 0.
 * HOW: All four numbers of the matrix are turned round.
 * WAITS: no.
 * Entry: as for the first quarter. Exit: the same.
 */
struct r_x16_c WorldTiltedGroundQuarter3(void)
{
    return draw_ground(true, true);
}

/* A matrix number of 8.8 bits times the distance at $0A, rounded, with the number's sign from $10. */
static void times_ahead(u32 number, u16 sign, u32 result)
{
    u8 ahead = rd8(world_look_y_or_script_wait);
    u8 part = rd8(number);
    u8 low, high;

    wr8(WRMPYA, ahead);
    wr8(WRMPYB, part);
    part = rd8(number + 1);
    low = rd8(RDMPYL);
    high = rd8(RDMPYH);
    wr8(WRMPYB, part);
    wr16(result, (u16)(high + rd16(RDMPYL)));
    if ((low & 0x80) != 0) {
        (void)inc16(result);
    }
    if ((rd16(world_object_tiles) & sign) != 0) {
        turn_word(result);
    }
}

/*
 * @routine C6:ED04 WorldTiltedGroundScroll
 * WHAT IT DOES: Sets the middle point of mode 7 and the scroll so that the object's place on the ground lies
 * ahead of the turning point by the distance it carries.
 * HOW: That distance times the second and the fourth number of the matrix is added to the place.
 * The multiplier has no signs, so they are split off first and put back afterwards. The scroll puts the
 * point at the screen's column 128 and line 224.
 * WAITS: no.
 * Entry: the middle line's four numbers at $00 to $07. Exit: X, the object; carry, what the last sum left.
 */
struct r_x16_c WorldTiltedGroundScroll(void)
{
    enum { B_BELOW_0 = 2, D_BELOW_0 = 8 };
    u16 object, v;
    bool c = false;

    wr16(world_object_tiles, 0);
    split_sign(world_argument_1, 1);
    split_sign(world_object_state, B_BELOW_0);
    split_sign(world_sprite_x_or_work_word, 4);
    split_sign(world_try_y, D_BELOW_0);
    object = rd16(world_current_object);
    wr16(world_look_x, rd16(world_object_x_distance_or_tiles + object));
    wr16(world_look_y_or_script_wait, rd16(world_object_y_distance + object));
    times_ahead(world_object_state, B_BELOW_0, world_other_x);
    times_ahead(world_try_y, D_BELOW_0, world_other_y_or_animation_wait);
    object = rd16(world_current_object);
    v = rd16(world_object_target_x + object);
    wr16(world_middle_x_or_object_goal, (u16)(v + rd16(world_other_x)));
    v = rd16(world_object_target_y + object);
    wr16(world_middle_y, (u16)(v + rd16(world_other_y_or_animation_wait)));
    wr16(world_object_y_speed, (u16)(rd16(world_middle_x_or_object_goal) - 0x80));
    wr16(world_object_foot_or_limit, add16(rd16(world_middle_y), 0xFF20, &c));
    return (struct r_x16_c){ object, c };
}

/*
 * @routine C6:EDE1 WorldTiltedGroundLine
 * WHAT IT DOES: Makes the four matrix numbers of one line without the angle's signs.
 * HOW: Cosine and sine are divided by the whole part of the line's distance across, then of its
 * distance down; the third number is turned round. The divider is given the next number while the
 * last division still runs, to save time.
 * WAITS: no.
 * Entry: cosine and sine, times the size, at $08 and $0A; the distances at $0C and $0E. Exit: the numbers at
 * $00, $02, $04 and $06.
 */
void WorldTiltedGroundLine(void)
{
    u16 cosine = rd16(world_look_x);
    u8 distance = rd8(world_object_animation_bank);
    u16 sine, quotient;

    wr16(WRDIVL, cosine);
    wr8(WRDIVB, distance);
    sine = rd16(world_look_y_or_script_wait);
    wr16(WRDIVL, sine);
    quotient = rd16(RDDIVL);
    wr8(WRDIVB, distance);
    wr16(world_argument_1, quotient);
    wr16(WRDIVL, sine);
    distance = rd8(world_object_look);
    quotient = rd16(RDDIVL);
    wr8(WRDIVB, distance);
    wr16(world_object_state, quotient);
    cosine = rd16(world_look_x);
    wr16(WRDIVL, cosine);
    quotient = rd16(RDDIVL);
    wr8(WRDIVB, distance);
    wr16(world_sprite_x_or_work_word, minus(quotient));
    wr16(world_try_y, rd16(RDDIVL));
}
