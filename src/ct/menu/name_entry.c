/* Entering a character's name: the letters' table and its cursor, the name as it grows, and the test of
   the finished name. */
#include "ct.h"

/* The records of what goes to video memory (bank C2) and the window lists (bank FF). */
enum {
    SEND_ALL_TEXT = VER(0xFBCE, 0xFCAD),
    SEND_TEXT = VER(0xFBE3, 0xFCC2),
    SEND_ALL_WINDOWS = VER(0xFBF8, 0xFCD7),
    SEND_TITLES = VER(0xFC1B, 0xFCFA),
    SEND_TITLE_LINE = VER(0xFC37, 0xFD16),
    SEND_LAST_FACE = VER(0xFC68, 0xFD47),
    SEND_TEXT_LETTERS = VER(0xE53E, 0xE698),
    WINDOWS_NAME = VER(0xC3BC, 0xC205),
    WINDOWS_NAME_LETTERS = VER(0xC41F, 0xC268)
};
enum { MENU_TEXTS = VER(0xCF3B, 0xCD95) };  /* in bank FF; the first one says how to enter a name */
enum { CONFIRM = 0x80, CANCEL = 0x40, BUTTON_START = 0x01 };
/* The table of letters: what is shown of it, and where it begins on the screen. */
enum { COLUMNS = VER(10, 12), ROWS = 8, CELL_DOTS = 0x10 };
enum { FIRST_COLUMN = VER(0x24, 0x14), FIRST_LINE = VER(0x53, 0x57) };
enum { NAME_LETTERS = 5, NAME_BYTES = 6, BLANK_LETTER = VER(0xEF, 0xFF), REFUSED = 0xFF };

/*
 * @routine C2:E1ED MenuNameStart
 * WHAT IT DOES: First step of the screen for a name. At a new game it first asks for the battle mode.
 * HOW: The game's first character and a memory byte that is still 0 together mean a new game.
 * WAITS: only in what it calls.
 * Entry: the character at $71. Exit: nothing.
 */
void MenuNameStart(void)
{
    enum { STEP_MODE = 2 };
    u8 begun = rd8(game_begun);

    begun |= rd8(member_row);
    wr8(game_begun, begun);
    if (begun != 0) {
        MenuNameShow();
        return;
    }
    MenuModeDraw();
    wr8(menu_step, STEP_MODE);
    MenuStartFadeIn();
}

/*
 * @routine C2:E201 MenuNameShow
 * WHAT IT DOES: Draws the screen for a name and lights it up.
 * HOW: Goes on to the next step.
 * WAITS: only in what it calls.
 * Entry: the character at $71. Exit: nothing.
 */
void MenuNameShow(void)
{
    MenuNameDraw();
    inc8(menu_step);
    MenuStartFadeIn();
}

/*
 * @routine C2:E209 MenuNameNoticeStep
 * WHAT IT DOES: A step that waits for any button and then goes on to entering the name.
 * HOW: Changes the line tables that are in use.
 * WAITS: no.
 * Entry: the pad read. Exit: nothing.
 */
void MenuNameNoticeStep(void)
{
    enum { STEP_LETTERS = 1 };

    if (rd16(pad_pressed) == 0) {
        return;
    }
    (void)MenuCursorSound(0);
    wr8(line_table_marks, 0x1D);
    wr8(scroll_bar_off, 0);
    wr8(menu_step, STEP_LETTERS);
}

/*
 * @routine C2:E21E MenuNameStep
 * WHAT IT DOES: The step in which the name is entered.
 * HOW: The pad moves over the letters; start ends it, if the name can be used.
 * WAITS: only in what it calls.
 * Entry: only the high byte of A means anything and is handed on. Exit: nothing.
 */
void MenuNameStep(u16 a)
{
    a = MenuReadButtons(a, 0).a;
    MenuNameMove(a);
    if (!(rd8(pad_pressed) & BUTTON_START)) {
        return;
    }
    if (MenuNameFinish() == 0) {
        MenuLeave();
    }
}

