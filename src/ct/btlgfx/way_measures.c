/*
 * The way between two points of the battle field: how long it is each way, and how a figure's steps
 * divide it.
 */
#include "ct.h"

/*
 * Measures one side of the way: the difference as a number with a sign in two bytes, and a mark if it
 * goes to the left or up.
 */
static void take_difference(u32 to, u32 from, u32 difference, u32 backwards)
{
    bool ahead = true;
    u8 end = rd8(to);

    wr8(difference, sub8(end, rd8(from), &ahead));
    wr8(difference + 1, ahead ? 0 : 0xFF);
    if (!ahead) {
        inc8(backwards);
    }
}

/* The difference without its sign. */
static void take_length(u32 difference, u32 length)
{
    u8 low = rd8(difference);
    u8 sign = rd8(difference + 1);

    low ^= sign;
    wr8(length, low - rd8(difference + 1));
    wr8(length + 1, 0);
}

static void measure_way(void)
{
    take_difference(way_end_x, way_start_x, way_difference_x, gfx_work_2);
    take_difference(way_end_y, way_start_y, way_difference_y, gfx_work_2 + 1);
    take_length(way_difference_x, way_length_x);
    take_length(way_difference_y, way_length_y);
}

static void turn_sign(u32 word)
{
    wr16(word, (u16)-rd16(word));
}

/*
 * @routine C1:6549 BattleGfxWayQuarter
 * WHAT IT DOES: Shortens a way to its first quarter. Two of the leaping commands use it, to work out
 * the start of a leap whose steps are then made four times as many.
 * HOW: Measures the way, takes a quarter of both sides, and puts the end so far from the start.
 * WAITS: no.
 * Entry: the two points in the working places. Exit: nothing; the end has moved.
 */
void BattleGfxWayQuarter(void)
{
    u8 at;

    wr8(gfx_work_2, 0);
    wr8(gfx_work_2 + 1, 0);
    measure_way();
    at = rd8(way_length_x);
    wr8(way_length_x, at >> 2);
    at = rd8(way_length_y);
    wr8(way_length_y, at >> 2);
    if (rd8(gfx_work_2) == 0) {
        at = rd8(way_start_x);
        wr8(way_end_x, at + rd8(way_length_x));
    } else {
        at = rd8(way_start_x);
        wr8(way_end_x, at - rd8(way_length_x));
    }
    if (rd8(gfx_work_2 + 1) == 0) {
        at = rd8(way_start_y);
        wr8(way_end_y, at + rd8(way_length_y));
    } else {
        at = rd8(way_start_y);
        wr8(way_end_y, at - rd8(way_length_y));
    }
}

/*
 * @routine C1:65BA BattleGfxWaySteps
 * WHAT IT DOES: Works out the step a figure takes each time on a straight way: one dot along the longer
 * side, and the right part of a dot along the shorter.
 * HOW: Steps are words with 8 bits after the point. The shorter side times 256 is divided by the
 * longer; both get their signs. Which side is longer is marked, and the longer side is kept too, whole
 * and halved.
 * WAITS: no.
 * Entry: the two points in the working places. Exit: A's high byte.
 */
u16 BattleGfxWaySteps(void)
{
    u16 high;
    u8 across;

    wr16(gfx_work_2, 0);
    wr16(gfx_work_3, 0);
    wr16(gfx_work_10, 0);
    measure_way();
    across = rd8(way_length_x);
    if (across >= rd8(way_length_y)) {
        wr8(division_divisor, across);
        wr8(dash_wait, across);
        wr8(gfx_work_3, across >> 1);
        wr16(dividend, BattleGfxTimes256(rd8(way_length_y)));
        high = BattleGfxDivide();
        wr16(way_step_y, rd16(division_quotient));
        wr16(way_step_x, 0x0100);
    } else {
        u8 down;

        inc8(gfx_work_10);
        down = rd8(way_length_y);
        wr8(division_divisor, down);
        wr8(dash_wait, down);
        wr8(gfx_work_3, down >> 1);
        wr16(dividend, BattleGfxTimes256(rd8(way_length_x)));
        high = BattleGfxDivide();
        wr16(way_step_x, rd16(division_quotient));
        wr16(way_step_y, 0x0100);
    }
    if (rd8(gfx_work_2) != 0) {
        turn_sign(way_step_x);
        high = 0;
    }
    if (rd8(gfx_work_2 + 1) != 0) {
        turn_sign(way_step_y);
        high = 0;
    }
    return high;
}

/*
 * @routine C1:6671 BattleGfxWayPeak
 * WHAT IT DOES: Works out a high leap: its steps, and the point in the air above the middle of the way.
 * HOW: The way is done in 64 steps, so a step is the length times four, with 8 bits after the point.
 * The peak is 64 dots above the middle, but not above the edge of the field. A wait of 36 frames is
 * set for a partner who is to meet the leaper there.
 * WAITS: no.
 * Entry: the two points in the working places. Exit: nothing.
 */
void BattleGfxWayPeak(void)
{
    u8 half, at;

    wr16(gfx_work_2, 0);
    wr16(gfx_work_3, 0);
    measure_way();
    wr16(way_step_x, (u16)(rd16(way_length_x) << 2));
    wr16(way_step_y, (u16)(rd16(way_length_y) << 2));
    if (rd8(gfx_work_2) != 0) {
        turn_sign(way_step_x);
        half = rd8(way_length_x) >> 1;
        wr8(gfx_work_2, half);
        at = rd8(way_start_x);
        wr8(leap_peak_x, at - rd8(gfx_work_2));
    } else {
        half = rd8(way_length_x) >> 1;
        wr8(leap_peak_x, half + rd8(way_start_x));
    }
    if (rd8(gfx_work_2 + 1) != 0) {
        turn_sign(way_step_y);
        half = rd8(way_length_y) >> 1;
        wr8(gfx_work_2 + 1, half);
        at = rd8(way_start_y);
        wr8(leap_peak_y, at - rd8(gfx_work_2 + 1));
    } else {
        half = rd8(way_length_y) >> 1;
        wr8(leap_peak_y, half + rd8(way_start_y));
    }
    at = rd8(leap_peak_y);
    wr8(leap_peak_y, at >= 0x40 ? at - 0x40 : 0);
    wr8(leap_wait, 0x24);
    wr8(leap_wait + 1, 0);
}
