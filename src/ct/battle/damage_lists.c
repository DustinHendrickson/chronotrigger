/* The lists of results: what an attack takes from or gives to each fighter, for the battle and for the
   numbers shown, and entering it in the fighters' points at the end. */
#include "ct.h"

enum {
    MOST_DAMAGE = 9999,
    FIGHTER_RECORD = 0x80,
    ALL_FIGHTERS = 0x0580,
    PAGE = 0x2C,              /* one page of a list: 4 bytes for each of 11 fighters */
    HEALS = 0x80,             /* flags of a result */
    OF_MAGIC_POINTS = 0x40,
    WITHOUT_EFFECT = 0x20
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

/* Who the attack is now aimed at, from the list of targets. */
static u8 current_target(void)
{
    u8 left = (u8)(rd8(targets_left) - 1);
    return rd8(turn_targets + left);
}

/* A barrier of the target's leaves seven tenths of the damage. */
static void barrier(bool carry)
{
    carry = divide(rd16(points_in_hand), 10, carry);
    (void)multiply(rd16(battle_product_or_quotient), 7, carry);
    wr16(points_in_hand, rd16(battle_product_or_quotient));
}

/*
 * @routine C1:DCAD BattleDamageTarget
 * WHAT IT DOES: Turns the strength of an attack and the target's defence into damage and enters it.
 * HOW: The strength times 256 less the defence, over 256, plus the random extra, and at least 1. The
 * added effect of the attack or weapon may change it. The target's two barriers each leave seven tenths,
 * but only one of them counts, and an attack may go through either; damage that an effect has set is not
 * weakened. The most is 9999. If the target takes in this element, the damage is turned into a gain.
 * Nothing is entered for a target without hit points. One who is struck down and one who stands go on in
 * the routines that follow. A test for damage of 0 comes too late to be of use: whoever has hit points left
 * has more than 0 and is already dealt with. The target's sleep and confusion end first.
 * WAITS: no.
 * Entry: strength and defence in the first two numbers, attacker and target chosen; Y goes through.
 * Exit: Y's low byte, which is the target or a place in the list.
 */
u8 BattleDamageTarget(u16 y)
{
    struct r_y8_c changed;
    u16 target = rd16(target_record);
    u16 word;
    u16 points;
    u8 left;
    u8 who;
    bool carry = true;

    wr8(fighter_ailments + target, rd8(fighter_ailments + target) & 0xF9);
    word = sub16(0x0100, rd16(attack_number_2), &carry);
    wr16(battle_factor_or_dividend, word);
    wr16(battle_factor_or_divisor, rd16(attack_number_1));
    carry = BattleMultiply(carry).c;
    (void)divide(rd16(battle_product_or_quotient), 0x0100, carry);
    wr16(points_in_hand, rd16(battle_product_or_quotient));
    word = rd16(random_spread) & 0x00FF;
    carry = false;
    word = add16(word, rd16(points_in_hand), &carry);
    wr16(points_in_hand, word);
    if (rd16(points_in_hand) == 0) {
        wr16(points_in_hand, 1);
    }
    wr16(attack_number_1, 0);
    changed = BattleAddedEffects(y, carry);
    left = changed.y;

    target = rd16(target_record);
    who = rd8(fighter_barrier_states + target);
    wr8(battle_work_table, who | rd8(fighter_gear_barriers + target));
    if (!(rd8(attack_marks) & 0x01)) {
        if (!(rd8(attack_flags) & 0x40) && (rd8(battle_work_table) & 0x04)) {
            barrier(changed.c);
        } else if (!(rd8(attack_flags) & 0x80) && (rd8(battle_work_table) & 0x40)) {
            barrier(changed.c);
        }
    }
    (void)BattleTargetSlot();
    carry = rd16(points_in_hand) >= MOST_DAMAGE;
    if (carry) {
        wr16(points_in_hand, MOST_DAMAGE);
    }

    if (rd8(attack_marks) & 0x40) {
        u16 slot;
        who = current_target();
        wr8(points_kind, HEALS);
        left = LO(BattleEnterResult(who, carry).y);
        slot = rd16(battle_work_table);
        wr8(shown_points + 2 + slot, 1);
        wr8(attack_marks, 0xBF & rd8(attack_marks));
        wr16(points_in_hand, (u16)-rd16(points_in_hand));
        BattleShowPoints();
        return left;
    }

    target = rd16(target_record);
    points = rd16(fighter_hp + target);
    if (points == 0) {
        BattleDamageDone();
        return left;
    }
    if (points > rd16(points_in_hand)) {
        return BattleTargetSurvives();
    }
    if (rd16(points_in_hand) == 0) {
        return BattleTargetStruckDown_a16();
    }
    who = current_target();
    wr16(battle_work_table, who);
    wr8(points_kind, 0);
    (void)BattleEnterResult(who, true);
    word = rd16(battle_work_table);
    if (word >= 3) {
        wr8(any_enemy_falls, 1);
        wr8(enemy_falls_by_fighter + word, 1);
        wr8(fighter_wanted_moves + word, 0);
    }
    return BattleTargetStruckDown();
}

/*
 * @routine C1:DE0A BattleTargetStruckDown
 * WHAT IT DOES: Marks a target who loses his last hit points, and goes on to enter the damage.
 * HOW: His turn is taken from him. For a party member, whatever enemies were aiming at him is marked as
 * without an aim.
 * The test for a blow of no damage would come here with A still 16 bits wide, and then the same bytes say
 * something else (that test never succeeds, so this is not known to happen): the turns' marks are written
 * two at a time, the look at who was aiming at him changes nothing (the store has become an instruction
 * that does nothing), and in place of the last mark the processor is told to wait for the next interrupt;
 * after that the bytes run on into the routine for a target who lives.
 * WAITS: no; for a blow of no damage, the next interrupt.
 * Entry: the target chosen, his number at $0E. Exit: Y's low byte the target.
 */
u8 BattleTargetStruckDown(void)
{
    u16 who = current_target();
    u16 i;

    wr8(turn_clock_marks + who, 0);
    if (who < 3) {
        u8 struck;
        wr8(turn_clock_marks + who, 0);
        struck = LO(rd16(battle_work_table));
        for (i = 0; i < 8; i++) {
            if (struck == rd8(enemy_aims + i)) {
                wr8(enemy_script_marks + i, 0xFF);
            }
        }
    }
    wr8(chosen_count, 1);
    return BattleShowDamage();
}

u8 BattleTargetStruckDown_a16(void)
{
    u16 left = (u16)(rd16(targets_left) - 1);
    u16 who = rd16(turn_targets + left);
    u16 i;

    wr16(turn_clock_marks + who, 0);
    if (who < 3) {
        wr16(turn_clock_marks + who, 0);
        (void)rd16(battle_work_table);
        for (i = 0; i < 8; i++) {
            (void)rd16(enemy_aims + i);     /* compared with the target, to no effect */
        }
    }
    /* Here the processor stands still until the next interrupt. */
    return BattleTargetSurvives();
}

/*
 * @routine C1:DE3C BattleTargetSurvives
 * WHAT IT DOES: Enters damage that leaves the target standing.
 * HOW: At most 9999 again, then a loss of hit points in the battle's list, then the list shown.
 * WAITS: no.
 * Entry: the damage in its place, the target chosen. Exit: Y's low byte the target.
 */
u8 BattleTargetSurvives(void)
{
    bool carry = MOST_DAMAGE >= rd16(points_in_hand);
    u8 who;

    if (!carry) {
        wr16(points_in_hand, MOST_DAMAGE);
    }
    who = current_target();
    wr8(points_kind, 0);
    (void)BattleEnterResult(who, carry);
    return BattleShowDamage();
}

/*
 * @routine C1:DE5B BattleShowDamage
 * WHAT IT DOES: Marks the target's place in the list shown as a loss of hit points and enters it.
 * HOW: Kind 3 is that loss.
 * WAITS: no.
 * Entry: the damage in its place, the target chosen. Exit: Y's low byte the target.
 */
u8 BattleShowDamage(void)
{
    u8 who = current_target();
    u16 slot;

    (void)BattleTargetSlot();
    slot = rd16(battle_work_table);
    wr8(shown_points + 2 + slot, 3);
    BattleShowPoints();
    return who;
}

/*
 * @routine C1:DE6F BattleShowPoints
 * WHAT IT DOES: Enters the points in the list shown, and adds them to the attack's whole damage.
 * HOW: The whole is what draining attacks and those that hit again and again ask for afterwards.
 * WAITS: no.
 * Entry: the points in their place, the target's place in the list at $0E. Exit: nothing.
 */
void BattleShowPoints(void)
{
    u16 points = rd16(points_in_hand);
    u16 slot = rd16(battle_work_table);

    wr16(shown_points + slot, points);
    wr16(action_whole_damage, (u16)(points + rd16(action_whole_damage)));
    BattleDamageDone();
}

/*
 * @routine C1:DE83 BattleDamageDone
 * WHAT IT DOES: Nothing: the common end of the routines that enter damage.
 * HOW: It only returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleDamageDone(void)
{
}

/*
 * @routine C1:E895 BattleFetchMissKind
 * WHAT IT DOES: Fetches how a miss of this attack looks and enters it as a miss.
 * HOW: Two calls. Nothing is known to reach it.
 * WAITS: no.
 * Entry: the target chosen. Exit: nothing.
 */
void BattleFetchMissKind(void)
{
    BattleFetchMissFlags();
    BattleEnterMiss();
    BattleDrainDone();
}

/*
 * @routine C1:E89B BattleDrainDone
 * WHAT IT DOES: Nothing: the end of the draining attack.
 * HOW: It only returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleDrainDone(void)
{
}

/*
 * @routine C1:E89F BattleTargetSlot
 * WHAT IT DOES: Finds the target's place in the list of numbers shown.
 * HOW: 4 bytes for each fighter, 44 for each page of the list.
 * WAITS: no.
 * Entry: target and page in their places. Exit: the place at $0E; A only its high byte; the carry of the
 * sum.
 */
struct r_a16_c BattleTargetSlot(void)
{
    struct r_a16_c r;
    u8 who;
    u8 place;

