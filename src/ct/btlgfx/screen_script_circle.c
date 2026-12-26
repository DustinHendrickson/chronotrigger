/*
 * Full-screen effects of battle, script opcodes: the circles that windows are cut to. There are two,
 * each with a middle, a radius and a style; the bytes of the two lie side by side, so the number of
 * the circle, 0 or 1, is added to every place.
 *
 * A circle is drawn in two halves of its lines. First the edges of all lines from the middle to the
 * rim are worked out, then they are copied to the lines of the window table the effect shows. That
 * table is there twice, for odd and even frames.
 */
#include "ct.h"

enum {
    LINES = 0xDE,                   /* lines a window can use */
    MIDDLE_LINE = 0x80,             /* where the middle stands among the worked out edges */
    TWO_LINES = 8                   /* bytes of the window table, 4 a line */
};

enum style { ROUND, HALF_HEIGHT, DOUBLE_WIDTH };

/* An operand of the running opcode, alone or below the accumulator's high byte. */
static u8 operand(u16 n)
{
    return rd8(rd24(screen_script_pointer) + n);
}

static u16 index_operand(u16 kept, u16 n)
{
    return W(HI(kept), operand(n));
}

static void skip(u16 operands)
{
    wr16(screen_script_pointer, (u16)(rd16(screen_script_pointer) + operands));
}

/*
 * @routine CD:182A BattleGfxScreenRadiusFromVariable
 * WHAT IT DOES: Screen script opcode: gives a circle the radius an animation script counts up.
 * HOW: The operand is the circle; the radius is the last of the shared variables.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenRadiusFromVariable(u16 kept)
{
    u16 circle = index_operand(kept, 0);

    wr8(circle_radius + circle, rd8(script_variables + 15));
}

/*
 * @routine CD:1A8B BattleGfxScreenCircleShrink
 * WHAT IT DOES: Screen script opcode: makes a circle smaller, down to nothing.
 * HOW: The operand is the circle; the step is one of the shared variables.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: the same, or 0 where the radius stopped at 0.
 */
u16 BattleGfxScreenCircleShrink(u16 kept)
{
    u16 circle = index_operand(kept, 0);
    u8 radius = rd8(circle_radius + circle);
    u8 step = rd8(script_variables + 9);

    if (radius < step) {
        kept = 0;
        radius = step;
    }
    wr8(circle_radius + circle, (u8)(radius - step));
    return kept;
}

/*
 * @routine CD:1A9C BattleGfxScreenCircleGrow
 * WHAT IT DOES: Screen script opcode: makes a circle larger, up to its full radius.
 * HOW: The operand is the circle; the step and the full radius are shared variables.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenCircleGrow(u16 kept)
{
    u16 circle = index_operand(kept, 0);
    u8 radius = rd8(circle_radius + circle);

    radius += rd8(script_variables + 12);
    if (radius >= rd8(script_variables + 14)) {
        radius = rd8(script_variables + 14);
    }
    wr8(circle_radius + circle, radius);
}

/*
 * @routine CD:1E36 BattleGfxScreenCircleStyle
 * WHAT IT DOES: Screen script opcode: chooses how a circle is drawn.
 * HOW: The operand's upper half is the style, its lowest bit the circle.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenCircleStyle(u16 kept)
{
    u16 circle = W(HI(kept), operand(0) & 0x01);

    wr8(circle_style + circle, operand(0) >> 4);
}

/*
 * @routine CD:1F53 BattleGfxScreenDrawSquare
 * WHAT IT DOES: Screen script opcode: draws a square window with a circle's middle and radius.
 * HOW: The operand is the circle. All lines get the same two edges, which stop at the edges of the
 * screen; the copying is that of a plain circle. With a radius of 0 nothing is drawn. Whatever the
 * operand, the copying takes the first circle's place on the screen.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: the same, or 0 once it is drawn.
 */
