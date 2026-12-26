/*
 * The figures a step of an attack works with: each routine puts two or three of them, from the step's record
 * or the fighters', where the strike, the states or the healing look for them.
 */
#include "ct.h"

/*
 * @routine C1:D132 BattleFetchHealFigures
 * WHAT IT DOES: Fetches the figures for giving points back by an attack's step.
 * HOW: The attacker's magic power, the step's strength without its upper 3 bits, and what it gives back.
 * WAITS: no.
 * Entry: the step and the attacker. Exit: the three figures.
 */
void BattleFetchHealFigures(void)
{
    u16 attacker;

    wr16(attack_number_1, 0);
    wr16(attack_number_2, 0);
    wr16(attack_number_3, 0);
    attacker = rd16(attacker_record);
    wr8(attack_number_1, rd8(fighter_magic_power + attacker));
    wr8(attack_number_2, rd8(attack_step + 1) & 0x1F);
    wr8(attack_number_3, rd8(attack_step + 2));
}

/*
 * @routine C1:D14F BattleFetchStepPair
 * WHAT IT DOES: Fetches the second and third byte of an attack's step, for states and other kinds.
 * HOW: Two copies.
 * WAITS: no.
 * Entry: the step. Exit: the two figures.
 */
void BattleFetchStepPair(void)
{
    wr16(attack_number_1, 0);
    wr16(attack_number_2, 0);
    wr8(attack_number_1, rd8(attack_step + 1));
    wr8(attack_number_2, rd8(attack_step + 2));
}

/*
 * @routine C1:D160 BattleFetchKindFigures
 * WHAT IT DOES: Fetches the kinds of enemy a step does nothing to, and the target's kind.
 * HOW: Two copies.
 * WAITS: no.
 * Entry: the step and the target. Exit: the two figures.
 */
void BattleFetchKindFigures(void)
{
    u16 target;

    wr16(attack_number_1, 0);
    wr16(attack_number_2, 0);
    wr8(attack_number_1, rd8(attack_step + 10));
    target = rd16(target_record);
    wr8(attack_number_2, rd8(fighter_kind_bits + target));
}

/*
 * @routine C1:D174 BattleFetchHitFigures
 * WHAT IT DOES: Fetches the attacker's accuracy and the target's evasion for a step.
 * HOW: The step says which byte of each record is meant.
 * WAITS: no.
 * Entry: the step, the attacker and the target. Exit: the two figures; A the second, high byte 0; the carry
 * of the second record's sum.
 */
struct r_a16_c BattleFetchHitFigures(void)
{
    struct r_a16_c r = { 0, false };
    u16 at;

    wr16(attack_number_1, 0);
    wr16(attack_number_2, 0);
    at = rd8(attack_step + 3);
    at = (u16)(at + rd16(attacker_record));
    wr8(attack_number_1, rd8(fighter_record + at));
    at = rd8(attack_step + 4);
    at = add16(at, rd16(target_record), &r.c);
    r.a = rd8(fighter_record + at);
    wr8(attack_number_2, LO(r.a));
    return r;
}

/*
 * @routine C1:D1A0 BattleFetchStepPairUnused
 * WHAT IT DOES: The same as the fetch of a step's second and third byte. Nothing is known to reach it.
 * HOW: One call.
 * WAITS: no.
 * Entry: the step. Exit: the two figures.
 */
void BattleFetchStepPairUnused(void)
{
    BattleFetchStepPair();
}

/*
 * @routine C1:D1A4 BattleFetchStrengthFigures
 * WHAT IT DOES: Fetches the two bytes of a step that say how its strength or its chance is worked out.
 * HOW: Two copies.
 * WAITS: no.
 * Entry: the step. Exit: the two figures.
 */
void BattleFetchStrengthFigures(void)
{
    wr16(attack_number_1, 0);
    wr16(attack_number_2, 0);
    wr8(attack_number_1, rd8(attack_step + 5));
    wr8(attack_number_2, rd8(attack_step + 6));
}

/*
 * @routine C1:D1B5 BattleFetchMissFlags
 * WHAT IT DOES: Fetches how a miss of this step is shown.
 * HOW: One copy.
 * WAITS: no.
 * Entry: the step. Exit: the third figure.
 */
void BattleFetchMissFlags(void)
{
    wr8(attack_number_3, rd8(attack_step + 11));
}

/*
 * @routine C1:D1BB BattleFetchGearEffect
 * WHAT IT DOES: Fetches the added effect of the attacker's weapon.
 * HOW: Two bytes of the attacker's record.
 * WAITS: no.
 * Entry: the attacker. Exit: the two figures.
 */
void BattleFetchGearEffect(void)
{
    u16 attacker;

    wr16(added_effect_value_2, 0);
    wr16(added_effect_kept, 0);
    attacker = rd16(attacker_record);
    wr8(added_effect_kept, rd8(fighter_weapon_effect + attacker));
    wr8(added_effect_value_2, rd8(fighter_weapon_effect_value + attacker));
}

/*
 * @routine C1:D1CF BattleFetchStepPairUnusedAgain
 * WHAT IT DOES: The same as the fetch of a step's second and third byte. Nothing is known to reach it.
 * HOW: One call.
 * WAITS: no.
 * Entry: the step. Exit: the two figures.
 */
void BattleFetchStepPairUnusedAgain(void)
{
    BattleFetchStepPair();
}

/* Where an item's 4 bytes begin in the table of what items do. */
static u8 item_place(void)
{
    return (u8)(rd8(turn_action) << 2);
}

/*
 * @routine C1:D1D3 BattleFetchItemHealFigures
 * WHAT IT DOES: Fetches the figures for giving points back by an item.
 * HOW: The fourth byte of the item's record is the strength, without its upper 2 bits, the third the
 * multiplier, the second what it gives back.
 * WAITS: no.
 * Entry: the item. Exit: the three figures.
 */
void BattleFetchItemHealFigures(void)
{
    u8 at;

    wr16(attack_number_1, 0);
    wr16(attack_number_2, 0);
    wr16(attack_number_3, 0);
    at = item_place();
    wr8(attack_number_1, rd8(item_effects + 3 + at) & 0x3F);
    wr8(attack_number_2, rd8(item_effects + 2 + at) & 0x0F);
    wr8(attack_number_3, rd8(item_effects + 1 + at));
}

/*
 * @routine C1:D1F9 BattleFetchItemCure
 * WHAT IT DOES: Fetches what an item that takes states away does besides.
 * HOW: The fourth byte of the item's record.
 * WAITS: no.
 * Entry: the item. Exit: the first figure.
 */
void BattleFetchItemCure(void)
{
    u8 at;

    wr16(attack_number_1, 0);
    at = item_place();
    wr8(attack_number_1, rd8(item_effects + 3 + at));
}

/*
 * @routine C1:D20A BattleFetchItemState
 * WHAT IT DOES: Fetches the state an item gives.
 * HOW: The second byte of the item's record is the row of states, the third the bits in it.
 * WAITS: no.
 * Entry: the item. Exit: the first two figures.
 */
void BattleFetchItemState(void)
{
    u8 at;

    wr16(attack_number_1, 0);
    at = item_place();
    wr8(attack_number_1, rd8(item_effects + 1 + at));
    wr8(attack_number_2, rd8(item_effects + 2 + at));
}
