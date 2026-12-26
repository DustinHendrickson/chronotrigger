/* The effects an attack or a weapon adds to its damage: each has a number, and a record of three bytes with
   that number and two values. */
#include "ct.h"

enum {
    MOST_DAMAGE = 9999,
    HARD_TO_FELL = 0x80       /* a fighter whom the effects that kill or halve do not touch */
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

/* The damage becomes the last product or quotient. */
static void damage_is_result(void)
{
    wr16(points_in_hand, rd16(battle_product_or_quotient));
}

/* A random number below 100. */
static struct r_a16_x16_y16_c random_percent(void)
{
    return BattleRandomBetween(100, 0);
}

/*
 * @routine C1:EA6F BattleAddedEffects
 * WHAT IT DOES: Lets the attack's added effect act on the damage, and then the one of the attacker's
 * weapon if the attack uses it.
 * HOW: The number of the attack's effect is put aside while the weapon's is in its place. The weapon's
 * effect only acts if its mark says that it is one for attacks.
 * WAITS: no.
 * Entry: the effect's number, attacker, target and damage in their places; Y and the carry go through.
 * Exit: Y's low byte, the carry.
 */
struct r_y8_c BattleAddedEffects(u16 y, bool c)
{
    struct r_y16_c r = { y, c };
    struct r_y8_c out;

    wr8(effect_number_kept, rd8(step_effect));
    if (rd8(step_effect) != 0) {
        r = BattleRunEffect(r.y, r.c);
    }
    if (rd8(attack_switches_more) & 0x80) {
        BattleFetchGearEffect();
        wr8(step_effect, rd8(added_effect_kept));
        if (rd8(added_effect_value_2) & 0x01) {
            r = BattleRunEffect(r.y, r.c);
        }
    }
    wr8(step_effect, rd8(effect_number_kept));
    out.y = LO(r.y);
    out.c = r.c;
    return out;
}

/*
 * @routine C1:EA9C BattleEffectsUnusedReturn
 * WHAT IT DOES: Nothing. Nothing is known to call it.
 * HOW: It only returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleEffectsUnusedReturn(void)
{
}

/*
 * @routine C1:EB0E BattleFetchAttackFlags
 * WHAT IT DOES: Takes the two bytes of flags out of the record of the attack in hand.
 * HOW: Two copies.
 * WAITS: no.
 * Entry: the attack's record in place. Exit: A only its high byte.
 */
u16 BattleFetchAttackFlags(void)
{
    u8 flags;

    wr8(attack_flags, rd8(attack_step + 7));
    flags = rd8(attack_step + 8);
    wr8(attack_switches_more, flags);
    return flags;
}

/*
 * @routine C1:EB1C BattleRunEffect
 * WHAT IT DOES: Runs one added effect.
 * HOW: Its record of three bytes gives the kind and two values; the kind picks the routine.
 * WAITS: no.
 * Entry: the effect's number in its place; Y and the carry go through. Exit: Y and the carry as the
 * effect's routine left them.
 */
struct r_y16_c BattleRunEffect(u16 y, bool c)
{
    u16 record;
    u8 kind;
    u8 index;

    wr16(battle_factor_or_divisor, 3);
    wr16(battle_factor_or_dividend, rd8(step_effect));
    (void)BattleMultiply(c);
    record = rd16(battle_product_or_quotient);
    wr8(added_effect_value_1, rd8(added_effect_records + 1 + record));
    record = rd16(battle_product_or_quotient);
    wr8(added_effect_value_2, rd8(added_effect_records + 2 + record));
    record = rd16(battle_product_or_quotient);
    kind = rd8(added_effect_records + record);
    wr8(added_effect_kept, kind);
    index = (u8)(kind << 1);
    return BattleAddedEffect(index, index, y, (kind & 0x80) != 0);
}

/*
 * @routine C1:EB49 BattleGiveBackByMagicPower
 * WHAT IT DOES: Gives the target hit points by the attacker's magic power and takes a guard away. Nothing
 * is known to reach it.
 * HOW: A strength of 5 for the routine that gives points back. The guard is always taken from the first
 * party member: the target's place is fetched and then not used.
 * WAITS: no.
 * Entry: attacker and target chosen. Exit: nothing.
 */
void BattleGiveBackByMagicPower(void)
{
    u16 attacker = rd16(attacker_record);

    wr8(attack_number_1, rd8(fighter_magic_power + attacker));
    wr8(attack_number_2, 5);
    wr8(attack_number_3, 0x80);
    BattleGiveBackPoints();
    (void)rd16(target_record);
    wr8(fighter_guards_fallen, rd8(fighter_guards_fallen) & 0x7F);
}

/*
 * @routine C1:ED89 BattleEffectCritical
 * WHAT IT DOES: Makes a blow a critical one by chance.
 * HOW: A random number below 100 against the attacker's chance. When it comes the damage is multiplied by
 * the second value, and the attack is marked as critical.
 * WAITS: no.
 * Entry: attacker chosen, the damage and the values in place. Exit: Y only its high byte, the carry.
 */
struct r_y16_c BattleEffectCritical(void)
{
    struct r_a16_y16 random;
    struct r_y16_c r;
    u16 attacker = rd16(attacker_record);
    u8 chance;

