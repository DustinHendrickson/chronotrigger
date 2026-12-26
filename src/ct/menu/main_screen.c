/* The first screen of the menu: its choices at the top, and the panel of each choice before it is opened. */
#include "ct.h"

enum {
    WORK_RAM = 0x7E, MENU_DATA = 0xFF,
    /* buttons, as the pad routine sums them up */
    CONFIRM = 0x80, CANCEL = 0x40,
    PLACES_SHOWN = 3,
    PANEL_TASKS = 0x74,         /* the slots of the tasks the panels may have started */
    SEND_BACKGROUND = VER(0xFBF8, 0xFCD7), SEND_LAYER_2 = VER(0xFBFF, 0xFCDE),
    SEND_LAYER_1 = VER(0xFBE3, 0xFCC2)
};

static void copy_colours(u16 to, u16 from, u16 bytes)
{
    move_up(AT(WORK_RAM, to), AT(MENU_DATA, from), bytes);
}

/* The rows of a list and of the scroll added up; a sum beyond the screen gives the first row. */
static void join_scroll(u32 row, u32 scroll)
{
    u8 sum = rd8(row);

    sum = (u8)(sum + rd8(scroll));
    if (sum >= PLACES_SHOWN) {
        sum = 0;
    }
    wr8(row, sum);
    wr8(scroll, 0);
}

/*
 * @routine C2:99CE MenuMainBegin
 * WHAT IT DOES: Step 0 of the first screen: draws it and has it come up out of the dark.
 * HOW: With nobody in the party the menu is left at once. Unless the player has set that the cursors are
 * remembered, they all go to their first place; else the character lists' rows are taken without their
 * scroll.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the next step is noted.
 */
void MenuMainBegin(void)
{
    wr8(list_scroll_first, 0);
    wr8(order_list_scroll, 0);
    if (rd8(members_count) == 0) {
        MenuLeave();
        return;
    }
    if (rd8(setting_cursors_kept) == 0) {
        wr8(main_choice, 0);
        wr8(member_cursor, 0);
        wr8(member_scroll, 0);
        wr8(tech_member_scroll, 0);
    }
    join_scroll(member_cursor, member_scroll);
    join_scroll(tech_member_cursor, tech_member_scroll);
    MenuDrawBackground();
    MenuShowPanel();
    inc8(menu_step);
    MenuStartFadeIn();
}

/* Another of the choices is under the cursor. */
static void show_other_panel(u8 choice)
{
    wr8(main_choice, choice);
    if (rd8(setting_cursors_kept) == 0) {
        wr8(bag_cursor, 0);
        wr8(bag_scroll, 0);
        wr8(member_cursor, 0);
        wr8(member_scroll, 0);
        wr8(tech_cursor, 0);
        wr8(tech_kind, 0);
        wr8(tech_member_cursor, 0);
        wr8(tech_member_scroll, 0);
    }
    wr8(list_scroll_first, 0);
    wr8(order_list_scroll, 0);
    (void)MenuTasksStop(PANEL_TASKS, 0);
    wr8(order_shown, 0);
    MenuShowPanel();
    (void)MenuCursorSound(0);
}

/*
 * @routine C2:9A1B MenuMainChoose
 * WHAT IT DOES: Step 1 of the first screen: the player goes along the choices, opens one, or leaves the menu.
 * HOW: Confirming goes to the screen numbered one above the choice. Cancelling leaves. When the cursor has
 * moved the panel of the new choice is drawn and, unless they are remembered, the cursors of all screens go
 * to their first place. While the cursor stays on the first choice the numbers of its panel are kept up to
 * date.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMainChoose(void)
{
    enum { WINDOWS_CHOSEN = VER(0xBD51, 0xBB75), BACKGROUND_COLOURS = 0x9DF0 };
    u8 buttons, choice;

    wr8(menu_cursor, rd8(main_choice));
    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (buttons & CONFIRM) {
        (void)MenuCommandsRun(WINDOWS_CHOSEN);
        choice = rd8(main_choice);
        wr8(menu_screen, (u8)(choice + 1));
        wr8(menu_step, 0);
        copy_colours(0x9580, BACKGROUND_COLOURS, 32);
        wr8(step_before, 0xFF);
        return;
    }
    if (buttons & CANCEL) {
        MenuLeave();
        return;
    }
    choice = rd8(menu_cursor);
    if (choice != rd8(main_choice)) {
        show_other_panel(choice);
    } else if ((u8)(choice - 1) & 0x80) {
        (void)MenuTimeWrite(0x3390, 0x0402);
        (void)MenuQueueTransfer(SEND_LAYER_1);
    }
}

/*
 * @routine C2:9A98 MenuBackToMain
 * WHAT IT DOES: Goes back from one of the screens to the first one.
 * HOW: Notes screen 0 with step 1, stops the tasks of the screen that is left, and has it put its things
 * away.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuBackToMain(void)
{
    wr8(menu_screen, 0);
    wr8(menu_step, 1);
    (void)MenuTasksStop(PANEL_TASKS, 0);
    (void)MenuCursorSound(MenuReturnToPanel().a);
}

/* One row of a box sixteen tiles wide: its left tile, fourteen of the middle one, its right tile. */
static void box_row(u32 left, u32 middle, u32 right, u16 left_tile, u16 middle_tile, u16 right_tile)
{
    wr16(left, left_tile);
    wr16(middle, middle_tile);
    move_up(middle + 2, middle, 0x1A);
    wr16(right, right_tile);
}

