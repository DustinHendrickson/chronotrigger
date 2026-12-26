/* The shop's lists of wares: opening the shop, the prices, what is for sale and what of the bag can be
   sold, and writing and scrolling both lists. */
#include "ct.h"

/* The records of what goes to video memory (bank C2) and the window lists (bank FF). */
enum {
    SEND_ALL_TEXT = VER(0xFBCE, 0xFCAD),
    SEND_TEXT = VER(0xFBE3, 0xFCC2),
    SEND_ALL_WINDOWS = VER(0xFBF8, 0xFCD7),
    SEND_BOTTOM_LINE = VER(0xFC3E, 0xFD1D),
    SEND_NUMBER_TILES = VER(0xDB98, 0xDC41),
    WINDOWS_SHOP = VER(0xC213, 0xC052),
    WINDOWS_BUY = VER(0xC2C1, 0xC100),
    WINDOWS_SELL = VER(0xC2CB, 0xC10A)
};
/* Colours in bank FF, and the palettes of the menu's colours that they go to. */
enum { COLOURS_LETTERS = VER(0xCBAC, 0xCA46), COLOURS_LOW = 0x9C70 };
#define PALETTE(n) (menu_colours + 0x20 * (n))
enum { LIST_ROWS = 8, FIRST_ROW = 0x2F5C, BEHIND_LAST_ROW = 0x335C, ROW_LINES = 0x80 };
enum { BAR_PLACE = VER(0x2AF0, 0x2AE8) };
enum { PLACE_BUY = 8, PLACE_FIRST_MEMBER = 0x0C, NOBODY = 0xFF };

/* The list's first row, and the cursor's places on its first and last row: at other addresses in each
   version. */
#define LIST_ROW VER(list_top, list_top_jp)
#define LIST_FIRST_PLACE VER(list_first_cursor, list_first_cursor_jp)
#define LIST_LAST_PLACE VER(list_last_cursor, help_letters_or_list_last_cursor)

/*
 * @routine C2:D995 ShopListMoveRows
 * WHAT IT DOES: Moves the rows of a list of wares in the map by one, after a scroll.
 * HOW: The word read starts one byte before the step, so that its top bit is the step's sign. Down: sixteen
 * lines go up by two. Up: fourteen lines go down from the last one, and the new row is copied to the top
 * from below the list.
 * WAITS: no.
 * Entry: the step at $0D22. Exit: nothing.
 */
void ShopListMoveRows(void)
{
    enum { ROW_BYTES = VER(0x20, 0x1E), LINE_BYTES = 0x40 };

    if (!(rd16(fade_frames) & 0x8000)) {
        wr16(menu_work, 0x2F9C);
        wr16(menu_work + 2, 0x2F1C);
        wr16(menu_work + 4, 16);
        do {
            u16 from = rd16(menu_work);
            u16 to = rd16(menu_work + 2);

            move_up(AT(0x7E, to), AT(0x7E, from), ROW_BYTES);
            wr16(menu_work, (u16)(rd16(menu_work) + LINE_BYTES));
            wr16(menu_work + 2, (u16)(rd16(menu_work + 2) + LINE_BYTES));
        } while (dec16(menu_work + 4) != 0);
        return;
    }
    wr16(menu_work, VER(0x327B, 0x3279));
    wr16(menu_work + 2, VER(0x32FB, 0x32F9));
    wr16(menu_work + 4, 14);
    do {
        u16 from = rd16(menu_work);
        u16 to = rd16(menu_work + 2);

        move_down(AT(0x7E, to), AT(0x7E, from), ROW_BYTES);
        wr16(menu_work, (u16)(rd16(menu_work) - LINE_BYTES));
        wr16(menu_work + 2, (u16)(rd16(menu_work + 2) - LINE_BYTES));
    } while (dec16(menu_work + 4) != 0);
    move_up(layer_1_map + 256, layer_1_map + 1280, 0x80);
}

/*
 * @routine C2:DACA ShopOpen
 * WHAT IT DOES: Draws the shop as it is when it opens.
 * HOW: The windows, the members, the shop's wares by its number from a table of lists, the colours, the
 * tiles with small numbers, the figures, and the prices.
 * WAITS: only in what it calls.
 * Entry: the shop's number at $71. Exit: nothing.
 */
