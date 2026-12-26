/* The actions of the enemies' scripts that change who is in the battle, the enemy's own figures, or only
   speak. */
#include "ct.h"

enum { NONE = 0xFF, MEMBERS = 3, FIGHTERS = 11, ENEMIES = 8 };

/* How the turn goes on after an action. */
enum { GO_SHOW = 1, GO_NEXT = 2 };

/* The kinds of the order for the display that these actions use. */
enum { SHOW_TECHNIQUE = 2, SHOW_REPLACED = 5, SHOW_LEAVING = 7 };

/* The failure mark of an action that could not be done. */
enum { NOTHING_DONE = 2 };

/* The first state byte's mark of a fighter who is down. */
enum { DOWN = 0x80 };

/* An operand of the action the script stands at. */
static u8 operand(u32 place)
{
    u16 at = rd16(script_place);

    return rd8(place + at);
}

/* The record of a fighter, 3 bytes off, as the table gives it. */
static u16 record_of(u8 who)
{
    return rd16(fighter_record_places + (u8)(who << 1));
}

/* Has the enemy say the line kept from the script, if there is one. A's high byte goes along. */
static u16 speak_kept_line(u16 a)
{
    u8 line = rd8(script_message);

    if (line != 0) {
        return BattleGfxEnemySpeechEntry(W(HI(a), line));
    }
    return W(HI(a), line);
}

/* The place of the first enemy of the kind asked for who is kept back for the acting one; FIGHTERS if none.
   */
static u16 find_replacement(void)
{
    enum { KEPT_BACK = 0x80 };
    u16 who;
    u8 kind, other;

    for (who = MEMBERS; who < FIGHTERS; who++) {
        kind = rd8(chosen_targets);
        if (kind != rd8(who_takes_part + who)) {
            continue;
        }
        if (kind == rd8(who_stands + who)) {
            continue;
        }
        wr16(battle_work_table, who);
        other = rd8(fighter_stand_in + who);
        if (other != rd8(battle_work_table) && other != rd8(turn_actor)) {
            continue;
        }
        if (rd8(fighter_place_flags + who) & KEPT_BACK) {
            return who;
        }
    }
    return FIGHTERS;
}

/* The new enemy comes in, the acting one goes and is kept back; each remembers the other's place. */
static void change_places(u16 who)
{
    enum { KEPT_BACK = 0x80 };
    u16 self;

    clear8(fighter_place_flags + who, KEPT_BACK);
    wr8(who_stands + who, rd8(chosen_targets));
    wr8(chosen_targets, LO(who));
    wr8(chosen_count, 1);
    BattleOrderMainTarget(true);
    self = rd8(turn_actor);
    wr8(who_stands + self, NONE);
    who = rd8(chosen_targets);
    wr8(battle_work_table, rd8(fighter_stand_in + who));
    wr8(fighter_stand_in + who, rd8(fighter_stand_in + self));
    wr8(fighter_stand_in + self, rd8(battle_work_table));
    set8(fighter_place_flags + self, KEPT_BACK);
}

/*
 * @routine C1:9B8D BattleScriptReplace
 * WHAT IT DOES: Script action 07: the enemy gives up his place to another one who was kept back, as when he
 * changes his shape.
 * HOW: Operands: the kind of the other one, the picture to show, and whether he comes with a fresh record
 * or takes over the HP the first one has left. Only one who is paired with this enemy, or with himself,
 * comes. If there is none the failure mark becomes 2.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0, or as the making of the record left it.
 */
u16 BattleScriptReplace(void)
{
    u16 at = rd16(script_place), who, a = 0, points;

    wr8(chosen_targets, rd8(item_entry_1 + at));
    wr8(script_action_number, rd8(item_entry_2 + at));
    wr8(battle_work_sixth, rd8(item_entry_3 + at));
    wr8(script_action_kind, SHOW_TECHNIQUE);
    BattleOrderEnemyAction();
    who = find_replacement();
    if (who == FIGHTERS) {
        wr8(script_result, NOTHING_DONE);
    } else {
        change_places(who);
        if (rd8(battle_work_sixth) != 0) {
            who = (u8)(rd8(chosen_targets) - MEMBERS);
            wr16(battle_work_fighter, who);
            a = BattleMakeEnemyRecord(who);
        } else {
            points = rd16(battle_work_fighter + 1 + record_of(rd8(turn_actor)));
            wr16(battle_work_fighter + 1 + record_of(rd8(chosen_targets)), points);
        }
    }
    wr8(script_action_kind, SHOW_REPLACED);
    wr8(script_next_step, GO_SHOW);
    return W(HI(a), GO_SHOW);
}

