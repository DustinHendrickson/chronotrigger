/* The party's members in the shop: who can wear a ware and what it would change, and changing a member's
   equipment without leaving the shop. */
#include "ct.h"

/* The records of what goes to video memory (bank C2) and the window lists (bank FF). */
enum {
    SEND_TEXT = VER(0xFBE3, 0xFCC2),
    SEND_LOWER_TEXT = VER(0xFBF1, 0xFCD0),
    WINDOWS_MEMBERS = VER(0xC2D5, 0xC114),
    WINDOWS_EQUIPMENT = VER(0xC309, 0xC148),
    WINDOWS_VALUES = VER(0xC318, 0xC157)
};
/* The places in the map where the four worn items and their signs are written. */
enum { WORN_ITEMS = VER(0x3664, 0x366A), WORN_SIGNS = VER(0x3624, 0x362A) };
/* What is written to lines: the attributes above the count of columns. */
enum { MEMBER_PLACE = 0x3404, MEMBER_COLUMNS = 8, LINES_PLAIN = 0x1004 };

/*
 * @routine C2:DD7C ShopShowMembers
 * WHAT IT DOES: Shows for the ware under the cursor who can wear it, who does, and what it would change.
 * HOW: The upper line is emptied and the two numbers written: how many are in the bag and how many are
 * worn. Then every member is worked out twice, as the member is and with the ware put on in the copy of the
 * record; the attack and defence of both are compared. Those who can wear it have their figures move.
 * WAITS: no.
 * Entry: the ware at $04C9, 0 for none. Exit: nothing.
 */
void ShopShowMembers(void)
{
    enum { TWO_FIGURES = 0x7E11, ONE_FIGURE = 0x7E01, OWNED_PLACE = 0x3192, WORN_PLACE = 0x3254 };
    enum { FIGURE_PLAIN = 0, FIGURE_MOVES = 0x0B };
    u16 class;

    wr16(layer_1_map + 132, 0x2000);
    move_up(layer_1_map + 132 + 2, layer_1_map + 132, 0x36);
    wr16(layer_1_map + 914, 0);
    wr16(layer_1_map + 916, 0);
    wr16(layer_1_map + 1108, 0);
    wr16(member_row, 0);
    wr16(tile_map_place, 0);
    (void)MenuItemClass(rd8(item_chosen));
    MenuCountWearers();
    class = rd16(item_class);
    wr16(worn_place, class);
    wr16(menu_work_22, rd8(item_class_worn_places + class));
    if (rd8(item_chosen) != 0) {
        (void)MenuNumberWrite(TWO_FIGURES, OWNED_PLACE, PTR(item_count_shown));
        (void)MenuNumberWrite(ONE_FIGURE, WORN_PLACE, PTR(wearers_count));
    }
    for (;;) {
        u8 member = rd8(shop_members + rd16(member_row));
        u16 slot;

        if (member & 0x80) {
            break;
        }
        MenuCopyMember(member);
        wr16(new_attack, rd16(member_copy + 61));
        slot = MenuFigureSlot(rd8(member_copy)).y;
        wr8(figure_pose + slot, FIGURE_PLAIN);
        if (MenuCanWear_x16() != 0) {
            u16 worn;

            wr8(figure_pose + slot, FIGURE_MOVES);
            worn = rd16(menu_work_22);
            wr8(member_copy + worn, rd8(item_chosen));
            MenuWorkOutValues();
        }
        ShopShowValues(LO(rd16(tile_map_place)));
        inc8(member_row);
        wr8(tile_map_place, (u8)(rd8(tile_map_place) + MEMBER_COLUMNS));
    }
}

/*
 * @routine C2:DE21 ShopShowValues
 * WHAT IT DOES: Writes a member's attack and defence as they would be, and a sign for one who wears the
 * ware.
 * HOW: Two numbers, one line apart.
 * WAITS: no.
 * Entry: Y is the member's place in the map's lines, the member at $71. Exit: nothing.
 */
void ShopShowValues(u8 y)
{
    enum { SIGN_WORN = 0x38, NEXT_LINE = 0x40 };

    if (rd8(shop_member_wears + rd8(member_row)) != 0) {
        wr8(layer_1_map + 132 + y, SIGN_WORN);
    }
    wr8(WRDIVH, 0);
    wr8(menu_work + 1, rd8(member_copy + 61));
    wr8(menu_work, rd8(new_attack));
    ShopWriteValue(y);
    wr8(menu_work + 1, rd8(member_copy + 62));
    wr8(menu_work, rd8(new_defence));
    ShopWriteValue(y | NEXT_LINE);
}

/*
 * @routine C2:DE56 ShopWriteValue
 * WHAT IT DOES: Writes a number from 0 to 255 in two tiles, in colours that say whether it is more, less or
 * the same.
 * HOW: There are tiles with whole numbers from 0 to 99, once with room for hundreds before them and once
 * without. Two divisions run one after the other: by ten, for whether there is anything left of the last
 * figure, and by a hundred, whose remainder is the second tile.
 * WAITS: no.
 * Entry: Y is the place, the new number at $00, the one compared with at $01. Exit: nothing.
 */
