/*
 * What a step of an attack can do: heal, take states away, give one, strike, drain, steal and so on. Each
 * routine goes through the targets from the last to the first and enters the outcome for each.
 */
#include "ct.h"

/* How the step came out for the last target ($B200). */
enum { WORKED = 0x00, MISSED = 0x80 };

/* Leaves the last target behind. True while there are more. */
static bool more_targets(void)
{
    dec8(targets_left);
    return rd8(targets_left) != 0;
}

/* The end of most kinds. */
static struct r_a16_c step_worked(struct r_a16_y16_c noted)
{
    struct r_a16_c r = { W(HI(noted.a), 0), noted.c };

    wr8(step_missed, WORKED);
    return r;
}

/* Enters a miss for the target; its kind is in the scratch place. */
static void enter_miss(void)
{
    BattleFetchMissFlags();
    BattleEnterMiss();
    wr8(step_missed, MISSED);
}

/* The same with a given kind: 1 is for a target the attack does nothing to. */
static void miss(u8 kind)
{
    BattleFetchMissFlags();
    wr8(added_effect_value_1, kind);
    BattleEnterMiss();
    wr8(step_missed, MISSED);
}

/*
 * @routine C1:D221 BattleKindHeal
 * WHAT IT DOES: Attack kind 0: gives points back to each target.
 * HOW: The figures come from the step and the attacker's magic power.
 * WAITS: no.
 * Entry: the targets; the carry goes into a product's leftover. Exit: A's high byte and the carry of the last
 * note.
 */
struct r_a16_c BattleKindHeal(bool c)
{
    struct r_a16_y16_c noted = { 0, 0, false };

    noted.c = BattleFindAttacker(c);
    do {
        BattleFindTarget(noted.c);
        BattleFetchHealFigures();
        BattleGiveBackPoints();
        noted = BattleNoteLastAttack();
    } while (more_targets());
    return step_worked(noted);
}

/*
 * @routine C1:D23E BattleKindCure
 * WHAT IT DOES: Attack kind 1: takes harmful states away, and gives points back if the step says so.
 * HOW: Bit 6 of the step's second byte asks for the points.
 * WAITS: no.
 * Entry: the targets; the carry goes into a product's leftover. Exit: A's high byte and the carry of the last
 * note.
 */
struct r_a16_c BattleKindCure(bool c)
{
    struct r_a16_y16_c noted = { 0, 0, false };

    noted.c = BattleFindAttacker(c);
    do {
        BattleFindTarget(noted.c);
        BattleFetchStepPair();
        BattleClearStates();
        if (rd8(attack_number_1) & 0x40) {
            BattleFetchHealFigures();
            BattleGiveBackPoints();
        }
        noted = BattleNoteLastAttack();
    } while (more_targets());
    return step_worked(noted);
}

/*
 * Whether a state step fails by chance: a number below 100 against the chance the step and magic power give.
 */
static bool state_fails(bool c)
{
    u16 attacker;
    u8 v, share;

    if (rd8(attack_flags) & 0x20) {
        return false;
    }
    BattleFetchStrengthFigures();
    wr16(attack_number_3, rd16(attack_number_1));
    wr16(added_effect_value_1, rd16(attack_number_2));
    attacker = rd16(attacker_record);
    wr16(battle_factor_or_dividend, rd8(fighter_magic_power + attacker));
    share = rd8(added_effect_value_1);
    wr8(battle_factor_or_divisor, share);
    BattleDivide(c);
    v = rd8(battle_product_or_quotient);
    wr8(attack_number_1, (u8)(v + rd8(attack_number_3)));
    v = LO(BattleRandomBetween(100, 0).a);
    return v > rd8(attack_number_1);
}

/*
 * @routine C1:D267 BattleKindGiveState
 * WHAT IT DOES: Attack kind 2: gives each target a state, by chance.
 * HOW: The chance is the attacker's magic power divided by one number of the step, plus another. A target who
 * is guarded against the state counts as missed. An attack that never misses skips the draw.
 * WAITS: no.
 * Entry: the targets; the carry goes into a product's leftover. Exit: A's high byte and the carry of the last
 * note.
 */
