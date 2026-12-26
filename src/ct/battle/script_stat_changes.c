/*
 * Enemy script actions that change the enemy's own figures: alone, with a tech, or with fallen friends
 * returning.
 */
#include "ct.h"

enum { NONE = 0xFF, FIGHTERS = 11, FIRST_ENEMY = 3 };

/* How the turn goes on after an action ($B3B8). */
enum { GO_STRIKE = 0, GO_SHOW = 1, GO_NEXT = 2 };

/*
 * One pair of the script command: which byte of the fighter's record, and the change. A's high byte goes
 * along.
 */
static struct r_a16_c change_by_pair(u16 a, u16 record, u32 which, u32 change)
{
    u16 at = rd16(script_place);
    u8 v = rd8(which + at);

    wr16(battle_work_table, W(HI(a), v));
    at = rd16(script_place);
    v = rd8(change + at);
    wr8(battle_work_fifth, v);
    return BattleChangeStat(W(HI(a), v), record);
}

/* Shows the message kept from the command, if there is one. */
static u16 show_message(u16 a)
{
    u8 message = rd8(script_message);

    if (message != 0) {
        return BattleGfxEnemySpeechEntry(W(HI(a), message));
    }
    return W(HI(a), message);
}

/*
 * @routine C1:A188 BattleScriptChangeOwnStats
 * WHAT IT DOES: Script action 14: the enemy raises or lowers four of its own figures, with a message.
 * HOW: The command holds four pairs, a place in the fighter's record and a change, and the message's number
 * after them. The script then goes on to its next action.
 * WAITS: only as the message does.
 * Entry: the script's position. Exit: A's high byte as the message left it, else 0.
 */
u16 BattleScriptChangeOwnStats(void)
{
    u16 at = rd16(script_place);
    struct r_a16_c r;
    u16 record, a;

    wr8(script_message, rd8(battle_data_bank + 9 + at));
    record = rd16(fighter_record_places + (u8)(rd8(turn_actor) << 1));
    r = change_by_pair(0, record, item_entry_1, item_entry_2);
    r = change_by_pair(r.a, record, item_entry_3, item_entry_4);
    r = change_by_pair(r.a, record, battle_data_bank + 5, battle_data_bank + 6);
    r = change_by_pair(r.a, record, tech_name_last_letter, battle_data_bank + 8);
    a = show_message(r.a);
    wr8(script_next_step, GO_NEXT);
    return W(HI(a), GO_NEXT);
}

/* The next byte of the script names a partner of a tech: 0 for none. The chosen target is kept meanwhile. */
static struct r_a16_c choose_partner(struct r_a16_c r, u32 partner)
{
    u16 at = (u16)(rd16(script_place) + 1);

    if (rd8(battle_data_bank + at) != 0) {
        wr8(battle_work_fifth, rd8(chosen_targets));
        r = BattleTargetFromScript();
        wr8(partner, rd8(chosen_targets));
        wr8(chosen_targets, rd8(battle_work_fifth));
    } else {
        at = (u16)(rd16(script_place) + 1);
        wr16(script_place, at);
        r.a = W(HI(r.a), 0);
    }
    return r;
}

/*
 * @routine C1:A20B BattleScriptTechAndChangeOwnStats
 * WHAT IT DOES: Script action 15: the enemy uses a tech, and five of its own figures change with it.
 * HOW: The five pairs of the command are carried out first. Then the tech's number is read, the target is the
 * one kept for this enemy, and up to two partners are chosen by the next two bytes. If the choice of targets
 * fails, the failure mark becomes 2 and nothing is struck; the changes stay all the same.
 * WAITS: only as the message does.
 * Entry: A's high byte goes into the word that keeps the message. Exit: A's high byte as the last call left
 * it.
 */
