/*
 * Full-screen effects of battle, script opcodes: beams that go from one point of the action to
 * another, and lines that turn about the middle of the screen.
 *
 * The points of the action are kept in pairs of four bytes: where a beam starts, across and down, and
 * where it ends. The animation scripts of the attack fill them.
 */
#include "ct.h"

enum {
    QUARTER_TURN = 0x40,
    SECOND_PAIR = 4,
    MIDDLE_OF_SCREEN = 0x7080       /* 128 across, 112 down */
};

/* An operand of the running opcode. */
static u8 operand(u16 n)
{
    return rd8(rd24(screen_script_pointer) + n);
}

/* The two ends of a beam's width: half of it to either side, at right angles to the way the beam
   goes. Leaves the first in scratch bytes 49 and 4B, the second in 45 and 47. */
static void beam_width_ends(void)
{
    u8 half = rd8(script_variables + 14);
    u8 side = (u8)(rd8(beam_angle) - QUARTER_TURN);

    wr8(screen_scratch, side);
    wr8(screen_scratch + 2, (u8)(side + 2 * QUARTER_TURN));
    wr8(screen_scratch + 4, BattleGfxEffectCosineTimes(rd8(screen_scratch), half));
    wr8(screen_scratch + 6, BattleGfxEffectSineTimes(rd8(screen_scratch), half));
    wr8(screen_scratch, BattleGfxEffectCosineTimes(rd8(screen_scratch + 2), half));
    wr8(screen_scratch + 2, BattleGfxEffectSineTimes(rd8(screen_scratch + 2), half));
}

/* Stores the sum of two bytes. */
static void store_sum(u32 place, u32 first, u32 second)
{
    u8 value = rd8(first);

    wr8(place, (u8)(value + rd8(second)));
}

/*
 * @routine CD:1937 BattleGfxScreenConeToTarget
 * WHAT IT DOES: Screen script opcode: draws a cone from one point of the action that widens towards
 * another.
 * HOW: Operands: a number that is read and not used, the pair of points. The width is one of the
 * shared variables, and it is laid across the direction of the second pair, whichever pair is drawn.
 * It is drawn as the first of the two triangles.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenConeToTarget(void)
{
    u8 pair;
    u16 drawn;

    BattleGfxPointDirection(SECOND_PAIR);
    beam_width_ends();
    pair = (u8)(operand(1) << 2);
    (void)operand(0);
    store_sum(corner_scratch, action_points + 2 + pair, screen_scratch + 4);
    store_sum(corner_scratch + 1, action_points + 3 + pair, screen_scratch + 6);
    store_sum(corner_scratch + 2, action_points + 2 + pair, screen_scratch);
    store_sum(corner_scratch + 3, action_points + 3 + pair, screen_scratch + 2);
    wr8(corner_scratch + 4, rd8(action_points + pair));
    wr8(corner_scratch + 5, rd8(action_points + 1 + pair));
    wr8(window_number, 0);
    wr8(corner_scratch_clear, 0);
    drawn = BattleGfxDrawTriangleCorners();
    inc16(screen_script_pointer);
    return drawn;
}

/*
 * @routine CD:19B1 BattleGfxScreenBeamBetweenPoints
 * WHAT IT DOES: Screen script opcode: draws a beam of even width between a pair of points.
 * HOW: Operands: which of the two windows, the pair. The pair is kept on the screen, its direction
 * worked out, and the beam drawn.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenBeamBetweenPoints(u16 kept)
{
    u16 pair = W(HI(kept), operand(1) << 2);

    BattleGfxKeepPairOnScreen(pair);
    BattleGfxPairDirection(pair);
    return BattleGfxDrawBeam();
}

/*
 * @routine CD:1B1F BattleGfxPointDirection
 * WHAT IT DOES: Keeps the first pair of points on the screen, and works out the direction between the
 * points of the pair that is asked for.
 * HOW: Runs on into the second half. It also has an opcode of its own; then the opcode's index in the
 * table of routines is taken for the pair, and the direction is worked out from bytes far behind the
 * points.
 * WAITS: no.
 * Entry: four times the pair's number. Exit: the accumulator, of which only the high byte counts.
 */
