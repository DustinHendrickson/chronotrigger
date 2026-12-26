/*
 * Full-screen effects of battle, script opcodes: the triangles that windows are cut to. There are two,
 * and each has a middle, three corners with a radius and an angle each, two angles that squeeze it,
 * three that turn it in space, and a scale. The bytes of the two lie side by side, so the number of
 * the triangle, 0 or 1, is added to every place.
 *
 * `kept` is the 16-bit accumulator a routine is entered with; only its high byte counts, which is
 * part of the indexes made from operands.
 */
#include "ct.h"

enum {
    CORNERS = 3,
    BOTH_TRIANGLES = 0x2A,          /* bytes that describe the two */
    QUARTER_TURN = 0x40,
    USUAL_HEIGHT = 0x6F             /* where the first enemy stands for effects drawn to a place */
};

/* An operand of the running opcode, alone or below the accumulator's high byte. */
static u8 operand(u16 n)
{
    return rd8(rd24(screen_script_pointer) + n);
}

static u16 index_operand(u16 kept, u16 n)
{
    return W(HI(kept), operand(n));
}

/* Moves the script pointer over operands. */
static void skip(u16 operands)
{
    wr16(screen_script_pointer, (u16)(rd16(screen_script_pointer) + operands));
}

/* Adds an operand to a byte. */
static void add_operand(u32 place, u16 n)
{
    u8 value = rd8(place);

    wr8(place, (u8)(value + operand(n)));
}

/* One coordinate of all three corners comes from a row of bytes, `step` apart. */
static void set_corners(u32 corners, u32 from, u16 step)
{
    for (u16 corner = 0; corner < CORNERS; corner++) {
        wr8(corners + 4 * corner, rd8(from + step * corner));
    }
}

/* A corner is a turned point plus the middle. */
static void corner_from_point(u16 triangle, u16 corner)
{
    u8 part = rd8(turned_x);

    wr8(triangle_corners + triangle + 4 * corner, (u8)(part + rd8(triangle_x + triangle)));
    part = rd8(turned_y);
    wr8(triangle_corners + 2 + triangle + 4 * corner, (u8)(part + rd8(triangle_y + triangle)));
}

/*
 * @routine CD:18DF BattleGfxScreenTriangleOnTargets
 * WHAT IT DOES: Screen script opcode: puts a triangle's corners on the first three points of the
 * action.
 * HOW: The operand is the triangle. The three bytes across first, then the three down.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenTriangleOnTargets(u16 kept)
{
    u16 triangle = index_operand(kept, 0);

    set_corners(triangle_corners + triangle, action_points, 2);
    set_corners(triangle_corners + 2 + triangle, action_points + 1, 2);
}

/*
 * @routine CD:1BAB BattleGfxScreenTriangleToEnemyHeight
 * WHAT IT DOES: Screen script opcode: moves a triangle's middle up or down to the height of the first
 * enemy.
 * HOW: The operand is the triangle. Effects are drawn for an enemy at one height; the difference is
 * taken from the middle.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenTriangleToEnemyHeight(u16 kept)
{
    u16 triangle = index_operand(kept, 0);
    u8 down;

    wr8(screen_scratch, (u8)(USUAL_HEIGHT - rd8(fighter_y + 3)));
    down = rd8(triangle_y + triangle);
    wr8(triangle_y + triangle, (u8)(down - rd8(screen_scratch)));
}

/*
 * @routine CD:1BC0 BattleGfxSineOf
 * WHAT IT DOES: A sine times a size, for opcodes that work with 16-bit indexes.
 * HOW: The size is in a scratch byte. The product's upper byte, with its sign.
 * WAITS: no.
 * Entry: the angle, 256 to the circle. Exit: the product.
 */
u8 BattleGfxSineOf(u8 angle)
{
    return BattleGfxEffectSineTimes(angle, rd8(screen_scratch));
}

