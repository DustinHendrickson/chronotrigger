/* A party member's attack or tech, step by step: up to three, one for each of those who take part. */
#include "ct.h"

enum { NONE = 0xFF, FIRST_ENEMY = 3, FIGHTERS = 11, TECH_RECORD = 11, STEP_BYTES = 12, STEPS = 3 };

/* Finds the tech's record and the characters who take part. */
static void find_tech(bool c)
{
    u16 at, group;

    wr16(battle_factor_or_dividend, rd8(turn_action));
    wr16(battle_factor_or_divisor, TECH_RECORD);
    BattleMultiply(c);
    wr16(tech_record_offset, rd16(battle_product_or_quotient));
    at = rd16(tech_record_offset);
    group = rd8(tech_data_records + at) & 0x7F;
    wr16(battle_work_first, group);
    wr16(tech_group_offset, (u16)((group << 1) + rd16(battle_work_first)));
    group = rd16(tech_group_offset);
    wr8(tech_characters, rd8(tech_groups + group));
    wr8(tech_characters + 1, rd8(tech_groups + 1 + group));
    wr8(tech_characters + 2, rd8(tech_groups + 2 + group));
}

/* A byte of the tech's record that differs from step to step; `c` becomes the carry of the sum. */
static u8 byte_of_step(u32 first, bool *c)
{
    u16 at = rd8(attack_step_number);

    *c = false;
    at = add16(at, rd16(tech_record_offset), c);
    return rd8(first + at);
}

/* Copies the step's own record to work RAM. */
static void load_step(u8 step, bool c)
{
    u16 from, i;

    wr16(battle_factor_or_dividend, step);
    wr16(battle_factor_or_divisor, STEP_BYTES);
    BattleMultiply(c);
    from = rd16(battle_product_or_quotient);
    wr16(step_record_offset, from);
    for (i = 0; i < STEP_BYTES; i++) {
        wr8(attack_step + i, rd8(attack_step_records + from));
        from++;
    }
}

/* Whether a fighter stands in the battle; A's high byte is part of the number. */
static bool stands(u16 who)
{
    return rd8(who_stands + who) != NONE;
}

/*
 * Makes sure that a plain attack has a target who stands: the one chosen, the one who stands in for him, or
 * one drawn. `high` is A's high byte. False if no enemy is left.
 */
static bool settle_target(u8 high)
{
    u16 who;
    u8 chosen;

    for (who = FIRST_ENEMY; !stands(who);) {
        who++;
        if (who >= FIGHTERS) {
            inc8(action_failed);
            return false;
        }
    }
    chosen = rd8(chosen_targets);
    who = W(high, chosen);
    if (chosen != NONE && !stands(who)) {
        who = W(high, rd8(fighter_stand_in + who));
    }
    if (chosen == NONE || !stands(who)) {
        do {
            who = BattleRandomBetween(W(high, FIGHTERS), FIRST_ENEMY).a;
            high = HI(who);
        } while (!stands(who));
    }
    wr8(chosen_targets, LO(who));
    wr8(turn_targets, LO(who));
    BattleOrderMainTarget(false);
    return true;
}

/* Writes down who acts and how, for the targets' notes and for the display. */
static void note_attack(void)
{
    enum { SHOW_TECH = 2 };
    u16 tech = rd16(tech_record_offset);
    u8 v;

    v = rd8(tech_data_records + 2 + tech);
    v |= rd8(turn_actor);
    wr8(attack_note, v);
    wr8(attack_note + 1, rd8(turn_action));
    wr8(attack_note + 2, rd8(tech_data_records + 3 + tech));
    wr8(attack_note + 3, 0);
    if (rd8(action_kind) != SHOW_TECH) {
        wr8(attack_note + 1, 0);
        wr8(action_number, (u8)(rd8(attack_step + 5) - 1));
    }
    v = rd8(tech_characters + 1);
    wr8(action_partners, v);
    if (v == NONE) {
        return;
    }
    wr8(action_partners, rd8(member_place_of + v));
    v = rd8(tech_characters + 2);
    wr8(action_partners + 1, v);
    if (v == NONE) {
        return;
    }
    wr8(action_partners + 1, rd8(member_place_of + v));
}

/* Empties the marks a step leaves behind, and carries out the step by its kind. */
static struct r_a16_c run_step(void)
{
    u16 i, kind;

    wr8(attack_cleared_byte, 0);
    for (i = 0; i < FIGHTERS; i++) {
        wr8(states_given_marks + i, 0);
    }
    for (i = 0; i < 9; i++) {
        wr8(any_enemy_falls + i, 0);
    }
    kind = (u16)(rd8(attack_step) << 1);
    return BattleStepKind(kind, 0, FIGHTERS, false);
}

/*
 * Goes through the steps. True if all were done and the results are to be added up; else the attack ends as
 * it is, and `r` is A and the carry.
 */
