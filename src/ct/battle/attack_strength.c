/* How hard a blow is before the target's side is looked at: the strength from the attacker's figures, and the
   target's defence. */
#include "ct.h"

/* What a random extra hands on: Y, and the carry the next sum starts with. */
struct handed_on {
    u16 y;
    bool c;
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

/* The attack's own power times the attacker's strength at $30, over a divisor. */
static bool attack_power_times_strength(u16 divisor, bool carry)
{
    carry = multiply(rd8(attack_step + 9), 1, carry);
    wr16(battle_factor_or_dividend, rd16(battle_product_or_quotient));
    wr16(battle_factor_or_divisor, rd16(battle_kept_number));
    carry = BattleMultiply(carry).c;
    return divide(rd16(battle_product_or_quotient), divisor, carry);
}

/* A random extra below `most`, kept to be added to the damage at the end. */
static struct handed_on random_extra(u8 most, u8 y)
{
    struct r_a16_x16_y16_c r = BattleRandomBetween(most, 0);
    struct handed_on h;

    wr8(random_spread, LO(r.a));
    h.y = W(HI(r.y), y);
    h.c = r.c;
    return h;
}

/* The random extra of most kinds: below about a third of the figure and 1. */
static struct handed_on random_extra_from(u8 figure)
{
    u8 y = BattleThreeTenthsOf(figure);
    return random_extra((u8)(rd8(battle_kept_number) + 1), y);
}

/* One of the attacker's figures. */
static u8 attacker_figure(u32 field)
{
    u16 attacker = rd16(attacker_record);
    return rd8(field + attacker);
}

/* A figure and the weapon's power, each with a factor, added up at $30. */
static bool figure_and_weapon(u32 figure, u16 figure_factor, u16 weapon_factor, bool carry)
{
    u16 sum;

    carry = multiply(attacker_figure(figure), figure_factor, carry);
    wr16(battle_work_third, rd16(battle_product_or_quotient));
    carry = multiply(attacker_figure(fighter_weapon_power), weapon_factor, carry);
    sum = rd16(battle_product_or_quotient);
    carry = false;
    sum = add16(sum, rd16(battle_work_third), &carry);
    wr16(battle_kept_number, sum);
    return carry;
}

/* Kind 1: a blow with a weapon that wants strength. */
static struct handed_on by_strength(u8 y)
{
    struct r_a16_y8_c woken = BattleWakeTarget(y, true);
    struct handed_on h;
    bool carry = figure_and_weapon(fighter_strength, 12, 5, woken.c);

    carry = attack_power_times_strength(18, carry);
    wr16(battle_kept_number, rd16(battle_product_or_quotient));
    (void)divide(attacker_figure(fighter_strength), 3, carry);
    h = random_extra((u8)(rd8(battle_product_or_quotient) + 1), woken.y);
    wr16(battle_product_or_quotient, rd16(battle_kept_number));
    return h;
}

/* Kind 2: a shot, which wants accuracy. */
static struct handed_on by_accuracy(u8 y)
{
    struct r_a16_y8_c woken = BattleWakeTarget(y, true);
    bool carry = figure_and_weapon(fighter_accuracy, 8, 8, woken.c);

    (void)attack_power_times_strength(18, carry);
    return random_extra_from(attacker_figure(fighter_accuracy));
}

/* Kind 3: magic, from level and magic power. It wakes nobody. */
static struct handed_on by_magic(void)
{
    u16 sum;
    bool carry = multiply(attacker_figure(fighter_level), 12, true);

    wr16(battle_work_third, rd16(battle_product_or_quotient));
    (void)multiply(attacker_figure(fighter_magic_power), 12, carry);
    sum = rd16(battle_product_or_quotient);
    carry = false;
    sum = add16(sum, rd16(battle_work_third), &carry);
    wr16(battle_work_third, sum);
    carry = multiply(1, rd8(attack_step + 9), carry);
    wr16(battle_factor_or_dividend, rd16(battle_product_or_quotient));
    wr16(battle_factor_or_divisor, rd16(battle_work_third));
    carry = BattleMultiply(carry).c;
    (void)divide(rd16(battle_product_or_quotient), 15, carry);
    return random_extra_from(attacker_figure(fighter_magic_power));
}

/* Kind 4: an enemy's blow, from its one figure for attacks. */
static struct handed_on by_enemy_attack(u8 y)
{
    bool carry = BattleWakeTarget(y, true).c;