void ShopOpen(void)
{
    enum { WARES_BYTES = 0x20, CURSOR_TABLE_BYTES = 0x48 };
    u16 wares;

    wr8(save_slot, PLACE_FIRST_MEMBER);
    wr8(menu_cursor, PLACE_BUY);
    MenuHideSprites();
    (void)MenuCommandsRun(WINDOWS_SHOP);
    ShopMakeMembers();
    wr16(buy_cursor, 0);
    wr16(sell_cursor, 0);
    move_up(sorted_counts, cursor_place_column, CURSOR_TABLE_BYTES);
    wares = (u16)((rd16(member_row) & 0x00FF) << 1);
    move_up(shop_wares, AT(0xCC, rd16(shop_wares_lists + wares)), WARES_BYTES);
    ShopCountWares();
    wr16(help_text_shown, 0);
    ShopNoExplanation_a16();
    move_up(PALETTE(2), AT(0xFF, COLOURS_LETTERS), 8);
    move_up(PALETTE(2) + 8, AT(0xFF, COLOURS_LETTERS), 8);
    move_up(PALETTE(7), AT(0xFF, COLOURS_LOW), 8);
    move_up(PALETTE(7) + 8, AT(0xFF, COLOURS_LOW), 8);
    MenuHalveColours(PTR(PALETTE(4)));
    wr16(column_shifts_down, 0x61FF);
    move_up(column_shifts_down + 2, column_shifts_down, 0x14);
    ShopNumberTiles();
    ShopPlaceFigures();
    MenuFiguresTaskStart();
    wr8(item_chosen, 0);
    ShopShowMembers();
    wr8(item_count_shown, 0);
    inc8(palettes_changed);
    MenuBuildWindowShading();
    ShopMakePrices();
    (void)MenuQueueTransfer(SEND_BOTTOM_LINE);
    (void)MenuQueueTransfer(SEND_ALL_TEXT);
    (void)MenuQueueTransfer(SEND_ALL_WINDOWS);
    (void)MenuQueueTransfer(SEND_NUMBER_TILES);
    wr8(line_table_marks, 0x2F);
}

/*
 * @routine C2:DB9F ShopMakePrices
 * WHAT IT DOES: Works out the prices of the shop's wares.
 * HOW: The item's own price times the game's price number, divided by 256 and rounded up. The least price
 * is 1, and what does not fit 16 bits becomes 65000.
 * WAITS: no.
 * Entry: the wares at $1000 with 0 after the last, the price number in the event memory. Exit: the prices
 * at $6E00, a word for each item.
 */
void ShopMakePrices(void)
{
    enum { HIGHEST_PRICE = 65000 };

    wr16(menu_work + 4, rd16(shop_price_factor));
    wr16(menu_work + 2, 2);
    wr16(menu_work_22, 0);
    for (;;) {
        u16 item = rd16(shop_wares + rd16(menu_work_22)) & 0x00FF;
        u16 price;

        if (item == 0) {
            return;
        }
        item = (u16)(item << 1);
        wr16(menu_work, rd16(item_values + item));
        ShopMultiplyWord();
        if ((rd16(row_below_or_product_middle + 1) & 0x00FF) != 0) {
            price = HIGHEST_PRICE;
        } else {
            if ((rd16(shop_product) & 0x00FF) != 0) {
                inc16(record_most_hit_points);
            }
            price = rd16(record_most_hit_points);
            if (price == 0) {
                price = 1;
            }
        }
        wr16(shop_prices_or_name_lines + item, price);
        inc16(menu_work_22);
    }
}

/*
 * @routine C2:DBE8 ShopMakeMembers
 * WHAT IT DOES: Makes the list of the party's members for the shop and has the cursor stop at the last one.
 * HOW: Empty places are left out. Two entries of the cursor's table are changed so that it goes round from
 * the first member to the last and back.
 * WAITS: no.
 * Entry: the party at $0D5F, the number of members at $85. Exit: the list at $104D with $FF after the last,
 * its length at $1055.
 */