/*
 * @routine C2:E267 MenuNameMove
 * WHAT IT DOES: Moves over the table of letters and enters or deletes one.
 * HOW: A table has a routine for each direction. The Japanese version has two pages of letters: the page
 * buttons change them, and the screen's movement is set to one end or the other. When a direction has
 * scrolled from one page to the other, A is still 16 bits wide after it: the look at the buttons then
 * reads the number of the direction in their place, so confirm and cancel do nothing in that frame.
 * WAITS: only in what it calls.
 * Entry: only the high byte of A means anything and is handed on; the pad read. Exit: nothing.
 */
void MenuNameMove(u16 a)
{
    bool moved = false, scrolled = false;

#if JP
    wr8(list_top_jp, rd8(scroll_bar_position));
    if (MenuPageList() != 0) {
        u8 page = rd8(list_top_jp);

        wr16(layer_1_scroll_down, page == 0 ? 0xFFFF : 0x007F);
        a = W(HI(a), page);
        moved = true;
    } else
#endif
    {
        u8 direction;

        wr16(list_scroll_first, rd16(cursor_place_column));
        wr8(WRMPYA, CELL_DOTS);
        direction = rd8(direction_number);
        a = direction;
        if (!(direction & 0x80)) {
            u16 before;
#if JP
            u16 page_place = rd16(layer_1_scroll_down);
#endif

            a = (u8)(direction << 1);
            a = MenuNameDirectionTable(a, a);
#if JP
            scrolled = rd16(layer_1_scroll_down) != page_place;
#endif
            before = rd16(list_scroll_first);
            moved = before != rd16(cursor_place_column);
        }
    }
    if (moved) {
        a = W(HI(a), MenuCursorSound(a));
    }
    if (scrolled) {
        (void)MenuCommandsRun(WINDOWS_NAME_LETTERS);
    } else {
        MenuNameButtons(LO(a));
    }
    MenuNameMark();
    (void)MenuQueueTransfer(SEND_TEXT);
}

/*
 * @routine C2:E2A0 MenuNameUp
 * WHAT IT DOES: Moves the cursor a row up in the table of letters.
 * HOW: From the first row it goes to the last. In the Japanese version it scrolls to the upper page
 * instead, if that is not the one shown.
 * WAITS: for the scrolling.
 * Entry: only the high byte of A means anything and is handed on; the row at $0F09. Exit: a value nobody
 * uses but for its high byte.
 */
u16 MenuNameUp(u16 a)
{
    u8 row = (u8)(rd8(settings_shown_or_letter_row) - 1);

    if (!(row & 0x80)) {
        return W(HI(a), MenuNameSetRow(row));
    }
#if JP
    wr16(slide_step, 0xFFFC);
    if (!(rd16(layer_1_scroll_down) & 0x8000)) {
        wr8(settings_shown_or_letter_row, ROWS - 1);
        return MenuNameScroll();
    }
    return W(HI(a), MenuNameSetRow(0));
#else
    return W(HI(a), MenuNameSetRow(ROWS - 1));
#endif
}

/*
 * @routine C2:E2AA MenuNameDown
 * WHAT IT DOES: Moves the cursor a row down in the table of letters.
 * HOW: From the last row it goes to the first. In the Japanese version it scrolls to the lower page
 * instead, if that is not the one shown.
 * WAITS: for the scrolling.
 * Entry: only the high byte of A means anything and is handed on; the row at $0F09. Exit: a value nobody
 * uses but for its high byte.
 */
u16 MenuNameDown(u16 a)
{
    u8 row = (u8)(rd8(settings_shown_or_letter_row) + 1);

    if (row < ROWS) {
        return W(HI(a), MenuNameSetRow(row));
    }
#if JP
    wr16(slide_step, 0x0004);
    if (rd16(layer_1_scroll_down) & 0x8000) {
        wr8(settings_shown_or_letter_row, 0);
        return MenuNameScroll();
    }
    return W(HI(a), MenuNameSetRow(ROWS - 1));
#else
    return W(HI(a), MenuNameSetRow(0));
#endif
}

/*
 * @routine C2:E2B4 MenuNameSetRow
 * WHAT IT DOES: Puts the cursor into a row of the table of letters.
 * HOW: A multiplication gives the line on the screen; it goes straight into the cursor's table of places.
 * WAITS: no.
 * Entry: A is the row, the height of a cell already in the multiplier. Exit: A is the line.
 */