    wr8(added_effect_value_1, rd8(fighter_critical_chance + attacker));
    random = BattleRandomBetweenAside(100, 0);
    r.y = random.y;
    chance = rd8(added_effect_value_1);
    r.c = LO(random.a) >= chance;
    if (LO(random.a) <= chance) {
        u16 damage = rd16(points_in_hand);
        r.c = multiply(damage, W(HI(random.a), rd8(added_effect_value_2)), r.c);
        damage_is_result();
        wr8(action_look_mark, rd8(action_look_mark) | 0x80);
    }
    return r;
}

/*
 * @routine C1:EDB9 BattleEffectNone
 * WHAT IT DOES: Nothing: an effect that adds nothing.
 * HOW: It only returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleEffectNone(void)
{
}

/*
 * @routine C1:EDBA BattleEffectScale
 * WHAT IT DOES: Multiplies the damage by the first value and divides it by the second.
 * HOW: The product is cut to 16 bits in between.
 * WAITS: no.
 * Entry: the damage and the values in place; the carry goes through. Exit: the carry.
 */
bool BattleEffectScale(bool c)
{
    u16 damage = rd16(points_in_hand);

    c = multiply(damage, rd8(added_effect_value_1), c);
    damage = rd16(battle_product_or_quotient);
    c = divide(damage, rd8(added_effect_value_2), c);
    damage_is_result();
    return c;
}

/*
 * @routine C1:EDDA BattleEffectAgainstKind
 * WHAT IT DOES: Makes the damage stronger against enemies of a kind.
 * HOW: If the target's kind has one of the bits of the first value, the damage is multiplied by the second
 * value and halved.
 * WAITS: no.
 * Entry: target chosen, damage and values in place; A only its high byte; the carry goes through. Exit:
 * the carry.
 */
bool BattleEffectAgainstKind(u16 a, bool c)
{
    u16 target = rd16(target_record);
    u8 kind = rd8(fighter_enemy_kind + target);

    kind &= rd8(added_effect_value_1);
    if (kind != 0) {
        u16 damage = rd16(points_in_hand);
        (void)multiply(damage, W(HI(a), rd8(added_effect_value_2)), c);
        damage = rd16(battle_product_or_quotient);
        c = (damage & 1) != 0;
        wr16(points_in_hand, damage >> 1);
    }
    return c;
}

/*
 * @routine C1:EDFD BattleEffectForTheFallen
 * WHAT IT DOES: Multiplies the damage by one more than the number of party members missing or fallen.
 * HOW: Counts the empty places among the three of the party.
 * WAITS: no.
 * Entry: the damage in place. Exit: the carry.
 */
bool BattleEffectForTheFallen(void)
{
    u16 i;
    u16 times;
    bool carry;

    wr8(fallen_partners, 0);
    for (i = 0; i < 3; i++) {
        if (rd8(who_stands + i) == 0xFF) {
            inc8(fallen_partners);
        }
    }
    times = (u8)(rd8(fallen_partners) + 1);
    carry = multiply(times, rd16(points_in_hand), true);
    damage_is_result();
    return carry;
}

/*
 * @routine C1:EE27 BattleEffectByClock
 * WHAT IT DOES: Makes the damage anything from a small part to three times itself, by the last figure of a
 * number that runs all the time.
 * HOW: The figure, from 0 to 9: at 0 the damage is about a tenth of itself, at 1 and 2 half, at 3 and 4
 * unchanged, at 5 and 6 raised, at 7 and 8 double, at 9 treble. For 5 and 6 one half as much again must
 * have been meant, but half of another word is added.
 * WAITS: no.
 * Entry: the damage in place; A, Y and the carry go through. Exit: Y and the carry.
 */
struct r_y16_c BattleEffectByClock(u16 a, u16 y, bool c)
{
    struct r_y16_c r;
    u16 damage;
    u8 figure;

