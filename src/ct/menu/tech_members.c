/* The tech screen's left side: the party members with their magic points, scrolling through them, and
   the panels that show who takes part in a tech. */
#include "ct.h"

/* The records of what goes to video memory (bank C2) and the window lists (bank FF). */
enum {
    SEND_TEXT = VER(0xFBE3, 0xFCC2),
    SEND_TEXT_LOWER = VER(0xFBEA, 0xFCC9),
    SEND_BOTTOM_LINE = VER(0xFC3E, 0xFD1D),
    WINDOWS_MEMBER_PANEL = VER(0xC01F, 0xBE43),
    WINDOWS_EMPTY_PANEL = VER(0xC030, 0xBE54)
};
enum { PAD_DOWN = 0x04, PANELS = 3, PANEL_ROWS = 0x0180, LINE = 0x40 };
/* The colours of what runs low; the mark of an empty place. */
enum { LOW_COLOURS = 0x04, NO_MEMBER = 0x80 };

/* The cursor's place on a list's first row: at another address in each version. */
#define LIST_FIRST_PLACE VER(list_first_cursor, list_first_cursor_jp)

/*
 * @routine C2:B568 MenuTechScrollMembers
 * WHAT IT DOES: Scrolls the tech screen's party members by one when the cursor leaves the three that are
 * shown.
 * HOW: Up: the first shown goes back by one, unless it is the first of all. Down: on by one, as long as
 * three more are left. Then sets what the moving needs: the row the new member's panel comes in, where the
 * old ones are copied from, the step in pixels and the tiles of the bottom line.
 * WAITS: for the frames of the scrolling.
 * Entry: the direction pressed at $5A. Exit: nothing.
 */
void MenuTechScrollMembers(void)
{
    u16 tiles;

    if (!(rd8(pressed_directions) & PAD_DOWN)) {
        u8 first = (u8)(rd8(tech_member_scroll) - 1);

        if (first & 0x80) {
            return;
        }
        wr8(tech_member_scroll, first);
        wr16(menu_work_22, 3);
        wr16(menu_work_26, VER(0x2605, 0x2606));
        wr16(tile_map_place, VER(0x364A, 0x364C));
        wr16(slide_step, 0xFFFC);
        tiles = 0x211F;
    } else {
        u8 last = (u8)(rd8(tech_member_scroll) + 3);

        if (last >= rd8(members_shown_count)) {
            return;
        }
        inc8(tech_member_scroll);
        wr16(menu_work_22, 4);
        wr16(menu_work_26, VER(0x2005, 0x2006));
        wr16(tile_map_place, VER(0x3ACA, 0x3ACC));
        wr16(slide_step, 0x0004);
        tiles = 0x20EF;
    }
    wr16(glide_second_shift, tiles);
    MenuTechMembersMove(tiles);
}

/*
 * @routine C2:B5C8 MenuTechMembersMove
 * WHAT IT DOES: The movement when the tech screen's members scroll: the new one's panel slides in, four
 * pixels a frame for twelve frames.
 * HOW: The new member's panel is drawn outside the visible part and the map's panels are copied together.
 * Each frame moves the portraits and the text, the list's bar goes on by one, and the bottom line's tiles
 * change so that the edge moves with it. At the end the panels are copied to their places and the figures
 * of the three shown are started again.
 * WAITS: one frame between the steps.
 * Entry: A's high byte is only handed on; the step at $0D22, the tiles at $24, the panels at $26 and $61.
 * Exit: nothing.
 */
