/*
 * Quick shares of a number: a fifth, a tenth and so on, by shifts and differences, without a division.
 * Each starts from a simple fraction and takes ever smaller parts of it away. The result is a little too
 * large.
 */
#include "ct.h"

/* Takes the scratch word, shifted down once more, away from what is left. */
static u16 take_next(u16 left, u8 shift)
{
    wr16(battle_work_second, rd16(battle_work_second) >> shift);
    return (u16)(left - rd16(battle_work_second));
}

/* Takes the first part away: the start shifted down. */
static u16 take_first(u16 start, u8 shift)
{
    wr16(battle_work_second, start >> shift);
    return (u16)(start - rd16(battle_work_second));
}

/* A byte moved to the high half, so that the low half holds the fraction. */
static u16 with_fraction(u16 a)
{
    return W(LO(a), HI(a));
}

/*
 * @routine C1:C02A BattleFifthOf
 * WHAT IT DOES: A fifth of a byte.
 * HOW: 1/4 less 1/8, 1/16, 1/128 and 1/256 of it, with 8 bits of fraction, which are cut off at the end.
 * WAITS: no.
 * Entry: A the number. Exit: the share as a word in the result's place; y a byte left over from the sums.
 */
u8 BattleFifthOf(u16 a)
{
    u16 left = take_first(with_fraction(a) >> 2, 3), last;

    left = take_next(left, 1);
    left = take_next(left, 3);
    last = take_next(left, 1);
    wr16(battle_kept_number, HI(last));
    return LO(left);
}

/*
 * @routine C1:C063 BattleThreeTenthsOf
 * WHAT IT DOES: Three tenths of a byte.
 * HOW: 1/2 less 1/4, 1/8, 1/64 and 1/128 of it, with 8 bits of fraction, which are cut off at the end.
 * WAITS: no.
 * Entry: A the number. Exit: the share as a word in the result's place; y a byte left over from the sums.
 */
u8 BattleThreeTenthsOf(u16 a)
{
    u16 left = take_first(with_fraction(a) >> 1, 2), last;

    left = take_next(left, 1);
    left = take_next(left, 3);
    last = take_next(left, 1);
    wr16(battle_kept_number, HI(last));
    return LO(left);
}

/*
 * @routine C1:C09A BattleThreeFifthsOf
 * WHAT IT DOES: Three fifths of a byte. Nothing is known to reach it.
 * HOW: The number less 1/4, 1/8, 1/64, 1/128 and 1/1024 of it, with 8 bits of fraction, cut off at the end.
 * WAITS: no.
 * Entry: A the number. Exit: the share as a word in the result's place.
 */
void BattleThreeFifthsOf(u16 a)
{
    u16 left = take_first(with_fraction(a), 2);

    left = take_next(left, 1);
    left = take_next(left, 3);
    left = take_next(left, 1);
    left = take_next(left, 3);
    wr16(battle_kept_number, HI(left));
}

/*
 * @routine C1:C0DC BattleThreeFifthsOfWord
 * WHAT IT DOES: Three fifths of a word. Nothing is known to reach it.
 * HOW: The number less 1/4, 1/8, 1/64, 1/128 and 1/1024 of it.
 * WAITS: no.
 * Entry: A the number. Exit: the share in the result's place.
 */
void BattleThreeFifthsOfWord(u16 a)
{
    u16 left = take_first(a, 2);

    left = take_next(left, 1);
    left = take_next(left, 3);
    left = take_next(left, 1);
    left = take_next(left, 3);
    wr16(battle_kept_number, left);
}

/*
 * @routine C1:C119 BattleFourFifthsOf
 * WHAT IT DOES: Four fifths of a byte. Nothing is known to reach it.
 * HOW: The number less 1/8, 1/16, 1/128 and 1/256 of it, with 8 bits of fraction, cut off at the end.
 * WAITS: no.
 * Entry: A the number. Exit: the share as a word in the result's place.
 */
void BattleFourFifthsOf(u16 a)
{
    u16 left = take_first(with_fraction(a), 3);

    left = take_next(left, 1);
    left = take_next(left, 3);
    left = take_next(left, 1);
    wr16(battle_kept_number, HI(left));
}

/*
 * @routine C1:C150 BattleFourFifthsOfWord
 * WHAT IT DOES: Four fifths of a word. Nothing is known to reach it.
 * HOW: The number less 1/8, 1/16, 1/128 and 1/256 of it.
 * WAITS: no.
 * Entry: A the number. Exit: the share in the result's place.
 */
void BattleFourFifthsOfWord(u16 a)
{
    u16 left = take_first(a, 3);

    left = take_next(left, 1);
    left = take_next(left, 3);
    left = take_next(left, 1);
    wr16(battle_kept_number, left);
}

/*
 * @routine C1:C182 BattleTenthOf
 * WHAT IT DOES: A tenth of a byte. Nothing is known to reach it.
 * HOW: 1/8 less 1/8, 1/16 and 1/128 of it, with 8 bits of fraction, which are cut off at the end.
 * WAITS: no.
 * Entry: A the number. Exit: the share as a word in the result's place.
 */
void BattleTenthOf(u16 a)
{
    u16 left = take_first(with_fraction(a) >> 3, 3);

    left = take_next(left, 1);
    left = take_next(left, 3);
    wr16(battle_kept_number, HI(left));
}

/*
 * @routine C1:C1B2 BattleTenthOfWord
 * WHAT IT DOES: A tenth of a word.
 * HOW: 1/8 less 1/8, 1/16 and 1/128 of it.
 * WAITS: no.
 * Entry: A the number. Exit: the share in the result's place; y the share before the last part was taken
 * away; carry set, as nothing is borrowed.
 */
struct r_y16_c BattleTenthOfWord(u16 a)
{
    struct r_y16_c r;
    u16 left = take_first(a >> 3, 3), last;

    left = take_next(left, 1);
    last = take_next(left, 3);
    wr16(battle_kept_number, last);
    r.y = left;
    r.c = true;
    return r;
}
