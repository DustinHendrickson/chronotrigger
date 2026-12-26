/*
 * Triangles cut out of the picture with a window. For every line of the screen the two edges of the
 * triangle go into the window table, from the top corner down. Two such tables are filled by turns,
 * one shown while the other is made.
 *
 * The corners lie in scratch bytes, across and down for each of three, and so a word for a corner.
 * The drawing keeps besides the first line, the line where one side ends and the next begins, and the
 * last line; and the slopes of the two sides from the top and of the side between their ends. A slope
 * is how far an edge goes for each line, in 256ths of a dot.
 */
#include "ct.h"

enum { CORNER_ACROSS = 0, CORNER_DOWN = 1, WINDOWS = 0x7E };

/* The two edges, in 256ths of a dot. */
struct edges { u16 left, right; };

/* Two scratch words change places; the second is written first. */
static void swap_words(u32 first, u32 second)
{
    u16 a = rd16(first);
    u16 b = rd16(second);

    wr16(second, a);
    wr16(first, b);
}

/* Two corners change places unless the first has the smaller coordinate. */
static void order_corners(u32 first, u32 second, u16 coordinate)
{
    u8 value = rd8(first + coordinate);

    if (value >= rd8(second + coordinate)) {
        swap_words(first, second);
    }
}

/* Brings a triangle's corners from its record to the scratch bytes. */
static void take_corners(u16 triangle)
{
    wr8(window_number, LO(triangle));
    wr8(corner_scratch_clear, 0);
    for (u16 i = 0; i < 6; i++) {
        wr8(corner_scratch + i, rd8(triangle_corners + triangle + 2 * i));
    }
}

/* The slope of the side from an upper corner to a lower one. */
static struct r_a16_y16 side_slope(u16 kept, u32 upper, u32 lower)
{
    u8 lines = rd8(lower + CORNER_DOWN);

    lines -= rd8(upper + CORNER_DOWN);
    wr8(slope_lines, lines);
    wr8(slope_end, rd8(lower));
    wr8(slope_start, rd8(upper));
    return BattleGfxSlope(W(HI(kept), rd8(upper)));
}

/* Lines downwards from the edges as they are. The sums' carry goes from one edge to the next and on to
   the next line, as the original never clears it. */
static void draw_lines(struct edges *at, u32 end, u32 start, u32 left_slope, u32 right_slope)
{
    u8 lines = rd8(end);
    bool carry = false;

    lines -= rd8(start);
    if (lines == 0) {
        return;
    }
    wr8(window_lines_left, lines);
    wr8(wave_sine, 0);
    do {
        at->left = add16(at->left, rd16(left_slope), &carry);
        wr16(WMDATA - 1, at->left);
        at->right = add16(at->right, rd16(right_slope), &carry);
        wr16(WMDATA - 1, at->right);
        (void)rd16(WMDATA - 1);
        (void)rd16(WMDATA - 1);
    } while (dec16(window_lines_left) != 0);
}

/* Sorts the corners from top to bottom. */
static void sort_down(void)
{
    order_corners(corner_scratch, corner_scratch + 2, CORNER_DOWN);
    order_corners(corner_scratch + 2, corner_scratch + 4, CORNER_DOWN);
    order_corners(corner_scratch, corner_scratch + 2, CORNER_DOWN);
}

/* The top side is level: two sides go down from its ends to the third corner. */
static struct edges level_top(u16 kept)
{
    struct r_a16_y16 slope;
    struct edges at;
    u8 last;

    order_corners(corner_scratch, corner_scratch + 2, CORNER_ACROSS);
    slope = side_slope(kept, corner_scratch, corner_scratch + 4);
    wr16(first_side_slope, slope.y);
    slope = side_slope(slope.a, corner_scratch + 2, corner_scratch + 4);
    wr16(second_slope_or_wave_whole, slope.y);
    wr8(window_first_line, rd8(corner_scratch + 1));
    last = rd8(corner_scratch + 5);
    wr8(window_middle_line, last);
    wr8(window_last_line, last);
    at.left = (u16)((rd16(corner_scratch) & 0x00FF) << 8);
    at.right = (u16)((rd16(corner_scratch + 2) & 0x00FF) << 8);
    return at;
}