u16 BattleGfxPointDirection(u16 pair)
{
    BattleGfxKeepFirstPairOnScreen();
    return BattleGfxPairDirection(pair);
}

/*
 * @routine CD:1B22 BattleGfxPairDirection
 * WHAT IT DOES: Works out the direction from the first to the second point of a pair.
 * HOW: Hands the two points to the routine for an angle between two points and keeps the result.
 * WAITS: no.
 * Entry: four times the pair's number. Exit: the accumulator, of which only the high byte counts.
 */
u16 BattleGfxPairDirection(u16 pair)
{
    u16 kept;

    for (u16 i = 0; i < 4; i++) {
        wr8(factor_or_from_point_x + i, rd8(action_points + pair + i));
    }
    kept = BattleGfxScreenDirection();
    wr8(beam_angle, rd8(screen_scratch));
    return kept;
}

/*
 * @routine CD:1B42 BattleGfxKeepAcross
 * WHAT IT DOES: Keeps a place across the screen 8 dots from either edge.
 * HOW: From 8 to 248.
 * WAITS: no.
 * Entry: the place. Exit: the place, or the nearer limit.
 */
u8 BattleGfxKeepAcross(u8 across)
{
    if (across < 0x08) {
        return 0x08;
    }
    return across < 0xF8 ? across : 0xF8;
}

/*
 * @routine CD:1B50 BattleGfxKeepDown
 * WHAT IT DOES: Keeps a place down the screen above the lowest lines.
 * HOW: From 8 to 212.
 * WAITS: no.
 * Entry: the place. Exit: the place, or the nearer limit.
 */
u8 BattleGfxKeepDown(u8 down)
{
    if (down < 0x08) {
        return 0x08;
    }
    return down < 0xD4 ? down : 0xD4;
}

/*
 * @routine CD:2433 BattleGfxKeepPairOnScreen
 * WHAT IT DOES: Keeps the two points of a pair on the screen.
 * HOW: Goes on in the common routine.
 * WAITS: no.
 * Entry: four times the pair's number. Exit: nothing.
 */
void BattleGfxKeepPairOnScreen(u16 pair)
{
    BattleGfxKeepPointsOnScreen(pair, pair);
}

/*
 * @routine CD:2436 BattleGfxKeepFirstPairOnScreen
 * WHAT IT DOES: Keeps the first two points of the action on the screen.
 * HOW: Runs on into the common routine with the first pair. The index register it saves for its caller
 * is not carried here.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxKeepFirstPairOnScreen(void)
{
    BattleGfxKeepPointsOnScreen(0, 0);
}

/*
 * @routine CD:243A BattleGfxKeepPointsOnScreen
 * WHAT IT DOES: Moves the two points of a pair that lie too near an edge of the screen, or beyond it,
 * onto the nearest place allowed.
 * HOW: The place across and the place down have limits of their own.
 * WAITS: no.
 * Entry: four times the pair's number, and the index register to give back, which only the original
 * needs. Exit: nothing.
 */
void BattleGfxKeepPointsOnScreen(u16 pair, u16 saved)
{
    (void)saved;
    wr8(action_points + pair, BattleGfxKeepAcross(rd8(action_points + pair)));
    wr8(action_points + 1 + pair, BattleGfxKeepDown(rd8(action_points + 1 + pair)));
    wr8(action_points + 2 + pair, BattleGfxKeepAcross(rd8(action_points + 2 + pair)));
    wr8(action_points + 3 + pair, BattleGfxKeepDown(rd8(action_points + 3 + pair)));
}

