/* The list behind the battle's item menu: 256 places of 5 bytes, each with an item, how it may be used and
   how many there are. The party's weapons have a short list of the same form. */
#include "ct.h"

enum {
    FIRST_USABLE = 0xBC,      /* the first item that can be used up */
    WEAPON_RECORD = 6,
    USABLE = 0x80,
    ALL_KINDS = 8
};

/* The bit for a place in the party, from the highest. */
static u8 place_bit(u8 place)
{
    u8 bit = 0x80;
    for (; place != 0; place--) {
        bit >>= 1;
    }
    return bit;
}

/*
 * @routine FD:AEF2 BattleListWeapons
 * WHAT IT DOES: Makes the short list of the party's weapons that the item menu shows apart.
 * HOW: Three places of 5 bytes. The weapon's record names the character who can use it; if he is in the
 * battle, the bit of his place is noted.
 * WAITS: no.
 * Entry: the party's records. Exit: A only its high byte; the carry set.
 */
struct r_a16_c BattleListWeapons(void)
{
    struct r_a16_c r = { 0, true };
    u16 i;
    u8 next;

    for (i = 0; i < 0x0F; i++) {
        wr8(party_equipment + i, 0);
    }
    wr16(battle_work_fighter, 0);
    wr16(battle_work_third, 0);
    do {
        u16 member = rd16(battle_work_fighter);
        u16 to;
        u8 weapon;
        member = rd16(fighter_record_places + (u16)(member << 1));
        weapon = rd8(record_weapon + member);
        wr8(battle_work_item, weapon);
        if (weapon != 0) {
            u16 record;
            u8 users;
            u8 place;
            wr16(battle_factor_or_dividend, weapon);
            wr16(battle_factor_or_divisor, WEAPON_RECORD);
            (void)BattleFarMultiply(false);
            wr16(battle_work_record, rd16(battle_product_or_quotient));
            weapon = rd8(battle_work_item);
            to = rd16(battle_work_third);
            wr8(party_equipment + to, weapon);
            record = rd16(battle_work_record);
            users = rd8(weapon_users + record);
            for (i = 0; i < ALL_KINDS && !(users & 0x80); i++) {
                users = (u8)(users << 1);
            }
            place = rd8(member_place_of + i);
            if (!(place & 0x80)) {
                to = rd16(battle_work_third);
                wr8(party_equipment + 4 + to, place_bit(place));
            }
            (void)rd16(battle_work_fighter);
            to = rd16(battle_work_third);
            wr8(party_equipment + 2 + to, 0x80);
            wr8(party_equipment + 3 + to, 1);
        }
        wr16(battle_work_third, (u16)(rd16(battle_work_third) + 5));
        inc8(battle_work_fighter);
        next = rd8(battle_work_fighter);
    } while (next < 3);
    r.a = next;
    return r;
}

/*
 * @routine FD:AF80 BattleListItem
 * WHAT IT DOES: Puts an item in the next place of the item menu's list.
 * HOW: The number is tested, but both ways lead to the same place: weapons once went another way.
 * WAITS: no.
 * Entry: A the item, the place at $04, how many there are at $0E. Exit: a mark that is not 0 when the item
 * cannot be used in battle; A only its high byte.
 */
u16 BattleListItem(u16 a)
{
    wr8(action_failed, 0);
    wr8(battle_work_item, LO(a));
    return BattleListUsableItem(a);
}

/*
 * @routine FD:AF8B BattleListWeapon
 * WHAT IT DOES: Puts a weapon in the item menu's list, with the bit of the member who can use it.
 * HOW: The record names the character; a weapon nobody can use leaves the place empty. Nothing is known to
 * reach it.
 * WAITS: no.
 * Entry: A the weapon, the place at $04, how many at $0E; the carry goes through the product. Exit: nothing.
 */
