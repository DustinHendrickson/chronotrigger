/* The item screen: opening it, its steps, and sorting the bag. */
#include "ct.h"

enum {
    WORK_RAM = 0x7E, MENU_DATA = 0xFF,
    CONFIRM = 0x80, CANCEL = 0x40,
    USABLE_IN_MENU = 0x02, KEY_ITEM = 0x08,     /* bits of an item's flags */
    /* cursor places below the ones for the rows: the two words at the top */
    ON_USE = VER(0x0A, 0x14), ON_SORT = VER(0x0B, 0x15),
    CHOOSE_ACTION = 1, CHOOSE_ITEM = 2, SORT = 4, SHOW_FACTS = 5,       /* steps of the screen */
    HAND_TASK_BIT = 0x40,
    SEND_LAYER_1 = VER(0xFBE3, 0xFCC2), SEND_LAYER_2 = VER(0xFBFF, 0xFCDE),
    SEND_BACKGROUND = VER(0xFBF8, 0xFCD7), SEND_LIST = VER(0xFC1B, 0xFCFA),
    ITEMS = 0xF2
};

/*
 * @routine C2:AA40 MenuItemsBegin
 * WHAT IT DOES: Step 0 of the item screen: opens it with the cursor in the bag.
 * HOW: A sound, then the opening; the step for choosing an item is noted before.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemsBegin(void)
{
    (void)MenuCursorSound(0);
    wr8(menu_step, CHOOSE_ITEM);
    MenuItemsOpen();
}

/*
 * @routine C2:AA4A MenuItemsChooseAction
 * WHAT IT DOES: Step 1: the player chooses between using and sorting.
 * HOW: Using goes on to the bag with the cursor where it was, sorting to its own step. Cancelling goes back
 * to the first screen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemsChooseAction(void)
{
    u8 buttons, place;

    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (!(buttons & CONFIRM)) {
        if (buttons & CANCEL) {
            MenuBackToMain();
            return;
        }
        place = rd8(cursor_before);
        if (place != rd8(menu_cursor)) {
            (void)MenuCursorSound(0);
        }
        return;
    }
    (void)MenuCursorSound(0);
    place = rd8(menu_cursor);
    if (place == ON_USE) {
        wr8(scroll_bar_off, 0);
        wr8(menu_cursor, rd8(bag_cursor));
        wr8(help_text_part, 0xFF);
        wr8(menu_step, CHOOSE_ITEM);
    } else if (place == ON_SORT) {
        wr8(menu_step, SORT);
    }
}

/*
 * @routine C2:AA86 MenuItemsChooseFirst
 * WHAT IT DOES: Step 2: the player goes along the bag and chooses an item.
 * HOW: Confirming notes the place at $0F00 and leaves a second hand there, for the same step comes again to
 * choose where to. Cancelling goes back to step 1, puts the hand away and clears the help text.
 * WAITS: while the list scrolls.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemsChooseFirst(void)
{
    u8 buttons;

    wr16(screen_work, 0xFFFF);
    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (buttons & CONFIRM) {
        (void)MenuCursorSound(0);
        wr16(screen_work, rd16(place_in_record_or_bag));
        inc8(menu_step);
        wr16(second_hand_row, rd16(bag_cursor));
        MenuStartBagHand();
    } else if (buttons & CANCEL) {
        (void)MenuCursorSound(0);
        dec8(help_text_part);
        wr8(menu_step, CHOOSE_ACTION);
        dec8(scroll_bar_off);
        wr8(menu_cursor, ON_USE);
        wr8(sprite_table + 1, 0xE0);
        (void)MenuHelpShow(0);
    } else {
        MenuItemListMove();
    }
}

/* Change two bytes for each other. */
static void change_places(u32 first, u32 second)
{
    u8 kept = rd8(first);

    wr8(first, rd8(second));
    wr8(second, kept);
}