void ShopWriteValue(u8 y)
{
    enum { SAME = 0x21, LESS = 0x3D, MORE = 0x29, FIRST_LEFT_TILE = 0x6E, WITHOUT_TENS = 100 };
    u8 value, now, colours = SAME, tens, rest;

    wr8(WRDIVL, rd8(menu_work));
    wr8(WRDIVB, 10);
    value = rd8(menu_work);
    now = rd8(menu_work + 1);
    if (value != now) {
        colours = value < now ? LESS : MORE;
    }
    wr8(layer_1_map + 1543 + y, colours);
    wr8(layer_1_map + 1545 + y, colours);
    tens = rd8(RDDIVL);
    wr8(WRDIVB, 100);
    wr8(layer_1_map + 1542 + y, (u8)(tens + FIRST_LEFT_TILE));
    rest = rd8(RDMPYL);
    if (tens < 1) {
        rest = (u8)(rest + WITHOUT_TENS);
    }
    wr8(layer_1_map + 1544 + y, rest);
}

/*
 * @routine C2:E017 ShopMembersOpen
 * WHAT IT DOES: Takes the cursor from the shop's commands to the party's members.
 * HOW: The cursor goes to the member it was on last. All figures get their full colours.
 * WAITS: no.
 * Entry: the cursor at $54. Exit: the next step at $68.
 */
void ShopMembersOpen(void)
{
    enum { STEP_MEMBERS = 6 };
    u8 next;

    wr8(order_list_scroll, rd8(menu_cursor));
    wr8(menu_step, STEP_MEMBERS);
    wr8(menu_cursor, rd8(save_slot));
    wr16(menu_work + 2, LINES_PLAIN);
    wr16(menu_work + 4, rd16(members_shown_count));
    do {
        u16 at = rd16(menu_work + 4);
        u8 member = rd8(shop_members + at);

        if (member & 0x80) {
            break;
        }
        wr8(menu_work, member);
        ShopFigureColours();
        wr16(menu_work, at);
        ShopMemberLines();
        next = inc8(menu_work + 4);
    } while (next < rd8(shop_members + 8));
    (void)MenuCommandsRun(WINDOWS_MEMBERS);
    (void)MenuQueueTransfer(SEND_TEXT);
}

/*
 * @routine C2:E058 ShopMemberLines
 * WHAT IT DOES: Gives the two lines of a member's numbers their colours.
 * HOW: Works out the member's place in the map.
 * WAITS: no.
 * Entry: which member at $00, the colours and the width at $02. Exit: nothing.
 */
void ShopMemberLines(void)
{
    u16 member = rd16(menu_work) & 0x00FF;

    wr16(tile_map_place, (u16)(member * MEMBER_COLUMNS + MEMBER_PLACE));
    MenuTextRowsColour(rd16(menu_work + 2), 2);
}

/*
 * @routine C2:E072 ShopMembersLight
 * WHAT IT DOES: Shows all members alike or dark, and the one whose equipment is open bright.
 * HOW: $03 says how for the others; for the one it is 0. The figures' colours are loaded to match.
 * WAITS: no.
 * Entry: the member at $71, the width and the way for the others at $02. Exit: nothing.
 */
void ShopMembersLight(void)
{
    u8 member;

    wr16(menu_work_22, rd16(menu_zero));
    wr8(menu_work + 5, rd8(menu_work + 3));
    do {
        member = rd8(menu_work_22);
        if (member == rd8(member_row)) {
            wr8(menu_work + 3, 0);
        }
        wr8(menu_work, rd8(menu_work_22));
        ShopMemberLines();
        wr8(menu_work, rd8(shop_members + rd16(menu_work_22)));
        ShopFigureColours();
        wr8(menu_work + 3, rd8(menu_work + 5));
        member = inc8(menu_work_22);
    } while (member < rd8(members_shown_count));
}

/* Loads the member at $71 and shows the equipment window with what is worn. */
static void show_equipment(u16 a)
{
    (void)MenuCopyChosenMember_x16(a);
    (void)MenuCommandsRun(WINDOWS_EQUIPMENT);
    (void)MenuDrawWorn(WORN_ITEMS);
}

/*
 * @routine C2:E0A5 ShopEquipmentOpen
 * WHAT IT DOES: Opens the equipment of the member under the cursor.
 * HOW: The window with the four worn things, the list of what fits the first place, and the other members
 * dark.
 * WAITS: one frame.
 * Entry: the cursor at $54. Exit: the member at $71.
 */
void ShopEquipmentOpen(void)
{
    enum { PLACE_FIRST_MEMBER = 0x0C };
    u8 member;

    wr16(text_values, 0);
    move_up(text_values + 2, text_values, 5);
    member = (u8)(rd8(menu_cursor) - PLACE_FIRST_MEMBER);
    wr8(member_row, member);
    show_equipment(W(0xFF, member));
    (void)MenuTaskPause_x16();
    wr8(menu_cursor, 0);
    ShopEquipmentList();
    wr8(line_table_marks, 0x55);
    wr8(layer_2_scroll_down + 1, 0);
    dec8(help_text_part);
    (void)MenuHelpShow(0);
    wr16(menu_work + 2, LINES_PLAIN);
    ShopMembersLight();
}