void BattleListWeapon(u16 a, bool c)
{
    u16 to = rd16(battle_work_record);
    u16 record;
    u16 i;
    u8 users;
    u8 place;

    wr8(battle_item_list + to, LO(a));
    wr16(battle_factor_or_dividend, a);
    wr16(battle_factor_or_divisor, W(HI(a), WEAPON_RECORD));
    (void)BattleFarMultiply(c);
    wr16(battle_work_fighter, rd16(battle_product_or_quotient));
    record = rd16(battle_work_fighter);
    users = rd8(weapon_users + record);
    for (i = 0; !(users & 0x80); i++) {
        users = (u8)(users << 1);
        if (i == ALL_KINDS - 1) {
            to = rd16(battle_work_record);
            wr8(battle_item_list + to, 0);
            (void)BattleListNextPlace();
            return;
        }
    }
    place = rd8(member_place_of + i);
    if (!(place & 0x80)) {
        to = rd16(battle_work_record);
        wr8(battle_item_list + 4 + to, place_bit(place));
    }
    to = rd16(battle_work_record);
    wr8(battle_item_list + 2 + to, 0x80);
    (void)BattleListItemCount();
}

/*
 * @routine FD:AFD7 BattleListUsableItem
 * WHAT IT DOES: Puts an item in the list if it can be used in battle.
 * HOW: Only items from a certain number on, whose record of three bytes has the bit for it. The list gets how
 * it chooses its targets and the rest of the record's first byte.
 * WAITS: no.
 * Entry: the item at $06, the place at $04; A only its high byte. Exit: A only its high byte.
 */
u16 BattleListUsableItem(u16 a)
{
    u8 item = rd8(battle_work_item);
    u8 record;
    u16 at;
    u16 to;

    if (item < FIRST_USABLE) {
        BattleListItemNot();
        return a;
    }
    item = (u8)(rd8(battle_work_item) - FIRST_USABLE);
    wr16(battle_work_third, W(HI(a), item));
    record = (u8)(item << 1);
    record = (u8)(record + rd8(battle_work_third));
    wr16(battle_work_fighter, W(HI(a), record));
    at = rd16(battle_work_fighter);
    if (!(rd8(item_use_records + at) & USABLE)) {
        BattleListItemNot();
        return a;
    }
    item = rd8(battle_work_item);
    to = rd16(battle_work_record);
    wr8(battle_item_list + to, item);
    at = rd16(battle_work_third);
    item = rd8(item_reach + at);
    to = rd16(battle_work_record);
    wr8(battle_item_list + 1 + to, item);
    at = rd16(battle_work_fighter);
    item = rd8(item_use_records + at) & 0x7F;
    to = rd16(battle_work_record);
    wr8(battle_item_list + 2 + to, item);
    return BattleListItemCount();
}

/*
 * @routine FD:B015 BattleListItemCount
 * WHAT IT DOES: Writes how many there are of the item just put in the list, and goes on to the next place.
 * HOW: The fourth byte of the place.
 * WAITS: no.
 * Entry: the count at $0E, the place at $04. Exit: A only its high byte.
 */
u16 BattleListItemCount(void)
{
    u8 count = rd8(battle_work_table);
    u16 to = rd16(battle_work_record);

    wr8(battle_item_list + 3 + to, count);
    return BattleListNextPlace();
}

/*
 * @routine FD:B01C BattleListNextPlace
 * WHAT IT DOES: Goes on to the next place of the list.
 * HOW: 5 bytes further.
 * WAITS: no.
 * Entry: the place at $04. Exit: A only its high byte.
 */
u16 BattleListNextPlace(void)
{
    wr16(battle_work_record, (u16)(rd16(battle_work_record) + 5));
    BattleListItemDone();
    return 0;
}

/*
 * @routine FD:B02B BattleListItemNot
 * WHAT IT DOES: Marks that an item was not put in the list.
 * HOW: Counts the mark up; the place in the list stays free for the next item.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleListItemNot(void)
{
    inc8(action_failed);
    BattleListItemDone();
}

/*
 * @routine FD:B02E BattleListItemDone
 * WHAT IT DOES: Counts an item of the party's store as dealt with.
 * HOW: Two counters: the place in the store, and one whose return to 0 ends the loop after 256.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleListItemDone(void)
{
    inc8(battle_work_first);
    inc8(battle_work_second);
}
