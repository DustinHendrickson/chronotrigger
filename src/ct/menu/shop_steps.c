/* The shop from step to step: choosing between buying and selling, the lists of wares and their scrolling,
   how many, and putting on what was bought. */
#include "ct.h"

/* The record of what goes to video memory (bank C2) and a window list (bank FF). */
enum { SEND_TEXT = VER(0xFBE3, 0xFCC2), WINDOWS_COMMANDS = VER(0xC2B0, 0xC0EF) };
enum { CONFIRM = 0x80, CANCEL = 0x40 };
enum { PAD_DOWN = 0x04, PAD_UP_DOWN = 0x0C };
/* The steps of the shop. */
enum { STEP_COMMAND = 1, STEP_BUY = 2, STEP_SELL = 3, STEP_SELL_COUNT = 4, STEP_BUY_COUNT = 5 };
/* The cursor's places on the two commands. */
enum { PLACE_BUY = 8, PLACE_SELL = 9 };
enum { MOST_OF_AN_ITEM = 99 };
enum { SOUND_MONEY = 0x55, SOUND_PUT_ON = 0xB5 };
/* The place in the map where the worn items are written. */
enum { WORN_ITEMS = VER(0x3664, 0x366A) };

/* The list's first row: at another address in each version. */
#define LIST_ROW VER(list_top, list_top_jp)

/* The cursor's sound if it has moved. */
static void moved_sound(void)
{
    u8 before = rd8(cursor_before);

    if (before != rd8(menu_cursor)) {
        (void)MenuCursorSound(0);
    }
}

/*
 * After the money was looked at: the most that can be paid for is at $36. False if that is none. Otherwise
 * $04CA becomes the first number that is too many.
 */
static bool limit_by_money(void)
{
    u8 more = rd8(shop_quotient + 1);

    more |= rd8(shop_quotient + 2);
    if (more == 0) {
        u8 most = rd8(shop_quotient);

        if (most == 0) {
            return false;
        }
        if (most < rd8(item_count_shown)) {
            wr8(item_count_shown, most);
        }
    }
    (void)MenuCursorSound(0);
    inc8(item_count_shown);
    dec8(scroll_bar_off);
    return true;
}

/* Scrolls one of the two lists of wares by a row, unless its end is reached. */
static void scroll_wares(u32 first_row, u32 wares, void (*write_row)(void))
{
    u8 row, held;

    wr8(menu_work, (u8)(rd8(wares) - 2));
    row = rd8(menu_cursor);
    row = (u8)(row + rd8(first_row));
    row = (u8)(row - 1);
    if (row >= rd8(menu_work)) {
        return;
    }
    wr16(line_table_target, 0x9083);
    wr16(line_table_bytes, 0x0025);
    wr8(slide_rows, 9);
    MenuListSlideStart();
    if (rd8(pressed_directions) & PAD_DOWN) {
        inc8(first_row);
    } else {
        dec8(first_row);
    }
    wr8(scroll_bar_position, rd8(first_row));
    wr8(menu_work_22, rd8(menu_cursor));
    wr16(tile_map_place, 0x335C);
    write_row();
    (void)MenuQueueTransfer(SEND_TEXT);
    (void)MenuCursorSound(0);
    held = rd8(repeat_afresh);
    if (!(held & 0x80)) {
        wr16(slide_distance, 0);
        for (;;) {
            u16 moved = rd16(slide_distance);

            wr16(slide_distance, (u16)(moved + rd16(slide_step)));
            if (dec16(slide_frames) == 0) {
                break;
            }
            MenuListSlideStep();
        }
    }
    ShopListMoveRows();
    wr16(slide_step, 0);
    wr8(transfer_queue_bytes, 0);
    wr16(line_table_source, 0x9710);
    set8(line_table_marks, 0x80);
}

/* Shows the ware under the cursor: what it is, how many there are, and who could use it. */
static void show_ware(u32 cursor, u32 first_row, u32 items, u32 numbers)
{
    u8 place, item, before, now;

    place = rd8(menu_cursor);
    wr8(cursor, place);
    place = (u8)(place + rd8(first_row));
    wr16(place_in_record_or_bag, place);
    wr8(item_count_shown, rd8(numbers + place));
    item = rd8(items + place);
    wr8(item_chosen, item);
    (void)MenuHelpShow(item);
    now = rd8(place_in_record_or_bag);
    before = rd8(member_before);
    wr8(member_before, now);
    if (now != before) {
        ShopShowMembers();
    }
    now = rd8(menu_cursor);
    if (now != rd8(cursor_before)) {
        (void)MenuCursorSound(0);
    }
    (void)MenuQueueTransfer(SEND_TEXT);
}