u16 BattleGfxScreenDrawSquare(u16 kept)
{
    u16 circle = index_operand(kept, 0);
    u16 edges, end;
    u8 middle, radius, edge;

    wr8(screen_scratch + 4, rd8(circle_x + circle));
    radius = rd8(circle_radius + circle);
    wr8(screen_scratch, radius);
    wr8(screen_scratch + 1, radius);
    middle = rd8(screen_scratch + 4);
    radius = rd8(screen_scratch);
    if (middle < radius) {
        kept = 0;
        edge = 0;
    } else {
        edge = middle - radius;
    }
    wr8(screen_scratch, edge);
    edge = rd8(screen_scratch + 1);
    radius = edge;
    edge += rd8(screen_scratch + 4);
    if (edge < radius) {
        edge = 0xFF;
    }
    wr8(screen_scratch + 1, edge);
    radius = rd8(circle_radius + circle);
    if (radius == 0) {
        return kept;
    }
    end = (u16)(W(HI(kept), radius) << 1);
    wr16(screen_scratch + 2, end);
    edges = rd16(screen_scratch);
    end = 0;
    do {
        wr16(circle_edges_below + end, edges);
        wr16(circle_edges_above + (u16)(0x00FE - end), edges);
        end += 2;
    } while (end != rd16(screen_scratch + 2));
    wr8(circle_number, 0);
    return BattleGfxCopyCircle(0);
}

/*
 * @routine CD:24F3 BattleGfxScreenCircleOnTarget
 * WHAT IT DOES: Screen script opcode: puts a circle's middle on one of the points of the action.
 * HOW: The operand is the point, and its top bit chooses the circle. The first two points are kept on
 * the screen before that.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenCircleOnTarget(u16 kept)
{
    u16 point, circle;

    BattleGfxKeepFirstPairOnScreen();
    point = W(HI(kept), operand(0) << 1);
    circle = operand(0) >> 7;
    wr8(circle_x + circle, rd8(action_points + point));
    wr8(circle_y + circle, rd8(action_points + 1 + point));
}

/*
 * @routine CD:2FB7 BattleGfxScreenDrawCircle
 * WHAT IT DOES: Screen script opcode: draws a circle in its style.
 * HOW: The operand is the circle.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: the same, or 0 once it is drawn.
 */
u16 BattleGfxScreenDrawCircle(u16 kept)
{
    return BattleGfxDrawCircle(index_operand(kept, 0));
}

/*
 * @routine CD:2FBC BattleGfxScreenCircleMove
 * WHAT IT DOES: Screen script opcode: moves a circle and changes its radius.
 * HOW: Operands: the circle; numbers to add to its middle across and down and to its radius. The
 * middle stays above line 212.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenCircleMove(u16 kept)
{
    u16 circle = index_operand(kept, 0);
    u8 value = rd8(circle_x + circle);

    wr8(circle_x + circle, (u8)(value + operand(1)));
    value = rd8(circle_y + circle);
    value += operand(2);
    wr8(circle_y + circle, value < 0xD3 ? value : 0xD3);
    value = rd8(circle_radius + circle);
    wr8(circle_radius + circle, (u8)(value + operand(3)));
    skip(3);
}

/*
 * @routine CD:2FED BattleGfxScreenCircleSet
 * WHAT IT DOES: Screen script opcode: sets a circle.
 * HOW: Operands: the style in the upper half and the circle in the lowest bit, the middle across and
 * down, the radius.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenCircleSet(u16 kept)
{
    u16 circle = W(HI(kept), operand(0) & 0x01);

    wr8(circle_style + circle, operand(0) >> 4);
    wr8(circle_x + circle, operand(1));
    wr8(circle_y + circle, operand(2));
    wr8(circle_radius + circle, operand(3));
    skip(3);
}

/*
 * @routine CD:3189 BattleGfxDrawCircle
 * WHAT IT DOES: Draws one of the two circles in its style.
 * HOW: The half widths of its lines are worked out first; the style is the index of the routine that
 * goes on from there. A circle without a radius is not drawn.
 * WAITS: no.
 * Entry: the circle in the low byte. Exit: the same high byte, or 0 once it is drawn.
 */
