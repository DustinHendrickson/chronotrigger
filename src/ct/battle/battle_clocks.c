/* The battle's clocks: how long each fighter waits for his turn, and how long states last. */
#include "ct.h"

enum {
    NOBODY = 0xFF,
    FIGHTERS = 11,
    FIGHTER_RECORD = 0x80,
    ALL_CLOCKS = 0x8F,        /* 13 clocks for each of the 11 fighters */
    MOST_SPEED = 16,
    LONGEST_WAIT = 0x69
};

static void multiply(u16 a, u16 b, bool carry)
{
    wr16(battle_factor_or_dividend, a);
    wr16(battle_factor_or_divisor, b);
    (void)BattleFarMultiply(carry);
}

/*
 * @routine FD:B0D5 BattleClearClocks
 * WHAT IT DOES: Stops all clocks of the fighters and gives them a first length.
 * HOW: No clock runs; each would run for 10. For each enemy one bit of his record goes to the display the
 * other way round.
 * WAITS: no.
 * Entry: the enemies' records. Exit: nothing.
 */
void BattleClearClocks(void)
{
    u16 i;
    u16 record;

    for (i = 0; i < ALL_CLOCKS; i++) {
        wr8(state_timer_marks + i, 0);
    }
    for (i = 0; i < ALL_CLOCKS; i++) {
        wr8(state_rounds_left + i, 10);
    }
    for (i = 0; i < 8; i++) {
        wr8(enemy_kind_shown + i, 0);
    }
    wr8(enemy_life_shown, 0);
    for (i = 0, record = 0; i < 8; i++, record += FIGHTER_RECORD) {
        if (rd8(who_takes_part + 3 + i) != NOBODY) {
            wr8(enemy_kind_shown + i, (rd8(enemy_being_marks + record) & 0x02) ^ 0x02);
        }
    }
}

/*
 * @routine FD:B223 BattleNumberFighters
 * WHAT IT DOES: Writes each fighter's own number into a list.
 * HOW: 0 to 10.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleNumberFighters(void)
{
    u8 i;
    for (i = 0; i < FIGHTERS; i++) {
        wr8(fighter_stand_in + i, i);
    }
}

/* The full length of a clock, and what is left of it. */
static void set_clock(u32 length, u32 left, u16 fighter, u8 time)
{
    wr8(length + fighter, time);
    wr8(left + fighter, time);
}

/*
 * @routine FD:B4E7 BattleSetClockLengths
 * WHAT IT DOES: Sets how long each state lasts, for all fighters.
 * HOW: The same twelve lengths for everybody, and a full wait for the turn.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleSetClockLengths(void)
{
    u16 i;

    for (i = 0; i < FIGHTERS; i++) {
        set_clock(state_lengths, state_countdowns, i, 60);
        wr8(usual_turn_waits + i, LONGEST_WAIT);
        set_clock(state_lengths + 11, state_countdowns + 11, i, 150);
        set_clock(state_lengths + 22, state_countdowns + 22, i, 90);
        set_clock(state_lengths + 66, state_countdowns + 66, i, 60);
        set_clock(state_lengths + 77, state_countdowns + 77, i, 60);
        set_clock(state_lengths + 88, state_countdowns + 88, i, 30);
        set_clock(state_lengths + 44, state_countdowns + 44, i, 90);
        set_clock(state_lengths + 99, state_countdowns + 99, i, 25);
        set_clock(state_lengths + 33, state_countdowns + 33, i, 110);
        set_clock(state_lengths + 55, state_countdowns + 55, i, 60);
        set_clock(state_lengths + 110, state_countdowns + 110, i, 60);
        set_clock(state_lengths + 121, state_countdowns + 121, i, 120);
    }
}

/* Looks up what the battle speed chosen in the settings adds to a fighter's wait. Hands back the carry of the
   place's sum. */
static bool find_wait_added(void)
{
    u16 record;
    u8 place;
    bool carry = false;

    record = rd16(battle_work_record);
    place = (u8)(rd8(record_speed + record) - 1);
    place = add8(place, rd8(battle_product_or_quotient), &carry);
    wr8(battle_work_first, rd8(wait_added_by_speed + place));
    return carry;
}

/* His speed, held to its limit. Hands back whether it was at the limit. */
static bool limit_speed(u16 record)
{
    bool most = rd8(record_speed + record) >= MOST_SPEED;
    if (most) {
        wr8(record_speed + record, MOST_SPEED);
    }
    return most;
}

