/* Conditions of the enemies' scripts that look for a fighter: low HP, a state, a kind, a value in his
   record. */
#include "ct.h"

enum { NONE = 0xFF, ENEMIES = 8 };

/* Marks a candidate for whom the condition is true. */
enum { MARKED = 0x80 };

static u16 fails(void)
{
    wr8(script_result, 1);
    return 1;
}

/* Where the record of a candidate starts, less the 3 bytes that all places in the lists of records are off
   by. */
static u16 record_of_candidate(u16 i)
{
    u16 who = rd8(chosen_targets + i);

    return rd16(fighter_record_places + (u16)(who << 1));
}

/* Moves the script's position on by one and hands back the byte there. */
static u8 next_operand(void)
{
    u16 at = (u16)(rd16(script_place) + 1);

    wr16(script_place, at);
    return rd8(battle_data_bank + at);
}

/* Takes one of the marked candidates and keeps him for the action. */
static u16 take_marked(u8 count)
{
    BattleTargetTakeMarked(count);
    if (rd8(script_result) != 0) {
        return fails();
    }
    BattleRememberScriptTarget();
    return BattleScriptConditionHolds();
}

/*
 * @routine C1:8EA7 BattleConditionAlways
 * WHAT IT DOES: Condition 00: always true.
 * HOW: Goes on to the actions at once.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionAlways(void)
{
    return BattleScriptConditionHolds();
}

/*
 * @routine C1:8EAB BattleConditionHalfLife
 * WHAT IT DOES: Condition 01: one of the candidates has half of his most HP left, or less.
 * HOW: The candidates come from the script's target choice. Those for whom it is true are marked and one of
 * them is kept. A word is read where the byte with the mark of the fallen lies, so the test meets the next
 * byte's bit 7: fighters who are stopped are passed over, not those who are down. With no candidates at all
 * the routine leaves without setting the failure mark, and nothing is prepared.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionHalfLife(void)
{
    enum { STOPPED = 0x8000 };
    u16 i, record, points, half;
    u8 count;

    BattleTargetFromScript();
    if (rd8(chosen_count) == 0) {
        return 0;
    }
    wr16(enemy_tested, 0);
    wr16(battle_work_third, 0);
    do {
        i = rd16(enemy_tested);
        record = (u8)(rd8(chosen_targets + i) << 1);
        record = rd16(fighter_record_places + record);
        if (!(rd16(saved_states + record) & STOPPED)) {
            points = rd16(battle_work_fighter + 1 + record);
            wr16(battle_work_second, points);
            half = rd16(saved_most_hit_points + record) >> 1;
            if (half >= rd16(battle_work_second)) {
                i = rd16(enemy_tested);
                set8(chosen_targets + i, MARKED);
                inc8(battle_work_third);
            }
        }
        inc8(enemy_tested);
        count = rd8(enemy_tested);
    } while (count < rd8(chosen_count));
    count = rd8(battle_work_third);
    wr8(chosen_count, count);
    BattleTargetTakeMarked(count);
    if (rd8(script_result) != 0) {
        return 0;
    }
    BattleRememberScriptTarget();
    return BattleScriptConditionHolds();
}

/*
 * @routine C1:8F11 BattleConditionInState
 * WHAT IT DOES: Condition 02: one of the party's members, or one of the enemies, is in the states asked
 * for.
 * HOW: Operands: 0 for target choice 1, anything else for target choice 16; which of the state bytes; the
 * bits, all of which must be set. Those for whom it is true are marked and one of them is kept.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionInState(void)
{
    enum { CHOICE_PARTY = 0x01, CHOICE_ENEMIES = 0x16 };
    u16 at, i, place;
    u8 choice, v;

    wr16(battle_work_record, 0);
    wr16(battle_work_item, 0);
    at = rd16(script_place);
    wr8(battle_work_second, rd8(item_entry_1 + at));
    wr8(battle_work_fighter, rd8(item_entry_3 + at));
    wr16(battle_work_first, rd8(item_entry_2 + at));
    BattleTargetClearLists();
    choice = (u8)(rd8(battle_work_second) + 1);
    BattleTargetByNumber(choice == 1 ? CHOICE_PARTY : CHOICE_ENEMIES);
    do {
        i = rd16(battle_work_record);
        place = (u16)(rd8(chosen_targets + i) << 7);
        place += rd16(battle_work_first);
        v = rd8(fighter_down_state + place);
        v &= rd8(battle_work_fighter);
        if (v == rd8(battle_work_fighter)) {
            inc8(battle_work_item);
            i = rd16(battle_work_record);
            set8(chosen_targets + i, MARKED);
        }
        inc8(battle_work_record);
        v = rd8(battle_work_record);
    } while (v < rd8(chosen_count));
    v = rd8(battle_work_item);
    if (v == 0) {
        return fails();
    }
    wr8(chosen_count, v);
    return take_marked(v);
}

/*
 * @routine C1:8F87 BattleConditionIsKind
 * WHAT IT DOES: Condition 03: one of the candidates is of a given kind: a certain character or sort of enemy.
 * HOW: Operands: the target choice, the kind. Those for whom it is true are marked and one of them is kept.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionIsKind(void)
{
    u16 i = 0, who;
    u8 v;

    BattleTargetFromScript();
    if (rd8(chosen_count) == 0) {
        return fails();
    }
    wr8(battle_work_second, next_operand());
    wr16(battle_work_item, 0);
    do {
        who = rd8(chosen_targets + i);
        v = rd8(who_stands + who);
        if (v == rd8(battle_work_second)) {
            inc8(battle_work_item);
            set8(chosen_targets + i, MARKED);
        }
        i++;
    } while (LO(i) != rd8(chosen_count));
    v = rd8(battle_work_item);
    if (v == 0) {
        return fails();
    }
    wr8(chosen_count, v);
    return take_marked(v);
}

/*
 * @routine C1:90BE BattleConditionPointsAtMost
 * WHAT IT DOES: Condition 08: one of the candidates has no more than a given number of HP left.
 * HOW: Operands: the target choice, the number as a word. Those for whom it is true are marked, and one is
 * kept.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionPointsAtMost(void)
{
    u16 at, i, points;
    u8 count;

    BattleTargetFromScript();
    if (rd8(chosen_count) == 0) {
        return fails();
    }
    at = (u16)(rd16(script_place) + 1);
    wr16(script_place, at);
    wr8(battle_work_second, rd8(battle_data_bank + at));
    wr8(saved_most_magic_points, rd8(item_entry_1 + at));
    wr16(battle_work_third, 0);
    wr16(battle_work_fourth, 0);
    do {
        points = rd16(battle_work_fighter + 1 + record_of_candidate(rd16(battle_work_third)));
        if (points <= rd16(battle_work_second)) {
            i = rd16(battle_work_third);
            set8(chosen_targets + i, MARKED);
            inc8(battle_work_fourth);
        }
        inc8(battle_work_third);
        count = rd8(battle_work_third);
    } while (count < rd8(chosen_count));
    wr8(saved_most_magic_points, 0);
    count = rd8(battle_work_fourth);
    if (count == 0) {
        return fails();
    }
    wr8(chosen_count, count);
    return take_marked(count);
}

/* Reads the two operands of a comparison with a byte of the candidates' records: which byte, and the
   number. */