u16 BattleGfxDrawCircle(u16 circle)
{
    struct r_a16_c widths;
    u16 which;

    wr8(circle_number, LO(circle));
    widths = BattleGfxCircleWidths(circle);
    if (!widths.c) {
        return widths.a;
    }
    which = W(HI(widths.a), rd8(circle_number));
    return BattleGfxDrawCircleStyle(W(HI(widths.a), rd8(circle_style + which) << 1));
}

/*
 * @routine CD:31AA BattleGfxCircleWidths
 * WHAT IT DOES: Works out how far a circle reaches to each side on every line up to an eighth of the
 * circle.
 * HOW: Goes from the middle line outwards with whole numbers only: an error term says when the width
 * must drop by 1. It stops where the line is as far from the middle as the width. The port into work
 * RAM is then set to the place of the edges for the lower half of the circle.
 * WAITS: no.
 * Entry: only the high byte of the accumulator; the circle in work RAM. Exit: 0 in the high byte and
 * true, or false for a radius of 0. The number of lines is in a scratch byte.
 */
struct r_a16_c BattleGfxCircleWidths(u16 kept)
{
    u16 circle = W(HI(kept), rd8(circle_number));
    u8 width = rd8(circle_radius + circle) & 0x7F;
    u8 error = 0xFF;
    u8 line = 0;

    if (width == 0) {
        return (struct r_a16_c){ kept & 0xFF00, false };
    }
    wr8(screen_scratch + 4, width);
    wr8(screen_scratch + 12, 0);
    for (;;) {
        u8 down;

        wr8(screen_scratch + 2, error);
        if (width < rd8(screen_scratch + 12)) {
            break;
        }
        wr8(circle_widths + line, width);
        line++;
        down = rd8(screen_scratch + 12);
        error = (u8)~(down << 1);
        error += rd8(screen_scratch + 4);
        wr8(screen_scratch + 4, error);
        inc8(screen_scratch + 12);
        if (error >= rd8(screen_scratch + 2)) {
            width--;
            error = (u8)(width << 1);
            error += rd8(screen_scratch + 4);
            wr8(screen_scratch + 4, error);
        }
    }
    wr8(screen_scratch + 2, line);
    wr8(WMADDL, LO(circle_edges_below));
    wr8(WMADDM, HI(circle_edges_below));
    wr8(WMADDH, BANK(circle_edges_below));
    return (struct r_a16_c){ BANK(circle_edges_below), true };
}

/* Stores the two edges of a line, which stop at the edges of the screen: above the middle in the
   buffer, and below it through the port. */
static void store_edges(u8 at, u32 width_place, bool below)
{
    u8 middle = rd8(screen_scratch + 6);
    u8 width = rd8(width_place);
    u8 edge = middle < width ? 0 : (u8)(middle - width);

    wr8(circle_edges_above + at, edge);
    if (below) {
        wr8(WMDATA, edge);
    }
    width = rd8(width_place);
    edge = width + rd8(screen_scratch + 8);
    if (edge < width) {
        edge = 0xFF;
    }
    wr8(circle_edges_above + 1 + at, edge);
    if (below) {
        wr8(WMDATA, edge);
    }
}

/* One line in the given style. A round circle of half the height leaves out every other line below
   the middle, where the copying is done with half as many. */
static void store_line(enum style style, u8 at, u32 width_place)
{
    if (style == DOUBLE_WIDTH) {
        wr8(screen_scratch + 12, (u8)(rd8(width_place) << 1));
        store_edges(at, screen_scratch + 12, true);
    } else if (style == HALF_HEIGHT) {
        inc8(screen_scratch + 10);
        store_edges(at, width_place, (rd8(screen_scratch + 10) & 0x01) == 0);
    } else {
        store_edges(at, width_place, true);
    }
}

/* Works out the edges of all lines of a circle, from the middle line to the rim. The eighth nearest
   the middle comes straight from the widths. For the other the widths change parts with the lines:
   wherever the width drops, the line's number is the width of one more line. */
