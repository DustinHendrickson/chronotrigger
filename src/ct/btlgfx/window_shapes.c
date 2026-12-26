/*
 * Drawing a four-sided shape with a window's edges, a line at a time.
 *
 * The four corners stand in scratch as pairs of bytes, across and down, sorted from top to bottom. A side's
 * slope is how far it goes across from line to line, in 256ths. The edges go through the work RAM port, which
 * counts its address up by itself: a word store one place below the port sends the word's high byte, the
 * whole part.
 */
#include "ct.h"

/* Exchanges two corners. */
static void swap_corners(u32 one, u32 other)
{
    u16 first = rd16(one);
    u16 second = rd16(other);

    wr16(other, first);
    wr16(one, second);
}

/*
 * @routine D1:F8EB BattleGfxSortCorners
 * WHAT IT DOES: Sorts four corners from top to bottom.
 * HOW: Four passes over the three neighbouring pairs. Corners of one height are exchanged each time as well.
 * WAITS: no.
 * Entry: the corners in scratch. Exit: nothing.
 */
void BattleGfxSortCorners(void)
{
    int pass;
    u8 height;

    for (pass = 0; pass < 4; pass++) {
        height = rd8(corner_scratch + 1);
        if (height >= rd8(corner_scratch + 3)) {
            swap_corners(corner_scratch, corner_scratch + 2);
        }
        height = rd8(corner_scratch + 3);
        if (height >= rd8(corner_scratch + 5)) {
            swap_corners(corner_scratch + 2, corner_scratch + 4);
        }
        height = rd8(corner_scratch + 5);
        if (height >= rd8(corner_scratch + 7)) {
            swap_corners(corner_scratch + 4, corner_scratch + 6);
        }
    }
}

/* The slope of the side from one corner down to another, given as the places of their bytes. */
static u16 take_slope(u16 a, u32 upper, u32 lower, u32 slope)
{
    struct r_a16_y16 side;
    u8 value = rd8(lower + 1);

    wr8(slope_lines, (u8)(value - rd8(upper + 1)));
    wr8(slope_end, rd8(lower));
    value = rd8(upper);
    wr8(slope_start, value);
    side = BattleGfxSideSlope((u16)((a & 0xFF00) | value));
    wr16(slope, side.y);
    return side.a;
}

/*
 * @routine D1:F91D BattleGfxFourSlopes
 * WHAT IT DOES: Works out the slopes of a four-sided shape's sides.
 * HOW: From the first corner to the third, the third to the fourth, the first to the second, the second to
 * the fourth. The first corner's height is kept as the line to begin on.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the corners in scratch. Exit: a, high byte 0; the slopes in scratch.
 */
u16 BattleGfxFourSlopes(u16 a)
{
    wr8(window_first_line, rd8(corner_scratch + 1));
    a = take_slope(a, corner_scratch, corner_scratch + 4, first_side_slope);
    a = take_slope(a, corner_scratch + 4, corner_scratch + 6, second_slope_or_wave_whole);
    a = take_slope(a, corner_scratch, corner_scratch + 2, third_side_slope);
    return take_slope(a, corner_scratch + 2, corner_scratch + 6, gfx_scratch_00 + 9);
}

/*
 * @routine D1:F972 BattleGfxSideSlope
 * WHAT IT DOES: How far a side goes across on each line, in 256ths, with its sign.
 * HOW: The hardware divides the way across, as the high byte, by the lines; for a way to the left the result
 * is made negative.
 * WAITS: only for the sixteen cycles that the division takes.
 * Entry: a, high byte used (0 in use); the two places across and the number of lines in scratch. Exit: a,
 * high byte 0; y, the slope.
 */
struct r_a16_y16 BattleGfxSideSlope(u16 a)
{
    u8 to = rd8(slope_end);
    u8 from = rd8(slope_start);
    u8 way = (u8)(to - from);
    u16 slope;

    if (to >= from) {
        wr16(WRDIVL, W(way, HI(a)));
        wr8(WRDIVB, rd8(slope_lines));
        slope = rd16(RDDIVL);
    } else {
        way = (u8)-way;
        wr16(WRDIVL, W(way, HI(a)));
        wr8(WRDIVB, rd8(slope_lines));
        slope = (u16)-rd16(RDDIVL);
    }
    return (struct r_a16_y16){ 0, slope };
}

/*
 * @routine D1:F9AF BattleGfxDrawShape
 * WHAT IT DOES: Draws a four-sided shape with one of the windows.
 * HOW: Takes the shape's corners from the record given, sorts them and draws. The record's number is noted
 * for the routine that finds the line in the table.
 * WAITS: no.
 * Entry: x, the record. Exit: a, high byte 0.
 */