void ShopMakeMembers(void)
{
    enum { PARTY_PLACES = 9 };
    u8 place, members = 0, last, twice;
    bool carry;

    for (place = 0; place < PARTY_PLACES; place++) {
        u8 member = rd8(member_list + place);

        if (!(member & 0x80)) {
            wr8(shop_members + members, member);
            members++;
        }
    }
    wr8(shop_members + members, NOBODY);
    wr8(shop_members + 8, members);
    last = (u8)(rd8(members_shown_count) - 1);
    wr8(menu_work, last);
    wr8(last_member_goes_down, (u8)(last + PLACE_FIRST_MEMBER));
    wr8(menu_work, (u8)(rd8(menu_work) << 1));
    twice = rd8(menu_work);
    carry = (twice & 0x80) != 0;
    last = add8((u8)(twice << 1), rd8(menu_work), &carry);
    wr8(last_member_goes_left + last, PLACE_FIRST_MEMBER);
}

/*
 * @routine C2:DC1E ShopPlaceFigures
 * WHAT IT DOES: Puts the members' figures into the shop's lower part, each with the tiles for its numbers.
 * HOW: A table has how far each one is to the right. The list ends at a number with bit 7, at the latest
 * after 33 members, when eight columns for each no longer fit into a byte.
 * WAITS: no.
 * Entry: the members at $104D. Exit: nothing.
 */
void ShopPlaceFigures(void)
{
    enum { FIGURE_LINE = 0xC0, PLAIN = 0x20, NUMBER_SIGN = 0x2E, MEMBER_COLUMNS = 8 };
    bool full;

    (void)MenuFiguresClear();
    wr8(figure_tiles_limit, 7);
    wr8(menu_work + 2, 0);
    wr8(menu_work + 3, 0);
    wr8(member_row, 0);
    do {
        u8 member = rd8(shop_members + rd16(member_row));
        struct r_a16_y16 figure;
        u16 at;

        if (member & 0x80) {
            break;
        }
        MenuCopyMember(member);
        figure = MenuFigureSlot(rd8(member_copy));
        wr8(figure_slot_character + figure.y, LO(figure.a));
        at = rd16(menu_work + 2);
        wr8(figure_place + 1 + figure.y, rd8(shop_figure_places + at));
        wr8(figure_place + figure.y, FIGURE_LINE);
        full = LO(at) >> 5 & 1;
        at = LO(at * MEMBER_COLUMNS);
        wr8(layer_1_map + 1540 + at, rd8(member_copy) | PLAIN);
        wr8(layer_1_map + 1541 + at, PLAIN);
        wr8(layer_1_map + 1604 + at, NUMBER_SIGN);
        inc8(menu_work + 2);
        inc8(member_row);
    } while (!full);
}

/*
 * @routine C2:DC7B ShopBuyOpen
 * WHAT IT DOES: Opens the list of wares to buy.
 * HOW: The cursor comes back to where it was if the player wants cursors kept, else it goes to the top.
 * WAITS: only in what it calls.
 * Entry: nothing. Exit: nothing.
 */
void ShopBuyOpen(void)
{
    wr8(help_text_part, 0xFF);
    wr8(menu_cursor, 0);
    wr16(scroll_bar_column, BAR_PLACE);
    (void)MenuCommandsRun(WINDOWS_BUY);
    if (rd8(setting_cursors_kept) == 0) {
        wr8(buy_cursor, 0);
        wr8(buy_scroll, 0);
    }
    wr8(menu_cursor, rd8(buy_cursor));
    wr8(scroll_bar_position, rd8(buy_scroll));
    ShopBuyWrite();
    ShopBarSize(LO(rd16(ware_count)));
    ShopCountOwned();
    MenuStartScrollBar();
    (void)MenuQueueTransfer(SEND_TEXT);
}

/*
 * @routine C2:DCBE ShopCountWares
 * WHAT IT DOES: Counts the shop's wares and empties the list behind the last one.
 * HOW: The list in the ROM ends with 0; what was copied behind it belongs to the next shop.
 * WAITS: no.
 * Entry: the wares at $1000. Exit: their number at $104A.
 */