static void circle_edges(enum style style)
{
    u16 circle = rd8(circle_number);
    u8 middle = rd8(circle_x + circle);
    u8 at = 0xFE;
    u8 line = 0;

    wr8(screen_scratch + 6, middle);
    wr8(screen_scratch + 8, middle);
    if (style == HALF_HEIGHT) {
        wr8(screen_scratch + 10, 0xFF);
    }
    do {
        store_line(style, at, circle_widths + line);
        at -= 2;
        line++;
    } while (line != rd8(screen_scratch + 2));
    wr8(circle_widths + line, 0);
    line--;
    wr8(screen_scratch + 2, (u8)(rd8(circle_widths + line) - 1));
    do {
        u8 width = rd8(circle_widths + line);

        if (width != rd8(circle_width_before + line)) {
            store_line(style, at, screen_scratch + 2);
            at -= 2;
        }
        dec8(screen_scratch + 2);
        line--;
    } while (line != 0);
}

/*
 * @routine CD:31FE BattleGfxCircleEdges
 * WHAT IT DOES: Works out the left and right edge of every line of a circle.
 * HOW: The lines above the middle go downwards in one buffer, those below it upwards in the next.
 * WAITS: no.
 * Entry: nothing; the circle and its widths in work RAM. Exit: 0.
 */
u16 BattleGfxCircleEdges(void)
{
    circle_edges(ROUND);
    return 0;
}

/*
 * @routine CD:3273 BattleGfxFlatCircleEdges
 * WHAT IT DOES: Works out the edges of a circle whose lower half is only half as high.
 * HOW: As for a round one, but every other line is not put into the lower half's buffer.
 * WAITS: no.
 * Entry: nothing; the circle and its widths in work RAM. Exit: 0.
 */
u16 BattleGfxFlatCircleEdges(void)
{
    circle_edges(HALF_HEIGHT);
    return 0;
}

/*
 * @routine CD:3337 BattleGfxWideCircleEdges
 * WHAT IT DOES: Works out the edges of an ellipse that is twice as wide as it is high.
 * HOW: As for a round one, with every width doubled.
 * WAITS: no.
 * Entry: nothing; the circle and its widths in work RAM. Exit: 0.
 */
u16 BattleGfxWideCircleEdges(void)
{
    circle_edges(DOUBLE_WIDTH);
    return 0;
}

/*
 * @routine CD:33B5 BattleGfxCircleStyleRound
 * WHAT IT DOES: Circle style 0: a plain circle.
 * HOW: Its edges, then the copy with one entry of the window table for each line of the circle.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxCircleStyleRound(void)
{
    return BattleGfxCopyCircle(BattleGfxCircleEdges());
}

/*
 * @routine CD:33BB BattleGfxCircleStyleFlat
 * WHAT IT DOES: Circle style 1: a circle with a flat lower half.
 * HOW: The edges with the lower half thinned out, and the copy for it.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxCircleStyleFlat(void)
{
    return BattleGfxCopyFlatCircle(BattleGfxFlatCircleEdges());
}

/*
 * @routine CD:33C1 BattleGfxCircleStyleColumn
 * WHAT IT DOES: Circle style 2: a column of light, straight down from the top of the screen, with a
 * rounded foot.
 * HOW: The edges of the flat circle; the copy puts the widest line on everything above the middle.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxCircleStyleColumn(void)
{
    return BattleGfxCopyColumn(BattleGfxFlatCircleEdges());
}

/*
 * @routine CD:33C7 BattleGfxCircleStyleTall
 * WHAT IT DOES: Circle style 3: an ellipse twice as high as a circle of the same width.
 * HOW: The edges of a plain circle, copied to two entries of the window table each.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxCircleStyleTall(void)
{
    return BattleGfxCopyTallCircle(BattleGfxCircleEdges());
}

/*
 * @routine CD:33CD BattleGfxCircleStyleWide
 * WHAT IT DOES: Circle style 4: an ellipse twice as wide as a circle of the same height.
 * HOW: The doubled edges, copied as for a plain circle.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxCircleStyleWide(void)
{
    return BattleGfxCopyCircle(BattleGfxWideCircleEdges());
}

/*
 * @routine CD:33D3 BattleGfxCircleStyleLarge
 * WHAT IT DOES: Circle style 5: a circle of twice the size, made of coarser steps.
 * HOW: The doubled edges, copied to two entries of the window table each.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxCircleStyleLarge(void)
{
    return BattleGfxCopyTallCircle(BattleGfxWideCircleEdges());
}

/* The circle's radius and its middle line as words, and the first of the edges to copy. */
static void copy_range_start(u16 kept)
{
    u16 circle = W(HI(kept), rd8(circle_number));

    wr16(screen_scratch, W(HI(kept), rd8(circle_radius + circle)));
    wr16(screen_scratch + 2, W(HI(kept), rd8(circle_y + circle)));
    wr16(screen_scratch + 4, (u16)(MIDDLE_LINE - rd16(screen_scratch)));
}

