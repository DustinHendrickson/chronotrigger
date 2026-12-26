/* What experience brings after a battle: levels, and the figures that grow with them. */
#include "ct.h"

/* A character's record in the battle and the one that is saved begin with the same fields. */
enum {
    MOST_LEVEL = 99,
    MOST_FIGURE = 99,
    MOST_SPEED = 50,
    SAVED_RECORD = 0x50
};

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

/* Works one figure out anew: what it was at level 1, and the growth for each level since in hundredths. */
static bool grow(u32 growth, u32 first, u32 figure, bool carry)
{
    u16 at = rd16(growth_place);
    u8 value;

    wr16(battle_factor_or_dividend, rd8(growth + at));
    at = rd16(growing_record);
    wr16(battle_factor_or_divisor, (u8)(rd8(battle_work_sixth + at) - 1));
    carry = BattleMultiply(carry).c;
    (void)divide(rd16(battle_product_or_quotient), 100, carry);
    at = rd16(growing_record);
    value = rd8(first + at);
    wr16(battle_factor_or_dividend, value);
    carry = false;
    value = add8(value, rd8(battle_product_or_quotient), &carry);
    at = rd16(growing_record);
    wr8(figure + at, value);
    return carry;
}

/*
 * @routine C1:F623 BattleGainLevel
 * WHAT IT DOES: Puts the experience in hand toward a character's next level, and if he reaches it raises his
 * figures.
 * HOW: Hit points and magic points grow by steps from their own tables. The other figures are worked out
 * from their first value and the character's growth in hundredths of a point for each level, so nothing is
 * lost by rounding. Speed does not grow with levels. The figures stop at 99, speed at 50.
 * WAITS: no.
 * Entry: the experience left to give, the place of the character's record. Exit: what is left in its place.
 */
void BattleGainLevel(void)
{
    u16 at;
    u16 i;
    u16 word;
    u8 figure;
    bool carry;

    BattleSpendExperience();
    if (rd8(level_reached) != 0) {
        return;
    }
    carry = BattleRaiseMostPoints();
    at = rd16(growing_record);
    (void)multiply(rd8(battle_work_first + at), 7, carry);
    word = rd8(battle_product_or_quotient);
    carry = false;
    wr16(growth_place, add16(word, VER(0x25FA, 0x22B7), &carry));

    carry = grow(battle_data_bank, saved_first_strength, saved_strength, carry);
    carry = grow(item_entry_1, battle_kept_number, battle_work_fourth, carry);
    carry = grow(item_entry_3, battle_division_rest, saved_accuracy, carry);
    carry = grow(item_entry_4, saved_first_evasion, battle_work_fifth, carry);
    carry = grow(battle_data_bank + 5, saved_first_magic, battle_work_table, carry);
    (void)grow(battle_data_bank + 6, saved_first_magic_defence, saved_magic_defence, carry);

    at = rd16(growing_record);
    for (i = 0; i < 7; i++, at++) {
        figure = rd8(saved_strength + at);
        if (figure >= MOST_FIGURE) {
            wr8(saved_strength + at, MOST_FIGURE);
        }
    }
    at = rd16(growing_record);
    if (MOST_SPEED < rd8(saved_speed + at)) {
        wr8(saved_speed + at, MOST_SPEED);
    }
}

/*
 * @routine C1:F7B9 BattleSpendExperience
 * WHAT IT DOES: Takes the experience in hand off what a character still wants for his next level, and raises
 * the level when it is enough.
 * HOW: One level at a time; what is left stays in hand for another call. A new level sets what the next one
 * takes, from a table, marks the member for the messages and counts his levels. At level 99 the rest is
 * thrown away and nothing more is wanted. For a fallen character nothing happens at all.
 * WAITS: no.
 * Entry: the experience left to give, the place of the character's record. Exit: the answer in its place, 0
 * for a new level, 255 for none.
 */
