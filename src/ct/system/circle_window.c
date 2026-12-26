/* A round window: a table of a left and a right edge for each screen line, for the window registers. */
#include "ct.h"

enum {
    WHOLE_TABLE = 0x01C0,       /* 224 lines of two bytes, as a block move's count */
    LINES = 0x00E0,
    LAST_LINE = 0x00DF,
    CLOSED_LINE = 0x0001,       /* left edge 1, right edge 0: no window on this line */
    LAST_COLUMN = 0x00FF,
    SHAPE = 0x7F,               /* 0 a circle, 1 the lower half pressed to half its height */
    UPPER_HALF_ONLY = 0x80
};

static u8 table_bank(void)
{
    return rd8(corner_side_to_x + 1) & 1 ? 0x7F : 0x7E;
}

/* One line's edges, reach columns to either side of the centre and held to the screen. The left edge is
   written as a word and the right one over its high byte. */
static void put_edges(u32 line, u16 reach, bool *carry, bool clean)
{
    u16 edge = add16((u16)-reach, rd16(window_shape_work_50), carry);

    if (edge & 0x8000) {
        edge = 0;
    }
    wr16(line, edge);
    if (clean) {
        *carry = false;
    }
    edge = add16(reach, rd16(window_shape_work_50), carry);
    *carry = edge >= LAST_COLUMN;
    if (((u16)(edge - LAST_COLUMN) & 0x8000) == 0) {
        edge = LAST_COLUMN;
    }
    wr8(line + 1, (u8)edge);
}

/*
 * @routine C3:0077 SystemCircleWindow
 * WHAT IT DOES: Draws a round window, the light that closes or opens around a spot, as a table of screen
 * lines.
 * HOW: The upper half is worked out by stepping along an eighth of a circle with an error term, two lines a
 * step, and written upwards from the centre line. The lower half is the upper one read backwards, every line
 * of it, or every second for the pressed shape. The lines left above and below are closed. The carry of each
 * sum goes into the next in several places, so an edge can lie a column off; that is the original's drawing.
 * A radius of 0 closes the whole table.
 * WAITS: no.
 * Entry: shape 0 or 1, with bit 7 for the upper half alone; the centre's column and line, the radius, and the
 * table's address and bank in work RAM. Exit: nothing; the registers are kept.
 */
