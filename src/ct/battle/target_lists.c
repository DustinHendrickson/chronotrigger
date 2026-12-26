/*
 * The list of an action's targets: made from a script's choice, kept for the enemy's turn, turned into bits.
 */
#include "ct.h"

enum { NONE = 0xFF, FIGHTERS = 11, FIRST_ENEMY = 3, ENEMIES = 8 };

/* The battle services asked here. */
enum { SERVICE_SHOW_ACTION = 4, SERVICE_FALL = 6 };

/*
 * @routine C1:AC14 BattleTargetFromScript
 * WHAT IT DOES: Reads the next byte of an enemy's script and makes the list of targets it asks for.
 * HOW: Both lists are emptied first. With bit 7 set the byte means the fighter remembered from before, else
 * it is the number of a target choice.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0 and the carry set, from the loops over the lists.
 */
struct r_a16_c BattleTargetFromScript(void)
{
    struct r_a16_c r = BattleTargetClearLists();
    u16 at = (u16)(rd16(script_place) + 1);
    u8 choice;

    wr16(script_place, at);
    choice = rd8(battle_data_bank + at);
    if (!(choice & 0x80)) {
        return BattleTargetByNumber(W(HI(r.a), choice));
    }
    r.a = W(HI(r.a), rd8(script_target_remembered));
    wr8(chosen_targets, LO(r.a));
    BattleTargetRememberFirst();
    return r;
}

/*
 * @routine C1:AC2C BattleTargetByNumber
 * WHAT IT DOES: Carries out one target choice and keeps the list for the turn.
 * HOW: Twice the number picks the routine; the list it made is copied beside.
 * WAITS: no.
 * Entry: A the number of the choice. Exit: A's high byte 0, carry set.
 */
struct r_a16_c BattleTargetByNumber(u16 a)
{
    u16 index = W(HI(a), LO(a) << 1), i;
    struct r_a16_c r;

    BattleTargetChoice(index, index);
    for (i = 0; i < FIGHTERS; i++) {
        wr8(turn_targets + i, rd8(chosen_targets + i));
    }
    BattleTargetRememberFirst();
    r.a = 0;
    r.c = true;
    return r;
}

/*
 * @routine C1:AC3F BattleTargetRememberFirst
 * WHAT IT DOES: Notes the first target as the one the tech's own choice starts from.
 * HOW: Copies one byte.
 * WAITS: no.
 * Entry: the list. Exit: nothing.
 */
void BattleTargetRememberFirst(void)
{
    wr8(chosen_target, rd8(chosen_targets));
}

/*
 * @routine C1:AC46 BattleTargetClearLists
 * WHAT IT DOES: Empties the list of targets and its copy for the turn.
 * HOW: 255 in all 11 places of both.
 * WAITS: no.
 * Entry: nothing. Exit: A 255 with high byte 0, carry set.
 */
struct r_a16_c BattleTargetClearLists(void)
{
    struct r_a16_c r = { NONE, true };
    u16 i;

    for (i = 0; i < FIGHTERS; i++) {
        wr8(chosen_targets + i, NONE);
        wr8(turn_targets + i, NONE);
    }
    return r;
}

/*
 * @routine C1:AC57 BattleShowActionAndSettle
 * WHAT IT DOES: Plays an action on the screen, then takes the damage it did from everybody's HP and MP.
 * HOW: The battle display's service, then the settling of the damage tables.
 * WAITS: until the picture of the action is over.
 * Entry: A's high byte goes on to the display. Exit: A and carry as the settling left them.
 */
struct r_a16_c BattleShowActionAndSettle(u16 a)
{
    BattleShowAction(a);
    return BattleSettleDamage();
}

/*
 * @routine C1:AC5E BattleShowEnemiesFall
 * WHAT IT DOES: Shows those enemies fall who were marked for it.
 * HOW: Each marked place gets the mark that its picture goes; the display's service is not asked while bit 5
 * of the battle's switches is set. The common mark is taken back at the end.
 * WAITS: as long as the display's service does.
 * Entry: the marks. Exit: nothing.
 */
void BattleShowEnemiesFall(void)
{
    u16 i;

    if (rd8(any_enemy_falls) != 0) {
        for (i = 0; i < ENEMIES; i++) {
            if (rd8(enemy_falls + i) != 0) {
                wr8(enemy_gone_marks + i, 1);
            }
        }
        if (!(rd8(battle_setup_flags) & 0x20)) {
            BattleGfxServiceEntry(SERVICE_FALL);
        }
    }
    wr8(any_enemy_falls, 0);
}