void BattleSpendExperience(void)
{
    u16 at;
    u16 word;
    u8 level;

    wr8(level_reached, 0xFF);
    at = rd16(growing_record);
    if (!(rd8(saved_states + at) & 0x80)) {
        at = rd16(growing_record);
        if (rd8(battle_work_sixth + at) >= MOST_LEVEL) {
            wr16(spoils_experience, 0);
            wr8(spoils_to_tell, rd8(spoils_to_tell) | 0x80);
            return;
        }
        wr8(spoils_to_tell, rd8(spoils_to_tell) | 0x80);
        at = rd16(growing_record);
        word = rd16(spoils_experience);
        if (word >= rd16(record_experience_wanted + at)) {
            wr8(level_reached, 0);
            word = rd16(spoils_experience);
            wr16(spoils_experience, (u16)(word - rd16(record_experience_wanted + at)));
            inc8(battle_work_sixth + at);
            at = rd16(attacker_record);
            wr8(member_level_news + at, rd8(member_level_news + at) | 0x80);
            at = rd16(growing_record);
            if (MOST_LEVEL < rd8(battle_work_sixth + at)) {
                wr8(battle_work_sixth + at, MOST_LEVEL);
            }
            at = rd16(growing_record);
            level = rd8(battle_work_sixth + at);
            word = rd16(experience_for_level + (u8)(level << 1));
            at = rd16(growing_record);
            wr16(record_experience_wanted + at, word);
            at = rd16(attacker_record);
            inc16(levels_reached + at);
        } else {
            word = rd16(record_experience_wanted + at);
            wr16(record_experience_wanted + at, (u16)(word - rd16(spoils_experience)));
            wr16(spoils_experience, 0);
        }
    }
    at = rd16(growing_record);
    if (rd8(battle_work_sixth + at) >= MOST_LEVEL) {
        wr8(record_experience_wanted + at, 0);
        wr8(battle_product_or_quotient + at, 0);
    }
}

/* Finds the step of a growth table that holds for the character's level: 4 pairs of a last level and a gain
   for each character. Hands back the pair's place. */
static u16 growth_step(u32 last_levels)
{
    for (;;) {
        u16 at = rd16(growing_record);
        u8 pair = (u8)(rd8(battle_work_first + at) << 3);
        u8 last;
        pair = (u8)(pair + rd8(battle_work_fifth));
        wr16(battle_work_first, pair);
        last = rd8(last_levels + pair);
        at = rd16(growing_record);
        if (last >= rd8(battle_work_sixth + at)) {
            return rd16(battle_work_first);
        }
        inc8(battle_work_fifth);
        inc8(battle_work_fifth);
    }
}

/*
 * @routine C1:F871 BattleRaiseMostPoints
 * WHAT IT DOES: Raises the most hit points and magic points of a character for his new level.
 * HOW: Two tables with four steps for each character: up to which level, and how many points a level gives.
 * At most 999 hit points and 99 magic points.
 * WAITS: no.
 * Entry: the place of the character's record, the new level in it. Exit: the carry set if the magic points
 * reached 99.
 */
bool BattleRaiseMostPoints(void)
{
    u16 at;
    u16 points;

    wr16(battle_work_fifth, 0);
    points = rd8(hit_point_growth + 1 + growth_step(hit_point_growth));
    at = rd16(growing_record);
    points = (u16)(points + rd16(saved_most_hit_points + at));
    wr16(saved_most_hit_points + at, points);
    if (points >= 999) {
        wr16(saved_most_hit_points + at, 999);
    }
    wr16(battle_work_fifth, 0);

    points = rd8(magic_point_growth + 1 + growth_step(magic_point_growth));
    at = rd16(growing_record);
    points = (u16)(points + rd16(saved_most_magic_points + at));
    wr16(saved_most_magic_points + at, points);
    if (points >= 99) {
        wr16(saved_most_magic_points + at, 99);
        return true;
    }
    return false;
}

/*
 * @routine C1:F908 BattleAddExperience
 * WHAT IT DOES: Adds the experience of the battle to all a character has.
 * HOW: A number of three bytes that is meant to stop at 9999999. When it goes past, the high byte is set to
 * that of the limit, and the two low ones only if they are higher than the limit's.
 * WAITS: no.
 * Entry: X the place of the character's record, the experience in its place. Exit: nothing.
 */