    carry = multiply(attacker_figure(fighter_attack), 2, carry);
    wr16(battle_work_third, rd16(battle_product_or_quotient));
    carry = multiply(rd8(attack_step + 9), 1, carry);
    wr16(battle_factor_or_dividend, rd16(battle_product_or_quotient));
    wr16(battle_factor_or_divisor, rd16(battle_work_third));
    carry = BattleMultiply(carry).c;
    (void)divide(rd16(battle_product_or_quotient), 18, carry);
    y = BattleFifthOf(attacker_figure(fighter_attack));
    return random_extra((u8)(rd8(battle_kept_number) + 2), y);
}

/* Kind 5: bare fists, from strength and the square of the level. */
static struct handed_on by_fists(u8 y)
{
    struct r_a16_y8_c woken = BattleWakeTarget(y, true);
    struct handed_on h;
    u16 sum;
    u8 level;
    bool carry = multiply(attacker_figure(fighter_strength), 16, woken.c);

    wr16(battle_work_third, rd16(battle_product_or_quotient));
    level = attacker_figure(fighter_level);
    carry = multiply(level, level, carry);
    (void)divide(rd16(battle_product_or_quotient), 5, carry);
    sum = rd16(battle_product_or_quotient);
    carry = false;
    sum = add16(sum, rd16(battle_work_third), &carry);
    wr16(battle_kept_number, sum);
    carry = attack_power_times_strength(20, carry);
    wr16(battle_kept_number, rd16(battle_product_or_quotient));
    (void)divide(attacker_figure(fighter_level), 3, carry);
    h = random_extra((u8)(rd8(battle_product_or_quotient) + 1), woken.y);
    wr16(battle_product_or_quotient, rd16(battle_kept_number));
    return h;
}

/* Kind 6: the more hit points the attacker has lost, the harder. */
static struct handed_on by_lost_points(u8 y)
{
    struct r_a16_y8_c woken = BattleWakeTarget(y, true);
    u16 attacker;
    u16 lost;
    bool carry = multiply(W(HI(woken.a), attacker_figure(fighter_stamina)), 1, woken.c);

    wr16(battle_factor_or_dividend, rd16(battle_product_or_quotient));
    wr16(battle_factor_or_divisor, rd8(attack_step + 9));
    (void)BattleMultiply(carry);
    wr16(battle_factor_or_divisor, rd16(battle_product_or_quotient));
    attacker = rd16(attacker_record);
    lost = rd16(fighter_max_hp + attacker);
    carry = true;
    lost = sub16(lost, rd16(fighter_hp + attacker), &carry);
    wr16(battle_factor_or_dividend, lost);
    wr16(battle_work_third, lost);
    carry = BattleMultiply(carry).c;
    (void)divide(rd16(battle_product_or_quotient), 140, carry);
    y = LO(BattleTenthOfWord(rd16(battle_work_third)).y);
    return random_extra((u8)(rd8(battle_kept_number) + 1), y);
}

/* The common end of the kinds that take twice the attacker's strength. */
static struct handed_on finish_by_strength(bool carry)
{
    (void)attack_power_times_strength(18, carry);
    return random_extra_from(attacker_figure(fighter_strength));
}

/* Kind 7: twice the strength and a word read at the weapon's place of another record. */
static struct handed_on by_doubled_strength(u8 y)
{
    u16 strength;
    u16 other;
    bool carry = false;

    (void)BattleWakeTarget(y, true);
    strength = (u16)(attacker_figure(fighter_strength) << 1);
    other = rd16(other_record);
    strength = add16(strength, rd16(fighter_weapon_power + other), &carry);
    wr16(battle_kept_number, strength);
    return finish_by_strength(carry);
}

/* Every other kind but 8: the attacker's resistance to his own element stands in for an index. */
static struct handed_on by_own_element(u8 y, u8 kind)
{
    u16 attacker;
    u16 elements;
    u16 at;

    (void)BattleWakeTarget(y, kind >= 8);
    (void)attacker_figure(fighter_strength);
    attacker = rd16(attacker_record);
    elements = rd16(fighter_element + attacker);
    if (elements & 0x80) {
        at = rd16(fighter_element_figures + attacker);
    } else if (elements & 0x40) {
        at = rd16(fighter_element_figures + 1 + attacker);
    } else if (elements & 0x20) {
        at = rd16(fighter_element_figures + 2 + attacker);
    } else {
        at = rd16(fighter_element_figures + 3 + attacker);
    }
    at = (u16)(at + rd16(other_record));
    wr16(battle_kept_number, at);
    wr8(battle_kept_number, rd8(fighter_weapon_power + at));
    return finish_by_strength(false);
}

/* Kind 9 as it was meant: twice the strength and the weapon's power. */
static struct handed_on by_strength_and_weapon(u8 y)
{
    u8 high = HI(BattleWakeTarget(y, true).a);
    u16 strength = (u16)(W(high, attacker_figure(fighter_strength)) << 1);
    u16 attacker = rd16(attacker_record);
    bool carry = false;