/*
 * @routine C2:D52B ShopStart
 * WHAT IT DOES: First step of the shop: draws it and lights the screen up.
 * HOW: Starts the second cursor's task and gives that cursor a place, a look and a blinking of its own.
 * WAITS: only in what it calls.
 * Entry: nothing. Exit: nothing.
 */
void ShopStart(void)
{
    ShopOpen();
    wr8(second_hand_row, 0x0B);
    MenuStartShopHand();
    wr8(second_hand_speed, 0xF8);
    wr16(second_hand_look, 0xB022);
    inc8(menu_step);
    MenuStartFadeIn();
}

/*
 * @routine C2:D546 ShopCommandStep
 * WHAT IT DOES: Second step of the shop: buying, selling, or going to the party's members.
 * HOW: Confirm opens one of the two lists, up and down go to the members, cancel leaves the shop.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopCommandStep(void)
{
    u8 buttons;

    wr8(figure_tiles_limit, 1);
    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (buttons & CONFIRM) {
        wr8(menu_tasks + 48, 0);
        wr8(member_before, 0xFF);
        (void)MenuCursorSound(0);
        if (rd8(menu_cursor) == PLACE_BUY) {
            wr8(menu_step, STEP_BUY);
            ShopBuyOpen();
        } else {
            wr8(menu_step, STEP_SELL);
            ShopSellOpen();
        }
        return;
    }
    if (buttons & CANCEL) {
        MenuLeave();
        return;
    }
    if (rd8(pressed_directions) & PAD_UP_DOWN) {
        wr8(menu_tasks + 48, 0);
        ShopMembersOpen();
    }
    moved_sound();
}

/*
 * @routine C2:D58B ShopBuyStep
 * WHAT IT DOES: The step in which a ware is chosen to buy.
 * HOW: Confirm goes on to how many: no more than make 99 with those that are owned and worn, and no more
 * than the money reaches for. With none it is the sound for no. Cancel goes back to the commands.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopBuyStep(void)
{
    u8 buttons, owned;

    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (!(buttons & (CONFIRM | CANCEL))) {
        ShopBuyMove();
        return;
    }
    if (!(buttons & CONFIRM)) {
        wr8(menu_cursor, PLACE_BUY);
        ShopBackToCommands();
        return;
    }
    wr8(menu_cursor, rd8(buy_cursor));
    owned = rd8(item_count_shown);
    owned = (u8)(owned + rd8(wearers_count));
    wr8(menu_work, owned);
    if (owned < MOST_OF_AN_ITEM) {
        wr8(item_count_shown, (u8)(MOST_OF_AN_ITEM - owned));
        ShopBuyMost();
        if (limit_by_money()) {
            wr8(menu_step, STEP_BUY_COUNT);
            ShopCountOpen();
            return;
        }
    }
    MenuSoundOne();
}

/*
 * @routine C2:D5DD ShopBackToCommands
 * WHAT IT DOES: Goes back from one of the lists to the choice between buying and selling.
 * HOW: With no ware chosen the members' panels are drawn plain, and their figures too. The task in the slot
 * at $C0 is stopped.
 * WAITS: no.
 * Entry: the cursor's place at $54. Exit: nothing.
 */
void ShopBackToCommands(void)
{
    wr8(item_chosen, 0);
    ShopShowMembers();
    (void)MenuCursorSound(0);
    ShopFiguresPlain();
    (void)MenuCommandsRun(WINDOWS_COMMANDS);
    (void)MenuQueueTransfer(SEND_TEXT);
    (void)MenuTasksStop(0x10, 0);
    wr8(menu_tasks + 48, 2);
    wr8(menu_step, STEP_COMMAND);
    ShopNoExplanation();
}