void SystemCircleWindow(u8 shape)
{
    u16 radius, middle, down, across, sum, from, to, lines;
    u8 bank, half;
    bool carry;

    wr8(window_shape_work_51, 0);
    wr8(corner_side_from_x, 0);
    wr8(window_shape_work_55, 0);
    bank = table_bank();
    radius = rd16(corner_side_from_x + 1);
    if (radius == 0) {
        SystemCloseLinesFromTop(WHOLE_TABLE, table_bank());
        SystemWindowDone(0, 0);        /* the caller's registers, which nothing here changes */
        return;
    }

    carry = radius >> 15;
    wr16(window_scratch + 2, (u16)(radius << 1));
    wr16(window_scratch + 2, sub16(3, rd16(window_scratch + 2), &carry));
    middle = (u16)(rd16(window_shape_work_52) << 1);
    middle = (u16)(middle + rd16(window_shape_work_55 + 1));
    wr16(window_scratch + 4, middle);
    carry = middle & 1;
    wr16(window_scratch + 6, middle >> 1);
    down = radius;
    across = 0;
    for (;;) {
        u16 line, old;
        bool on;

        /* the line `down` above the centre reaches `across` to each side */
        wr16(window_scratch, down);
        line = rd16(window_scratch + 6);
        line = sub16(line, rd16(window_scratch), &carry);
        carry = line >> 15;
        put_edges(AT(bank, line << 1), across, &carry, false);

        /* and the line `across` above it reaches `down` */
        down = rd16(window_scratch);
        wr16(window_scratch, across);
        line = (u16)(rd16(window_scratch + 4) - 2);
        wr16(window_scratch + 4, line);
        put_edges(AT(bank, line), down, &carry, true);

        across = rd16(window_scratch);
        sum = rd16(window_scratch + 2);
        if (sum & 0x8000) {
            carry = across >> 14 & 1;
            sum = add16((u16)(across << 2), 6, &carry);
        } else {
            wr16(window_scratch, down);
            down--;
            sum = sub16(across, rd16(window_scratch), &carry);
            carry = sum >> 14 & 1;
            sum = add16((u16)(sum << 2), 10, &carry);
        }
        wr16(window_scratch + 2, add16(sum, rd16(window_scratch + 2), &carry));
        wr16(window_scratch, across);
        across++;
        old = rd16(window_scratch);
        carry = down >= old;
        on = ((u16)(down - old) & 0x8000) == 0;
        if (!on) {
            break;
        }
    }

    /* the lower half */
    from = middle;
    to = middle;
    wr16(window_scratch, (u16)(rd16(corner_side_from_x + 1) + 1));
    wr16(window_scratch + 2, shape);
    half = shape & SHAPE;
    if (half > 1) {
        SystemWindowDone(0, 0);
        return;
    }
    if (half == 1) {
        wr16(window_scratch, rd16(window_scratch) >> 1);
        lines = rd16(window_scratch);
        if (lines & 0x8000 || lines == 0) {
            SystemWindowDone(0, 0);
            return;
        }
    }
    do {
        from = (u16)(from - (half == 1 ? 4 : 2));
        wr16(AT(bank, to), rd16(AT(bank, from)));
        to += 2;
    } while (dec16(window_scratch) != 0);
    if (rd16(window_scratch + 2) & UPPER_HALF_ONLY) {
        SystemWindowDone(0, 0);
        return;
    }

    /* the lines below it */
    lines = rd16(corner_side_from_x + 1);
    if (half == 1) {
        lines >>= 1;
    }
    lines = (u16)(lines + rd16(window_shape_work_52));
    if ((u16)(lines - LAST_LINE) & 0x8000) {
        wr16(window_scratch, lines);
        to = (u16)((lines << 1) + rd16(window_shape_work_55 + 1));
        lines = (u16)(LINES - rd16(window_scratch) - 1);
        wr16(window_scratch, (u16)((lines << 1) - 1));
        SystemCloseLines(to, table_bank());
    }

    /* the lines above it */
    lines = rd16(window_shape_work_52);
    lines = (u16)(lines - rd16(corner_side_from_x + 1));
    if (lines != 1 && ((u16)(lines - 1) & 0x8000) == 0) {
        SystemCloseLinesFromTop((u16)(((lines - 1) << 1) - 1), table_bank());
    }
    SystemWindowDone(0, 0);
}

/*
 * @routine C3:01BD SystemWindowDone
 * WHAT IT DOES: The common way out of the round window and the window wipe.
 * HOW: The original takes back the registers it had put on the stack; here there is nothing to do.
 * WAITS: no.
 * Entry: across and down the caller's Y and X. Exit: nothing.
 */
void SystemWindowDone(u16 across, u16 down)
{
    (void)across;
    (void)down;
}

/*
 * @routine C3:01C6 SystemCloseLinesFromTop
 * WHAT IT DOES: Closes the window on the first lines of the table.
 * HOW: Notes the count and goes on with the routine below, from the table's start.
 * WAITS: no.
 * Entry: count the bytes to close after the first line's, less one; the table's bank. Exit: nothing.
 */
void SystemCloseLinesFromTop(u16 count, u8 bank)
{
    wr16(window_scratch, count);
    SystemCloseLines(rd16(window_shape_work_55 + 1), bank);
}

/*
 * @routine C3:01CA SystemCloseLines
 * WHAT IT DOES: Closes the window on a run of lines.
 * HOW: Writes one closed line and lets a block move carry it on over the lines after it.
 * WAITS: no.
 * Entry: line where in the table, bank its bank; the count, less one, in work RAM. Exit: nothing.
 */
void SystemCloseLines(u16 line, u8 bank)
{
    u16 count;

    wr16(AT(bank, line), CLOSED_LINE);
    bank = rd16(corner_side_to_x + 1) & 1 ? 0x7F : 0x7E;    /* the same one, told from its number */
    count = rd16(window_scratch);
    move_up(AT(bank, line + 2), AT(bank, line), (u32)count + 1);
}
