/*
 * Arithmetic of the full-screen effects: a division and a multiplication of words, sines and cosines
 * times a size, and the turning of a point in space by three angles.
 *
 * Angles go 256 to the circle. The sine table holds only sizes; the sign comes from the angle's top
 * bit. The factors go to the multiplier of the hardware and the result is the product's upper byte.
 */
#include "ct.h"

enum { QUARTER_TURN = 0x40, NEGATIVE = 0x80 };

/* The product's upper byte with its sign. */
static u8 signed_product(bool negative)
{
    u8 product = rd8(RDMPYH);

    return negative ? (u8)-product : product;
}

/* Sets the multiplier to work on a sine and a size with a sign. Returns whether the result is
   negative. */
static bool start_sine(u8 angle, u8 size)
{
    wr8(WRMPYA, rd8(sine_sizes + angle));
    wr8(WRMPYB, (size & NEGATIVE) ? (u8)-size : size);
    return ((angle ^ size) & NEGATIVE) != 0;
}

/*
 * @routine CD:3BAB BattleGfxDivideWords
 * WHAT IT DOES: Divides one word by another.
 * HOW: Sixteen steps of long division, bit by bit. If either word is 0 the result is 0.
 * WAITS: no.
 * Entry: the word to divide and the divisor in scratch words; the carry, which only ends up in the
 * used-up dividend. Exit: the quotient and the remainder in two more.
 */
void BattleGfxDivideWords(bool carry)
{
    wr16(result_or_point_distance_x, 0);
    wr16(remainder_or_point_distance_y, 0);
    if (rd16(factor_or_from_point_x) == 0) {
        return;
    }
    if (rd16(factor_or_to_point_x) == 0) {
        return;
    }
    for (u16 bit = 0; bit < 16; bit++) {
        u16 value = rd16(factor_or_from_point_x);
        u16 rest;

        wr16(factor_or_from_point_x, add16(value, value, &carry));
        value = rd16(remainder_or_point_distance_y);
        wr16(remainder_or_point_distance_y, add16(value, value, &carry));

        carry = true;
        rest = rd16(remainder_or_point_distance_y);
        wr16(remainder_or_point_distance_y, sub16(rest, rd16(factor_or_to_point_x), &carry));
        if (!carry) {
            rest = rd16(remainder_or_point_distance_y);
            wr16(remainder_or_point_distance_y, (u16)(rest + rd16(factor_or_to_point_x)));
        }
        value = rd16(result_or_point_distance_x);
        wr16(result_or_point_distance_x, add16(value, value, &carry));
    }
}

/*
 * @routine CD:3BD4 BattleGfxMultiplyByWord
 * WHAT IT DOES: Multiplies a byte by a word.
 * HOW: Two products of the hardware, the second added one byte further up.
 * WAITS: no.
 * Entry: the byte and the word in scratch words. Exit: the product, three bytes long, in the scratch
 * bytes behind them.
 */
void BattleGfxMultiplyByWord(void)
{
    u16 low, middle;

    wr8(WRMPYA, rd8(factor_or_from_point_x));
    wr8(WRMPYB, rd8(factor_or_to_point_x));
    wr8(remainder_or_point_distance_y, 0);
    low = rd16(RDMPYL);
    wr16(WRMPYB, rd16(to_point_y));
    wr16(result_or_point_distance_x, low);
    middle = rd16(result_or_point_distance_x + 1);
    wr16(result_or_point_distance_x + 1, (u16)(middle + rd16(RDMPYL)));
}

/*
 * @routine CD:3BFD BattleGfxEffectCosineTimes
 * WHAT IT DOES: A cosine times a size.
 * HOW: The sine a quarter turn on; runs on into it.
 * WAITS: no.
 * Entry: the angle, the size with its sign. Exit: the product with its sign.
 */
u8 BattleGfxEffectCosineTimes(u8 angle, u8 size)
{
    return BattleGfxEffectSineTimes((u8)(angle + QUARTER_TURN), size);
}

/*
 * @routine CD:3C00 BattleGfxEffectSineTimes
 * WHAT IT DOES: A sine times a size.
 * HOW: Multiplies the sizes without signs and negates the result if just one of the two is negative.
 * WAITS: for the multiplier, with a few instructions that do nothing.
 * Entry: the angle, the size with its sign. Exit: the product with its sign.
 */
u8 BattleGfxEffectSineTimes(u8 angle, u8 size)
{
    bool negative = start_sine(angle, size);

    return signed_product(negative);
}

/*
 * @routine CD:3C55 BattleGfxStartCosine
 * WHAT IT DOES: Starts the multiplication of a cosine with a size.
 * HOW: The sine a quarter turn on; runs on into it.
 * WAITS: no; the caller fetches the product.
 * Entry: the angle, the size with its sign. Exit: whether the product has to be negated.
 */
bool BattleGfxStartCosine(u8 angle, u8 size)
{
    return BattleGfxStartSine((u8)(angle + QUARTER_TURN), size);
}

