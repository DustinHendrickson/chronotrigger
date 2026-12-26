/* The records of the enemies: made from their tables, brought back into the battle, and what is kept of
   them. */
#include "ct.h"

enum {
    ENEMIES = 8,
    NOBODY = 0xFF,
    FIGHTER_RECORD = 0x80,
    ENEMY_RECORDS = ENEMIES * FIGHTER_RECORD,
    KEPT_BACK = 0x80,         /* an enemy of the formation who does not take part from the start */
    STATE_FALLEN = 0x80
};

/*
 * @routine FD:A990 BattleEnemyBringsBack
 * WHAT IT DOES: Lets an enemy bring back into the battle those of his side who are out of it.
 * HOW: The script command first changes four fields of the enemy's own record, each given as an offset and a
 * value. Every enemy who belongs to the battle but is not in it, unless he is kept back, gets a new record
 * and a full wait and is put in the list of those the action is shown on. The offset of the last field is
 * also used as a choice of how many hit points they begin with: 1 half, 2 a quarter, 3 a single one,
 * anything else all of them.
 * WAITS: no.
 * Entry: the enemy, the place in his script, the action's number at $12. Exit: nothing.
 */
void BattleEnemyBringsBack(void)
{
    u16 record;
    u16 at;
    u8 enemy;
    u32 pair;

    at = (u8)(rd8(turn_actor) << 1);
    record = rd16(fighter_record_places + at);
    for (pair = item_entry_3; pair < item_entry_3 + 8; pair += 2) {
        u8 value;
        at = rd16(script_place);
        wr16(battle_work_table, rd8(pair + at));
        at = rd16(script_place);
        value = rd8(pair + 1 + at);
        at = rd16(battle_work_table);
        wr8(AT(0x7E, at) + record, value);
    }

    wr16(battle_work_fifth, 0);
    wr16(battle_work_fourth, 0);
    do {
        at = rd16(battle_work_fifth);
        if (rd8(who_takes_part + 3 + at) != NOBODY && rd8(who_stands + 3 + at) == NOBODY
            && !(rd8(enemy_place_flags + at) & KEPT_BACK)) {
            u8 strength;
            u16 shown = rd16(battle_work_fourth);
            wr8(chosen_targets + shown, (u8)(at + 3));
            inc8(battle_work_fourth);
            wr8(who_stands + 3 + at, rd8(who_takes_part + 3 + at));
            wr8(turn_waits + 3 + at, rd8(usual_turn_waits + 3 + at));
            wr8(enemy_script_parts_begun + at, 0xFF);
            wr8(fighter_stand_in + at, LO(at));
            wr8(enemy_gone_marks + at, 0);
            wr16(battle_work_fighter, at);
            (void)BattleMakeEnemyRecord(at);
            at = rd16(battle_work_fifth);
            at = W(LO(at), HI(at)) >> 1;
            strength = rd8(battle_work_table);
            if (strength == 1) {
                wr16(enemy_hit_points + at, rd16(enemy_most_hit_points + at) >> 1);
            } else if (strength == 2) {
                wr16(enemy_hit_points + at, rd16(enemy_most_hit_points + at) >> 2);
            } else if (strength == 3) {
                wr16(enemy_hit_points + at, 1);
            }
        }
        inc8(battle_work_fifth);
        enemy = rd8(battle_work_fifth);
    } while (enemy < ENEMIES);
    wr8(chosen_count, rd8(battle_work_fourth));
    wr8(action_actor, rd8(turn_actor));
    wr8(action_kind, 2);
    wr8(action_number, rd8(battle_work_sixth));
    wr8(action_attack_look, 0);
}

/*
 * @routine FD:AA98 BattleFellAllEnemies
 * WHAT IT DOES: Marks all enemies as fallen, when the party has run away.
 * HOW: Sets the first row of states of all eight.
 * WAITS: no.
 * Entry: nothing. Exit: A only its high byte.
 */
u16 BattleFellAllEnemies(void)
{
    u16 record;
    for (record = 0; record < ENEMY_RECORDS; record += FIGHTER_RECORD) {
        wr8(enemy_states_fallen + record, STATE_FALLEN);
    }
    return 0;
}

/*
 * @routine FD:AAB0 BattleNoteEnemyMarks
 * WHAT IT DOES: Hands one mark of each enemy on to the field, as a byte with a bit for each.
 * HOW: The first enemy is the lowest bit.
 * WAITS: no.
 * Entry: the enemies' marks. Exit: A only its high byte.
 */
