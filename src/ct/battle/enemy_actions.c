/* What an enemy's technique or attack does: its record is looked up and its parts are carried out one by
   one. */
#include "ct.h"

enum {
    ACTION_RECORD = 11,       /* bytes of a technique's record */
    ATTACK_RECORD = 12,       /* bytes of an attack's record */
    FIGHTERS = 11,
    NO_ATTACK = 0xFF,
    ALWAYS_HITS = 0x20
};

/* Where the fields of one kind of action's records begin in the ROM. */
struct action_table {
    u32 flags;                /* 80: a miss does not end it, 40: it cannot miss, low bits: how many parts */
    u32 cost;                 /* 0 where there is none to note */
    u32 attack;               /* the number of the attack, FF for none */
    u32 effect;               /* the number of the added effect */
    u32 attacks;              /* the attacks' records themselves */
};

/* The product of two numbers, left in the battle's product place. The carry goes in and comes out. */
static bool multiply(u16 a, u16 b, bool carry)
{
    wr16(battle_factor_or_dividend, a);
    wr16(battle_factor_or_divisor, b);
    return BattleMultiply(carry).c;
}

/* The byte of a field that belongs to the part of the action now being done. */
static u16 part_of_action(void)
{
    u8 part = rd8(attack_step_number);
    return (u16)(part + rd16(tech_record_offset));
}

static bool carry_out_attack(const struct action_table *t, u8 attack)
{
    u16 from;
    u16 at;
    u8 kind;
    u16 i;
    bool carry = multiply(attack, ATTACK_RECORD, false);

    (void)carry;
    from = rd16(battle_product_or_quotient);
    wr16(step_record_offset, from);
    for (i = 0; i < ATTACK_RECORD; i++) {
        wr8(attack_step + i, rd8(t->attacks + (u16)(from + i)));
    }
    at = part_of_action();
    wr8(step_effect, rd8(t->effect + at));
    (void)BattleFetchAttackFlags();
    if (rd8(tech_wide_flags) & 0xC0) {
        wr8(attack_flags, rd8(attack_flags) | ALWAYS_HITS);
        wr8(tech_wide_flags, rd8(tech_wide_flags) & 0x7F);
    }
    if (t->cost != 0) {
        wr8(attack_answer_switches, rd8(t->cost + at));
    }
    wr8(attack_cleared_byte, 0);
    for (i = 0; i < FIGHTERS; i++) {
        wr8(states_given_marks + i, 0);
    }
    kind = rd8(attack_step);
    return BattleStepKind((u16)(kind << 1), 0, FIGHTERS, false).c;
}

static void carry_out_action(const struct action_table *t)
{
    u16 record;
    u8 attack;
    bool ended = false;
    bool carry = BattleClearResults().c;

    wr16(action_whole_damage, 0);
    (void)multiply(rd8(turn_action), ACTION_RECORD, carry);
    wr16(tech_record_offset, rd16(battle_product_or_quotient));
    wr8(attack_step_number, 0);
    wr8(attack_step_count, 0);
    wr8(tech_wide_flags, 0);
    wr8(shown_page, 0);
    record = rd16(tech_record_offset);
    if (rd8(t->flags + record) & 0x40) {
        wr8(tech_wide_flags, 0x40);
    }
    wr8(kept_target_count, rd8(targets_left));
    wr8(targets_left, rd8(kept_target_count));

    attack = rd8(t->attack + part_of_action());
    wr8(attack_step_record, attack);
    carry = true;
    if (attack != NO_ATTACK) {
        carry = carry_out_attack(t, attack);
        if (rd8(step_missed) & 0x80) {
            record = rd16(tech_record_offset);
            ended = (rd8(t->flags + record) & 0x80) != 0;
        }
    }
    if (!ended) {
        u8 more;
        inc8(attack_step_number);
        inc8(attack_step_count);
        record = rd16(tech_record_offset);
        more = rd8(t->flags + record) & 0x07;
        wr8(attack_number_3, more);
        if (more != 0) {
            (void)BattleAddUpResults(carry);
        }
    }
    wr8(attack_note, 0);
    wr8(attack_note + 1, 0);
    wr8(attack_note + 2, 0);
    wr8(attack_note + 3, 0);
}

/*
 * @routine C1:D7C4 BattleEnemyTechnique
 * WHAT IT DOES: Carries out the technique an enemy has chosen: who it hits, for how much and with what
 * added effect goes into the lists of results.
 * HOW: The technique's record of 11 bytes gives the attack. That attack's 12 bytes are copied to the
 * place of the attack in hand and its kind picks the routine that works it out. If the record has the
 * bit for it, the attack cannot miss. When the attack missed and the record says that a miss ends it, the
 * parts that would follow are left out; otherwise the results are added together. The number of targets
 * is copied away and straight back, which changes nothing.
 * WAITS: no.
 * Entry: the technique's number, the fighter acting and the list of targets are in their places.
 * Exit: nothing.
 */
void BattleEnemyTechnique(void)
{
    static const struct action_table t = { enemy_technique_records, enemy_technique_records + 2,
        enemy_technique_records + 4, enemy_technique_records + 7, enemy_technique_attacks };
    carry_out_action(&t);
}

/*
 * @routine C1:D8D1 BattleEnemyAttack
 * WHAT IT DOES: Carries out an enemy's plain attack, as the techniques are carried out but from the
 * tables of plain attacks.
 * HOW: The same steps with other tables. One field of the record, which a technique's turn notes, is
 * not looked at here.
 * WAITS: no.
 * Entry: the attack's number, the fighter acting and the list of targets are in their places.
 * Exit: nothing.
 */
void BattleEnemyAttack(void)
{
    static const struct action_table t = { enemy_attack_records, 0, enemy_attack_records + 4,
        enemy_attack_records + 7, enemy_plain_attacks };
    carry_out_action(&t);
}
