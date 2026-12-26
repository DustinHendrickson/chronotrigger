/* Event commands that open the text window: plain text, text with a choice of answers, and where the texts
   lie. */
#include "ct.h"

enum { PLACE_BY_GAME, PLACE_TOP, PLACE_BOTTOM };

enum {
    ERROR_NO_TEXT = 0x7FE0,     /* the colour of the error screen: no text was set for the place */
    GAMES_OWN_TEXT = 0x20       /* a field flag: the text is not one of the place's, such as "found" */
};

static u8 operand(u16 command, u8 n)
{
    return rd8(script_data + (u16)(command + n));
}

/* The script goes on there at once. */
static struct r_x16_c go_on(u16 at)
{
    return (struct r_x16_c){ at, true };
}

/* The object is done for this frame, and goes on there. */
static struct r_x16_c stop_at(u16 at)
{
    return (struct r_x16_c){ at, false };
}

/*
 * @routine C0:3557 EventSetText
 * WHAT IT DOES: Event command $B8: says where the texts of this place lie.
 * HOW: Keeps the three-byte address from the command. Without it any command that shows text ends in the
 * error screen.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry set.
 */
struct r_x16_c EventSetText(u16 y)
{
    wr8(dialogue_list, operand(y, 1));
    wr8(dialogue_list + 1, operand(y, 2));
    wr8(dialogue_list_bank, operand(y, 3));
    return go_on((u16)(y + 4));
}

/* The window's state is set to begin, for the object at work. */
static void open_window(void)
{
    wr8(speaker_object, rd8(current_object));
    wr8(dialogue_text_mark, 0);
    wr8(dialogue_step, 1);
}

/*
 * The three commands for plain text. A mark of the object's own says that the text under way is its own;
 * when the window is closed again and the mark is there, the text has been read.
 */
static struct r_x16_c show_text(u16 command, u8 place)
{
    u16 object;

    if (rd8(dialogue_list_bank) == 0) {
        FieldErrorScreen(ERROR_NO_TEXT);
        return stop_at(command);
    }
    if (rd8(dialogue_step) != 0) {
        return stop_at(command);
    }
    object = rd16(current_object);
    if (rd8(object_text_shown + object) != 0) {
        wr8(object_text_shown + object, 0);
        return go_on((u16)(command + 2));
    }
    wr8(object_text_shown + object, 1);
    wr8(dialogue_text_number, operand(command, 1));
    open_window();
    wr8(dialogue_place_wanted, place);
    clear8(field_state_switches, GAMES_OWN_TEXT);
    return stop_at(command);
}

/*
 * @routine C0:3570 EventShowText
 * WHAT IT DOES: Event command $BB: shows a text in the window and waits until it has been read.
 * HOW: The window's place is left to the game. While the window is in use, by this object or another, the
 * command is read again each frame.
 * WAITS: for the window, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
 */
struct r_x16_c EventShowText(u16 y)
{
    return show_text(y, PLACE_BY_GAME);
}

/*
 * @routine C0:35B5 EventShowTextTop
 * WHAT IT DOES: Event command $C1: shows a text in the window at the top of the screen.
 * HOW: Like the plain command, with the window's place set.
 * WAITS: for the window, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
 */
struct r_x16_c EventShowTextTop(u16 y)
{
    return show_text(y, PLACE_TOP);
}

/*
 * @routine C0:35FC EventShowTextBottom
 * WHAT IT DOES: Event command $C2: shows a text in the window at the bottom of the screen.
 * HOW: Like the plain command, with the window's place set.
 * WAITS: for the window, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
 */
struct r_x16_c EventShowTextBottom(u16 y)
{
    return show_text(y, PLACE_BOTTOM);
}

/* The three commands for a text with a choice. The answer is kept for the object when the window has
   closed. */
static struct r_x16_c ask(u16 command, u8 place)
{
    u16 object;

    if (rd8(dialogue_list_bank) == 0) {
        FieldErrorScreen(ERROR_NO_TEXT);
        return stop_at(command);
    }
    if (rd8(dialogue_step) != 0) {
        return stop_at(command);
    }
    object = rd16(current_object);
    if (rd8(object_text_shown + object) != 0) {
        wr8(object_text_shown + object, 0);
        wr8(object_result + object, rd8(choice_answer));
        wr8(choice_state, 0);
        return go_on((u16)(command + 3));
    }
    wr8(dialogue_place_wanted, place);
    return EventStartAsking(object, command);
}

/*
 * @routine C0:3643 EventAsk
 * WHAT IT DOES: Event command $C0: shows a text with a choice of answers and waits for the player's
 * choice.
 * HOW: The window's place is left to the game. The number of the answer is kept with the object, where
 * the script can look at it.
 * WAITS: for the window, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
 */
struct r_x16_c EventAsk(u16 y)
{
    return ask(y, PLACE_BY_GAME);
}

/*
 * @routine C0:3674 EventStartAsking
 * WHAT IT DOES: Opens the window for a text with a choice.
 * HOW: The command's third byte has the lines the answers stand on, the last in bits 0 and 1, the first
 * in bits 2 and 3.
 * WAITS: no.
 * Entry: x = the object, y = the command. Exit: x = this command again, carry clear.
 */
struct r_x16_c EventStartAsking(u16 x, u16 y)
{
    u8 lines;

    wr8(object_text_shown + x, 1);
    wr8(dialogue_text_number, operand(y, 1));
    lines = operand(y, 2);
    wr8(field_scratch_word, lines);
    wr8(choice_last_line, lines & 0x03);
    wr8(choice_first_line, (rd8(field_scratch_word) >> 2) & 0x03);
    wr8(choice_state, 1);
    open_window();
    clear8(field_state_switches, GAMES_OWN_TEXT);
    return stop_at(y);
}

/*
 * @routine C0:36AA EventAskTop
 * WHAT IT DOES: Event command $C3: a text with a choice, in the window at the top of the screen.
 * HOW: Like the plain command, with the window's place set.
 * WAITS: for the window, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
 */
struct r_x16_c EventAskTop(u16 y)
{
    return ask(y, PLACE_TOP);
}

/*
 * @routine C0:36DD EventAskBottom
 * WHAT IT DOES: Event command $C4: a text with a choice, in the window at the bottom of the screen.
 * HOW: Like the plain command, with the window's place set.
 * WAITS: for the window, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
 */
struct r_x16_c EventAskBottom(u16 y)
{
    return ask(y, PLACE_BOTTOM);
}