/* Both edges start at the top corner. */
static struct edges from_top_corner(void)
{
    struct edges at;

    at.left = (u16)(rd8(corner_scratch) << 8);
    at.right = at.left;
    return at;
}

/* The bottom side is level: two sides go down from the top corner to its ends. */
static struct edges level_bottom(u16 kept)
{
    struct r_a16_y16 slope = side_slope(kept, corner_scratch, corner_scratch + 2);
    u8 last;

    wr16(first_side_slope, slope.y);
    slope = side_slope(slope.a, corner_scratch, corner_scratch + 4);
    wr16(second_slope_or_wave_whole, slope.y);
    wr8(window_first_line, rd8(corner_scratch + 1));
    last = rd8(corner_scratch + 5);
    wr8(window_last_line, last);
    wr8(window_middle_line, last);
    return from_top_corner();
}

/* The two sides from the top corner. If both go the same way and the first is not the more to the left,
   they change places. */
static u16 top_sides(u16 kept)
{
    struct r_a16_y16 slope;

    wr8(window_first_line, rd8(corner_scratch + 1));
    slope = side_slope(kept, corner_scratch, corner_scratch + 2);
    wr8(gfx_scratch_00, LO(slope.a));
    wr16(first_side_slope, slope.y);
    slope = side_slope(slope.a, corner_scratch, corner_scratch + 4);
    wr16(second_slope_or_wave_whole, slope.y);
    if (LO(slope.a) == rd8(gfx_scratch_00)) {
        u16 first = rd16(first_side_slope);

        if (first >= rd16(second_slope_or_wave_whole)) {
            swap_words(corner_scratch + 2, corner_scratch + 4);
            swap_words(first_side_slope, second_slope_or_wave_whole);
        }
    }
    return slope.a;
}

/* The side between the ends of the two others, once it is known how many lines it has. */
static void lower_side(u16 kept, u32 upper, u32 lower)
{
    struct r_a16_y16 slope;

    wr8(slope_end, rd8(lower));
    wr8(slope_start, rd8(upper));
    slope = BattleGfxSlope(W(HI(kept), rd8(upper)));
    wr16(third_side_slope, slope.y);
    wr8(window_middle_line, rd8(upper + CORNER_DOWN));
    wr8(window_last_line, rd8(lower + CORNER_DOWN));
}

/*
 * @routine CD:3657 BattleGfxDrawTriangle
 * WHAT IT DOES: Cuts a window to a triangle whose corners are ready.
 * HOW: Brings the corners to the scratch bytes and runs on into the drawing.
 * WAITS: no.
 * Entry: the triangle, 0 or 1, which also is the window. Exit: 0.
 */
u16 BattleGfxDrawTriangle(u16 triangle)
{
    take_corners(triangle);
    return BattleGfxDrawTriangleCorners();
}

/*
 * @routine CD:367C BattleGfxDrawTriangleCorners
 * WHAT IT DOES: Cuts a window to a triangle whose corners lie in the scratch bytes.
 * HOW: Turns the data bank to the hardware for the drawing.
 * WAITS: no.
 * Entry: the corners and the window's number in work RAM. Exit: 0.
 */
u16 BattleGfxDrawTriangleCorners(void)
{
    return BattleGfxTriangleLines(0);
}

/*
 * @routine CD:3685 BattleGfxTriangleLines
 * WHAT IT DOES: Puts the edges of a triangle into the window table, line by line.
 * HOW: The corners are sorted from top to bottom. A triangle with a level top or bottom has two sloping
 * sides all the way; any other changes to its third side at the middle corner, on the left or on the
 * right. Lines above and below the triangle are left as they are.
 * WAITS: no; the hardware's divisions are given their time.
 * Entry: only the high byte of the accumulator, which is 0; it goes into the first slope. Exit: 0.
 */