/*
 * @routine C2:AAC8 MenuItemsChooseSecond
 * WHAT IT DOES: Step 3: the player chooses where the item goes, or uses it by confirming at the same place
 * again.
 * HOW: Another place: the two change places in the bag. The same place: an item that can be used in the menu
 * is used; of a thing to wear its facts are shown, in a step of their own. Cancelling and everything else but
 * that goes back to step 2, and the second hand goes away.
 * WAITS: while the list scrolls, one frame before the bag is drawn again, and in what using the item does.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemsChooseSecond(void)
{
    enum { FIRST_OTHER_ITEM = 0xBC };
    u8 buttons, item;
    u16 first, second;

    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (!(buttons & CONFIRM) && !(buttons & CANCEL)) {
        MenuItemListMove();
        return;
    }
    if (buttons & CONFIRM) {
        (void)MenuCursorSound(0);
        first = rd16(screen_work);
        if (first == rd16(place_in_record_or_bag)) {
            first = rd16(screen_work);
            item = rd8(bag_items + first);
            wr8(item_chosen, item);
            if (rd8(item_or_tech_flags + item) & USABLE_IN_MENU) {
                (void)MenuItemUse(item);
            } else {
                item = rd8(item_chosen);
                if (item != 0 && item < FIRST_OTHER_ITEM) {
                    dec8(scroll_bar_off);
                    wr8(menu_step, SHOW_FACTS);
                    (void)MenuItemFacts();
                    (void)MenuTasksStop(HAND_TASK_BIT, 0);
                    return;
                }
            }
            wr8(menu_step, CHOOSE_ITEM);
            (void)MenuTasksStop(HAND_TASK_BIT, 0);
            return;
        }
        second = rd16(place_in_record_or_bag);
        change_places(bag_items + first, bag_items + second);
        change_places(bag_counts + first, bag_counts + second);
    }
    (void)MenuTaskPause_x16();
    MenuItemListDraw();
    (void)MenuQueueTransfer(SEND_LAYER_1);
    wr8(menu_step, CHOOSE_ITEM);
    (void)MenuTasksStop(HAND_TASK_BIT, 0);
}

/*
 * @routine C2:AB4A MenuItemsSort
 * WHAT IT DOES: Step 4: sorts the bag and goes back to step 1.
 * HOW: The sorted bag is drawn again; the cursor goes to the word for using.
 * WAITS: one frame.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemsSort(void)
{
    MenuSortBag();
    (void)MenuTaskPause_x16();
    MenuItemListDraw();
    (void)MenuQueueTransfer(SEND_LAYER_1);
    wr8(menu_cursor, ON_USE);
    wr8(menu_step, CHOOSE_ACTION);
}

/*
 * @routine C2:AB62 MenuSortBag
 * WHAT IT DOES: Puts the bag in order.
 * HOW: Everything is first laid out by its number, so that the same things come together, at most 99 of each.
 * Then they are put back: the things to use, then what has the mark of the story's items, then weapons,
 * armour, helmets and accessories, each kind in the order of the numbers. The rest of the bag is emptied.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSortBag(void)
{
    enum { MOST_OF_ONE = 99, CLASSES = 5 };
    u8 place, item, class;

    wr16(menu_work_block, 0);
    move_up(menu_work_block + 2, menu_work_block, 0x01FE);
    wr16(order_screen_places, 0);
    move_up(order_screen_places + 2, order_screen_places, 0x001E);
    wr16(menu_work, 0);

    place = 0;
    do {
        item = rd8(bag_items + place);
        if (item != 0) {
            u8 count;

            wr8(menu_work_block + item, item);
            count = rd8(bag_counts + place);
            count = (u8)(count + rd8(sorted_counts + item));
            if (count > MOST_OF_ONE) {
                count = MOST_OF_ONE;
            }
            wr8(sorted_counts + item, count);
        }
        place++;
    } while (place != 0);

    place = MenuSortOneClass(0, 0);
    for (item = 0; item < ITEMS; item++) {
        if (rd8(menu_work_block + item) == 0 || !(rd8(item_or_tech_flags + item) & KEY_ITEM)) {
            continue;
        }
        wr8(bag_items + place, item);
        wr8(menu_work_block + item, 0);
        wr8(bag_counts + place, rd8(sorted_counts + item));
        place++;
    }
    for (class = 1; class < CLASSES; class++) {
        place = MenuSortOneClass(class, place);
    }
    while (place != 0) {
        wr8(bag_items + place, 0);
        wr8(bag_counts + place, 0);
        place++;
    }
}

/*
 * @routine C2:ABE9 MenuSortOneClass
 * WHAT IT DOES: Puts all things of one class back into the bag.
 * HOW: Two tables give the class's first item and how many it has. Items with the story's mark are passed
 * over.
 * WAITS: no.
 * Entry: the class in the order of the sorted bag; the next free place. Exit: the next free place.
 */
u8 MenuSortOneClass(u8 class, u8 place)
{
    u8 item;

    wr8(menu_work, rd8(sort_item_counts + class));
    item = rd8(sort_first_items + class);
    do {
        if (!(rd8(item_or_tech_flags + item) & KEY_ITEM)) {
            u8 there = rd8(menu_work_block + item);

            if (there != 0) {
                wr8(bag_items + place, there);
                wr8(bag_counts + place, rd8(sorted_counts + item));
                place++;
            }
        }
        item++;
    } while (dec8(menu_work) != 0);
    return place;
}