    MenuReadPadEntry(LO(y));
    (void)divide(W(HI(a), rd8(play_time_digit)), 10, c);
    r.y = y;
    figure = rd8(battle_division_rest);
    if (figure == 0) {
        r = BattleTenthOfWord(rd16(points_in_hand));
        wr16(points_in_hand, rd16(battle_kept_number));
    } else if (figure < 3) {
        damage = rd16(points_in_hand);
        r.c = (damage & 1) != 0;
        wr16(points_in_hand, damage >> 1);
    } else if (figure < 5) {
        r.c = false;
    } else if (figure < 7) {
        damage = rd16(battle_work_first) >> 1;
        r.c = false;
        damage = add16(damage, rd16(points_in_hand), &r.c);
        wr16(points_in_hand, damage);
    } else if (figure < 9) {
        damage = rd16(points_in_hand);
        r.c = (damage & 0x8000) != 0;
        wr16(points_in_hand, (u16)(damage << 1));
    } else {
        damage = (u16)(rd16(points_in_hand) << 1);
        r.c = false;
        damage = add16(damage, rd16(points_in_hand), &r.c);
        wr16(points_in_hand, damage);
    }
    return r;
}

/*
 * @routine C1:EE9F BattleEffectRandomState
 * WHAT IT DOES: Gives the target one of four states, picked at random.
 * HOW: A random number up to 100: below 40 confusion, below 65 the state of bit 7, below 90 sleep, below 100
 * poison. At 100 itself no state was picked, and the bits given are the number: poison, slowness and
 * confusion at once.
 * WAITS: no.
 * Entry: target chosen; Y's low byte goes through. Exit: Y and the carry.
 */
struct r_y16_c BattleEffectRandomState(u8 y)
{
    u16 random_y;
    u8 random;
    u8 state;

    wr8(attack_number_3, 100);
    random_y = BattleRandomUpTo();
    wr8(attack_number_1, 1);
    random = rd8(attack_number_3);
    if (random < 40) {
        state = 0x04;
    } else if (random < 65) {
        state = 0x80;
    } else if (random < 90) {
        state = 0x02;
    } else if (random < 100) {
        state = 0x40;
    } else {
        state = random;
    }
    wr8(attack_number_2, state);
    return BattleGiveState(W(HI(random_y), y));
}

/* Gives the state in the second value, from the second row of states. */
static struct r_y16_c give_second_value(u16 y)
{
    wr8(attack_number_1, 1);
    wr8(attack_number_2, rd8(added_effect_value_2));
    return BattleGiveState(y);
}

/*
 * @routine C1:EED0 BattleEffectStateForKind
 * WHAT IT DOES: Gives enemies of a kind a state, by chance.
 * HOW: A random number below 100 must be at most 80, and the target's kind must have one of the bits of the
 * first value. The second value is the state.
 * WAITS: no.
 * Entry: target chosen, the values in place; Y's low byte goes through. Exit: Y and the carry.
 */
struct r_y16_c BattleEffectStateForKind(u8 y)
{
    struct r_a16_x16_y16_c random;
    struct r_y16_c r;

    wr16(attack_number_1, 0);
    wr16(attack_number_2, 0);
    random = random_percent();
    r.y = W(HI(random.y), y);
    r.c = LO(random.a) >= 80;
    if (LO(random.a) <= 80) {
        u16 target = rd16(target_record);
        u8 kind = rd8(fighter_enemy_kind + target);
        kind &= rd8(added_effect_value_1);
        if (kind != 0) {
            return give_second_value(r.y);
        }
    }
    return r;
}

/*
 * @routine C1:EEF7 BattleEffectState
 * WHAT IT DOES: Gives the target a state, by chance.
 * HOW: The first value is the chance in hundredths, the second the state.
 * WAITS: no.
 * Entry: target chosen, the values in place; Y's low byte goes through. Exit: Y and the carry.
 */
struct r_y16_c BattleEffectState(u8 y)
{
    struct r_a16_x16_y16_c random;
    struct r_y16_c r;
    u8 chance;

