/*
 * Effects made with the two windows' edges, line by line.
 *
 * Two tables, one for even and one for odd frames, hold four bytes for each line: left and right edge of the
 * first window, then of the second. A left edge past the right one closes the window on that line. A routine
 * writes the table of the frame that comes, while the other one is shown.
 */
#include "ct.h"

enum {
    LINE_BYTES = 4,
    WHOLE_LINE = 0xFF00,        /* edges 0 and 255 */
    NO_WINDOW = 0x00FF,         /* edges 255 and 0 */
    BLOCKS = 8,
    BLOCK_BYTES = 0x70          /* 28 lines */
};

static bool odd_frame(void)
{
    return (rd16(battle_frame_count) & 0x0001) != 0;
}

/*
 * @routine D1:EBFF BattleGfxScreenSwingBeam
 * WHAT IT DOES: Draws a beam from above that swings from side to side and ends on the target.
 * HOW: The top's left end swings by up to 40 points about 176, by the sine of the frame's number; the beam is
 * 32 wide at the top and at the target. The four corners go into the record that the operand names, and the
 * common routine draws them.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the operand, which record. Exit: a, high byte 0.
 */
u16 BattleGfxScreenSwingBeam(u16 a)
{
    enum { SWING = 0x28, TOP_LEFT = 0xB0, WIDE = 0x20 };
    u16 high = a & 0xFF00;
    u16 record;
    u8 angle;
    u8 side;

    wr8(WRMPYA, SWING);
    angle = rd8(battle_frame_count);
    wr8(WRMPYB, rd8(sine_sizes + (high | angle)));
    record = high | rd8(rd24(screen_script_pointer));
    side = rd8(RDMPYH);
    if (angle & 0x80) {
        side = (u8)-side;
    }
    side = (u8)(side + TOP_LEFT);
    wr8(beam_corners + record, side);
    wr8(beam_corners + 2 + record, 0);
    wr8(beam_corners + 4 + record, (u8)(side + WIDE));
    wr8(beam_corners + 6 + record, 0);
    side = (u8)(rd8(action_points) - WIDE / 2);
    wr8(beam_corners + 8 + record, side);
    wr8(beam_corners + 12 + record, (u8)(side + WIDE));
    side = rd8(action_points + 1);
    wr8(beam_corners + 10 + record, side);
    wr8(beam_corners + 14 + record, side);
    return BattleGfxDrawShape(record);
}

/* The upright bar: the first window as wide on every line. */
static void draw_upright(void)
{
    enum { FULL = 8, QUARTER_BYTES = 0xD4 };
    bool carry;
    u8 edge;
    u16 at;
    u16 edges;
    u32 quarter;
    u32 table;

    edge = rd8(action_points);
    carry = true;
    edge = sub8(edge, rd8(window_wave_count), &carry);
    wr8(screen_scratch, carry ? edge : 0);
    edge = rd8(action_points);
    carry = false;
    edge = add8(edge, rd8(window_wave_count), &carry);
    wr8(screen_scratch + 1, carry ? 0xFF : edge);
    if (rd8(window_wave_count) < FULL) {
        inc8(window_wave_count);
    }

    table = odd_frame() ? line_table_two : line_table_one;
    edges = rd16(screen_scratch);
    for (at = 0; at != QUARTER_BYTES; at += LINE_BYTES) {
        for (quarter = 0; quarter < 4; quarter++) {
            wr16(table + quarter * QUARTER_BYTES + at, edges);
        }
    }
}

/* The bar across: the second window over the whole width, on the lines about the target. */
static void draw_across(void)
{
    enum { FULL = 9, LINES = 0xD4 };
    bool carry;
    u8 edge;
    u16 at;
    u32 table;

    edge = rd8(action_points + 1);
    carry = true;
    edge = sub8(edge, rd8(window_wave_count + 1), &carry);
    wr8(screen_scratch, carry ? edge : 0);
    edge = rd8(action_points + 1);
    carry = false;
    edge = add8(edge, rd8(window_wave_count + 1), &carry);
    wr8(screen_scratch + 1, carry || edge >= LINES ? LINES : edge);
    if (rd8(window_wave_count + 1) < FULL) {
        inc8(window_wave_count + 1);
    }

    at = (u16)(rd8(screen_scratch) << 2);
    wr16(screen_scratch, (u16)((rd16(screen_scratch + 1) & 0x00FF) << 2));
    if (at == rd16(screen_scratch)) {
        return;
    }
    table = odd_frame() ? line_table_two + 2 : line_table_one + 2;
    do {
        wr16(table + at, WHOLE_LINE);
        at += LINE_BYTES;
    } while (at != rd16(screen_scratch));
}