/*
 * @routine C1:9C6F BattleScriptLeave
 * WHAT IT DOES: Script action 09: the enemy leaves the battle.
 * HOW: The operand is the number of the picture. He gets the mark of the fallen and is taken off the list;
 * his HP and his place in the start list stay. The enemy's number is also fetched at the start, for
 * nothing.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleScriptLeave(void)
{
    u16 at = rd16(script_place), record, who;

    (void)rd8(script_enemy);
    wr8(script_action_number, rd8(item_entry_1 + at));
    wr8(script_action_kind, SHOW_TECHNIQUE);
    BattleOrderEnemyAction();
    record = record_of(rd8(turn_actor));
    set8(saved_states + record, DOWN);
    who = rd8(turn_actor);
    wr8(who_stands + who, NONE);
    wr8(script_action_kind, SHOW_LEAVING);
    wr8(script_next_step, GO_SHOW);
    return GO_SHOW;
}

/*
 * @routine C1:9CB3 BattleScriptDie
 * WHAT IT DOES: Script action 0A: the enemy makes an end of himself, with a picture and perhaps a last
 * word.
 * HOW: Operands: the number of the picture, the line of speech. His HP become 0, he gets the mark of the
 * fallen, and he is taken off both lists, so nobody can bring him back. The enemy's number is also fetched,
 * for nothing.
 * WAITS: only for the line of speech.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleScriptDie(void)
{
    u16 at, record, who, a;

    BattleTargetClearLists();
    (void)rd8(script_enemy);
    at = rd16(script_place);
    wr8(script_action_number, rd8(item_entry_1 + at));
    wr8(script_message, rd8(item_entry_2 + at));
    wr8(script_action_kind, SHOW_TECHNIQUE);
    BattleOrderEnemyAction();
    record = record_of(rd8(turn_actor));
    wr16(battle_work_fighter + 1 + record, 0);
    set8(saved_states + record, DOWN);
    who = rd8(turn_actor);
    wr8(who_stands + who, NONE);
    wr8(who_takes_part + who, NONE);
    wr8(chosen_targets, rd8(turn_actor));
    wr8(chosen_count, 1);
    speak_kept_line(0);
    a = BattleOrderMainTarget(true).a;
    wr8(script_next_step, GO_SHOW);
    return W(HI(a), GO_SHOW);
}

/*
 * @routine C1:9D1B BattleScriptSetOwnFigure
 * WHAT IT DOES: Script action 0B: a byte of the enemy's own record is set, or gets bits added.
 * HOW: Operands: which byte, the value, 0 to set it or anything else to add its bits, a line of speech.
 * WAITS: only for the line of speech.
 * Entry: A's high byte goes into the words that keep the operands. Exit: A's high byte as the speech left
 * it, else 0.
 */
u16 BattleScriptSetOwnFigure(u16 a)
{
    u16 record;
    u8 v;

    wr16(battle_work_table, W(HI(a), operand(item_entry_1)));
    wr16(battle_work_fifth, W(HI(a), operand(item_entry_2)));
    wr16(battle_work_sixth, W(HI(a), operand(item_entry_3)));
    wr8(script_message, operand(item_entry_4));
    record = record_of(rd8(turn_actor));
    if (rd8(battle_work_sixth) != 0) {
        v = rd8(AT(0x7E, rd16(battle_work_table)) + record);
        v |= rd8(battle_work_fifth);
    } else {
        v = rd8(battle_work_fifth);
    }
    wr8(AT(0x7E, rd16(battle_work_table)) + record, v);
    a = speak_kept_line(0);
    wr8(script_next_step, GO_NEXT);
    return W(HI(a), GO_NEXT);
}

/*
 * @routine C1:9D72 BattleScriptAddToOwnFigure
 * WHAT IT DOES: Script action 0C: a byte of the enemy's own record goes up or down.
 * HOW: Operands: which byte, the change, with bit 7 set for down, a line of speech. Up stops at 255. Going
 * down the top bit of the result is taken for a sign, so anything of 128 or more that is left becomes 0
 * too.
 * WAITS: only for the line of speech.
 * Entry: the script's position. Exit: A's high byte as the speech left it, else 0.
 */
