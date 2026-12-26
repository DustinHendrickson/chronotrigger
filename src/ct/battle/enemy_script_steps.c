/* The enemies' scripts, step by step: the next action of the part that holds is prepared, then carried out.
   */
#include "ct.h"

enum { NONE = 0xFF, MEMBERS = 3, ENEMIES = 8 };

/* Codes of the script from 128 up are marks; this one ends a list. */
enum { MARK = 0x80, END_OF_LIST = 0xFE };

/* What the enemy's action left to be shown: an attack or technique to aim, a picture alone, or nothing. */
enum { TO_AIM = 0, TO_SHOW = 1 };

/*
 * @routine C1:8C09 BattleScriptPrepareAll
 * WHAT IT DOES: Finds for every enemy the part of his script that holds now, unless his next action is
 * still ready.
 * HOW: Goes through the eight places. A place without an enemy is passed over, but one who is hidden is
 * prepared.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleScriptPrepareAll(void)
{
    u16 enemy;

    wr8(script_enemy, 0);
    do {
        wr8(second_condition_mark, 0);
        enemy = rd8(script_enemy);
        wr8(enemy_script_results + enemy, 0);
        wr8(script_part_numbers + enemy, 0);
        if ((rd8(enemy_place_flags + enemy) & 0x80) || rd8(who_stands + 3 + enemy) != NONE) {
            if (rd8(enemy_script_ready + enemy) == 0) {
                BattleScriptFindPart(rd8(who_stands + 3 + enemy));
            }
        }
        inc8(script_enemy);
    } while (rd8(script_enemy) < ENEMIES);
}

/*
 * @routine C1:8C3E BattleScriptConditionHolds
 * WHAT IT DOES: Ends a condition that is true: goes past the conditions to the actions and prepares the
 * next one.
 * HOW: The condition's code is kept for the enemy. The rest of the list is passed over up to its end mark.
 * With 80 as the mark of a second condition, which says that the first one has kept a fighter, nothing more
 * is done yet.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleScriptConditionHolds(void)
{
    u16 enemy = rd8(script_enemy), at;

    wr8(enemy_script_marks + enemy, rd8(script_condition_code));
    if (rd8(second_condition_mark) == 0x80) {
        BattleScriptPrepared();
        return 0;
    }
    at = rd16(script_place);
    do {
        at++;
    } while (rd8(battle_data_bank + at) != END_OF_LIST);
    wr16(script_action_found, (u16)(at + 1));
    return BattleScriptFindAction();
}

/*
 * @routine C1:8C63 BattleScriptFindAction
 * WHAT IT DOES: Decides which action of the part comes next.
 * HOW: An answer to a hit always starts with the part's first action, and so does a part other than the
 * last one run. Otherwise the script goes on where it stopped, but if the part starts with action 4 it
 * starts over.
 * WAITS: no.
 * Entry: the place of the part's first action. Exit: A's high byte 0.
 */
u16 BattleScriptFindAction(void)
{
    enum { START_OVER = 4 };
    u16 a = rd8(answers_due), enemy, place, at;

    if (a != 0) {
        return BattleScriptTakeAnswer(a);
    }
    enemy = rd8(script_enemy);
    a = rd8(script_part_numbers + enemy);
    if (LO(a) != rd8(enemy_script_parts_begun + enemy)) {
        return BattleScriptTakeFirstAction(a);
    }
    place = (u8)(rd8(script_enemy) << 1);
    at = rd16(script_action_found);
    if (rd8(battle_data_bank + at) == START_OVER) {
        wr16(script_next_actions + place, at);
    }
    return BattleScriptTakeNextAction(place);
}

/*
 * @routine C1:8C90 BattleScriptGoOnAt
 * WHAT IT DOES: Makes another place in the script the enemy's next action.
 * HOW: Writes the place down for him and prepares it.
 * WAITS: no.
 * Entry: the place; A's high byte is the high byte of an index. Exit: nothing.
 */
void BattleScriptGoOnAt(u16 a)
{
    u16 place = W(HI(a), rd8(script_enemy) << 1);

    wr16(script_next_actions + place, rd16(script_action_found));
    BattleScriptTakeNextAction(place);
}

/*
 * @routine C1:8C9D BattleScriptTakeNextAction
 * WHAT IT DOES: Prepares the action at the enemy's own place in the script.
 * HOW: At a mark, the end of the actions, the part starts again from its first one.
 * WAITS: no.
 * Entry: y twice the enemy's number. Exit: A's high byte 0.
 */
u16 BattleScriptTakeNextAction(u16 y)
{
    u16 at = rd16(script_next_actions + y);
    u8 action;

    wr16(script_prepared_actions + y, at);
    wr16(script_place, at);
    action = rd8(battle_data_bank + at);
    if (action & MARK) {
        return BattleScriptTakeFirstAction(action);
    }
    return BattleScriptCheckAction(action, false);
}