u8 MenuNameSetRow(u8 a)
{
    u8 line;

    wr8(settings_shown_or_letter_row, a);
    wr8(WRMPYB, a);
    wr8(setting_shown_or_letter_line, 0);
    line = (u8)(FIRST_LINE + rd8(RDMPYL));
    wr8(cursor_place_line, line);
    wr8(setting_shown_or_movable_active, line);
    return line;
}

/*
 * @routine C2:E2CC MenuNameLeft
 * WHAT IT DOES: Moves the cursor a letter to the left in the table of letters.
 * HOW: From the first one it goes to the last of the row.
 * WAITS: no.
 * Entry: the column at $0F08. Exit: A is the place on the screen.
 */
u8 MenuNameLeft(void)
{
    u8 column = (u8)(rd8(name_letter_column) - 1);

    if (column & 0x80) {
        column = COLUMNS - 1;
    }
    return MenuNameSetColumn(column);
}

/*
 * @routine C2:E2D6 MenuNameRight
 * WHAT IT DOES: Moves the cursor a letter to the right in the table of letters.
 * HOW: From the last one it goes to the first of the row.
 * WAITS: no.
 * Entry: the column at $0F08. Exit: A is the place on the screen.
 */
u8 MenuNameRight(void)
{
    u8 column = (u8)(rd8(name_letter_column) + 1);

    if (column >= COLUMNS) {
        column = 0;
    }
    return MenuNameSetColumn(column);
}

/*
 * @routine C2:E2E0 MenuNameSetColumn
 * WHAT IT DOES: Puts the cursor into a column of the table of letters.
 * HOW: A multiplication gives the place on the screen; it goes straight into the cursor's table of places.
 * WAITS: no.
 * Entry: A is the column, the width of a cell already in the multiplier. Exit: A is the place on the
 * screen.
 */
u8 MenuNameSetColumn(u8 a)
{
    u8 place;

    wr8(name_letter_column, a);
    wr8(WRMPYB, a);
    place = (u8)(FIRST_COLUMN + rd8(RDMPYL));
    wr8(cursor_place_column, place);
    return place;
}

#if JP
/*
 * @routine_jp C2:E3DE MenuNameScroll
 * WHAT IT DOES: Scrolls the table of letters from one page to the other.
 * HOW: Four lines a frame, while the cursor goes three and a half lines the other way and the bar one step
 * along. The place is counted from -1 to 127, so leaving that range ends it.
 * WAITS: 31 frames.
 * Entry: the step at $0D22, the place at $0D06, the cursor's height in 256ths at $0F0A. Exit: A is the
 * place reached.
 */
u16 MenuNameScroll(void)
{
    enum { CURSOR_STEP = 0x0380, LAST_PLACE = 0x007F };

    for (;;) {
        u16 step = (u16)-CURSOR_STEP, height, place;

        inc16(scroll_bar_position);
        if (rd16(slide_step) & 0x8000) {
            step = CURSOR_STEP;
            dec16(scroll_bar_position);
            dec16(scroll_bar_position);
        }
        height = (u16)(step + rd16(setting_shown_or_letter_line));
        wr16(setting_shown_or_letter_line, height);
        wr8(cursor_place_line, HI(height));
        place = rd16(layer_1_scroll_down);
        place = (u16)(place + rd16(slide_step));
        wr16(layer_1_scroll_down, place);
        if (place >= LAST_PLACE) {
            return place;
        }
        MenuTaskPause_a16x16();
    }
}
#endif

/*
 * @routine C2:E2F4 MenuNameButtons
 * WHAT IT DOES: Enters the letter under the cursor, or deletes the last one, and writes the name.
 * HOW: Confirm enters; cancel puts a blank over the last letter, if there is one.
 * WAITS: no.
 * Entry: A is only handed on; the buttons at $0D1D. Exit: nothing.
 */
