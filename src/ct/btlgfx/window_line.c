/*
 * A window whose edge is a slanting line through the middle of the screen, and the direction from one point
 * to another. Directions are 256ths of a circle: 0 to the right, $40 down, $80 to the left, $C0 up.
 *
 * The line turns about the middle like the hand of a clock. It cuts the picture in two; one of the two
 * windows covers one side of it. The two window tables that take turns have four bytes a line of the screen:
 * left and right edge of the first window, then of the second. A line with the left edge at 255 and the right
 * one at 0 is not covered at all.
 */
#include "ct.h"

enum {
    WINDOW_LINE = 4,            /* bytes of one line */
    LINES_SIZE = 224 * WINDOW_LINE,
    HALF_SIZE = LINES_SIZE / 2,
    LAST_LINE = LINES_SIZE - WINDOW_LINE,
    SECOND_WINDOW = 0x02,       /* flag of the caller, and the offset of that window's edges */
    LEFT_ONLY = 0x00FF,         /* a word of edges: left 255, right 0 */
    EDGE = 0xFF
};

/* A coordinate loses its part of 8 dots, and the other point's coordinate moves along. */
static void round_down(u32 first, u32 second)
{
    u8 v;

    wr8(screen_scratch, rd8(first) & 0x07);
    v = rd8(first);
    wr8(first, (u8)(v - rd8(screen_scratch)));
    v = rd8(second);
    wr8(second, (u8)(v - rd8(screen_scratch)));
}

/* The distance between two coordinates, and $FF behind it if it is below 0. */
static void signed_distance(u32 first, u32 second, u32 distance)
{
    u8 a = rd8(first);
    u8 b = rd8(second);

    wr8(distance, (u8)(a - b));
    wr8(distance + 1, a < b ? 0xFF : 0x00);
}

/* The distance without its sign, as a word. */
static void plain_distance(u32 distance, u32 size)
{
    u8 v = rd8(distance);

    v ^= rd8(distance + 1);
    wr8(size, (u8)(v - rd8(distance + 1)));
    wr8(size + 1, 0);
}

/* Half of 8 or more counts as a whole step. */
static void round_up(u32 size)
{
    u16 v = rd16(size);

    if (v & 0x0004) {
        wr16(size, (u16)(v + 8));
    }
}

/*
 * @routine CE:E7CF BattleGfxScreenDirection
 * WHAT IT DOES: Works out the direction from one point of the screen to another.
 * HOW: The distances across and down, in steps of 8 dots, pick an angle of the first quarter from a table of
 * 32 by 32. The signs of the distances then turn it into the right quarter. The points themselves are moved
 * in work RAM so that the first lies on a multiple of 8.
 * WAITS: no.
 * Entry: the two points in work RAM. Exit: 0; the direction is in work RAM.
 */
u16 BattleGfxScreenDirection(void)
{
    u16 v;

    round_down(factor_or_from_point_x, factor_or_to_point_x);
    round_down(from_point_y, to_point_y);
    signed_distance(factor_or_from_point_x, factor_or_to_point_x, result_or_point_distance_x);
    signed_distance(from_point_y, to_point_y, remainder_or_point_distance_y);
    plain_distance(result_or_point_distance_x, screen_scratch + 3);
    plain_distance(remainder_or_point_distance_y, screen_scratch + 5);
    round_up(screen_scratch + 3);
    round_up(screen_scratch + 5);
    wr16(screen_scratch + 1, rd16(screen_scratch + 3) >> 3);
    v = (u16)((rd16(screen_scratch + 5) & 0xFFF8) << 2);
    wr16(screen_scratch + 7, (u16)(v + rd16(screen_scratch + 1)));
    wr8(screen_scratch, rd8(quarter_directions + rd16(screen_scratch + 7)));
    if ((rd8(result_or_point_distance_x + 1) & 0x80) == 0) {
        if (rd8(remainder_or_point_distance_y + 1) & 0x80) {
            wr8(screen_scratch, (u8)(0x80 - rd8(screen_scratch)));
        } else {
            wr8(screen_scratch, (u8)(0x80 + rd8(screen_scratch)));
        }
    } else if ((rd8(remainder_or_point_distance_y + 1) & 0x80) == 0) {
        wr8(screen_scratch, (u8)(0 - rd8(screen_scratch)));
    }
    return 0;
}

