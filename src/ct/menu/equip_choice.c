/* The equipment screen, second half: the four places, the list of what can be worn there, and what
   it would change. */
#include "ct.h"

enum {
    WORK_RAM = 0x7E,
    SEND_LAYER_1 = VER(0xFBE3, 0xFCC2), SEND_LAYER_2 = VER(0xFBFF, 0xFCDE),
    SEND_LIST = VER(0xFC1B, 0xFCFA), SEND_COLUMNS = VER(0xFC45, 0xFD24),
    COLUMN_BYTES = 0x18,
    MAP_LINES = 0x80,                       /* two rows of the tile map, the height of a line of text */
    /* how a value would change: the look of its number */
    SAME = 0x00, BETTER = 0x08, WORSE = 0x1C
};

/*
 * @routine C2:A321 MenuEquipOpenPlaces
 * WHAT IT DOES: Opens the part of the equipment screen with the four places of one character.
 * HOW: His window is drawn at the first place, the columns under it are levelled, and the cursor goes to the
 * weapon.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipOpenPlaces(void)
{
    enum { WINDOWS_PLACES = VER(0xBE6D, 0xBC91) };
    u16 row;

    (void)MenuCommandsRun(WINDOWS_PLACES);
    row = rd16(member_cursor);
    row = (u16)(row + rd16(member_scroll)) & 0x00FF;
    wr16(member_row, row);
    (void)MenuCopyChosenMember_a16x16(row);
    wr16(tile_map_place, 0x2E00);
    MenuDrawMemberWindow();
    wr16(column_shifts_across, 0x40FF);
    move_up(column_shifts_across + 2, column_shifts_across, COLUMN_BYTES - 2);
    wr16(line_table_source, 0x969A);
    wr16(line_table_target, 0x9300);
    wr16(line_table_bytes, 0x0025);
    wr8(menu_cursor, 0);
    MenuEquipPlaceName();
    inc8(palettes_changed);
    dec8(scroll_bar_off);
    (void)MenuQueueTransfer(SEND_LAYER_1);
    (void)MenuQueueTransfer(SEND_LAYER_2);
    (void)MenuQueueTransfer(SEND_COLUMNS);
    wr8(line_table_marks, 0xC5);
}

/*
 * @routine C2:A38B MenuEquipPlaceName
 * WHAT IT DOES: Writes the name of the place the cursor is at.
 * HOW: The place is noted at $77. The names stand one behind the other, ten letters each, eight in the
 * Japanese version. The finished line is copied into the other half of the layer's map as well.
 * WAITS: no.
 * Entry: the cursor at $54. Exit: nothing.
 */
void MenuEquipPlaceName(void)
{
    enum { NAMES = VER(0xA3BA, 0xA387), LETTERS_FROM_PROGRAM = 0xC20A };
    u16 place = rd8(menu_cursor);
    u16 name;

    wr8(equipment_place, LO(place));
#if JP
    name = (u16)(place * 8);
#else
    wr16(menu_work, (u16)(place * 2));
    name = (u16)(place * 8);
    name = (u16)(name + rd16(menu_work));
#endif
    wr16(text_tile, 0);
    (void)MenuTextWrite(LETTERS_FROM_PROGRAM, 0x3086, (u16)(name + NAMES));
    move_up(AT(WORK_RAM, 0x3840), AT(WORK_RAM, 0x3040), 0x0080);
}

/*
 * @routine C2:A3E2 MenuEquipMarkPlace
 * WHAT IT DOES: Shows the place the cursor is at bright and the other three dull.
 * HOW: Hands over where the four lines begin on this screen.
 * WAITS: no.
 * Entry: the place at $77. Exit: nothing.
 */
void MenuEquipMarkPlace(void)
{
    MenuMarkPlace(VER(0x3062, 0x3068));
}

/*
 * @routine C2:A3ED MenuMarkPlace
 * WHAT IT DOES: Gives the four lines of equipment their palettes, the one at $77 its own.
 * HOW: One line after the other, two rows of the tile map apart.
 * WAITS: no.
 * Entry: where the first line lies in the tile map. Exit: nothing.
 */