u16 BattleGfxTriangleLines(u16 kept)
{
    struct edges at;
    bool turn_right = false;
    u8 lines;

    sort_down();
    lines = rd8(corner_scratch + 1);
    if (lines == rd8(corner_scratch + 3)) {
        at = level_top(kept);
    } else {
        order_corners(corner_scratch + 2, corner_scratch + 4, CORNER_ACROSS);
        lines = rd8(corner_scratch + 3);
        if (lines == rd8(corner_scratch + 5)) {
            at = level_bottom(kept);
        } else {
            u16 high = top_sides(kept);
            u8 second;

            lines = rd8(corner_scratch + 5);
            second = rd8(corner_scratch + 3);
            turn_right = lines < second;
            if (!turn_right) {
                wr8(slope_lines, (u8)(lines - second));
                lower_side(high, corner_scratch + 2, corner_scratch + 4);
            } else {
                wr8(slope_lines, (u8)(second - lines));
                lower_side(high, corner_scratch + 4, corner_scratch + 2);
            }
            at = from_top_corner();
        }
    }
    BattleGfxWindowLine(rd8(window_first_line));
    draw_lines(&at, window_middle_line, window_first_line, first_side_slope, second_slope_or_wave_whole);
    if (turn_right) {
        draw_lines(&at, window_last_line, window_middle_line, first_side_slope, third_side_slope);
    } else {
        draw_lines(&at, window_last_line, window_middle_line, third_side_slope, second_slope_or_wave_whole);
    }
    return 0;
}

/*
 * @routine CD:38B2 BattleGfxWindowLineFar
 * WHAT IT DOES: Sets the port into work RAM to a line of the window table, for callers in other banks.
 * HOW: Calls the routine that does it.
 * WAITS: no.
 * Entry: the line. Exit: 0 in the high byte.
 */
u16 BattleGfxWindowLineFar(u16 line)
{
    return BattleGfxWindowLine(line);
}

/* Where the table of a window starts: a place for each of the two frames and the two windows. */
static u16 window_table(void)
{
    u16 which;

    wr16(screen_scratch + 2, (u16)((rd16(battle_frame_count) & 0x0001) << 1));
    which = rd16(window_number) & 0x0001;
    which += rd16(screen_scratch + 2);
    return rd16(line_table_places + 2 * which);
}

/*
 * @routine CD:38B6 BattleGfxWindowLine
 * WHAT IT DOES: Sets the port into work RAM to a line of the window table that is made in this frame.
 * HOW: Four bytes a line, two for each window.
 * WAITS: no.
 * Entry: the line; the window's number in work RAM. Exit: 0 in the high byte.
 */
u16 BattleGfxWindowLine(u16 line)
{
    u16 table;

    wr16(screen_scratch, (u16)(line << 2));
    table = window_table();
    wr16(WMADDL, (u16)(table + rd16(screen_scratch)));
    wr8(WMADDH, WINDOWS);
    return WINDOWS;
}

/*
 * @routine CD:38E5 BattleGfxSlope
 * WHAT IT DOES: Works out a slope: a difference of two bytes over a third, times 256.
 * HOW: The hardware divides; a negative difference is divided as a positive one, and the result
 * negated. The high byte of the accumulator comes in as the fraction of the difference; it is 0.
 * WAITS: for the division, with a row of instructions that do nothing.
 * Entry: only the high byte of the accumulator; the end, the start and the divisor in scratch
 * bytes. Exit: 1 for a negative slope and 0 otherwise, and the slope.
 */
struct r_a16_y16 BattleGfxSlope(u16 kept)
{
    struct r_a16_y16 result;
    u8 end = rd8(slope_end);
    u8 start = rd8(slope_start);

    if (end >= start) {
        wr16(WRDIVL, W(end - start, HI(kept)));
        wr8(WRDIVB, rd8(slope_lines));
        result.y = rd16(RDDIVL);
        result.a = 0;
    } else {
        wr16(WRDIVL, W(start - end, HI(kept)));
        wr8(WRDIVB, rd8(slope_lines));
        result.y = (u16)-rd16(RDDIVL);
        result.a = 1;
    }
    return result;
}

