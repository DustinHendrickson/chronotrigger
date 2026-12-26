/* The battle's product and quotient, bit by bit in work RAM. */
#include "ct.h"

/* Moves a word one bit down or up through the carry. */
static void word_down(u32 place, bool *c)
{
    u16 v = rd16(place);

    wr16(place, (u16)(v >> 1 | *c << 15));
    *c = v & 1;
}

static void word_up(u32 place, bool *c)
{
    u16 v = rd16(place);

    wr16(place, (u16)(v << 1 | *c));
    *c = v >> 15;
}

/*
 * @routine C1:C90B BattleMultiply
 * WHAT IT DOES: Multiplies two words to a double word.
 * HOW: Sixteen steps: a bit out of one factor decides whether the other is added to the product's upper half,
 * and the product moves down a bit. The carry at the start ends up as the lowest bit of the used up factor.
 * WAITS: no.
 * Entry: the factors in their places. Exit: the product; A 0, carry false.
 */
struct r_a16_c BattleMultiply(bool c)
{
    struct r_a16_c r = { 0, false };
    u16 sum;
    u8 step;

    wr16(battle_product_or_quotient, 0);
    wr16(battle_product_high, 0);
    for (step = 0; step < 16; step++) {
        word_down(battle_factor_or_divisor, &c);
        if (c) {
            c = false;
            sum = rd16(battle_factor_or_dividend);
            sum = add16(sum, rd16(battle_product_high), &c);
            wr16(battle_product_high, sum);
        }
        word_down(battle_product_high, &c);
        word_down(battle_product_or_quotient, &c);
    }
    r.c = c;
    return r;
}

/*
 * @routine C1:C92A BattleDivide
 * WHAT IT DOES: Divides a number by a word.
 * HOW: Thirty-two steps: the dividend moves up into the rest, and the divisor is taken off when it fits. The
 * dividend has a second word above the one the callers set. It is the upper half of the last product, or
 * whatever the last division left there, and nobody clears it. A 0 in the lower word or the divisor gives 0
 * and rest 0.
 * WAITS: no.
 * Entry: the dividend and divisor in their places; the carry comes into the dividend's lowest bit. Exit: the
 * quotient and the rest; A 0; the caller's carry and register widths are kept.
 */
u16 BattleDivide(bool c)
{
    u16 rest;
    u8 step;

    wr16(battle_product_or_quotient, 0);
    wr16(battle_division_rest, 0);
    if (rd16(battle_factor_or_dividend) == 0) {
        return 0;
    }
    if (rd16(battle_factor_or_divisor) == 0) {
        return 0;
    }
    for (step = 0; step < 32; step++) {
        word_up(battle_factor_or_dividend, &c);
        word_up(battle_product_high, &c);
        word_up(battle_division_rest, &c);
        c = true;
        rest = rd16(battle_division_rest);
        rest = sub16(rest, rd16(battle_factor_or_divisor), &c);
        wr16(battle_division_rest, rest);
        if (!c) {
            rest = rd16(battle_division_rest);
            rest = add16(rest, rd16(battle_factor_or_divisor), &c);
            wr16(battle_division_rest, rest);
            c = false;
        }
        word_up(battle_product_or_quotient, &c);
    }
    return 0;
}