    wr16(attack_number_1, 0);
    wr16(attack_number_2, 0);
    random = random_percent();
    r.y = W(HI(random.y), y);
    chance = rd8(added_effect_value_1);
    r.c = LO(random.a) >= chance;
    if (LO(random.a) <= chance) {
        return give_second_value(r.y);
    }
    return r;
}

/*
 * @routine C1:EF14 BattleEffectAllButOne
 * WHAT IT DOES: Leaves the target one hit point, by chance.
 * HOW: The first value is the chance in hundredths. The damage becomes one less than the hit points he
 * has, and a mark says that the barriers must not weaken it.
 * WAITS: no.
 * Entry: target chosen, the value in place. Exit: Y only its high byte, the carry.
 */
struct r_y16_c BattleEffectAllButOne(void)
{
    struct r_a16_x16_y16_c random = random_percent();
    struct r_y16_c r;
    u8 chance = rd8(added_effect_value_1);

    r.y = random.y;
    r.c = LO(random.a) >= chance;
    if (LO(random.a) <= chance) {
        u16 target = rd16(target_record);
        wr16(points_in_hand, (u16)(rd16(fighter_hp + target) - 1));
        wr8(attack_marks, rd8(attack_marks) | 0x01);
    }
    return r;
}

/*
 * @routine C1:EF39 BattleEffectElement
 * WHAT IT DOES: Changes the damage by what the target is to the attack's element.
 * HOW: The attack's highest bit of the four elements picks one of the target's four figures: the damage is
 * multiplied by 4 and divided by the figure, so 4 is the usual, less is weakness and more is resistance.
 * Bit 7 of the figure says that the element does him good; the damage is then turned into a gain later.
 * With bit 6 the figure counts 2 less. An attack without an element is left alone.
 * WAITS: no.
 * Entry: target chosen, the attack's elements and the damage in place; the carry goes through. Exit: the
 * carry.
 */
bool BattleEffectElement(bool c)
{
    u8 elements = rd8(attack_note + 2);
    u8 element;
    u8 figure;
    u16 at;
    u16 damage;

    wr8(battle_product_or_quotient, elements);
    if (elements & 0x80) {
        element = 0;
    } else if (elements & 0x40) {
        element = 1;
    } else if (elements & 0x20) {
        element = 2;
    } else if (elements & 0x10) {
        element = 3;
    } else {
        return c;
    }
    wr8(element_place, element);
    wr8(element_divisor, 4);
    at = rd8(element_place);
    c = false;
    at = add16(at, rd16(target_record), &c);
    figure = rd8(fighter_element_figures + at);
    wr8(element_figure, figure);
    if (figure & 0x80) {
        wr8(attack_marks, rd8(attack_marks) | 0x40);
    }
    wr8(element_figure, rd8(element_figure) & 0x3F);
    if (rd8(fighter_element_figures + at) & 0x40) {
        figure = rd8(element_figure);
        c = figure >= 2;
        wr8(element_figure, (u8)(figure - 2));
    }
    wr16(battle_factor_or_dividend, rd16(points_in_hand));
    wr8(battle_factor_or_divisor, rd8(element_divisor));
    c = BattleMultiply(c).c;
    damage = rd16(battle_product_or_quotient);
    c = divide(damage, rd8(element_figure), c);
    damage_is_result();
    return c;
}

/*
 * @routine C1:EFBC BattleEffectScaleAndElement
 * WHAT IT DOES: Scales the damage by the two values and then by the element.
 * HOW: The two effects one after the other.
 * WAITS: no.
 * Entry: as for the two. Exit: the carry.
 */
bool BattleEffectScaleAndElement(bool c)
{
    c = BattleEffectScale(c);
    return BattleEffectElement(c);
}

/*
 * @routine C1:EFC3 BattleEffectChance
 * WHAT IT DOES: Decides by chance whether something is taken from the target as well.
 * HOW: The first value is the chance in hundredths; the third number of the attack becomes 1 or 0.
 * WAITS: no.
 * Entry: the value in place. Exit: the answer in its place; Y only its high byte, the carry.
 */
struct r_y16_c BattleEffectChance(void)
{
    struct r_a16_x16_y16_c random;
    struct r_y16_c r;

    wr8(attack_number_3, 0);
    random = random_percent();
    r.y = random.y;
    r.c = LO(random.a) >= rd8(added_effect_value_1);
    if (!r.c) {
        inc8(attack_number_3);
    }
    return r;
}

/*
 * @routine C1:F036 BattleEffectRestore
 * WHAT IT DOES: Heals the target wholly, or ends his states, or both.
 * HOW: Bit 7 of the first value: he gains as many hit points as he can have, entered as a gain in both
 * lists. Bit 6: the harmful states end.
 * WAITS: no.
 * Entry: target chosen, the value in place; Y and the carry go through. Exit: Y and the carry.
 */
struct r_y16_c BattleEffectRestore(u16 y, bool c)
{
    struct r_y16_c r = { y, c };
    u16 target;

