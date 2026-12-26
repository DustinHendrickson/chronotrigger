/* Drawing the equipment screen: its panel, the characters' windows, and the values of the one shown. */
#include "ct.h"

enum {
    WORK_RAM = 0x7E, MENU_DATA = 0xFF,
    SHOWN = 3,                          /* characters on the screen at a time */
    SEND_LAYER_1 = VER(0xFBE3, 0xFCC2), SEND_LAYER_2 = VER(0xFBFF, 0xFCDE),
    VALUES_PLACE = VER(0x30A2, 0x30A8), /* where the values are written in the tile map */
    COLUMN_BYTES = 0x18,
    NO_SHIFT = 0x61FF                   /* a column that is left where it is */
};

static void copy_colours(u16 to, u16 from, u16 bytes)
{
    move_up(AT(WORK_RAM, to), AT(MENU_DATA, from), bytes);
}

/* Let all columns stand where they are again. */
static void level_columns(void)
{
    wr16(column_shifts_down, NO_SHIFT);
    move_up(column_shifts_down + 2, column_shifts_down, COLUMN_BYTES - 2);
}

/*
 * @routine C2:A051 MenuEquipShowPanel
 * WHAT IT DOES: Draws the equipment's panel: up to three characters and the values of the one under the
 * cursor.
 * HOW: How far the list can scroll is worked out, and row and scroll are cut to what there is. The windows,
 * the characters, the shading and the values follow in turn, and at last a palette with everything at half
 * brightness for the characters who are not chosen.
 * WAITS: two frames.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipShowPanel(void)
{
    enum {
        WINDOWS_PANEL = VER(0xBD74, 0xBB98), SEND_BOTTOM = VER(0xFC3E, 0xFD1D),
        COLOURS = VER(0xCBAC, 0xCA46)
    };
    u8 most, row;

    inc8(menu_tasks + 25);
    wr8(member_last_scroll, 0);
    most = (u8)(rd8(members_shown_count) - SHOWN);
    if (!(most & 0x80)) {
        wr8(member_last_scroll, most);
    }
    most = rd8(member_last_scroll);
    if (most < rd8(member_scroll)) {
        wr8(member_scroll, most);
    }
    row = rd8(member_cursor);
    if (row >= rd8(party_count)) {
        row = (u8)(rd8(party_count) - 1);
    }
    wr8(menu_cursor, row);
    wr8(member_cursor, row);
    (void)MenuCommandsRun(WINDOWS_PANEL);
    level_columns();
    /* What the block move has left in the accumulator. */
    wr16(column_shifts_rest, 0xFFFF);
    move_up(column_shifts_rest + 2, column_shifts_rest, COLUMN_BYTES - 2);
    (void)MenuQueueTransfer(SEND_BOTTOM);
    MenuTaskPause_a16x16();

    (void)MenuTimeWrite(0x3390, 0x0402);
    MenuDrawMembers();
    (void)MenuTaskPause_x16();
    MenuBuildWindowShading();
    MenuShowMemberValues();
    wr8(line_table_marks, 0x64);
    inc8(palettes_changed);
    copy_colours(0x94C8, COLOURS, 8);
    MenuMarkMember();
    MenuHalveColours(0x9500);
}

/*
 * @routine C2:A0E7 MenuHalveColours
 * WHAT IT DOES: Makes a copy of the first 24 colours at half brightness.
 * HOW: Each colour is shifted right by one and the bits that would run into the next part are cut off.
 * WAITS: no.
 * Entry: where the copy goes in work RAM. Exit: nothing.
 */
void MenuHalveColours(u16 to)
{
    u16 from = rd16(menu_zero);

    do {
        u16 colour = rd16(menu_colours + from) >> 1 & 0x3DEF;

        wr16(menu_work + to, colour);
        from += 2;
        to += 2;
    } while (from < 0x30);
}