/*
 * @routine C2:AC1D MenuItemsShowFacts
 * WHAT IT DOES: Step 5: the facts about a thing to wear stay on the screen until a button is pressed.
 * HOW: Confirming or cancelling switches their window off and goes back to step 2.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemsShowFacts(void)
{
    inc8(cursor_stays);
    (void)MenuReadButtons(0, 0);
    if (rd8(menu_buttons) & (CONFIRM | CANCEL)) {
        (void)MenuCursorSound(0);
        clear8(line_table_marks, 0x04);
        wr8(menu_step, CHOOSE_ITEM);
        wr8(scroll_bar_off, 0);
    }
}

/*
 * @routine C2:AD50 MenuItemsShowPanel
 * WHAT IT DOES: Draws the panel of the items: the beginning of the bag.
 * HOW: The windows, the colours, the list unless the story keeps the party's things from them, and the
 * shading.
 * WAITS: two frames.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemsShowPanel(void)
{
    enum {
        WINDOWS_PANEL = VER(0xC05D, 0xBE81),
        COLOURS_1 = VER(0xCC34, 0xCACE), COLOURS_2 = VER(0xCBB4, 0xCA4E)
    };

    (void)MenuCommandsRun(WINDOWS_PANEL);
    wr16(text_tile, 0);
    wr16(help_text_shown, 0xFFFF);
    move_up(AT(WORK_RAM, 0x9520), AT(MENU_DATA, COLOURS_1), 16);
    move_up(AT(WORK_RAM, 0x94C0), AT(MENU_DATA, COLOURS_2), 8);
    inc16(menu_tasks + 25);
    inc16(menu_tasks + 25);
    MenuTaskPause_a16x16();
    wr16(text_lines_map + 128, 0);
    move_up(text_lines_map + 128 + 2, text_lines_map + 128, 0x01FE);
    if (rd8(bag_hidden) == 0) {
        MenuItemListDraw();
    }
    (void)MenuQueueTransfer(SEND_LIST);
    (void)MenuTaskPause_x16();
    MenuBuildWindowShading();
    wr16(layer_3_scroll_down, 1);
    wr8(line_table_marks, 0x19);
    MenuHideSprites();
    (void)MenuQueueTransfer(SEND_LAYER_1);
    (void)MenuQueueTransfer(SEND_LAYER_2);
}

/*
 * @routine C2:ADC3 MenuItemsReturnToPanel
 * WHAT IT DOES: Makes the panel out of the item screen when that is left.
 * HOW: A bag that was hidden comes back, and the line transfers are those of the panel.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemsReturnToPanel(void)
{
    MenuShowBagAgain();
    wr8(line_table_marks, 0x19);
}

/*
 * @routine C2:ADD0 MenuItemsOpen
 * WHAT IT DOES: Opens the item screen out of its panel.
 * HOW: Hides the bag if the story wants it, draws the windows, sets the numbers of the list and its scroll
 * bar and puts the cursor where it was. In the American version the bag has 242 rows, ten on the screen, and
 * a common routine works the bar out; in the Japanese one two items stand side by side and the numbers are
 * fixed.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemsOpen(void)
{
    enum { WINDOWS_SCREEN = VER(0xC0A6, 0xBECA), ROWS = 10, BAR_PLACE = 0x50E8 };

    MenuHideBag();
    (void)MenuCommandsRun(WINDOWS_SCREEN);
#if JP
    wr8(letter_attributes, 0);
    wr8(list_first_cursor_jp, 0);
    wr8(help_letters_or_list_last_cursor, 18);
    wr8(help_dots_or_list_rows, ROWS);
    wr16(scroll_bar_column, BAR_PLACE);
    wr8(scroll_bar_end, 111);
    wr8(help_target_or_list_last_top, 111);
    wr8(scroll_bar_position, rd8(bag_scroll));
    wr16(scroll_bar_step_fraction, 0x00EF);
#else
    wr16(scroll_bar_column, BAR_PLACE);
    wr16(WRDIVL, 0x6800);
    wr8(letter_attributes, 0);
    wr8(list_first_cursor, 0);
    wr8(menu_work, ROWS);
    MenuListSize(ITEMS);
    wr8(scroll_bar_position, rd8(bag_scroll));
#endif
    MenuStartScrollBar();
    wr8(menu_cursor, rd8(bag_cursor));
    MenuFigureColours();
    wr8(line_table_marks, 0x39);
    inc8(palettes_changed);
    (void)MenuQueueTransfer(SEND_BACKGROUND);
    MenuCursorShow();
}
