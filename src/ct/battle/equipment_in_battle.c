/* The battle's list of items, and what equipment does to the party's figures. */
#include "ct.h"

enum { NONE = 0xFF, MEMBERS = 3 };

/*
 * @routine C1:CDFF BattleListItems
 * WHAT IT DOES: Makes the battle's item list out of the bag.
 * HOW: The list, 256 entries of 5 bytes, is emptied; then each place of the bag goes to the routine for an
 * item or to the one for an empty place. Both move the places on and say when the end is reached.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleListItems(void)
{
    enum { LIST_BYTES = 0x500 };
    u16 i, place;

    for (i = 0; i < LIST_BYTES; i++) {
        wr8(battle_item_list + i, 0);
    }
    wr16(battle_work_first, 0);
    wr16(battle_work_record, 0);
    wr16(battle_work_second, 0);
    wr16(battle_work_third, 0);
    do {
        place = rd16(battle_work_first);
        if (rd8(bag_items + place) == 0) {
            BattleListNextPlace();
        } else {
            wr8(battle_work_table, rd8(bag_counts + place));
            BattleListItem(rd8(bag_items + place));
        }
    } while (rd8(battle_work_second) != 0);
}

/*
 * @routine C1:CE36 BattleListWeaponsAndSetUpFigures
 * WHAT IT DOES: Makes the short list of weapons in hand, then works out a member's figures. Nothing is known
 * to reach it.
 * HOW: One call, then the routine below.
 * WAITS: no.
 * Entry: the member in the scratch place. Exit: nothing.
 */
void BattleListWeaponsAndSetUpFigures(void)
{
    BattleListWeapons();
    BattleSetUpMemberFigures();
}

/* Lets one piece of equipment act: its record of 6 bytes in a table, first its effect, then its bonus. */
static void apply_piece(u8 number, bool c, u16 table)
{
    enum { PIECE_BYTES = 6 };

    wr16(battle_factor_or_dividend, number);
    wr16(battle_factor_or_divisor, PIECE_BYTES);
    BattleMultiply(c);
    wr16(battle_work_second, (u16)(rd16(battle_product_or_quotient) + table));
    wr16(battle_work_table, VER(0x29D7, 0x2694));
    BattleWeaponRaisesFigures();
    wr16(battle_work_table, VER(0x2A03, 0x275C));
    BattleAddPieceBonus();
}

/*
 * @routine C1:CE3A BattleSetUpMemberFigures
 * WHAT IT DOES: Works out a party member's seven figures for the battle: his own, then what weapon, armour
 * and helmet change.
 * HOW: The plain figures are copied to the ones the battle uses; the three pieces' records, from three
 * tables, then act on them.
 * WAITS: no.
 * Entry: the member in the scratch place. Exit: nothing.
 */
void BattleSetUpMemberFigures(void)
{
    enum { FIRST_ARMOUR = 0x5A, FIRST_HELMET = 0x7B };
    enum { WEAPON_TABLE = 0x06A4, ARMOUR_TABLE = 0x08C0, HELMET_TABLE = 0x0986 };
    u16 who, record;
    u8 v;

    wr16(battle_work_third, 0);
    who = rd16(battle_work_fighter);
    if (rd8(who_stands + who) == NONE) {
        return;
    }
    record = rd16(fighter_record_places + (u16)(who << 1));
    wr16(battle_work_first, record);
    wr8(record_strength + record, rd8(saved_strength + record));
    wr8(record_speed + record, rd8(saved_speed + record));
    wr8(record_stamina + record, rd8(battle_work_fourth + record));
    wr8(target_spread_or_accuracy + record, rd8(saved_accuracy + record));
    wr8(area_entry_or_evasion + record, rd8(battle_work_fifth + record));
    wr8(record_magic + record, rd8(battle_work_table + record));
    wr8(record_magic_defence + record, rd8(saved_magic_defence + record));
    apply_piece(rd8(record_weapon + record), (who & 0x8000) != 0, WEAPON_TABLE);
    record = rd16(battle_work_first);
    v = rd8(battle_factor_or_dividend + record);
    apply_piece((u8)(v - FIRST_ARMOUR), v >= FIRST_ARMOUR, ARMOUR_TABLE);
    record = rd16(battle_work_first);
    v = rd8(battle_frame_counter + record);
    apply_piece((u8)(v - FIRST_HELMET), v >= FIRST_HELMET, HELMET_TABLE);
}

/*
 * @routine C1:CF15 BattleCopyPieceData
 * WHAT IT DOES: Copies the figures of one piece of equipment into the records of all three members.
 * HOW: The caller says where in the record the piece's number stands, where its figures go, and how many
 * bytes.
 * WAITS: no.
 * Entry: those three in the scratch places. Exit: nothing.
 */
void BattleCopyPieceData(void)
{
    u16 at, record, from;
    u8 v, done;

    wr16(battle_work_fighter, 0);
    wr16(battle_work_record, 0);
    do {
        at = (u16)(rd16(battle_work_fighter) << 1);
        wr16(battle_work_first, rd16(fighter_record_places + at));
        record = rd16(battle_work_first);
        from = BattleItemRecord(rd8(AT(0x7E, rd16(battle_work_item)) + record), at);
        record = rd16(battle_work_first);
        do {
            v = rd8(battle_data_bank + from);
            wr8(AT(0x7E, rd16(battle_work_second)) + record, v);
            from++;
            record++;
            inc8(battle_work_record);
            done = rd8(battle_work_record);
        } while (done < rd8(battle_work_third));
        wr8(battle_work_record, 0);
        inc8(battle_work_fighter);
    } while (rd8(battle_work_fighter) < MEMBERS);
}

/*
 * @routine C1:CF51 BattlePieceNothing
 * WHAT IT DOES: Nothing. Nothing is known to reach it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattlePieceNothing(void)
{
}

/*
 * @routine C1:CF52 BattlePieceIndexUnused
 * WHAT IT DOES: Works out four times a number and throws it away. Nothing is known to reach it.
 * HOW: Two branches that do the same.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattlePieceIndexUnused(void)
{
    (void)rd8(battle_work_item);
}

/* Adds the bonus to one byte of the record if the top bit of the piece's flags is set. */
static void add_bonus(u32 figure)
{
    u16 record;
    u8 v;

    if (rd8(battle_work_record) & 0x80) {
        record = rd16(battle_work_first);
        v = rd8(figure + record);
        v = (u8)(v + rd8(battle_work_third));
        wr8(figure + record, v);
    }
}

/*
 * @routine C1:CF69 BattleAddPieceBonus
 * WHAT IT DOES: Adds a piece of equipment's bonus to those of four figures it is meant for.
 * HOW: The last byte of its record: the low half is the bonus, bits 7 to 4 choose among the four, which stand
 * one after the other. The sums wrap.
 * WAITS: no.
 * Entry: the piece's record and the member's in the scratch places. Exit: nothing.
 */
void BattleAddPieceBonus(void)
{
    u16 piece = rd16(battle_work_second);
    u8 flags = rd8(battle_data_bank + 5 + piece);

    if (flags == 0) {
        return;
    }
    wr8(battle_work_record, flags);
    wr8(battle_work_third, flags & 0x0F);
    add_bonus(member_gear_bonus);
    wr8(battle_work_record, (u8)(rd8(battle_work_record) << 1));
    add_bonus(state_taken_mark);
    wr8(battle_work_record, (u8)(rd8(battle_work_record) << 1));
    add_bonus(member_gear_bonus + 2);
    wr8(battle_work_record, (u8)(rd8(battle_work_record) << 1));
    add_bonus(member_gear_bonus + 3);
}
