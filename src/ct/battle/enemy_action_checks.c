/* What is tested or set up for each action of an enemy's script when it is prepared, before the enemy's
   turn comes. */
#include "ct.h"

enum { NONE = 0xFF, ENEMIES = 8 };

/* What the failure mark says when an action turned out useless. */
enum { NOTHING_TO_DO = 2 };

/* Moves the script's position on by one and hands back the new one. */
static u16 step_on(void)
{
    u16 at = (u16)(rd16(script_place) + 1);

    wr16(script_place, at);
    return at;
}

/* The enemy starts to walk towards the first target, in the way the script's next byte says. */
static void start_walk(void)
{
    u16 at = step_on(), enemy;

    wr8(script_action_reach, rd8(battle_data_bank + at));
    enemy = rd8(script_enemy);
    wr8(fighter_wanted_moves + 3 + enemy, rd8(script_action_reach));
    wr8(enemy_aims + enemy, rd8(chosen_targets));
}

/*
 * @routine C1:9810 BattleActionCheckWalk
 * WHAT IT DOES: Prepares action 00: the enemy starts his walk.
 * HOW: Operands: one that is passed over, the target choice, the way of walking.
 * WAITS: no.
 * Entry: the script's position. Exit: nothing.
 */
void BattleActionCheckWalk(void)
{
    step_on();
    BattleTargetFromScript();
    start_walk();
}

/* Of several targets the first whose number comes in the battle's shuffled order is put in front. */
static bool take_by_shuffled_order(void)
{
    u16 order, i;
    u8 number;

    for (order = 0; order < ENEMIES; order++) {
        i = 0;
        do {
            number = rd8(enemy_search_order + order);
            if (number == rd8(chosen_targets + i)) {
                wr8(chosen_targets, rd8(chosen_targets + i));
                return true;
            }
            i++;
        } while (LO(i) < rd8(chosen_count));
    }
    return false;
}

/*
 * @routine C1:983A BattleActionCheckStrike
 * WHAT IT DOES: Prepares actions 01 and 02, an attack or a technique: its target is chosen now.
 * HOW: Of several targets one is drawn with the shuffled order of the enemies. For an attack the enemy
 * starts to walk to him; for a technique the target is kept until the enemy's turn. Without a target the
 * failure mark says that there is nothing to do. The shuffled order holds the numbers 0 to 7 of the enemies
 * while the targets are numbered with the party in front, so of several targets the last three enemies are
 * never drawn.
 * WAITS: no.
 * Entry: the script's position. Exit: nothing.
 */
void BattleActionCheckStrike(void)
{
    enum { TECHNIQUE = 2 };
    u16 enemy;
    u8 count;

    step_on();
    BattleTargetFromScript();
    count = rd8(chosen_count);
    if (count == 0 || (count != 1 && !take_by_shuffled_order())) {
        enemy = rd8(script_enemy);
        wr8(enemy_script_marks + enemy, NONE);
        wr8(script_result, NOTHING_TO_DO);
        return;
    }
    if (rd8(script_action_kind) == TECHNIQUE) {
        enemy = rd8(script_enemy);
        wr8(script_places + enemy, rd8(chosen_targets));
        step_on();
        step_on();
        return;
    }
    wr8(script_action_reach, rd8(battle_data_bank + step_on()));
    enemy = rd8(script_enemy);
    wr16(battle_work_fourth, enemy);
    wr8(fighter_wanted_moves + 3 + enemy, rd8(script_action_reach));
    wr8(enemy_aims + enemy, rd8(chosen_targets));
}

/*
 * @routine C1:98C4 BattleActionCheckNothing3
 * WHAT IT DOES: Nothing: action 03 needs no preparing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActionCheckNothing3(void)
{
}

/* Moves the script's position past the action it stands at. Hands back the action's code. */
static u16 pass_action(void)
{
    u16 at = rd16(script_place), action, length;

    action = rd8(battle_data_bank + at);
    length = rd8(script_action_lengths + action);
    at = (u16)(length + rd16(script_place));
    wr16(script_place, at);
    wr16(script_action_found, at);
    return action;
}

/*
 * @routine C1:98C5 BattleActionCheckRandom
 * WHAT IT DOES: Prepares action 04: one of the four actions that follow it is drawn, each with the same
 * chance.
 * HOW: A random number below 100 says how many actions are passed over: none below 25, one below 50, two
 * below 75, else three. The place found becomes the enemy's next action, which is prepared in turn; the
 * routine that called this one is left out. The script's position itself is then set to a wrong number,
 * what the random draw left or the code of the last action passed over; nothing comes of it, because the
 * right place is kept in another word and that one is used.
 * WAITS: no.
 * Entry: the script's position. Exit: true, for the caller returns at once too.
 */
