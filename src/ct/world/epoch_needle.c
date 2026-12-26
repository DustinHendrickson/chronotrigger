/* Drawing the needle of the Epoch's dial: a triangle, turned to an angle and
   written as window edges line by line. */
#include "ct.h"

enum { WORK_BANK = 0x7E, CORNERS = 3, SECOND_LIST_SHOWN = 0x01 };

/* The corners are at $1BB8, a byte across and a byte down for each. */
enum { CORNER_LIST = 0x1BB8 };

/* One coordinate of a corner times the sine or the cosine at `factor`. The product is left at $0019. */
static void turn_part(u32 factor, u32 coordinate)
{
    wr16(world_other_y_or_animation_wait, rd16(factor));
    wr8(world_object_script, rd8(coordinate));
    WorldMultiplySigned();
}

/* Turns the needle's three corners about the middle of the dial and notes where they come to. */
static void turn_corners(void)
{
    u16 at, first, sum;
    bool c;

    wr16(world_other_x, 0);
    wr16(WMADDL, CORNER_LIST);
    wr8(WMADDH, 0);
    wr8(world_try_y, CORNERS);
    do {
        at = rd16(world_other_x);
        wr8(world_object_state, rd8(epoch_needle_shape + at));
        at++;
        wr8(world_object_frames, rd8(epoch_needle_shape + at));
        at++;
        wr16(world_other_x, at);

        /* Across: x times the cosine and y times the sine. The carry goes on into the last sum. */
        turn_part(world_look_x, world_object_state);
        wr16(world_sprite_x_or_work_word, rd16(world_trail_try));
        turn_part(world_look_y_or_script_wait, world_object_frames);
        c = false;
        first = rd16(world_trail_try);
        sum = add16(first, rd16(world_sprite_x_or_work_word), &c);
        wr8(WMDATA, add8(HI(sum), rd8(world_argument_1), &c));

        /* Down: y times the cosine less x times the sine. */
        turn_part(world_look_y_or_script_wait, world_object_state);
        wr16(world_sprite_x_or_work_word, rd16(world_trail_try));
        turn_part(world_look_x, world_object_frames);
        c = true;
        first = rd16(world_trail_try);
        sum = sub16(first, rd16(world_sprite_x_or_work_word), &c);
        wr8(WMDATA, add8(HI(sum), rd8(world_argument_2), &c));
    } while (dec8(world_try_y) != 0);
}

/* The two ends of the side that begins at a corner; the last side goes back to the first corner. */
static u8 take_side(void)
{
    u16 corner = rd16(world_object_tiles);
    u8 down;

    wr8(world_look_x, rd8(epoch_needle_corners + corner));
    wr8(world_look_y_or_script_wait, rd8(epoch_needle_corners + 1 + corner));
    if (rd8(world_argument_1) == 1) {
        wr8(world_other_x, rd8(epoch_needle_corners));
        down = rd8(epoch_needle_corners + 1);
    } else {
        wr8(world_other_x, rd8(epoch_needle_corners + 2 + corner));
        down = rd8(epoch_needle_corners + 3 + corner);
    }
    wr8(world_other_y_or_animation_wait, down);
    return down;
}

/* Makes the side's first end the upper one. */
static void turn_side_over(u8 down)
{
    u8 across;

    wr16(world_other_y_or_animation_wait, rd16(world_look_y_or_script_wait));
    wr8(world_look_y_or_script_wait, down);
    across = rd8(world_look_x);
    wr16(world_look_x, rd16(world_other_x));
    wr8(world_other_x, across);
}