void MenuTechMembersMove(u16 a)
{
    u8 position;

    wr8(line_table_marks, 0x6B);
    position = rd8(tech_member_cursor);
    position = (u8)(position + rd8(tech_member_scroll));
    wr8(member_row, position);
    (void)MenuCopyChosenMember_x16(W(HI(a), position));
    (void)MenuTechPlaceFigure(LO(rd16(member_copy)));
    wr16(menu_work_block, 0);
    MenuTechDrawMember();
    wr16(tile_map_place, PTR(layer_1_map));
    wr16(window_command, VER(0x0205, 0x0206));
    wr16(window_command + 2, rd16(menu_work_26));
    wr16(window_command + 4, VER(0x120A, 0x1209));
    MenuCommandCopy();
    (void)MenuQueueTransfer(SEND_TEXT_LOWER);
    wr16(slide_distance, 0);
    wr16(slide_frames, 12);
    for (;;) {
        u16 from, cell;
        bool carry;

        from = rd16(figures_offset_y);
        wr16(figures_offset_y, (u16)(from - rd16(slide_step)));
        from = rd16(slide_distance);
        wr16(slide_distance, (u16)(from + rd16(slide_step)));
        from = rd16(glide_second_shift);
        carry = false;
        wr16(glide_second_shift, add16(from, rd16(slide_step), &carry));
        if (!carry) {
            inc16(scroll_bar_position);
            inc16(scroll_bar_position);
        }
        dec16(scroll_bar_position);
        cell = rd16(menu_zero);
        do {
            u16 tile = rd16(glide_second_shift);

            wr16(column_shifts_down + 2 + cell, tile);
            wr16(column_shifts_rest + 2 + cell, tile);
            cell = (u16)(cell + 2);
        } while (cell < 0x18);
        (void)MenuQueueTransfer(SEND_BOTTOM_LINE);
        if (dec16(slide_frames) == 0) {
            break;
        }
        MenuTaskPause_a16x16();
    }
    wr16(window_command, rd16(menu_work_26) ^ 0x0600);
    MenuCommandCopy();
    wr16(column_shifts_down + 2, 0x21FF);
    move_up(column_shifts_down + 2 + 2, column_shifts_down + 2, 0x16);
    move_up(column_shifts_rest + 2, column_shifts_down + 2, 0x18);
    (void)MenuQueueTransfer(SEND_BOTTOM_LINE);
    wr16(figures_offset_y, 0);
    a = MenuCharactersHide();
    wr8(menu_work_22, 2);
    position = (u8)(2 + rd8(tech_member_scroll));
    wr8(member_row, position);
    a = W(HI(a), position);
    do {
        (void)MenuCopyChosenMember_x16(a);
        a = MenuTechPlaceFigure(rd8(member_copy));
        dec8(member_row);
    } while (!(dec8(menu_work_22) & 0x80));
    wr8(line_table_marks, 0x6D);
    dec8(repeat_afresh);
}

/*
 * @routine C2:BA2F MenuTechDrawMember
 * WHAT IT DOES: Draws the panel of the member being looked at: name, vitals and magic points.
 * HOW: The hit points get the colour of low ones where that is due; the magic points change theirs too when
 * there are fewer than the tech costs. The panel itself is a window list.
 * WAITS: no.
 * Entry: the member's record in the work copy, the cost at $9890, the place at $61. Exit: nothing.
 */
void MenuTechDrawMember(void)
{
    u8 points;

    MenuNameAndColour();
    wr8(hit_points_palette + 1, 0);
    points = rd8(member_copy + 7);
    if (points < rd8(menu_work_block)) {
        wr8(hit_points_palette + 1, LOW_COLOURS);
    }
    wr8(letter_attributes, 0);
    (void)MenuCommandsRun(WINDOWS_MEMBER_PANEL);
}

/*
 * @routine C2:BA4F MenuTechDrawMembers
 * WHAT IT DOES: Draws the up to three panels of party members on the tech screen and sets up the bar beside
 * them.
 * HOW: Starts at the first one shown. Panels without a member get dashes; how many of these are drawn is
 * the number of members shown, not of those missing: one member leaves the last panel as it was, and two
 * write one panel below the third. The bar's sizes come from the hardware's divider and multiplier.
 * WAITS: no.
 * Entry: the first member shown at $041A, the number of members at $85. Exit: nothing.
 */
