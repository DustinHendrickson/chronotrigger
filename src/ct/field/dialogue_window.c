/* The text window on the map: opening it, writing a text into it piece by piece, waiting for the button,
   choices, and closing it. */
#include "ct.h"

enum {
    /* the window's steps, in its state byte; 0 is no window */
    OPEN_START = 1,       /* clears the letters' tiles; 2 to 4 only pass a frame each */
    UNROLL = 5,
    WRITE = 6,
    WAIT = 7,
    NEXT_PAGE = 8,        /* clears again; 9 to 11 only pass a frame each */
    WRITE_AGAIN = 12,
    ROLL_UP = 13,

    WINDOW_LINES = 0x28,  /* how far the window unrolls */
    AT_TOP = 1,
    AT_BOTTOM = 2,
    LAST_LINE = 3,

    /* what the text's writer stopped at */
    STOP_END = 0,
    STOP_TIMED = 3,

    FOREVER = 0xFFFF,     /* the wait that only the button ends */
    WRITER_AT = 0xF000,   /* letters are drawn here in work RAM */

    /* a choice */
    CHOICE_WANTED = 1,
    CHOICE_OPEN = 2,
    CHOICE_MADE = 3,
    CURSOR_GONE = 4,
    CONFIRM = 0x80,
    DOWN = 0x04,
    UP = 0x08
};

/*
 * @routine C0:1ADF FieldMoveChoice
 * WHAT IT DOES: Moves the pointer of a choice in the text window with the pad, and takes the answer.
 * HOW: The pointer goes round between the first and the last line that can be chosen. The button for
 * confirming makes the choice; the line is kept as the answer and the pointer gets the number that
 * removes it. Before and after the choice the button only lets a waiting text go on.
 * WAITS: no.
 * Entry: a: the state of the choice, not 0. Exit: nothing.
 */
void FieldMoveChoice(u8 a)
{
    u8 state = a;
    u8 line, pressed;

    if (state == CHOICE_OPEN) {
        pressed = rd8(direction_pressed);
        if (pressed & DOWN) {
            line = (u8)(rd8(choice_line) + 1);
            if (line > rd8(choice_last_line)) {
                line = rd8(choice_first_line);
            }
            wr8(choice_line, line);
            return;
        }
        if (pressed & UP) {
            line = rd8(choice_line);
            if (line != 0) {
                line--;
                if (line >= rd8(choice_first_line)) {
                    wr8(choice_line, line);
                    return;
                }
            }
            wr8(choice_line, rd8(choice_last_line));
            return;
        }
        if (rd8(action_held) & CONFIRM) {
            wr8(choice_state, CHOICE_MADE);
        }
        return;
    }
    if (state != CHOICE_WANTED) {
        line = rd8(choice_line);
        if (!(line & 0x80) && line != CURSOR_GONE) {
            wr8(choice_answer, line);
            wr8(choice_line, CURSOR_GONE);
        }
    }
    if (rd8(action_pressed) & CONFIRM) {
        wr16(dialogue_wait, 0);
    }
}

/* Unrolls the window by up to four lines. True when it is open. */
static bool unroll(void)
{
    for (u16 i = 0; i < 4; i++) {
        if (rd8(dialogue_window_open_lines) == WINDOW_LINES) {
            return true;
        }
        inc8(dialogue_window_open_lines);
    }
    return rd8(dialogue_window_open_lines) == WINDOW_LINES;
}

/* Rolls the window up by up to four lines. True when it was closed before the last of them. */
static bool roll_up(void)
{
    if (rd8(dialogue_window_open_lines) == 0) {
        return true;
    }
    for (u16 i = 0; i < 3; i++) {
        if (dec8(dialogue_window_open_lines) == 0) {
            return true;
        }
    }
    dec8(dialogue_window_open_lines);
    return false;
}