    strength = add16(strength, rd16(fighter_weapon_power + attacker), &carry);
    wr16(battle_kept_number, strength);
    return finish_by_strength(carry);
}

/* Kind 10 as it was meant: a field the attack names, half as much again, and magic power. */
static struct handed_on by_named_field(void)
{
    u8 field = rd8(attack_step + 6);
    u16 at = (u16)(field + rd16(attacker_record));
    u8 figure = rd8(fighter_record + at);
    u16 sum;
    bool carry = false;

    wr8(battle_work_third, figure);
    wr8(battle_kept_number, (u8)((figure >> 1) + rd8(battle_work_third)));
    sum = attacker_figure(fighter_magic_power);
    sum = add16(sum, rd16(battle_kept_number), &carry);
    wr16(battle_kept_number, sum);
    (void)attack_power_times_strength(15, carry);
    return random_extra_from(rd8(battle_work_third));
}

/* The states of a fighter that change how hard he hits: the row that lasts for a time and the one from what
   he wears. */
static u8 power_states(u16 attacker)
{
    u8 states = rd8(fighter_barrier_states + attacker);
    return states | rd8(fighter_gear_barriers + attacker);
}

/* The damage times one number over another, times first. */
static bool scale_damage(u16 times, u16 over, bool carry)
{
    carry = multiply(rd16(battle_product_or_quotient), times, carry);
    return divide(rd16(battle_product_or_quotient), over, carry);
}

/* The damage over one number times another, over first. */
static bool scale_damage_coarsely(u16 over, u16 times, bool carry)
{
    carry = divide(rd16(battle_product_or_quotient), over, carry);
    return multiply(rd16(battle_product_or_quotient), times, carry);
}

/*
 * @routine C1:E0F5 BattleAttackStrength
 * WHAT IT DOES: Works out how hard an attack is from the attacker's figures, before the target's defence.
 * HOW: The attack says which kind it is. Kind 1 is strength and weapon, 2 accuracy and weapon, 3 level
 * and magic, 4 an enemy's attack figure, 5 strength and the square of the level, 6 the hit points the
 * attacker has lost, 7 twice the strength. Each is multiplied by the attack's own power and divided, and
 * each sets a random extra. All but magic wake the target. A berserk attacker hits half as hard
 * again and nothing else counts; otherwise the two states that raise power give a half or a quarter more,
 * poison and slowness take a fifth each, and a confused attacker is down to a quarter.
 * The tests for kinds 8, 9 and 10 are the wrong way round: only 8 gets to the code for 9 and 10, so that
 * code never runs, 8 leaves the product of the last sum in place, and all other numbers are worked out from
 * the attacker's own element as if that were an index, which cannot have been meant.
 * WAITS: no.
 * Entry: the kind in the first number; attacker, target and attack in place; Y goes through. Exit: the
 * strength in the first number, Y as the steps left it.
 */
u16 BattleAttackStrength(u16 y)
{
    struct handed_on h = { y, false };
    u16 attacker;
    u8 kind = rd8(attack_number_1);

    if (kind == 1) {
        h = by_strength(LO(y));
    } else if (kind == 2) {
        h = by_accuracy(LO(y));
    } else if (kind == 3) {
        h = by_magic();
    } else if (kind == 4) {
        h = by_enemy_attack(LO(y));
    } else if (kind == 5) {
        h = by_fists(LO(y));
    } else if (kind == 6) {
        h = by_lost_points(LO(y));
    } else if (kind == 7) {
        h = by_doubled_strength(LO(y));
    } else if (kind != 8) {
        h = by_own_element(LO(y), kind);
    } else if (kind == 9) {
        h = by_strength_and_weapon(LO(y));
    } else if (kind == 10) {
        h = by_named_field();
    }

    attacker = rd16(attacker_record);
    if (power_states(attacker) & 0x80) {
        u16 damage = rd16(battle_product_or_quotient) >> 1;
        damage = (u16)(damage + rd16(battle_product_or_quotient));
        wr16(battle_product_or_quotient, damage);
    } else {
        bool carry = h.c;
        if (power_states(attacker) & 0x08) {
            carry = scale_damage_coarsely(2, 3, carry);
        } else if (power_states(attacker) & 0x02) {
            carry = scale_damage_coarsely(4, 5, carry);
        }
        if (attacker_figure(fighter_ailments) & 0x40) {
            carry = scale_damage(8, 10, carry);
        }
        if (attacker_figure(fighter_ailments) & 0x20) {
            carry = scale_damage(8, 10, carry);
        }
        if (attacker_figure(fighter_ailments) & 0x04) {
            (void)divide(rd16(battle_product_or_quotient), 4, carry);
        }
    }
    wr16(attack_number_1, rd16(battle_product_or_quotient));
    wr16(battle_work_third, 0);
    return h.y;
}

/*
 * @routine C1:E63B BattleWakeTarget
 * WHAT IT DOES: Ends the target's sleep and confusion when he is struck.
 * HOW: Only if he has one of the two. His turn's clock then starts again from its full length.
 * WAITS: no.
 * Entry: the target chosen; Y and the carry go through. Exit: A only its high byte, Y, the carry.
 */
struct r_a16_y8_c BattleWakeTarget(u8 y, bool c)
{
    struct r_a16_y8_c r = { 0, y, c };
    u16 target = rd16(target_record);
    u8 states = rd8(fighter_ailments + target);

