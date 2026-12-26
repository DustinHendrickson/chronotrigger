/* The player's own button layout on the settings screen: giving buttons to commands, and showing the
   layout. */
#include "ct.h"

/* The record of what goes to video memory, and the standard layout (both in bank C2). */
enum { SEND_TEXT = VER(0xFBE3, 0xFCC2), STANDARD_LAYOUT = VER(0xFCA9, 0xFD88) };
enum { BUTTONS = 9, SHOWN_BUTTONS = 6, LAYOUT_BUTTONS = 7, END_OF_BUTTONS = 0xFF };
/* The cursor's place on the first command. */
enum { PLACE_BUTTONS = 0x0F };
enum { PAD_UP_DOWN = 0x0C, DIRECTION_LEFT = 1, DIRECTION_DOWN = 2 };
enum { BUTTON_START = 0x01, BUTTON_R = 0x10, BUTTON_L = 0x20 };

/*
 * @routine C2:C183 MenuButtonsStep
 * WHAT IT DOES: While the player's own buttons are set: changes the button of the command under the cursor.
 * HOW: Start takes the standard layout back. Up and down keep what was changed so far. Left and right go
 * through the seven buttons in the order of a table, round at both ends, and the command that had the
 * button gets the old one.
 * WAITS: no.
 * Entry: the pad read, the cursor at $54. Exit: nothing.
 */
void MenuButtonsStep(void)
{
    u8 command, at, direction;

    if (rd8(pad_pressed) & BUTTON_START) {
        (void)MenuCursorSound(0);
        move_up(button_settings_field, AT(0xC2, STANDARD_LAYOUT), BUTTONS);
        move_up(screen_work, AT(0xC2, STANDARD_LAYOUT), BUTTONS);
        MenuButtonsShow();
    } else if (rd8(pressed_directions) & PAD_UP_DOWN) {
        (void)MenuCursorSound(0);
        move_up(button_settings_field, screen_work, BUTTONS);
        MenuButtonsShow();
    }
    command = (u8)(rd8(menu_cursor) - PLACE_BUTTONS);
    at = rd8(menu_zero);
    for (;;) {
        u8 button = rd8(layout_buttons + at);

        if (button == END_OF_BUTTONS) {
            break;
        }
        if (!(button & rd8(screen_work + command))) {
            at++;
            continue;
        }
        direction = rd8(direction_number);
        if (direction >= DIRECTION_DOWN) {
            break;
        }
        if (direction == DIRECTION_LEFT) {
            at--;
            if (at & 0x80) {
                at = LAYOUT_BUTTONS - 1;
            }
        } else {
            at++;
            if (at >= LAYOUT_BUTTONS) {
                at = 0;
            }
        }
        wr8(menu_work, rd8(layout_buttons + at));
        MenuButtonsGive();
        (void)MenuCursorSound(0);
        break;
    }
    (void)MenuQueueTransfer(SEND_TEXT);
}

/*
 * @routine C2:C20F MenuButtonsGive
 * WHAT IT DOES: Gives a button to the command under the cursor and swaps it with the command that had it.
 * HOW: Starts from the layout as it was kept last. What the swap does to the second command is worked out
 * the same way, then the two shoulder buttons are put right and the change is shown.
 * WAITS: no.
 * Entry: the button at $00, the cursor at $54. Exit: the layout at $0F00.
 */
void MenuButtonsGive(void)
{
    u8 command, other;

    move_up(screen_work, button_settings_field, BUTTONS);
    wr8(menu_work + 4, 0);
    command = (u8)(rd8(menu_cursor) - PLACE_BUTTONS);
    MenuButtonsSet(command);
    other = rd8(menu_work + 4);
    wr8(menu_work, rd8(screen_work + other));
    MenuButtonsSet(other);
    MenuButtonsShoulders();
    MenuButtonsWriteChange();
}

/*
 * @routine C2:C23A MenuButtonsSet
 * WHAT IT DOES: Sets a command's button and takes it from the commands that may not share it.
 * HOW: For each command a list has the others it must differ from. One of them that has the button gets the
 * one this command had in the layout that is in force.
 * WAITS: no.
 * Entry: X is the command, the button at $00. Exit: the command that had the button at $04, if there was
 * one.
 */
void MenuButtonsSet(u8 x)
{
    u8 command = rd8(button_line_commands + x);
    u16 list, others;

    wr8(screen_work + command, rd8(menu_work));
    wr8(menu_work + 1, rd8(button_settings + command));
    list = rd16(button_rivals_lists + 2 * x);
    others = (u16)((rd16(menu_program_bank + list) & 0x00FF) - 1);
    wr16(menu_work + 2, others);
    move_up(slide_table, AT(0xC2, list + 1), (u32)others + 1);
    MenuButtonsSwap();
}

/*
 * @routine C2:C26C MenuButtonsSwap
 * WHAT IT DOES: Gives the old button to those commands in a list that have the new one.
 * HOW: From the end of the list to its start.
 * WAITS: no.
 * Entry: the commands at $969A, the last one's place at $02, the new button at $00, the old one at $01.
 * Exit: the command that was changed last at $04.
 */