/*
 * @routine C2:E0F1 ShopEquipmentList
 * WHAT IT DOES: Shows the list of what fits the place of the equipment that the cursor is on.
 * HOW: Marks the place, sets where the list's bar stands and uses the routine of the equipment screen.
 * WAITS: no.
 * Entry: the cursor at $54. Exit: nothing.
 */
void ShopEquipmentList(void)
{
    ShopEquipmentMark();
    wr16(scroll_bar_column, 0x2A68);
    (void)MenuEquipMakeList();
    (void)MenuQueueTransfer(SEND_LOWER_TEXT);
}

/*
 * @routine C2:E108 ShopEquipmentTurn
 * WHAT IT DOES: Goes to the next or the last member with the page buttons while the equipment is open.
 * HOW: Goes round at both ends.
 * WAITS: one frame, if the member changes.
 * Entry: only the high byte of A means anything and is handed on; the buttons at $0D1D. Exit: the member at
 * $71.
 */
void ShopEquipmentTurn(u16 a)
{
    enum { PAGE_BUTTONS = 0x03, PAGE_UP = 0x02 };
    u8 member = rd8(member_row), buttons = rd8(menu_buttons) & PAGE_BUTTONS, sound;

    if (buttons == 0) {
        return;
    }
    if (buttons & PAGE_UP) {
        member++;
        if (member >= rd8(members_shown_count)) {
            member = 0;
        }
    } else {
        member--;
        if (member & 0x80) {
            member = (u8)(rd8(members_shown_count) - 1);
            if (member >= rd8(members_shown_count)) {
                member = 0;
            }
        }
    }
    if (member == rd8(member_row)) {
        return;
    }
    wr8(member_row, member);
    sound = MenuCursorSound(a);
    show_equipment(W(HI(a), sound));
    wr16(menu_work + 2, LINES_PLAIN);
    ShopMembersLight();
    ShopEquipmentMark();
    (void)MenuTaskPause_x16();
}

/*
 * @routine C2:E150 ShopEquipmentMark
 * WHAT IT DOES: Marks the place of the equipment that the cursor is on.
 * HOW: Notes the cursor's place and uses the routine of the equipment screen.
 * WAITS: no.
 * Entry: the cursor at $54. Exit: the place at $77.
 */
void ShopEquipmentMark(void)
{
    wr8(equipment_place, rd8(menu_cursor));
    MenuMarkPlace(WORN_SIGNS);
}

/*
 * @routine C2:E162 ShopTryOn
 * WHAT IT DOES: Shows what the thing under the cursor in the list would change if the member wore it.
 * HOW: Loads the member's record again and puts the thing into the copy.
 * WAITS: no.
 * Entry: only the high byte of A means anything and is handed on; the cursor at $54, the list's first row
 * at $0FC8. Exit: the thing at $04C9.
 */
void ShopTryOn(u16 a)
{
    enum { PLACE_FIRST_ITEM = 4 };
    u8 at, item;
    u16 worn;

    (void)MenuCopyChosenMember_x16(a);
    at = rd8(wearable_scroll);
    at = (u8)(at + rd8(menu_cursor));
    at = (u8)(at - PLACE_FIRST_ITEM);
    item = rd8(screen_work + at);
    wr8(item_chosen, item);
    worn = rd16(place_in_record_or_bag);
    wr8(member_copy + worn, item);
    ShopShowChange();
    (void)MenuQueueTransfer(SEND_LOWER_TEXT);
}

/*
 * @routine C2:E18A ShopShowChange
 * WHAT IT DOES: Works a member's values out with what is in the copy of the record, and shows which get
 * better or worse.
 * HOW: Seven values by a table; the colours of each are kept for the window list that writes them. One
 * accessory doubles a value first.
 * WAITS: no.
 * Entry: the member at $71, the thing to be worn at $04C9. Exit: nothing.
 */
void ShopShowChange(void)
{
    enum { DOUBLING_ACCESSORY = 0xA8, VALUES = 7, SAME = 0x00, BETTER = 0x08, WORSE = 0x1C };
    u8 value;

    MenuWorkOutValues();
    if (rd8(member_copy + 42) == DOUBLING_ACCESSORY) {
        wr8(new_abilities + 5, (u8)(rd8(new_abilities + 5) << 1));
    }
    value = rd8(menu_zero);
    do {
        u8 at = rd8(shop_compared_values + value), now, before, colours = SAME;

        wr8(menu_work, rd8(member_copy + at));
        now = rd8(new_values_base + at);
        wr8(member_copy + at, now);
        before = rd8(menu_work);
        if (now != before) {
            colours = now > before ? BETTER : WORSE;
        }
        wr8(text_values + value, colours);
        value++;
    } while (value < VALUES);
    ShopShowValues((u8)(rd8(member_row) * MEMBER_COLUMNS));
    (void)MenuCommandsRun(WINDOWS_VALUES);
    (void)MenuHelpShow(rd8(item_chosen));
}