    if (rd8(added_effect_value_1) & 0x80) {
        struct r_a16_c at;
        u16 slot;
        u8 who;
        target = rd16(target_record);
        wr16(points_in_hand, rd16(fighter_max_hp + target));
        who = rd8(struck_fighter);
        wr8(points_kind, 0x80);
        r.y = BattleEnterResult(who, c).y;
        wr8(shown_page, 0);
        at = BattleTargetSlot();
        r.c = at.c;
        slot = W(HI(at.a), rd8(battle_work_table));
        wr16(shown_points + slot, (u16)-rd16(points_in_hand));
        wr8(shown_points + 2 + slot, 1);
    }
    if (rd8(added_effect_value_1) & 0x40) {
        target = rd16(target_record);
        wr8(fighter_down_state + target, rd8(fighter_down_state + target) & 0xC0);
        clear8(fighter_ailments + target, 0xFF);
        wr8(fighter_third_states + target, rd8(fighter_third_states + target) & 0xC2);
    }
    return r;
}

/*
 * @routine C1:F095 BattleEffectHalveLife
 * WHAT IT DOES: Takes half of the target's hit points, by chance.
 * HOW: The first value is the chance in hundredths. Some fighters are not touched.
 * WAITS: no.
 * Entry: target chosen, the value in place; Y and the carry go through. Exit: Y only its high byte, the
 * carry.
 */
struct r_y16_c BattleEffectHalveLife(u16 y, bool c)
{
    struct r_y16_c r = { y, c };
    u16 target = rd16(target_record);

    if (!(rd8(fighter_kind_bits + target) & HARD_TO_FELL)) {
        struct r_a16_x16_y16_c random = random_percent();
        u8 chance = rd8(added_effect_value_1);
        r.y = random.y;
        r.c = LO(random.a) >= chance;
        if (LO(random.a) <= chance) {
            u16 points;
            target = rd16(target_record);
            points = rd16(fighter_hp + target);
            r.c = (points & 1) != 0;
            wr16(points_in_hand, points >> 1);
        }
    }
    return r;
}

/*
 * @routine C1:F0BD BattleEffectClearBits
 * WHAT IT DOES: Clears bits in a field of the target's record.
 * HOW: The first value is the field, the second the bits. The second value is turned round in its place.
 * WAITS: no.
 * Entry: target chosen, the values in place. Exit: the carry of the field's address.
 */
bool BattleEffectClearBits(void)
{
    u16 at;
    u8 kept;
    bool carry = false;

    wr8(added_effect_value_2, rd8(added_effect_value_2) ^ 0xFF);
    at = rd8(added_effect_value_1);
    at = add16(at, rd16(target_record), &carry);
    kept = rd8(fighter_record + at);
    kept &= rd8(added_effect_value_2);
    wr8(fighter_record + at, kept);
    return carry;
}

/*
 * @routine C1:F0D9 BattleEffectLastFigure
 * WHAT IT DOES: Scales the damage by the last figure of the attacker's hit points.
 * HOW: The rest of his hit points over 10, times the damage, over the second value.
 * WAITS: no.
 * Entry: attacker chosen, damage and value in place; the carry goes through. Exit: the carry.
 */
bool BattleEffectLastFigure(bool c)
{
    u16 attacker = rd16(attacker_record);
    u16 word;

    wr16(battle_factor_or_dividend, rd16(fighter_hp + attacker));
    wr16(battle_factor_or_divisor, 10);
    (void)BattleDivide(c);
    word = rd16(battle_division_rest);
    c = multiply(word, rd16(points_in_hand), c);
    word = rd16(battle_product_or_quotient);
    c = divide(word, rd8(added_effect_value_2), c);
    damage_is_result();
    return c;
}

/*
 * @routine C1:F10D BattleEffectNoHitPoints
 * WHAT IT DOES: Takes all hit points at once: the attacker's own, or the target's.
 * HOW: The second value 0 means the attacker. An enemy who is the target is marked as struck down; the
 * same is done for a party member, whose mark lies just before the enemies'.
 * WAITS: no.
 * Entry: attacker and target chosen, the value in place; Y and the carry go through. Exit: Y and the
 * carry.
 */
struct r_y16_c BattleEffectNoHitPoints(u16 y, bool c)
{
    struct r_y16_c r = { y, c };
    u16 record;

