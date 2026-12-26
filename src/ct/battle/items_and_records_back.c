/* What a battle hands back to the game: the party's records and the items found, taken back or left over. */
#include "ct.h"

enum { ITEM_PLACES = 0x100, BATTLE_ITEMS_END = 0x500, BATTLE_ITEM = 5, RECORD_SIZE = 0x50, NONE = 0xFF };

/*
 * @routine C1:B442 BattleKeepPartyRecords
 * WHAT IT DOES: Copies the party members' records back to the characters' sheets after the battle.
 * HOW: 80 bytes each, to the sheet of the character who stands in that place of the party; empty places are
 * left.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleKeepPartyRecords(void)
{
    u16 member = 0, sheet, record, i;
    u8 character, v;

    wr16(battle_work_first, 0);
    do {
        character = rd8(party_members + member);
        if (character != NONE) {
            wr16(battle_factor_or_divisor, character);
            wr16(battle_factor_or_dividend, RECORD_SIZE);
            BattleMultiply(false);
            wr16(battle_work_fighter, rd16(battle_product_or_quotient));
            record = rd16(battle_work_first);
            wr16(battle_work_record, W(LO(record), HI(record)) >> 1);
            for (i = 0; i < RECORD_SIZE; i++) {
                record = rd16(battle_work_record);
                v = rd8(fighter_record + record);
                wr16(battle_work_record, (u16)(record + 1));
                sheet = rd16(battle_work_fighter);
                wr8(member_records + sheet, v);
                wr16(battle_work_fighter, (u16)(sheet + 1));
            }
        }
        inc8(battle_work_first);
        member = rd16(battle_work_first);
    } while (member < 3);
}

/* The place of an item in the party's bag, or its size if the bag has none. */
static u16 find_in_bag(u8 item)
{
    u16 i;

    for (i = 0; i < ITEM_PLACES; i++) {
        if (rd8(bag_items + i) == item) {
            break;
        }
    }
    return i;
}

/*
 * @routine C1:B4E9 BattleKeepItems
 * WHAT IT DOES: Puts the battle's list of items back into the bag, with the numbers that are left.
 * HOW: Items already chosen in a menu but not used go back first. An item the bag holds gets the new number
 * there, and its place is emptied if that is 0; another goes into the first empty place. With the bag full
 * the rest is dropped.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleKeepItems(void)
{
    u16 entry, place;
    u8 item, count;

    wr8(partner_in_hand, 0);
    BattleGiveBackChosenItem();
    wr8(partner_in_hand, 1);
    BattleGiveBackChosenItem();
    wr8(partner_in_hand, 2);
    BattleGiveBackChosenItem();
    wr16(battle_work_first, 0);
    wr16(battle_work_fighter, 0);
    do {
        entry = rd16(battle_work_fighter);
        item = rd8(battle_item_list + entry);
        if (item != 0) {
            place = find_in_bag(item);
            if (place < ITEM_PLACES) {
                wr16(battle_work_first, place);
                entry = rd16(battle_work_fighter);
                count = rd8(battle_item_list + 3 + entry);
                if (count == 0) {
                    place = rd16(battle_work_first);
                    wr8(bag_items + place, count);
                }
                place = rd16(battle_work_first);
                wr8(bag_counts + place, count);
            } else {
                place = find_in_bag(0);
                if (place == ITEM_PLACES) {
                    break;
                }
                wr16(battle_work_record, place);
                entry = rd16(battle_work_fighter);
                item = rd8(battle_item_list + entry);
                place = rd16(battle_work_record);
                wr8(bag_items + place, item);
                entry = rd16(battle_work_fighter);
                count = rd8(battle_item_list + 3 + entry);
                place = rd16(battle_work_record);
                wr8(bag_counts + place, count);
            }
        }
        wr16(battle_work_fighter, (u16)(rd16(battle_work_fighter) + BATTLE_ITEM));
        entry = rd16(battle_work_fighter);
    } while (entry != BATTLE_ITEMS_END);
    wr8(battle_work_fighter + 1, 0);
    wr8(saved_most_hit_points, 0);
}

/*
 * @routine C1:B6D1 BattleGiveBackChosenItem
 * WHAT IT DOES: Puts an item back that a member had chosen in the menu but will not use.
 * HOW: Bit 6 of the second byte of his menu entry says that one was taken; the number of that item in the
 * battle's list goes up by one.
 * WAITS: no.
 * Entry: the member in the scratch place. Exit: nothing.
 */
void BattleGiveBackChosenItem(void)
{
    enum { ITEM_TAKEN = 0x40 };
    u8 entry = (u8)(rd8(partner_in_hand) << 3), v;
    u16 at = 0, i;

    entry = (u8)(entry - rd8(partner_in_hand));
    v = rd8(member_menu_entries + 1 + entry);
    if (!(v & ITEM_TAKEN)) {
        return;
    }
    wr8(member_menu_entries + 1 + entry, v & 0xBF);
    wr8(battle_work_table, rd8(member_menu_entries + 6 + entry));
    for (i = 0; i < ITEM_PLACES; i++) {
        v = rd8(battle_item_list + at);
        if (v == rd8(battle_work_table)) {
            inc8(battle_item_list + 3 + at);
            return;
        }
        at = (u16)(at + BATTLE_ITEM);
    }
}