/* The wait from 6 times the speed, just worked out, and what the battle speed adds. */
static u8 whole_wait(void)
{
    u8 wait = (u8)(LONGEST_WAIT - rd8(battle_product_or_quotient));
    return (u8)(wait + rd8(battle_work_first));
}

static void start_member_waits(void)
{
    u8 next;

    wr16(battle_work_fighter, 0);
    do {
        u16 place = rd16(battle_work_fighter);
        if (rd8(who_stands + place) != NOBODY) {
            u16 record = rd16(fighter_record_places + (u16)(place << 1));
            u8 wait;
            bool carry;
            wr16(battle_work_record, record);
            carry = limit_speed(record);
            multiply(rd8(game_settings) & 0x07, 16, carry);
            carry = find_wait_added();
            record = rd16(battle_work_record);
            wr8(battle_factor_or_dividend, rd8(record_speed + record));
            wr16(battle_factor_or_divisor, 6);
            (void)BattleFarMultiply(carry);
            wait = whole_wait();
            place = rd16(battle_work_fighter);
            wr8(usual_turn_waits + place, wait);
            wr8(turn_waits + place, wait);
            wr8(turn_clock_marks + place, 1);
        }
        inc8(battle_work_fighter);
        next = rd8(battle_work_fighter);
    } while (next < 3);
}

static void start_enemy_waits(void)
{
    u8 next;

    wr16(battle_work_fighter, 0);
    do {
        u16 place = rd16(battle_work_fighter);
        if (rd8(who_takes_part + 3 + place) != NOBODY) {
            u16 record = rd16(fighter_record_places + 6 + (u16)(place << 1));
            u8 wait;
            bool carry;
            wr16(battle_work_record, record);
            carry = limit_speed(record);
            multiply(rd8(game_settings) & 0x07, 16, carry);
            carry = find_wait_added();
            record = rd16(battle_work_record);
            if (rd8(battle_work_third + record) & 0x01) {
                place = rd16(battle_work_fighter);
                wr8(enemy_place_flags + place, rd8(enemy_place_flags + place) | 0x40);
            }
            multiply(rd8(record_speed + record), 6, carry);
            wait = whole_wait();
            place = rd16(battle_work_fighter);
            wr8(usual_turn_waits + 3 + place, wait);
            wr8(turn_waits + 3 + place, wait);
            if (rd8(who_stands + 3 + place) != NOBODY) {
                wr8(turn_clock_marks + 3 + place, 1);
            }
        }
        inc8(battle_work_fighter);
        next = rd8(battle_work_fighter);
    } while (next < rd8(enemies_counted));
}

/* The fighter with the shortest wait. */
static u16 first_to_act(void)
{
    u16 i;
    u16 first = 0;
    u8 shortest = rd8(turn_waits);

    for (i = 1; i <= FIGHTERS - 1; i++) {
        if (shortest >= rd8(turn_waits + i)) {
            if (rd8(turn_waits + i) != 0 && rd8(who_stands + i) != NOBODY) {
                first = i;
            }
            shortest = rd8(turn_waits + first);
        }
    }
    return first;
}

/*
 * @routine FD:B7EB BattleStartWaits
 * WHAT IT DOES: Sets how long each fighter waits for his turns, and starts the first waits.
 * HOW: 105 less 6 times the speed, plus a number from a table by the battle speed chosen in the settings and
 * the fighter's speed, which counts only up to 16. Then all waits are shortened by the same amount, so that
 * the one who is first begins with 1. The party's waits go to the display.
 * WAITS: no.
 * Entry: the fighters' records and lists. Exit: nothing.
 */
void BattleStartWaits(void)
{
    u16 i;
    u16 first;
    u8 wait;

    start_member_waits();
    start_enemy_waits();
    wr16(battle_work_first, 0);
    first = first_to_act();
    wr8(battle_work_first, (u8)(rd8(turn_waits + first) - 1));
    for (i = 0; i < FIGHTERS; i++) {
        if (rd8(who_stands + i) != NOBODY) {
            wait = rd8(turn_waits + i);
            if (wait != 0) {
                wr8(turn_waits + i, (u8)(wait - rd8(battle_work_first)));
            }
        }
    }
    wait = rd8(turn_waits);
    wr8(gauge_wait_shown, wait);
    wr8(gauge_length_shown, wait);
    wait = rd8(turn_waits + 1);
    wr8(gauge_wait_shown + 1, wait);
    wr8(gauge_length_shown + 1, wait);
    wait = rd8(turn_waits + 2);
    wr8(gauge_wait_shown + 2, wait);
    wr8(gauge_length_shown + 2, wait);
}
