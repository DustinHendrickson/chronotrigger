/* What equipment does for a member at the start of a battle, beyond its power: figures raised, guards,
   effects of accessories. */
#include "ct.h"

enum {
    NOBODY = 0xFF,
    MOST_HIT_POINTS = 999,
    /* numbers of accessories */
    MORE_LIFE = 0xA0,
    MOST_LIFE = 0xA1,
    EXPERIENCE_TO_MONEY = 0xA9,
    SETS_A_STATE = 0xAB,
    SURER_CRITICAL = 0xB3
};

/* Notes a member's accessory, and counts those that turn experience into money. */
static void note_accessory(u32 worn, u32 note)
{
    u8 accessory = rd8(worn);

    wr8(note, accessory);
    if (accessory == EXPERIENCE_TO_MONEY) {
        inc8(money_for_experience);
    }
}

/*
 * @routine FD:AE99 BattleNoteAccessories
 * WHAT IT DOES: Notes what accessories the party wears, and whether one of them turns experience into money.
 * HOW: Three copies and a count.
 * WAITS: no.
 * Entry: the party's records. Exit: nothing.
 */
void BattleNoteAccessories(void)
{
    wr8(money_for_experience, 0);
    note_accessory(fighter_accessory, member_accessories);
    note_accessory(second_member_accessory, member_accessories + 1);
    note_accessory(third_member_accessory, member_accessories + 2);
}

static void state_from_accessory(u32 worn, u32 states)
{
    if (rd8(worn) == SETS_A_STATE) {
        wr8(states, rd8(states) | 0x04);
    }
}

/*
 * @routine FD:AEC4 BattleAccessoryGivesState
 * WHAT IT DOES: Gives a lasting guard to each member who wears one kind of accessory.
 * HOW: One bit in the row of guards behind the first.
 * WAITS: no.
 * Entry: the party's records. Exit: nothing.
 */
void BattleAccessoryGivesState(void)
{
    state_from_accessory(fighter_accessory, fighter_immunities);
    state_from_accessory(second_member_accessory, second_member_guards_ill);
    state_from_accessory(third_member_accessory, third_member_guards_ill);
}

/*
 * @routine FD:B033 BattleItemRecord
 * WHAT IT DOES: Finds the record of an item in the ROM.
 * HOW: Weapons, armour, helmets, accessories and the items to use each have a table of their own, with
 * records of 5, 3, 3, 4 and 4 bytes; the number tells which. For a number behind the last item the offset
 * that came in goes out.
 * WAITS: no.
 * Entry: A the item, X an offset. Exit: X the record's offset in its bank.
 */
u16 BattleItemRecord(u16 a, u16 x)
{
    static const struct { u8 first, end, bytes; u16 table; } kinds[] = {
        { 0x00, 0x5A, 5, 0x0262 },
        { 0x5A, 0x7B, 3, 0x047E },
        { 0x7B, 0x94, 3, 0x04E1 },
        { 0x94, 0xBC, 4, 0x052C },
        { 0xBC, 0xF2, 4, 0x05CC }
    };
    u8 item = LO(a);
    u8 high = HI(a);
    u16 i;

    for (i = 0; i < 5; i++) {
        if (item < kinds[i].end) {
            wr16(battle_factor_or_dividend, W(high, item - kinds[i].first));
            wr16(battle_factor_or_divisor, W(high, kinds[i].bytes));
            (void)BattleFarMultiply(i != 0);
            return (u16)(rd16(battle_product_or_quotient) + kinds[i].table);
        }
    }
    return x;
}

/*
 * @routine FD:B141 BattleWeaponRaisesFigures
 * WHAT IT DOES: Raises a member's figures by what his weapon gives.
 * HOW: The weapon's record names an entry of the table of such gifts; 0 is none.
 * WAITS: no.
 * Entry: the record's offset at $08, the member's record at $00, the table at $0E. Exit: nothing.
 */
void BattleWeaponRaisesFigures(void)
{
    u16 weapon = rd16(battle_work_second);
    u8 gift = rd8(item_entry_4 + weapon);

    if (gift != 0) {
        (void)BattleRaiseFigures(gift);
    } else {
        BattleFiguresRaised();
    }
}

