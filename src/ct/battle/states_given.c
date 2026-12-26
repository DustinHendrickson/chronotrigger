/* Giving a target a state (sleep, poison, haste and the like) and starting the countdown that ends it. */
#include "ct.h"

/* Starts one countdown of a fighter: its full length, and the mark that it runs. */
static void start_countdown(u32 length, u32 count, u32 running, u16 who)
{
    wr8(count + who, rd8(length + who));
    wr8(running + who, 1);
}

/* Adds the bits asked for to one row of the target's states. */
static struct r_y16_c add_state(u16 at)
{
    u8 states = rd8(fighter_down_state + at);
    states |= rd8(attack_number_2);
    wr8(fighter_down_state + at, states);
    return BattleStartStateCountdown(states);
}

/*
 * @routine C1:DBAA BattleGiveState
 * WHAT IT DOES: Gives the target the state an attack brings, unless he is guarded against it.
 * HOW: The first number is the row of states, the second the bits in it; row 255 is none. The first
 * three rows have guards, which are asked first; a guard against row 1 is reported to the caller, one
 * against the others only makes nothing happen. In these rows, slowness and haste meet: a target who is
 * now slow and has no lasting haste loses his haste, otherwise he loses the slowness. In row 3, haste
 * ends slowness. Rows 3, 4 and 5 have no guards. The countdown is then started.
 * WAITS: no.
 * Entry: row and bits in the first two numbers, the target chosen; Y goes through. Exit: the first
 * number 0, or bit 7 set at $40 when he was guarded; Y and the carry as the steps left them.
 */
struct r_y16_c BattleGiveState(u16 y)
{
    struct r_y16_c r = { y, true };
    u8 row = rd8(attack_number_1);
    u16 target;
    u16 at;

    if (row == 0xFF) {
        return r;
    }
    r.c = row >= 5;
    if (row <= 2) {
        u8 guards;
        at = rd16(attack_number_1);
        at = (u16)(at + rd16(target_record));
        guards = rd8(fighter_guards_fallen + at);
        if (guards & rd8(attack_number_2)) {
            row = rd8(attack_number_1);
            r.c = row >= 1;
            if (row == 1) {
                wr8(state_taken_mark, 0x80);
                return r;
            }
        } else {
            r = add_state(at);
            target = rd16(target_record);
            if ((rd8(fighter_ailments + target) & 0x20) && !(rd8(fighter_gear_help + target) & 0x80)) {
                wr8(fighter_help_states + target, rd8(fighter_help_states + target) & 0x7F);
            } else {
                wr8(fighter_ailments + target, rd8(fighter_ailments + target) & 0xDF);
            }
        }
    } else if (row <= 4) {
        if (row == 3 && (rd8(attack_number_2) & 0x80)) {
            target = rd16(target_record);
            wr8(fighter_ailments + target, rd8(fighter_ailments + target) & 0xDF);
        }
        at = rd16(target_record);
        at = (u16)(at + rd16(attack_number_1));
        r = add_state(at);
    } else if (row == 5) {
        u8 states;
        r.c = false;
        at = rd16(target_record);
        at = add16(at, rd16(attack_number_1), &r.c);
        states = rd8(fighter_down_state + at);
        wr8(fighter_down_state + at, states | rd8(attack_number_2));
    }
    wr8(attack_number_1, 0);
    return r;
}

/*
 * @routine C1:E006 BattleStartStateCountdown
 * WHAT IT DOES: Starts the countdown of a state just given, for the states of the second row; the fourth
 * and fifth row are passed on.
 * HOW: Each fighter has a row of countdowns, one for each state that ends by itself or acts from time to
 * time. The highest bit given decides. The one for poison is longer the more stamina the target has.
 * The first and the third row have none.
 * WAITS: no.
 * Entry: row and bits in the first two numbers; A only its high byte, the high byte of the fighter's
 * number. Exit: Y half of 256 times the fighter's number, and the carry.
 */
struct r_y16_c BattleStartStateCountdown(u16 a)
{
    struct r_y16_c r;
    u8 fighter = rd8(struck_fighter);
    u16 who = W(HI(a), fighter);
    u8 row;