void MenuTechDrawMembers(void)
{
    u8 shown;
    u16 a;

    (void)MenuCharactersHide();
    wr8(casting_figure_hidden, 0xFF);
    shown = PANELS;
    if (shown >= rd8(members_shown_count)) {
        shown = rd8(members_shown_count);
    }
    wr8(glide_second_shift, shown);
    wr8(glide_second_shift + 1, 0);
    wr8(member_row, rd8(tech_member_scroll));
    wr16(menu_work_22, 0);
    wr16(text_tile, 0);
    a = VER(0x2ECA, 0x2ECC);
    wr16(tile_map_place, a);
    do {
        a = MenuCopyChosenMember_a16x16(a);
        if ((a | rd16(menu_zero)) != 0) {
            break;
        }
        (void)MenuTechPlaceFigure(LO(rd16(member_copy)));
        wr16(menu_work_block, 0);
        MenuTechDrawMember();
        wr16(tile_map_place, (u16)(rd16(tile_map_place) + PANEL_ROWS));
        inc16(member_row);
        inc16(menu_work_22);
        a = rd16(menu_work_22);
    } while (a < rd16(glide_second_shift));
    if (rd16(glide_second_shift) != PANELS) {
        do {
            (void)MenuCommandsRun(WINDOWS_EMPTY_PANEL);
            wr16(tile_map_place, (u16)(rd16(tile_map_place) + PANEL_ROWS));
        } while (dec16(glide_second_shift) != 0);
    }
    wr16(WRDIVL, 0x09AA);
    wr8(menu_work, PANELS);
    wr8(LIST_FIRST_PLACE, 0x0B);
    MenuListSize(LO(rd16(members_shown_count)));
    wr8(WRMPYA, 12);
    wr8(WRMPYB, rd8(tech_member_scroll));
    wr16(scroll_bar_column, 0x1278);
    wr8(scroll_bar_position, rd8(RDMPYL));
    wr8(WRMPYB, rd8(scroll_bar_end));
    wr8(scroll_bar_end, rd8(RDMPYL));
}

/*
 * @routine C2:BAFC MenuTechPlaceFigure
 * WHAT IT DOES: Puts a member's little figure beside a panel of the tech screen.
 * HOW: The figure's slot is the one of the character; the row's height comes from a table.
 * WAITS: no.
 * Entry: A is the character; the row at $22. Exit: only the high byte of A means anything: that of the
 * slot.
 */
u16 MenuTechPlaceFigure(u8 a)
{
    struct r_a16_y16 slot = MenuFigureSlot(a);
    u8 height;

    wr8(figure_slot_character + slot.y, a);
    wr8(figure_hidden + slot.y, 0);
    wr8(figure_place + 1 + slot.y, VER(0x1C, 0x24));
    height = rd8(tech_figure_lines + rd16(menu_work_22));
    wr8(figure_place + slot.y, height);
    return W(HI(slot.a), height);
}