/*
 * @routine D1:EDCD BattleGfxScreenCrossBar
 * WHAT IT DOES: Draws one of the two bars of a cross that opens over the target: the upright one, or the one
 * across.
 * HOW: Each frame the bar is a point wider to both sides, up to 8 or 9. The upright bar is the first window,
 * the same on all 212 lines; the other is the second window, whole lines about the target's height.
 * WAITS: no.
 * Entry: the operand, 0 for upright. Exit: a, high byte 0.
 */
u16 BattleGfxScreenCrossBar(void)
{
    if (rd8(rd24(screen_script_pointer)) == 0) {
        draw_upright();
    } else {
        draw_across();
    }
    return 0;
}

/*
 * @routine D1:F5CD BattleGfxScreenKeepPoints
 * WHAT IT DOES: Notes where the action's first three points are, in one of two sets of corners.
 * HOW: The operand picks the set: the ways across and down of each point go to the triangle's own tables.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the operand. Exit: nothing.
 */
void BattleGfxScreenKeepPoints(u16 a)
{
    u16 set = (u16)((a & 0xFF00) | rd8(rd24(screen_script_pointer)));

    wr8(triangle_corners + set, rd8(action_points));
    wr8(triangle_corners + 4 + set, rd8(action_points + 2));
    wr8(triangle_corners + 8 + set, rd8(action_points + 4));
    wr8(triangle_corners + 2 + set, rd8(action_points + 1));
    wr8(triangle_corners + 6 + set, rd8(action_points + 3));
    wr8(triangle_corners + 10 + set, rd8(action_points + 5));
}

/*
 * @routine D1:F5F5 BattleGfxEchoWindow
 * WHAT IT DOES: Gives the second window the shape that the first one had a frame ago.
 * HOW: Copies the first window's edges from the other frame's table, 224 lines, eight lines 28 apart at a
 * time.
 * WAITS: no.
 * Entry: nothing. Exit: a, high byte 0.
 */
u16 BattleGfxEchoWindow(void)
{
    bool odd = odd_frame();
    u32 from = odd ? line_table_one : line_table_two;
    u32 to = odd ? line_table_two + 2 : line_table_one + 2;
    u32 at;
    u32 block;
    u16 line;

    for (line = 0; line != BLOCK_BYTES; line += LINE_BYTES) {
        for (block = 0; block < BLOCKS; block++) {
            at = block * BLOCK_BYTES + line;
            wr16(to + at, rd16(from + at));
        }
    }
    return 0;
}

/*
 * @routine D1:FB68 BattleGfxScreenNarrowBand
 * WHAT IT DOES: The script's command that makes the band in the middle of the picture narrower.
 * HOW: Adds the operand to the band's distance from both sides.
 * WAITS: no.
 * Entry: the operand. Exit: nothing.
 */
void BattleGfxScreenNarrowBand(void)
{
    u8 edge = rd8(window_fill_count + 1);

    wr8(window_fill_count + 1, (u8)(edge + rd8(rd24(screen_script_pointer))));
}

/*
 * @routine D1:FB72 BattleGfxScreenMiddleBand
 * WHAT IT DOES: Draws a band across the middle of the picture that opens up and down.
 * HOW: The operand is added to the band's half height. From line 106 up and down by that much, the first
 * window is open between the band's two sides.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the operand. Exit: a, high byte 0.
 */
u16 BattleGfxScreenMiddleBand(u16 a)
{
    enum { MIDDLE = 0x6A };
    u8 value = rd8(window_fill_count);
    u16 at;
    u16 edges;
    u32 table;

    wr8(window_fill_count, (u8)(value + rd8(rd24(screen_script_pointer))));
    value = rd8(window_fill_count + 1);
    wr8(screen_scratch + 4, value);
    wr8(screen_scratch + 5, (u8)~value);
    wr8(screen_scratch, (u8)(rd8(window_fill_count) + MIDDLE));
    value = (u8)(MIDDLE - rd8(window_fill_count));
    at = (u16)(((a & 0xFF00) | value) << 2);
    wr16(screen_scratch, (u16)((rd16(screen_scratch) & 0x00FF) << 2));
    if (at == rd16(screen_scratch)) {
        return 0;
    }
    table = odd_frame() ? line_table_two : line_table_one;
    edges = rd16(screen_scratch + 4);
    do {
        wr16(table + at, edges);
        at += LINE_BYTES;
    } while (at != rd16(screen_scratch));
    return 0;
}