/*
 * @routine C2:A101 MenuEquipReturnToPanel
 * WHAT IT DOES: Makes the equipment's panel out of its screen when that is left.
 * HOW: The colours come from the ROM again and a bag that was hidden comes back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipReturnToPanel(void)
{
    enum { COLOURS = VER(0xCBC4, 0xCA5E) };

    copy_colours(0x9560, COLOURS, 16);
    MenuShowBagAgain();
    wr8(line_table_marks, 0x64);
}

/*
 * @routine C2:A11A MenuEquipOpen
 * WHAT IT DOES: Opens the equipment screen out of its panel.
 * HOW: The bag is hidden if the story wants it. The second half of the first layer's map is cleared, the
 * windows drawn, the hand and the scroll bar put on the screen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipOpen(void)
{
    enum { WINDOWS_SCREEN = VER(0xBDCD, 0xBBF1), COLOURS = 0x9C70 };
    u8 row;

    MenuHideBag();
    wr16(layer_1_map_right, 0);
    move_up(layer_1_map_right + 2, layer_1_map_right, 0x07FE);
    copy_colours(0x9560, COLOURS, 8);
    copy_colours(0x9568, COLOURS, 8);
    (void)MenuCommandsRun(WINDOWS_SCREEN);
    row = rd8(member_cursor);
    wr8(menu_cursor, row);
    wr8(member_row, (u8)(row + rd8(member_scroll)));
    MenuCursorShow();
    MenuMemberScrollBar();
    wr8(line_table_marks, 0x65);
    inc8(palettes_changed);
    (void)MenuQueueTransfer(SEND_LAYER_2);
}

/*
 * @routine C2:A170 MenuMemberScrollBar
 * WHAT IT DOES: Starts the scroll bar beside the characters if there are more than three.
 * HOW: The bar has twelve steps for each place the list can scroll, for the twelve steps of a glide. $74
 * lines divided by all the steps give how far each one moves it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMemberScrollBar(void)
{
    enum { STEPS = 12, BAR_LINES = 0x7400, BAR_PLACE = 0x1268 };
    u8 places, steps;

    wr8(WRMPYA, STEPS);
    places = rd8(member_last_scroll);
    if (places == 0) {
        return;
    }
    wr8(WRMPYB, places);
    wr16(WRDIVL, BAR_LINES);
    steps = rd8(RDMPYL);
    wr8(scroll_bar_end, steps);
    wr8(WRDIVB, steps);
    MenuStartScrollBar();
    wr16(scroll_bar_step_fraction, rd16(RDDIVL));
    wr8(WRMPYB, rd8(member_scroll));
    wr16(scroll_bar_column, BAR_PLACE);
    wr8(scroll_bar_position, rd8(RDMPYL));
}

/*
 * @routine C2:A1B2 MenuDrawMembers
 * WHAT IT DOES: Draws the windows of the three characters on the screen.
 * HOW: From the first one the list shows. A row with nobody gets an empty window.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuDrawMembers(void)
{
    enum { MAP = 0x2E00, WINDOW_BYTES = 0x0180, MAP_END = 0x3280 };
    u16 a = MAP;

    wr8(member_row, rd8(member_scroll));
    wr8(member_row + 1, 0);
    wr16(tile_map_place, MAP);
    do {
        u16 member;

        a = MenuCopyChosenMember_a16x16(a);
        a |= rd16(menu_zero);
        if (a != 0) {
            MenuDrawEmptyWindow();
        } else {
            MenuDrawMemberWindow();
        }
        inc16(member_row);
        member = rd16(member_row);
        if (member >= rd16(members_shown_count)) {
            return;
        }
        a = (u16)(rd16(tile_map_place) + WINDOW_BYTES);
        wr16(tile_map_place, a);
    } while (a < MAP_END);
}

/*
 * @routine C2:A1E9 MenuDrawEmptyWindow
 * WHAT IT DOES: Draws a character's window with nobody in it.
 * HOW: By its list of window commands.
 * WAITS: no.
 * Entry: where in the tile map at $61. Exit: nothing.
 */
void MenuDrawEmptyWindow(void)
{
    enum { WINDOW_EMPTY = VER(0xBE15, 0xBC39) };

    (void)MenuCommandsRun(WINDOW_EMPTY);
}

