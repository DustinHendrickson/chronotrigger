/* The bag and the item tables: putting things in and taking them out, their classes, and lists of
   what fits. */
#include "ct.h"

enum {
    MOST_OF_ONE = 99,
    /* the empty slot of each class of equipment; such a thing is never in the bag */
    NO_WEAPON = 0x00, NO_ARMOUR = 0x5A, NO_HELMET = 0x7B, NO_ACCESSORY = 0x94,
    ITEMS = 0xF2,
    MEMBER_BYTES = 0x50,
    NAME_BYTES = 6
};

/*
 * @routine C2:8791 MenuBagAdd
 * WHAT IT DOES: Puts things of one kind into the bag.
 * HOW: The numbers that stand for "nothing worn" are passed over. A kind that is there already gets the count
 * added, never above 99; a new one takes the first free of the 256 places. With no place free nothing
 * happens.
 * WAITS: no.
 * Entry: the item at $04C9, how many at $04CB. Exit: a word whose high byte is 0. The answer in A ($FF for a
 * full bag) is not looked at.
 */
u16 MenuBagAdd(void)
{
    u8 item = rd8(item_chosen);
    struct r_x8_c found;
    u8 place, count;

    if (item == NO_WEAPON || item == NO_ARMOUR || item == NO_HELMET || item == NO_ACCESSORY) {
        MenuBagDone(0);
        return 0;
    }
    found = MenuBagFind(item);
    place = found.x;
    if (found.c) {
        while (rd8(bag_items + place) != 0) {
            place++;
            if (place == 0) {
                MenuBagDone(0);
                return 0;
            }
        }
        wr8(bag_items + place, rd8(item_chosen));
        wr8(bag_counts + place, 0);
    }
    count = rd8(bag_counts + place);
    count = (u8)(count + rd8(pieces_chosen));
    if (count >= MOST_OF_ONE) {
        count = MOST_OF_ONE;
    }
    MenuBagSetCount(count, place, 0);
    return 0;
}

/*
 * @routine C2:87CD MenuBagSetCount
 * WHAT IT DOES: Ends a change to the bag: writes how many there are now.
 * HOW: Into the list of counts, then the common end.
 * WAITS: no.
 * Entry: count; place in the bag; the X register the caller had kept. Exit: nothing.
 */
void MenuBagSetCount(u8 count, u8 place, u16 s1)
{
    wr8(bag_counts + place, count);
    MenuBagDone(s1);
}

/*
 * @routine C2:87D2 MenuBagDone
 * WHAT IT DOES: The common end of the routines that change the bag.
 * HOW: Gives the registers back; there is nothing else to it.
 * WAITS: no.
 * Entry: the X register the caller had kept. Exit: nothing.
 */
void MenuBagDone(u16 s1)
{
    (void)s1;
}

/*
 * @routine C2:87D5 MenuBagTake
 * WHAT IT DOES: Takes things of one kind out of the bag.
 * HOW: If the kind is there and there are enough, the count goes down; at 0 the place becomes free. Otherwise
 * nothing changes.
 * WAITS: no.
 * Entry: the item at $04C9, how many at $04CB. Exit: nothing. The answer in A ($FF not there, $FE too few) is
 * not looked at.
 */
void MenuBagTake(void)
{
    u8 item = rd8(item_chosen);
    struct r_x8_c found;
    u8 count, taken;

    if (item == 0) {
        return;
    }
    found = MenuBagFind(item);
    if (found.c) {
        return;
    }
    count = rd8(bag_counts + found.x);
    taken = rd8(pieces_chosen);
    if (count < taken) {
        return;
    }
    count = (u8)(count - taken);
    if (count == 0) {
        wr8(bag_items + found.x, 0);
    }
    MenuBagSetCount(count, found.x, 0);
}

/*
 * @routine C2:87FA MenuBagFind
 * WHAT IT DOES: Finds an item in the bag.
 * HOW: Looks through all 256 places. A place with the item but a count of 0 does not count, and the search
 * goes on with the item at $04C9.
 * WAITS: no.
 * Entry: item. Exit: the place, which is noted at $04C7 too, and carry clear; or 0 and carry set.
 */
struct r_x8_c MenuBagFind(u8 item)
{
    u8 place = 0;

    do {
        if (item == rd8(bag_items + place)) {
            if (rd8(bag_counts + place) != 0) {
                wr8(bag_place_found, place);
                wr8(bag_place_found + 1, 0);
                return (struct r_x8_c){ place, false };
            }
            item = rd8(item_chosen);
        }
        place++;
    } while (place != 0);
    return (struct r_x8_c){ 0, true };
}