/*
 * @routine C2:9AAD MenuDrawBackground
 * WHAT IT DOES: Draws the box for a character's window in work RAM and the pattern behind everything.
 * HOW: The box is six rows high: the row below the upper edge is copied over the next ones, three rows in
 * all, and then comes the lower edge. The pattern is four tiles repeated over all of the second layer, which
 * is sent.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuDrawBackground(void)
{
    box_row(box_top_left, box_top, box_top_right, 0x3FA4, 0x3FA5, 0x3FA6);
    box_row(box_left, box_middle, box_right, 0x3FA7, 0x3FAC, 0x3FA8);
    box_row(box_bottom_left, box_bottom, box_bottom_right, 0x3FA9, 0x3FAA, 0x3FAB);
    move_up(box_left + 0x40, box_left, 0x00C0);

    wr16(layer_2_map, 0x1FA0);
    wr16(layer_2_map + 2, 0x1FA1);
    wr16(layer_2_map + 64, 0x1FA2);
    wr16(layer_2_map + 66, 0x1FA3);
    move_up(layer_2_map + 4, layer_2_map, 0x003C);
    move_up(layer_2_map + 64 + 4, layer_2_map + 64, 0x003C);
    move_up(layer_2_map + 0x80, layer_2_map, 0x0780);
    (void)MenuQueueTransfer(SEND_BACKGROUND);
}

/*
 * @routine C2:9B54 MenuShowPanel
 * WHAT IT DOES: Draws the panel of the choice under the cursor.
 * HOW: Each of the six choices has a routine for it: equipment, items, techniques, settings, order, saving.
 * Then the row of choices itself is drawn.
 * WAITS: some of the panels do, for a frame or more.
 * Entry: nothing. Exit: nothing.
 */
void MenuShowPanel(void)
{
    MenuShowPanelTable((u8)(rd8(main_choice) << 1));
    MenuDrawChoices();
}

/*
 * @routine C2:9B71 MenuReturnToPanel
 * WHAT IT DOES: Makes a panel out of a screen that is left.
 * HOW: Again each choice has a routine of its own for it. Then the row of choices is drawn and the second
 * layer sent.
 * WAITS: some of the screens do, for a frame or more.
 * Entry: nothing. Exit: the sending's answer, and the carry the screen's routine left. Nobody looks at them.
 */
struct r_a16_c MenuReturnToPanel(void)
{
    u8 choice = rd8(main_choice);
    bool carry = MenuReturnToPanelTable((u8)(choice << 1), choice >> 7);

    MenuDrawChoices();
    return (struct r_a16_c){ MenuQueueTransfer(SEND_LAYER_2).a, carry };
}

/*
 * @routine C2:9B8F MenuDrawChoices
 * WHAT IT DOES: Draws the row of choices at the top with their pictures.
 * HOW: The window comes from a list, the shading of the row by line transfer. The pictures' colours are the
 * dull ones for all and the bright ones of the choice under the cursor.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuDrawChoices(void)
{
    enum {
        WINDOWS_CHOICES = VER(0xBD2E, 0xBB52),
        DULL = VER(0xCC14, 0xCAAE), BRIGHT = VER(0xCC24, 0xCABE)
    };
    u16 choice;

    (void)MenuCommandsRun(WINDOWS_CHOICES);
    set8(line_table_marks, 0x83);
    wr8(menu_cursor, rd8(main_choice));
    inc8(palettes_changed);
    wr16(line_table_source, 0x9750);
    wr16(line_table_target, 0x9080);
    wr16(line_table_bytes, 0x001E);
    copy_colours(0x9580, DULL, 16);
    choice = rd16(main_choice) & 0x00FF;
    copy_colours(0x9590, (u16)((choice << 4) + BRIGHT), 16);
    MenuPlaceChoices();
}

/*
 * @routine C2:9BDE MenuPlaceChoices
 * WHAT IT DOES: Puts the pictures of the six choices on the screen, and the mark around the chosen one.
 * HOW: The six sprites come from the ROM; the chosen one gets the bright colours. Two more sprites, a picture
 * and the same upside down, stand below and above it. Six bytes of line windows go along.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPlaceChoices(void)
{
    enum { WINDOW_BYTES = 0x9E0A };
    bool carry;
    u8 choice, at, tile;
    u16 place;

    move_up(sprite_table, AT(MENU_DATA, PTR(choice_picture_tiles) - 2), 24);
    choice = rd8(main_choice);
    at = (u8)(choice << 2);
    carry = choice >> 6 & 1;
    tile = add8(rd8(choice_picture_tiles + at), 0x20, &carry);
    wr8(sprite_table + 2 + at, tile);
    place = add16(rd16(sprite_table + at), 0x1001, &carry);
    wr16(sprite_table + 24, place);
    wr16(sprite_table + 28, (u16)(place - 0x2000));
    wr16(sprite_table + 26, 0x3E22);
    wr16(sprite_table + 30, 0xBE22);
    copy_colours(0x967A, WINDOW_BYTES, 6);
}