void MenuNameButtons(u8 a)
{
    u8 buttons = rd8(menu_buttons);

    if (buttons & CONFIRM) {
        MenuNameEnter();
        (void)MenuCursorSound(a);
    } else if (buttons & CANCEL) {
        u16 letters = rd16(name_length_or_button);

        if (letters != 0) {
            wr8(name_last_letter + letters, 0xFF);
            dec8(name_length_or_button);
            (void)MenuCursorSound(a);
        }
    }
    (void)MenuCommandsRun(WINDOWS_NAME_LETTERS);
}

/*
 * @routine C2:E316 MenuNameEnter
 * WHAT IT DOES: Puts the letter under the cursor behind the name.
 * HOW: Row and column give the place in the table of letters, in the Japanese version with the page. With
 * five letters there already, the last one is written over.
 * WAITS: no.
 * Entry: the column at $0F08, the row at $0F09. Exit: the name at $0F00, its length at $0F06.
 */
void MenuNameEnter(void)
{
    u8 at, letter, length;
    bool carry = false;

    wr8(WRMPYA, COLUMNS);
    wr8(WRMPYB, rd8(settings_shown_or_letter_row));
#if JP
    at = 0;
    if (!(rd8(layer_1_scroll_down + 1) & 0x80)) {
        at = COLUMNS * ROWS;
    }
    at = add8(at, rd8(name_letter_column), &carry);
#else
    at = rd8(name_letter_column);
#endif
    at = add8(at, rd8(RDMPYL), &carry);
    letter = rd8(name_letters + at);
    length = rd8(name_length_or_button);
    if (length >= NAME_LETTERS) {
        length = NAME_LETTERS - 1;
    }
    wr8(screen_work + length, letter);
    length++;
    if (length <= NAME_LETTERS) {
        wr8(name_length_or_button, length);
    }
}

/*
 * @routine C2:E34A MenuNameMark
 * WHAT IT DOES: Puts the mark at the place of the name where the next letter goes.
 * HOW: Two sprites, one above and one below, eight dots further for each letter.
 * WAITS: no.
 * Entry: the name's length at $0F06. Exit: nothing.
 */
void MenuNameMark(void)
{
    enum { NAME_COLUMN = 0x9C, LETTER_DOTS = 8 };
    u8 length = rd8(name_length_or_button), column;

    if (length >= NAME_LETTERS) {
        length = NAME_LETTERS - 1;
    }
    column = (u8)(length * LETTER_DOTS + NAME_COLUMN);
    wr8(figure_sprites + 128, column);
    wr8(figure_sprites + 132, column);
}

/*
 * @routine C2:E363 MenuNameFinish
 * WHAT IT DOES: Tests the name that was entered and gives it to the character.
 * HOW: The character's old name is emptied first, so that it does not count as taken. A name another
 * character has and one that is all blanks are refused.
 * WAITS: no.
 * Entry: the name at $0F00, the address of the character's name at $0F0C. Exit: A is 0 if the name was
 * taken over.
 */
u8 MenuNameFinish(void)
{
    u8 refused;

    wr8(menu_work + rd16(setting_shown_or_movable_reserve), 0);
    MenuNameTrim();
    refused = MenuNameTaken();
    if (refused != 0) {
        return refused;
    }
    if (rd8(menu_work_block) == 0) {
        return REFUSED;
    }
    move_up(AT(0x7E, rd16(setting_shown_or_movable_reserve)), menu_work_block, NAME_BYTES);
    return 0;
}

/*
 * @routine C2:E390 MenuNameTrim
 * WHAT IT DOES: Copies the name without the blanks at its beginning and its end.
 * HOW: Blanks at the end become 0. Then blanks are passed over until the first letter has been copied;
 * those inside the name stay.
 * WAITS: no.
 * Entry: the name at $0F00. Exit: the name at $9890, 0 behind it.
 */