struct r_a16_c BattleKindGiveState(bool c)
{
    struct r_a16_y16_c noted = { 0, 0, false };
    struct r_a16_c r;

    noted.c = BattleFindAttacker(c);
    do {
        r = BattleFindTarget(noted.c);
        if (state_fails(r.c)) {
            enter_miss();
        } else {
            BattleFetchStepPair();
            BattleGiveState(0);
            if (rd8(attack_number_1) == 0x80) {
                enter_miss();
            } else {
                wr8(step_missed, WORKED);
            }
        }
        noted = BattleNoteLastAttack();
    } while (more_targets());
    r.a = W(HI(noted.a), 0);
    r.c = noted.c;
    return r;
}

/*
 * The strike at one target, until it is known to miss or has done its damage. `y` goes through the routines
 * that hand it on.
 */
static void strike(u16 y)
{
    struct r_a16_c r;

    if (!(rd8(attack_flags) & 0x10)) {
        BattleFetchKindFigures();
        BattleEnemyShrugsOff();
        if (rd8(attack_number_1) != 0) {
            miss(1);
            return;
        }
    }
    if (!(rd8(attack_flags) & 0x20)) {
        r = BattleFetchHitFigures();
        r = BattleAttackerAccuracy(r.a, r.c);
        BattleTargetEvasion(r.a, r.c);
        y = BattleHitRoll();
        if (rd8(attack_number_1) == 0) {
            miss(0);
            return;
        }
    }
    BattleFetchStrengthFigures();
    y = BattleAttackStrength(y);
    BattleTargetDefence();
    y = BattleDamageTarget(y);
    if (rd8(attack_flags) & 0x04) {
        BattleFetchStepPair();
        y = BattleWeaponState(LO(y));
    }
    if (rd8(attack_flags) & 0x02) {
        BattleStealItem(LO(y));
    }
    wr8(step_missed, WORKED);
}

/*
 * @routine C1:D2DE BattleKindStrike
 * WHAT IT DOES: Attack kind 3: strikes each target for damage.
 * HOW: The attack's flags skip parts: bit 4 the look whether this kind of enemy shrugs it off, bit 5 the draw
 * whether it hits. Bits 2 and 1 add the weapon's state and the theft of an item. A plain attack by a member
 * stops after one target.
 * WAITS: no.
 * Entry: the targets; y goes through; the carry goes into a product's leftover. Exit: A's high byte, y and
 * the carry of the last note.
 */
struct r_a16_y16_c BattleKindStrike(u16 y, bool c)
{
    struct r_a16_y16_c noted = { 0, y, false };
    u8 left;

    noted.c = BattleFindAttacker(c);
    for (;;) {
        BattleFindTarget(noted.c);
        strike(noted.y);
        noted = BattleNoteLastAttack();
        noted.a = 0;
        if (rd8(attack_marks) & 0x02) {
            return noted;
        }
        dec8(targets_left);
        left = rd8(targets_left);
        if (left == 0) {
            return noted;
        }
        if (left & 0x80) {
            wr8(targets_left, 0);
            return noted;
        }
    }
}

/*
 * @routine C1:D370 BattleKindNothing
 * WHAT IT DOES: Attack kind 4: nothing.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleKindNothing(void)
{
}

/*
 * @routine C1:D371 BattleKindDrain
 * WHAT IT DOES: Attack kind 5: takes HP, MP or both from each target for the attacker.
 * HOW: Bit 7 of the step's second byte asks for HP, bit 6 for MP; its third byte is the strength of both.
 * Before the MP the first figure is set to 20, which the draining does not look at.
 * WAITS: no.
 * Entry: the targets; the carry goes into a product's leftover. Exit: A's high byte and the carry of the last
 * note.
 */
struct r_a16_c BattleKindDrain(bool c)
{
    struct r_a16_y16_c noted = { 0, 0, false };

    BattleFetchStepPair();
    wr8(added_effect_kept, rd8(attack_number_1));
    noted.c = BattleFindAttacker(c);
    do {
        BattleFindTarget(noted.c);
        BattleFetchStepPair();
        wr8(added_effect_value_2, rd8(attack_number_1));
        wr8(shown_page, 0);
        if (rd8(added_effect_value_2) & 0x80) {
            wr8(attack_number_3, 3);
            BattleDrain();
            inc8(shown_page);
        }
        if (rd8(added_effect_value_2) & 0x40) {
            wr8(attack_number_3, 7);
            wr8(attack_number_1, 20);
            BattleDrain();
        }
        noted = BattleNoteLastAttack();
    } while (more_targets());
    return step_worked(noted);
}

