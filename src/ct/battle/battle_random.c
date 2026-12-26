/* The battle's numbers by chance. */
#include "ct.h"

/*
 * A number from `low` up to one below `end`. The byte of the table that `counter` points at is divided by the
 * width, the rest is added to `low`, and the counter goes on.
 */
static struct r_a16_x16_y16_c draw(u16 end, u8 low, u32 counter)
{
    struct r_a16_x16_y16_c r = { end, 0, 0, true };
    u16 kept, rest;
    u8 at, width;

    wr8(draw_lowest, low);
    kept = rd16(battle_product_or_quotient);
    low = rd8(draw_lowest);
    if (low != 0xFF) {
        wr8(draw_highest, LO(end));
        if (rd8(battle_setup_flags) & 0x20) {
            r.a = W(HI(end), low);
            r.c = false;
        } else {
            width = rd8(draw_highest);
            if (width != 0 && width != rd8(draw_lowest)) {
                at = rd8(counter);
                width = (u8)(width - rd8(draw_lowest));
                if (width == 0xFF) {
                    r.a = W(HI(end), rd8(battle_random_numbers + at));
                } else {
                    wr8(battle_factor_or_divisor, width);
                    wr8(record_experience_wanted, 0);
                    wr8(battle_factor_or_dividend, rd8(battle_random_numbers + at));
                    wr8(record_weapon, 0);
                    r.a = BattleDivide(false);
                    rest = rd8(battle_division_rest);
                    rest = (u16)(rest + rd8(draw_lowest));
                    r.a = W(HI(r.a), rest);
                    r.c = rest > 0xFF;
                    inc8(counter);
                }
            }
        }
    }
    wr16(battle_product_or_quotient, kept);
    r.x = kept;
    return r;
}

/*
 * @routine C1:AF22 BattleRandomBetween
 * WHAT IT DOES: Draws a number from the least one given up to one below the end.
 * HOW: The next byte of a table of 256 mixed bytes is divided by the width; the rest is added to the least
 * number. If the end is 0 or the same as the least number, that is the answer, and 255 as the least number
 * gives the end back. While bit 5 of the battle's switches is set the answer is always the least number. A
 * width of 255 takes the byte as it stands, adds nothing and leaves the counter where it is.
 * WAITS: no.
 * Entry: A the end, x the least number. Exit: A the number; x the quotient word, which is kept; y's high byte
 * 0; the carry of the last sum or compare.
 */
struct r_a16_x16_y16_c BattleRandomBetween(u16 a, u8 x)
{
    return draw(a, x, draw_place);
}

/*
 * @routine C1:AF79 BattleRandomBetweenAside
 * WHAT IT DOES: The same as the other draw, with a counter of its own, so that the common one is not moved
 * on.
 * HOW: The counter is the only difference.
 * WAITS: no.
 * Entry: A the end, x the least number. Exit: A the number; y's high byte 0.
 */
struct r_a16_y16 BattleRandomBetweenAside(u16 a, u8 x)
{
    struct r_a16_x16_y16_c drawn = draw(a, x, second_draw_place);
    struct r_a16_y16 r = { drawn.a, drawn.y };

    return r;
}
