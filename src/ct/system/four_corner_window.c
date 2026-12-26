/* A window with four free corners: its four sides are drawn into a table of left and right edges by screen
   line. */
#include "ct.h"

enum {
    /* Where the drawing starts: the side that leaves the topmost corner. */
    FIRST_CORNER = VER(0x0F35, 0x0F76),
    SECOND_CORNER = VER(0x0F48, 0x0F89),
    THIRD_CORNER = VER(0x0F5B, 0x0F9C),
    FOURTH_CORNER = VER(0x0F6E, 0x0FAF),
    CLOSED_LINE = 0x0001        /* left edge 1, right edge 0: no window on this line */
};

/* A corner is two bytes, column and line, and is taken two bytes at a time each; the high bytes are cleared
   later. */
static bool draw_side(u32 from, u32 to)
{
    wr16(corner_side_from_x, rd16(from));
    wr16(window_shape_work_55, rd16(from + 1));
    wr16(corner_side_to_x, rd16(to));
    wr16(corner_side_to_y, rd16(to + 1));
    return SystemWindowSide();
}

/* Carries the closed line at `from` on over the lines after it, count and one more bytes. */
static void close_lines(u8 bank, u16 from, u16 count)
{
    move_up(AT(bank, from + 2), AT(bank, from), (u32)count + 1);
}

/*
 * @routine C3:0EFA SystemFourCornerWindow
 * WHAT IT DOES: Draws a window with four corners anywhere on the screen, a beam or a tilted frame, as a table
 * of screen lines.
 * HOW: Finds the topmost corner and goes round from there, four sides in all. The sides going down give one
 * edge of the lines; from the first side that goes up on, they give the other.
 * WAITS: no.
 * Entry: the four corners in turn, column and line, and the table's address and bank in work RAM. Exit:
 * nothing; the registers are kept.
 */
void SystemFourCornerWindow(void)
{
    u16 start;
    u8 top;

    wr8(corner_window_top + 1, 0);
    start = FIRST_CORNER;
    wr16(window_scratch + 6, start);
    top = rd8(window_corners + 1);
    if (top >= rd8(window_corners + 3)) {
        start = SECOND_CORNER;
        top = rd8(window_corners + 3);
    }
    if (top >= rd8(window_corners + 5)) {
        start = THIRD_CORNER;
        top = rd8(window_corners + 5);
    }
    if (top >= rd8(window_corners + 7)) {
        start = FOURTH_CORNER;
        top = rd8(window_corners + 7);
    }
    wr8(corner_window_top, top);
    wr16(window_scratch + 4, 4);
    wr16(window_scratch, start);
    SystemWindowFirstSide(rd16(window_scratch));
}

/*
 * @routine C3:0F35 SystemWindowSideOne
 * WHAT IT DOES: Draws the side from the first corner to the second and goes on round the window.
 * HOW: The side drawing itself ends the round after four.
 * WAITS: no.
 * Entry: the corners in work RAM. Exit: nothing.
 */
void SystemWindowSideOne(void)
{
    if (draw_side(window_corners, window_corners + 2)) {
        return;
    }
    SystemWindowSideTwo();
}

/*
 * @routine C3:0F48 SystemWindowSideTwo
 * WHAT IT DOES: Draws the side from the second corner to the third and goes on round the window.
 * HOW: The side drawing itself ends the round after four.
 * WAITS: no.
 * Entry: the corners in work RAM. Exit: nothing.
 */
void SystemWindowSideTwo(void)
{
    if (draw_side(window_corners + 2, window_corners + 4)) {
        return;
    }
    SystemWindowSideThree();
}

/*
 * @routine C3:0F5B SystemWindowSideThree
 * WHAT IT DOES: Draws the side from the third corner to the fourth and goes on round the window.
 * HOW: The side drawing itself ends the round after four.
 * WAITS: no.
 * Entry: the corners in work RAM. Exit: nothing.
 */
void SystemWindowSideThree(void)
{
    if (draw_side(window_corners + 4, window_corners + 6)) {
        return;
    }
    SystemWindowSideFour();
}

/*
 * @routine C3:0F6E SystemWindowSideFour
 * WHAT IT DOES: Draws the side from the fourth corner back to the first and goes on round the window.
 * HOW: The side drawing itself ends the round after four.
 * WAITS: no.
 * Entry: the corners in work RAM. Exit: nothing.
 */
void SystemWindowSideFour(void)
{
    if (draw_side(window_corners + 6, window_corners)) {
        return;
    }
    SystemWindowSideOne();
}

/*
 * @routine C3:0F83 SystemWindowSide
 * WHAT IT DOES: Draws one side of the four-cornered window; after the fourth it closes the lines above and
 * below it.
 * HOW: The first side that goes up starts the other edge: the table's address goes one byte on, and the line
 * the side starts on is kept as the window's last. After the fourth side the lines from that one to the
 * table's end and those above the topmost corner are filled with closed lines by a block move, and the return
 * address of the side that called is dropped, so that the whole window is done.
 * WAITS: no.
 * Entry: the side's two ends in work RAM. Exit: true if this was the last side.
 */