void MenuNameTrim(void)
{
    u16 at, length;

    wr16(menu_work_block, 0);
    move_up(menu_work_block + 2, menu_work_block, 4);
    move_up(menu_work_block + 16, screen_work, NAME_BYTES);
    for (at = NAME_BYTES; at != 0; at--) {
        u8 letter = rd8(menu_work_block + 16 + at - 1);

        if (letter != 0) {
            if (letter != BLANK_LETTER) {
                break;
            }
            wr8(menu_work_block + 16 + at - 1, 0);
        }
    }
    at = rd16(menu_zero);
    length = at;
    wr8(menu_work, BLANK_LETTER);
    do {
        u8 letter = rd8(menu_work_block + 16 + at);

        if (letter == 0) {
            break;
        }
        if (letter != rd8(menu_work)) {
            wr8(menu_work_block + length, letter);
#if !JP
            wr8(menu_work, 0);
#else
            inc8(menu_work);
#endif
            length++;
        }
        at++;
    } while (at < NAME_LETTERS);
}

/*
 * @routine C2:E3E0 MenuNameTaken
 * WHAT IT DOES: Tests whether another character has the name already.
 * HOW: Compares it with all eight names; for one that is the same the sound for no is heard.
 * WAITS: no.
 * Entry: the name at $9890. Exit: A is 0 if nobody has it, else $FF.
 */
u8 MenuNameTaken(void)
{
    enum { ALL_NAMES = 0x30 };
    u8 next;

    wr16(menu_work, rd16(menu_zero));
    do {
        u16 at = rd16(menu_zero);
        u16 name = rd16(menu_work);
        bool same;

        do {
            u8 letter = rd8(menu_work_block + at);

            same = letter == rd8(member_names + name);
            if (!same || letter == 0) {
                break;
            }
            at++;
            name++;
        } while (at < NAME_LETTERS);
        if (same) {
            MenuSoundOne();
            return REFUSED;
        }
        next = (u8)(rd8(menu_work) + NAME_BYTES);
        wr8(menu_work, next);
    } while (next < ALL_NAMES);
    return 0;
}

#if JP
/* Sets up the bar beside the table of letters, which has two pages here. */
static void letters_bar(void)
{
    enum { BAR_STEPS = 0x20 };

    wr8(list_top_jp, 0);
    wr8(scroll_bar_position, 0);
    wr8(scroll_bar_end, BAR_STEPS);
    wr8(help_target_or_list_last_top, BAR_STEPS);
    wr8(help_dots_or_list_rows, BAR_STEPS);
    wr8(list_first_cursor_jp, 0);
    wr8(help_letters_or_list_last_cursor, 0);
    wr16(scroll_bar_step_fraction, 0x03C0);
    wr16(scroll_bar_column, 0x48DD);
    MenuStartScrollBar();
}
#endif

/*
 * @routine C2:E40E MenuNameDraw
 * WHAT IT DOES: Draws the screen for a name.
 * HOW: The table of letters, the character's face, the name as it is, the two sprites that mark the next
 * letter, and the line that says what to do, written with the letters of the texts. The first time in a
 * game the line tables light it up until a button is pressed.
 * WAITS: only in what it calls.
 * Entry: the character at $71. Exit: nothing.
 */