/*
 * @routine C2:8816 MenuCopyMember
 * WHAT IT DOES: Copies a character's record to where the menus work on it.
 * HOW: Has the common copying done, and keeps the registers.
 * WAITS: no.
 * Entry: member, 0 to 6. Exit: nothing.
 */
void MenuCopyMember(u8 member)
{
    (void)MenuCopyRecord(member);
}

/* The member chosen on the screen: whether he is one of the active party, and his record. */
static u16 copy_chosen(u16 a)
{
    u8 row;

    wr8(member_is_waiting, 0);
    row = rd8(member_row);
    if (row >= rd8(party_count)) {
        dec8(member_is_waiting);
    }
    return MenuCopyRecord(W(HI(a), rd8(member_list + row)));
}

/*
 * @routine C2:8820 MenuCopyChosenMember
 * WHAT IT DOES: Copies the record of the character whose row is at $71 to where the menus work on it.
 * HOW: $78 becomes $FF if the row lies below the active party, else 0. The character comes from the list of
 * members. It does the same whichever widths it is called with.
 * WAITS: no.
 * Entry: of A the high byte goes on into the answer. Exit: 0, or a word with bit 7 set if the row is empty.
 */
u16 MenuCopyChosenMember(u16 a)
{
    return copy_chosen(a);
}

u16 MenuCopyChosenMember_x16(u16 a)
{
    return copy_chosen(a);
}

u16 MenuCopyChosenMember_a16x16(u16 a)
{
    return copy_chosen(a);
}

/*
 * @routine C2:8839 MenuCopyRecord
 * WHAT IT DOES: Copies a character's record, and his name behind it, to where the menus work on them.
 * HOW: The records lie $50 bytes apart from $2600; where this one begins is kept at $6F. The names, six bytes
 * each, lie from $2C23, in the order of the numbers the records begin with.
 * WAITS: no.
 * Entry: member in the low byte; a number with bit 7 set stands for nobody. Exit: 0, or A as it was for
 * nobody.
 */
u16 MenuCopyRecord(u16 member)
{
    u16 record, name;

    wr8(WRMPYA, LO(member));
    if (member & 0x80) {
        return member;
    }
    wr8(WRMPYB, MEMBER_BYTES);
    record = (u16)(PTR(member_records) + rd16(RDMPYL));
    wr16(member_record_place, record);
    move_up(member_copy, AT(0x7E, record), MEMBER_BYTES);
    wr8(WRMPYA, rd8(member_copy) & 0x07);
    wr8(WRMPYB, NAME_BYTES);
    name = (u16)(PTR(member_names) + rd16(RDMPYL));
    move_up(member_copy + MEMBER_BYTES, AT(0x7E, name), NAME_BYTES);
    return 0;
}

/*
 * @routine C2:8881 MenuItemClass
 * WHAT IT DOES: Tells what class an item belongs to and its number within the class.
 * HOW: The first numbers of the classes stand in a table: weapons, armour, helmets, accessories, and the
 * rest. Both answers are also kept as words, the class at $04CC and the number at $04CE.
 * WAITS: no.
 * Entry: item. Exit: the class, 0 to 4.
 */
u8 MenuItemClass(u8 item)
{
    u8 class = 0;

    while (item >= rd8(item_class_begins + 1 + class)) {
        class++;
        if (class >= 4) {
            break;
        }
    }
    wr8(item_in_class, (u8)(item - rd8(item_class_begins + class)));
    wr8(item_in_class + 1, 0);
    wr8(item_class, class);
    wr8(item_class + 1, 0);
    return class;
}

/*
 * @routine C2:88AD MenuItemGeneralData
 * WHAT IT DOES: Finds the entry with an item's price and who may use it.
 * HOW: Each class has a table of its own in bank $CC, with entries of its own length. The place is kept at
 * $0D28.
 * WAITS: no.
 * Entry: item. Exit: where its entry lies in the bank.
 */
u16 MenuItemGeneralData(u8 item)
{
    u16 class, base, entry;

    (void)MenuItemClass(item);
    wr8(WRMPYA, rd8(item_in_class));
    class = rd16(item_class);
    wr8(WRMPYB, rd8(item_general_lengths + class));
    base = rd16(item_general_tables + (u16)(class << 1));
    entry = (u16)(base + rd16(RDMPYL) + (class >> 15));
    wr16(item_general_entry, entry);
    return entry;
}