void ShopCountWares(void)
{
    enum { LIST_BYTES = 0x20 };
    u8 wares = 0;

    while (rd8(shop_wares + wares) != 0) {
        wares++;
    }
    wr8(ware_count, wares);
    do {
        wr8(shop_wares + wares, 0);
        wares++;
    } while (wares < LIST_BYTES);
}

/*
 * @routine C2:DCDA ShopCountOwned
 * WHAT IT DOES: Finds how many of each ware are in the bag.
 * HOW: Looks for the ware in the bag's 256 places. When a place has it but the count there is 0, the search
 * goes on, though from there on it looks for empty places instead of the ware.
 * WAITS: no.
 * Entry: the wares at $1000, 0 after the last. Exit: the counts at $1020.
 */
void ShopCountOwned(void)
{
    u8 ware = 0;

    for (;;) {
        u8 wanted = rd8(shop_wares + ware), place = 0, owned = 0;

        if (wanted == 0) {
            return;
        }
        do {
            if (wanted == rd8(bag_items + place)) {
                owned = rd8(bag_counts + place);
                wanted = owned;
                if (owned != 0) {
                    break;
                }
            }
            place++;
        } while (place != 0);
        wr8(shop_wares_owned + ware, owned);
        ware++;
    }
}

/*
 * @routine C2:DD02 ShopBuyWrite
 * WHAT IT DOES: Writes the eight rows of the list of wares to buy that are shown.
 * HOW: One after the other, two lines apart.
 * WAITS: no.
 * Entry: the first row at $1041. Exit: nothing.
 */
void ShopBuyWrite(void)
{
    u16 place;

    wr16(tile_map_place, FIRST_ROW);
    wr16(menu_work_22, 0);
    do {
        ShopBuyWriteRow();
        inc16(menu_work_22);
        place = (u16)(rd16(tile_map_place) + ROW_LINES);
        wr16(tile_map_place, place);
    } while (place < BEHIND_LAST_ROW);
}

/*
 * @routine C2:DD20 ShopBuyWriteRow
 * WHAT IT DOES: Writes one row of the list of wares to buy.
 * HOW: Looks the ware and its price up and goes to the routine both lists use.
 * WAITS: no.
 * Entry: the row at $22, the place in the map at $61. Exit: nothing.
 */
void ShopBuyWriteRow(void)
{
    u8 row = rd8(buy_scroll), item;

    row = (u8)(row + rd8(menu_work_22));
    item = rd8(shop_wares + row);
    wr8(item_chosen, item);
    wr16(trade_sum, rd16(shop_prices_or_name_lines + 2 * item));
    ShopWriteWare();
}

/*
 * @routine C2:DD40 ShopBarSize
 * WHAT IT DOES: Sets the size of the bar beside a list of wares.
 * HOW: Eight rows are shown and the cursor's first place is 0; a division gives how far a row moves the
 * bar.
 * WAITS: no.
 * Entry: Y is the number of things in the list. Exit: nothing.
 */
void ShopBarSize(u8 y)
{
    wr8(menu_work, LIST_ROWS);
    wr8(LIST_FIRST_PLACE, 0);
    wr16(WRDIVL, 0x5400);
    MenuListSize(y);
}

/*
 * @routine C2:DD56 ShopWriteWare
 * WHAT IT DOES: Writes the name and the price of a ware, or blanks.
 * HOW: Blanks come from a text of them.
 * WAITS: no.
 * Entry: the item at $04C9, the price at $1044, the place in the map at $61. Exit: nothing.
 */
void ShopWriteWare(void)
{
    enum { FIVE_FIGURES = 0x7E42, BLANKS = 0x9B76, BLANKS_OF_A_ROW = VER(0x7E10, 0x7E0F) };
    u16 x = rd16(tile_map_place);
    u16 item = rd16(item_chosen) & 0x00FF;

    if (item == 0) {
        (void)MenuTextWrite(BLANKS_OF_A_ROW, x, BLANKS);
        return;
    }
    x = MenuItemNameWrite(LO(item), x);
#if JP
    x = (u16)(x + 2);
#endif
    (void)MenuNumberWrite(FIVE_FIGURES, x, PTR(trade_sum));
}