/*
 * @routine C1:8CB2 BattleScriptTakeFirstAction
 * WHAT IT DOES: Prepares the first action of the part that holds, and remembers which part that is.
 * HOW: The part's number and the place are written down for the enemy.
 * WAITS: no.
 * Entry: the place of the first action; A's high byte is the high byte of the indexes. Exit: A's high byte 0.
 */
u16 BattleScriptTakeFirstAction(u16 a)
{
    u16 enemy = W(HI(a), rd8(script_enemy));
    u16 place = W(HI(enemy), LO(enemy) << 1);
    u16 at;
    u8 action;

    wr8(enemy_script_parts_begun + enemy, rd8(script_part_numbers + enemy));
    at = rd16(script_action_found);
    wr16(script_next_actions + place, at);
    wr16(script_prepared_actions + place, at);
    wr16(script_place, at);
    action = rd8(battle_data_bank + at);
    return BattleScriptCheckAction(action, (action & MARK) != 0);
}

/*
 * @routine C1:8CD6 BattleScriptTakeAnswer
 * WHAT IT DOES: Prepares the first action of an answer to a hit.
 * HOW: The place in the enemy's own script is left as it is.
 * WAITS: no.
 * Entry: the place of the first action. Exit: A only its high byte, as it came.
 */
u16 BattleScriptTakeAnswer(u16 a)
{
    u16 at = rd16(script_action_found);
    u8 action;

    wr16(script_place, at);
    action = rd8(battle_data_bank + at);
    return BattleScriptCheckAction(W(HI(a), action), (action & MARK) != 0);
}

/*
 * @routine C1:8CE0 BattleScriptCheckAction
 * WHAT IT DOES: Tests whether the action can be done, and if so notes that the enemy's action is ready.
 * HOW: Each action has a check of its own. One that finds the action useless goes on to another place by
 * itself and does not come back here.
 * WAITS: no.
 * Entry: A the action's code, n set for a mark. Exit: A only its high byte.
 */
u16 BattleScriptCheckAction(u16 a, bool n)
{
    u16 enemy;

    wr8(script_action_kind, LO(a));
    if (n) {
        BattleScriptPrepared();
        return a;
    }
    if (BattleScriptActionCheck(W(HI(a), LO(a) << 1))) {
        return 0;
    }
    enemy = rd8(script_enemy);
    if (enemy < ENEMIES) {
        wr8(enemy_script_ready + enemy, 1);
    }
    BattleScriptPrepared();
    return enemy;
}

/*
 * @routine C1:8CF8 BattleScriptPrepared
 * WHAT IT DOES: Nothing: the common way out of preparing an action.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleScriptPrepared(void)
{
}

/* What the script holds for the enemy now. */
enum fetched { NO_ACTION, ACTION, PLACE_WAS_MOVED };

/* Fetches the action's code, unless there is none or the place was moved since the action was prepared. */
static enum fetched fetch_action(u8 *action)
{
    u16 enemy, at, place;

    if (rd8(answers_due) == 0) {
        enemy = rd8(acting_enemy);
        wr8(enemy_stands_watching + enemy, 0);
        if (rd8(enemy_script_parts_begun + enemy) == NONE) {
            return NO_ACTION;
        }
        place = (u8)(rd8(acting_enemy) << 1);
        wr16(script_place, rd16(script_next_actions + place));
        place = (u8)(rd8(acting_enemy) << 1);
        at = rd16(script_next_actions + place);
        if (at != rd16(script_prepared_actions + place)) {
            return PLACE_WAS_MOVED;
        }
    } else {
        at = rd16(script_action_found);
    }
    wr16(script_place, at);
    *action = rd8(battle_data_bank + at);
    wr8(script_action_kind, *action);
    return (*action & MARK) ? NO_ACTION : ACTION;
}

/* A party member who still stands, at random; the target when the first choice is gone. 255 if there is
   none. */
static u8 any_member(void)
{
    u16 who, drawn;

    for (who = 0; rd8(who_stands + who) == NONE; who++) {
        if (who == MEMBERS - 1) {
            return NONE;
        }
    }
    do {
        drawn = BattleRandomBetween(0x30, 0).a;
        who = W(HI(drawn), LO(drawn) >> 4);
    } while (rd8(who_stands + who) == NONE);
    wr8(turn_targets, LO(who));
    return LO(who);
}

/* How aiming an attack or technique came out. */
enum aim { READY_TO_SHOW, NOTHING_TO_SHOW, PARTY_GONE };

/* Whether the enemy who acted can still be shown doing it. */
static bool enemy_still_able(u16 enemy)
{
    enum { DOWN = 0x80, STOPPED_OR_ASLEEP = 0x82 };
    u16 record = (u16)(rd8(action_actor) << 7);

    if (rd8(enemy_falls + enemy) == 0 && (rd8(fighter_down_state + record) & DOWN)) {
        return false;
    }
    return !(rd8(fighter_ailments + record) & STOPPED_OR_ASLEEP);
}