    r.y = (u16)(W(fighter, HI(a)) >> 1);
    row = rd8(attack_number_1);
    if (row != 1) {
        if (row != 2) {
            r.c = BattleStartHelpCountdown(row, who);
            return r;
        }
        r.c = true;
        (void)rd8(attack_number_2);
    } else {
        u8 bits = rd8(attack_number_2);
        r.c = true;
        if (bits & 0x80) {
            start_countdown(state_lengths, state_countdowns, state_timer_marks, who);
        } else if (bits & 0x40) {
            u8 length = rd8(state_lengths + 11 + who);
            r.c = false;
            length = add8(length, rd8(fighter_stamina + r.y), &r.c);
            wr8(state_countdowns + 11 + who, length);
            wr8(poison_clock_marks + who, 1);
        } else if (bits & 0x20) {
            start_countdown(state_lengths + 22, state_countdowns + 22, slow_clock_marks, who);
        } else if (bits & 0x10) {
            start_countdown(state_lengths + 88, state_countdowns + 88, second_row_10_clock_marks, who);
        }
    }
    BattleStateCountdownDone();
    return r;
}

/*
 * @routine C1:E07B BattleStartThirdRowCountdown
 * WHAT IT DOES: Starts the countdown for two states of the third row.
 * HOW: As for the second row. Nothing is known to reach it: the routine before it tests the bits and
 * then jumps past it.
 * WAITS: no.
 * Entry: A the bits given, X the fighter. Exit: nothing.
 */
void BattleStartThirdRowCountdown(u8 a, u16 x)
{
    if (a & 0x80) {
        start_countdown(state_lengths + 66, state_countdowns + 66, state_timer_marks + 66, x);
    } else if (a & 0x40) {
        start_countdown(state_lengths + 77, state_countdowns + 77, state_timer_marks + 77, x);
    }
    BattleStateCountdownDone();
}

/*
 * @routine C1:E09E BattleStartHelpCountdown
 * WHAT IT DOES: Starts the countdown of a state of the fourth row (haste is one) or the fifth row (the
 * barriers).
 * HOW: The highest bit given decides which of the countdowns it is.
 * WAITS: no.
 * Entry: A the row, X the fighter; the bits in the second number. Exit: the carry set for row 3 and up.
 */
bool BattleStartHelpCountdown(u8 a, u16 x)
{
    if (a == 3) {
        u8 bits = rd8(attack_number_2);
        if (bits & 0x80) {
            start_countdown(state_lengths + 33, state_countdowns + 33, haste_clock_marks, x);
        } else if (bits & 0x40) {
            start_countdown(state_lengths + 44, state_countdowns + 44, fourth_row_40_clock_marks, x);
        }
    } else if (a == 4) {
        u8 bits = rd8(attack_number_2);
        if (bits & 0x40) {
            start_countdown(state_lengths + 55, state_countdowns + 55, fifth_row_40_clock_marks, x);
        } else if (bits & 0x20) {
            start_countdown(state_lengths + 99, state_countdowns + 99, fifth_row_20_clock_marks, x);
        }
    }
    BattleStateCountdownDone();
    return a >= 3;
}

/*
 * @routine C1:E0F4 BattleStateCountdownDone
 * WHAT IT DOES: Nothing: the common end of the routines that start countdowns.
 * HOW: It only returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleStateCountdownDone(void)
{
}

/*
 * @routine C1:E976 BattleWeaponState
 * WHAT IT DOES: Lets a blow give the state the attacker's weapon may bring, by chance.
 * HOW: A random number below 100 against the first number. When it comes, the row becomes 1. What else
 * the weapon brings, if anything, is noted for the target.
 * WAITS: no.
 * Entry: the chance and the bits in the first two numbers; Y only goes through. Exit: Y's low byte.
 */
u8 BattleWeaponState(u8 y)
{
    struct r_a16_x16_y16_c random = BattleRandomBetween(100, 0);
    u8 effect;

    wr8(battle_work_table, LO(random.a));
    if (rd8(attack_number_1) < rd8(battle_work_table)) {
        return y;
    }
    wr8(attack_number_1, 1);
    y = LO(BattleGiveState(W(HI(random.y), y)).y);
    effect = rd8(fighter_weapon_effect + rd16(attacker_record));
    if (effect != 0xFF) {
        u8 who;
        wr8(battle_work_third, effect);
        who = rd8(struck_fighter);
        wr8(states_given_marks + who, rd8(battle_work_third));
    }
    return y;
}