u16 BattleNoteEnemyMarks(void)
{
    u16 i;

    wr8(enemies_fallen, 0);
    wr8(battle_work_first, 1);
    for (i = 0; i < ENEMIES; i++) {
        if (rd8(enemy_gone_marks + i) != 0) {
            u8 marks = rd8(enemies_fallen);
            wr8(enemies_fallen, marks | rd8(battle_work_first));
        }
        wr8(battle_work_first, (u8)(rd8(battle_work_first) << 1));
    }
    return 0;
}

/*
 * @routine FD:B121 BattleNoteEnemyKinds
 * WHAT IT DOES: Hands two bits of each enemy's kind on to the display.
 * HOW: The two lowest bits, a byte for each enemy.
 * WAITS: no.
 * Entry: the enemies' records. Exit: nothing.
 */
void BattleNoteEnemyKinds(void)
{
    u16 i;
    u16 record = 3 * FIGHTER_RECORD;

    for (i = 0; i < ENEMIES; i++) {
        wr8(enemy_kind_low_marks + i, rd8(fighter_enemy_kind + record) & 0x03);
        record += FIGHTER_RECORD;
    }
}

/* Copies the next bytes of an enemy's table entry into his record. The table's last place read goes in and
   comes out. */
static u16 copy_part(u16 from, u32 to, u16 record, u8 bytes)
{
    u8 done;

    do {
        from++;
        wr8(to + record, rd8(enemy_figure_records + from));
        record++;
        inc8(battle_work_first);
        done = rd8(battle_work_first);
    } while (done < bytes);
    return from;
}

/*
 * @routine FD:B438 BattleMakeEnemyRecord
 * WHAT IT DOES: Makes the record of one enemy from the table of enemies.
 * HOW: 23 bytes for each kind: hit points (he begins with the most he can have), level, his states from the
 * start and what guards him, his figures, and three more bytes. The rest of the record is 0.
 * WAITS: no.
 * Entry: X the place among the eight whose kind is looked up, and the same number at $02 for the record.
 * Exit: A only its high byte.
 */
u16 BattleMakeEnemyRecord(u16 x)
{
    u16 word;
    u16 from;
    u16 record;
    u8 part;

    wr16(battle_work_record, 0);
    wr8(battle_work_record, rd8(who_takes_part + 3 + x));
    word = (u16)(rd16(battle_work_record) << 3);
    wr16(battle_work_first, word);
    word = (u16)((word << 1) + rd16(battle_work_first));
    from = (u16)(word - rd16(battle_work_record));
    word = rd16(battle_work_fighter);
    record = W(LO(word), HI(word)) >> 1;
    BattleClearEnemyRecord(record);

    wr8(enemy_kind + record, rd8(battle_work_record));
    part = rd8(enemy_figure_records + from);
    wr8(enemy_hit_points + record, part);
    wr8(enemy_most_hit_points + record, part);
    from++;
    part = rd8(enemy_figure_records + from);
    wr8(enemy_hit_points + 1 + record, part);
    wr8(enemy_most_hit_points + 1 + record, part);
    from++;
    part = rd8(enemy_figure_records + from);
    wr8(enemy_level + record, part);
    wr8(enemy_level + record, part);
    wr8(battle_work_first, 0);
    wr8(enemy_states_fallen + record, 0);
    wr8(enemy_states_ill + record, 0);
    wr8(enemy_states_third + record, 0);
    from = copy_part(from, enemy_guards, record, 5);
    wr8(enemy_states_haste + record, rd8(enemy_lasting_haste + record));
    wr8(enemy_states_help + record, rd8(enemy_lasting_help + record));
    wr8(battle_work_first, 0);
    from = copy_part(from, enemy_figures, record, 12);
    wr8(battle_work_first, 0);
    (void)copy_part(from, enemy_hard_to_fell, record, 3);
    return 0;
}

/*
 * @routine FD:B4D6 BattleClearEnemyRecord
 * WHAT IT DOES: Empties the record of one enemy.
 * HOW: 128 bytes.
 * WAITS: no.
 * Entry: Y the record's offset from the first enemy's. Exit: nothing.
 */
void BattleClearEnemyRecord(u16 y)
{
    u16 i;
    for (i = 0; i < FIGHTER_RECORD; i++, y++) {
        wr8(enemy_kind + y, 0);
    }
}

