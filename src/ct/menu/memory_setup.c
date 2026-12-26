/* What the menus fill in before anything is shown: a new game's memory, the item tables, the bag tidied. */
#include "ct.h"

enum {
    ITEMS = 0xF2,
    ITEM_NAME_BYTES = VER(11, 9),
    FIRST_ACCESSORY = 0x94, FIRST_OTHER_ITEM = 0xBC,
    LEFT_BY_MOVE = 0xFFFF       /* what a block move leaves in the accumulator */
};

/* Fill a stretch of work RAM with noughts, the way the game does it. */
static void clear(u32 from, u16 bytes)
{
    wr16(from, 0);
    move_up(from + 2, from, (u32)bytes - 2);
}

/*
 * @routine C2:956E MenuNewGameMemory
 * WHAT IT DOES: Makes the memory as it is at the beginning of a new game.
 * HOW: The event memory and the settings are done first. The bag is emptied, the seven characters' records
 * are copied from the ROM, there is no money, the first character stands alone in the marching order and
 * alone has joined.
 * WAITS: no.
 * Entry: nothing. Exit: a word with $FF in its high byte.
 */
u16 MenuNewGameMemory(void)
{
    (void)MenuClearEventMemory();
    clear(bag_items, 0x0200);
    move_up(member_records, battle_data_bank, 0x0280);
    wr16(party_money, 0);
    wr16(party_money + 1, 0);
    wr16(party_members, 0x0080);
    wr16(members_joined, 0x0080);
    move_up(party_members + 1, party_members, 8);
    clear(saved_place_data, 0x1E);
    return LEFT_BY_MOVE;
}

/*
 * @routine C2:95BB MenuClearEventMemory
 * WHAT IT DOES: Clears the event memory, the clock and the settings, and gives the settings their first
 * values.
 * HOW: $7F:0000 to $01FF, $0400 to $04FF and thirty-two bytes from $2990. Then twelve bytes from the ROM
 * become the settings and buttons, and the last nine of them also go to $0408.
 * WAITS: no.
 * Entry: nothing. Exit: a word with $FF in its high byte.
 */
u16 MenuClearEventMemory(void)
{
    enum { FIRST_SETTINGS = VER(0xFCA6, 0xFD85) };

    clear(story_progress, 0x0200);
    clear(play_time, 0x0100);
    clear(game_settings, 0x0020);
    move_up(game_settings, AT(0xC2, FIRST_SETTINGS), 12);
    move_up(button_settings_field, AT(0xC2, FIRST_SETTINGS + 3), 9);
    return LEFT_BY_MOVE;
}

/* The marks for what the story and the place allow. */
static void look_at_story(void)
{
    enum { THINGS_KEPT = 0x0001, SHOWN_ANYWAY = 0x0002, FIRST_WORLD_MAP = 0x01F0, SHELTER_PLACE = 0x8000 };
    u16 marks;

    wr16(things_taken_away, 0);
    wr16(bag_hidden, 0);
    marks = rd16(story_marks);
    if (marks & THINGS_KEPT) {
        dec16(things_taken_away);
        if (!(marks & SHOWN_ANYWAY)) {
            dec16(bag_hidden);
        }
    }
    wr16(not_on_world_map, 0);
    wr16(no_shelter_here, 0);
    wr16(active_members_only, 0xFFFF);
    if (rd16(place_number) < FIRST_WORLD_MAP) {
        dec16(not_on_world_map);
        if (!(rd16(place_marks) & SHELTER_PLACE)) {
            dec16(no_shelter_here);
        }
    }
}