/*
 * @routine C1:D3BF BattleKindSteal
 * WHAT IT DOES: Attack kind 6: tries to take an item from the target.
 * HOW: The answer 254 is entered as a miss, 255 only noted as one; both notes are written over at the end.
 * WAITS: no.
 * Entry: the target; y goes through; the carry goes into a product's leftover. Exit: A's high byte and the
 * carry of the last note.
 */
struct r_a16_c BattleKindSteal(u8 y, bool c)
{
    u8 answer;

    BattleFindTarget(BattleFindAttacker(c));
    BattleFetchStepPair();
    BattleStealItem(y);
    answer = rd8(attack_number_1);
    if (answer == 0xFE) {
        miss(0);
    } else if (answer == 0xFF) {
        wr8(step_missed, MISSED);
    }
    return step_worked(BattleNoteLastAttack());
}

/*
 * @routine C1:D3F4 BattleKindHealForLife
 * WHAT IT DOES: Attack kind 7: gives points back to each target, and costs the attacker all the HP he has.
 * HOW: The healing of kind 0; then the attacker's HP are entered as his loss. The place it is shown at is
 * that of the last target, not his own.
 * WAITS: no.
 * Entry: the targets; the carry goes into a product's leftover. Exit: A's high byte and the carry of the
 * place's sum.
 */
struct r_a16_c BattleKindHealForLife(bool c)
{
    struct r_a16_c r = BattleKindHeal(c);
    u16 attacker = rd16(attacker_record), at;
    u8 who;

    wr16(points_in_hand, rd16(fighter_hp + attacker));
    who = rd8(turn_actor);
    wr8(points_kind, 0);
    BattleEnterResult(who, r.c);
    wr8(shown_page, 0);
    r = BattleTargetSlot();
    at = W(HI(r.a), rd8(battle_work_table));
    wr8(shown_points + at, rd8(points_in_hand));
    wr8(shown_points + 1 + at, rd8(points_in_hand + 1));
    wr8(shown_points + 2 + at, 1);
    wr8(step_missed, WORKED);
    r.a = W(HI(r.a), 0);
    return r;
}

/*
 * @routine C1:D431 BattleKindStrikeAgain
 * WHAT IT DOES: Attack kind 8: strikes all targets again and again, as many times as the step says.
 * HOW: Each round is a strike of kind 3 and goes on a page of its own in the list shown. After a round that
 * hit, the next ones cannot miss. At the end the whole damage is entered for the last target in the battle's
 * own list.
 * WAITS: no.
 * Entry: the targets; y goes through. Exit: A's high byte and the carry of the last note.
 */
struct r_a16_c BattleKindStrikeAgain(u16 y)
{
    struct r_a16_y16_c noted;
    struct r_a16_c r;
    u8 who;

    BattleFetchStepPair();
    wr8(battle_count_in_hand, rd8(attack_number_1));
    wr8(shown_page, 0);
    wr8(attack_step_number, 0);
    wr8(step_missed, MISSED);
    wr8(kept_target_count, rd8(targets_left));
    do {
        if (rd8(step_missed) == WORKED) {
            wr8(attack_flags, 0x20);
        }
        wr8(targets_left, rd8(kept_target_count));
        wr8(kept_step_effect, rd8(step_effect));
        y = BattleKindStrike(y, true).y;
        wr8(step_effect, rd8(kept_step_effect));
        inc8(shown_page);
        dec8(battle_count_in_hand);
    } while (rd8(battle_count_in_hand) != 0);
    wr16(points_in_hand, rd16(action_whole_damage));
    who = rd8(struck_fighter);
    wr8(points_kind, 0);
    BattleEnterResult(who, true);
    noted = BattleNoteLastAttack();
    r.a = noted.a;
    r.c = noted.c;
    return r;
}