/* Notes a side: where it begins, its last line, how many lines it has and its step across a line. */
static void note_side(void)
{
    u8 v;
    bool leftward;
    u16 side, step;

    dec8(world_other_y_or_animation_wait);
    v = rd8(world_other_y_or_animation_wait);
    v = (u8)(v - rd8(world_look_y_or_script_wait));
    wr8(world_sprite_x_or_work_word, v);
    v = rd8(world_other_x);
    v = (u8)(v - rd8(world_look_x));
    wr8(world_object_state, v);
    leftward = (v & 0x80) != 0;
    if (leftward) {
        wr8(world_object_state, (u8)(~v + 1));
    }
    wr8(WRDIVL, 0);
    wr8(WRDIVH, rd8(world_object_state));
    wr8(WRDIVB, rd8(world_sprite_x_or_work_word));
    side = rd16(world_tile_kinds_pointer);
    wr8(epoch_needle_side_runs + side, 0);
    wr8(epoch_needle_side_across + 1 + side, rd8(world_look_x));
    wr8(epoch_needle_side_across + side, 0);
    wr8(epoch_needle_side_top + 1 + side, rd8(world_look_y_or_script_wait));
    wr8(epoch_needle_side_top + side, 0);
    v = rd8(world_other_y_or_animation_wait);
    wr8(epoch_needle_side_lines + side, (u8)(v - rd8(world_look_y_or_script_wait)));
    wr8(epoch_needle_side_lines + 1 + side, 0);
    wr8(epoch_needle_side_bottom + 1 + side, rd8(world_other_y_or_animation_wait));
    wr8(epoch_needle_side_bottom + side, 0);
    step = rd16(RDDIVL);
    if (leftward) {
        step = (u16)(~step + 1);
    }
    wr16(epoch_needle_side_step + side, step);
    inc16(world_trail_try);
    inc16(world_tile_kinds_pointer);
    inc16(world_tile_kinds_pointer);
}

/* Makes the list of sides that are not level; their number is left at $0019. */
static void make_sides(void)
{
    u8 down, up;

    wr8(world_argument_1, CORNERS);
    wr16(world_trail_try, 0);
    wr16(world_object_tiles, 0);
    wr16(world_tile_kinds_pointer, 0);
    do {
        down = take_side();
        up = rd8(world_look_y_or_script_wait);
        if (down != up) {
            if (down < up) {
                turn_side_over(down);
            }
            note_side();
        }
        inc16(world_object_tiles);
        inc16(world_object_tiles);
    } while (dec8(world_argument_1) != 0);
}

/* The triangle's first line goes to $0008, its last to $000A and its height to $0013. */
static void find_height(void)
{
    u16 left, side;
    u8 v;

    left = (u16)(rd16(world_trail_try) - 1);
    wr8(world_look_x, rd8(epoch_needle_side_top + 1));
    side = 2;
    do {
        v = rd8(epoch_needle_side_top + 1 + side);
        if (v < rd8(world_look_x)) {
            wr8(world_look_x, v);
        }
        side = (u16)(side + 2);
        left--;
    } while (left != 0);

    left = (u16)(rd16(world_trail_try) - 1);
    wr8(world_look_y_or_script_wait, rd8(epoch_needle_side_bottom + 1));
    side = 2;
    do {
        v = rd8(epoch_needle_side_bottom + 1 + side);
        if (v >= rd8(world_look_y_or_script_wait)) {
            wr8(world_look_y_or_script_wait, v);
        }
        side = (u16)(side + 2);
        left--;
    } while (left != 0);

    v = rd8(world_look_y_or_script_wait);
    wr8(world_tile_kinds_pointer, (u8)(v - rd8(world_look_x)));
}

/* Lets the sides begin that have their first line here. */
static void begin_sides(void)
{
    u16 left = rd16(world_trail_try);
    u16 side = 0;
    u8 line;

    do {
        line = rd8(epoch_needle_side_top + 1 + side);
        if (line == rd8(world_look_x)) {
            inc8(epoch_needle_side_runs + side);
        }
        side = (u16)(side + 2);
        left--;
    } while (left != 0);
}

/* Where each side that is running crosses this line, as words from $0000 on; then one step further. */
static void cross_sides(void)
{
    u16 side = 0, found = 0, across;

    wr8(world_object_tiles, rd8(world_trail_try));
    do {
        if (rd8(epoch_needle_side_runs + side) != 0) {
            across = rd16(epoch_needle_side_across + side);
            wr16(world_argument_1 + found, across);
            wr16(epoch_needle_side_across + side, (u16)(across + rd16(epoch_needle_side_step + side)));
            found = (u16)(found + 2);
            if (dec8(epoch_needle_side_lines + side) & 0x80) {
                wr8(epoch_needle_side_runs + side, 0);
            }
        }
        side = (u16)(side + 2);
    } while (dec8(world_object_tiles) != 0);
}

