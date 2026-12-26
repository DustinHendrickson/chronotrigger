/* Emptying the battle's memory: all of it at the start, and single lists again and again. */
#include "ct.h"

static void fill(u32 first, u16 count, u8 value)
{
    u16 i;
    for (i = 0; i < count; i++) {
        wr8(first + i, value);
    }
}

/*
 * @routine FD:A982 BattleClearMemory
 * WHAT IT DOES: Empties the memory the battle's rules work in, before anything else.
 * HOW: From the list of targets to the last of the battle's bytes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleClearMemory(void)
{
    u16 at;
    for (at = PTR(points_in_hand); at < 0xB3F5; at++) {
        wr8(battle_work_first + at, 0);
    }
}

/*
 * @routine FD:ACEE BattleClearShownResults
 * WHAT IT DOES: Empties the list of numbers shown over the fighters.
 * HOW: Four pages of 44 bytes, and the page in hand is the first again.
 * WAITS: no.
 * Entry: nothing. Exit: A only its high byte.
 */
u16 BattleClearShownResults(void)
{
    wr8(shown_page, 0);
    fill(shown_points, 0x00B0, 0);
    return 0;
}

/*
 * @routine FD:ACFD BattleClearResults
 * WHAT IT DOES: Empties the battle's own list of losses and gains.
 * HOW: Three parts of 44 bytes.
 * WAITS: no.
 * Entry: nothing. Exit: A only its high byte; the carry set.
 */
struct r_a16_c BattleClearResults(void)
{
    struct r_a16_c r = { 0, true };

    fill(fighter_point_changes, 0x0084, 0);
    return r;
}

/*
 * @routine FD:AD09 BattleClearCommandLists
 * WHAT IT DOES: Marks every place in the lists of the party's techniques as empty.
 * HOW: 420 bytes of 255.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleClearCommandLists(void)
{
    fill(technique_menu_records, 0x01A4, 0xFF);
}

/*
 * @routine FD:B732 BattleClearCounters
 * WHAT IT DOES: Sets the marks, spoils and lists of a battle to their first values.
 * HOW: Most to 0, lists of fighters to 255. Two lists for the enemies are filled twice; the second time
 * counts.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleClearCounters(void)
{
    u16 i;

    wr16(attack_number_1, 0);
    wr16(attack_number_2, 0);
    wr16(attack_number_3, 0);
    wr16(added_effect_value_1, 0);
    wr16(added_effect_value_2, 0);
    wr16(added_effect_kept, 0);
    wr16(timers_held, 0);
    wr8(attack_marks, 0);
    wr8(script_spare_mark, 0);
    wr8(chosen_count, 0);
    wr8(answers_due, 0);
    wr8(party_may_answer, 0);
    wr16(spoils_experience, 0);
    wr16(spoils_money, 0);
    wr16(spoils_technique_points, 0);
    wr8(spoils_technique_points + 2, 0);
    wr8(spoils_to_tell, 0);
    wr16(member_level_news, 0);
    wr16(member_level_news + 2, 0);
    wr16(member_tech_news + 1, 0);
    fill(attack_note, 0x30, 0);
    fill(spoils_items, 6, 0);
    for (i = 0; i < 8; i++) {
        wr8(script_part_numbers + i, 0);
        wr8(enemy_script_parts_begun + i, 0xFF);
    }
    for (i = 0; i < 11; i++) {
        wr8(chosen_targets + i, 0xFF);
        wr8(script_target_remembered + i, 0xFF);
    }
    wr8(any_enemy_falls, 0);
    for (i = 0; i < 8; i++) {
        wr8(enemy_script_ready + i, 0);
        wr8(enemy_falls + i, 0);
        wr8(enemy_gone_marks + i, 0);
        wr8(script_counters + i, 0);
        wr8(enemy_spare_marks + i, 0);
    }
    wr8(points_kind, 0);
    fill(member_techniques_new, 0x18, 0xFF);
    wr8(pair_techniques_place, 0);
    wr8(triple_technique_new, 0);
    wr8(next_menu_member, 3);
    for (i = 0; i < 8; i++) {
        wr8(script_part_numbers + i, 0xFF);
        wr8(enemy_script_parts_begun + i, 0xFF);
    }
    wr8(member_menu_entries + 5, 0xFF);
    wr8(member_menu_entries + 12, 0xFF);
    wr8(member_menu_entries + 19, 0xFF);
}