bool BattleActionCheckRandom(void)
{
    struct r_a16_x16_y16_c random;
    u16 at = (u16)(rd16(script_place) + 1), leftover, a;
    u8 v;

    wr16(script_place, at);
    wr16(script_action_found, at);
    random = BattleRandomBetween(100, 0);
    v = LO(random.a);
    leftover = random.x;
    wr8(battle_work_third, v);
    if (v >= 25) {
        leftover = pass_action();
        if (rd8(battle_work_third) >= 50) {
            leftover = pass_action();
            if (rd8(battle_work_third) >= 75) {
                leftover = pass_action();
            }
        }
    }
    wr16(script_place, leftover);
    a = BattleActionReachCode();
    v = rd8(attack_step + 2) & 0xF0;
    v |= rd8(battle_work_table);
    wr8(attack_step + 2, v);
    BattleScriptGoOnAt(W(HI(a), v));
    return true;
}

/*
 * @routine C1:995F BattleActionCheckUnreached
 * WHAT IT DOES: Nothing. No table names it and nothing is known to reach it.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActionCheckUnreached(void)
{
}

/*
 * @routine C1:9960 BattleActionCheckNothing5
 * WHAT IT DOES: Nothing: action 05 needs no preparing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActionCheckNothing5(void)
{
}

/*
 * @routine C1:9961 BattleActionCheckNothing6
 * WHAT IT DOES: Nothing: action 06 needs no preparing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActionCheckNothing6(void)
{
}

/*
 * @routine C1:9962 BattleActionCheckReplace
 * WHAT IT DOES: Prepares action 07, another enemy taking this one's place: it can always be done.
 * HOW: Clears the failure mark.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActionCheckReplace(void)
{
    wr8(script_result, 0);
}

/*
 * @routine C1:9966 BattleActionCheckNothing8
 * WHAT IT DOES: Nothing: action 08 needs no preparing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActionCheckNothing8(void)
{
}

/*
 * @routine C1:9967 BattleActionCheckLeave
 * WHAT IT DOES: Prepares action 09, the enemy leaving the battle: keeps the number of the picture for it.
 * HOW: The operand is written down. The enemy's number is also fetched, for nothing.
 * WAITS: no.
 * Entry: the script's position. Exit: nothing.
 */
void BattleActionCheckLeave(void)
{
    u16 at = rd16(script_place);

    (void)rd8(script_enemy);
    wr8(script_action_number, rd8(item_entry_1 + at));
}

/*
 * @routine C1:9978 BattleActionCheckNothing10
 * WHAT IT DOES: Nothing: action 0A needs no preparing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActionCheckNothing10(void)
{
}

/*
 * @routine C1:9979 BattleActionCheckSetFigure
 * WHAT IT DOES: Prepares action 0B, a change in the enemy's own record: it can always be done.
 * HOW: Clears the failure mark.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActionCheckSetFigure(void)
{
    wr8(script_result, 0);
}

/*
 * @routine C1:997D BattleActionCheckNothing12
 * WHAT IT DOES: Nothing: action 0C needs no preparing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActionCheckNothing12(void)
{
}

/*
 * @routine C1:997E BattleActionCheckNothing13
 * WHAT IT DOES: Nothing: action 0D needs no preparing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActionCheckNothing13(void)
{
}

/*
 * @routine C1:997F BattleActionCheckNothing14
 * WHAT IT DOES: Nothing: action 0E needs no preparing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActionCheckNothing14(void)
{
}

/*
 * @routine C1:9980 BattleActionCheckNothing15
 * WHAT IT DOES: Nothing: action 0F needs no preparing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActionCheckNothing15(void)
{
}

/*
 * @routine C1:9981 BattleActionCheckRaise
 * WHAT IT DOES: Prepares actions 10 and 16, which bring enemies back: tests whether there is anybody to
 * bring back.
 * HOW: Counts the places that had an enemy at the start, have none now, and are not kept back. With none
 * the failure mark says that there is nothing to do.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActionCheckRaise(void)
{
    enum { KEPT_BACK = 0x80 };
    u16 i;

    wr16(battle_work_fifth, 0);
    wr16(battle_work_fourth, 0);
    do {
        i = rd16(battle_work_fifth);
        if (rd8(who_takes_part + 3 + i) != NONE && rd8(who_stands + 3 + i) == NONE
            && !(rd8(enemy_place_flags + i) & KEPT_BACK)) {
            inc8(battle_work_fourth);
        }
        inc8(battle_work_fifth);
    } while (rd8(battle_work_fifth) < ENEMIES);
    if (rd8(battle_work_fourth) == 0) {
        wr8(script_result, NOTHING_TO_DO);
    }
}

/*
 * @routine C1:99B4 BattleActionCheckAlways
 * WHAT IT DOES: Prepares actions 11 to 15: they can always be done.
 * HOW: Clears the failure mark.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActionCheckAlways(void)
{
    wr8(script_result, 0);
}
