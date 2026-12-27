/* The actions of the enemies' scripts that strike: attacks, techniques, and the ones with nothing of their
   own. */
#include "ct.h"

enum { NONE = 0xFF, FIRST_ENEMY = 3, FIGHTERS = 11 };

/* How the turn goes on after an action. */
enum { GO_STRIKE = 0, GO_NEXT = 2 };

/* A switch that tells an attack from a technique. */
enum { PLAIN_ATTACK = 0x02 };

/* The failure mark of an action that could not be done. */
enum { NOTHING_DONE = 2 };

/* Moves the script's position on by one and hands back the byte there. */
static u8 next_operand(void)
{
    u16 at = (u16)(rd16(script_place) + 1);

    wr16(script_place, at);
    return rd8(battle_data_bank + at);
}

/* Makes one fighter the only target, in both lists. */
static void set_only_target(u8 who)
{
    wr8(turn_targets, who);
    wr8(chosen_targets, who);
}

/* Notes that a member of the party is struck, for the party's answers. Hands back the carry of the compare.
   */
static bool note_member_struck(void)
{
    if (rd8(turn_targets) >= FIRST_ENEMY) {
        return true;
    }
    wr8(party_may_answer, 1);
    return false;
}

/*
 * @routine C1:99B8 BattleScriptWalkOn
 * WHAT IT DOES: Script action 00, a walk: the turn itself has nothing to do, the walk is already going on.
 * HOW: The script goes on to its next action.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleScriptWalkOn(void)
{
    wr8(script_next_step, GO_NEXT);
}

/*
 * @routine C1:99BE BattleScriptAttack
 * WHAT IT DOES: Script action 01: a plain attack on the fighter the enemy has walked to.
 * HOW: Operands: the attack, how far it reaches. For attack 1 the number of the attack comes from the
 * enemy's own record. What was done is written down for the target's scripts.
 * WAITS: no.
 * Entry: the script's position stands at the target choice. Exit: A's high byte 0.
 */
u16 BattleScriptAttack(void)
{
    enum { ATTACK_FROM_RECORD = 1 };
    u16 enemy, record;
    u8 v, attack;
    struct r_a16_c r;

    wr8(turn_action, 0);
    set8(attack_marks, PLAIN_ATTACK);
    enemy = rd8(acting_enemy);
    set_only_target(rd8(enemy_aims + enemy));
    wr8(targets_left, 1);
    wr8(chosen_count, 1);
    r = BattleOrderMainTarget(note_member_struck());
    attack = next_operand();
    wr8(battle_work_table, attack);
    wr8(script_action_number, attack);
    if (attack == ATTACK_FROM_RECORD) {
        record = (u16)((u8)(rd8(acting_enemy) + FIRST_ENEMY) << 7);
        wr8(turn_action, rd8(fighter_own_attack + record));
        r.a = 0;
    }
    v = next_operand();
    wr8(script_action_reach, v);
    BattleNoteEnemyAttack(W(HI(r.a), v), attack > ATTACK_FROM_RECORD);
    BattleNoteEnemyAction(rd8(acting_enemy));
    BattleActionReachCode();
    wr8(script_next_step, GO_STRIKE);
    return GO_STRIKE;
}

/*
 * @routine C1:9A39 BattleScriptTechniqueStart
 * WHAT IT DOES: Script action 02: a technique.
 * HOW: Calls the routine that does it.
 * WAITS: only for a line of speech.
 * Entry: the script's position. Exit: A's high byte as that routine left it.
 */
u16 BattleScriptTechniqueStart(void)
{
    return BattleScriptTechnique();
}

/* The next byte of the script names a partner in the technique: 0 for none. The target is kept meanwhile. */
static void choose_partner(u32 partner, bool *carry)
{
    u16 at = (u16)(rd16(script_place) + 1);

    if (rd8(battle_data_bank + at) != 0) {
        wr8(battle_work_fifth, rd8(chosen_targets));
        *carry = BattleTargetFromScript().c;
        wr8(partner, rd8(chosen_targets));
        wr8(chosen_targets, rd8(battle_work_fifth));
    } else {
        at = (u16)(rd16(script_place) + 1);
        wr16(script_place, at);
    }
}

