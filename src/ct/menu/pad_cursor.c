/* The menus' cursor: its sprite, reading the pad into buttons and directions, and moving from place to
   place by a table. */
#include "ct.h"

/* The list's rows on a page, first row, highest first row, and the cursor's places on the first and the last
   row: at other addresses in each version. */
#define LIST_PAGE VER(list_rows_shown, help_dots_or_list_rows)
#define LIST_HIGHEST_ROW VER(list_last_top, help_target_or_list_last_top)
#define LIST_FIRST_PLACE VER(list_first_cursor, list_first_cursor_jp)
#define LIST_LAST_PLACE VER(list_last_cursor, help_letters_or_list_last_cursor)

enum { CONFIRM = 0x80, CANCEL = 0x40, PAGE_UP = 0x02, PAGE_DOWN = 0x01 };
enum { AT_EDGE = 0x80, PAD_DOWN = 0x04, NO_DIRECTION = 0x80, DIRECTIONS = 4 };

/*
 * @routine C2:E91B MenuSpriteTask
 * WHAT IT DOES: Task: clears the menu's sprites and draws the cursor, each frame.
 * HOW: Lets the other tasks run in between.
 * WAITS: one frame each time.
 * Entry: nothing. Exit: it does not come back.
 */
void MenuSpriteTask(void)
{
    for (;;) {
        MenuSpritesClear();
        (void)MenuTaskPause_x16();
    }
}

/*
 * @routine C2:E923 MenuCursorShow
 * WHAT IT DOES: Draws the cursor at once on an otherwise empty screen of sprites.
 * HOW: The cursor is the plain one. Goes on into the drawing.
 * WAITS: no.
 * Entry: the cursor's place at $54. Exit: nothing.
 */
void MenuCursorShow(void)
{
    MenuHideSprites();
    wr8(cursor_mirrored, 0);
    MenuCursorDraw();
}

/*
 * @routine C2:E92D MenuSpritesClear
 * WHAT IT DOES: Puts the menu's sprites off the screen and draws the cursor.
 * HOW: 80 sprites go below the screen, their high bits to a place beyond the edge. Goes on into the
 * drawing.
 * WAITS: no.
 * Entry: the cursor's place at $54. Exit: nothing.
 */
void MenuSpritesClear(void)
{
    enum { BELOW_SCREEN = 0xE000, HIGH_BITS = 0xAAAA };

    wr16(sprite_table + 64, BELOW_SCREEN);
    move_up(sprite_table + 64 + 2, sprite_table + 64, 0x013E);
    wr16(sprite_high_table + 4, HIGH_BITS);
    move_up(sprite_high_table + 4 + 2, sprite_high_table + 4, 0x12);
    MenuCursorDraw();
}

/*
 * @routine C2:E954 MenuCursorDraw
 * WHAT IT DOES: Draws the cursor's sprite at its place.
 * HOW: The place comes from the table the cursor moves by. $0D9B other than 0 leaves it out for this once.
 * A cursor of the second kind is turned round.
 * WAITS: no.
 * Entry: the cursor's place at $54, its tile and attributes at $58. Exit: nothing.
 */
void MenuCursorDraw(void)
{
    enum { TURNED = 0x40 };
    u8 hidden = rd8(cursor_hidden);
    u16 entry;

    wr8(cursor_hidden, 0);
    if (hidden != 0) {
        return;
    }
    entry = MenuCursorEntry_x16(rd8(menu_cursor));
    wr16(sprite_table + 112, rd16(cursor_place_column + entry));
    wr16(sprite_table + 114, rd16(cursor_tile));
    if (rd8(cursor_mirrored) != 0) {
        set8(sprite_table + 115, TURNED);
    }
}

/*
 * @routine C2:E97C MenuPadTask
 * WHAT IT DOES: Reads the pad each frame and does nothing else. Nothing is known to start it.
 * HOW: A loop that lets the other tasks run in between.
 * WAITS: one frame each time.
 * Entry: nothing. Exit: it does not come back.
 */
void MenuPadTask(void)
{
    for (;;) {
        (void)MenuReadButtons(0, 0);
        MenuTaskPause_a16x16();
    }
}

/*
 * @routine C2:E984 MenuReadButtons
 * WHAT IT DOES: Reads the pad for a menu screen: moves the cursor and says which buttons were pressed.
 * HOW: The player's own layout says which buttons confirm, cancel and change the page. In the first frame
 * of a new step no button counts. $0D83 works like cancel.
 * WAITS: no.
 * Entry: only the high byte of A means anything; Y is only handed on. Exit: the buttons at $0D1D: bit 7
 * confirm, 6 cancel, 1 page up, 0 page down. The low byte of A is $40 when $0D83 made it a cancel, else 0;
 * X and Y are what the work left in them.
 */