/* One byte of every line gets the same value: 16 blocks of 14 lines side by side, each from its last line
   up. */
static void fill_edge(u32 before_first, u8 value)
{
    enum { BLOCKS = 16, BLOCK_SIZE = 14 * WINDOW_LINE };
    u16 line, block;

    for (line = BLOCK_SIZE; line != 0; line -= WINDOW_LINE) {
        for (block = 0; block < BLOCKS; block++) {
            wr8(before_first + block * BLOCK_SIZE + line, value);
        }
    }
}

/*
 * @routine CE:E885 BattleGfxOpenLineWindow
 * WHAT IT DOES: Prepares the edge of a window that a slanting line will not draw: the right one at 255 while
 * the line points into the lower half of the screen, the left one at 0 while it points into the upper half.
 * HOW: The table of this frame, the window, and bit 7 of the line's direction pick the byte that is filled in
 * every line. For the upper half the noted offset of the window goes up by one, so that the drawing meets the
 * right edges.
 * WAITS: no.
 * Entry: the window's flags noted in work RAM; a, of which only the high byte counts. Exit: A's high byte.
 */
u16 BattleGfxOpenLineWindow(u16 a)
{
    bool second_table = (rd8(battle_frame_count) & 0x01) != 0;

    if ((rd8(line_angle) & 0x80) == 0) {
        if (rd8(screen_scratch) & SECOND_WINDOW) {
            fill_edge(second_table ? line_table_two_lead + 3 : line_table_one_lead + 3, EDGE);
        } else {
            fill_edge(second_table ? line_table_two_lead + 1 : line_table_one_lead + 1, EDGE);
        }
        return W(HI(a), EDGE);
    }
    if (rd8(screen_scratch) & SECOND_WINDOW) {
        fill_edge(second_table ? line_table_two_lead + 2 : line_table_one_lead + 2, 0);
    } else {
        fill_edge(second_table ? line_table_two_lead : line_table_one_lead, 0);
    }
    inc8(screen_scratch);
    return 0;
}

/*
 * @routine CE:EA7E BattleGfxDrawLineWindowFar
 * WHAT IT DOES: Draws the window with a slanting edge, for callers in other banks.
 * HOW: Calls the routine behind it.
 * WAITS: no.
 * Entry: a, the flags: bit 1 for the second window; the line in work RAM. Exit: A's high byte.
 */
u16 BattleGfxDrawLineWindowFar(u16 a)
{
    return BattleGfxDrawLineWindow(a);
}

/*
 * The lines above the upper end of a line that points into the upper half. They get the edge where the line
 * starts; at the left border of the screen they are not covered, and at the right border, where they are
 * covered from side to side, the lines as far from the bottom are closed.
 */
static void lines_above(u32 table)
{
    u16 at, mirrored;
    u8 edge;

    if ((rd8(line_angle) & 0x80) == 0) {
        return;
    }
    at = rd16(screen_scratch);
    if (at == rd16(screen_scratch + 2)) {
        return;
    }
    edge = rd8(screen_scratch + 10);
    if (edge == 0) {
        do {
            wr16(table - 1 + at, LEFT_ONLY);
            at += WINDOW_LINE;
        } while (at != rd16(screen_scratch + 2));
    } else if (edge == EDGE) {
        mirrored = (u16)(LAST_LINE + rd16(screen_scratch));
        do {
            wr8(table + at, EDGE);
            wr8(table - 1 + mirrored, EDGE);
            mirrored -= WINDOW_LINE;
            at += WINDOW_LINE;
        } while (at != rd16(screen_scratch + 2));
    } else {
        do {
            wr8(table + at, edge);
            at += WINDOW_LINE;
        } while (at != rd16(screen_scratch + 2));
    }
}

/*
 * The slanting line itself. For every line of the screen the way across is added to a sum; each time the way
 * down fits into it the edge moves a dot. The edge and the place in the table where it ended go back to the
 * caller.
 */
