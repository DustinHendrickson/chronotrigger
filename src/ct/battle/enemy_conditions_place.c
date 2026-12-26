/* Conditions of the enemies' scripts about where the fighters stand: the battle display answers them. */
#include "ct.h"

enum { MEMBERS = 3 };

/* The display's service for questions about places, and the questions. The answer is 0 or 255. */
enum { DISPLAY_ASK = 5 };
enum question {
    ASK_FURTHER_THAN_32 = 4,
    ASK_OTHER_HEIGHT = 5,
    ASK_BELOW = 6,
    ASK_WAY_TO = 8,
    ASK_UPPER_HALF = 9,
    ASK_LOWER_HALF = 10,
    ASK_LEFT_PART = 11,
    ASK_RIGHT_PART = 12,
    ASK_FURTHER_THAN_48 = 14
};

static u16 fails(void)
{
    wr8(script_result, 1);
    return 1;
}

/* The enemy whose script runs, numbered with the party in front. */
static u8 asking_enemy(void)
{
    return (u8)(rd8(script_enemy) + MEMBERS);
}

/* The first operand after the target choice says which answer is wanted: 0 for 0, anything else for 255. */
static bool answer_is_wanted(void)
{
    u16 at = rd16(script_place);
    u8 want_set = rd8(item_entry_1 + at);

    return (rd8(distance_answer) == 0) == (want_set == 0);
}

/* Asks one question about the enemy and the first candidate. */
static u16 ask_about_first(enum question question)
{
    BattleTargetFromScript();
    if (rd8(chosen_count) == 0) {
        return fails();
    }
    wr8(distance_asker, asking_enemy());
    wr8(distance_question, (u8)question);
    wr8(distance_other, rd8(chosen_targets));
    BattleGfxServiceEntry(DISPLAY_ASK);
    if (!answer_is_wanted()) {
        return fails();
    }
    wr8(chosen_count, 1);
    return BattleScriptConditionHolds();
}

/* Asks the same question about each candidate, marks those with the answer 0 and takes one of them. */
static u16 ask_about_all(void)
{
    u16 i;
    u8 v;

    wr16(battle_work_third, 0);
    wr16(battle_work_fourth, 0);
    do {
        i = rd16(battle_work_third);
        v = rd8(chosen_targets + i);
        if (v != rd8(battle_work_table)) {
            wr8(distance_other, v);
            BattleGfxServiceEntry(DISPLAY_ASK);
            if (rd8(distance_answer) == 0) {
                i = rd16(battle_work_third);
                set8(chosen_targets + i, 0x80);
                inc8(battle_work_fourth);
            }
        }
        inc8(battle_work_third);
        v = rd8(battle_work_third);
    } while (v < rd8(chosen_count));
    v = rd8(battle_work_fourth);
    wr8(chosen_count, v);
    BattleTargetTakeMarked(v);
    if (rd8(script_result) != 0 || !answer_is_wanted()) {
        return 0;
    }
    return BattleScriptConditionHolds();
}

/*
 * @routine C1:925D BattleConditionWithin32
 * WHAT IT DOES: Condition 0C: the enemy and the first candidate are no more than 32 dots apart, or are
 * further apart.
 * HOW: Operands: the target choice; 0 to ask whether they are near, anything else whether they are not.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionWithin32(void)
{
    return ask_about_first(ASK_FURTHER_THAN_32);
}

/*
 * @routine C1:92A3 BattleConditionSameHeight
 * WHAT IT DOES: Condition 0D: somebody stands at the enemy's own height on the field, give or take 32 dots.
 * HOW: Every candidate but the enemy himself is looked at. Those for whom it is so are marked and one of
 * them is taken. Then the answer about the last one looked at is held alone against the operand. When that
 * does not fit, or when there are no candidates, the routine leaves without setting the failure mark, and
 * nothing is prepared.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionSameHeight(void)
{
    u8 enemy;

    BattleTargetFromScript();
    if (rd8(chosen_count) == 0) {
        return 0;
    }
    enemy = asking_enemy();
    wr8(distance_asker, enemy);
    wr8(battle_work_table, enemy);
    wr8(saved_accuracy, 0);
    wr8(distance_question, ASK_OTHER_HEIGHT);
    return ask_about_all();
}

/*
 * @routine C1:9314 BattleConditionDirection
 * WHAT IT DOES: Condition 0E: somebody stands below the enemy, or to the right of him.
 * HOW: The third operand picks which: 0 for below, 1 for the right. The rest is as in condition 0D, with
 * the same gaps in the failure mark.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionDirection(void)
{
    u16 at;
    u8 enemy;

    BattleTargetFromScript();
    if (rd8(chosen_count) == 0) {
        return 0;
    }
    at = rd16(script_place);
    wr8(distance_question, (u8)(rd8(item_entry_2 + at) + ASK_BELOW));
    enemy = asking_enemy();
    wr8(distance_asker, enemy);
    wr8(battle_work_table, enemy);
    wr8(saved_accuracy, 0);
    return ask_about_all();
}

/*
 * @routine C1:938D BattleConditionWayFree
 * WHAT IT DOES: Condition 0F: the straight way from the enemy to the first candidate is free, or is not.
 * HOW: Operands: the target choice; 0 to ask for a free way; a number that is passed on four times and with
 * bit 0 set, which makes the display look out for other fighters too.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionWayFree(void)
{
    u16 at;
    u8 v;

    BattleTargetFromScript();
    if (rd8(chosen_count) == 0) {
        return fails();
    }
    wr8(distance_asker, asking_enemy());
    wr8(distance_other, rd8(chosen_targets));
    wr8(distance_question, ASK_WAY_TO);
    wr8(battle_work_table, 1);
    at = rd16(script_place);
    v = (u8)(rd8(item_entry_2 + at) << 2);
    v |= rd8(battle_work_table);
    wr8(distance_way_switches, v);
    wr8(distance_answer, DISPLAY_ASK);
    BattleGfxServiceEntry(DISPLAY_ASK);
    if (!answer_is_wanted()) {
        return fails();
    }
    return BattleScriptConditionHolds();
}

/*
 * @routine C1:93E6 BattleConditionOwnPlace
 * WHAT IT DOES: Condition 10: the enemy himself stands in a certain part of the field.
 * HOW: The third operand picks up and down or left and right, the second the side. Each question is asked
 * for the opposite side and must be answered with 0: with 0 and 0 he stands in the lower half, with 1 and 0
 * in the upper half, with 1 and 1 in the right third, with 0 and 1 in the left third.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionOwnPlace(u16 a)
{
    u16 at = rd16(script_place);
    enum question question;

    if (rd8(item_entry_3 + at) != 0) {
        question = rd8(item_entry_2 + at) != 0 ? ASK_LEFT_PART : ASK_RIGHT_PART;
    } else {
        question = rd8(item_entry_2 + at) != 0 ? ASK_LOWER_HALF : ASK_UPPER_HALF;
    }
    wr8(distance_question, (u8)question);
    wr8(distance_asker, asking_enemy());
    a = BattleGfxServiceEntry(W(HI(a), DISPLAY_ASK)).a;
    if (rd8(distance_answer) != 0) {
        wr8(script_result, 1);
        return W(HI(a), 1);
    }
    return BattleScriptConditionHolds();
}

/*
 * @routine C1:9765 BattleConditionWithin48
 * WHAT IT DOES: Condition 1F: the enemy and the first candidate are no more than 48 dots apart, or are
 * further apart.
 * HOW: Operands: the target choice; 0 to ask whether they are near, anything else whether they are not.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionWithin48(void)
{
    return ask_about_first(ASK_FURTHER_THAN_48);
}