static bool run_steps(struct r_a16_c *r)
{
    enum { SHOW_TECH = 2, NO_STEP = 0x80, STOP_ON_MISS = 0x80, MISSED = 0x80 };
    u16 at;
    u8 v, high;
    bool c;

    do {
        wr8(targets_left, rd8(kept_target_count));
        v = byte_of_step(tech_data_records + 5, &c);
        wr8(attack_step_record, v);
        if (!(v & NO_STEP)) {
            load_step(v, c);
            r->a = 0;
            r->c = true;
            v = rd8(attack_step_number);
            v = rd8(tech_characters + v);
            v = rd8(member_place_of + v);
            if (v == NONE) {
                return false;
            }
            wr8(step_actor, v);
            wr8(step_effect, byte_of_step(tech_data_records + 8, &c));
            high = HI(BattleFetchAttackFlags());
            v = rd8(attack_flags);
            wr8(attack_flags, v | rd8(tech_wide_flags));
            v = rd8(step_actor);
            wr8(turn_actor, v);
            if (v < FIRST_ENEMY) {
                if (rd8(action_kind) != SHOW_TECH && !settle_target(high)) {
                    r->a = W(high, 0);
                    return false;
                }
                note_attack();
            }
            *r = run_step();
            inc8(shown_page);
            at = rd16(tech_record_offset);
            if ((rd8(attacker_record + 1 + at) & STOP_ON_MISS) && (rd8(step_missed) & MISSED)) {
                return false;
            }
        }
        inc8(attack_step_number);
        inc8(attack_step_count);
    } while (rd8(attack_step_number) < STEPS);
    r->a = 0;
    r->c = true;
    at = rd16(tech_record_offset);
    v = rd8(tech_data_records + 1 + at) & 0x07;
    wr8(attack_number_3, v);
    return v != 0;
}

/*
 * @routine C1:D523 BattleMemberTechnique
 * WHAT IT DOES: Carries out a party member's attack or tech: what each step does to each target goes into the
 * lists of results.
 * HOW: The tech's record names the characters and up to three steps, one after the other, with the figures of
 * each. A plain attack whose target is gone takes the stand-in or draws another enemy. Two flags of the
 * record go to every step. A step that missed should end the tech if the record says so, but that flag is
 * read from work RAM at the record's offset, not from the record. At the end the steps' results are added up
 * if the record asks for it. If somebody has not the MP or has his techs locked, nothing is done, except in a
 * plain attack.
 * WAITS: no.
 * Entry: the tech and its targets. Exit: the lists; A's high byte and the carry as the last call left them.
 */
struct r_a16_c BattleMemberTechnique(void)
{
    struct r_a16_c r = BattleClearResults();
    u16 at, cannot;

    wr16(action_whole_damage, 0);
    wr8(theft_outcome, 0);
    find_tech(r.c);
    cannot = BattleCannotUseTech();
    if (LO(cannot) != 0 && !(rd8(member_order_kind) & 0x80)) {
        r.a = W(HI(cannot), 0);
        r.c = true;
    } else {
        wr8(attack_step_number, 0);
        wr8(attack_step_count, 0);
        wr8(tech_wide_flags, 0);
        wr8(shown_page, 0);
        at = rd16(tech_record_offset);
        if (rd8(tech_data_records + 1 + at) & 0x40) {
            set8(tech_wide_flags, 0x20);
        }
        if (rd8(tech_data_records + 1 + at) & 0x20) {
            set8(tech_wide_flags, 0x10);
        }
        wr8(kept_target_count, rd8(targets_left));
        if (run_steps(&r)) {
            r = BattleAddUpResults(true);
        }
    }
    wr8(attack_note, 0);
    wr8(attack_note + 1, 0);
    wr8(attack_note + 2, 0);
    wr8(attack_note + 3, 0);
    return r;
}

/*
 * @routine C1:D74F BattleCannotUseTech
 * WHAT IT DOES: Tells whether somebody who takes part in a tech has too little MP for it, or his techs
 * locked.
 * HOW: Each one's cost, lowered by what he wears, against his MP. The menu's mark for a lock is looked at
 * first, then the state itself if the MP are more than the cost; with just enough MP the state is not looked
 * at.
 * WAITS: no.
 * Entry: the tech and who takes part. Exit: A 255 if it cannot be used, else 0, also in its place.
 */
u16 BattleCannotUseTech(void)
{
    enum { RECORD_SIZE = 0x80, LOCKED = 0x08 };
    u16 part, who, record, a, cost;
    u8 character;

    wr8(battle_count_in_hand, 0);
    do {
        part = rd8(battle_count_in_hand);
        character = rd8(tech_characters + part);
        if (character != NONE) {
            who = rd8(member_place_of + character);
            if (rd8(member_techs_locked + who) != 0) {
                wr8(tech_cannot_be_used, NONE);
                return NONE;
            }
            wr16(battle_factor_or_divisor, who);
            wr16(battle_division_rest, who);
            wr16(battle_factor_or_dividend, RECORD_SIZE);
            BattleMultiply(false);
            wr16(payer_record_or_mp, rd16(battle_product_or_quotient));
            part = (u8)(rd8(battle_count_in_hand) << 1);
            cost = BattleTechCostOf(part, rd8(turn_action), false);
            who = rd16(battle_division_rest);
            a = W(HI(cost), rd8(member_accessories + who));
            cost = BattleSaveMp(a, cost).y;
            record = rd16(payer_record_or_mp);
            wr16(payer_record_or_mp, rd16(fighter_mp + record));
            who = rd16(payer_record_or_mp);
            if (cost != who && (cost > who || (rd8(fighter_ailments + record) & LOCKED))) {
                wr8(tech_cannot_be_used, NONE);
                return NONE;
            }
        }
        inc8(battle_count_in_hand);
    } while (rd8(battle_count_in_hand) < STEPS);
    wr8(tech_cannot_be_used, 0);
    return 0;
}