/* The window appears, at the side the script asks for, or away from the speaker. */
static void place_window(void)
{
    u8 side = rd8(dialogue_place_wanted);

    if (side != AT_TOP && side != AT_BOTTOM) {
        side = rd8(object_screen_y + rd16(speaker_object)) & 0x80 ? AT_TOP : AT_BOTTOM;
    }
    wr8(dialogue_window_place, side);
    wr8(dialogue_window_open_lines, 0);
    wr8(dialogue_line, 0);
    wr8(dialogue_opening_mark, 0);
    wr8(letters_upload_wanted, 0);
    FieldStartText();
}

/* The text has waited long enough: what comes next depends on why it stopped. */
static void go_on_after_wait(void)
{
    u8 stop = rd8(text_stop);

    if (stop >= 9 && stop <= 12) {
        wr8(dialogue_step, NEXT_PAGE);
    } else if (stop >= 5 && stop <= 8) {
        wr8(dialogue_step, rd8(dialogue_line) == LAST_LINE ? NEXT_PAGE : WRITE);
    } else if (stop == STOP_TIMED && rd8(text_pause_length) != 0) {
        wr8(dialogue_step, WRITE);
    } else {
        wr8(dialogue_step, ROLL_UP);
    }
}

/* The step in which the text stands still. */
static void wait_with_text(void)
{
    u8 choice = rd8(choice_state);
    u16 left;

    if (choice == CHOICE_MADE) {
        go_on_after_wait();
        return;
    }
    if (choice != 0 && choice != CHOICE_WANTED) {
        return;
    }
    if (choice == CHOICE_WANTED && rd8(text_stop) == STOP_END) {
        wr8(choice_line, rd8(choice_first_line));
        wr8(choice_state, CHOICE_OPEN);
        return;
    }
    left = rd16(dialogue_wait);
    if (left == 0) {
        go_on_after_wait();
    } else if (left != FOREVER) {
        wr16(dialogue_wait, (u16)(left - 1));
    }
}

/*
 * @routine C0:1F87 FieldRunTextWindow
 * WHAT IT DOES: One frame of the text window: opening, writing, waiting, the next page, closing.
 * HOW: A state byte counts the steps. The letters' tiles are cleared and sent in four frames, the window
 * unrolls four lines a frame to $28, the text is written, and then the wait goes on until its count runs
 * out or the button is pressed. If the text has more, the next line or a cleared window follows, else the
 * window rolls up. A choice opens when the whole text is there, and its answer ends the wait. Without a
 * side asked for, the window goes to the half of the screen where the speaker is not.
 * WAITS: no; one call a frame.
 * Entry: nothing. Exit: nothing.
 */
void FieldRunTextWindow(void)
{
    switch (rd8(dialogue_step)) {
    case OPEN_START:
    case NEXT_PAGE:
        FieldClearLetters();
        inc8(dialogue_step);
        wr8(dialogue_line, 0);
        wr8(letters_upload_wanted, 1);
        break;
    case 2:
    case 3:
    case 4:
    case 9:
    case 10:
    case 11:
        inc8(dialogue_step);
        inc8(dialogue_line);
        break;
    case UNROLL:
        if (rd8(dialogue_window_place) == 0) {
            place_window();
        } else if (unroll()) {
            wr8(dialogue_step, WRITE);
            FieldWriteText();
        }
        break;
    case WRITE:
        FieldWriteText();
        break;
    case WAIT:
        wait_with_text();
        break;
    case WRITE_AGAIN:
        wr8(dialogue_step, WRITE);
        FieldWriteText();
        break;
    case ROLL_UP:
        if (roll_up()) {
            wr8(dialogue_step, 0);
            wr8(dialogue_window_place, 0);
            clear8(field_state_switches, 0x20);
        }
        break;
    default:
        break;
    }
}

