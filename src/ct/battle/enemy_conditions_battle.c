/* Conditions of the enemies' scripts about the battle as a whole: who is still there, the clock, counters,
   chance. */
#include "ct.h"

enum { NONE = 0xFF, MEMBERS = 3, ENEMIES = 8 };

static u16 fails(void)
{
    wr8(script_result, 1);
    return 1;
}

static u16 holds_if(bool so)
{
    return so ? BattleScriptConditionHolds() : fails();
}

/*
 * @routine C1:8FDA BattleConditionEnemyPresent
 * WHAT IT DOES: Condition 04: an enemy of a given kind is in the battle, or none is.
 * HOW: Operands: one that is not read, the kind, and 0 to ask whether one is there or anything else whether
 * not.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionEnemyPresent(void)
{
    u16 at = (u16)(rd16(script_place) + 2), i = 0;
    u8 kind;
    bool found;

    wr16(script_place, at);
    wr8(battle_work_second, rd8(battle_data_bank + at));
    wr8(battle_work_third, rd8(item_entry_1 + at));
    do {
        kind = rd8(who_stands + 3 + i);
        found = kind == rd8(battle_work_second);
        i++;
    } while (!found && LO(i) != rd8(enemies_counted));
    return holds_if(found == (rd8(battle_work_third) == 0));
}

/*
 * @routine C1:9013 BattleConditionFewEnemies
 * WHAT IT DOES: Condition 05: no more than a given number of enemies is left.
 * HOW: Enemies with any mark, such as those kept back, are not counted.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionFewEnemies(void)
{
    u16 at = rd16(script_place), i;
    u8 most;

    wr8(battle_work_second, rd8(item_entry_1 + at));
    wr16(battle_work_third, 0);
    for (i = 0; i < ENEMIES; i++) {
        if (rd8(who_stands + 3 + i) != NONE && rd8(enemy_place_flags + i) == 0) {
            inc8(battle_work_third);
        }
    }
    most = rd8(battle_work_second);
    return holds_if(most >= rd8(battle_work_third));
}

/* Whether the battle's clock has come to the time kept in the scratch places. */
static bool time_has_come(void)
{
    u8 now = rd8(battle_frames + 2), then = rd8(battle_work_third);

    if (now != then) {
        return now > then;
    }
    now = rd8(battle_frames + 1);
    then = rd8(saved_most_magic_points);
    if (now != then) {
        return now > then;
    }
    now = rd8(battle_frames);
    return now >= rd8(battle_work_second);
}

/*
 * @routine C1:9045 BattleConditionTime
 * WHAT IT DOES: Condition 06: the battle's clock shows a given time or later.
 * HOW: The operands are the clock's three bytes, the lowest first; they are compared from the highest down.
 * WAITS: no.
 * Entry: the script's position. Exit: A only its high byte, as it came or 0.
 */
u16 BattleConditionTime(u16 a)
{
    u16 at = rd16(script_place);

    wr8(battle_work_second, rd8(item_entry_1 + at));
    wr8(saved_most_magic_points, rd8(item_entry_2 + at));
    wr8(battle_work_third, rd8(item_entry_3 + at));
    if (!time_has_come()) {
        wr8(script_result, 1);
        return W(HI(a), 1);
    }
    return BattleScriptConditionHolds();
}

/*
 * @routine C1:9082 BattleConditionCounter
 * WHAT IT DOES: Condition 07: the enemy's own counter has reached a number, or has not gone past it.
 * HOW: Operands: the number; 1 to ask for no more than it, anything else for no less. The script's actions
 * count.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionCounter(void)
{
    enum { NO_MORE = 1 };
    u16 at = rd16(script_place);
    u8 way, count, number;

    wr8(battle_work_second, rd8(item_entry_1 + at));
    way = rd8(item_entry_2 + at);
    wr8(battle_work_third, way);
    at = rd8(script_enemy);
    count = rd8(script_counters + at);
    number = rd8(battle_work_second);
    return holds_if(way == NO_MORE ? count <= number : count >= number);
}

/*
 * @routine C1:95D6 BattleConditionAlwaysAgain
 * WHAT IT DOES: Condition 16: always true.
 * HOW: Goes on to the actions at once.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionAlwaysAgain(void)
{
    return BattleScriptConditionHolds();
}

/*
 * @routine C1:95DA BattleConditionChance
 * WHAT IT DOES: Condition 17: true with a given chance in a hundred.
 * HOW: A random number below 100 must be below the operand.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionChance(void)
{
    u16 at = rd16(script_place);
    u8 drawn;

    wr8(battle_work_first, rd8(item_entry_1 + at));
    drawn = LO(BattleRandomBetween(100, 0).a);
    return holds_if(drawn < rd8(battle_work_first));
}

/*
 * @routine C1:9652 BattleConditionAlwaysThird
 * WHAT IT DOES: Condition 19: always true.
 * HOW: Goes on to the actions at once.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionAlwaysThird(void)
{
    return BattleScriptConditionHolds();
}

/*
 * @routine C1:9656 BattleConditionOnlyKindLeft
 * WHAT IT DOES: Condition 1A: only enemies of a given kind are left, or there is another one too.
 * HOW: Operands: the kind; whether the enemy himself does not count as another one; what the answer is to
 * be when another one is found, anything but 0 for true. When there is none it is true only if the second
 * operand is 0. The enemy's number is also read at the start for nothing.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionOnlyKindLeft(void)
{
    u16 at = (u16)(rd16(script_place) + 1), i = 0;
    u8 kind;

    wr16(script_place, at);
    wr8(battle_work_second, rd8(battle_data_bank + at));
    wr8(battle_work_third, rd8(item_entry_1 + at));
    wr8(battle_work_fourth, rd8(item_entry_2 + at));
    (void)rd8(script_enemy);
    do {
        kind = rd8(who_stands + 3 + i);
        if (kind != NONE && kind != rd8(battle_work_second)) {
            if (rd8(battle_work_third) == 0 || LO(i) != rd8(script_enemy)) {
                return holds_if(rd8(battle_work_fourth) != 0);
            }
        }
        i++;
    } while (LO(i) != rd8(enemies_counted));
    return holds_if(rd8(battle_work_third) == 0);
}

/*
 * @routine C1:96A5 BattleConditionFewMembers
 * WHAT IT DOES: Condition 1B: no more than a given number of party members still stand.
 * HOW: Counts the three places and compares with one more than the operand.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionFewMembers(void)
{
    u16 at = (u16)(rd16(script_place) + 1), i;
    u8 standing = 0;

    wr16(script_place, at);
    wr8(battle_work_second, (u8)(rd8(battle_data_bank + at) + 1));
    for (i = 0; i < MEMBERS; i++) {
        if (rd8(who_stands + i) != NONE) {
            standing++;
        }
    }
    return holds_if(standing < rd8(battle_work_second));
}

/* What condition 1C would answer about the first candidate, if its answer were kept. */
static bool member_is_as_asked(void)
{
    u16 i;
    u8 candidate = rd8(chosen_targets);

    for (i = 0; i < MEMBERS; i++) {
        if (candidate == rd8(who_takes_part + i)) {
            if (rd8(battle_work_third) == 1) {
                return false;
            }
            if (rd8(battle_work_second) == 1) {
                return true;
            }
            return rd8(who_stands + i) != NONE;
        }
    }
    return rd8(battle_work_third) != 0;
}