/*
 * @routine C2:D605 ShopFiguresPlain
 * WHAT IT DOES: Has the figures of all seven characters shown the plain way.
 * HOW: Each one's slot is looked up.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopFiguresPlain(void)
{
    wr8(menu_work, 6);
    do {
        wr8(figure_pose + MenuFigureSlot(rd8(menu_work)).y, 0);
    } while (!(dec8(menu_work) & 0x80));
}

/*
 * @routine C2:D618 ShopBuyCountStep
 * WHAT IT DOES: The step in which it is chosen how many of a ware to buy.
 * HOW: Confirm puts them into the bag and takes the money; the wares' numbers are counted again. It and
 * cancel go back to the list.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopBuyCountStep(void)
{
    u8 buttons;

    wr8(cursor_stays, 0xFF);
    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (!(buttons & (CONFIRM | CANCEL))) {
        ShopCountMove();
        return;
    }
    if (buttons & CONFIRM) {
        (void)MenuBagAdd();
        ShopMoneyTake();
        ShopCountOwned();
        MenuSound(SOUND_MONEY);
    }
    (void)MenuCursorSound(0);
    wr8(scroll_bar_off, 0);
    wr8(menu_step, STEP_BUY);
    ShopCountClose();
}

/*
 * @routine C2:D645 ShopSellStep
 * WHAT IT DOES: The step in which something of the bag is chosen to sell.
 * HOW: Confirm goes on to how many: no more than there are, and no more than the purse can take money for.
 * Cancel goes back to the commands.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopSellStep(void)
{
    u8 buttons;

    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (!(buttons & (CONFIRM | CANCEL))) {
        ShopSellMove();
        return;
    }
    if (!(buttons & CONFIRM)) {
        wr8(menu_cursor, PLACE_SELL);
        ShopBackToCommands();
        return;
    }
    wr8(menu_cursor, rd8(sell_cursor));
    if (rd8(item_chosen) != 0 && rd8(item_count_shown) != 0) {
        ShopSellMost();
        if (limit_by_money()) {
            wr8(menu_step, STEP_SELL_COUNT);
            ShopCountOpen();
            return;
        }
    }
    MenuSoundOne();
}

/*
 * @routine C2:D690 ShopSellCountStep
 * WHAT IT DOES: The step in which it is chosen how many to sell.
 * HOW: Confirm takes them out of the bag and pays for them. It and cancel go back to the list, which is
 * made and written again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopSellCountStep(void)
{
    u8 buttons;

    wr8(cursor_stays, 0xFF);
    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (!(buttons & (CONFIRM | CANCEL))) {
        ShopCountMove();
        return;
    }
    if (buttons & CONFIRM) {
        MenuBagTake();
        ShopMoneyAdd();
        MenuSound(SOUND_MONEY);
    }
    wr8(scroll_bar_shown, 0);
    (void)MenuCursorSound(0);
    wr8(menu_step, STEP_SELL);
    wr8(scroll_bar_off, 0);
    ShopCountClose();
    ShopMakeSellList();
    ShopSellWrite();
}

/*
 * @routine C2:D6C3 ShopMemberStep
 * WHAT IT DOES: The step in which the cursor is on the party's members, to change what one wears.
 * HOW: Confirm opens the member's equipment. Up, down and cancel go back to the commands; the place among
 * the members is kept.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopMemberStep(void)
{
    u8 buttons;

    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (buttons & CONFIRM) {
        (void)MenuCursorSound(0);
        ShopEquipmentOpen();
        inc8(menu_step);
        return;
    }
    if (!(buttons & CANCEL) && !(rd8(pressed_directions) & PAD_UP_DOWN)) {
        moved_sound();
        return;
    }
    (void)MenuCursorSound(0);
    MenuFigureColours();
    wr8(menu_work, 0);
    wr16(menu_work + 2, 0x001C);
    ShopMemberLines();
    inc8(palettes_changed);
    wr8(save_slot, rd8(menu_cursor));
    wr8(menu_cursor, rd8(order_list_scroll));
    wr8(menu_tasks + 48, 2);
    wr8(menu_step, STEP_COMMAND);
    (void)MenuCommandsRun(WINDOWS_COMMANDS);
    (void)MenuQueueTransfer(SEND_TEXT);
}

/*
 * @routine C2:D715 ShopWornStep
 * WHAT IT DOES: The step in which one of the four places of a member's equipment is chosen.
 * HOW: Confirm goes to the list of what fits there, if there is anything. The page buttons change the
 * member. Cancel takes the equipment's window away.
 * WAITS: only in what it calls.
 * Entry: only the high byte of A means anything and is handed on. Exit: nothing.
 */
void ShopWornStep(u16 a)
{
    enum { PLACE_FIRST_MEMBER = 0x0C, PLACE_FIRST_ITEM = 4 };
    u8 buttons;

    a = MenuReadButtons(a, 0).a;
    buttons = rd8(menu_buttons);
    if (buttons & CONFIRM) {
        wr8(menu_cursor, rd8(cursor_before));
        if (rd8(wearable_count) == 0) {
            MenuSoundOne();
            return;
        }
        (void)MenuCursorSound(a);
        wr8(menu_cursor, PLACE_FIRST_ITEM);
        inc8(menu_step);
        return;
    }
    if (buttons & CANCEL) {
        (void)MenuCursorSound(a);
        move_up(cursor_place_column, sorted_counts, 0x48);
        wr16(menu_work + 2, 0x0004);
        ShopMembersLight();
        wr8(menu_cursor, (u8)(rd8(member_row) + PLACE_FIRST_MEMBER));
        dec8(menu_step);
        wr8(line_table_marks, 0x2F);
        inc8(layer_2_scroll_down + 1);
        (void)MenuTasksStop(0x50, 0);
        (void)MenuQueueTransfer(SEND_TEXT);
        return;
    }
    ShopEquipmentTurn(a);
    ShopEquipmentList();
    moved_sound();
}