/*
 * @routine CD:1BCE BattleGfxScreenTriangleRock
 * WHAT IT DOES: Screen script opcode: lets a triangle rock in space about all three axes.
 * HOW: Operands: the triangle, three speeds, three middle positions. The three angles of the corners
 * serve as clocks here: their sines, 32, 32 and 36 high, are added to the middle positions and give
 * the three turns.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenTriangleRock(u16 kept)
{
    u16 triangle = index_operand(kept, 0);

    for (u16 axis = 0; axis < 3; axis++) {
        add_operand(triangle_corner_angles + triangle + 2 * axis, (u16)(axis + 1));
    }
    for (u16 axis = 0; axis < 3; axis++) {
        u8 turn;

        wr8(screen_scratch, axis == 2 ? 0x24 : 0x20);
        turn = BattleGfxSineOf(rd8(triangle_corner_angles + triangle + 2 * axis));
        wr8(triangle_turns + triangle + 2 * axis, (u8)(turn + operand((u16)(axis + 4))));
    }
    skip(6);
    return 0;
}

/*
 * @routine CD:1D56 BattleGfxScreenTriangleGrow
 * WHAT IT DOES: Screen script opcode: lets the three corners of a triangle move outwards up to a
 * limit.
 * HOW: Operands: the triangle, the limit, three steps. A corner whose next radius would not be below
 * the limit stays where it is.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenTriangleGrow(u16 kept)
{
    u16 triangle = index_operand(kept, 0);

    wr8(screen_scratch, operand(1));
    for (u16 corner = 0; corner < CORNERS; corner++) {
        u32 place = triangle_corner_distances + triangle + 2 * corner;
        u8 radius = rd8(place);

        radius += operand((u16)(corner + 2));
        if (radius < rd8(screen_scratch)) {
            wr8(place, radius);
        }
    }
    skip(4);
}

/*
 * @routine CD:1E27 BattleGfxScreenSolidThirdModel
 * WHAT IT DOES: Screen script opcode: draws a triangle as the third of the models in space.
 * HOW: The operand is the triangle. Its depth is added to the model's.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenSolidThirdModel(u16 kept)
{
    u16 triangle = index_operand(kept, 0);

    wr8(screen_scratch + 10, 0x20);
    wr8(screen_scratch + 12, rd8(triangle_depth + triangle));
    return BattleGfxDrawSolid(triangle);
}

/*
 * @routine CD:1E45 BattleGfxScreenSolidTurn
 * WHAT IT DOES: Screen script opcode: turns a triangle in space and moves it nearer or farther.
 * HOW: Operands: the triangle, three angles and a depth to add.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenSolidTurn(u16 kept)
{
    u16 triangle = index_operand(kept, 0);

    add_operand(triangle_turns + triangle, 1);
    add_operand(triangle_turns + 2 + triangle, 2);
    add_operand(triangle_turns + 4 + triangle, 3);
    add_operand(triangle_depth + triangle, 4);
    skip(4);
}

/*
 * @routine CD:1E7C BattleGfxScreenSolidModel
 * WHAT IT DOES: Screen script opcode: draws a triangle as one of the models in space.
 * HOW: The operand's lower half is the model's number, and its lowest bit is the triangle as well.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenSolidModel(u16 kept)
{
    u16 triangle = W(HI(kept), operand(0) & 0x01);

    wr8(screen_scratch + 10, (u8)(operand(0) << 4));
    wr8(screen_scratch + 12, rd8(triangle_depth + triangle));
    return BattleGfxDrawSolid(triangle);
}

/*
 * @routine CD:1E91 BattleGfxScreenSolidSpin
 * WHAT IT DOES: Screen script opcode: draws a triangle as a model in space that spins by itself.
 * HOW: The operand is the triangle and the model. The first angle goes on by 2 and the others by 1; no
 * depth is added. Runs on into the drawing.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenSolidSpin(u16 kept)
{
    u16 triangle = index_operand(kept, 0);

    wr8(screen_scratch + 10, (u8)(operand(0) << 4));
    wr8(screen_scratch + 12, 0);
    inc8(triangle_turns + 2 + triangle);
    inc8(triangle_turns + triangle);
    inc8(triangle_turns + triangle);
    inc8(triangle_turns + 4 + triangle);
    return BattleGfxDrawSolid(triangle);
}

/*
 * @routine CD:1EAA BattleGfxDrawSolid
 * WHAT IT DOES: Works out where the three corners of a model in space appear, and draws the triangle.
 * HOW: Each corner is turned and added to the middle; the scaling and drawing is the opcode for a
 * triangle with known corners.
 * WAITS: no.
 * Entry: the triangle; the model's offset and a depth in scratch bytes. Exit: 0.
 */