/*
 * @routine C1:96D4 BattleConditionMemberNeverHolds
 * WHAT IT DOES: Condition 1C: looks whether a fighter is one of the party and still stands, but always
 * fails.
 * HOW: The candidate's number is looked for among the kinds of the three members. Two operands say whether
 * being there or being absent is asked, and whether he must stand. When the answer is true the actions are
 * prepared, but the routine then sets the failure mark all the same.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionMemberNeverHolds(void)
{
    u16 at;

    BattleTargetFromScript();
    if (rd8(chosen_count) == 0) {
        return fails();
    }
    at = (u16)(rd16(script_place) + 1);
    wr16(script_place, at);
    wr8(battle_work_second, rd8(battle_data_bank + at));
    wr8(battle_work_third, rd8(item_entry_1 + at));
    if (member_is_as_asked()) {
        BattleScriptConditionHolds();
    }
    return fails();
}

/*
 * @routine C1:9728 BattleConditionPlaceEmpty
 * WHAT IT DOES: Condition 1D: the place of a chosen fighter in the list of enemies is taken, or is empty.
 * HOW: Operands: the target choice, one that is not read, and 0 to ask whether it is taken or anything else
 * whether it is empty. The candidate's number counts from the first party member but is used on the list of
 * the enemies as it is, so the place looked at is three further on than his own.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionPlaceEmpty(void)
{
    u16 at, who;
    bool empty;

    BattleTargetFromScript();
    at = (u16)(rd16(script_place) + 2);
    wr16(script_place, at);
    wr8(battle_work_third, rd8(battle_data_bank + at));
    who = rd8(chosen_targets);
    empty = rd8(who_stands + 3 + who) == NONE;
    return holds_if(empty == (rd8(battle_work_third) != 0));
}

/*
 * @routine C1:975C BattleConditionNever
 * WHAT IT DOES: Condition 1E: prepares the actions and then fails all the same.
 * HOW: The failure mark is set after the actions have been looked at.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionNever(void)
{
    u16 a = BattleScriptConditionHolds();

    wr8(script_result, 1);
    return W(HI(a), 1);
}

/*
 * @routine C1:97AB BattleConditionStruckDown
 * WHAT IT DOES: Condition 20: the enemy himself has just been struck down. It starts the part for his last
 * action.
 * HOW: Looks at the mark that his picture is to go.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionStruckDown(void)
{
    u16 enemy = rd8(script_enemy);

    return holds_if(rd8(enemy_falls + enemy) != 0);
}

/*
 * @routine C1:97C0 BattleConditionMarked
 * WHAT IT DOES: Condition 21: the enemy himself has a mark, such as being kept back.
 * HOW: Any bit of his marks will do.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionMarked(void)
{
    u16 enemy = rd8(script_enemy);

    return holds_if(rd8(enemy_place_flags + enemy) != 0);
}

/*
 * @routine C1:97D5 BattleConditionWaitLength
 * WHAT IT DOES: Condition 22: the time a fighter waits between turns is as long as a number says, or
 * shorter.
 * HOW: Operands: the target choice; the number; 0 to ask for less than it, anything else for no less.
 * Whether the choice found anybody is not looked at.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionWaitLength(void)
{
    u16 at, who, a;
    u8 way, wait;
    bool shorter;

    BattleTargetFromScript();
    at = rd16(script_place);
    wr8(battle_work_second, rd8(item_entry_1 + at));
    way = rd8(item_entry_2 + at);
    wr8(saved_most_magic_points, way);
    who = rd8(chosen_targets);
    wait = rd8(usual_turn_waits + who);
    shorter = wait < rd8(battle_work_second);
    a = holds_if(shorter == (way == 0));
    wr8(saved_most_magic_points, 0);
    return a;
}