/*
 * @routine FD:B14D BattleRaiseFigures
 * WHAT IT DOES: Raises some of a member's figures by the same amount.
 * HOW: An entry has a byte with a bit for each figure, from the highest: strength, speed, stamina, accuracy,
 * evasion, magic, magic defence; and a byte with the amount. Speed stops at 16, evasion at 255 and the others
 * at 99.
 * WAITS: no.
 * Entry: A the entry's number, the member's record at $00, the table at $0E. Exit: the carry.
 */
bool BattleRaiseFigures(u16 a)
{
    const struct { u32 figure; u8 most; } raised[] = {
        { record_strength, 0x63 }, { record_speed, 0x10 }, { record_stamina, 0x63 },
            { target_spread_or_accuracy, 0x63 },
        { area_entry_or_evasion, 0xFF }, { record_magic, 0x63 }, { record_magic_defence, 0x63 }
    };
    u16 at = (u16)(a << 1);
    u16 i;
    bool carry = false;

    at = (u16)(at + rd16(battle_work_table));
    wr16(battle_work_fourth, at);
    wr8(battle_work_third, rd8(item_entry_1 + at));
    wr8(battle_work_record, rd8(battle_data_bank + at));
    for (i = 0; i < 7; i++) {
        u8 bits;
        if (i != 0) {
            bits = rd8(battle_work_record);
            carry = (bits & 0x80) != 0;
            wr8(battle_work_record, (u8)(bits << 1));
        }
        bits = rd8(battle_work_record);
        if (bits & 0x80) {
            u16 member = rd16(battle_work_first);
            u8 value = rd8(raised[i].figure + member);
            carry = false;
            value = add8(value, rd8(battle_work_third), &carry);
            if (raised[i].most != 0xFF) {
                carry = value >= raised[i].most;
            }
            wr8(raised[i].figure + member, carry ? raised[i].most : value);
        }
    }
    BattleFiguresRaised();
    return carry;
}

/*
 * @routine FD:B200 BattleFiguresRaised
 * WHAT IT DOES: Nothing: the common end of the two routines before it.
 * HOW: It only returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleFiguresRaised(void)
{
}

/* The most hit points of a member with an accessory that adds to them. */
static void raise_life(u16 record, u8 shift)
{
    u16 most = rd16(fighter_max_hp + record) >> shift;

    most = (u16)(most + rd16(fighter_max_hp + record));
    wr16(fighter_max_hp + record, most < MOST_HIT_POINTS ? most : MOST_HIT_POINTS);
}

/*
 * @routine FD:B363 BattleAccessoryAtStart
 * WHAT IT DOES: Gives a member the state his accessory brings, and more hit points if it is one of two kinds.
 * HOW: The accessory's record, copied into the member's, says in which row of states and which bits. One of
 * the two kinds adds a quarter to the most hit points, the other a half, up to 999. A second mark of the
 * record is tested, but nothing depends on it.
 * WAITS: no.
 * Entry: Y the place in the party. Exit: nothing.
 */
void BattleAccessoryAtStart(u16 y)
{
    u16 record;

    wr16(battle_work_first, 0);
    wr16(battle_work_fighter, 0);
    wr16(battle_work_record, 0);
    if (rd8(who_stands + y) == NOBODY) {
        return;
    }
    record = W(LO(y), HI(y)) >> 1;
    wr16(battle_work_fighter, record);
    if (rd8(fighter_accessory_starts + record) & 0x80) {
        u16 row;
        u8 states;
        wr8(battle_work_first, rd8(fighter_accessory_value + record));
        wr8(battle_work_record, rd8(fighter_accessory_row + record));
        row = (u16)(record + rd16(battle_work_record));
        states = rd8(fighter_down_state + row);
        wr8(fighter_down_state + row, states | rd8(battle_work_first));
    }
    record = rd16(battle_work_fighter);
    (void)rd8(fighter_accessory_starts + record);
    if (rd8(fighter_accessory + record) == MORE_LIFE) {
        raise_life(record, 2);
    } else if (rd8(fighter_accessory + record) == MOST_LIFE) {
        raise_life(record, 1);
    }
}