/* Reads the number of the technique and those who take part: the target kept for the enemy, and two
   partners. */
static bool read_technique(bool carry)
{
    u16 at, enemy;
    u8 v;

    clear8(attack_marks, PLAIN_ATTACK);
    v = next_operand();
    wr8(battle_work_table, v);
    wr8(script_action_number, v);
    wr8(turn_action, v);
    at = (u16)(rd16(script_place) + 1);
    wr16(script_place, at);
    enemy = rd8(acting_enemy);
    v = rd8(script_places + enemy);
    wr8(chosen_targets, v);
    wr8(turn_targets, v);
    wr8(targets_left, 1);
    wr8(chosen_count, 1);
    wr8(action_partners, NONE);
    wr8(action_partners + 1, NONE);
    choose_partner(action_partners, &carry);
    choose_partner(action_partners + 1, &carry);
    return carry;
}

/* Makes the order for the display and the note for the targets out of the targets found. */
static void order_technique(void)
{
    u16 i;
    struct r_a16_c r;

    for (i = 0; i < FIGHTERS; i++) {
        wr8(chosen_targets + i, rd8(turn_targets + i));
    }
    wr8(chosen_count, rd8(targets_left));
    r = BattleOrderMainTarget(note_member_struck());
    r = BattleOrderOtherTargets(r.c);
    BattleNoteEnemyTechnique(r.a, r.c);
    BattleNoteEnemyAction(rd8(acting_enemy));
}

/* Has the enemy say a line, if there is one. A's high byte goes along. */
static u16 speak(u16 a, u8 line)
{
    if (line != 0) {
        return BattleGfxEnemySpeechEntry(W(HI(a), line));
    }
    return W(HI(a), line);
}

/* The kind of a partner; 255 stays 255. */
static u8 kind_of_partner(u32 partner, bool *none)
{
    u8 who = rd8(partner);

    *none = who == NONE;
    return *none ? NONE : rd8(who_stands + who);
}

/*
 * @routine C1:9A3D BattleScriptTechnique
 * WHAT IT DOES: Carries out a technique from an enemy's script, alone or with one or two others.
 * HOW: Operands: the technique, the target choice of before, two choices of partners, a line of speech. The
 * target is the one kept when the action was prepared. The technique's own choice of targets then makes the
 * full list. If that fails, the failure mark becomes 2 and nothing is struck.
 * WAITS: only for a line of speech.
 * Entry: the script's position. Exit: A's high byte as the last call left it.
 */
u16 BattleScriptTechnique(void)
{
    u16 at, a;
    bool none;

    read_technique(false);
    wr8(tech_characters + 1, kind_of_partner(action_partners, &none));
    wr8(tech_characters + 2, kind_of_partner(action_partners + 1, &none));
    wr8(chosen_target, rd8(chosen_targets));
    a = BattleChooseActionTargets(none);
    if (rd8(action_failed) != 0) {
        wr8(script_result, NOTHING_DONE);
    } else {
        order_technique();
        a = BattleActionReachCode();
        at = rd16(script_place);
        a = speak(a, rd8(item_entry_1 + at));
    }
    wr8(script_next_step, GO_STRIKE);
    return W(HI(a), GO_STRIKE);
}

