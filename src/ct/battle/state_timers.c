/* What happens when a countdown runs out: states that wear off, and those that act on HP or MP again and
   again. */
#include "ct.h"

/* The timers served here, in the order of their bits, highest first. */
enum timer {
    TIMER_STOP = 0,
    TIMER_POISON = 1,
    TIMER_SLOW = 2,
    TIMER_HASTE = 3,
    TIMER_ROW_4_BIT_6 = 4,
    TIMER_ROW_5_BIT_6 = 5,
    TIMER_HP_LOSS = 8,
    TIMER_MP_GAIN = 9,
    TIMER_ROW_5_BIT_2 = 10
};

/* How often a countdown runs out before its state is over. */
enum { ROUNDS = 10 };

/* The fighter whose countdown a timer has just found: the one before the place where it looks on. */
static u16 fighter_found(u32 next_place)
{
    u8 next = rd8(next_place);

    if (next == 0) {
        next = rd8(fighters_counted);
    }
    return rd8(fighter_order_drawn + (u8)(next - 1));
}

static u16 record_of(u16 who)
{
    return (u16)(who << 7);
}

/* Takes back the timer's bit, so that it is not served again for the same fighter. */
static void timer_served(enum timer timer)
{
    wr16(timers_run_out, rd16(timers_run_out) & (u16)(0x1FFF & ~(0x1000 >> timer)));
}

/* Counts one round off a state; true when that was the last. */
static bool last_round(u32 rounds)
{
    if (dec8(rounds) != 0) {
        return false;
    }
    wr8(rounds, ROUNDS);
    return true;
}

/* A change of points for one fighter goes to the display's table: how much and which way. */
static bool show_change(u16 who, u8 way)
{
    struct r_a16_c slot;
    u16 points;

    wr8(struck_fighter, LO(who));
    slot = BattleTargetSlot();
    points = rd16(points_in_hand);
    wr16(shown_points + rd16(battle_work_table), points);
    wr8(shown_points + 2 + rd16(battle_work_table), way);
    return slot.c;
}

/*
 * @routine C1:8876 BattleTimerStop
 * WHAT IT DOES: Timer 0: a fighter who is stopped gets a round nearer to moving again.
 * HOW: The countdown starts over; at the tenth time the state is taken off and the timer's mark cleared.
 * WAITS: no.
 * Entry: the timer stands one past the fighter. Exit: nothing.
 */
void BattleTimerStop(void)
{
    u16 who = fighter_found(timer_next_fighter);

    wr8(state_timer_marks + who, 1);
    wr8(state_countdowns + who, rd8(state_lengths + who));
    timer_served(TIMER_STOP);
    if (last_round(state_rounds_left + who)) {
        clear8(fighter_ailments + record_of(who), 0x80);
        wr8(state_timer_marks + who, 0);
    }
}

/*
 * @routine C1:88C5 BattleTimerPoison
 * WHAT IT DOES: Timer 1: poison takes HP from a fighter who still stands, and shows it.
 * HOW: The loss is the most HP divided by 8 more than half his stamina. The next countdown is longer the more
 * stamina he has. Only the low byte of the divisor is set; the high byte is what was there.
 * WAITS: until the loss has been shown.
 * Entry: the timer stands one past the fighter. Exit: nothing.
 */
void BattleTimerPoison(void)
{
    enum { DOWN = 0x80, POISONED = 0x40, HARM = 3, MESSAGE_NONE = 0x7F };
    u16 who = fighter_found(timer_next_fighter + 1);
    u16 record = record_of(who), a;
    u8 v;
    bool carry;

    wr16(battle_work_fifth, record);
    if (!(rd8(fighter_down_state + record) & DOWN) && (rd8(fighter_ailments + record) & POISONED)) {
        wr8(poison_clock_marks + who, 1);
        v = rd8(state_lengths + 11 + who);
        wr8(state_countdowns + 11 + who, (u8)(v + rd8(fighter_stamina + record)));
        wr8(battle_factor_or_divisor, (u8)((rd8(fighter_stamina + record) >> 1) + 8));
        wr8(battle_factor_or_dividend, rd8(fighter_max_hp + record));
        wr8(record_weapon, rd8(fighter_max_hp + 1 + record));
        BattleDivide(false);
        wr16(points_in_hand, rd16(battle_product_or_quotient));
        carry = show_change(who, HARM);
        wr8(points_kind, 0);
        a = BattleEnterResult(LO(who), carry).a;
        BattleShowMessage(W(HI(a), MESSAGE_NONE));
        BattleClearShownResults();
    }
    timer_served(TIMER_POISON);
}