    wr16(battle_work_table, 0);
    who = rd8(struck_fighter);
    wr8(battle_work_table, (u8)(who << 2));
    wr16(battle_factor_or_divisor, rd8(shown_page));
    wr16(battle_factor_or_dividend, PAGE);
    (void)BattleMultiply((who & 0x40) != 0);
    place = rd8(battle_product_or_quotient);
    r.c = false;
    place = add8(place, rd8(battle_work_table), &r.c);
    wr8(battle_work_table, place);
    r.a = place;
    return r;
}

/*
 * @routine C1:E8C0 BattleAttackerSlot
 * WHAT IT DOES: Finds the attacker's place in the list of numbers shown.
 * HOW: As for the target.
 * WAITS: no.
 * Entry: attacker and page in their places. Exit: the place at $10; the carry of the sum.
 */
bool BattleAttackerSlot(void)
{
    u8 who;
    u8 place;
    bool carry;

    wr16(battle_work_fifth, 0);
    who = rd8(turn_actor);
    wr8(battle_work_fifth, (u8)(who << 2));
    (void)multiply(rd8(shown_page), PAGE, (who & 0x40) != 0);
    place = rd8(battle_product_or_quotient);
    carry = false;
    place = add8(place, rd8(battle_work_fifth), &carry);
    wr8(battle_work_fifth, place);
    return carry;
}

/*
 * @routine C1:E8E1 BattleUnusedReturn
 * WHAT IT DOES: Nothing. Nothing is known to call it.
 * HOW: It only returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleUnusedReturn(void)
{
}

/*
 * @routine C1:E8E2 BattleEnterMiss
 * WHAT IT DOES: Enters for the target that the attack missed or did nothing.
 * HOW: Of the attack's two bits for this, one is for a target the attack does nothing to and one for a
 * plain miss; if the one asked about is set, the display is told to show something else as well.
 * WAITS: no.
 * Entry: the two bits in the third number, 1 at $1C to ask for the first of them; the target chosen.
 * Exit: nothing.
 */
void BattleEnterMiss(void)
{
    struct r_a16_c r;
    u8 wanted = rd8(added_effect_value_1) == 1 ? 0x40 : 0x80;
    bool marked;
    u16 slot;
    u8 who;

    wr8(attack_number_3, rd8(attack_number_3) & wanted);
    marked = (rd8(attack_number_3) & 0x80) || (rd8(attack_number_3) & 0x40);

    r = BattleTargetSlot();
    slot = W(HI(r.a), rd8(battle_work_table));
    wr8(shown_points + 2 + slot, 5);
    wr8(shown_points + slot, 0);
    wr8(shown_points + 1 + slot, 0);
    who = rd8(struck_fighter);
    wr8(points_kind, WITHOUT_EFFECT);
    (void)BattleEnterResult(who, r.c);
    if (marked) {
        wr8(action_attack_look, rd8(action_attack_look) | 0x40);
    }
}

/*
 * @routine C1:E9A3 BattleFindAttacker
 * WHAT IT DOES: Finds the record of the fighter who acts.
 * HOW: 128 bytes for each fighter.
 * WAITS: no.
 * Entry: the fighter's number in its place; the carry goes through the product. Exit: the offset in its
 * place; the carry.
 */
bool BattleFindAttacker(bool c)
{
    wr16(battle_factor_or_divisor, rd8(turn_actor));
    wr16(battle_factor_or_dividend, FIGHTER_RECORD);
    c = BattleMultiply(c).c;
    wr16(attacker_record, rd16(battle_product_or_quotient));
    return c;
}

/*
 * @routine C1:E9B8 BattleFindTarget
 * WHAT IT DOES: Takes the last of the targets still to be dealt with and finds his record.
 * HOW: The count of targets is the place in the list; the caller lowers it.
 * WAITS: no.
 * Entry: the list of targets; the carry goes through the product. Exit: number and offset in their
 * places; A only its high byte; the carry.
 */
struct r_a16_c BattleFindTarget(bool c)
{
    struct r_a16_c r;
    u8 who = current_target();