u16 BattleGfxDrawSolid(u16 triangle)
{
    for (u16 corner = 0; corner < CORNERS; corner++) {
        BattleGfxTurnModelCorner(corner, triangle);
        corner_from_point(triangle, corner);
    }
    return BattleGfxScreenDrawScaledTriangle(0);
}

/*
 * @routine CD:1EF7 BattleGfxTurnModelCorner
 * WHAT IT DOES: Turns one corner of a model in space by a triangle's three angles.
 * HOW: Four bytes a corner in the table, three of them used: across, down, and the depth, to which a
 * scratch byte is added.
 * WAITS: no.
 * Entry: the corner, the triangle. Exit: nothing; the turned point is in work RAM.
 */
void BattleGfxTurnModelCorner(u16 corner, u16 triangle)
{
    u16 at = W(HI(corner), (LO(corner) << 2) + rd8(screen_scratch + 10));
    u8 depth;

    wr16(point_x, W(HI(corner), rd8(triangle_models + at)));
    wr16(point_y, W(HI(corner), rd8(triangle_models + 1 + at)));
    depth = rd8(triangle_models + 2 + at);
    wr16(point_depth, W(HI(corner), depth + rd8(screen_scratch + 12)));
    wr16(screen_scratch + 4, W(HI(corner), rd8(triangle_turns + triangle)));
    wr16(screen_scratch + 6, W(HI(corner), rd8(triangle_turns + 2 + triangle)));
    wr16(screen_scratch + 8, W(HI(corner), rd8(triangle_turns + 4 + triangle)));
    wr16(corner_scratch_clear + 1, W(HI(corner), rd8(triangle_scale + triangle)));
    BattleGfxTurnPoint();
}

/*
 * @routine CD:1F47 BattleGfxScreenDrawBeamTriangle
 * WHAT IT DOES: Screen script opcode: draws a beam that comes down from the top of the screen
 * between two points.
 * HOW: The operand is the triangle, of which only the first two corners count.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenDrawBeamTriangle(u16 kept)
{
    return BattleGfxDrawFallingBeam(index_operand(kept, 0));
}

/*
 * @routine CD:20D8 BattleGfxScreenTriangleScale
 * WHAT IT DOES: Screen script opcode: changes a triangle's scale.
 * HOW: Operands: the triangle, the number to add.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenTriangleScale(u16 kept)
{
    add_operand(triangle_scale + index_operand(kept, 0), 1);
    skip(1);
}

/*
 * @routine CD:20F3 BattleGfxScreenTriangleOnParty
 * WHAT IT DOES: Screen script opcode: puts a triangle's corners on the three party members.
 * HOW: The operand is the triangle. The three places across first, then the three down.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenTriangleOnParty(u16 kept)
{
    u16 triangle = index_operand(kept, 0);

    set_corners(triangle_corners + triangle, fighter_x, 1);
    set_corners(triangle_corners + 2 + triangle, fighter_y, 1);
}

/*
 * @routine CD:211B BattleGfxScaleFromMiddle
 * WHAT IT DOES: Brings a coordinate of a corner nearer to the middle of the triangle.
 * HOW: The way to the middle times the scale over 256. In one of the two branches the registers are
 * written and read as words, which also reads the first pad; only the low byte of the sum is used.
 * WAITS: no.
 * Entry: the coordinate; the middle's and the scale in scratch bytes. Exit: the scaled coordinate.
 */
u16 BattleGfxScaleFromMiddle(u16 coordinate)
{
    u16 way, scaled;

    wr16(screen_scratch, coordinate);
    wr8(screen_scratch + 3, 0);
    way = rd16(screen_scratch);
    wr16(screen_scratch + 4, (u16)(way - rd16(screen_scratch + 2)));
    way = rd16(screen_scratch + 4);
    if (way & 0x8000) {
        way = (u16)-way;
        wr8(WRMPYA, LO(way));
        wr8(WRMPYB, rd8(corner_scratch_clear + 1));
        scaled = (u16)-W(HI(way), rd8(RDMPYH));
    } else {
        wr16(WRMPYA, way);
        wr16(WRMPYB, rd16(corner_scratch_clear + 1));
        scaled = rd16(RDMPYH);
    }
    wr16(screen_scratch + 6, (u16)(scaled + rd16(screen_scratch + 2)));
    return rd8(screen_scratch + 6);
}