/*
 * @routine C1:AC85 BattleSettleDamage
 * WHAT IT DOES: Takes the damage that stands in the tables from the fighters' HP and MP.
 * HOW: Calls the routine that does it.
 * WAITS: no.
 * Entry: the tables. Exit: A and carry as that routine left them.
 */
struct r_a16_c BattleSettleDamage(void)
{
    return BattleEnterPoints();
}

/*
 * @routine C1:AC89 BattleNoteEnemyAction
 * WHAT IT DOES: Writes down what an enemy did, in the four bytes each target keeps of its last attacker.
 * HOW: The first byte is the enemy's number as a fighter, with bit 7 for a plain attack (action 1) and bit 6
 * for a tech (action 2); the second is the tech's number. Other actions leave the second byte as it is.
 * WAITS: no.
 * Entry: a the enemy's number; the tech's number in the scratch place. Exit: the first byte in the scratch
 * place.
 */
void BattleNoteEnemyAction(u8 a)
{
    enum { ACTION_NONE = 0, ACTION_ATTACK = 1, ACTION_TECH = 2, ATTACK_ELEMENT_NONE = 4 };
    u8 action;

    wr8(attack_note, (u8)(a + FIRST_ENEMY) | rd8(attack_note));
    wr8(attack_note + 3, 0);
    action = rd8(script_action_kind);
    if (action == ACTION_NONE) {
        wr8(attack_note + 1, 0);
    } else if (action == ACTION_ATTACK) {
        wr8(attack_note, rd8(attack_note) | 0x80);
        wr8(attack_note + 1, 0);
        wr8(attack_step + 5, ATTACK_ELEMENT_NONE);
    } else if (action == ACTION_TECH) {
        wr8(attack_note, rd8(attack_note) | 0x40);
        wr8(attack_note + 1, rd8(battle_work_table));
    }
    wr8(battle_work_fifth, rd8(attack_note));
}

/*
 * @routine C1:ACCE BattleActionReachCode
 * WHAT IT DOES: Turns the current action's code for its reach into the number the display uses.
 * HOW: 1 and 2 become 4, 3 and 4 become 13, any other stays.
 * WAITS: no.
 * Entry: the code. Exit: the number in the scratch place and in A, high byte 0.
 */
u16 BattleActionReachCode(void)
{
    u8 code = rd8(script_action_reach);

    if (code == 1 || code == 2) {
        code = 4;
    } else if (code == 3 || code == 4) {
        code = 13;
    }
    wr8(battle_work_table, code);
    return code;
}

/*
 * @routine C1:ACF2 BattleOrderEnemyAction
 * WHAT IT DOES: Puts who acts, the kind of action and its number into the order for the battle display.
 * HOW: Four bytes.
 * WAITS: no.
 * Entry: the enemy's action. Exit: nothing.
 */
void BattleOrderEnemyAction(void)
{
    wr8(action_order_start, 0);
    wr8(action_actor, rd8(turn_actor));
    wr8(action_kind, rd8(script_action_kind));
    wr8(action_number, rd8(script_action_number));
}

/* A word whose top bit is moved down by the number in the scratch word, which counts to 0 meanwhile. */
static u16 bit_of_fighter(bool *c)
{
    u16 bit = 0x8000;

    while (rd16(battle_work_first) != 0) {
        *c = bit & 1;
        bit >>= 1;
        dec16(battle_work_first);
    }
    return bit;
}

/*
 * @routine C1:AD09 BattleOrderMainTarget
 * WHAT IT DOES: Puts the first target into the order for the battle display, as a bit.
 * HOW: Bit 15 is fighter 0, bit 14 fighter 1 and so on. Without a target the word is 0.
 * WAITS: no.
 * Entry: the list; the carry goes through if it is empty. Exit: A 0, or 255 if the first entry is empty; the
 * carry of the last thing done.
 */
struct r_a16_c BattleOrderMainTarget(bool c)
{
    struct r_a16_c r = { 0, c };
    u16 bit;
    u8 who;

    wr16(action_main_target, 0);
    if (rd8(chosen_count) == 0) {
        return r;
    }
    who = rd8(chosen_targets);
    if (who == NONE) {
        r.a = NONE;
        r.c = true;
        return r;
    }
    r.c = false;
    wr16(battle_work_first, who);
    bit = bit_of_fighter(&r.c);
    bit |= rd16(action_main_target);
    wr16(action_main_target, bit);
    return r;
}