/*
 * @routine C2:DE98 ShopSellOpen
 * WHAT IT DOES: Opens the list of what can be sold.
 * HOW: The cursor comes back to where it was if the player wants cursors kept, else it goes to the top.
 * WAITS: only in what it calls.
 * Entry: nothing. Exit: nothing.
 */
void ShopSellOpen(void)
{
    wr16(scroll_bar_column, BAR_PLACE);
    (void)MenuCommandsRun(WINDOWS_SELL);
    if (rd8(setting_cursors_kept) == 0) {
        wr8(sell_cursor, 0);
        wr8(sell_scroll, 0);
    }
    wr8(menu_cursor, rd8(sell_cursor));
    ShopMakeSellList();
    wr8(help_text_part, 0xFF);
    ShopSellWrite();
    MenuStartScrollBar();
    (void)MenuQueueTransfer(SEND_TEXT);
}

/*
 * @routine C2:DECC ShopMakeSellList
 * WHAT IT DOES: Makes the list of the things in the bag that the shop buys.
 * HOW: Empty places, the numbers from $F2 on and things with a mark against selling are left out. The
 * cursor and the first row are moved back if the list has become shorter than they are.
 * WAITS: no.
 * Entry: nothing. Exit: the things at $5600, how many of each at $5700, the list's length at $1049.
 */
void ShopMakeSellList(void)
{
    enum { NO_ITEM_FROM = 0xF2, NOT_FOR_SALE = 0x04 };
    u8 place = 0, found = 0, last;

    wr16(sell_items, 0);
    move_up(sell_items + 2, sell_items, 6);
    wr8(LIST_LAST_PLACE, LIST_ROWS - 1);
    do {
        u8 item;

        wr8(sell_item_counts + found, rd8(bag_counts + place));
        item = rd8(bag_items + place);
        if (item != 0 && item < NO_ITEM_FROM) {
            wr8(sell_items + found, item);
            if (!(rd8(item_or_tech_flags + item) & NOT_FOR_SALE)) {
                found++;
            }
        }
        place++;
    } while (place != 0);
    wr8(sell_count, found);
    wr8(sell_items + found, 0);
    ShopBarSize(found);
    last = rd8(LIST_LAST_PLACE);
    if (last < rd8(menu_cursor)) {
        wr8(menu_cursor, last);
    }
    last = rd8(list_can_scroll);
    if (last < rd8(sell_scroll)) {
        wr8(sell_scroll, last);
    }
    last = rd8(sell_scroll);
    wr8(LIST_ROW, last);
    wr8(scroll_bar_position, last);
}

/*
 * @routine C2:DF31 ShopSellWrite
 * WHAT IT DOES: Writes the eight rows of the list of things to sell that are shown.
 * HOW: One after the other, two lines apart.
 * WAITS: no.
 * Entry: the first row at $1043. Exit: nothing.
 */
void ShopSellWrite(void)
{
    wr16(tile_map_place, FIRST_ROW);
    wr16(menu_work_22, 0);
    do {
        ShopSellWriteRow();
        wr16(tile_map_place, (u16)(rd16(tile_map_place) + ROW_LINES));
    } while (inc16(menu_work_22) < LIST_ROWS);
}

/*
 * @routine C2:DF51 ShopSellWriteRow
 * WHAT IT DOES: Writes one row of the list of things to sell.
 * HOW: The shop pays half of the item's own price, rounded up.
 * WAITS: no.
 * Entry: the row at $22, the place in the map at $61. Exit: nothing.
 */
void ShopSellWriteRow(void)
{
    u16 row = rd16(sell_scroll), item, price;
    bool odd;

    row = (u16)(row + rd16(menu_work_22)) & 0x00FF;
    item = rd16(sell_items + row) & 0x00FF;
    wr16(item_chosen, item);
    price = rd16(item_values + 2 * item);
    odd = (price & 1) != 0;
    wr16(trade_sum, add16(price >> 1, rd16(menu_zero), &odd));
    ShopWriteWare();
}