/*
 * @routine CD:2173 BattleGfxScreenDrawScaledTriangle
 * WHAT IT DOES: Screen script opcode: draws a triangle with its scale.
 * HOW: The operand's lowest bit is the triangle. Its corners are brought nearer to the middle, first
 * the three places across and then the three down, and the window is cut to them.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenDrawScaledTriangle(u16 kept)
{
    u8 which = operand(0) & 0x01;
    u16 triangle = W(HI(kept), which);

    wr8(window_number, which);
    wr8(corner_scratch_clear + 1, rd8(triangle_scale + triangle));
    wr8(screen_scratch + 2, rd8(triangle_x + triangle));
    for (u16 corner = 0; corner < CORNERS; corner++) {
        kept = BattleGfxScaleFromMiddle(W(HI(kept), rd8(triangle_corners + triangle + 4 * corner)));
        wr8(corner_scratch + 2 * corner, LO(kept));
    }
    wr8(screen_scratch + 2, rd8(triangle_y + triangle));
    for (u16 corner = 0; corner < CORNERS; corner++) {
        kept = BattleGfxScaleFromMiddle(W(HI(kept), rd8(triangle_corners + 2 + triangle + 4 * corner)));
        wr8(corner_scratch + 1 + 2 * corner, LO(kept));
    }
    wr8(corner_scratch_clear, 0);
    return BattleGfxDrawTriangleCorners();
}

/* The point halfway between two coordinates. */
static u8 halfway(u32 from, u32 to)
{
    u8 start = rd8(from);
    u8 end = rd8(to);
    u8 half = start >= end ? (u8)(start - end) >> 1 : (u8)-((u8)(end - start) >> 1);

    return (u8)(half + rd8(to));
}

/* Two points in nearly the same column or row could give no crossing: moves the first a little. */
static void keep_apart(u32 first, u32 second)
{
    u8 gap = rd8(first);

    gap -= rd8(second);
    if (gap >= 0xFC || gap < 0x04) {
        wr8(first, (u8)(rd8(first) + 4));
    }
}

/* Puts the two ends of a line in order from left to right. */
static void order_ends(u32 left, u32 right)
{
    u8 across = rd8(left);

    if (across >= rd8(right)) {
        u16 first = rd16(left);

        wr16(left, rd16(right));
        wr16(right, first);
    }
}

/* The slope of the line from one end to the other, down for each dot across, times 256. */
static struct r_a16_y16 line_slope(u16 kept, u32 left, u32 right)
{
    u8 across;

    wr8(slope_end, rd8(right + 1));
    wr8(slope_start, rd8(left + 1));
    across = rd8(right);
    across -= rd8(left);
    wr8(slope_lines, across);
    return BattleGfxSlope(W(HI(kept), across));
}

/* The height at which a line meets the left edge of the screen: its first point goes back along the
   slope. */
static void height_at_edge(u32 left, u32 slope_place, u32 height)
{
    u16 slope;

    wr8(factor_or_from_point_x, rd8(left));
    slope = rd16(slope_place);
    if (slope & 0x8000) {
        wr16(factor_or_to_point_x, (u16)-slope);
        BattleGfxMultiplyByWord();
        wr16(result_or_point_distance_x + 1, (u16)-rd16(result_or_point_distance_x + 1));
    } else {
        wr16(factor_or_to_point_x, slope);
        BattleGfxMultiplyByWord();
    }
    slope = rd16(left + 1) & 0x00FF;
    wr16(height, (u16)(slope - rd16(result_or_point_distance_x + 1)));
}

