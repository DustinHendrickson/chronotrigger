/* Whether an attack reaches its target: accuracy against evasion, with the states of both. */
#include "ct.h"

static bool multiply(u16 a, u16 b, bool carry)
{
    wr16(battle_factor_or_dividend, a);
    wr16(battle_factor_or_divisor, b);
    return BattleMultiply(carry).c;
}

/* A division gives the carry back as it came. */
static bool divide(u16 a, u16 b, bool carry)
{
    wr16(battle_factor_or_dividend, a);
    wr16(battle_factor_or_divisor, b);
    (void)BattleDivide(carry);
    return carry;
}

/* A byte figure times one number over 20, and one more. */
static bool scale_figure(u32 figure, u16 times, bool carry)
{
    carry = multiply(rd8(figure), times, carry);
    carry = divide(rd16(battle_product_or_quotient), 20, carry);
    wr16(figure, (u16)(rd16(battle_product_or_quotient) + 1));
    return carry;
}

/*
 * @routine C1:DC64 BattleHitRoll
 * WHAT IT DOES: Decides whether a blow hits.
 * HOW: The accuracy against the evasion in hundredths, against a random number. An accuracy as high as
 * the evasion counts as 99 of 100. One more byte, which nothing reads, is cleared too.
 * WAITS: no.
 * Entry: accuracy and evasion in the first two numbers. Exit: the first number 1 for a hit, 0 for a
 * miss; Y only its high byte.
 */
u16 BattleHitRoll(void)
{
    struct r_a16_x16_y16_c random;
    bool carry;
    u8 accuracy = rd8(attack_number_1);

    carry = accuracy >= rd8(attack_number_2);
    if (carry) {
        wr8(attack_number_1, 99);
        wr8(attack_number_2, 100);
    }
    carry = multiply(rd8(attack_number_1), 100, carry);
    wr16(battle_factor_or_dividend, rd16(battle_product_or_quotient));
    wr16(battle_factor_or_divisor, rd8(attack_number_2));
    (void)BattleDivide(carry);
    wr16(attack_number_1, rd16(battle_product_or_quotient));
    random = BattleRandomBetween(100, 0);
    wr8(attack_number_2, LO(random.a));
    accuracy = rd8(attack_number_1);
    wr8(attack_number_1, accuracy >= rd8(attack_number_2) ? 1 : 0);
    wr8(attack_cleared_byte, 0);
    return random.y;
}

/*
 * @routine C1:DE87 BattleEnemyShrugsOff
 * WHAT IT DOES: Tells whether an enemy is of a kind this attack does nothing to.
 * HOW: The bits of the two numbers are compared; a bit in both means yes. Party members are never meant.
 * WAITS: no.
 * Entry: the bits in the first two numbers, the target chosen. Exit: the first number 1 for yes, 0 for no.
 */
void BattleEnemyShrugsOff(void)
{
    u8 common = 0;

    if (rd8(struck_fighter) >= 3) {
        common = rd8(attack_number_1);
        common &= rd8(attack_number_2);
    }
    wr8(attack_number_1, common != 0 ? 1 : 0);
}

/*
 * @routine C1:DE9E BattleAttackerAccuracy
 * WHAT IT DOES: Lowers the attacker's accuracy for the states he is in.
 * HOW: Blind or confused he keeps 5 twentieths and 1, poisoned 15 twentieths and 1. Only the first that
 * fits counts.
 * WAITS: no.
 * Entry: the accuracy in the first number; A only its high byte, and the carry, go through. Exit: the
 * accuracy in its place; A only its high byte; the carry.
 */
struct r_a16_c BattleAttackerAccuracy(u16 a, bool c)
{
    struct r_a16_c r = { a, c };
    u16 attacker = rd16(attacker_record);

    if (rd8(fighter_ailments + attacker) & 0x05) {
        r.c = scale_figure(attack_number_1, 5, c);
        r.a = 0;
    } else if (rd8(fighter_ailments + attacker) & 0x40) {
        r.c = scale_figure(attack_number_1, 15, c);
        r.a = 0;
    }
    return r;
}

/*
 * @routine C1:DEF0 BattleTargetEvasion
 * WHAT IT DOES: Changes the target's evasion for the states he is in and for the difference in level.
 * HOW: Two states that help him raise it to two and a half times (at most 255) or to double; then the
 * harmful ones do not count. Otherwise asleep or stopped leaves 4 twentieths, blind or confused 10, slow
 * 15, and poison takes half as well; each adds 1. If the attacker's level is not below the target's, the
 * difference over 20 is divided once more: this was meant to be by 2, but the number is never stored, so
 * it is by 20 again. The sum with the evasion is only used when it goes over 255: then the evasion is
 * 255, otherwise it is thrown away.
 * WAITS: no.
 * Entry: the evasion in the second number; attacker and target chosen; A only its high byte, and the
 * carry. Exit: the evasion in its place.
 */
void BattleTargetEvasion(u16 a, bool c)
{
    u16 target = rd16(target_record);
    u16 attacker;
    u8 high = HI(a);
    u8 states = rd8(fighter_help_states + target);
    u8 level;

    states |= rd8(fighter_gear_help + target);
    if (states & 0x40) {
        u16 evasion;
        (void)multiply(rd16(attack_number_2), W(high, 5), c);
        evasion = rd16(battle_product_or_quotient) >> 1;
        wr16(attack_number_2, evasion < 0xFF ? evasion : 0xFF);
        high = 0;
    } else if (states & 0x01) {
        (void)multiply(rd16(attack_number_2), W(high, 2), c);
        wr16(attack_number_2, rd16(battle_product_or_quotient));
        high = 0;
    } else {
        target = rd16(target_record);
        wr8(battle_work_table, rd8(fighter_ailments + target));
        if (rd8(battle_work_table) & 0x82) {
            (void)scale_figure(attack_number_2, 4, c);
            high = 0;
        } else if (rd8(battle_work_table) & 0x05) {
            (void)scale_figure(attack_number_2, 10, c);
            high = 0;
        } else {
            if (rd8(battle_work_table) & 0x20) {
                c = scale_figure(attack_number_2, 15, c);
                high = 0;
            }
            if (rd8(battle_work_table) & 0x40) {
                (void)scale_figure(attack_number_2, 10, c);
                high = 0;
            }
        }
    }

    attacker = rd16(attacker_record);
    level = rd8(fighter_level + attacker);
    target = rd16(target_record);
    if (level >= rd8(fighter_level + target)) {
        u8 extra;
        bool carry;
        level = (u8)(level - rd8(fighter_level + target));
        (void)divide(W(high, level), 20, true);
        wr16(battle_factor_or_dividend, rd16(battle_product_or_quotient));
        (void)BattleDivide(true);
        extra = rd8(battle_product_or_quotient);
        carry = false;
        (void)add8(extra, rd8(attack_number_2), &carry);
        if (carry) {
            wr8(attack_number_2, 0xFF);
        }
    }
}

/*
 * @routine C1:E76E BattleRandomUpTo
 * WHAT IT DOES: Puts a random number from 0 to the third number in its place.
 * HOW: Asks for a random number up to one more than the limit.
 * WAITS: no.
 * Entry: the limit in the third number. Exit: the random number in its place; Y only its high byte.
 */
u16 BattleRandomUpTo(void)
{
    struct r_a16_x16_y16_c random = BattleRandomBetween((u8)(rd8(attack_number_3) + 1), 0);

    wr8(attack_number_3, LO(random.a));
    return random.y;
}