    if (rd8(added_effect_value_2) == 0) {
        record = rd16(attacker_record);
    } else {
        u16 doubled;
        record = rd16(target_record);
        doubled = (u16)(record << 1);
        r.c = (record & 0x8000) != 0;
        r.y = W(LO(doubled), HI(doubled));
        wr8(enemy_falls_by_fighter + r.y, 1);
        wr8(any_enemy_falls, 1);
    }
    wr8(fighter_hp + 1 + record, 0);
    wr8(fighter_hp + record, 0);
    return r;
}

/* Takes the target off the list of those the attack is shown on, because it did nothing to him. */
static void take_target_off(u8 high)
{
    u16 who = W(high, rd8(struck_fighter));
    u16 word = rd16(action_main_target);
    u16 bit;

    word |= rd16(action_all_targets);
    wr16(shown_targets_together, word);
    for (bit = 0x8000; who != 0; who--) {
        bit >>= 1;
    }
    wr16(battle_product_or_quotient, (u16)~bit);
    word = (u16)~bit;
    word &= rd16(action_main_target);
    wr16(action_main_target, word);
    word = rd16(battle_product_or_quotient);
    word &= rd16(action_all_targets);
    wr16(action_all_targets, word);
    wr16(points_in_hand, 0);
}

/*
 * @routine C1:F132 BattleEffectFell
 * WHAT IT DOES: Fells the target at once, by chance.
 * HOW: The first value is the chance in hundredths. When it comes his hit points go to 0. When it does
 * not, or he is a fighter this cannot touch, there is no damage, and he is taken out of the two lists of
 * those the attack is shown on. If the first of the lists is then empty, one target is moved over from the
 * second; if that is empty too, the display is told to show something else.
 * WAITS: no.
 * Entry: target chosen, the value in place; Y goes through. Exit: Y only its high byte, the carry.
 */
struct r_y16_c BattleEffectFell(u16 y)
{
    struct r_y16_c r = { y, true };
    u16 target = rd16(target_record);
    bool felled = false;
    u8 high = 0;

    if (!(rd8(fighter_kind_bits + target) & HARD_TO_FELL)) {
        struct r_a16_x16_y16_c random = random_percent();
        r.y = random.y;
        felled = LO(random.a) <= rd8(added_effect_value_1);
        high = HI(random.a);
    }
    if (felled) {
        target = rd16(target_record);
        wr8(fighter_hp + target, 0);
        wr8(fighter_hp + 1 + target, 0);
    } else {
        take_target_off(high);
    }

    if (rd16(action_main_target) == 0) {
        u16 bit = 0;
        if (rd16(action_all_targets) != 0) {
            for (bit = 0x8000; bit != 0; bit >>= 1) {
                if (bit & rd16(action_all_targets)) {
                    break;
                }
            }
        }
        if (bit != 0) {
            wr16(action_main_target, bit);
            bit ^= rd16(action_all_targets);
            wr16(action_all_targets, bit);
        } else {
            wr8(action_attack_look, rd8(action_attack_look) | 0x40);
        }
    }
    return r;
}

/*
 * @routine C1:F1C7 BattleEffectStrongerCritical
 * WHAT IT DOES: Makes a critical hit stronger still: double, or 9999.
 * HOW: Only if the attack is marked as critical. The second value 1 means 9999.
 * WAITS: no.
 * Entry: the damage and the value in place; the carry goes through. Exit: the carry.
 */
bool BattleEffectStrongerCritical(bool c)
{
    if (rd8(action_look_mark) & 0x80) {
        u8 how = rd8(added_effect_value_2);
        c = how >= 1;
        if (how == 1) {
            wr16(points_in_hand, MOST_DAMAGE);
        } else {
            c = multiply(rd16(points_in_hand), 2, c);
            damage_is_result();
        }
    }
    return c;
}

/*
 * @routine C1:F1EF BattleEffectSetBits
 * WHAT IT DOES: Sets bits in a field of the target's record.
 * HOW: The first value is the field, the second the bits.
 * WAITS: no.
 * Entry: target chosen, the values in place. Exit: the carry of the field's address.
 */
bool BattleEffectSetBits(void)
{
    u16 at = rd8(added_effect_value_1);
    u8 bits;
    bool carry = false;

    at = add16(at, rd16(target_record), &carry);
    bits = rd8(fighter_record + at);
    bits |= rd8(added_effect_value_2);
    wr8(fighter_record + at, bits);
    return carry;
}