void MenuButtonsSwap(void)
{
    u8 at = rd8(menu_work + 2);

    do {
        u8 command = rd8(slide_table + at);
        u8 button = rd8(menu_work);

        if (button == rd8(screen_work + command)) {
            wr8(screen_work + command, rd8(menu_work + 1));
            wr8(menu_work + 4, command);
        }
        at--;
    } while (!(at & 0x80));
}

/*
 * @routine C2:C286 MenuButtonsShoulders
 * WHAT IT DOES: Settles which commands have the two shoulder buttons after a change.
 * HOW: The last two commands of the layout each have one of them. They are swapped back where they came to
 * stand the other way round, and set anew unless one of the first two commands has taken the button.
 * WAITS: no.
 * Entry: the layout at $0F00. Exit: the same.
 */
void MenuButtonsShoulders(void)
{
    u8 taken = rd8(screen_work);

    taken |= rd8(exchange_second_place);
    wr8(menu_work, taken);
    if (rd8(last_action_button) == BUTTON_R) {
        wr8(last_action_button, rd8(name_length_or_button));
    }
    if (!(rd8(menu_work) & BUTTON_R)) {
        wr8(name_length_or_button, BUTTON_R);
    }
    if (rd8(name_length_or_button) == BUTTON_L) {
        wr8(name_length_or_button, rd8(last_action_button));
    }
    if (!(rd8(menu_work) & BUTTON_L)) {
        wr8(last_action_button, BUTTON_L);
    }
}

/*
 * @routine C2:C54F MenuButtonsShow
 * WHAT IT DOES: Puts the button layout in force and shows it.
 * HOW: One after the other.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuButtonsShow(void)
{
    MenuButtonsPutInForce();
    MenuButtonsWrite();
}

/*
 * @routine C2:C555 MenuButtonsPutInForce
 * WHAT IT DOES: Makes the menu and the game use the standard buttons, or the player's own if that is set.
 * HOW: The standard layout is always copied first, the own one over it.
 * WAITS: no.
 * Entry: the setting at $0D87. Exit: the layout at $2993.
 */
void MenuButtonsPutInForce(void)
{
    move_up(button_settings, AT(0xC2, STANDARD_LAYOUT), BUTTONS);
    if ((rd16(setting_2) & 0x00FF) != 0) {
        move_up(button_settings, button_settings_field, BUTTONS);
    }
}

/*
 * @routine C2:C57A MenuButtonsWrite
 * WHAT IT DOES: Writes the button of each of the first six commands on the settings screen.
 * HOW: A letter from a table for each, at places from another table, and two blanks behind it.
 * WAITS: no.
 * Entry: the layout at $2993. Exit: nothing.
 */
void MenuButtonsWrite(void)
{
    wr16(menu_work, 0);
    do {
        u16 place = rd16(button_letter_places + (u16)(rd16(menu_work) << 1));
        u16 button = rd16(button_settings + rd16(menu_work));

        wr16(layer_1_map + place, MenuButtonLetter(LO(button)));
        wr16(layer_1_map + 2 + place, 0x00FF);
        wr16(layer_1_map + 4 + place, 0x00FF);
        inc16(menu_work);
    } while (rd16(menu_work) < SHOWN_BUTTONS);
}

/*
 * @routine C2:C5B3 MenuButtonLetter
 * WHAT IT DOES: Finds the letter of a button.
 * HOW: Counts from the top bit down to the first one that is set; a mark behind the last bit ends the
 * search.
 * WAITS: no.
 * Entry: A is the button's bit. Exit: A is the letter's tile.
 */
u16 MenuButtonLetter(u8 a)
{
    u16 at = 0, bits = (u16)(a << 1 | 1);

    while (!(bits & 0x0100)) {
        bits = (u16)(bits << 1);
        at++;
    }
    return rd16(button_letter_tiles + 2 * at);
}

/*
 * @routine C2:C5C7 MenuButtonsWriteChange
 * WHAT IT DOES: Shows what a change of buttons would do: behind each command whose button differs stands
 * the new one.
 * HOW: Compares the changed layout with the one kept last. The command under the cursor always counts as
 * changed. The others get blanks.
 * WAITS: no.
 * Entry: the layouts at $0408 and $0F00, the cursor at $54. Exit: nothing.
 */
void MenuButtonsWriteChange(void)
{
    enum { NOTHING = 0xFFFF, ARROW = 0x0031 };

    move_up(menu_work_block, button_settings_field, 8);
    wr16(menu_work, SHOWN_BUTTONS - 1);
    wr8(menu_work_block + (u8)(rd8(menu_cursor) - PLACE_BUTTONS), 0xFF);
    do {
        u16 command = rd16(menu_work);
        u8 button = rd8(screen_work + command);
        bool same = button == rd8(menu_work_block + command);
        u16 place, tile;

        wr8(menu_work + 2, button);
        wr16(menu_work + 4, same ? NOTHING : ARROW);
        place = rd16(button_letter_places + (u16)(rd16(menu_work) << 1));
        tile = rd16(menu_work + 4);
        wr16(layer_1_map + 2 + place, tile);
        wr16(layer_1_map + 4 + place, tile);
        if (!same) {
            wr16(layer_1_map + 4 + place, MenuButtonLetter(LO(rd16(menu_work + 2))));
        }
    } while (!(dec16(menu_work) & 0x8000));
}