struct r_a16_x16_y16 MenuReadButtons(u16 a, u8 y)
{
    enum { KINDS = 2 };
    struct r_a16_x8_y8 moved = MenuCursorMove(a, y);
    u8 step, before, left = 0, x = moved.x;

    y = moved.y;
    wr8(menu_buttons, 0);
    step = rd8(menu_step);
    before = rd8(step_before);
    wr8(step_before, step);
    if (step == before) {
        u8 pressed;

        wr8(menu_work, CONFIRM);
        for (x = 0; x < KINDS; x++) {
            y = rd8(confirm_and_cancel_actions + x);
            pressed = rd8(button_settings + y);
            pressed &= rd8(pad_pressed);
            if (pressed != 0) {
                set8(menu_buttons, rd8(menu_work));
            }
            wr8(menu_work, rd8(menu_work) >> 1);
        }
        pressed = rd8(pad_repeating);
        if (pressed & rd8(button_settings + 6)) {
            set8(menu_buttons, PAGE_UP);
        }
        pressed = rd8(pad_repeating);
        if (pressed & rd8(button_settings + 7)) {
            set8(menu_buttons, PAGE_DOWN);
        }
    }
    if (rd8(leave_button_held) != 0) {
        left = CANCEL;
        set8(menu_buttons, left);
    }
    return (struct r_a16_x16_y16){ W(HI(moved.a), left), x, y };
}

/*
 * @routine C2:E9E2 MenuCursorMove
 * WHAT IT DOES: Moves the cursor when a direction is pressed.
 * HOW: The first direction in the order right, left, down, up counts; a table has a routine for each. $0D1F
 * keeps the cursor where it is for this once.
 * WAITS: no.
 * Entry: only the high byte of A means anything; Y is only handed on. Exit: the direction as bits at $5A
 * and as a number at $0D1E, the cursor's place before at $81. Only the high byte of A means anything; X and
 * Y are what the work left in them.
 */
struct r_a16_x8_y8 MenuCursorMove(u16 a, u8 y)
{
    u8 pressed, direction;

    wr8(cursor_before, rd8(menu_cursor));
    wr8(direction_number, NO_DIRECTION);
    pressed = rd8(pad_repeating + 1);
    wr8(pressed_directions, pressed);
    for (direction = 0; direction < DIRECTIONS; direction++) {
        if (pressed >> direction & 1) {
            break;
        }
    }
    if (direction < DIRECTIONS) {
        wr8(direction_number, direction);
        if (rd8(cursor_stays) == 0) {
            struct r_a16_x16 entry = MenuCursorEntry(rd8(menu_cursor));

            a = entry.a;
            y = LO(entry.x);
            wr8(menu_cursor + 1, rd8(menu_cursor));
            direction = (u8)(rd8(direction_number) << 1);
            MenuCursorDirectionTable(direction, y);
        }
    }
    wr8(cursor_stays, 0);
    return (struct r_a16_x8_y8){ a, direction, y };
}

/*
 * @routine C2:EA27 MenuCursorEntry
 * WHAT IT DOES: Finds the entry of a cursor's place in the table the cursor moves by.
 * HOW: An entry has six bytes: across, down, and the places it goes to by up, down, left and right.
 * WAITS: no.
 * Entry: A is the place. Exit: X is six times the place, for callers with 8-bit index registers its low byte;
 * of A, twice the place, only the high byte is used.
 */
struct r_a16_x16 MenuCursorEntry(u8 a)
{
    u16 twice = (u16)(a << 1);

    return (struct r_a16_x16){ twice, LO(3 * twice) };
}

u16 MenuCursorEntry_x16(u8 a)
{
    return (u16)(6 * a);
}

/*
 * @routine C2:EA36 MenuCursorUp
 * WHAT IT DOES: Sends the cursor to the place above.
 * HOW: The third byte of the entry.
 * WAITS: no.
 * Entry: Y is the entry in the table. Exit: the cursor at $54.
 */
void MenuCursorUp(u16 y)
{
    u8 place = rd8(cursor_place_up + y);

    MenuCursorSet(place, (place & 0x80) != 0);
}

/*
 * @routine C2:EA3B MenuCursorDown
 * WHAT IT DOES: Sends the cursor to the place below.
 * HOW: The fourth byte of the entry.
 * WAITS: no.
 * Entry: Y is the entry in the table. Exit: the cursor at $54.
 */
void MenuCursorDown(u16 y)
{
    u8 place = rd8(cursor_place_down + y);

    MenuCursorSet(place, (place & 0x80) != 0);
}

/*
 * @routine C2:EA40 MenuCursorLeft
 * WHAT IT DOES: Sends the cursor to the place on the left.
 * HOW: The fifth byte of the entry.
 * WAITS: no.
 * Entry: Y is the entry in the table. Exit: the cursor at $54.
 */