    wr8(struck_fighter, who);
    wr16(battle_factor_or_divisor, who);
    wr16(battle_factor_or_dividend, FIGHTER_RECORD);
    r.c = BattleMultiply(c).c;
    wr16(target_record, rd16(battle_product_or_quotient));
    r.a = 0;
    return r;
}

/*
 * @routine C1:EB68 BattleAddUpResults
 * WHAT IT DOES: Adds up the parts of an action that strikes in several parts, so that one number is shown
 * for each fighter.
 * HOW: Each page is added to the one before, from the last back to the first. The kind of a result goes
 * along if there is one, but a miss on the earlier page stays unless the later page has a miss too. Only
 * the enemies are done: the count begins at the fourth fighter. Then each of them is held to 9999; a
 * negative number, points given, counts as more and becomes 9999 as well.
 * WAITS: no.
 * Entry: the number of pages after the first in the third number, not 0; the carry goes through the first
 * product. Exit: A only its high byte; the carry set.
 */
struct r_a16_c BattleAddUpResults(bool c)
{
    struct r_a16_c r = { PAGE, true };
    u16 at;
    u16 value;
    u8 left;
    u8 slot;

    wr16(battle_work_fifth, 0);
    wr16(battle_work_sixth, 0);
    wr8(battle_work_fifth, 3 * 4);
    wr8(battle_work_sixth, rd8(attack_number_3));
    do {
        do {
            wr16(battle_factor_or_dividend, rd16(battle_work_sixth));
            wr16(battle_factor_or_divisor, PAGE);
            (void)BattleMultiply(c);
            at = rd16(battle_product_or_quotient);
            at = (u16)(at + rd16(battle_work_fifth));
            value = rd16(shown_points + at);
            value = (u16)(value + rd16(shown_results_before + at));
            wr16(shown_results_before + at, value);
            c = true;
            if (rd16(shown_points + 2 + at) != 0) {
                value = rd16(shown_points + 2 + at);
                if (value == 5) {
                    wr16(shown_results_before + 2 + at, value);
                } else {
                    value = rd16(shown_results_before + 2 + at);
                    c = value >= 5;
                    if (value != 5) {
                        wr16(shown_results_before + 2 + at, rd16(shown_points + 2 + at));
                    }
                }
            }
            left = dec8(battle_work_sixth);
        } while (left != 0);
        wr8(battle_work_sixth, rd8(attack_number_3));
        inc8(battle_work_fifth);
        inc8(battle_work_fifth);
        inc8(battle_work_fifth);
        inc8(battle_work_fifth);
        slot = rd8(battle_work_fifth);
        c = false;
    } while (slot < PAGE);