void MenuMarkPlace(u16 at)
{
    enum { DULL = VER(0x1C0B, 0x1C09), BRIGHT = VER(0x000B, 0x0009), PLACES = 4 };

    wr16(tile_map_place, at);
    wr16(menu_work, rd16(equipment_place) & 0x00FF);
    wr16(menu_work + 2, 0);
    do {
        u16 chosen = rd16(menu_work);

        MenuTextLineAttributes(chosen == rd16(menu_work + 2) ? BRIGHT : DULL);
        inc16(menu_work + 2);
        wr16(tile_map_place, (u16)(rd16(tile_map_place) + MAP_LINES));
    } while (rd16(menu_work + 2) < PLACES);
}

/*
 * @routine C2:A41A MenuEquipOpenList
 * WHAT IT DOES: Opens the list of things to wear and puts the cursor on the first.
 * HOW: The window opens, then the list is made and drawn. The help text at the bottom should be that of the
 * first thing; the index is left over from the lines before, so it is made for the thing 37 places further
 * on. The next step of the screen puts it right.
 * WAITS: for the frames in which the window opens.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipOpenList(void)
{
    enum { WINDOWS_LIST = VER(0xBEEC, 0xBD10), LINES = 0x25 };
    u16 a;

    MenuEquipListIn();
    (void)MenuCommandsRun(WINDOWS_LIST);
    (void)MenuQueueTransfer(SEND_LAYER_2);
    wr16(scroll_bar_column, 0x4268);
    a = MenuEquipMakeList();
    wr16(line_table_source, 0x969A);
    wr16(line_table_target, 0x9300);
    wr16(line_table_bytes, LINES);
    (void)MenuHelpShow(W(HI(a), rd8(screen_work + LINES)));
#if !JP
    inc8(menu_tasks + 17);
#endif
    wr8(line_table_marks, 0xDF);
    wr8(menu_cursor, 4);
    (void)MenuCursorSound(0);
}

/*
 * @routine C2:A45D MenuEquipPreviewList
 * WHAT IT DOES: Shows the list of things to wear beside the four places while the cursor is still on those.
 * HOW: Sets where the scroll bar stands and makes the list.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipPreviewList(void)
{
    wr16(scroll_bar_column, 0x6268);
    (void)MenuEquipMakeList();
}

/*
 * @routine C2:A463 MenuEquipMakeList
 * WHAT IT DOES: Makes and draws the list of what can be worn in the chosen place, from its beginning.
 * HOW: Where the place lies in a character's record is kept at $0D26. Eight rows are shown, the cursor's rows
 * begin at 4; the scroll bar has four steps for each row.
 * WAITS: no.
 * Entry: the place at $77. Exit: only the high byte counts, and only for calls it is handed on to.
 */
u16 MenuEquipMakeList(void)
{
    enum { BAR_LINES = 0x1500, FIRST_ROW = 4, ROWS = 8 };
    u8 place;

    MenuListEquipment();
    wr16(WRDIVL, BAR_LINES);
    (void)MenuQueueTransfer(SEND_LIST);
    wr8(wearable_scroll, 0);
    wr8(place_in_record_high, 0);
    place = rd8(equipment_place);
    wr8(place_in_record_or_bag, rd8(equipment_record_places + place));
    wr8(VER(list_first_cursor, list_first_cursor_jp), FIRST_ROW);
    wr8(menu_work, ROWS);
    MenuListSize(rd8(wearable_count));
    wr8(scroll_bar_end, MenuTimesFour(rd8(scroll_bar_end)));
    wr8(scroll_bar_position, 0);
    MenuStartScrollBar();
    return MenuEquipDrawList();
}

/*
 * @routine C2:A569 MenuEquipDrawList
 * WHAT IT DOES: Draws the eight rows of the list that are on the screen.
 * HOW: From the first row shown. After the end of the list the rows stay empty. The Japanese version has the
 * counts too.
 * WAITS: no.
 * Entry: nothing. Exit: only the high byte counts, and only for calls it is handed on to.
 */
u16 MenuEquipDrawList(void)
{
    enum { ROWS = 8 };
    u16 at = 0x4FC6;
    u16 place;

    wr16(menu_work_22, ROWS);
    place = rd16(wearable_scroll) & 0x00FF;
    do {
        u8 item;

#if JP
        wr8(item_count_shown, rd8(wearable_counts + place));
#endif
        item = rd8(screen_work + place);
        wr8(item_chosen, item);
        if (item != 0) {
            place++;
        }
        MenuEquipDrawRow(at);
        at += MAP_LINES;
    } while (dec16(menu_work_22) != 0);
    return at;
}