/*
 * @routine C1:895B BattleShowMessage
 * WHAT IT DOES: Shows one of the battle's messages or, with number 7F, only the changes of points that are
 * waiting.
 * HOW: An order of the message kind, with the first party member for its target, goes to the display; then
 * the waiting changes go into the fighters' HP and MP.
 * WAITS: until the display is done.
 * Entry: A the number. Exit: the carry as the settling of the damage left it.
 */
bool BattleShowMessage(u16 a)
{
    wr8(action_number, LO(a));
    wr8(action_actor, 0);
    wr8(action_kind, 2);
    wr8(action_attack_look, 0);
    wr8(action_main_target, 0);
    wr8(action_main_target + 1, 0x80);
    return BattleShowActionAndSettle(W(HI(a), 0x80)).c;
}

/*
 * @routine C1:8975 BattleTimerSlow
 * WHAT IT DOES: Timer 2: counts the rounds of a fighter who is slow.
 * HOW: At the tenth time only the timer's mark is cleared. The state itself is not taken off, unlike the
 * others, so the mark is set again in the next frame and slowness never wears off by itself.
 * WAITS: no.
 * Entry: the timer stands one past the fighter. Exit: nothing.
 */
void BattleTimerSlow(void)
{
    u16 who = fighter_found(timer_next_fighter + 2);

    wr8(slow_clock_marks + who, 1);
    wr8(state_countdowns + 22 + who, rd8(state_lengths + 22 + who));
    timer_served(TIMER_SLOW);
    if (last_round(state_rounds_left + 22 + who)) {
        wr8(slow_clock_marks + who, 0);
    }
}

/*
 * @routine C1:89B9 BattleTimerHaste
 * WHAT IT DOES: Timer 3: haste gets a round nearer to its end.
 * HOW: The countdown starts over; at the tenth time bit 7 of the fourth state byte is taken off.
 * WAITS: no.
 * Entry: the timer stands one past the fighter. Exit: nothing.
 */
void BattleTimerHaste(void)
{
    u16 who = fighter_found(timer_next_fighter + 3);

    wr8(haste_clock_marks + who, 1);
    wr8(state_countdowns + 33 + who, rd8(state_lengths + 33 + who));
    timer_served(TIMER_HASTE);
    if (last_round(state_rounds_left + 33 + who)) {
        clear8(fighter_help_states + record_of(who), 0x80);
        wr8(haste_clock_marks + who, 0);
    }
}

/*
 * @routine C1:8A05 BattleTimerRow4Bit6
 * WHAT IT DOES: Timer 4: the state in bit 6 of the fourth state byte gets a round nearer to its end.
 * HOW: The countdown starts over; at the tenth time the bit is taken off.
 * WAITS: no.
 * Entry: the timer stands one past the fighter. Exit: nothing.
 */
void BattleTimerRow4Bit6(void)
{
    u16 who = fighter_found(timer_next_fighter + 4);

    wr8(fourth_row_40_clock_marks + who, 1);
    wr8(state_countdowns + 44 + who, rd8(state_lengths + 44 + who));
    timer_served(TIMER_ROW_4_BIT_6);
    if (last_round(state_rounds_left + 44 + who)) {
        clear8(fighter_help_states + record_of(who), 0x40);
        wr8(fourth_row_40_clock_marks + who, 0);
    }
}

/*
 * @routine C1:8A51 BattleTimerFirstBarrier
 * WHAT IT DOES: Timer 5: the barrier in bit 6 of the fifth state byte gets a round nearer to its end.
 * HOW: The countdown starts over; at the tenth time the bit is taken off.
 * WAITS: no.
 * Entry: the timer stands one past the fighter. Exit: nothing.
 */
void BattleTimerFirstBarrier(void)
{
    u16 who = fighter_found(timer_next_fighter + 5);

    wr8(fifth_row_40_clock_marks + who, 1);
    wr8(state_countdowns + 55 + who, rd8(state_lengths + 55 + who));
    timer_served(TIMER_ROW_5_BIT_6);
    if (last_round(state_rounds_left + 55 + who)) {
        clear8(fighter_barrier_states + record_of(who), 0x40);
        wr8(fifth_row_40_clock_marks + who, 0);
    }
}

/*
 * @routine C1:8A9D BattleTimerUnusedFirst
 * WHAT IT DOES: Nothing: timer 6 has no work.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTimerUnusedFirst(void)
{
}

/*
 * @routine C1:8A9E BattleTimerUnusedSecond
 * WHAT IT DOES: Nothing: timer 7 has no work.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTimerUnusedSecond(void)
{
}

/*
 * @routine C1:8A9F BattleTimerLosePoint
 * WHAT IT DOES: Timer 8: while bit 4 of the second state byte is set, the fighter loses 1 HP each round.
 * HOW: The next countdown is half as long with haste and twice as long when slow; slowness is looked at
 * last and wins. The point is taken without a picture of its own.
 * WAITS: no.
 * Entry: the timer stands one past the fighter. Exit: nothing.
 */