u16 BattleGfxDrawShape(u16 x)
{
    wr8(window_number, LO(x));
    wr8(corner_scratch, rd8(beam_corners + x));
    wr8(corner_scratch + 1, rd8(beam_corners + 2 + x));
    wr8(corner_scratch + 2, rd8(beam_corners + 4 + x));
    wr8(corner_scratch + 3, rd8(beam_corners + 6 + x));
    wr8(corner_scratch + 4, rd8(beam_corners + 8 + x));
    wr8(corner_scratch + 5, rd8(beam_corners + 10 + x));
    wr8(corner_scratch + 6, rd8(beam_corners + 12 + x));
    wr8(corner_scratch + 7, rd8(beam_corners + 14 + x));
    BattleGfxSortCorners();
    return BattleGfxFillShape(0);
}

/* The two edges that a stretch of lines goes on from, in 256ths. */
struct edges {
    u16 left;
    u16 right;
};

/* Lines between two corners' heights, as a word in scratch. */
static void count_lines(u16 a, u32 lower, u32 upper, u32 count)
{
    u8 lines = rd8(lower);

    lines = (u8)(lines - rd8(upper));
    wr16(count, (u16)((a & 0xFF00) | lines));
}

/* Draws a stretch of lines on which both sides keep their slopes. The carry goes on from sum to sum, so an
   edge can be a 256th further on. The two reads step over the other window's edges. */
static void draw_lines(struct edges *edge, u32 left_slope, u32 right_slope, u32 count)
{
    bool carry = false;

    if (rd16(count) == 0) {
        return;
    }
    do {
        edge->left = add16(edge->left, rd16(left_slope), &carry);
        wr16(WMDATA - 1, edge->left);
        edge->right = add16(edge->right, rd16(right_slope), &carry);
        wr16(WMDATA - 1, edge->right);
        (void)rd16(WMDATA - 1);
        (void)rd16(WMDATA - 1);
    } while (dec16(count) != 0);
}

/* Works out the slopes and has the port begin on the top corner's line. */
static u16 begin_at_top(u16 a)
{
    a = BattleGfxFourSlopes(a);
    return BattleGfxWindowLineFar((u16)((a & 0xFF00) | rd8(window_first_line)));
}

/*
 * @routine D1:F9E7 BattleGfxFillShape
 * WHAT IT DOES: Fills a four-sided shape whose corners are sorted, with the window's edges on each line.
 * HOW: With a level top side it puts the upper two and the lower two from left to right and draws one
 * stretch, down to the third corner. Otherwise the left one of the second and third corners is made the
 * third, and three stretches follow: to the upper of the two, to the lower of them, and to the last corner,
 * each time with the slopes of the sides that are there.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the corners in scratch. Exit: a, high byte 0.
 */
u16 BattleGfxFillShape(u16 a)
{
    struct edges edge;
    u8 one = rd8(corner_scratch + 1);

    if (one == rd8(corner_scratch + 3)) {
        one = rd8(corner_scratch);
        if (one >= rd8(corner_scratch + 2)) {
            swap_corners(corner_scratch, corner_scratch + 2);
        }
        one = rd8(corner_scratch + 4);
        if (one >= rd8(corner_scratch + 6)) {
            swap_corners(corner_scratch + 4, corner_scratch + 6);
        }
        a = begin_at_top(a);
        count_lines(a, corner_scratch + 5, corner_scratch + 3, screen_scratch);
        edge.left = W(rd8(corner_scratch), HI(a));
        edge.right = W(rd16(corner_scratch + 2), 0);
        draw_lines(&edge, first_side_slope, gfx_scratch_00 + 9, screen_scratch);
        return 0;
    }

    one = rd8(corner_scratch + 4);
    if (one < rd8(corner_scratch + 2)) {
        a = begin_at_top(a);
        count_lines(a, corner_scratch + 3, corner_scratch + 1, screen_scratch);
        count_lines(a, corner_scratch + 5, corner_scratch + 3, screen_scratch + 2);
        count_lines(a, corner_scratch + 7, corner_scratch + 5, screen_scratch + 4);
        edge.left = W(rd8(corner_scratch), HI(a));
        edge.right = edge.left;
        draw_lines(&edge, first_side_slope, third_side_slope, screen_scratch);
        draw_lines(&edge, first_side_slope, gfx_scratch_00 + 9, screen_scratch + 2);
        draw_lines(&edge, second_slope_or_wave_whole, gfx_scratch_00 + 9, screen_scratch + 4);
        return 0;
    }

    swap_corners(corner_scratch + 2, corner_scratch + 4);
    a = begin_at_top(a);
    count_lines(a, corner_scratch + 5, corner_scratch + 1, screen_scratch);
    count_lines(a, corner_scratch + 3, corner_scratch + 5, screen_scratch + 2);
    count_lines(a, corner_scratch + 7, corner_scratch + 3, screen_scratch + 4);
    edge.left = W(rd8(corner_scratch), HI(a));
    edge.right = edge.left;
    draw_lines(&edge, first_side_slope, third_side_slope, screen_scratch);
    draw_lines(&edge, second_slope_or_wave_whole, third_side_slope, screen_scratch + 2);
    draw_lines(&edge, second_slope_or_wave_whole, gfx_scratch_00 + 9, screen_scratch + 4);
    return 0;
}