/*
 * @routine C2:A59A MenuEquipDrawRow
 * WHAT IT DOES: Writes one row of the list.
 * HOW: The item's name without its first letter, the picture of its kind; the Japanese version writes the
 * count behind it. For no item blanks are written.
 * WAITS: no.
 * Entry: where in the tile map; the item at $04C9, the count at $04CA. Exit: nothing.
 */
void MenuEquipDrawRow(u16 at)
{
    enum { BLANKS = 0x9B76, TEN_LETTERS = 0x7E0A };
    u16 item;

    wr16(text_tile, 0x2000);
    item = rd16(item_chosen) & 0x00FF;
    if (item != 0) {
        struct r_a16_y16 name = MenuItemNameFind(LO(item));
        u16 after = MenuTextWrite((u16)(name.a - 1), at, (u16)(name.y + 1)).x;

#if JP
        (void)MenuNumberWrite(0x7E11, after, PTR(item_count_shown));
#endif
        (void)after;
    } else {
        (void)MenuTextWrite(TEN_LETTERS, at, BLANKS);
    }
    wr16(text_tile, 0);
}

/*
 * @routine C2:A5C3 MenuEquipTryItem
 * WHAT IT DOES: Shows what the thing under the cursor would change, and what it is.
 * HOW: The thing is put on in the copy of the character's record.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipTryItem(void)
{
    u8 row = (u8)(rd8(wearable_scroll) - 4);
    u8 item;
    u16 place;

    row = (u8)(row + rd8(menu_cursor));
    item = rd8(screen_work + row);
    wr8(item_chosen, item);
    place = rd16(place_in_record_or_bag);
    wr8(member_copy + place, item);
    MenuEquipCompare();
    (void)MenuHelpShow(rd8(item_chosen));
}

/*
 * @routine C2:A5E7 MenuEquipCompare
 * WHAT IT DOES: Works out the values with the thing that is tried on and draws them, better ones and worse
 * ones each in a colour of their own.
 * HOW: Nine values of one byte are compared with those in the record, then the most hit points; for each the
 * look of the number is noted. As when a thing is really put on, accessory $A8 doubles one ability.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipCompare(void)
{
    enum { WINDOWS_VALUES = VER(0xBEE2, 0xBD06), VALUES = 9, DOUBLES_ONE = 0xA8 };
    u8 out, i, look;
    u16 most, before;

    MenuWorkOutValues();
    if (rd8(member_copy + 42) == DOUBLES_ONE) {
        wr8(new_abilities + 5, (u8)(rd8(new_abilities + 5) << 1));
    }
    out = rd8(menu_zero);
    i = out;
    do {
        u8 value = rd8(equip_compared_values + i);
        u8 now, old;

        wr8(menu_work, rd8(member_copy + value));
        now = rd8(new_values_base + value);
        old = rd8(menu_work);
        look = now == old ? SAME : now > old ? BETTER : WORSE;
        wr8(text_values + out, look);
        out++;
        i++;
    } while (i < VALUES);
    most = rd16(new_most_hit_points);
    before = rd16(member_copy + 63);
    look = most == before ? SAME : most > before ? BETTER : WORSE;
    wr8(hit_points_look, look);
    (void)MenuCommandsRun(WINDOWS_VALUES);
    (void)MenuQueueTransfer(SEND_LAYER_1);
}

/*
 * @routine C2:A6F0 MenuDrawWorn
 * WHAT IT DOES: Writes the names of the four things the character wears.
 * HOW: They are first put in the order of the screen: weapon, helmet, armour, accessory. The reads and writes
 * are of words, so each one's second byte is written over by the next.
 * WAITS: no.
 * Entry: where the first name goes in the tile map. Exit: only the high byte counts, and only for calls it is
 * handed on to.
 */
u16 MenuDrawWorn(u16 at)
{
    enum { PLACES = 4 };
    u16 i;

    wr16(menu_work_block, rd16(member_copy + 41));
    wr16(menu_work_block + 1, rd16(member_copy + 39));
    wr16(menu_work_block + 3, rd16(member_copy + 42));
    i = rd16(menu_zero);
    do {
        u16 item = rd16(menu_work_block + i);

        i++;
        (void)MenuItemNameWrite(LO(item), at);
        at += MAP_LINES;
    } while (i < PLACES);
    return at;
}