static void read_byte_operands(void)
{
    wr8(battle_work_third, next_operand());
    wr8(saved_strength, 0);
    wr8(battle_work_second, next_operand());
}

/* The byte in question of a candidate's record. */
static u8 record_byte(u16 i)
{
    u16 record = record_of_candidate(i);

    return rd8(AT(0x7E, rd16(battle_work_third)) + record);
}

/*
 * @routine C1:9130 BattleConditionByteAtLeast
 * WHAT IT DOES: Condition 09: a byte in the record of one of the candidates is not below a number.
 * HOW: Operands: the target choice, which byte, the number. The first candidate for whom it is true ends
 * the search, but he is not marked as the other conditions do. So the choice that follows finds nobody
 * among several candidates and the condition fails; with a single one it takes party member 1.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionByteAtLeast(void)
{
    u16 i = 0;
    u8 v;

    BattleTargetFromScript();
    if (rd8(chosen_count) == 0) {
        return fails();
    }
    read_byte_operands();
    wr16(battle_work_table, 0);
    do {
        v = record_byte(i);
        if (v >= rd8(battle_work_second)) {
            return take_marked(v);
        }
        inc8(battle_work_table);
        i = rd16(battle_work_table);
        v = rd8(battle_work_table);
    } while (v < rd8(chosen_count));
    return fails();
}

/* Of several candidates the first whose number comes in the battle's shuffled order is put in front. */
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
 * @routine C1:918E BattleConditionByteHasBit
 * WHAT IT DOES: Condition 0A: a byte in the record of a candidate has one of the given bits set.
 * HOW: Operands: the target choice, which byte, the bits. Of several candidates one is drawn with the
 * shuffled order of the enemies. That order holds the numbers 0 to 7 of the enemies while the candidates
 * are numbered with the party in front, so the last three enemies are never drawn.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionByteHasBit(void)
{
    u8 count, bits;

    BattleTargetFromScript();
    count = rd8(chosen_count);
    if (count == 0) {
        return fails();
    }
    if (count != 1 && !take_by_shuffled_order()) {
        return fails();
    }
    wr8(battle_work_third, next_operand());
    wr8(saved_strength, 0);
    wr8(battle_work_second, record_byte(0));
    bits = next_operand();
    if (!(bits & rd8(battle_work_second))) {
        return fails();
    }
    return BattleScriptConditionHolds();
}