/*
 * @routine C1:D48F BattleKindUnused
 * WHAT IT DOES: Nothing: the entry for all attack kinds without a routine of their own.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleKindUnused(void)
{
}

/*
 * @routine C1:D490 BattleItemHeal
 * WHAT IT DOES: An item that gives points back to each target.
 * HOW: The healing of kind 0 with the item's figures.
 * WAITS: no.
 * Entry: the targets; the carry goes into a product's leftover. Exit: A's high byte and the carry of the last
 * note.
 */
struct r_a16_c BattleItemHeal(bool c)
{
    struct r_a16_y16_c noted = { 0, 0, false };

    noted.c = BattleFindAttacker(c);
    do {
        BattleFindTarget(noted.c);
        BattleFetchItemHealFigures();
        BattleGiveBackPoints();
        noted = BattleNoteLastAttack();
    } while (more_targets());
    return step_worked(noted);
}

/*
 * @routine C1:D4AD BattleItemCure
 * WHAT IT DOES: An item that takes harmful states away, and gives points back if its record says so.
 * HOW: As kind 1 with the item's figures.
 * WAITS: no.
 * Entry: the targets; the carry goes into a product's leftover. Exit: A's high byte and the carry of the last
 * note.
 */
struct r_a16_c BattleItemCure(bool c)
{
    struct r_a16_y16_c noted = { 0, 0, false };

    noted.c = BattleFindAttacker(c);
    do {
        BattleFindTarget(noted.c);
        BattleFetchItemCure();
        BattleClearStates();
        if (rd8(attack_number_1) & 0x40) {
            BattleFetchItemHealFigures();
            BattleGiveBackPoints();
        }
        noted = BattleNoteLastAttack();
    } while (more_targets());
    return step_worked(noted);
}

/*
 * @routine C1:D4D6 BattleItemState
 * WHAT IT DOES: An item that gives each target a state.
 * HOW: The state comes from the item's record; there is no draw.
 * WAITS: no.
 * Entry: the targets; the carry goes into a product's leftover. Exit: A's high byte and the carry of the last
 * note.
 */
struct r_a16_c BattleItemState(bool c)
{
    struct r_a16_y16_c noted = { 0, 0, false };
    struct r_a16_c r;

    noted.c = BattleFindAttacker(c);
    do {
        BattleFindTarget(noted.c);
        BattleFetchItemState();
        BattleGiveState(0);
        wr8(step_missed, WORKED);
        noted = BattleNoteLastAttack();
    } while (more_targets());
    r.a = W(HI(noted.a), 0);
    r.c = noted.c;
    return r;
}

/*
 * @routine C1:D4F3 BattleKindClearStateBit6
 * WHAT IT DOES: The last attack kind: takes bit 6 of the first state byte away from the target.
 * HOW: The last target only.
 * WAITS: no.
 * Entry: the target; the carry goes into a product's leftover. Exit: A's high byte and the carry of finding
 * him.
 */
struct r_a16_c BattleKindClearStateBit6(bool c)
{
    struct r_a16_c r = BattleFindTarget(c);
    u16 target = rd16(target_record);

    clear8(fighter_down_state + target, 0x40);
    wr8(step_missed, WORKED);
    r.a = W(HI(r.a), 0);
    return r;
}

/*
 * @routine C1:D507 BattleKindUnusedReturn
 * WHAT IT DOES: Nothing. Nothing is known to reach it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleKindUnusedReturn(void)
{
}

/*
 * @routine C1:D508 BattleNoteLastAttack
 * WHAT IT DOES: Notes for the target what was done to him and by whom, so that his script can ask for it.
 * HOW: Copies the four bytes to his own four.
 * WAITS: no.
 * Entry: the targets. Exit: A's high byte 0, y 4, carry set.
 */
struct r_a16_y16_c BattleNoteLastAttack(void)
{
    enum { NOTE_BYTES = 4 };
    struct r_a16_y16_c r = { 0, NOTE_BYTES, true };
    u8 last = (u8)(rd8(targets_left) - 1);
    u8 at = (u8)(rd8(turn_targets + last) << 2);
    u16 i;

    for (i = 0; i < NOTE_BYTES; i++) {
        r.a = rd8(attack_note + i);
        wr8(last_attack_notes + at + i, LO(r.a));
    }
    return r;
}