u16 BattleScriptAddToOwnFigure(void)
{
    enum { GO_DOWN = 0x80 };
    u16 place, a, sum;
    u8 change, v;

    wr16(battle_work_table, operand(item_entry_1));
    wr16(battle_work_fifth, operand(item_entry_2));
    wr8(script_message, operand(item_entry_3));
    place = (u16)(rd8(turn_actor) << 7);
    place += rd16(battle_work_table);
    change = rd8(battle_work_fifth);
    if (change & GO_DOWN) {
        wr8(battle_work_fifth, change & 0x7F);
        v = rd8(fighter_record + place);
        v = (u8)(v - rd8(battle_work_fifth));
        if (v & 0x80) {
            v = 0;
        }
    } else {
        sum = (u16)(change + rd8(fighter_record + place));
        v = sum > 0xFF ? 0xFF : LO(sum);
    }
    wr8(fighter_record + place, v);
    a = speak_kept_line(0);
    wr8(script_next_step, GO_NEXT);
    return W(HI(a), GO_NEXT);
}

/*
 * @routine C1:9DCE BattleScriptCounters
 * WHAT IT DOES: Script action 0D: one of several small changes: the enemy's counter, the battle's clock, a
 * mark.
 * HOW: The operand's highest set bit picks it: 40 sets the enemy's own counter to 0, 20 takes bit 1 of his
 * first state byte off, 08 starts the clock over, 04 counts the counter up, 02 sets bit 1 of the first
 * state byte. 80, 10 and 01 do nothing. The second operand is a line of speech.
 * WAITS: only for the line of speech.
 * Entry: A only its high byte. Exit: A's high byte as the speech left it, else as it came or 0.
 */
u16 BattleScriptCounters(u16 a)
{
    enum { STATE_BIT = 0x02 };
    u8 what = operand(item_entry_1), line;
    u16 enemy;

    wr8(battle_work_table, what);
    if (what & 0x80) {
        /* nothing */
    } else if (what & 0x40) {
        enemy = rd8(acting_enemy);
        wr8(script_counters + enemy, 0);
        a = 0;
    } else if (what & 0x20) {
        clear8(fighter_down_state + (u16)(rd8(acting_enemy) << 7), STATE_BIT);
        a = 0;
    } else if (what & 0x10) {
        /* nothing */
    } else if (what & 0x08) {
        wr8(battle_frames, 0);
        wr8(battle_frames + 1, 0);
        wr8(battle_frames + 2, 0);
    } else if (what & 0x04) {
        enemy = rd8(acting_enemy);
        inc8(script_counters + enemy);
        a = 0;
    } else if (what & 0x02) {
        set8(fighter_down_state + (u16)(rd8(acting_enemy) << 7), STATE_BIT);
        a = 0;
    }
    line = operand(item_entry_2);
    if (line != 0) {
        a = BattleGfxEnemySpeechEntry(W(HI(a), line));
    }
    wr8(script_next_step, GO_NEXT);
    return W(HI(a), GO_NEXT);
}

/*
 * @routine C1:9E63 BattleScriptSpeak
 * WHAT IT DOES: Script action 0F: the enemy says something.
 * HOW: The operand is the line; 0 is none.
 * WAITS: only for the line of speech.
 * Entry: A only its high byte. Exit: A's high byte as the speech left it, else as it came.
 */
u16 BattleScriptSpeak(u16 a)
{
    u8 line = operand(item_entry_1);

    if (line != 0) {
        a = BattleGfxEnemySpeechEntry(W(HI(a), line));
    }
    wr8(script_next_step, GO_NEXT);
    return W(HI(a), GO_NEXT);
}

/* Whether a place among the enemies had one at the start, is empty now, and is not kept back. */
static bool place_can_be_filled(u16 i)
{
    if (rd8(who_takes_part + 3 + i) == NONE) {
        return false;
    }
    if (rd8(who_stands + 3 + i) != NONE) {
        return false;
    }
    return !(rd8(enemy_place_flags + i) & 0x80);
}

/* Puts a fallen enemy back into the battle and on the list of targets, with part of his HP if that is
   asked. */
static void raise_enemy(u16 i)
{
    enum { HALF = 1, QUARTER = 2, ONE_POINT = 3 };
    u16 record;
    u8 how_many;

    wr8(chosen_targets + rd16(battle_work_fourth), (u8)(i + MEMBERS));
    inc8(battle_work_fourth);
    wr8(who_stands + 3 + i, rd8(who_takes_part + 3 + i));
    wr8(turn_waits + 3 + i, rd8(usual_turn_waits + 3 + i));
    wr8(enemy_script_parts_begun + i, NONE);
    wr8(fighter_stand_in + i, LO(i));
    wr8(enemy_gone_marks + i, 0);
    wr16(battle_work_fighter, i);
    BattleMakeEnemyRecord(i);
    record = (u16)(rd16(battle_work_fifth) << 7);
    how_many = rd8(battle_work_table);
    if (how_many == HALF) {
        wr16(enemy_hit_points + record, rd16(enemy_most_hit_points + record) >> 1);
    } else if (how_many == QUARTER) {
        wr16(enemy_hit_points + record, rd16(enemy_most_hit_points + record) >> 2);
    } else if (how_many == ONE_POINT) {
        wr16(enemy_hit_points + record, 1);
    }
}

