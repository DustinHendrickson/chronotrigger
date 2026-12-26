/*
 * What the battle's timers and the display need to know of each fighter's states, taken from the fighter's
 * record.
 */
#include "ct.h"

enum { NONE = 0xFF, FIRST_ENEMY = 3, DOWN = 0x80 };

/*
 * @routine C1:B093 BattleMarkNearDeath
 * WHAT IT DOES: Marks a fighter who has an eighth of the full HP left or less.
 * HOW: Bit 0 of the third byte of the record.
 * WAITS: no.
 * Entry: x the fighter's number times 128. Exit: nothing.
 */
void BattleMarkNearDeath(u16 x)
{
    u16 eighth;

    clear8(fighter_marks + x, 0x01);
    eighth = rd16(fighter_max_hp + x) >> 3;
    if (eighth >= rd16(fighter_hp + x)) {
        set8(fighter_marks + x, 0x01);
    }
}

/* Bit 0 of a timer's mark follows a state: a bit in one byte of the record. */
static void mark_by_state(u32 mark, u32 state, u8 bit)
{
    clear8(mark, 0x01);
    if (rd8(state) & bit) {
        set8(mark, 0x01);
    }
}

/* The same for a state that a piece of equipment can give for good: the bit in either of two bytes. */
static void mark_by_state_or_gear(u32 mark, u32 state, u32 gear, u8 bit)
{
    u8 v;

    clear8(mark, 0x01);
    v = rd8(state);
    v |= rd8(gear);
    if (v & bit) {
        set8(mark, 0x01);
    }
}

/*
 * @routine C1:B0B6 BattleMarkStates
 * WHAT IT DOES: Tells the battle's timers which of their states a fighter has now.
 * HOW: Ten timers have a mark for each fighter whose bit 0 says that the state holds. One who sleeps does not
 * fill his gauge, and a sleeping enemy also stands still. A fighter who is down is passed over. For party
 * members a lock on techs is noted for the menu, and ends the routine there. When confusion starts or ends,
 * the enemy's running action is broken off; one who is stopped gets the still picture 4.
 * WAITS: no.
 * Entry: x the fighter's number times 128, y the number. Exit: nothing.
 */
void BattleMarkStates(u16 x, u16 y)
{
    enum { ASLEEP = 0x02, CONFUSED = 0x04, LOCKED = 0x08, STOPPED = 0x80 };
    u8 v;

    if (!(rd8(fighter_down_state + x) & DOWN)) {
        if (rd8(fighter_ailments + x) & ASLEEP) {
            wr8(turn_clock_marks + y, 0);
            if (y >= FIRST_ENEMY) {
                wr8(fighter_wanted_moves + y, 0);
            }
        }
        mark_by_state_or_gear(fifth_row_04_clock_marks + y, fighter_barrier_states + x,
            fighter_gear_barriers + x, 0x04);
        mark_by_state(poison_clock_marks + y, fighter_ailments + x, 0x40);
        mark_by_state(second_row_10_clock_marks + y, fighter_ailments + x, 0x10);
        mark_by_state_or_gear(fifth_row_20_clock_marks + y, fighter_barrier_states + x,
            fighter_gear_barriers + x, 0x20);
        mark_by_state_or_gear(fourth_row_02_clock_marks + y, fighter_help_states + x, fighter_gear_help + x,
            0x02);
        mark_by_state(slow_clock_marks + y, fighter_ailments + x, 0x20);
        mark_by_state_or_gear(fifth_row_40_clock_marks + y, fighter_barrier_states + x,
            fighter_gear_barriers + x, 0x40);
        mark_by_state_or_gear(haste_clock_marks + y, fighter_help_states + x, fighter_gear_help + x, 0x80);
        mark_by_state_or_gear(fourth_row_40_clock_marks + y, fighter_help_states + x, fighter_gear_help + x,
            0x40);
        mark_by_state(state_timer_marks + y, fighter_ailments + x, STOPPED);
    }
    if (y < FIRST_ENEMY) {
        wr8(member_techs_locked + y, 0);
        if (!(rd8(fighter_down_state + x) & DOWN) && (rd8(fighter_ailments + x) & LOCKED)) {
            wr8(member_techs_locked + y, 1);
            return;
        }
    }
    v = rd8(fighter_ailments + x) & CONFUSED;
    if (v != 0) {
        if (v != rd8(confusion_seen_by_fighter + y)) {
            wr8(confusion_seen_by_fighter + y, v);
            wr8(confusion_target_by_fighter + y, NONE);
        }
    } else {
        v = rd8(fighter_ailments + x);
        v ^= rd8(confusion_seen_by_fighter + y);
        if (v & CONFUSED) {
            wr8(confusion_target_by_fighter + y, NONE);
            wr8(confusion_seen_by_fighter + y, 0);
        }
    }
    if (rd8(fighter_ailments + x) & STOPPED) {
        wr8(fighter_wanted_moves + y, 4);
    }
}
