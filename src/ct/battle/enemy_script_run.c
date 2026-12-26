/* The enemies' scripts: finding the part that holds this turn, and where the script starts. */
#include "ct.h"

enum { END_OF_LIST = 0xFE, END_OF_SCRIPT = 0xFF };

/* Runs the condition at a place of the script; A's high byte goes along. */
static u16 test_condition(u16 at, u8 high)
{
    u8 condition = rd8(battle_data_bank + at);
    u16 index;

    wr8(script_condition_code, condition);
    index = W(high, condition << 1);
    return BattleScriptCondition(index, index);
}

/* The next end mark after a place of the script. */
static u16 past_list(u16 at)
{
    do {
        at++;
    } while (rd8(battle_data_bank + at) != END_OF_LIST);
    return at;
}

/*
 * @routine C1:AFD2 BattleScriptFindPart
 * WHAT IT DOES: Finds the part of an enemy's script whose conditions are true now, so that its actions
 * follow.
 * HOW: Each part has two conditions of 4 bytes, an end mark, the actions and an end mark. The second is
 * tested only if there is one. When one fails (failure mark 1) the script goes past both lists to the next
 * part and counts it; with mark 2 the conditions were already passed over. The last part, or one that holds,
 * ends the search.
 * WAITS: no.
 * Entry: A the enemy's kind. Exit: the script's position, and the failure mark kept for the enemy.
 */
void BattleScriptFindPart(u16 a)
{
    u16 at = rd16(enemy_script_places + (u16)(a << 1));
    u16 result;
    u8 who, failure;

    wr16(script_place, at);
    wr16(script_part_start, at);
    wr16(battle_work_third, 0);
    for (;;) {
        wr8(script_result, 0);
        if (rd8(item_entry_4 + at) != END_OF_LIST) {
            wr8(second_condition_mark, 1);
        }
        BattleScriptStart(at);
        result = test_condition(rd16(script_place), 0);
        if (rd8(second_condition_mark) != 0) {
            at = (u16)(rd16(script_part_start) + 4);
            wr16(script_place, at);
            test_condition(at, HI(result));
        }
        who = rd8(script_enemy);
        failure = rd8(script_result);
        wr8(enemy_script_results + who, failure);
        if (failure == 2) {
            wr8(enemy_script_ready + who, 0);
        }
        if (rd8(script_result) == 0) {
            break;
        }
        who = rd8(script_enemy);
        wr8(enemy_script_marks + who, 0xFF);
        if (rd8(script_result) != 2) {
            wr8(second_condition_mark, 0);
            wr16(script_place, past_list(rd16(script_place)));
        }
        wr8(answers_due, 0);
        at = (u16)(past_list(rd16(script_place)) + 1);
        wr16(script_place, at);
        if (rd8(battle_data_bank + at) == END_OF_SCRIPT) {
            break;
        }
        wr16(script_part_start, at);
        who = rd8(script_enemy);
        inc8(script_part_numbers + who);
        at = rd16(script_place);
    }
    who = rd8(script_enemy);
    wr8(script_part_numbers + who, 0);
}

/*
 * @routine C1:B488 BattleScriptStartOfTurnPart
 * WHAT IT DOES: Finds where an enemy's script for its own turn ends and the next list begins.
 * HOW: From the start of the kind's script, or the stand-in for a state, past the first 255.
 * WAITS: no.
 * Entry: A the enemy's kind. Exit: the script's position; A's high byte 0.
 */
u16 BattleScriptStartOfTurnPart(u16 a)
{
    u16 at = rd16(enemy_script_places + (u16)(a << 1));

    a = BattleScriptStart(at);
    at = rd16(script_place);
    while (rd8(battle_data_bank + at) != END_OF_SCRIPT) {
        at++;
    }
    at++;
    wr16(script_place, at);
    return W(HI(a), END_OF_SCRIPT);
}

/*
 * @routine C1:B4AA BattleScriptStart
 * WHAT IT DOES: Sets where the enemy's script is read: its own, or one of two common ones that a state calls
 * for.
 * HOW: Bit 7 of the fifth state byte, from the state or from equipment, takes the first common script.
 * Confusion takes the second, unless the enemy is immune to it.
 * WAITS: no.
 * Entry: x the start of its own script. Exit: the script's position; A's high byte 0.
 */
u16 BattleScriptStart(u16 x)
{
    enum { RECORD_SIZE = 0x80, FIRST_ENEMY = 3, CONFUSED = 0x04, STATE_BIT = 0x80 };
    u16 who, record, a;
    u8 v;

    wr16(script_place, x);
    who = (u16)(rd8(script_enemy) + FIRST_ENEMY);
    wr16(battle_factor_or_dividend, LO(who));
    wr16(battle_factor_or_divisor, RECORD_SIZE);
    a = BattleMultiply(who > 0xFF).a;
    record = rd16(battle_product_or_quotient);
    v = rd8(fighter_barrier_states + record);
    v |= rd8(fighter_gear_barriers + record);
    if (v & STATE_BIT) {
        wr16(script_place, VER(0x8D08, 0x8C58));
        return W(HI(a), v);
    }
    v = rd8(fighter_ailments + record);
    v ^= rd8(fighter_immunities + record);
    v &= rd8(fighter_ailments + record);
    if (v & CONFUSED) {
        wr16(script_place, VER(0x8D1E, 0x8C6E));
    }
    return W(HI(a), v);
}

/*
 * @routine C1:CFBE BattleEnemyTurnUnused
 * WHAT IT DOES: Runs an enemy's turn. Nothing is known to reach it.
 * HOW: One call.
 * WAITS: as long as the turn is shown.
 * Entry: the enemy. Exit: nothing.
 */
void BattleEnemyTurnUnused(void)
{
    BattleScriptRunAction();
}
