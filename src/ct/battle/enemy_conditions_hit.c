/* Conditions of the enemies' scripts about the last hit an enemy took: by what sort of action, from whom,
   of what element. */
#include "ct.h"

/* The first byte of the note about a hit: the attacker, and in the high bits what he did. A technique
   has 40, and some techniques and attacks have the sort bit 10 as well. */
enum { ATTACKER = 0x0F, SORT_BIT = 0x10, ACTION = 0xF0, TECHNIQUE = 0x40, TECHNIQUE_WITH_SORT_BIT = 0x50 };

static u16 fails(void)
{
    wr8(script_result, 1);
    return 1;
}

/* Where the note about the last hit on the enemy whose script runs stands: 4 bytes for each. */
static u16 note_of_enemy(void)
{
    return (u8)(rd8(script_enemy) << 2);
}

/* The mark of the action an operand means. False if the operand is neither 0 nor 1. */
static bool note_action_asked(u8 operand)
{
    if (operand > 1) {
        return false;
    }
    wr8(battle_work_first, operand == 0 ? TECHNIQUE : TECHNIQUE_WITH_SORT_BIT);
    return true;
}

/*
 * @routine C1:942A BattleConditionHitByTechnique
 * WHAT IT DOES: Condition 11: the enemy was last hit by a technique.
 * HOW: Operands: 0 for a common technique, 1 for one that has the sort bit; the third turns the question
 * round.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionHitByTechnique(void)
{
    u16 at = rd16(script_place), note;
    bool other_way, same;

    wr8(battle_work_fighter, rd8(item_entry_3 + at));
    if (!note_action_asked(rd8(item_entry_1 + at))) {
        return fails();
    }
    note = note_of_enemy();
    other_way = rd8(battle_work_fighter) != 0;
    same = (rd8(last_attack_notes + 12 + note) & ACTION) == rd8(battle_work_first);
    if (same == other_way) {
        return fails();
    }
    return BattleScriptConditionHolds();
}

/*
 * @routine C1:9474 BattleConditionHitByNumber
 * WHAT IT DOES: Condition 12: the enemy was last hit by a certain technique.
 * HOW: Operands: 0 or 1 for the sort of technique as in condition 11, its number, and whether the question
 * is turned round. Turned round it is true only if both the sort and the number differ.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionHitByNumber(void)
{
    u16 at = rd16(script_place), note;
    bool other_way, same;

    wr8(battle_work_record, rd8(item_entry_3 + at));
    wr8(battle_work_fighter, rd8(item_entry_2 + at));
    if (!note_action_asked(rd8(item_entry_1 + at))) {
        return fails();
    }
    note = note_of_enemy();
    other_way = rd8(battle_work_record) != 0;
    same = (rd8(last_attack_notes + 12 + note) & ACTION) == rd8(battle_work_first);
    if (same == other_way) {
        return fails();
    }
    same = rd8(last_attack_notes + 13 + note) == rd8(battle_work_fighter);
    if (same == other_way) {
        return fails();
    }
    return BattleScriptConditionHolds();
}

/*
 * @routine C1:94D2 BattleConditionHitBySort
 * WHAT IT DOES: Condition 13: the action that last hit the enemy has the sort bit, or has not.
 * HOW: Operands: 0 or 1 for the bit; the third turns the question round.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionHitBySort(void)
{
    u16 at = rd16(script_place), note;
    bool other_way, differs;
    u8 v;

    wr8(battle_work_fighter, rd8(item_entry_3 + at));
    wr8(battle_work_first, (u8)((rd8(item_entry_1 + at) & 0x01) << 4));
    note = note_of_enemy();
    other_way = rd8(battle_work_fighter) != 0;
    v = rd8(last_attack_notes + 12 + note) & SORT_BIT;
    differs = v != rd8(battle_work_first);
    if (differs != other_way) {
        return fails();
    }
    return BattleScriptConditionHolds();
}

/* Whether somebody of the kind asked for made the hit. */
static bool attacker_is_kind(u8 note, u8 mask)
{
    u16 who = note & mask;
    u8 kind = rd8(who_takes_part + who);

    return kind == rd8(battle_work_first);
}

/*
 * @routine C1:9514 BattleConditionHitByKind
 * WHAT IT DOES: Condition 14: the enemy was last hit by a certain character, or by one from a fixed group
 * of three.
 * HOW: Operands: the kind; 0 to use it, anything else for the group, attackers 1, 2 and 5; the third turns
 * the question round. If the sort bit is set it is never true. Two slips: turned round, the kind of party
 * member 0 is compared, whoever hit; and for the group the third operand is compared with 1, 2 and 5 in
 * place of the attacker, so the question about the group is never true, and turned round always.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionHitByKind(void)
{
    u16 at = rd16(script_place), place;
    u8 note;

    wr8(battle_work_record, rd8(item_entry_3 + at));
    wr8(battle_work_fighter, rd8(item_entry_2 + at));
    wr8(battle_work_first, rd8(item_entry_1 + at));
    place = note_of_enemy();
    if (rd8(battle_work_fighter) == 0) {
        bool other_way = rd8(battle_work_record) != 0;

        note = rd8(last_attack_notes + 12 + place);
        if (note & SORT_BIT) {
            return fails();
        }
        if (attacker_is_kind(note, other_way ? 0 : ATTACKER) == other_way) {
            return fails();
        }
        return BattleScriptConditionHolds();
    }
    note = rd8(last_attack_notes + 12 + place);
    if (note & SORT_BIT) {
        return fails();
    }
    if (rd8(battle_work_record) == 0) {
        return fails();
    }
    return BattleScriptConditionHolds();
}

/*
 * @routine C1:959A BattleConditionHitByElement
 * WHAT IT DOES: Condition 15: the last hit was of the elements asked for.
 * HOW: Operands: the bits, all of which must be in the third byte of the note; the third turns the question
 * round.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionHitByElement(void)
{
    u16 at = rd16(script_place), note;
    bool other_way, has_all;
    u8 v;

    wr8(battle_work_record, rd8(item_entry_3 + at));
    wr8(battle_work_fighter, rd8(item_entry_1 + at));
    note = note_of_enemy();
    other_way = rd8(battle_work_record) != 0;
    v = rd8(last_attack_notes + 14 + note);
    v &= rd8(battle_work_fighter);
    has_all = v == rd8(battle_work_fighter);
    if (has_all == other_way) {
        return fails();
    }
    return BattleScriptConditionHolds();
}