/*
 * @routine C2:6CC1 WorldDrawNeedle
 * WHAT IT DOES: Draws the dial's needle at the angle it has now.
 * HOW: Two lists of window edges take turns; the next vertical blank shows the one written here.
 * The 80 lines the needle can reach are emptied by copying line 72 on, then its three corners
 * are turned: a tip 40 dots out and a foot 8 dots wide. The triangle's sides become a list,
 * each with its step across in
 * 256ths of a dot, and every line gets the left and the right crossing, the smaller first.
 * The two scratch bytes $0001 and $0003 are the whole dots of the first two crossings.
 * WAITS: no.
 * Entry: the running object has the angle. Exit: nothing.
 */
void WorldDrawNeedle(void)
{
    u16 list, angle, clear, at;
    u8 left;

    if ((rd8(world_line_lists_shown) & SECOND_LIST_SHOWN) == 0) {
        set8(world_line_lists_shown, SECOND_LIST_SHOWN);
        wr16(world_lines_upper_1, 0x8DF6);
        wr16(world_lines_lower_1, 0x8ED6);
        list = 0x8DF6;
    } else {
        clear8(world_line_lists_shown, SECOND_LIST_SHOWN);
        wr16(world_lines_upper_1, 0x8B56);
        wr16(world_lines_lower_1, 0x8C36);
        list = 0x8B56;
    }
    wr16(world_object_y_fraction, list);
    wr8(world_argument_1, 0x84);
    wr8(world_argument_2, 0x70);
    angle = rd16(world_object_y + rd16(world_current_object));
    wr16(world_look_x, WorldCosineFine(angle));
    wr16(world_look_y_or_script_wait, WorldSineFine(angle).a);
    wr16(rd24(world_object_y_fraction), 1);
    wr16(rd24(world_object_y_fraction) + 1, 0);
    clear = (u16)(rd16(world_object_y_fraction) + 0x90);
    move_up(AT(WORK_BANK, clear + 2), AT(WORK_BANK, clear), 0x9E);

    turn_corners();
    make_sides();
    find_height();

    at = (u16)((rd16(world_look_x) & 0xFF) << 1);
    wr16(WMADDL, (u16)(at + rd16(world_object_y_fraction)));
    wr8(WMADDH, rd8(world_object_y));
    do {
        begin_sides();
        cross_sides();
        left = rd8(world_argument_2);
        if (left >= rd8(world_object_frames)) {
            wr8(WMDATA, rd8(world_object_frames));
            wr8(WMDATA, rd8(world_argument_2));
        } else {
            wr8(WMDATA, rd8(world_argument_2));
            wr8(WMDATA, rd8(world_object_frames));
        }
        inc8(world_look_x);
    } while (dec8(world_tile_kinds_pointer) != 0);
}

/*
 * @routine C2:6F33 WorldMultiplySigned
 * WHAT IT DOES: Multiplies a signed word by a signed byte.
 * HOW: The sign of the answer is noted and both are made positive; then two multiplications,
 * the second for the word's high byte, are added up. The answer has three bytes and is made
 * negative at the end if need be. Both numbers stay positive in their places.
 * WAITS: no.
 * Entry: the word at $000E, the byte at $0007. Exit: nothing; the answer is at $0019.
 */
void WorldMultiplySigned(void)
{
    u8 sign = rd8(world_object_look);
    u8 v, high;
    u16 word, low;
    bool c;

    sign ^= rd8(world_object_script);
    v = rd8(world_object_script);
    if (v & 0x80) {
        wr8(world_object_script, (u8)(~v + 1));
    }
    word = rd16(world_other_y_or_animation_wait);
    if (word & 0x8000) {
        wr16(world_other_y_or_animation_wait, (u16)(~word + 1));
    }
    v = rd8(world_object_script);
    high = rd8(world_other_y_or_animation_wait);
    wr8(WRMPYA, v);
    wr8(WRMPYB, high);
    high = rd8(world_object_look);
    wr8(world_work_1b, 0);
    low = rd16(RDMPYL);
    wr8(WRMPYB, high);
    wr16(world_trail_try, low);
    word = rd16(RDMPYL);
    wr16(world_object_x_speed_fraction, (u16)(word + rd16(world_object_x_speed_fraction)));
    if (sign & 0x80) {
        c = true;
        wr16(world_trail_try, sub16(0, rd16(world_trail_try), &c));
        wr8(world_work_1b, sub8(0, rd8(world_work_1b), &c));
    }
}