/*
 * @routine FD:B22E BattleListFighters
 * WHAT IT DOES: Empties all fighters' records and lists who is in the battle.
 * HOW: The three places of the party and the eight entries of the formation, 12 bytes each. An enemy who is
 * kept back stands only in the list of those who belong to the battle. For each character the place he
 * stands at is noted as well. The number of enemies always comes out as 8, since places without one are
 * counted too.
 * WAITS: no.
 * Entry: party and formation. Exit: nothing.
 */
void BattleListFighters(void)
{
    u16 i;
    u16 at;

    for (i = 0; i < 11 * FIGHTER_RECORD; i++) {
        wr8(fighter_record + i, 0);
    }
    wr8(gauge_wait_shown, 0xFF);
    wr8(gauge_wait_shown + 1, 0xFF);
    wr8(gauge_wait_shown + 2, 0xFF);
    wr8(gauge_length_shown, 0xFF);
    wr8(gauge_length_shown + 1, 0xFF);
    wr8(gauge_length_shown + 2, 0xFF);
    for (i = 0; i < 11; i++) {
        wr8(who_stands + i, NOBODY);
        wr8(who_takes_part + i, NOBODY);
    }
    for (i = 0; i < ENEMIES; i++) {
        wr8(enemy_place_flags + i, 0);
    }
    wr8(party_counted, 0);
    for (i = 0; i < 3; i++) {
        u8 character = rd8(party_members + i);
        if (!(character & 0x80)) {
            wr8(who_stands + i, character);
            wr8(who_takes_part + i, character);
            inc8(party_counted);
        }
    }
    wr8(party_all_down, 0);
    for (i = 0; i < 7; i++) {
        wr8(member_place_of + i, 0xFF);
    }
    for (i = 0; i < 3; i++) {
        u8 character = rd8(who_stands + i);
        if (character != NOBODY) {
            wr8(member_place_of + character, LO(i));
        }
    }
    wr8(enemies_counted, 0);
    for (i = 0, at = 0; at < ENEMIES * 12; i++, at += 12) {
        if (!(rd8(battle_formation + 1 + at) & 0x80)) {
            u8 kind = rd8(battle_formation + at);
            wr8(who_stands + 3 + i, kind);
            wr8(who_takes_part + 3 + i, kind);
            if (rd8(battle_formation + 2 + at) & KEPT_BACK) {
                wr8(who_stands + 3 + i, NOBODY);
                wr8(enemy_place_flags + i, rd8(enemy_place_flags + i) | KEPT_BACK);
            }
        }
        inc8(enemies_counted);
    }
}

/* Notes what is known of an action for the display and the scripts: a byte of its record, its number, its
   elements. */
static void note_action(u16 a, bool c, u32 kind, u32 elements)
{
    u16 record;

    wr16(battle_factor_or_dividend, W(HI(a), rd8(turn_action)));
    wr16(battle_factor_or_divisor, W(HI(a), 11));
    (void)BattleFarMultiply(c);
    wr16(tech_record_offset, rd16(battle_product_or_quotient));
    record = rd16(tech_record_offset);
    wr8(attack_note, rd8(kind + record));
    wr8(attack_note + 1, rd8(turn_action));
    wr8(attack_note + 2, rd8(elements + record));
    wr8(attack_note + 3, 0);
}

/*
 * @routine FD:AAD2 BattleNoteEnemyTechnique
 * WHAT IT DOES: Notes of which kind and element the technique is that an enemy is about to use.
 * HOW: From its record of 11 bytes. The enemies' scripts ask for these notes when they answer an attack.
 * WAITS: no.
 * Entry: the technique's number in its place; A only its high byte, and the carry go through the product.
 * Exit: nothing.
 */
void BattleNoteEnemyTechnique(u16 a, bool c)
{
    note_action(a, c, enemy_technique_records + 1, enemy_technique_records + 2);
}

/*
 * @routine FD:AB01 BattleNoteEnemyAttack
 * WHAT IT DOES: Notes the same for an enemy's plain attack.
 * HOW: From the table of plain attacks.
 * WAITS: no.
 * Entry: the attack's number in its place; A only its high byte, and the carry go through the product.
 * Exit: nothing.
 */
void BattleNoteEnemyAttack(u16 a, bool c)
{
    note_action(a, c, enemy_attack_records + 1, enemy_attack_records + 2);
}