/* True if the list of what can be worn has just slid by a row: its top is not the one noted before. */
static bool list_has_slid(void)
{
    u8 noted = rd8(VER(list_top, list_top_jp));

    return noted != rd8(wearable_scroll);
}

/* The cursor's sound with A still 16 bits wide: the bytes behind the two places are compared too. */
static void moved_sound_wide(void)
{
    u16 before = rd16(cursor_before);

    if (before != rd16(menu_cursor)) {
        (void)MenuCursorSound(before);
    }
}

/*
 * @routine C2:D778 ShopPutOnStep
 * WHAT IT DOES: The step in which something is chosen from the bag for a member to wear.
 * HOW: While the cursor moves, the member's numbers are shown as they would be. Confirm puts what was worn
 * into the bag and takes the new one out. It and cancel load the member again and go back to the four
 * places. A bug: in the frame in which the list slides A stays 16 bits wide, and the cursor's sound
 * depends on two more bytes.
 * WAITS: no.
 * Entry: only the high byte of A means anything and is handed on. Exit: nothing.
 */
void ShopPutOnStep(u16 a)
{
    u8 buttons, sound;

    a = MenuReadButtons(a, 0).a;
    buttons = rd8(menu_buttons);
    if (!(buttons & (CONFIRM | CANCEL))) {
        bool slid;

        a = MenuEquipScrollItems(a);
        slid = list_has_slid();
        ShopTryOn(a);
        if (slid) {
            moved_sound_wide();
        } else {
            moved_sound();
        }
        return;
    }
    if (buttons & CONFIRM) {
        u16 worn, kept, member;
        u8 item;

        wr8(pieces_chosen, 1);
        worn = rd16(place_in_record_or_bag);
        member = rd16(member_record_place);
        wr8(item_chosen, rd8(AT(0x7E, member) + worn));
        kept = MenuBagAdd();
        worn = W(HI(kept), LO(worn));
        item = rd8(member_copy + worn);
        wr8(item_chosen, item);
        member = rd16(member_record_place);
        wr8(AT(0x7E, member) + worn, item);
        MenuBagTake();
        MenuSound(SOUND_PUT_ON);
        MenuUpdateMemberValues();
        a = MenuDrawWorn(WORN_ITEMS);
    }
    sound = MenuCursorSound(a);
    (void)MenuCopyChosenMember_x16(W(HI(a), sound));
    wr8(item_chosen, 0);
    ShopShowChange();
    dec8(menu_step);
    wr8(menu_cursor, rd8(equipment_place));
}

/*
 * @routine C2:D7CF ShopBuyMove
 * WHAT IT DOES: Moves through the list of wares to buy and shows the one under the cursor.
 * HOW: The page buttons move the list by a page, its edge by a row. For the ware: its explanation, how many
 * are owned, and the members it is good for. The list that is sold from has a routine just like it.
 * WAITS: for a frame after a page, and for the frames of the scrolling.
 * Entry: the cursor's place kept at $1040, the first row at $1041. Exit: the ware at $04C9, how many are
 * owned at $04CA.
 */
void ShopBuyMove(void)
{
    wr8(LIST_ROW, rd8(buy_scroll));
    if (MenuPageList() != 0) {
        wr8(buy_scroll, rd8(LIST_ROW));
        ShopBuyWrite();
        (void)MenuTaskPause_x16();
    } else if (MenuListEdge(0).n) {
        scroll_wares(buy_scroll, ware_count, ShopBuyWriteRow);
    }
    show_ware(buy_cursor, buy_scroll, shop_wares, shop_wares_owned);
}

/*
 * @routine C2:D8B2 ShopSellMove
 * WHAT IT DOES: Moves through the list of what can be sold and shows the thing under the cursor.
 * HOW: The same as for the wares to buy, with the places of the other list.
 * WAITS: for a frame after a page, and for the frames of the scrolling.
 * Entry: the cursor's place kept at $1042, the first row at $1043. Exit: the thing at $04C9, how many there
 * are at $04CA.
 */
void ShopSellMove(void)
{
    wr8(LIST_ROW, rd8(sell_scroll));
    if (MenuPageList() != 0) {
        wr8(sell_scroll, rd8(LIST_ROW));
        ShopSellWrite();
        (void)MenuTaskPause_x16();
    } else if (MenuListEdge(0).n) {
        scroll_wares(sell_scroll, sell_count, ShopSellWriteRow);
    }
    show_ware(sell_cursor, sell_scroll, sell_items, sell_item_counts);
}