    wr16(battle_work_fifth, 3 * 4);
    do {
        at = rd16(battle_work_fifth);
        if (rd16(shown_points + at) >= MOST_DAMAGE) {
            wr16(shown_points + at, MOST_DAMAGE);
        }
        inc8(battle_work_fifth);
        inc8(battle_work_fifth);
        inc8(battle_work_fifth);
        inc8(battle_work_fifth);
        slot = rd8(battle_work_fifth);
    } while (slot < PAGE);
    r.a = slot;
    return r;
}

/*
 * @routine C1:EBF8 BattleEnterResult
 * WHAT IT DOES: Enters what a fighter loses or gains in the battle's own list.
 * HOW: 4 bytes for each fighter, 44 for each part of the action. A gain is a negative loss. The flags
 * share the fourth byte of the entry; the word before them is the points.
 * WAITS: no.
 * Entry: Y the fighter, points and flags in their places; the carry goes through the product. Exit: A
 * only its high byte, Y the place in the list.
 */
struct r_a16_y16 BattleEnterResult(u8 y, bool c)
{
    struct r_a16_y16 r;
    u8 place;
    u8 flags = rd8(points_kind);

    wr8(result_flags_entered, flags);
    if (flags & HEALS) {
        wr16(points_in_hand, (u16)-rd16(points_in_hand));
    }
    (void)multiply(rd8(attack_step_number), PAGE, c);
    place = (u8)((u8)(y << 2) + rd8(battle_product_or_quotient));
    wr16(fighter_point_changes + place, rd16(points_in_hand));
    wr8(fighter_point_changes + 3 + place, rd8(result_flags_entered));
    r.a = 0;
    r.y = place;
    return r;
}

/*
 * @routine C1:EC39 BattleDropMisses
 * WHAT IT DOES: Takes out of the battle's list all points of a fighter for whom any part of the action
 * was without effect.
 * HOW: The three parts of the list are looked at side by side. An enemy is also no longer marked as
 * struck down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleDropMisses(void)
{
    u16 fighter = 0;
    u16 at;

    for (at = 0; at < PAGE; at += 4, fighter++) {
        if ((rd8(fighter_point_changes + 3 + at) & WITHOUT_EFFECT)
            || (rd8(fighter_point_changes + 47 + at) & WITHOUT_EFFECT)
            || (rd8(fighter_point_changes + 91 + at) & WITHOUT_EFFECT)) {
            wr8(fighter_point_changes + at, 0);
            wr8(fighter_point_changes + 1 + at, 0);
            wr8(fighter_point_changes + 44 + at, 0);
            wr8(fighter_point_changes + 45 + at, 0);
            wr8(fighter_point_changes + 88 + at, 0);
            wr8(fighter_point_changes + 89 + at, 0);
            if (fighter >= 3) {
                wr8(any_enemy_falls, 0);
                wr8(enemy_falls_by_fighter + fighter, 0);
                wr8(enemy_gone_by_fighter + fighter, 0);
            }
        }
    }
}

/* Takes one part of the list off a fighter's points if it is meant for them. */
static void take_part(u32 flags, u32 loss, u32 points, bool of_magic)
{
    bool magic = (rd16(flags) & (OF_MAGIC_POINTS << 8)) != 0;
    if (magic == of_magic) {
        u16 left = rd16(points);
        wr16(points, (u16)(left - rd16(loss)));
    }
}

/* A fighter falls: the marks for it, and for an enemy what he leaves behind. */
static void fighter_falls(u16 record, u16 at)
{
    if (!(rd8(fighter_down_state + record) & 0x80)) {
        u8 fighter = LO(at) >> 2;
        if (rd8(who_stands + fighter) != 0xFF) {
            if (at >= 3 * 4) {
                wr8(battle_work_table, fighter);
                BattleCollectSpoils();
            }
            wr8(fighter_down_state + record, rd8(fighter_down_state + record) | 0x80);
        }
    }
    wr16(fighter_hp + record, 0);
}

/*
 * @routine C1:EC7F BattleEnterPoints
 * WHAT IT DOES: Takes the losses and gains of an action off the fighters' hit points and magic points.
 * HOW: For each of the 11 fighters the three parts of the list are gone through, first those for hit
 * points, then those for magic points; if the first part is for magic points, the hit points are left
 * alone. The points stay between 0 and the most he can have. A fighter without hit points is marked as
 * fallen, an enemy's experience and what he leaves are collected, and his magic points are not looked at.
 * The list is empty afterwards.
 * WAITS: no.
 * Entry: the battle's list. Exit: A only its high byte; the carry.
 */
struct r_a16_c BattleEnterPoints(void)
{
    u16 record;
    u16 at = 0;
    u16 points;