/*
 * @routine CD:3924 BattleGfxDrawFallingBeam
 * WHAT IT DOES: Cuts a window to a beam that comes from the top of the screen and ends between two
 * points.
 * HOW: Takes the corners of a triangle, of which the drawing uses two, and turns the data bank to the
 * hardware for it.
 * WAITS: no.
 * Entry: the triangle, 0 or 1, which also is the window. Exit: 0.
 */
u16 BattleGfxDrawFallingBeam(u16 triangle)
{
    take_corners(triangle);
    return BattleGfxFallingBeamLines(0);
}

/*
 * @routine CD:3952 BattleGfxFallingBeamLines
 * WHAT IT DOES: Puts the edges of a beam into the window table: straight down to the higher of two
 * points, and from there narrowing to the lower.
 * HOW: A third corner is put above the lower point at the height of the higher one, so the triangle
 * below has a level top. The lines above it get the edges of that top. The code for other triangles
 * is still there but, with this third corner, is not reached.
 * WAITS: no; the hardware's divisions are given their time.
 * Entry: only the high byte of the accumulator, which is 0; it goes into the first slope. Exit: 0.
 */
u16 BattleGfxFallingBeamLines(u16 kept)
{
    struct edges at;
    u8 down = rd8(corner_scratch + 1);

    if (down >= rd8(corner_scratch + 3)) {
        wr8(corner_scratch + 5, rd8(corner_scratch + 3));
        wr8(corner_scratch + 4, rd8(corner_scratch));
    } else {
        wr8(corner_scratch + 5, rd8(corner_scratch + 1));
        wr8(corner_scratch + 4, rd8(corner_scratch + 2));
    }
    sort_down();
    down = rd8(corner_scratch + 1);
    if (down == rd8(corner_scratch + 3)) {
        at = level_top(kept);
    } else {
        order_corners(corner_scratch + 2, corner_scratch + 4, CORNER_ACROSS);
        down = rd8(corner_scratch + 3);
        if (down == rd8(corner_scratch + 5)) {
            at = level_bottom(kept);
        } else {
            u16 high = top_sides(kept);

            down = rd8(corner_scratch + 5);
            wr8(slope_lines, (u8)(down - rd8(corner_scratch + 3)));
            lower_side(high, corner_scratch + 2, corner_scratch + 4);
            at = from_top_corner();
        }
    }
    BattleGfxBeamAbove(rd8(window_first_line), at.left, at.right);
    draw_lines(&at, window_middle_line, window_first_line, first_side_slope, second_slope_or_wave_whole);
    draw_lines(&at, window_last_line, window_middle_line, third_side_slope, second_slope_or_wave_whole);
    return 0;
}

/*
 * @routine CD:3B10 BattleGfxBeamAbove
 * WHAT IT DOES: Gives all lines above a height the same two edges in the window table, and leaves the
 * port into work RAM at the next line.
 * HOW: The port goes on by 1 at each access, so the two bytes of the other window are passed over by
 * reading them.
 * WAITS: no.
 * Entry: the number of lines, the left and the right edge in 256ths of a dot. Exit: 0.
 */
u16 BattleGfxBeamAbove(u8 lines, u16 left, u16 right)
{
    u8 left_dot, right_dot;

    wr8(screen_scratch, lines);
    wr16(WMADDL, window_table());
    wr8(WMADDH, WINDOWS);
    if (rd8(screen_scratch) == 0) {
        return 0;
    }
    wr16(screen_scratch + 2, left);
    wr16(screen_scratch + 4, right);
    right_dot = rd8(screen_scratch + 5);
    left_dot = rd8(screen_scratch + 3);
    do {
        wr8(WMDATA, left_dot);
        wr8(WMDATA, right_dot);
        (void)rd8(WMDATA);
        (void)rd8(WMDATA);
    } while (dec8(screen_scratch) != 0);
    return 0;
}