/* The line of the screen to begin with. What would lie above the screen is left out: `halved` where
   an edge serves two lines. */
static void copy_first_line(bool halved)
{
    u16 first = rd16(screen_scratch + 2);

    first -= rd16(screen_scratch);
    wr16(screen_scratch + 10, first);
    if (first & 0x8000) {
        first = (u16)-first;
        if (halved) {
            first >>= 1;
        }
        wr16(screen_scratch + 12, first);
        first = rd16(screen_scratch + 4);
        wr16(screen_scratch + 4, (u16)(first + rd16(screen_scratch + 12)));
        wr16(screen_scratch + 10, 0);
    }
}

/* Leaves out the edges that would lie below the screen. */
static void copy_drop_below(void)
{
    u16 end = rd16(screen_scratch + 6);

    wr16(screen_scratch + 6, (u16)(end - rd16(screen_scratch)));
}

/* Where to copy from and to: the first edge's offset, and that of its line in the window table, where
   each circle has a window of its own. The end becomes an offset as well. */
struct copy { u16 from, to; };

static struct copy copy_offsets(void)
{
    struct copy copy;

    copy.from = (u16)(rd16(screen_scratch + 4) << 1);
    wr16(screen_scratch + 6, (u16)(rd16(screen_scratch + 6) << 1));
    wr16(screen_scratch, (u16)((rd16(circle_number) & 0x0001) << 1));
    copy.to = (u16)(rd16(screen_scratch + 10) << 2);
    copy.to += rd16(screen_scratch);
    return copy;
}

/* The range for a circle whose lower half is half as high: one and a half radii in all. */
static struct copy flat_circle_range(u16 kept)
{
    u16 end;

    copy_range_start(kept);
    wr16(screen_scratch + 6, (u16)((rd16(screen_scratch) >> 1) + MIDDLE_LINE));
    copy_first_line(false);
    end = rd16(screen_scratch) >> 1;
    end += rd16(screen_scratch);
    end += rd16(screen_scratch + 10);
    if (end >= LINES) {
        wr16(screen_scratch, (u16)(end - LINES));
        copy_drop_below();
    }
    return copy_offsets();
}

/*
 * @routine CD:33D9 BattleGfxCopyTallCircle
 * WHAT IT DOES: Copies the edges of a circle to the window table, each to two entries.
 * HOW: Works out the range that lies on the screen, then copies it to the table that is not shown in
 * this frame.
 * WAITS: no.
 * Entry: only the high byte of the accumulator, which is 0. Exit: 0.
 */
u16 BattleGfxCopyTallCircle(u16 kept)
{
    struct copy copy;
    u16 end;
    u32 table;

    copy_range_start(kept);
    wr16(screen_scratch + 6, (u16)(MIDDLE_LINE + rd16(screen_scratch)));
    wr16(screen_scratch, (u16)(rd16(screen_scratch) << 1));
    copy_first_line(true);
    end = rd16(screen_scratch);
    end += rd16(screen_scratch + 2);
    if (end >= LINES) {
        wr16(screen_scratch, (u16)(end - LINES));
        wr16(screen_scratch, rd16(screen_scratch) >> 1);
        copy_drop_below();
    }
    copy = copy_offsets();
    table = (rd16(battle_frame_count) & 0x0001) ? line_table_two : line_table_one;
    do {
        u16 edges = rd16(circle_edges_above + copy.from);

        wr16(table + copy.to, edges);
        wr16(table + 4 + copy.to, edges);
        copy.from += 2;
        copy.to += TWO_LINES;
    } while (copy.from != rd16(screen_scratch + 6));
    return 0;
}