/*
 * @routine CD:3C58 BattleGfxStartSine
 * WHAT IT DOES: Starts the multiplication of a sine with a size.
 * HOW: The sizes go to the multiplier without their signs.
 * WAITS: no; the caller fetches the product.
 * Entry: the angle, the size with its sign. Exit: whether the product has to be negated.
 */
bool BattleGfxStartSine(u8 angle, u8 size)
{
    return start_sine(angle, size);
}

/* Cosine and sine of an angle kept in work RAM, times a size. */
static u8 cosine_part(u32 angle, u8 size)
{
    return signed_product(BattleGfxStartCosine(rd8(angle), size));
}

static u8 sine_part(u32 angle, u8 size)
{
    return signed_product(BattleGfxStartSine(rd8(angle), size));
}

/*
 * @routine CD:3C8F BattleGfxTurnPoint
 * WHAT IT DOES: Turns a point in space round the three axes, one after the other.
 * HOW: Each turn changes two of the three coordinates: across and depth by the second
 * angle, down and depth by the first, across and down by the third. The upper bytes of the products
 * are added, so each turn loses a little.
 * WAITS: no.
 * Entry: the point's across, down and depth in work RAM, the three angles in scratch bytes.
 * Exit: nothing; the turned point is in work RAM.
 */
void BattleGfxTurnPoint(void)
{
    u8 size, part;

    size = rd8(point_x);
    wr8(screen_scratch + 2, cosine_part(screen_scratch + 6, size));
    size = rd8(point_depth);
    part = sine_part(screen_scratch + 6, size);
    wr8(turned_x, (u8)(part + rd8(screen_scratch + 2)));
    wr8(turned_y, rd8(point_y));
    size = (u8)-rd8(point_x);
    wr8(screen_scratch + 2, sine_part(screen_scratch + 6, size));
    size = rd8(point_depth);
    part = cosine_part(screen_scratch + 6, size);
    wr8(turned_depth, (u8)(part + rd8(screen_scratch + 2)));

    size = rd8(turned_depth);
    wr8(screen_scratch + 2, sine_part(screen_scratch + 4, size));
    size = rd8(turned_y);
    part = cosine_part(screen_scratch + 4, size);
    wr8(turned_y, (u8)(part - rd8(screen_scratch + 2)));
    wr8(screen_scratch + 2, sine_part(screen_scratch + 4, size));
    size = rd8(turned_depth);
    part = cosine_part(screen_scratch + 4, size);
    wr8(turned_depth, (u8)(part + rd8(screen_scratch + 2)));

    size = rd8(turned_x);
    wr8(screen_scratch + 2, sine_part(screen_scratch + 8, size));
    size = rd8(turned_y);
    part = cosine_part(screen_scratch + 8, size);
    wr8(turned_y, (u8)(part + rd8(screen_scratch + 2)));
    wr8(screen_scratch + 2, sine_part(screen_scratch + 8, size));
    size = rd8(turned_x);
    part = cosine_part(screen_scratch + 8, size);
    wr8(turned_x, (u8)(part - rd8(screen_scratch + 2)));
}

/*
 * @routine CD:3D90 BattleGfxHalfSine
 * WHAT IT DOES: Half a sine times a distance.
 * HOW: The sine is halved, so that a whole distance gives half of it as the greatest result.
 * WAITS: for the multiplier, with instructions that do other work.
 * Entry: the angle; the distance in a scratch byte. Exit: the product with its sign.
 */
u8 BattleGfxHalfSine(u8 angle)
{
    wr8(WRMPYA, rd8(sine_sizes + angle) >> 1);
    wr8(WRMPYB, rd8(screen_scratch + 2));
    return signed_product((angle & NEGATIVE) != 0);
}

/*
 * @routine CD:3DC3 BattleGfxSqueezedSine
 * WHAT IT DOES: Half a sine times a distance, made smaller by the sine of a second angle.
 * HOW: Two multiplications, the upper byte of the first going into the second. The second angle's sign
 * does not count.
 * WAITS: for the multiplier, with a few instructions that do nothing.
 * Entry: the angle; the second angle and the distance in scratch bytes. Exit: the product with
 * the sign of the first angle.
 */
u8 BattleGfxSqueezedSine(u8 angle)
{
    wr8(screen_scratch + 4, rd8(sine_sizes + rd8(screen_scratch)));
    wr8(WRMPYA, rd8(sine_sizes + angle) >> 1);
    wr8(WRMPYB, rd8(screen_scratch + 2));
    wr8(WRMPYA, rd8(RDMPYH));
    wr8(WRMPYB, rd8(screen_scratch + 4));
    return signed_product((angle & NEGATIVE) != 0);
}

/*
 * @routine CD:3E21 BattleGfxEffectMultiplyBytes
 * WHAT IT DOES: Multiplies two bytes. Nothing in the game calls it.
 * HOW: The hardware multiplies.
 * WAITS: no.
 * Entry: the two bytes in scratch bytes. Exit: the product in a scratch word.
 */
void BattleGfxEffectMultiplyBytes(void)
{
    wr8(WRMPYA, rd8(screen_scratch));
    wr8(WRMPYB, rd8(screen_scratch + 2));
    wr16(screen_scratch + 4, rd16(RDMPYL));
}