u16 BattleScriptTechAndChangeOwnStats(u16 a)
{
    enum { ACTION_TECH = 2, FAILED = 2 };
    u16 at = rd16(script_place);
    struct r_a16_c r;
    u16 record, i;
    u8 v;

    wr16(script_message, W(HI(a), rd8(battle_data_bank + 15 + at)));
    record = rd16(fighter_record_places + (u8)(rd8(turn_actor) << 1));
    r = change_by_pair(0, record, battle_data_bank + 5, battle_data_bank + 6);
    r = change_by_pair(r.a, record, tech_name_last_letter, battle_data_bank + 8);
    r = change_by_pair(r.a, record, battle_data_bank + 9, battle_data_bank + 10);
    r = change_by_pair(r.a, record, battle_data_bank + 11, battle_data_bank + 12);
    r = change_by_pair(r.a, record, battle_data_bank + 13, battle_data_bank + 14);

    clear8(attack_marks, 0x02);
    at = (u16)(rd16(script_place) + 1);
    wr16(script_place, at);
    v = rd8(battle_data_bank + at);
    wr8(battle_work_table, v);
    wr8(script_action_number, v);
    wr8(turn_action, v);
    at = (u16)(rd16(script_place) + 1);
    wr16(script_place, at);
    v = rd8(acting_enemy);
    v = rd8(script_places + v);
    wr8(chosen_targets, v);
    wr8(turn_targets, v);
    wr8(targets_left, 1);
    wr8(chosen_count, 1);
    wr8(action_partners, NONE);
    wr8(action_partners + 1, NONE);
    r.a = NONE;
    r = choose_partner(r, action_partners);
    r = choose_partner(r, action_partners + 1);
    v = rd8(action_partners);
    wr8(tech_characters + 1, rd8(who_stands + W(HI(r.a), v)));
    v = rd8(action_partners + 1);
    wr8(tech_characters + 2, rd8(who_stands + W(HI(r.a), v)));
    wr8(chosen_target, rd8(chosen_targets));
    a = BattleChooseActionTargets(r.c);
    if (rd8(action_failed) != 0) {
        wr8(script_result, FAILED);
    } else {
        wr8(script_action_kind, ACTION_TECH);
        for (i = 0; i < FIGHTERS; i++) {
            wr8(chosen_targets + i, rd8(turn_targets + i));
        }
        wr8(chosen_count, rd8(targets_left));
        r.c = rd8(turn_targets) >= FIRST_ENEMY;
        if (!r.c) {
            wr8(party_may_answer, 1);
        }
        r = BattleOrderMainTarget(r.c);
        r = BattleOrderOtherTargets(r.c);
        BattleNoteEnemyTechnique(r.a, r.c);
        BattleNoteEnemyAction(rd8(acting_enemy));
        a = show_message(BattleActionReachCode());
    }
    wr8(script_next_step, GO_STRIKE);
    return W(HI(a), GO_STRIKE);
}

/*
 * @routine C1:A396 BattleScriptRaiseFriends
 * WHAT IT DOES: Script action 16: fallen enemies come back, and four of the enemy's own figures are set.
 * HOW: The command gives how much HP they come back with, the picture to show, and the message; the services
 * routine does the work and leaves the list of those who came back, of which the target bits are made.
 * WAITS: only as the message does.
 * Entry: A's high byte goes into the word that keeps the picture. Exit: A's high byte as the last call left
 * it.
 */
u16 BattleScriptRaiseFriends(u16 a)
{
    u16 at = rd16(script_place);
    struct r_a16_c r;

    wr8(battle_work_table, rd8(item_entry_1 + at));
    at = rd16(script_place);
    wr16(battle_work_sixth, W(HI(a), rd8(item_entry_2 + at)));
    at = rd16(script_place);
    wr8(script_message, rd8(battle_data_bank + 11 + at));
    BattleTargetClearLists();
    BattleEnemyBringsBack();
    r = BattleOrderMainTarget(true);
    r = BattleOrderOtherTargets(r.c);
    a = show_message(r.a);
    wr8(script_next_step, GO_SHOW);
    return W(HI(a), GO_SHOW);
}

/*
 * @routine C1:A3D1 BattleChangeStat
 * WHAT IT DOES: Raises or lowers one byte of a fighter's record, within limits.
 * HOW: With bit 7 of the change set, the rest is taken off and stops at 0; else the change is added and stops
 * at 255.
 * WAITS: no.
 * Entry: y the record; the byte's place in it and the change stand in the scratch places. Exit: A, whose high
 * byte is as it was or 0, and the carry of the sum.
 */
struct r_a16_c BattleChangeStat(u16 a, u16 y)
{
    u8 change = rd8(battle_work_fifth);
    struct r_a16_c r;
    u8 v;

    if (change & 0x80) {
        wr8(battle_work_fifth, change & 0x7F);
        v = rd8(AT(0x7E, rd16(battle_work_table)) + y);
        r.c = v >= rd8(battle_work_fifth);
        v = (u8)(v - rd8(battle_work_fifth));
        if (!r.c && (v & 0x80)) {
            a = 0;
            v = 0;
        }
    } else {
        u16 sum = (u16)(change + rd8(AT(0x7E, rd16(battle_work_table)) + y));

        r.c = sum > 0xFF;
        v = r.c ? 0xFF : (u8)sum;
    }
    wr8(AT(0x7E, rd16(battle_work_table)) + y, v);
    r.a = W(HI(a), v);
    return r;
}