/*
 * @routine FD:B3EB BattleWeaponSurerCritical
 * WHAT IT DOES: Raises the chance of a critical hit to 50 in 100 for a member with one of two weapons.
 * HOW: The caller has seen that he also wears the accessory it takes.
 * WAITS: no.
 * Entry: X the member's record. Exit: nothing.
 */
void BattleWeaponSurerCritical(u16 x)
{
    u8 weapon = rd8(fighter_weapon + x);

    if (weapon == 0x3D || weapon == 0x42) {
        wr8(fighter_critical_chance + x, 50);
    }
}

/*
 * @routine FD:B3FE BattleMemberElements
 * WHAT IT DOES: Sets how a member takes the four elements: as usual, and his own a little better.
 * HOW: The figure for an element divides 4 times the damage, so 4 is the usual one; for his own he gets 5.
 * His element is a bit of the record's second byte.
 * WAITS: no.
 * Entry: X the place in the party, Y his record. Exit: nothing.
 */
void BattleMemberElements(u16 x, u16 y)
{
    u8 elements;

    if (rd8(who_stands + x) == NOBODY) {
        return;
    }
    wr8(fighter_element_figures + y, 4);
    wr8(fighter_element_figures + 1 + y, 4);
    wr8(fighter_element_figures + 2 + y, 4);
    wr8(fighter_element_figures + 3 + y, 4);
    elements = rd8(fighter_element + y);
    if (elements & 0x80) {
        /* the first of the four */
    } else if (elements & 0x40) {
        y += 1;
    } else if (elements & 0x20) {
        y += 2;
    } else if (elements & 0x10) {
        y += 3;
    } else {
        return;
    }
    wr8(fighter_element_figures + y, 5);
}

/* An effect of equipment that sets bits in the wearer's record. */
static void set_bits_worn(u32 kind, u32 number, u32 record)
{
    if (rd8(kind) == 1) {
        u8 at = rd8(number);
        u8 bits;
        u16 field;
        at = (u8)(at << 1);
        at = (u8)(at + rd8(number));
        field = rd8(added_effect_records + at);
        bits = rd8(record + field);
        wr8(record + field, bits | rd8(added_effect_records + 1 + at));
    }
}

static void surer_critical(u32 accessory, u16 record)
{
    if (rd8(accessory) == SURER_CRITICAL) {
        BattleWeaponSurerCritical(record);
    }
}

/*
 * @routine FD:B555 BattleEquipmentEffects
 * WHAT IT DOES: Lets the equipment's lasting effects act when the battle begins, and empties some lists.
 * HOW: First the accessory that makes two weapons hit critically more often. Then for each member the effect
 * of two pieces he wears: if it is of the kind that sets bits, the table of effects says in which field and
 * which bits.
 * WAITS: no.
 * Entry: the party's records, the notes of their accessories. Exit: nothing.
 */
void BattleEquipmentEffects(void)
{
    u16 i;

    for (i = 0; i < 0x11; i++) {
        wr8(attack_step + i, 0);
    }
    for (i = 0; i < 0x20; i++) {
        wr8(last_attack_notes + 12 + i, 0);
        wr8(fighter_wanted_moves + 3 + i, 0);
    }
    surer_critical(member_accessories, 0x0000);
    surer_critical(member_accessories + 1, 0x0080);
    surer_critical(member_accessories + 2, 0x0100);
    set_bits_worn(first_armour_effect_kind, first_armour_effect, fighter_record);
    set_bits_worn(second_armour_effect_kind, second_armour_effect, second_member_record);
    set_bits_worn(third_armour_effect_kind, third_armour_effect, third_member_record);
    set_bits_worn(first_helmet_effect_kind, first_helmet_effect, fighter_record);
    set_bits_worn(second_helmet_effect_kind, second_helmet_effect, second_member_record);
    set_bits_worn(third_helmet_effect_kind, third_helmet_effect, third_member_record);
}