bool SystemWindowSide(void)
{
    u16 line, count, to;
    bool second_bank;
    u8 bank;

    clear16(window_shape_work_55, 0xFF00);
    clear16(corner_side_to_y, 0xFF00);
    line = rd16(corner_side_to_y);
    if ((u16)(line - rd16(window_shape_work_55)) & 0x8000 && rd16(window_scratch + 6) != 0) {
        (void)inc16(window_shape_work_50);
        wr16(corner_window_bottom, rd16(window_shape_work_55));
        wr16(window_scratch + 6, 0);
    }
    SystemWindowSlope();
    if (dec16(window_scratch + 4) != 0) {
        return false;
    }

    second_bank = rd16(window_shape_work_52) & 1;
    bank = second_bank ? 0x7F : 0x7E;
    (void)dec16(window_shape_work_50);
    count = (u16)(0x0100 - rd16(corner_window_bottom) - 1);
    wr16(window_scratch, (u16)((count << 1) - 1));
    to = (u16)(rd16(corner_window_bottom) << 1);
    to = (u16)(to + rd16(window_shape_work_50));
    wr16(rd24(window_shape_work_50), CLOSED_LINE);
    wr16(AT(bank, to), CLOSED_LINE);
    count = rd16(window_scratch);
    if (count != 0) {
        close_lines(bank, to, count);
        to = rd16(window_shape_work_50);
        count = rd16(corner_window_top);
        if (count != 0) {
            close_lines(bank, to, (u16)((count << 1) - 1));
        }
    }
    SystemWindowSideDone();
    return true;
}

/*
 * @routine C3:1001 SystemWindowFlatSide
 * WHAT IT DOES: Draws a side that lies on a single line: that line gets both edges, the left one first.
 * HOW: Orders the two columns and writes them into this line's and the next line's place in the table.
 * WAITS: no.
 * Entry: the side's two ends in work RAM. Exit: nothing.
 */
void SystemWindowFlatSide(void)
{
    u16 at = (u16)((rd16(window_shape_work_55) & 0x00FF) << 1);
    u8 column = rd8(corner_side_from_x), other;

    if ((u8)(column - rd8(corner_side_to_x)) & 0x80) {
        wr8(rd24(window_shape_work_50) + at, column);
        column = rd8(corner_side_to_x);
    } else {
        other = rd8(corner_side_to_x);
        wr8(rd24(window_shape_work_50) + at, other);
        column = rd8(corner_side_from_x);
    }
    at += 2;
    wr8(rd24(window_shape_work_50) + at, column);
    SystemWindowSideDone();
}

/* The slope itself: for each line down, the column moves on by the width until the error term says stop. */
static void draw_slope(u8 bank, u16 at, u16 column, bool to_left, bool carry)
{
    do {
        u16 error = rd16(window_scratch + 12);

        if ((error & 0x8000) == 0) {
            do {
                column = (u16)(to_left ? column - 1 : column + 1);
                error = sub16(error, rd16(window_scratch + 10), &carry);
            } while ((error & 0x8000) == 0);
        }
        error = add16(error, rd16(window_scratch + 8), &carry);
        wr16(window_scratch + 12, error);
        wr8(AT(bank, at), LO(column));
        at += 2;
    } while (dec8(window_scratch + 2) != 0);
}

/*
 * @routine C3:1025 SystemWindowSlope
 * WHAT IT DOES: Draws one side of the window: one edge for each line from its upper end to its lower.
 * HOW: Turns the side round if it goes up, then steps along it with an error term. A side to the left starts
 * with the term's sign the other way about, and the carry runs from sum to sum, so the edge can lie a column
 * off. A side on a single line goes to a routine of its own.
 * WAITS: no.
 * Entry: the side's two ends and the table's address in work RAM. Exit: nothing; the registers are kept.
 */
void SystemWindowSlope(void)
{
    u8 bank, height, first, last;
    u16 at, column, width, start, error;
    bool carry, to_left;

    bank = rd8(window_shape_work_52);
    wr8(corner_side_from_x + 1, 0);
    wr8(corner_side_to_x + 1, 0);
    wr8(window_shape_work_55 + 1, 0);
    wr8(corner_side_to_y + 1, 0);
    wr8(window_scratch + 11, 0);
    last = rd8(corner_side_to_y);
    first = rd8(window_shape_work_55);
    if (last == first) {
        SystemWindowFlatSide();
        return;
    }
    height = (u8)(last - first);
    if (last < first) {
        u16 lower = rd16(corner_side_to_x), upper = rd16(corner_side_from_x);

        wr16(corner_side_from_x, lower);
        wr16(corner_side_to_x, upper);
        lower = rd16(corner_side_to_y);
        upper = rd16(window_shape_work_55);
        wr16(window_shape_work_55, lower);
        wr16(corner_side_to_y, upper);
        height = (u8)(upper - rd8(window_shape_work_55));
    }
    wr8(window_scratch + 10, height);
    wr8(window_scratch + 2, height);
    at = (u16)(rd16(window_shape_work_55) << 1);
    at = (u16)(at + rd16(window_shape_work_50));
    column = rd16(corner_side_from_x);
    width = rd16(corner_side_to_x);
    start = rd16(corner_side_from_x);
    carry = true;
    width = sub16(width, start, &carry);
    to_left = width >> 15;
    if (to_left) {
        width = (u16)-width;
        wr16(window_scratch + 8, width);
        error = rd16(window_scratch + 10);
        error = sub16(error, rd16(window_scratch + 8), &carry);
    } else {
        wr16(window_scratch + 8, width);
        carry = true;
        error = sub16(width, rd16(window_scratch + 10), &carry);
    }
    wr16(window_scratch + 12, error);
    draw_slope(bank, at, column, to_left, carry);
    SystemWindowSideDone();
}

/*
 * @routine C3:10BA SystemWindowSideDone
 * WHAT IT DOES: The common way out of the four-cornered window's routines.
 * HOW: The original takes back the flags, the data bank and the direct page its jumper had put on the stack;
 * here there is nothing to do.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SystemWindowSideDone(void)
{
}