/*
 * @routine CD:21C0 BattleGfxScreenTriangleMiddle
 * WHAT IT DOES: Screen script opcode: works out the middle of a triangle from its corners, and sets
 * its scale back to full.
 * HOW: The operand is the triangle. The middle is where two lines cross that go from a corner to the
 * middle of the side across from it. Each line is written as a slope and the height at which it meets
 * the left edge; the place where they cross is the difference of the heights over the difference of
 * the slopes. Halfway points in nearly the same column or row are moved apart by 4 dots first.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenTriangleMiddle(u16 kept)
{
    u16 triangle = index_operand(kept, 0);
    struct r_a16_y16 slope;
    u16 rise, run, down;
    bool negative;
    u8 across;

    wr8(triangle_scale + triangle, 0xFF);
    wr8(corner_scratch, halfway(triangle_corners + triangle, triangle_corners + 4 + triangle));
    wr8(corner_scratch + 1, halfway(triangle_corners + 2 + triangle, triangle_corners + 6 + triangle));
    wr8(corner_scratch + 2, rd8(triangle_corners + 8 + triangle));
    wr8(corner_scratch + 3, rd8(triangle_corners + 10 + triangle));
    wr8(corner_scratch + 4, halfway(triangle_corners + triangle, triangle_corners + 8 + triangle));
    wr8(corner_scratch + 5, halfway(triangle_corners + 2 + triangle, triangle_corners + 10 + triangle));
    wr8(corner_scratch + 6, rd8(triangle_corners + 4 + triangle));
    wr8(corner_scratch + 7, rd8(triangle_corners + 6 + triangle));
    keep_apart(corner_scratch, corner_scratch + 4);
    keep_apart(corner_scratch + 1, corner_scratch + 5);
    order_ends(corner_scratch, corner_scratch + 2);
    order_ends(corner_scratch + 4, corner_scratch + 6);
    slope = line_slope(0, corner_scratch, corner_scratch + 2);
    wr16(screen_scratch, slope.y);
    slope = line_slope(slope.a, corner_scratch + 4, corner_scratch + 6);
    wr16(screen_scratch + 2, slope.y);
    height_at_edge(corner_scratch, screen_scratch, screen_scratch + 4);
    height_at_edge(corner_scratch + 4, screen_scratch + 2, screen_scratch + 6);

    rise = rd16(screen_scratch + 6);
    rise -= rd16(screen_scratch + 4);
    negative = (rise & 0x8000) != 0;
    wr16(factor_or_from_point_x, negative ? (u16)-rise : rise);
    run = rd16(screen_scratch);
    run -= rd16(screen_scratch + 2);
    if (run & 0x8000) {
        run = (u16)-run;
        negative = !negative;
    }
    wr16(factor_or_to_point_x, run);
    BattleGfxDivideWords(BattleGfxScaleDivision());
    if (negative) {
        wr16(result_or_point_distance_x, (u16)-rd16(result_or_point_distance_x));
    }

    triangle = operand(0);
    across = rd8(result_or_point_distance_x);
    wr8(triangle_x + triangle, across);
    wr8(factor_or_from_point_x, across);
    wr16(factor_or_to_point_x, rd16(screen_scratch));
    BattleGfxMultiplyByWord();
    down = rd16(result_or_point_distance_x + 1);
    wr16(result_or_point_distance_x + 1, (u16)(down + rd16(screen_scratch + 4)));
    wr8(triangle_y + triangle, rd8(result_or_point_distance_x + 1));
    return 0;
}

/*
 * @routine CD:238D BattleGfxScaleDivision
 * WHAT IT DOES: Gets two numbers ready for a division whose result keeps as many of its fractions as
 * fit.
 * HOW: The first number goes up as far as it can, 8 bits at most, and the second goes down by what is
 * left of the 8, so that the quotient comes out 256 times as large, as the slopes are.
 * WAITS: no.
 * Entry: the two numbers in work RAM. Exit: the last bit shifted out, which the division takes along.
 */
bool BattleGfxScaleDivision(void)
{
    u16 number = rd16(factor_or_from_point_x);
    u16 divisor;
    u16 up = 0;

    while (up < 8 && !(number & 0x8000)) {
        number <<= 1;
        up++;
    }
    if (up == 0) {
        wr16(factor_or_to_point_x, rd16(factor_or_to_point_x) >> 8);
        return true;
    }
    wr16(factor_or_from_point_x, (u16)(rd16(factor_or_from_point_x) << up));
    if (up == 8) {
        return false;
    }
    divisor = rd16(factor_or_to_point_x);
    wr16(factor_or_to_point_x, divisor >> (8 - up));
    return (divisor >> (7 - up) & 1) != 0;
}