    BattleDropMisses();
    for (record = 0; record < ALL_FIGHTERS; record += FIGHTER_RECORD, at += 4) {
        if (!(rd8(fighter_point_changes + 3 + at) & OF_MAGIC_POINTS)) {
            take_part(fighter_point_changes + 2 + at, fighter_point_changes + at, fighter_hp + record, false);
            take_part(fighter_point_changes + 46 + at, fighter_point_changes + 44 + at, fighter_hp + record,
                false);
            take_part(fighter_point_changes + 90 + at, fighter_point_changes + 88 + at, fighter_hp + record,
                false);
            points = rd16(fighter_hp + record);
            if ((points & 0x8000) || points == 0) {
                fighter_falls(record, at);
                continue;
            }
            if (points >= rd16(fighter_max_hp + record)) {
                points = rd16(fighter_max_hp + record);
            }
            wr16(fighter_hp + record, points);
        }
        take_part(fighter_point_changes + 2 + at, fighter_point_changes + at, fighter_mp + record, true);
        take_part(fighter_point_changes + 46 + at, fighter_point_changes + 44 + at, fighter_mp + record,
            true);
        take_part(fighter_point_changes + 90 + at, fighter_point_changes + 88 + at, fighter_mp + record,
            true);
        points = rd16(fighter_mp + record);
        if (points & 0x8000) {
            points = 0;
        } else if (points >= rd16(fighter_most_magic_points + record)) {
            points = rd16(fighter_most_magic_points + record);
        }
        wr16(fighter_mp + record, points);
    }
    return BattleClearResults();
}