    if (states & 0x06) {
        u8 who;
        wr8(fighter_ailments + target, states & 0xF9);
        who = rd8(struck_fighter);
        wr8(turn_clock_marks + who, 1);
        wr8(turn_waits + who, rd8(usual_turn_waits + who));
        return BattleSpeedStatesOnWait(who);
    }
    r.a = states;
    return r;
}

/* The defence, a byte, times one number over 20. */
static bool scale_defence(u16 times, bool carry)
{
    carry = multiply(rd8(attack_number_2), times, carry);
    carry = divide(rd16(battle_product_or_quotient), 20, carry);
    wr16(attack_number_2, rd16(battle_product_or_quotient));
    return carry;
}

/*
 * @routine C1:E65F BattleTargetDefence
 * WHAT IT DOES: Fetches the target's defence for this attack and lowers it for the states he is in.
 * HOW: The attack's second number names the field: the one against blows as it is, the one against magic
 * taken two and a half times. Asleep or stopped he keeps 16 twentieths; otherwise poison, then blindness
 * or confusion, then slowness leave 18 twentieths each. The attack may take a number of quarters of it.
 * Never more than 255.
 * WAITS: no.
 * Entry: the field in the second number, the target chosen. Exit: the defence in the second number.
 */
void BattleTargetDefence(void)
{
    u8 field = rd8(attack_number_2);
    u16 target;
    u16 at;
    u8 quarters;
    bool carry;

    if (field == 0x3E) {
        carry = false;
        at = rd16(attack_number_2);
        at = add16(at, rd16(target_record), &carry);
        wr8(attack_number_2, rd8(fighter_record + at));
    } else {
        carry = field >= 0x3C;
        if (field == 0x3C) {
            carry = false;
            at = rd16(attack_number_2);
            at = add16(at, rd16(target_record), &carry);
            wr16(battle_factor_or_dividend, 0);
            wr16(battle_factor_or_divisor, 0);
            wr8(battle_factor_or_dividend, rd8(fighter_record + at));
            wr16(battle_factor_or_divisor, 5);
            carry = BattleMultiply(carry).c;
            carry = divide(rd16(battle_product_or_quotient), 2, carry);
            wr16(attack_number_2, rd16(battle_product_or_quotient));
        }
    }

    target = rd16(target_record);
    wr8(battle_work_table, rd8(fighter_ailments + target));
    if (rd8(battle_work_table) & 0x82) {
        carry = scale_defence(16, carry);
    } else {
        if (rd8(battle_work_table) & 0x40) {
            carry = scale_defence(18, carry);
        }
        if (rd8(battle_work_table) & 0x05) {
            carry = scale_defence(18, carry);
        }
        if (rd8(battle_work_table) & 0x20) {
            carry = scale_defence(18, carry);
        }
    }

    quarters = rd8(attack_switches_more) & 0x03;
    if (quarters != 0) {
        wr8(battle_factor_or_divisor, quarters);
        wr8(battle_factor_or_dividend, rd8(attack_number_2));
        (void)BattleMultiply(carry);
        wr16(attack_number_2, rd16(battle_product_or_quotient) >> 2);
    }
    if (rd16(attack_number_2) >= 0xFF) {
        wr16(attack_number_2, 0xFF);
    }
}