/*
 * @routine D1:FBCE BattleGfxFillWindows
 * WHAT IT DOES: Closes or opens the windows on the whole picture, one of four ways.
 * HOW: By a table of routines.
 * WAITS: no.
 * Entry: x, twice the way: both closed, the first closed, the second closed, the first open. Exit: a, high
 * byte as the routine leaves it.
 */
u16 BattleGfxFillWindows(u16 x)
{
    return BattleGfxWindowFillWay(x);
}

/* Writes one window's edges, or with every word both, on all 224 lines: blocks of lines side by side, each
   from its last word to its first. The tables given begin one step before the first word. */
static void fill_table(u32 even, u32 odd, u16 edges, u8 blocks, u8 block_bytes, u8 step)
{
    u32 table = (rd8(battle_frame_count) & 0x01) != 0 ? odd : even;
    u32 block;
    u8 at;

    for (at = block_bytes; at != 0; at -= step) {
        for (block = 0; block < blocks; block++) {
            wr16(table + block * block_bytes + at, edges);
        }
    }
}

/*
 * @routine D1:FBDA BattleGfxOpenFirstWindow
 * WHAT IT DOES: Opens the first window on the whole picture.
 * HOW: Edges 0 and 255 on every line of the coming frame's table.
 * WAITS: no.
 * Entry: nothing. Exit: a, high byte $FF.
 */
u16 BattleGfxOpenFirstWindow(void)
{
    fill_table(line_table_one_lead, line_table_two_lead, WHOLE_LINE, BLOCKS, BLOCK_BYTES, LINE_BYTES);
    return WHOLE_LINE;
}

/*
 * @routine D1:FC38 BattleGfxCloseFirstWindow
 * WHAT IT DOES: Closes the first window on the whole picture.
 * HOW: Edges 255 and 0 on every line of the coming frame's table.
 * WAITS: no.
 * Entry: nothing. Exit: a, high byte 0.
 */
u16 BattleGfxCloseFirstWindow(void)
{
    fill_table(line_table_one_lead, line_table_two_lead, NO_WINDOW, BLOCKS, BLOCK_BYTES, LINE_BYTES);
    return NO_WINDOW;
}

/*
 * @routine D1:FC96 BattleGfxCloseSecondWindow
 * WHAT IT DOES: Closes the second window on the whole picture.
 * HOW: Edges 255 and 0 on every line of the coming frame's table.
 * WAITS: no.
 * Entry: nothing. Exit: a, high byte 0.
 */
u16 BattleGfxCloseSecondWindow(void)
{
    fill_table(line_table_one_lead + 2, line_table_two_lead + 2, NO_WINDOW, BLOCKS, BLOCK_BYTES, LINE_BYTES);
    return NO_WINDOW;
}

/*
 * @routine D1:FCF4 BattleGfxCloseBothWindows
 * WHAT IT DOES: Closes both windows on the whole picture.
 * HOW: Edges 255 and 0 in every word of the coming frame's table, sixteen blocks of 14 lines side by side.
 * WAITS: no.
 * Entry: nothing. Exit: a, high byte 0.
 */
u16 BattleGfxCloseBothWindows(void)
{
    fill_table(line_table_one_lead + 2, line_table_two_lead + 2, NO_WINDOW, 2 * BLOCKS, BLOCK_BYTES / 2,
        LINE_BYTES / 2);
    return NO_WINDOW;
}

/*
 * @routine D1:FD7E BattleGfxScreenMirrorWindow
 * WHAT IT DOES: Gives the second window the shape that the first one had a frame ago, turned left for right.
 * HOW: Both edges are counted from the other side and change places. The operand says how many half lines
 * down it begins; 224 lines are done from there, past the table's end if it is not 0.
 * WAITS: no.
 * Entry: the operand. Exit: a, high byte 0.
 */
u16 BattleGfxScreenMirrorWindow(void)
{
    u8 line = (u8)(rd8(rd24(screen_script_pointer)) << 1);
    bool odd;
    u32 from;
    u32 to;
    u32 at;
    u32 block;
    u16 edges;

    wr16(screen_scratch, (u16)(line + BLOCK_BYTES));
    odd = odd_frame();
    from = odd ? line_table_one : line_table_two;
    to = odd ? line_table_two + 2 : line_table_one + 2;
    do {
        for (block = 0; block < BLOCKS; block++) {
            at = block * BLOCK_BYTES + line;
            edges = (u16)~rd16(from + at);
            wr16(to + at, W(edges, HI(edges)));
        }
        line += LINE_BYTES;
    } while (line != rd8(screen_scratch));
    return 0;
}