void BattleAddExperience(u16 x)
{
    u16 sum = rd16(saved_experience + x);
    bool carry = false;

    sum = add16(sum, rd16(spoils_experience), &carry);
    wr16(saved_experience + x, sum);
    if (carry) {
        inc8(saved_experience_high + x);
    }
    if (rd8(saved_experience_high + x) >= 0x98) {
        wr8(saved_experience_high + x, 0x98);
        if (rd16(saved_experience + x) >= 0x9680) {
            wr16(saved_experience + x, 0x967F);
        }
    }
}

/* Gives one member all of the experience, level after level. */
static void member_gains(u16 member, u32 levels, u32 who, u16 record, u16 next, u16 after_next)
{
    wr8(levels, 0);
    if (rd8(who) & 0x80) {
        return;
    }
    BattleAddExperience(record);
    do {
        wr16(attacker_record, member);
        wr16(growing_record, record);
        wr16(second_growing_record, next);
        wr16(third_growing_record, after_next);
        BattleGainLevel();
    } while (rd16(spoils_experience) != 0);
}

/*
 * @routine C1:F93E BattleShareRewards
 * WHAT IT DOES: Gives the party the experience and technique points of a battle that was won.
 * HOW: Each of the three members who still stands gets all of the experience, not a share. Then come the
 * technique points, and at last the characters who stayed behind.
 * WAITS: no.
 * Entry: the battle's experience and technique points. Exit: A only its high byte.
 */
u16 BattleShareRewards(void)
{
    u16 gained = rd16(spoils_experience);

    member_gains(0, levels_reached, who_stands, PTR(fighter_record), PTR(second_member_record),
        PTR(third_member_record));
    wr16(spoils_experience, gained);
    member_gains(1, levels_reached + 1, who_stands + 1, PTR(second_member_record), PTR(third_member_record),
        PTR(fighter_record));
    wr16(spoils_experience, gained);
    member_gains(2, levels_reached + 2, who_stands + 2, PTR(third_member_record), PTR(fighter_record),
        PTR(second_member_record));
    wr16(spoils_experience, gained);
    return BattleShareWithReserve(BattleLearnTechniques());
}

/*
 * @routine C1:F9EA BattleRewardsUnusedReturn
 * WHAT IT DOES: Nothing. Nothing is known to call it.
 * HOW: It only returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleRewardsUnusedReturn(void)
{
}

/*
 * @routine C1:F9EB BattleShareWithReserve
 * WHAT IT DOES: Gives the characters who are with the party but not in the battle three quarters of the
 * experience.
 * HOW: Each has a bit in the byte of characters who have joined; those in the battle are passed over. Their
 * saved records are used directly. Only one level is worked out for each, however much experience there
 * is; what would be left after it is lost, though it is in the sum of all his experience.
 * WAITS: no.
 * Entry: the battle's experience; the carry goes through the first product. Exit: A only its high byte.
 */
u16 BattleShareWithReserve(bool c)
{
    u8 character;

    wr16(attacker_record, 3);
    wr16(reserve_bits_left, 0);
    wr16(battle_work_fighter, 0);
    wr8(reserve_bits_left, rd8(members_joined));
    do {
        if (rd8(reserve_bits_left) & 0x80) {
            u16 at = rd16(battle_work_fighter);
            if (rd8(member_place_of + at) & 0x80) {
                u16 gained;
                u16 word;
                wr16(battle_factor_or_divisor, at);
                wr16(battle_factor_or_dividend, SAVED_RECORD);
                (void)BattleMultiply(c);
                word = rd16(battle_product_or_quotient);
                c = false;
                wr16(growing_record, add16(word, PTR(member_records), &c));
                gained = rd16(spoils_experience);
                c = multiply(gained, 15, c);
                (void)divide(rd16(battle_product_or_quotient), 20, c);
                wr16(spoils_experience, rd16(battle_product_or_quotient));
                BattleAddExperience(rd16(growing_record));
                BattleGainLevel();
                wr16(spoils_experience, gained);
            }
        }
        wr8(reserve_bits_left, (u8)(rd8(reserve_bits_left) << 1));
        inc8(battle_work_fighter);
        character = rd8(battle_work_fighter);
        c = false;
    } while (character < 7);
    return character;
}