/*
 * @routine C2:9875 MenuBuildItemTables
 * WHAT IT DOES: Gets the bag, the characters and the facts about all items ready for the screens.
 * HOW: The bag is tidied and the marks for what the story and the place allow are set. For each of the 242
 * items the flags, the price, who can use it and what it adds are gathered from its class's table into tables
 * of their own from $7700, and the address of its name into another. Accessories say in a second table
 * whether they add to abilities; for all that is worn the strength is gathered too. Away from a world map and
 * from a save point the item $C8 loses its mark as usable. Then who may use techniques and all characters'
 * values are worked out, and the money is copied for the counter on the screen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuBuildItemTables(void)
{
    enum { NAMES = 0x0B5E, ADDS_TO_ABILITIES = 0x40, USABLE_IN_MENU = 0x02 };
    u16 item, entry, name;

    MenuTidyBag();
    look_at_story();

    wr16(menu_work, 0);
    do {
        entry = MenuItemGeneralData(rd8(menu_work));
        item = rd16(menu_work);
        wr8(item_or_tech_flags + item, rd8(battle_data_bank + entry) & 0x1E);
        wr8(item_wearers + item, rd8(item_entry_3 + entry));
        wr8(item_ability_extras + item, rd8(item_entry_4 + entry));
        item = (u16)(rd16(menu_work) << 1);
        wr16(item_values + item, rd16(item_entry_1 + entry));
        inc16(menu_work);
    } while (rd16(menu_work) < ITEMS);

    wr16(menu_work, NAMES);
    item = rd16(menu_zero);
    do {
        name = rd16(menu_work);
        wr16(item_names + item, name);
        wr16(menu_work, (u16)(name + ITEM_NAME_BYTES));
        item += 2;
    } while (item < 2 * ITEMS);

    clear(item_wearers + 188, 0x36);
    clear(item_ability_extras + 148, 0x5E);
    wr16(menu_work, FIRST_ACCESSORY);
    do {
        (void)MenuItemClass(rd8(menu_work));
        entry = MenuItemEffectData().x;
        item = rd16(menu_work);
        if (rd8(item_entry_1 + entry) & ADDS_TO_ABILITIES) {
            wr8(item_ability_extras + item, rd8(item_entry_2 + entry));
        }
        inc8(menu_work);
    } while (rd8(menu_work) < FIRST_OTHER_ITEM);

    wr8(menu_work, 0);
    wr8(menu_work + 1, 0);
    do {
        (void)MenuItemClass(rd8(menu_work));
        entry = MenuItemEffectData().x;
        item = rd16(menu_work);
        wr8(item_strengths + item, rd8(battle_data_bank + entry));
        inc8(menu_work);
    } while (rd8(menu_work) < FIRST_ACCESSORY);

    if (rd8(no_shelter_here) != 0) {
        clear8(item_or_tech_flags + 200, USABLE_IN_MENU);
    }
    MenuTechListsMake();
    MenuUpdateAllValues();
    wr16(money_shown, rd16(party_money));
    wr8(money_shown_high, rd8(party_money + 2));
}

/*
 * @routine C2:9988 MenuTidyBag
 * WHAT IT DOES: Takes out of the bag what should not be there.
 * HOW: Each of the 256 places with a count of 0, no item, one of the numbers for nothing worn, or a number
 * that is no item becomes empty.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTidyBag(void)
{
    enum { NO_ARMOUR = 0x5A, NO_HELMET = 0x7B, NO_ACCESSORY = 0x94 };
    u8 place = 0;

    do {
        bool good = false;

        if (rd8(bag_counts + place) != 0) {
            u8 item = rd8(bag_items + place);

            good = item != 0 && item != NO_ARMOUR && item != NO_HELMET && item != NO_ACCESSORY
                && item < ITEMS;
        }
        if (!good) {
            wr8(bag_items + place, 0);
            wr8(bag_counts + place, 0);
        }
        place++;
    } while (place != 0);
}

/*
 * @routine C2:99B2 MenuUpdateAllValues
 * WHAT IT DOES: Works out the values of all seven characters again.
 * HOW: Copies each record, works its values out and writes them back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuUpdateAllValues(void)
{
    wr16(menu_work + 2, 0);
    do {
        MenuCopyMember(LO(rd16(menu_work + 2)));
        MenuUpdateMemberValues();
        inc16(menu_work + 2);
    } while (rd16(menu_work + 2) < 7);
}
