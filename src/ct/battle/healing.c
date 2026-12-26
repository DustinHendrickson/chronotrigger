/* Giving hit points and magic points back, and draining them from one fighter into another. */
#include "ct.h"

enum {
    WHOLE = 0x0F,             /* the strength that fills up to the most */
    MOST_MEMBER_POINTS = 999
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

/* Works out how much is given back. `most` is the field with the most points the target can have. Hands back
   the carry as it stands afterwards. */
static bool amount_given_back(u16 strength, u16 divisor, u32 most)
{
    u8 rate = rd8(attack_number_2);
    bool carry;

    if (rate == WHOLE) {
        u16 target = rd16(target_record);
        wr16(battle_work_first, rd16(most + target));
        return true;
    }
    carry = multiply(strength, rd16(attack_number_2), rate >= WHOLE);
    wr16(battle_work_first, rd16(battle_product_or_quotient));
    (void)divide(rd16(battle_work_first), divisor, carry);
    if (rd8(battle_division_rest) != 0) {
        u16 extra = BattleRandomBetween(rd8(attack_number_1), 0).a;
        carry = false;
        wr16(battle_work_first, add16(extra, rd16(battle_work_first), &carry));
        return carry;
    }
    return true;
}

/* Who the attack is now aimed at, from the list of targets. */
static u8 target_in_hand(void)
{
    u8 left = (u8)(rd8(targets_left) - 1);
    return rd8(turn_targets + left);
}

/* Puts the points given back in the list of results and among the numbers to show. */
static void note_given_back(u8 target, u8 flags, bool carry)
{
    u16 slot;

    wr16(points_in_hand, rd16(battle_work_first));
    wr8(points_kind, flags);
    (void)BattleEnterResult(target, carry);
    slot = BattleTargetSlot().a & 0xFF00;
    slot |= rd8(battle_work_table);
    wr8(shown_points + slot, rd8(battle_work_first));
    wr8(shown_points + 1 + slot, rd8(figure_page_byte));
    wr8(shown_points + 2 + slot, rd8(battle_work_record));
}

/*
 * @routine C1:DA37 BattleGiveBackPoints
 * WHAT IT DOES: Gives one target hit points, magic points or both.
 * HOW: Bit 7 of the third number asks for hit points, bit 6 for magic points. A strength of 15 gives as
 * many as the target can have. Otherwise it is the attacker's figure times the strength over 50 for hit
 * points, or 10 times the strength over 10 for magic points; if the division leaves a rest, a random
 * extra below the attacker's figure is added. A party member is given at most 999 hit points. The
 * magic points go on the second page of the results.
 * WAITS: no.
 * Entry: the figure, the strength and what to give in the attack's three numbers; attacker and target
 * chosen. Exit: nothing.
 */
void BattleGiveBackPoints(void)
{
    u8 target;
    bool carry;

    if (rd8(attack_number_3) & 0x80) {
        (void)amount_given_back(rd16(attack_number_1), 50, fighter_max_hp);
        target = target_in_hand();
        wr8(battle_work_record, 1);
        carry = true;
        if (rd8(struck_fighter) < 3) {
            carry = rd16(battle_work_first) >= MOST_MEMBER_POINTS;
            if (carry) {
                wr16(battle_work_first, MOST_MEMBER_POINTS);
            }
        }
        note_given_back(target, 0x80, carry);
        wr8(shown_page, 1);
    }
    inc8(attack_step_number);
    if (rd8(attack_number_3) & 0x40) {
        carry = amount_given_back(10, 10, fighter_most_magic_points);
        target = target_in_hand();
        wr8(battle_work_record, 2);
        note_given_back(target, 0xC0, carry);
    }
    wr8(shown_page, 0);
    dec8(attack_step_number);
}

/* No more can be drained than there is. */
static void limit_drain(u32 points)
{
    u16 target = rd16(target_record);
    u16 has = rd16(points + target);
    if (has < rd16(battle_work_first)) {
        wr16(battle_work_first, has);
    }
}

/*
 * @routine C1:E77B BattleDrain
 * WHAT IT DOES: Takes hit points or magic points from the target and gives them to the attacker.
 * HOW: The amount is the target's points times the strength over 20, plus a random extra below a tenth
 * of that and 3, at least 1 and at most what the target has. The third number says which points: 3 hit
 * points, 7 magic points. It is entered as a gain for the attacker and as a loss for the target, once
 * for the battle and once for the numbers shown. The target also wakes and comes to his senses.
 * WAITS: no.
 * Entry: strength and kind in the second and third number; attacker and target chosen. Exit: nothing.
 */
void BattleDrain(void)
{
    struct r_a16_y16 shown;
    u16 at;
    u16 amount;
    u16 extra;
    u8 kind;
    u8 who;
    bool carry = false;

    at = rd16(target_record);
    at = add16(at, rd16(attack_number_3), &carry);
    amount = rd16(fighter_marks + at);
    carry = multiply(amount, rd8(attack_number_2), carry);
    carry = divide(rd16(battle_product_or_quotient), 20, carry);
    wr16(battle_kept_number, rd16(battle_product_or_quotient));
    (void)divide(rd16(battle_product_or_quotient), 10, carry);
    extra = BattleRandomBetween((u8)(rd8(battle_product_or_quotient) + 3), 0).a;
    amount = (u16)(extra + rd16(battle_kept_number));
    if (amount == 0) {
        amount = 1;
    }
    wr16(battle_work_first, amount);

    kind = rd8(attack_number_3);
    if (kind == 7) {
        wr8(points_kind, 0xC0);
        limit_drain(fighter_mp);
    } else if (kind == 3) {
        wr8(points_kind, 0x80);
        limit_drain(fighter_hp);
    }

    /* the attacker's gain */
    carry = BattleAttackerSlot();
    amount = rd16(battle_work_first);
    at = rd16(battle_work_fifth);
    wr16(shown_points + at, amount);
    who = rd8(turn_actor);
    wr16(points_in_hand, rd16(battle_work_first));
    (void)BattleEnterResult(who, carry);

    /* the target's loss */
    (void)BattleTargetSlot();
    amount = rd16(battle_work_first);
    at = rd16(battle_work_table);
    wr16(shown_points + at, amount);
    who = rd8(struck_fighter);
    wr8(points_kind, 0x40);
    kind = rd8(attack_number_3);
    if (kind == 3) {
        wr8(points_kind, 0);
    }
    wr16(points_in_hand, rd16(battle_work_first));
    shown = BattleEnterResult(who, kind >= 3);

    if (rd8(attack_number_3) == 3) {
        at = rd16(battle_work_table);
        wr16(shown_points + 2 + at, W(HI(shown.a), 3));
    } else {
        at = rd16(battle_work_table);
        wr16(shown_points + 2 + at, W(HI(shown.a), 4));
    }
    kind = rd8(attack_number_3);
    at = rd16(battle_work_fifth);
    wr16(shown_points + 2 + at, kind == 3 ? 1 : 2);
    (void)BattleWakeTarget(LO(shown.y), kind >= 3);
    BattleDrainDone();
}