/*
 * @routine C0:20B2 FieldClearLetters
 * WHAT IT DOES: Clears the tiles the letters of the text window are drawn into, in work RAM.
 * HOW: The empty tile is copied out of the ROM twice, 32 bytes, and then what is there is copied behind
 * itself, doubling it up to 1024 bytes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldClearLetters(void)
{
    move_up(letter_tiles_buffer, object_tiles_bank_1, 0x20);
    move_up(letter_tiles_buffer + 0x20, object_tiles_bank_1, 0x20);
    for (u16 done = 0x40; done < 0x0400; done *= 2) {
        move_up(letter_tiles_buffer + done, letter_tiles_buffer, done);
    }
}

/*
 * @routine C0:20F2 FieldStartText
 * WHAT IT DOES: Gets the text program going on a new text.
 * HOW: Hands it the text's number, the list it is in, and where to draw the letters. The list is the one
 * the place's script has named, or the field's own for the texts about treasure.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldStartText(void)
{
    u8 bank;

    wr8(text_number, rd8(dialogue_text_number));
    if (rd8(field_state_switches) & 0x20) {
        wr16(text_list_pointer, VER(0xFF00, 0xAC10));
        bank = VER(0xDE, 0xF6);
    } else {
        wr16(text_list_pointer, rd16(dialogue_list));
        bank = rd8(dialogue_list_bank);
    }
    wr8(text_list_bank, bank);
    wr16(text_letters_pointer, WRITER_AT);
    wr8(text_letters_pointer_bank, 0x7E);
    wr8(text_manner, 0);
    WorldTextStartEntry();
}

/* A new line of letters: the one below, or the first after the last. */
static void start_line(u8 line)
{
    wr8(dialogue_line, line);
    wr8(dialogue_text_mark, 0);
    FieldClearLetters();
}

/* Goes over to waiting; the letters are sent one last time. */
static void stand_still(void)
{
    wr8(dialogue_step, WAIT);
    wr8(letters_upload_wanted, 0x81);
}

/*
 * @routine C0:2126 FieldWriteText
 * WHAT IT DOES: Writes the next bit of the text into the window and decides whether to go on or to wait.
 * HOW: If the last piece ended a line, a new one is started first, after the last line the first again.
 * The text program writes a piece and says why it stopped. An ended text and most stops wait for the
 * button; stops 7 and 8 do so within a page; stops 5 and 6 go right on to the next line; stop 3 waits for
 * a time out of the text, in units of 15 frames. A stop on the last line waits in any case, with the
 * count it finds.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldWriteText(void)
{
    enum { FRAMES_PER_UNIT = 15 };
    u8 stop = rd8(text_stop);
    u8 line, units;

    if (stop == STOP_END || (stop == STOP_TIMED && rd8(text_pause_length) == 0)) {
        wr8(letters_upload_wanted, 0);
        return;
    }
    if (stop >= 9 && stop <= 12) {
        start_line(0);
    } else if (stop >= 5 && stop <= 8) {
        line = rd8(dialogue_line);
        start_line(line == LAST_LINE ? 0 : (u8)(line + 1));
    }
    wr8(text_letters_per_call, 1);
    WorldTextStepEntry();
    switch (rd8(text_stop)) {
    case STOP_END:
    case 11:
    case 12:
        wr16(dialogue_wait, FOREVER);
        stand_still();
        return;
    case 9:
    case 10:
        stand_still();
        return;
    case STOP_TIMED:
        units = rd8(text_pause_length);
        if (units == 0) {
            stand_still();
            return;
        }
        wr8(WRMPYA, units);
        wr8(WRMPYB, FRAMES_PER_UNIT);
        wr8(dialogue_step, WAIT);
        wr16(dialogue_wait, rd16(RDMPYL));
        break;
    case 7:
    case 8:
        wr16(dialogue_wait, FOREVER);
        wr8(dialogue_step, WAIT);
        if (rd8(dialogue_line) == LAST_LINE) {
            stand_still();
            return;
        }
        break;
    case 5:
    case 6:
        if (rd8(dialogue_line) == LAST_LINE) {
            stand_still();
            return;
        }
        break;
    default:
        break;
    }
    wr8(letters_upload_wanted, 1);
}