void MenuCursorLeft(u16 y)
{
    u8 place = rd8(cursor_place_left + y);

    MenuCursorSet(place, (place & 0x80) != 0);
}

/*
 * @routine C2:EA45 MenuCursorRight
 * WHAT IT DOES: Sends the cursor to the place on the right.
 * HOW: The last byte of the entry.
 * WAITS: no.
 * Entry: Y is the entry in the table. Exit: the cursor at $54.
 */
void MenuCursorRight(u16 y)
{
    u8 place = rd8(cursor_place_right + y);

    MenuCursorSet(place, (place & 0x80) != 0);
}

/*
 * @routine C2:EA48 MenuCursorSet
 * WHAT IT DOES: Puts the cursor at a place, and notes when it was pushed against an edge.
 * HOW: The table marks edges by the top bit; it goes to the direction's byte and is taken off the place.
 * WAITS: no.
 * Entry: A is the place, the negative flag whether its top bit is set. Exit: the cursor at $54, the edge in
 * bit 7 of $5A.
 */
void MenuCursorSet(u8 a, bool n)
{
    wr8(menu_cursor, a);
    if (n) {
        set8(pressed_directions, AT_EDGE);
        clear8(menu_cursor, AT_EDGE);
    }
}

/*
 * @routine C2:EA53 MenuListEdge
 * WHAT IT DOES: Says whether a list has to scroll because the cursor was pushed against its edge.
 * HOW: A list that fits its window does not scroll: there the cursor goes round, and stays on the rows that
 * exist. With a button held the scrolling goes without its movement.
 * WAITS: no.
 * Entry: only the high byte of A means anything; the highest first row at $57, 0 for a list that fits.
 * Exit: the negative flag set to scroll; only the high byte of A means anything.
 */
struct r_a16_n MenuListEdge(u16 a)
{
    u8 direction;

    if (rd8(list_can_scroll) != 0) {
        if (rd8(pad_held) & 0x01) {
            dec8(repeat_afresh);
        }
        direction = rd8(pressed_directions);
        if (direction & AT_EDGE) {
            return (struct r_a16_n){ W(HI(a), direction), true };
        }
    } else {
        u8 last;

        direction = rd8(pressed_directions);
        if (direction & AT_EDGE) {
            wr8(menu_cursor, direction & PAD_DOWN ? rd8(LIST_FIRST_PLACE) : rd8(LIST_LAST_PLACE));
        }
        last = rd8(LIST_LAST_PLACE);
        while (last < rd8(menu_cursor)) {
            wr8(menu_cursor, rd8(LIST_FIRST_PLACE));
            last = rd8(LIST_LAST_PLACE);
        }
    }
    return (struct r_a16_n){ 0, false };
}

/*
 * @routine C2:EA81 MenuListSize
 * WHAT IT DOES: Sets a list up by its length: how far it can scroll, where the cursor's last place is and
 * how far the bar moves for a row.
 * HOW: A shorter list than the window has as many rows as it is long. The division goes on while the rest
 * is worked out; the caller has set what is divided.
 * WAITS: no.
 * Entry: Y is the length, the rows of the window at $00, the cursor's first place set. Exit: the highest
 * first row at $57.
 */
void MenuListSize(u8 y)
{
    u8 rows, more, last;

    wr8(LIST_PAGE, rd8(menu_work));
    rows = rd8(menu_work);
    more = (u8)(y - rows);
    wr8(WRDIVB, more);
    wr8(menu_work + 1, more);
    if (y < rows) {
        wr8(menu_work + 1, 0);
        wr8(menu_work, y);
    }
    last = rd8(menu_work);
    if (last != 0) {
        last--;
    }
    wr8(LIST_LAST_PLACE, (u8)(last + rd8(LIST_FIRST_PLACE)));
    more = rd8(menu_work + 1);
    wr8(list_can_scroll, more);
    wr8(scroll_bar_end, more);
    wr8(LIST_HIGHEST_ROW, more);
    wr16(scroll_bar_step_fraction, rd16(RDDIVL));
}

/*
 * @routine C2:EABA MenuSound
 * WHAT IT DOES: Plays one of the menu's sounds.
 * HOW: Keeps the registers' width.
 * WAITS: only in what it calls.
 * Entry: A is the sound. Exit: nothing.
 */
void MenuSound(u8 a)
{
    (void)MenuSoundPlay(a);
}

/*
 * @routine C2:EAC2 MenuCursorSound
 * WHAT IT DOES: Plays the sound of the cursor.
 * HOW: It is the sound with the number 0.
 * WAITS: only in what it calls.
 * Entry: only the high byte of A means anything. Exit: A as playing it left it.
 */
u8 MenuCursorSound(u16 a)
{
    return MenuSoundPlay(W(HI(a), 0));
}