/*
 * @routine C1:91F9 BattleConditionByteAtMost
 * WHAT IT DOES: Condition 0B: a byte in the record of one of the candidates is not above a number.
 * HOW: As condition 09 with the comparison turned round, and with the same slip: the candidate found is not
 * marked.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionByteAtMost(void)
{
    u16 i = 0;
    u8 v;

    wr8(battle_work_third, 0);
    wr8(saved_strength, 0);
    BattleTargetFromScript();
    if (rd8(chosen_count) == 0) {
        return fails();
    }
    read_byte_operands();
    wr16(battle_work_table, 0);
    do {
        v = record_byte(i);
        if (v <= rd8(battle_work_second)) {
            return take_marked(v);
        }
        inc8(battle_work_table);
        i = rd16(battle_work_table);
        v = rd8(battle_work_table);
    } while (v < rd8(chosen_count));
    return fails();
}

/*
 * @routine C1:95FA BattleConditionByteIs
 * WHAT IT DOES: Conditions 18 and 23 to 28: a byte in the record of one of the candidates is a given
 * number.
 * HOW: Operands: the number, the target choice, which byte. The candidate found is not marked, as in
 * condition 09. After the first candidate the list is read with twice the last one's number instead of the
 * next place. The high byte of the place in the record is not set and is what was there.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleConditionByteIs(void)
{
    u16 at, i = 0, record;
    u8 v;

    wr8(battle_work_second, next_operand());
    BattleTargetFromScript();
    if (rd8(chosen_count) == 0) {
        return fails();
    }
    at = rd16(script_place);
    wr8(battle_work_third, rd8(item_entry_1 + at));
    wr16(battle_work_table, 0);
    do {
        i = (u16)(rd8(chosen_targets + i) << 1);
        record = rd16(fighter_record_places + i);
        v = rd8(AT(0x7E, rd16(battle_work_third)) + record);
        if (v == rd8(battle_work_second)) {
            return take_marked(v);
        }
        inc8(battle_work_table);
        v = rd8(battle_work_table);
    } while (v < rd8(chosen_count));
    return fails();
}