/*
 * @routine CD:347D BattleGfxCopyColumn
 * WHAT IT DOES: Copies the edges of a circle with a flat lower half, and carries its widest line up to
 * the top of the screen.
 * HOW: The circle first, then everything above its middle line is written over. A middle on the top
 * line would write the whole 64 KB; the scripts do not ask for it.
 * WAITS: no.
 * Entry: only the high byte of the accumulator, which is 0. Exit: 0.
 */
u16 BattleGfxCopyColumn(u16 kept)
{
    struct copy copy = flat_circle_range(kept);
    u16 at, end, edges;
    u32 table;

    if (copy.from != rd16(screen_scratch + 6)) {
        BattleGfxCopyEdges(copy.to, copy.from);
    }
    wr16(screen_scratch, (u16)(rd16(screen_scratch + 2) << 2));
    at = (u16)((rd16(circle_number) & 0x0001) << 1);
    end = at;
    end += rd16(screen_scratch);
    wr16(screen_scratch, end);
    table = (rd16(battle_frame_count) & 0x0001) ? line_table_two : line_table_one;
    edges = rd16(circle_edges_below);
    do {
        wr16(table + at, edges);
        at += 4;
    } while (at != rd16(screen_scratch));
    return 0;
}

/*
 * @routine CD:352D BattleGfxCopyFlatCircle
 * WHAT IT DOES: Copies the edges of a circle with a flat lower half to the window table.
 * HOW: Works out the range that lies on the screen; nothing is copied if it is empty.
 * WAITS: no.
 * Entry: only the high byte of the accumulator, which is 0. Exit: 0.
 */
u16 BattleGfxCopyFlatCircle(u16 kept)
{
    struct copy copy = flat_circle_range(kept);

    if (copy.from != rd16(screen_scratch + 6)) {
        BattleGfxCopyEdges(copy.to, copy.from);
    }
    return 0;
}

/*
 * @routine CD:35A5 BattleGfxCopyCircle
 * WHAT IT DOES: Copies the edges of a circle or square to the window table, one entry a line.
 * HOW: Works out the range that lies on the screen, and copies it.
 * WAITS: no.
 * Entry: only the high byte of the accumulator, which is 0. Exit: 0.
 */
u16 BattleGfxCopyCircle(u16 kept)
{
    struct copy copy;
    u16 end;

    copy_range_start(kept);
    wr16(screen_scratch + 6, (u16)(MIDDLE_LINE + rd16(screen_scratch)));
    copy_first_line(false);
    wr16(screen_scratch, (u16)(rd16(screen_scratch) << 1));
    end = rd16(screen_scratch);
    end += rd16(screen_scratch + 10);
    if (end >= LINES) {
        wr16(screen_scratch, (u16)(end - LINES));
        copy_drop_below();
    }
    copy = copy_offsets();
    BattleGfxCopyEdges(copy.to, copy.from);
    return 0;
}

/*
 * @routine CD:3616 BattleGfxCopyEdges
 * WHAT IT DOES: Copies a run of edges to the window table that is not shown in this frame.
 * HOW: The copying is one long row of moves without a loop, 6 bytes of code for each. The number of
 * edges decides where it is entered: that many moves before its end.
 * WAITS: no.
 * Entry: the offset in the window table, the offset of the first edge; the offset behind the last in
 * work RAM. Exit: nothing.
 */
void BattleGfxCopyEdges(u16 to, u16 from)
{
    u16 bytes, table;

    wr16(screen_scratch, from);
    bytes = rd16(screen_scratch + 6);
    bytes -= rd16(screen_scratch);
    wr16(screen_scratch + 6, bytes);
    wr16(screen_scratch + 6, (u16)((bytes << 1) + rd16(screen_scratch + 6)));
    wr16(screen_scratch + 6, (u16)(0xE7C7 - rd16(screen_scratch + 6)));
    table = (rd16(battle_frame_count) & 0x0001) ? PTR(line_table_two) : PTR(line_table_one);
    BattleGfxSpreadEdgesFar((u16)(to + table), (u16)(from + PTR(circle_edges_above)));
}