void MenuNameDraw(void)
{
    enum { TABLE_PLACE = VER(0x30CC, 0x30C8), TABLE_TEXT = 0x7E00, ALL_NAMES = 0x2C23, LAST_FACE = 7 };
    struct r_x16_y16 written;
    u16 name;
    u8 tables;

    wr8(menu_cursor, 0);
    (void)MenuCommandsRun(WINDOWS_NAME);
    MenuNameMakeTable();
    wr8(letter_attributes, 0);
    written = MenuTextWrite(TABLE_TEXT, TABLE_PLACE, PTR(menu_work_block));
    (void)MenuTextWrite(TABLE_TEXT, written.x, (u16)(written.y + 1));
#if !JP
    wr16(layer_1_scroll_down, 0x0003);
#endif
    wr8(setting_shown_or_letter_line, 0);
    wr8(setting_shown_or_movable_active, FIRST_LINE);
    wr16(name_letter_column, rd16(menu_zero));
    name = rd8(member_row);
    wr8(face_character, LO(name));
    if (name >= LAST_FACE) {
        (void)MenuQueueTransfer(SEND_LAST_FACE);
    }
    wr8(menu_work + 1, 0x16);
    wr16(tile_map_place, 0x2E96);
    MenuFaceShow();
#if JP
    letters_bar();
#endif
    wr16(figure_sprites + 128, 0x169C);
    wr16(figure_sprites + 130, 0xA022);
    wr16(figure_sprites + 132, 0x2E9C);
    wr16(figure_sprites + 134, 0x2022);
    wr8(WRMPYA, rd8(member_row));
    wr8(WRMPYB, NAME_BYTES);
    name = (u16)(ALL_NAMES + rd16(RDMPYL));
    wr16(setting_shown_or_movable_reserve, name);
    move_up(screen_work, AT(0x7E, name), NAME_BYTES);
    wr16(name_length_or_button, 0);
    wr16(text_lines_map + 64, 0x61FF);
    move_up(text_lines_map + 64 + 2, text_lines_map + 64, 0x3E);
    wr16(layer_3_scroll_down, 0x01F0);
    wr16(text_letters_drawn, 0);
    move_up(text_letters_drawn + 2, text_letters_drawn, 0x03FE);
    (void)MenuCommandsRun(WINDOWS_NAME_LETTERS);
    MenuBuildWindowShading();
#if JP
    (void)MenuTextTilesPlace(0x00, 0x50CC, 0x000B);
    (void)MenuTextTilesPlace(0x20, 0x514C, 0x0015);
#endif
    wr16(text_list_pointer, MENU_TEXTS);
    wr8(text_list_bank, 0xFF);
    wr8(text_number, 0);
    wr16(help_line, 0x5E00);
#if !JP
    MenuTextDraw();
    (void)MenuTextTilesPlace(0x00, 0x50CA, 0x0018);
    (void)MenuTextTilesPlace(0x41, 0x514A, 0x0018);
#else
    MenuTextDrawPlain();
    wr8(text_number, 3);
    wr16(help_line, 0x6000);
    MenuTextDrawPlain();
#endif
    wr8(cursor_tile + 1, 0x20);
    MenuNameLineTable();
    (void)MenuQueueTransfer(SEND_ALL_TEXT);
    (void)MenuQueueTransfer(SEND_ALL_WINDOWS);
    (void)MenuQueueTransfer(SEND_TITLE_LINE);
    (void)MenuQueueTransfer(SEND_TITLES);
    (void)MenuQueueTransfer(SEND_TEXT_LETTERS);
    wr8(name_length_or_button, 0);
    tables = 0x1D;
    if (rd16(game_begun) == 0) {
        dec8(scroll_bar_off);
        tables = 0x7F;
    }
    wr8(line_table_marks, tables);
    wr8(game_begun, tables);
    MenuNameMark();
}

/*
 * @routine C2:E545 MenuNameMakeTable
 * WHAT IT DOES: Makes the text that writes the table of letters: one page in the US version, two in the
 * Japanese one.
 * HOW: Goes on into the routine for a page.
 * WAITS: no.
 * Entry: nothing. Exit: the text at $9890.
 */
void MenuNameMakeTable(void)
{
    struct r_x16_y16 at;

    at.x = rd16(menu_zero);
    at.y = at.x;
#if JP
    at = MenuNameMakePage(at.x, at.y);
#endif
    (void)MenuNameMakePage(at.x, at.y);
}

/*
 * @routine C2:E54A MenuNameMakePage
 * WHAT IT DOES: Makes the text for one page of the table of letters.
 * HOW: Eight rows of letters with a blank behind each, 1 at the end of a row and 0 at the end of the page.
 * WAITS: no.
 * Entry: X is the first letter's place in the table, Y where in the text to go on. Exit: both behind the
 * page.
 */
struct r_x16_y16 MenuNameMakePage(u16 x, u16 y)
{
    enum { BLANK = 0xFF, NEW_LINE = 1, END = 0 };

    wr8(menu_work + 1, ROWS);
    do {
        wr8(menu_work, COLUMNS);
        do {
            wr8(menu_work_block + y, rd8(name_letters + x));
            x++;
            y++;
            wr8(menu_work_block + y, BLANK);
            y++;
        } while (dec8(menu_work) != 0);
        wr8(menu_work_block + y, NEW_LINE);
        y++;
    } while (dec8(menu_work + 1) != 0);
    wr8(menu_work_block + y, END);
    y++;
    return (struct r_x16_y16){ x, y };
}