/*
 * @routine C2:A1EF MenuNameAndColour
 * WHAT IT DOES: Chooses the character's name for a text, and the colour of his hit points.
 * HOW: The name's number goes to $0D4D with $20 added. $0D5D becomes 4, another colour, if he has no more hit
 * points than the number kept for him from $0D38 on, else 0.
 * WAITS: no.
 * Entry: his record copied. Exit: nothing.
 */
void MenuNameAndColour(void)
{
    u16 name, low;

    wr16(hit_points_palette, 0);
    name = rd16(member_copy) & 0x0007;
    wr16(text_values, name);
    low = rd16(low_hit_points + (u16)(name << 1));
    if (low >= rd16(member_copy + 3)) {
        wr16(hit_points_palette, 4);
    }
    set16(text_values, 0x0020);
}

/*
 * @routine C2:A216 MenuDrawMemberWindow
 * WHAT IT DOES: Draws a character's window with what it says about him.
 * HOW: By its list of window commands, after the name and the colour of his hit points are chosen.
 * WAITS: no.
 * Entry: his record copied; where in the tile map at $61. Exit: nothing.
 */
void MenuDrawMemberWindow(void)
{
    enum { WINDOW_MEMBER = VER(0xBE0E, 0xBC32) };

    MenuNameAndColour();
    (void)MenuCommandsRun(WINDOW_MEMBER);
}

/*
 * @routine C2:A21F MenuShowMember
 * WHAT IT DOES: Shows another character on the equipment screen, his values and his window.
 * HOW: The window goes to the first place on the screen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuShowMember(void)
{
    MenuShowMemberValues();
    wr16(tile_map_place, 0x2E00);
    MenuDrawMemberWindow();
}

/*
 * @routine C2:A22F MenuShowMemberValues
 * WHAT IT DOES: Shows the values of the character under the cursor, with his face.
 * HOW: The record is copied and its values worked out again; then the texts, the numbers, the face and the
 * small picture beside it are drawn and the first layer is sent.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuShowMemberValues(void)
{
    enum { WINDOWS_VALUES = VER(0xBE1C, 0xBC40) };
    u16 a = MenuTimeWrite(0x3390, 0x0402);
    u8 row = rd8(member_cursor);

    row = (u8)(row + rd8(member_scroll));
    wr8(member_row, row);
    (void)MenuCopyChosenMember_x16(W(HI(a), row));
    MenuUpdateMemberValues();
    (void)MenuCommandsRun(WINDOWS_VALUES);
    (void)MenuDrawWorn(VALUES_PLACE);
    wr8(menu_work + 1, 0x0E);
    wr8(face_character, rd8(member_copy));
    wr16(tile_map_place, 0x2EDE);
    MenuFaceShow();
    MenuDrawElement();
    (void)MenuQueueTransfer(SEND_LAYER_1);
}

/*
 * @routine C2:A273 MenuDrawElement
 * WHAT IT DOES: Draws the small picture beside a character's face, which seems to stand for his kind of
 * magic.
 * HOW: A byte for each character says which; two tables give the first tile and the colours. The picture is
 * twelve tiles in the American version, two rows of six, and four in the Japanese, two by two.
 * WAITS: no.
 * Entry: his record copied. Exit: nothing.
 */
void MenuDrawElement(void)
{
    enum {
        ROW_BYTES = 0x40, TILES = VER(6, 2),
        COLOURS_TO = VER(0x9540, 0x94D0), COLOUR_BYTES = VER(0x20, 0x10)
    };
    u8 member, element;
    u16 tile, row, column;

    inc8(palettes_changed);
    member = rd8(member_copy);
    element = rd8(member_elements + member);
    tile = rd16(element_tiles + element);
    for (row = 0; row < 2 * ROW_BYTES; row += ROW_BYTES) {
        for (column = 0; column < 2 * TILES; column += 2) {
            wr16(layer_1_map + 236 + row + column, tile);
            tile++;
        }
    }
    copy_colours(COLOURS_TO, rd16(element_colours + element), COLOUR_BYTES);
}