/*
 * @routine C1:9B46 BattleScriptNothing3
 * WHAT IT DOES: Script action 03: nothing.
 * HOW: A bare return; how the turn goes on is left as the action before said.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleScriptNothing3(void)
{
}

/*
 * @routine C1:9B47 BattleScriptNothing4
 * WHAT IT DOES: Script action 04: nothing. The drawing of one action out of four is done when it is prepared.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleScriptNothing4(void)
{
}

/*
 * @routine C1:9B48 BattleScriptRepeat
 * WHAT IT DOES: Script action 05: prepares the action after it again and again.
 * HOW: The operand is the number of times less one. Each time the common search for the next action is run
 * and the position put 4 bytes past the place it found. How the turn goes on is not said, so what the
 * action before left counts, and the table of lengths has no length for this action.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleScriptRepeat(void)
{
    u16 at = rd16(script_place), index;
    u8 v;

    wr8(battle_work_sixth, rd8(item_entry_1 + at));
    wr16(script_place, (u16)(rd16(script_place) + 2));
    BattleActionReachCode();
    v = rd8(attack_step + 2) & 0xF0;
    v |= rd8(battle_work_table);
    wr8(attack_step + 2, v);
    do {
        index = BattleScriptFindAction();
        index = W(HI(index), rd8(script_enemy) << 1);
        wr16(script_place, (u16)(rd16(script_next_actions + index) + 4));
        dec8(battle_work_sixth);
        v = rd8(battle_work_sixth);
    } while (!(v & 0x80));
    return v;
}

/*
 * @routine C1:9B8C BattleScriptNothing6
 * WHAT IT DOES: Script action 06: nothing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleScriptNothing6(void)
{
}

/*
 * @routine C1:9C6E BattleScriptNothing8
 * WHAT IT DOES: Script action 08: nothing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleScriptNothing8(void)
{
}

/*
 * @routine C1:9E62 BattleScriptNothing14
 * WHAT IT DOES: Script action 0E: nothing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleScriptNothing14(void)
{
}

/* Sets one byte of the enemy's own record: the place comes from one operand, the value from another. */
static void set_own_byte(u16 record, u32 which, u32 value)
{
    u16 at = rd16(script_place);
    u8 v;

    wr16(battle_work_table, rd8(which + at));
    at = rd16(script_place);
    v = rd8(value + at);
    wr8(AT(0x7E, rd16(battle_work_table)) + record, v);
}

/*
 * @routine C1:9FD2 BattleScriptSetOwnFiguresAndTechnique
 * WHAT IT DOES: Script action 12: five bytes of the enemy's own record are set, then he uses a technique.
 * HOW: Operands: the four of a technique, five pairs of a place in the record and a value, a line of
 * speech. The kinds of the partners are looked up without testing whether there are any, so without one a
 * byte beyond the list is taken. If the technique's own choice of targets fails, the failure mark becomes 2
 * and the bytes stay set.
 * WAITS: only for a line of speech.
 * Entry: A's high byte goes into the word that keeps the line. Exit: A's high byte as the last call left
 * it.
 */
u16 BattleScriptSetOwnFiguresAndTechnique(u16 a)
{
    enum { ACTION_TECHNIQUE = 2 };
    u16 at = rd16(script_place), record, who;
    u8 actor;
    bool carry;

    wr16(script_message, W(HI(a), rd8(battle_data_bank + 15 + at)));
    actor = rd8(turn_actor);
    record = rd16(fighter_record_places + (u8)(actor << 1));
    set_own_byte(record, battle_data_bank + 5, battle_data_bank + 6);
    set_own_byte(record, tech_name_last_letter, battle_data_bank + 8);
    set_own_byte(record, battle_data_bank + 9, battle_data_bank + 10);
    set_own_byte(record, battle_data_bank + 11, battle_data_bank + 12);
    set_own_byte(record, battle_data_bank + 13, battle_data_bank + 14);
    carry = read_technique((actor & 0x80) != 0);       /* what the doubling pushed out */
    who = rd8(action_partners);
    wr8(tech_characters + 1, rd8(who_stands + who));
    who = rd8(action_partners + 1);
    wr8(tech_characters + 2, rd8(who_stands + who));
    wr8(chosen_target, rd8(chosen_targets));
    a = BattleChooseActionTargets(carry);
    if (rd8(action_failed) != 0) {
        wr8(script_result, NOTHING_DONE);
    } else {
        wr8(script_action_kind, ACTION_TECHNIQUE);
        order_technique();
        a = BattleActionReachCode();
        a = speak(a, rd8(script_message));
    }
    wr8(script_next_step, GO_STRIKE);
    return W(HI(a), GO_STRIKE);
}