/*
 * @routine CD:2460 BattleGfxScreenBeamAlongSecondPair
 * WHAT IT DOES: Screen script opcode: draws a beam of even width that lies across the direction of the
 * second pair of points.
 * HOW: Works out that direction and runs on into the drawing.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenBeamAlongSecondPair(void)
{
    BattleGfxPointDirection(SECOND_PAIR);
    return BattleGfxDrawBeam();
}

/*
 * @routine CD:2466 BattleGfxDrawBeam
 * WHAT IT DOES: Draws a beam between the two points of a pair: a window with four corners.
 * HOW: Operands: which of the two windows, the pair. Half the width, one of the shared variables, is
 * laid to both sides at either end, across the direction worked out before.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxDrawBeam(void)
{
    u8 pair, window;
    u16 drawn;

    beam_width_ends();
    pair = (u8)(operand(1) << 2);
    window = operand(0);
    for (u16 end = 0; end < 2; end++) {
        u32 point = action_points + pair + 2 * end;
        u32 corners = beam_corners + window + 8 * end;

        store_sum(corners, point, screen_scratch + 4);
        store_sum(corners + 2, point + 1, screen_scratch + 6);
        store_sum(corners + 4, point, screen_scratch);
        store_sum(corners + 6, point + 1, screen_scratch + 2);
    }
    drawn = BattleGfxDrawShape(window);
    inc16(screen_script_pointer);
    return drawn;
}

/*
 * @routine CD:30BE BattleGfxScreenTurningLine
 * WHAT IT DOES: Screen script opcode: draws a line from the middle of the screen to its edge that
 * turns like the hand of a clock, or sets where it stands.
 * HOW: Operands: the position to set, the number to add, and flags: bit 7 only sets, bit 1 is the
 * second line. A table gives the point at the edge for each of the 256 positions. The upper of the
 * line's two ends goes first; the drawing gets the flags without bit 7.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenTurningLine(void)
{
    u16 line = rd16(screen_script_record);
    u16 drawn = 0;

    if (operand(2) & 0x02) {
        line++;
    }
    if (operand(2) & 0x80) {
        wr8(script_line_positions + line, operand(0));
    } else {
        u8 position = rd8(script_line_positions + line);
        u8 down;
        u16 flags;

        position += operand(1);
        wr8(script_line_positions + line, position);
        wr8(line_angle, position);
        wr16(line_start, rd16(screen_edge_points + 2 * position));
        wr16(line_end, MIDDLE_OF_SCREEN);
        down = rd8(line_end + 1);
        if (down < rd8(line_start + 1)) {
            u16 edge = rd16(line_start);

            wr16(line_start, rd16(line_end));
            wr16(line_end, edge);
        }
        flags = BattleGfxLineDirections() & 0xFF00;
        wr8(screen_scratch + 10, rd8(line_start));
        wr8(screen_scratch + 12, rd8(line_start + 1));
        flags |= operand(2) & 0x7F;
        drawn = BattleGfxDrawLineWindowFar(flags);
    }
    wr16(screen_script_pointer, (u16)(rd16(screen_script_pointer) + 2));
    return drawn;
}

/* The way from one coordinate to another: its direction, 1 or -1, and its length. */
static void line_way(u32 from, u32 to, u32 direction, u32 length)
{
    u8 start = rd8(from);
    u8 end = rd8(to);

    if (start == end) {
        return;
    }
    if (start > end) {
        dec8(direction);
        start = rd8(from);
        wr8(length, (u8)(start - rd8(to)));
    } else {
        inc8(direction);
        end = rd8(to);
        wr8(length, (u8)(end - rd8(from)));
    }
}

/*
 * @routine CD:3134 BattleGfxLineDirections
 * WHAT IT DOES: Works out which way a line goes and how far, for drawing it dot by dot.
 * HOW: Across and then down: a direction of 1, 0 or -1, and a length.
 * WAITS: no.
 * Entry: the line's two ends in work RAM. Exit: 0.
 */
u16 BattleGfxLineDirections(void)
{
    wr16(line_directions, 0);
    wr16(line_length_x, 0);
    line_way(line_start, line_end, line_directions, line_length_x);
    line_way(line_start + 1, line_end + 1, line_directions + 1, line_length_y);
    return 0;
}