/*
 * @routine CD:2660 BattleGfxScreenSolidSet
 * WHAT IT DOES: Screen script opcode: sets the three angles by which a triangle is turned in space.
 * HOW: Operands: the triangle, the three angles. The depth goes to 0 and the scale to full.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenSolidSet(u16 kept)
{
    u16 triangle = index_operand(kept, 0);

    wr8(triangle_turns + triangle, operand(1));
    wr8(triangle_turns + 2 + triangle, operand(2));
    wr8(triangle_turns + 4 + triangle, operand(3));
    wr8(triangle_depth + triangle, 0);
    wr8(triangle_scale + triangle, 0xFF);
    skip(3);
}

/*
 * @routine CD:2690 BattleGfxScreenSaveTriangles
 * WHAT IT DOES: Screen script opcode: puts both triangles away in one of eight places.
 * HOW: The operand is the place; a table gives its offset.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenSaveTriangles(u16 kept)
{
    u16 place = rd16(saved_triangle_offsets + W(HI(kept), operand(0) << 1));

    for (u16 i = 0; i < BOTH_TRIANGLES; i += 2) {
        wr16(saved_triangles + (u16)(place + i), rd16(triangle_x + i));
    }
    return 0;
}

/*
 * @routine CD:26C0 BattleGfxScreenLoadTriangles
 * WHAT IT DOES: Screen script opcode: brings both triangles back from one of eight places.
 * HOW: The operand is the place; a table gives its offset.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenLoadTriangles(u16 kept)
{
    u16 place = rd16(saved_triangle_offsets + W(HI(kept), operand(0) << 1));

    for (u16 i = 0; i < BOTH_TRIANGLES; i += 2) {
        wr16(triangle_x + i, rd16(saved_triangles + (u16)(place + i)));
    }
    return 0;
}

/*
 * @routine CD:26E0 BattleGfxScreenTriangleCorners
 * WHAT IT DOES: Screen script opcode: sets the shape of a triangle.
 * HOW: Operands: the triangle, the angles of the three corners, their distances from the middle.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenTriangleCorners(u16 kept)
{
    u16 triangle = index_operand(kept, 0);

    for (u16 corner = 0; corner < CORNERS; corner++) {
        wr8(triangle_corner_angles + triangle + 2 * corner, operand((u16)(corner + 1)));
    }
    for (u16 corner = 0; corner < CORNERS; corner++) {
        wr8(triangle_corner_distances + triangle + 2 * corner, operand((u16)(corner + 4)));
    }
    skip(6);
    return 0;
}

/* One operand is added to all three corners' bytes of a row. */
static void add_to_corners(u32 row, u16 n)
{
    for (u16 corner = 0; corner < CORNERS; corner++) {
        add_operand(row + 2 * corner, n);
    }
}

/*
 * @routine CD:2717 BattleGfxScreenTriangleMove
 * WHAT IT DOES: Screen script opcode: moves, grows, squeezes and turns a triangle in the plane, and
 * works out its corners.
 * HOW: Operands: the triangle; numbers to add to the middle across and down, to the three distances,
 * to the two angles of the squeeze and to the three corners' angles.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenTriangleMove(void)
{
    u8 triangle = operand(0);

    add_operand(triangle_x + triangle, 1);
    add_operand(triangle_y + triangle, 2);
    add_to_corners(triangle_corner_distances + triangle, 3);
    add_operand(triangle_squeeze_x + triangle, 4);
    add_operand(triangle_squeeze_y + triangle, 5);
    add_to_corners(triangle_corner_angles + triangle, 6);
    BattleGfxFlatTriangle(triangle);
    skip(6);
    return 0;
}

/*
 * @routine CD:278E BattleGfxScreenTriangleSet
 * WHAT IT DOES: Screen script opcode: sets a triangle with three equal sides, a corner to the left.
 * HOW: Operands: the triangle, its middle across and down, its size. The angles are a third of the
 * circle apart, and it is not squeezed.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenTriangleSet(u16 kept)
{
    u16 triangle = index_operand(kept, 0);
    u8 size;

    wr8(triangle_x + triangle, operand(1));
    wr8(triangle_y + triangle, operand(2));
    size = operand(3);
    wr8(triangle_corner_distances + triangle, size);
    wr8(triangle_corner_distances + 2 + triangle, size);
    wr8(triangle_corner_distances + 4 + triangle, size);
    wr8(triangle_corner_angles + triangle, 0xC0);
    wr8(triangle_corner_angles + 2 + triangle, 0x15);
    wr8(triangle_corner_angles + 4 + triangle, 0x6A);
    wr8(triangle_squeeze_x + triangle, QUARTER_TURN);
    wr8(triangle_squeeze_y + triangle, QUARTER_TURN);
    skip(3);
}

/*
 * @routine CD:27CA BattleGfxScreenTriangleMoveSolid
 * WHAT IT DOES: Screen script opcode: moves, grows and turns a triangle in space, and works out its
 * corners.
 * HOW: Operands: the triangle; numbers to add to the middle across, down and in depth, to the three
 * distances, to the three turns and to the scale.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenTriangleMoveSolid(void)
{
    u8 triangle = operand(0);

    add_operand(triangle_x + triangle, 1);
    add_operand(triangle_y + triangle, 2);
    add_operand(triangle_depth + triangle, 3);
    add_to_corners(triangle_corner_distances + triangle, 4);
    add_operand(triangle_turns + triangle, 5);
    add_operand(triangle_turns + 2 + triangle, 6);
    add_operand(triangle_turns + 4 + triangle, 7);
    add_operand(triangle_scale + triangle, 8);
    BattleGfxTurnTriangle(triangle);
    skip(8);
    return 0;
}

/*
 * @routine CD:2843 BattleGfxTurnTriangle
 * WHAT IT DOES: Works out where the corners of a triangle that is turned in space appear.
 * HOW: Each corner is given by its angle and distance, turned, and added to the middle.
 * WAITS: no.
 * Entry: the triangle. Exit: nothing.
 */