/* Aims the attack or technique and works out what it does. */
static enum aim aim_action(void)
{
    enum { TECHNIQUE = 2, STAND_READY = 4 };
    u16 enemy;
    u8 target;

    BattleOrderEnemyAction();
    target = rd8(turn_targets);
    wr8(chosen_targets, target);
    if (target != NONE) {
        wr16(battle_work_item, target);
        if (rd8(who_stands + target) == NONE) {
            if (target >= MEMBERS) {
                enemy = rd8(acting_enemy);
                wr8(fighter_wanted_moves + 3 + enemy, STAND_READY);
                wr8(enemy_script_marks + enemy, NONE);
                return NOTHING_TO_SHOW;
            }
            target = NONE;
        }
    }
    if (target == NONE) {
        target = any_member();
        if (target == NONE) {
            return PARTY_GONE;
        }
    }
    wr8(chosen_targets, target);
    BattleOrderMainTarget(false);
    wr8(attack_flags, 0);
    wr8(attack_switches_more, 0);
    if (rd8(script_action_kind) == TECHNIQUE) {
        BattleEnemyTechnique();
    } else {
        BattleEnemyAttack();
    }
    enemy = rd8(acting_enemy);
    wr8(enemy_script_marks + enemy, NONE);
    if (rd8(chosen_count) == 0) {
        return NOTHING_TO_SHOW;
    }
    return enemy_still_able(enemy) ? READY_TO_SHOW : NOTHING_TO_SHOW;
}

/* Moves the enemy's place in the script past the action, unless this was an answer or nothing was done. */
static void move_past_action(void)
{
    u16 place, at, length;

    if (rd8(answers_due) != 0) {
        return;
    }
    if (rd8(script_result) != 0) {
        return;
    }
    place = (u8)(rd8(acting_enemy) << 1);
    at = rd16(script_next_actions + place);
    wr16(script_action_found, at);
    length = rd8(script_action_lengths + rd8(battle_data_bank + at));
    wr16(script_next_actions + place, (u16)(length + rd16(script_action_found)));
}

/* Carries out the script's action. False if nobody of the party was left to aim at. */
static bool do_action(void)
{
    u16 a, index;
    u8 action = MARK, outcome;
    enum aim aimed;
    enum fetched fetched = fetch_action(&action);

    if (fetched == NO_ACTION) {
        return true;
    }
    if (fetched == ACTION) {
        index = (u8)(action << 1);
        a = BattleScriptAction(index, index);
        if (rd8(script_result) != 0) {
            return true;
        }
        outcome = rd8(script_next_step);
        if (outcome == TO_AIM) {
            a = 0;
            aimed = aim_action();
            if (aimed != READY_TO_SHOW) {
                return aimed != PARTY_GONE;
            }
        }
        if (outcome == TO_AIM || outcome == TO_SHOW) {
            BattleShowActionAndSettle(a);
        }
    }
    move_past_action();
    return true;
}

/*
 * @routine C1:8CF9 BattleScriptRunAction
 * WHAT IT DOES: Carries out the prepared action of an enemy's script, shows it, and moves the script on.
 * HOW: The order for the display is cleared. The action's routine says what it left: an attack or
 * technique, which is aimed here, only a picture, or nothing. If the target is gone, another party member
 * is drawn; if it was another enemy, the turn is lost. The enemy is not shown acting if he fell, was
 * stopped or fell asleep meanwhile. A table holds the length of each action. When the target is an enemy, a
 * mark asks for the enemies' answers, unless bit 3 of the technique's flags forbids it. When nobody of the
 * party is left the routine stops where it is, without the tidying up at the end.
 * WAITS: until the action has been shown.
 * Entry: the enemy's place of 0 to 7; whether this is an answer to a hit. Exit: the mark 1 if nothing was
 * done.
 */
void BattleScriptRunAction(void)
{
    enum { WITHOUT_ANSWER = 0x08 };
    u16 enemy;
    u8 v;

    wr8(script_result, 0);
    v = rd8(acting_enemy);
    wr8(script_enemy, v);
    wr8(turn_actor, (u8)(v + MEMBERS));
    wr8(action_number, 0);
    wr8(action_attack_look, 0);
    wr8(action_main_target, 0);
    wr8(action_main_target + 1, 0);
    wr8(action_all_targets, 0);
    wr8(action_all_targets + 1, 0);
    wr8(action_look_mark, 0);
    wr8(action_partners, NONE);
    wr8(action_partners + 1, NONE);
    if (!do_action()) {
        return;
    }
    enemy = rd8(acting_enemy);
    wr8(enemy_script_ready + enemy, 0);
    if (rd8(answers_due) == 0) {
        wr8(script_enemy, 0);
    }
    BattleClearShownResults();
    v = rd8(chosen_targets);
    if (v < MEMBERS || v == NONE) {
        return;
    }
    if (!(rd8(attack_answer_switches) & WITHOUT_ANSWER)) {
        wr8(answers_due, 1);
        wr8(attack_answer_switches, 0);
    }
}