/*
 * @routine C1:AD35 BattleOrderOtherTargets
 * WHAT IT DOES: Puts all targets but the first into the order for the battle display, as bits.
 * HOW: From the last down to the second; the bits are as for the first target.
 * WAITS: no.
 * Entry: the list; the carry goes through if there are none. Exit: A 0; the carry of the last thing done.
 */
struct r_a16_c BattleOrderOtherTargets(bool c)
{
    struct r_a16_c r = { 0, c };
    u16 bit;
    u8 left;

    wr16(action_all_targets, 0);
    left = rd8(chosen_count);
    if (left == 0) {
        return r;
    }
    wr8(battle_work_fighter, left);
    for (;;) {
        dec8(battle_work_fighter);
        left = rd8(battle_work_fighter);
        if (left == 0) {
            return r;
        }
        wr16(battle_work_first, rd8(chosen_targets + left));
        bit = bit_of_fighter(&r.c);
        bit |= rd16(action_all_targets);
        wr16(action_all_targets, bit);
    }
}

/*
 * @routine C1:AE21 BattleTargetTakeMarked
 * WHAT IT DOES: Takes one fighter with bit 7 set out of the list made by a script's condition.
 * HOW: Goes along the battle's shuffled order of fighters. When a number of the list is met there, the entry
 * looked at for bit 7 is the one at the place in the order, not the one just met. A list of one entry without
 * bit 7 gives fighter 1. With nobody found the count of failures goes up.
 * WAITS: no.
 * Entry: the list; A's high byte comes back if the list is empty. Exit: A's high byte, else 0.
 */
u16 BattleTargetTakeMarked(u16 a)
{
    u16 at = 0, order = 0;
    u8 count = rd8(chosen_count), entry;

    if (count == 0) {
        inc8(script_result);
        return W(HI(a), 0);
    }
    if (count == 1) {
        do {
            entry = rd8(chosen_targets + at);
            if (entry & 0x80) {
                break;
            }
            at++;
            entry = (u8)at;
        } while (entry != rd8(chosen_count));
    } else {
        for (;;) {
            entry = rd8(chosen_targets + at) & 0x0F;
            if (entry == rd8(fighter_order_drawn + order)) {
                entry = rd8(chosen_targets + order);
                if (entry & 0x80) {
                    break;
                }
            }
            order++;
            if (order >= FIGHTERS) {
                order = 0;
                at++;
                if (at >= FIGHTERS) {
                    inc8(script_result);
                    return 0;
                }
            }
        }
    }
    wr8(chosen_targets, entry & 0x7F);
    wr8(chosen_count, 1);
    return 1;
}

/*
 * @routine C1:AED3 BattleBringBackHiddenEnemy
 * WHAT IT DOES: Looks for an enemy kind that was in the battle's start list but is not there now, and puts it
 * back. Nothing is known to reach it.
 * HOW: Compares the kind with both lists place by place; the first place that differs gets it, and bit 7 of
 * its flags goes. If there is none the failure mark is set.
 * WAITS: no.
 * Entry: the kind in the scratch place. Exit: nothing.
 */
void BattleBringBackHiddenEnemy(void)
{
    u8 kind;
    u16 i;

    wr8(script_result, 0);
    kind = rd8(battle_work_table);
    for (i = 0; i < ENEMIES; i++) {
        if (kind == rd8(who_takes_part + 3 + i) && kind != rd8(who_stands + 3 + i)) {
            wr8(who_stands + 3 + i, kind);
            wr8(enemy_place_flags + i, rd8(enemy_place_flags + i) & 0x7F);
            return;
        }
    }
    wr8(script_result, 1);
}

/*
 * @routine C1:AEFD BattleRememberScriptTarget
 * WHAT IT DOES: Keeps the first target of a script condition, for actions that mean the same fighter.
 * HOW: The switch goes from 1 to 80 when the target is kept, and from 80 to 0 the next time.
 * WAITS: no.
 * Entry: the list and the switch. Exit: nothing.
 */
void BattleRememberScriptTarget(void)
{
    enum { KEEP_NEXT = 0x01, KEPT = 0x80 };

    if (rd8(second_condition_mark) & KEEP_NEXT) {
        wr8(script_target_remembered, rd8(chosen_targets) & 0x0F);
        wr8(second_condition_mark, KEPT);
    } else if (rd8(second_condition_mark) & KEPT) {
        wr8(second_condition_mark, 0);
    }
}