/*
 * @routine C2:BB1F MenuTechShowPartners
 * WHAT IT DOES: On the tech screen's list: shows what the tech under the cursor costs its user, and the
 * others who take part in it.
 * HOW: Finds who takes part, draws the cost, in the colours of what runs low if the magic points do not
 * reach, and goes on with the panels from the second on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTechShowPartners(void)
{
    u8 points;

    MenuTechFindPartners();
    wr8(tech_partner_techs, MenuTechCost_x16());
    wr8(letter_attributes, 0);
    points = rd8(member_copy + 7);
    if (points < rd8(menu_work_block)) {
        wr8(letter_attributes, LOW_COLOURS);
    }
    (void)MenuNumberWrite(0x7E19, 0x2F9A, PTR(menu_work_block));
    wr16(member_row, 1);
    MenuTechPartnerPanels(VER(0x304A, 0x304C));
}

/*
 * @routine C2:BB50 MenuTechListBar
 * WHAT IT DOES: When a member is chosen on the tech screen: sets up the bar beside the list of techs and
 * shows who takes part in the one under the cursor.
 * HOW: Eight techs are shown at a time; the bar works in quarters of a row. Then all three panels.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTechListBar(void)
{
    wr8(WRDIVL, 0x00);
    wr8(WRDIVH, 0x15);
    wr8(scroll_bar_position, MenuTimesFour(rd8(tech_list_scroll)));
    wr8(LIST_FIRST_PLACE, 0);
    wr8(menu_work, 8);
    MenuListSize(LO(rd16(techs_listed)));
    wr8(scroll_bar_end, MenuTimesFour(rd8(scroll_bar_end)));
    wr16(scroll_bar_column, 0x32E8);
    MenuTechFindPartners();
    wr16(member_row, 0);
    MenuTechPartnerPanels(VER(0x2ECA, 0x2ECC));
}

/*
 * @routine C2:BB8C MenuTechPartnerPanels
 * WHAT IT DOES: Draws the panels of those who take part in a tech.
 * HOW: The three character numbers start at $16; dashes where there is none. For each one the tech's number
 * is kept at $0F6F and the cost drawn with the member's vitals.
 * WAITS: no.
 * Entry: X is where the first panel goes; the first one's number at $71. Exit: nothing.
 */
void MenuTechPartnerPanels(u16 x)
{
    wr16(tile_map_place, x);
    wr16(tech_partners, rd16(menu_work_pointer + 1));
    wr16(text_tile, 0);
    do {
        u16 panel = rd16(member_row);
        u8 member;

        wr16(menu_work_22, panel);
        member = rd8(DP(menu_work_pointer, panel));
        if (member & NO_MEMBER) {
            (void)MenuCommandsRun(WINDOWS_EMPTY_PANEL);
        } else {
            u8 tech;

            MenuCopyMember(member);
            (void)MenuTechPlaceFigure(rd8(member_copy));
            tech = MenuTechCost_x16();
            wr8(tech_partner_techs + rd16(member_row), tech);
            MenuTechDrawMember();
        }
        wr16(tile_map_place, (u16)(rd16(tile_map_place) + PANEL_ROWS));
        inc16(member_row);
    } while (rd16(member_row) < PANELS);
    (void)MenuQueueTransfer(SEND_TEXT);
}

/*
 * @routine C2:BBD6 MenuTechFindPartners
 * WHAT IT DOES: Finds which characters take part in the tech under the cursor.
 * HOW: The tech's group has a byte with a bit for each character. The bit of the member who is looked at is
 * taken out, that one is first, and the others follow in the order of their numbers.
 * WAITS: no.
 * Entry: the cursor's row at $0F48, the first row shown at $0F4A. Exit: the numbers at $16 to $18, $FF
 * where there is none; the tech at $0F4C.
 */
void MenuTechFindPartners(void)
{
    u8 row, position, user, next = 0;
    u32 bits;

    wr16(menu_work_pointer + 1, 0xFFFF);
    (void)MenuCharactersHide();
    row = rd8(tech_first_cursor);
    row = (u8)(row + rd8(tech_list_scroll));
    wr8(tech_chosen, rd8(screen_work + row));
    bits = tech_group_members + rd8(tech_list_groups + row);
    wr8(menu_work, rd8(bits));
    position = rd8(tech_member_cursor);
    position = (u8)(position + rd8(tech_member_scroll));
    user = rd8(member_list + position);
    wr8(menu_work_pointer, user);
    clear8(menu_work, rd8(bit_masks_high_first + user));
    wr8(menu_work + 1, 0);
    do {
        u8 left = rd8(menu_work);

        wr8(menu_work, (u8)(left << 1));
        if (left & 0x80) {
            wr8(DP(menu_work_pointer + 1, next), rd8(menu_work + 1));
            next++;
        }
        inc8(menu_work + 1);
    } while (rd8(menu_work) != 0);
}