void BattleGfxTurnTriangle(u8 triangle)
{
    for (u16 corner = 0; corner < CORNERS; corner++) {
        wr8(screen_scratch + 2, rd8(triangle_corner_distances + triangle + 2 * corner));
        BattleGfxTurnTriangleCorner(rd8(triangle_corner_angles + triangle + 2 * corner), triangle);
        corner_from_point(triangle, corner);
    }
}

/*
 * @routine CD:28A1 BattleGfxTurnTriangleCorner
 * WHAT IT DOES: Turns one corner of a triangle by its three angles.
 * HOW: Cosine and sine of the corner's angle give the point in the plane, the triangle's depth the
 * rest.
 * WAITS: no.
 * Entry: the corner's angle, the triangle; the distance in a scratch byte. Exit: nothing; the turned
 * point is in work RAM.
 */
void BattleGfxTurnTriangleCorner(u8 angle, u8 triangle)
{
    wr8(point_y, BattleGfxHalfSine((u8)(angle + QUARTER_TURN)));
    wr8(point_x, BattleGfxHalfSine(angle));
    wr8(point_depth, rd8(triangle_depth + triangle));
    wr8(screen_scratch + 4, rd8(triangle_turns + triangle));
    wr8(screen_scratch + 6, rd8(triangle_turns + 2 + triangle));
    wr8(screen_scratch + 8, rd8(triangle_turns + 4 + triangle));
    wr8(corner_scratch_clear + 1, rd8(triangle_scale + triangle));
    BattleGfxTurnPoint();
}

/* One coordinate of the three corners: a sine of their angles, squeezed, plus the middle's. */
static void corner_coordinates(u8 triangle, u32 squeeze, u8 turn, u32 middle, u32 corners)
{
    wr8(screen_scratch, rd8(squeeze));
    for (u16 corner = 0; corner < CORNERS; corner++) {
        u8 way;

        wr8(screen_scratch + 2, rd8(triangle_corner_distances + triangle + 2 * corner));
        way = BattleGfxSqueezedSine((u8)(rd8(triangle_corner_angles + triangle + 2 * corner) + turn));
        wr8(corners + 4 * corner, (u8)(way + rd8(middle)));
    }
}

/*
 * @routine CD:28D2 BattleGfxFlatTriangle
 * WHAT IT DOES: Works out the corners of a triangle that is only turned and squeezed in the plane.
 * HOW: The angle counts from straight down: a cosine gives the way down, a sine the way across.
 * Each direction is squeezed by the sine of an angle of its own.
 * WAITS: no.
 * Entry: the triangle. Exit: nothing.
 */
void BattleGfxFlatTriangle(u8 triangle)
{
    corner_coordinates(triangle, triangle_squeeze_y + triangle, QUARTER_TURN, triangle_y + triangle,
        triangle_corners + 2 + triangle);
    corner_coordinates(triangle, triangle_squeeze_x + triangle, 0, triangle_x + triangle,
        triangle_corners + triangle);
}

/*
 * @routine CD:2952 BattleGfxScreenDrawTriangle
 * WHAT IT DOES: Screen script opcode: draws a triangle with its corners as they are.
 * HOW: The operand is the triangle.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenDrawTriangle(u16 kept)
{
    return BattleGfxDrawTriangle(index_operand(kept, 0));
}
