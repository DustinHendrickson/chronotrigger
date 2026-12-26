/*
 * The sums behind the paths of figures and effects: sine times a size, the heading from one place to another,
 * how near two places are. An angle is a byte: 0 right, $40 down, $80 left, $C0 up.
 */
#include "ct.h"

/*
 * @routine CF:F957 BattleGfxIsNear
 * WHAT IT DOES: Tells whether a moving thing has come near its goal.
 * HOW: Both the distance across and the one down must be less than a limit. The distances are taken from a
 * byte's sign, so one of 128 or more counts by its short way round.
 * WAITS: no.
 * Entry: in scratch the place across and down, the goal across and down, and the limit. Exit: a byte in
 * scratch, 1 for near, 0 for not.
 */
void BattleGfxIsNear(void)
{
    u8 way;

    wr8(mover_near_goal, 0);
    way = rd8(mover_place);
    way = (u8)(way - rd8(mover_goal));
    if (way & 0x80) {
        way = (u8)-way;
    }
    if (way >= rd8(mover_near_limit)) {
        return;
    }
    way = rd8(mover_place + 1);
    way = (u8)(way - rd8(mover_goal + 1));
    if (way & 0x80) {
        way = (u8)-way;
    }
    if (way >= rd8(mover_near_limit)) {
        return;
    }
    inc8(mover_near_goal);
}

/*
 * @routine CF:F9F7 BattleGfxDivideByEight
 * WHAT IT DOES: Divides A by eight and hands it back. Nothing is known to call it.
 * HOW: Three shifts of A alone, so nothing is left of it here.
 * WAITS: no.
 * Entry: the number in A. Exit: a caller would find the eighth in A.
 */
void BattleGfxDivideByEight(void)
{
}

/*
 * @routine CF:F9FB BattleGfxPathSine
 * WHAT IT DOES: The sine of an angle times a size: how far a thing on a circle of that size is down. With a
 * quarter turn more it is how far it is across.
 * HOW: Four table entries lie between two angles. The table holds sizes without a sign; in the second half
 * turn the sine is made negative. Then it goes on into the multiplication.
 * WAITS: no.
 * Entry: a, the angle in the low byte; the size in scratch. Exit: a, the way, signed, high byte 0; n, its top
 * bit.
 */
struct r_a16_n BattleGfxPathSine(u16 a)
{
    u16 at = (u16)(a << 2) & 0x03FF;
    u16 sine = rd16(fine_sine_table + at) & 0x00FF;

    if (at >= 0x0200) {
        sine = (u16)-sine;
    }
    wr16(wave_sine, sine);
    return BattleGfxPathMultiply();
}

/*
 * @routine CF:FA17 BattleGfxPathMultiply
 * WHAT IT DOES: A byte times a word.
 * HOW: Two multiplications by the hardware, the second begun while the first result is read. Only the low
 * three bytes of the product are made, and those are right for a negative word too.
 * WAITS: no.
 * Entry: the byte and the word in scratch. Exit: a, the product's second byte, high byte 0; n, its top bit;
 * the product in scratch.
 */
struct r_a16_n BattleGfxPathMultiply(void)
{
    u8 high;
    u8 result;
    u16 product;

    wr8(WRMPYA, rd8(gfx_scratch_00));
    wr8(WRMPYB, rd8(wave_sine));
    high = rd8(first_side_slope);
    wr8(second_slope_or_wave_whole + 1, 0);
    product = rd16(RDMPYL);
    wr8(WRMPYB, high);
    wr16(wave_product, product);
    product = rd16(second_slope_or_wave_whole);
    product = (u16)(product + rd16(RDMPYL));
    wr16(second_slope_or_wave_whole, product);
    result = rd8(second_slope_or_wave_whole);
    return (struct r_a16_n){ result, (result & 0x80) != 0 };
}

/* The size of a way kept as a low byte and a sign byte, as a word. */
static void measure_way(u32 low, u32 sign, u32 size)
{
    u8 v = rd8(low);

    v ^= rd8(sign);
    v = (u8)(v - rd8(sign));
    wr8(size, v);
    wr8(size + 1, 0);
}

/* From one place to another as a low byte and a sign byte. */
static void take_way(u32 from, u32 to, u32 low, u32 sign)
{
    u8 a = rd8(from);
    u8 b = rd8(to);

    wr8(low, (u8)(a - b));
    wr8(sign, a < b ? 0xFF : 0x00);
}

/*
 * @routine CF:FA43 BattleGfxHeadingTo
 * WHAT IT DOES: The angle from a moving thing to its goal.
 * HOW: The ways across and down are measured and cut to steps of eight; a table of 32 by 32 angles gives the
 * quarter turn, and the signs of the two ways turn it into the right quarter. A sum on the way is stored as a
 * word, and its high byte lands on the mark that starts the damage numbers' bounce.
 * WAITS: no.
 * Entry: the place across and down, and the goal across and down, in the heading's own scratch. Exit: a, high
 * byte 0; the angle in its scratch place.
 */
u16 BattleGfxHeadingTo(void)
{
    u16 at;
    u8 angle;

    take_way(heading_from, heading_goal, heading_way_x, heading_way_x + 1);
    take_way(heading_from + 1, heading_goal + 1, heading_way_y, heading_way_y + 1);
    measure_way(heading_way_x, heading_way_x + 1, heading_size_x);
    measure_way(heading_way_y, heading_way_y + 1, heading_size_y);

    wr16(heading_column, rd16(heading_size_x) >> 3);
    at = (u16)((rd16(heading_size_y) & 0xFFF8) << 2);
    at = (u16)(at + rd16(heading_column));
    wr16(heading_entry, at);
    at = rd16(heading_entry);
    wr8(heading_angle, rd8(quarter_directions + at));

    if ((rd8(heading_way_x + 1) & 0x80) == 0) {
        if ((rd8(heading_way_y + 1) & 0x80) == 0) {
            angle = (u8)(0x80 + rd8(heading_angle));
        } else {
            angle = (u8)(0x80 - rd8(heading_angle));
        }
        wr8(heading_angle, angle);
        return 0;
    }
    if ((rd8(heading_way_y + 1) & 0x80) == 0) {
        angle = (u8)-rd8(heading_angle);
        wr8(heading_angle, angle);
    }
    return 0;
}

/*
 * @routine CF:FADD BattleGfxScreenTile
 * WHAT IT DOES: In which sixteenth of the screen a place lies.
 * HOW: The high four bits.
 * WAITS: no.
 * Entry: a, the place. Exit: a, the sixteenth; z, whether it is the first.
 */
struct r_a8_z BattleGfxScreenTile(u8 a)
{
    u8 tile = a >> 4;

    return (struct r_a8_z){ tile, tile == 0 };
}