void BattleTimerLosePoint(void)
{
    enum { HASTE = 0x80, SLOW = 0x20, LOSES_POINTS = 0x10 };
    u16 who = fighter_found(timer_next_fighter + 8);
    u16 record = record_of(who);
    u8 v;
    bool carry = false;

    wr16(battle_work_fifth, record);
    wr8(second_row_10_clock_marks + who, 1);
    wr8(state_countdowns + 88 + who, rd8(state_lengths + 88 + who));
    v = rd8(fighter_help_states + record);
    v |= rd8(fighter_gear_help + record);
    if (v & HASTE) {
        v = rd8(state_lengths + 88 + who);
        carry = v & 1;
        wr8(state_countdowns + 88 + who, v >> 1);
    }
    if (rd8(fighter_ailments + record) & SLOW) {
        v = rd8(state_lengths + 88 + who);
        carry = v >> 7;
        wr8(state_countdowns + 88 + who, (u8)(v << 1));
    }
    timer_served(TIMER_HP_LOSS);
    if (rd8(fighter_ailments + record) & LOSES_POINTS) {
        wr16(points_in_hand, 1);
        wr8(struck_fighter, LO(who));
        wr8(points_kind, 0);
        BattleEnterResult(LO(who), carry);
        BattleEnterPoints();
    }
}

/*
 * @routine C1:8B10 BattleTimerGainMagicPoints
 * WHAT IT DOES: Timer 9: every tenth round a fighter with bit 5 of the fifth state byte gets 5 MP, and it
 * is shown.
 * HOW: The next countdown is half as long with haste and twice as long when slow. Only haste from equipment
 * counts: the haste state is read too, but the second read replaces the first instead of joining it.
 * WAITS: until the gain has been shown.
 * Entry: the timer stands one past the fighter. Exit: nothing.
 */
void BattleTimerGainMagicPoints(void)
{
    enum { DOWN = 0x80, HASTE = 0x80, SLOW = 0x20, GAINS_POINTS = 0x20, HELP = 2, MAGIC_GAIN = 0xC0,
            MESSAGE_NONE = 0x7F };
    u16 who = fighter_found(timer_next_fighter + 9);
    u16 record = record_of(who), a;
    u8 v;
    bool carry;

    wr16(battle_work_fifth, record);
    wr8(fifth_row_20_clock_marks + who, 1);
    wr8(state_countdowns + 99 + who, rd8(state_lengths + 99 + who));
    (void)rd8(fighter_help_states + record);
    if (rd8(fighter_gear_help + record) & HASTE) {
        wr8(state_countdowns + 99 + who, rd8(state_lengths + 99 + who) >> 1);
    }
    if (rd8(fighter_ailments + record) & SLOW) {
        wr8(state_countdowns + 99 + who, (u8)(rd8(state_lengths + 99 + who) << 1));
    }
    timer_served(TIMER_MP_GAIN);
    if (!last_round(state_rounds_left + 99 + who)) {
        return;
    }
    if (rd8(fighter_down_state + record) & DOWN) {
        return;
    }
    v = rd8(fighter_barrier_states + record);
    v |= rd8(fighter_gear_barriers + record);
    if (v & GAINS_POINTS) {
        wr16(points_in_hand, 5);
        carry = show_change(who, HELP);
        wr8(points_kind, MAGIC_GAIN);
        a = BattleEnterResult(LO(who), carry).a;
        BattleShowMessage(W(HI(a), MESSAGE_NONE));
        BattleClearShownResults();
    }
}

/*
 * @routine C1:8BB9 BattleTimerSecondBarrier
 * WHAT IT DOES: Timer 10: the barrier in bit 2 of the fifth state byte gets a round nearer to its end.
 * HOW: The countdown starts over; at the tenth time the bit is taken off.
 * WAITS: no.
 * Entry: the timer stands one past the fighter. Exit: nothing.
 */
void BattleTimerSecondBarrier(void)
{
    u16 who = fighter_found(timer_next_fighter + 10);

    wr8(fifth_row_04_clock_marks + who, 1);
    wr8(state_countdowns + 110 + who, rd8(state_lengths + 110 + who));
    timer_served(TIMER_ROW_5_BIT_2);
    if (last_round(state_rounds_left + 110 + who)) {
        clear8(fighter_barrier_states + record_of(who), 0x04);
        wr8(fifth_row_04_clock_marks + who, 0);
    }
}

/*
 * @routine C1:8C08 BattleTimerUnusedThird
 * WHAT IT DOES: Nothing: timer 11 has no work.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTimerUnusedThird(void)
{
}