/*
 * @routine C1:9E78 BattleScriptRaiseEnemies
 * WHAT IT DOES: Script action 10: all fallen enemies come back.
 * HOW: Operands: how much HP they come back with (1 half, 2 a quarter, 3 a single point, else all), the
 * picture to show, a line of speech. Those who were kept back stay so. Each one gets a new record and
 * starts his script anew.
 * WAITS: only for the line of speech.
 * Entry: A's high byte goes into the word that keeps the picture. Exit: A's high byte as the last call left
 * it.
 */
u16 BattleScriptRaiseEnemies(u16 a)
{
    u16 i;
    struct r_a16_c r;

    wr8(battle_work_table, operand(item_entry_1));
    wr16(battle_work_sixth, W(HI(a), operand(item_entry_2)));
    wr8(script_message, operand(item_entry_3));
    BattleTargetClearLists();
    wr16(battle_work_fifth, 0);
    wr16(battle_work_fourth, 0);
    do {
        i = rd16(battle_work_fifth);
        if (place_can_be_filled(i)) {
            raise_enemy(i);
        }
        inc8(battle_work_fifth);
    } while (rd8(battle_work_fifth) < ENEMIES);
    wr8(chosen_count, rd8(battle_work_fourth));
    wr8(action_actor, rd8(turn_actor));
    wr8(action_kind, SHOW_TECHNIQUE);
    wr8(action_number, rd8(battle_work_sixth));
    wr8(action_attack_look, 0);
    r = BattleOrderMainTarget(true);
    r = BattleOrderOtherTargets(r.c);
    a = speak_kept_line(r.a);
    wr8(script_next_step, GO_SHOW);
    return W(HI(a), GO_SHOW);
}

/* Sets one byte of the enemy's own record: the place comes from one operand, the value from another. */
static void set_own_byte(u16 record, u32 which, u32 value)
{
    u8 v;

    wr16(battle_work_table, operand(which));
    v = operand(value);
    wr8(AT(0x7E, rd16(battle_work_table)) + record, v);
}

/*
 * @routine C1:9F5A BattleScriptSetOwnFigures
 * WHAT IT DOES: Script action 11: four bytes of the enemy's own record are set, and he may say something.
 * HOW: Operands: four pairs of a place in the record and a value, then a line of speech.
 * WAITS: only for the line of speech.
 * Entry: A's high byte goes into the word that keeps the line. Exit: A's high byte as the speech left it,
 * else 0.
 */
u16 BattleScriptSetOwnFigures(u16 a)
{
    u16 record;

    wr16(script_message, W(HI(a), operand(battle_data_bank + 9)));
    record = record_of(rd8(turn_actor));
    set_own_byte(record, item_entry_1, item_entry_2);
    set_own_byte(record, item_entry_3, item_entry_4);
    set_own_byte(record, battle_data_bank + 5, battle_data_bank + 6);
    set_own_byte(record, tech_name_last_letter, battle_data_bank + 8);
    a = speak_kept_line(0);
    wr8(script_next_step, GO_NEXT);
    return W(HI(a), GO_NEXT);
}

/*
 * @routine C1:A14E BattleScriptChangeWait
 * WHAT IT DOES: Script action 13: the time a chosen fighter waits between his turns gets longer or shorter.
 * HOW: Operands: the target choice; the change, with bit 7 set for shorter. Longer stops at 255. Going down
 * the top bit of the result is taken for a sign, so anything of 128 or more that is left becomes 1 too.
 * WAITS: no.
 * Entry: the script's position. Exit: A's high byte 0.
 */
u16 BattleScriptChangeWait(void)
{
    enum { SHORTER = 0x80 };
    u16 who, sum;
    u8 change, v;

    BattleTargetFromScript();
    change = operand(item_entry_1);
    wr8(battle_work_table, change);
    wr16(battle_product_or_quotient, change & 0x7F);
    who = rd8(chosen_targets);
    if (rd8(battle_work_table) & SHORTER) {
        v = rd8(usual_turn_waits + who);
        v = (u8)(v - rd8(battle_product_or_quotient));
        if (v & 0x80) {
            v = 1;
        }
    } else {
        sum = rd8(battle_product_or_quotient);
        sum = (u16)(sum + rd8(usual_turn_waits + who));
        v = sum > 0xFF ? 0xFF : LO(sum);
    }
    wr8(usual_turn_waits + who, v);
    wr8(script_next_step, GO_NEXT);
    return GO_NEXT;
}
