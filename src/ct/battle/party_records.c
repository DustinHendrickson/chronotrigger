/* The party's records in the battle: copied from the saved ones, or from fixed ones for a battle that is only
   a show. */
#include "ct.h"

enum {
    SAVED_RECORD = 0x50,
    FIGHTER_RECORD = 0x80,
    CHARACTERS = 8,
    SHOW = 0x20               /* the battle is a show that plays by itself */
};

/*
 * @routine FD:AE52 BattleCopyMemberRecord
 * WHAT IT DOES: Copies a party member's saved record into the battle.
 * HOW: 80 bytes, and the other 48 of the battle's record are emptied. Nothing is done for an empty place.
 * WAITS: no.
 * Entry: Y the place in the party. Exit: nothing.
 */
void BattleCopyMemberRecord(u16 y)
{
    u8 character = rd8(who_stands + y);
    u16 from;
    u16 to;
    u8 done;

    if (character & 0x80) {
        return;
    }
    wr16(battle_work_fighter, character);
    wr16(battle_work_first, (u8)(y << 1));
    to = rd16(fighter_record_places + rd16(battle_work_first));
    wr8(battle_work_first, 0);
    wr16(battle_factor_or_divisor, rd16(battle_work_fighter));
    wr16(battle_factor_or_dividend, SAVED_RECORD);
    (void)BattleFarMultiply((y & 0x80) != 0);
    from = rd16(battle_product_or_quotient);
    do {
        wr8(battle_work_first + to, rd8(member_records + from));
        to++;
        from++;
        inc8(battle_work_first);
        done = rd8(battle_work_first);
    } while (done < SAVED_RECORD);
    do {
        wr8(battle_work_first + to, 0);
        to++;
        inc8(battle_work_first);
        done = rd8(battle_work_first);
    } while (!(done & FIGHTER_RECORD));
}

/*
 * @routine FD:B2DE BattleMakeShowParty
 * WHAT IT DOES: Makes a party for a battle that is only a show.
 * HOW: Only when the battle is marked as one. All characters get the same first equipment, then each gets
 * four words of his own, from one of several lists that the show's number picks.
 * WAITS: no.
 * Entry: the marks and the number of the show. Exit: nothing.
 */
void BattleMakeShowParty(void)
{
    u16 from;
    u16 to;

    if (!(rd8(battle_setup_flags) & SHOW)) {
        return;
    }
    BattleShowRecordsAndItems();
    from = (u8)(rd8(fixed_orders_number) << 1);
    from = rd16(show_party_lists + from);
    for (to = 0; to < CHARACTERS * SAVED_RECORD; to += SAVED_RECORD) {
        wr8(member_records + 11 + to, 0x23);
        wr8(member_records + 14 + to, 0x23);
        wr8(member_records + 12 + to, 0x80);
        wr16(member_records + 3 + to, rd16(extra_layer_3_tiles + from));
        from += 2;
        wr16(member_records + 5 + to, rd16(extra_layer_3_tiles + from));
        from += 2;
        wr16(member_records + 7 + to, rd16(extra_layer_3_tiles + from));
        from += 2;
        wr16(member_records + 9 + to, rd16(extra_layer_3_tiles + from));
        from += 2;
    }
}

/*
 * @routine FD:B33F BattleShowRecordsAndItems
 * WHAT IT DOES: Sets the saved records and the store of items to what a show begins with.
 * HOW: Seven records from a table. The store gets one kind after the other, 256 of them; the loop goes on
 * over the counts behind it and gives each kind as many as its number.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleShowRecordsAndItems(void)
{
    u16 i;

    wr8(show_spare_mark, 0);
    wr8(party_counted, 3);
    for (i = 0; i < 7 * SAVED_RECORD; i++) {
        wr8(member_records + i, rd8(battle_data_bank + i));
    }
    for (i = 0; i < 0x0200; i++) {
        wr8(bag_items + i, LO(i));
    }
}