static u16 draw_slant(u32 table, u16 *place)
{
    u16 at = rd16(screen_scratch + 2);
    u16 edge = rd8(line_length_x);
    u16 step;
    u8 sum;

    wr16(screen_scratch, edge);
    wr16(screen_scratch + 2, edge);
    edge = rd8(line_length_y);
    wr16(screen_scratch + 4, edge);
    wr16(screen_scratch + 6, edge);
    if (edge != 0) {
        edge = rd8(screen_scratch + 10);
        step = (rd8(line_directions) & 0x80) ? 0xFFFF : 0x0001;
        do {
            sum = rd8(screen_scratch);
            while (sum >= rd8(screen_scratch + 4)) {
                sum -= rd8(screen_scratch + 4);
                edge += step;
            }
            wr8(screen_scratch, (u8)(sum + rd8(screen_scratch + 2)));
            wr8(table + at, LO(edge));
            at += WINDOW_LINE;
        } while (dec8(screen_scratch + 6) != 0);
    }
    *place = at;
    return edge;
}

/*
 * The lines below the lower end of a line that points into the lower half. They get the edge where the line
 * ended; at the right border of the screen they are not covered, and at the left border, where they are
 * covered from side to side, the lines as far from the top are closed.
 */
static void lines_below(u32 table, u16 at, u16 edge, u16 window)
{
    u16 end = LINES_SIZE + window;

    if (at == end) {
        return;
    }
    if (LO(edge) == EDGE) {
        do {
            wr16(table + at, LEFT_ONLY);
            at += WINDOW_LINE;
        } while (at < end);
    } else if (LO(edge) == 0) {
        do {
            wr8(table + at, 0);
            wr8(table + window + 1 + edge, 0);
            edge += WINDOW_LINE;
            at += WINDOW_LINE;
        } while (at < end);
    } else {
        do {
            wr8(table + at, LO(edge));
            at += WINDOW_LINE;
        } while (at < end);
    }
}

/* The other half of the screen: each line gets the turned edge of the line as far from the other end. */
static void turn_half(u32 edges, bool from_top)
{
    u16 at, mirrored;
    u8 edge;

    mirrored = LAST_LINE;
    for (at = 0; at != HALF_SIZE; at += WINDOW_LINE) {
        if (from_top) {
            edge = rd8(edges + at);
            wr8(edges + mirrored, edge ^ EDGE);
        } else {
            edge = rd8(edges + mirrored);
            wr8(edges + at, edge ^ EDGE);
        }
        mirrored -= WINDOW_LINE;
    }
}

/*
 * @routine CE:EA82 BattleGfxDrawLineWindow
 * WHAT IT DOES: Makes one window cover the part of the screen on one side of a slanting line through its
 * middle.
 * HOW: The line is worked out from the middle to the border of the screen: the slant dot by dot, then the
 * lines beyond its end. The other half of the screen is the same turned by half a circle, so its edges are
 * the first half's from the other end, taken from 255. In the lower half the left edges are drawn, in the
 * upper half the right ones. For a line that points straight to the right only the lower half is written, as
 * not covered; the upper half's left edges stay as they were in this table.
 * WAITS: no.
 * Entry: a, the flags: bit 1 for the second window; in work RAM the first line and edge, the way and
 * direction of the slant, and the line's direction. Exit: 0.
 */
u16 BattleGfxDrawLineWindow(u16 a)
{
    u8 flags = LO(a);
    u16 high, line, at, edge, window;
    u32 table;
    u8 direction;

    wr16(screen_scratch, a);
    high = BattleGfxOpenLineWindow(a);
    line = (u16)(W(HI(high), rd8(screen_scratch + 12)) << 2);
    wr16(screen_scratch + 2, (u16)(line + rd16(screen_scratch)));
    table = (rd8(battle_frame_count) & 0x01) ? line_table_two : line_table_one;
    lines_above(table);
    edge = draw_slant(table, &at);
    window = flags & SECOND_WINDOW;
    direction = rd8(line_angle);
    if (direction & 0x80) {
        turn_half(table + window + 1, true);
    } else if (direction == 0) {
        for (at = 0; at != HALF_SIZE; at += WINDOW_LINE) {
            wr16(table + HALF_SIZE + window + at, LEFT_ONLY);
        }
    } else {
        lines_below(table, at, edge, window);
        turn_half(table + window, false);
    }
    return 0;
}