/*
 * @routine C2:88D8 MenuItemEffectData
 * WHAT IT DOES: Finds the entry that says what an item does.
 * HOW: A second set of tables in bank $CC, again one for each class with its own length. The item's class and
 * number must have been worked out before. The place is kept at $0D2A.
 * WAITS: no.
 * Entry: nothing. Exit: where the entry lies in the bank, in both.
 */
struct r_a16_x16 MenuItemEffectData(void)
{
    u16 class, base, entry;

    wr8(WRMPYA, rd8(item_in_class));
    class = rd16(item_class);
    wr8(WRMPYB, rd8(item_effect_lengths + class));
    base = rd16(item_effect_tables + (u16)(class << 1));
    entry = (u16)(base + rd16(RDMPYL) + (class >> 15));
    wr16(item_effect_entry, entry);
    return (struct r_a16_x16){ entry, entry };
}

/*
 * @routine C2:8900 MenuCountWearers
 * WHAT IT DOES: Counts for the shop how many of the characters wear the item at $04C9.
 * HOW: The item's class says which byte of a record to look at. The list of characters at $104D ends with a
 * byte that has bit 7 set, or after seven; each gets a 1 or a 0 at $1056, and the sum is at $0D82.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuCountWearers(void)
{
    u16 i;
    u8 class = rd8(item_class);

    wr8(menu_work, rd8(class_record_places + class));
    wr8(menu_work + 1, 0);
    wr8(wearers_count, 0);
    wr8(WRMPYA, MEMBER_BYTES);
    wr8(menu_work + 2, rd8(members_joined));
    for (i = 0; i < 7; i++) {
        u8 member = rd8(shop_members + i);
        u16 worn;
        u8 what;

        if (member & 0x80) {
            return;
        }
        wr8(WRMPYB, member);
        wr8(shop_member_wears + i, 0);
        worn = rd16(menu_work);
        worn = (u16)(worn + rd16(RDMPYL));
        what = rd8(member_records + worn);
        if (what == rd8(item_chosen)) {
            inc8(shop_member_wears + i);
            inc8(wearers_count);
        }
    }
}

/* Put the list of things to wear in order, the best first. */
static void sort_by_strength(void)
{
    u8 best, i;

    wr8(menu_work + 1, 0);
    for (;;) {
        i = rd8(menu_work + 1);
        best = rd8(screen_work + i);
        if (best == 0) {
            return;
        }
        wr8(menu_work, rd8(item_strengths + best));
        for (;;) {
            u8 item, strength, count, first;

            i++;
            item = rd8(screen_work + i);
            strength = rd8(item_strengths + item);
            if (strength == 0) {
                break;
            }
            if (strength < rd8(menu_work)) {
                continue;
            }
            wr8(menu_work, strength);
            count = rd8(wearable_counts + i);
            first = rd8(menu_work + 1);
            wr8(screen_work + i, rd8(screen_work + first));
            wr8(wearable_counts + i, rd8(wearable_counts + first));
            wr8(wearable_counts + first, count);
            wr8(screen_work + first, item);
        }
        inc8(menu_work + 1);
    }
}

/*
 * @routine C2:8953 MenuListEquipment
 * WHAT IT DOES: Lists what of the bag the character shown could wear in the chosen place, the best first.
 * HOW: The place at $77 gives the first item number of its class and the one after its last. What lies
 * between in the bag and fits the character goes into the list at $0F00, with its count at $0F62; $0FC6
 * counts them. Then the list is sorted by the number that says how strong a thing is. Things for which it is
 * 0 end the sorting's inner search early.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuListEquipment(void)
{
    u8 class, place, listed = 0;

    wr8(wearable_count, 0);
    class = (u8)(rd8(equipment_place) << 1);
    wr8(menu_work, rd8(wearable_first_items + class));
    wr8(menu_work + 1, rd8(wearable_end_items + class));
    for (place = 0; place < ITEMS; place++) {
        u8 item = rd8(bag_items + place);

        if (item == 0 || item < rd8(menu_work)) {
            continue;
        }
        if (item >= rd8(menu_work + 1)) {
            continue;
        }
        wr8(item_chosen, item);
        if (MenuCanWear() == 0) {
            continue;
        }
        wr8(screen_work + listed, rd8(item_chosen));
        wr8(wearable_counts + listed, rd8(bag_counts + place));
        inc8(wearable_count);
        listed++;
    }
    wr8(screen_work + listed, 0);
    sort_by_strength();
}
