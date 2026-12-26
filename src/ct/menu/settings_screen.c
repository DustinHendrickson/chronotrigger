/* The settings screen: drawing and leaving it, and what the pad does on it from step to step. */
#include "ct.h"

/* The records of what goes to video memory (bank C2) and the window lists (bank FF). */
enum {
    SEND_TEXT = VER(0xFBE3, 0xFCC2),
    SEND_WINDOWS = VER(0xFBFF, 0xFCDE),
    SEND_SCREEN = VER(0xFC4C, 0xFD2B),
    WINDOWS_SCREEN = VER(0xC19C, 0xBFDB),
    WINDOWS_SETTINGS = VER(0xC1B9, 0xBFF8),
    WINDOWS_CHOOSE = VER(0xC1F6, 0xC035)
};
/* Colours in bank FF, and the palettes of the menu's colours that they go to. */
enum { COLOURS_LOW = 0x9C70, COLOURS_LETTERS = 0xCBB4, COLOURS_SCREEN = VER(0xCBE4, 0xCA7E) };
#define PALETTE(n) (menu_colours + 0x20 * (n))
enum { CONFIRM = 0x80, CANCEL = 0x40, PAD_LEFT = 0x02 };
enum { FIRST_GAUGE_PLACE = 0x0C, BUTTONS = 9 };
/* The steps of the screen. */
enum { STEP_LINES = 1 };

/*
 * @routine C2:BF3D MenuSettingsStart
 * WHAT IT DOES: First step of the settings screen: it gets the cursor.
 * HOW: A sound, on to the next step, and the screen is made ready.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSettingsStart(void)
{
    (void)MenuCursorSound(0);
    inc8(menu_step);
    MenuSettingsOpen();
}

/*
 * @routine C2:BF45 MenuSettingsStep
 * WHAT IT DOES: Second step of the settings screen: the cursor goes over the settings and changes them.
 * HOW: The line under the cursor does its own work. Cancel leaves only when no speed and no window colour
 * is being chosen; then the settings are packed into the bytes that are saved.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSettingsStep(void)
{
    u8 before;

    wr8(line_table_marks, 0x5D);
    (void)MenuReadButtons(0, 0);
    if (rd8(menu_buttons) & CANCEL) {
        u8 speeds = rd8(speed_chosen_or_song_before);

        if ((speeds | rd8(colour_chosen_or_song_changed)) == 0) {
            MenuPackSettings();
            MenuBackToMain();
            return;
        }
    }
    MenuSettingsLine();
    before = rd8(cursor_before);
    if (before != rd8(menu_cursor)) {
        (void)MenuCursorSound(0);
    }
}

/*
 * @routine C2:BF6D MenuSettingsButtonsStep
 * WHAT IT DOES: Third step of the settings screen: the player's own buttons are given to the commands.
 * HOW: Left keeps the layout and goes back to the settings, cancel goes back without keeping it; all else
 * is for the buttons.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSettingsButtonsStep(void)
{
    (void)MenuReadButtons(0, 0);
    if (rd8(pressed_directions) & PAD_LEFT) {
        move_up(button_settings_field, screen_work, BUTTONS);
    } else if (!(rd8(menu_buttons) & CANCEL)) {
        MenuButtonsStep();
        return;
    }
    (void)MenuCursorSound(0);
    wr8(menu_cursor, rd8(tech_cursor));
    dec8(menu_step);
    MenuButtonsShow();
    (void)MenuQueueTransfer(SEND_TEXT);
}

/*
 * @routine C2:BF9F MenuSettingsGaugeStep
 * WHAT IT DOES: Fourth step of the settings screen: choosing how the battle gauge looks.
 * HOW: The setting follows the cursor. Confirm and cancel both go back to the settings.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSettingsGaugeStep(void)
{
    (void)MenuReadButtons(0, 0);
    if (rd8(menu_buttons) & (CONFIRM | CANCEL)) {
        wr8(gauge_chosen_or_order_place, 0);
        wr8(menu_cursor, rd8(tech_cursor));
        wr8(menu_step, STEP_LINES);
        (void)MenuCursorSound(0);
    } else {
        u8 place = rd8(menu_cursor);

        if (place != rd8(cursor_before)) {
            wr8(setting_5, (u8)(place - FIRST_GAUGE_PLACE));
            MenuSettingsExplain();
            MenuSettingsMarkGauge();
            (void)MenuQueueTransfer(SEND_TEXT);
            (void)MenuCursorSound(0);
        }
    }
}

/*
 * @routine C2:BFD4 MenuSettingsLine
 * WHAT IT DOES: Lets the line of the settings screen that the cursor is on do its work, and shows all
 * settings.
 * HOW: A table has a routine for each line. The bottom line says what the setting is and how it stands.
 * WAITS: no.
 * Entry: the cursor at $54. Exit: nothing.
 */
void MenuSettingsLine(void)
{
    u8 line = rd8(menu_cursor);

    wr8(tech_cursor, line);
    MenuSettingLineTable((u8)(line << 1));
    wr8(list_scroll_first, rd8(tech_cursor));
    MenuSettingsExplain();
    MenuSettingsMark();
    (void)MenuQueueTransfer(SEND_TEXT);
    if (rd8(menu_buttons) & CONFIRM) {
        (void)MenuCursorSound(0);
    }
}

/*
 * @routine C2:C2FF MenuSettingsDraw
 * WHAT IT DOES: Draws the settings screen when it is chosen in the menu's list.
 * HOW: The bottom line is emptied, the settings are copied to where the screen works with them, then the
 * windows, the marks of all settings, the chosen speeds, colour and gauge, the buttons and the colours.
 * WAITS: one frame.
 * Entry: nothing. Exit: nothing.
 */
void MenuSettingsDraw(void)
{
    inc8(menu_tasks + 25);
    (void)MenuCommandsRun(WINDOWS_SCREEN);
    wr16(text_lines_map + 68, 0x21FF);
    move_up(text_lines_map + 68 + 2, text_lines_map + 68, 0x1A);
    wr16(text_lines_map + 92, 0x21FB);
    move_up(text_lines_map + 92 + 2, text_lines_map + 92, 2);
    (void)MenuQueueTransfer(SEND_SCREEN);
    MenuSettingsCopy();
    MenuTaskPause_a16x16();
    (void)MenuCommandsRun(WINDOWS_SETTINGS);
    MenuSettingsMark();
    MenuSettingsMarkNumbers();
    MenuSettingsMarkGauge();
    MenuButtonsWrite();
    move_up(PALETTE(3), AT(0xFF, COLOURS_LOW), 8);
    move_up(PALETTE(3) + 8, AT(0xFF, COLOURS_LOW), 8);
#if !JP
    move_up(PALETTE(1) + 0x10, AT(0xFF, COLOURS_LETTERS), 8);
#endif
    move_up(PALETTE(5), AT(0xFF, COLOURS_SCREEN), 0x30);
    MenuBuildWindowShading();
    wr8(line_table_marks, 0x1C);
    MenuHideSprites();
    (void)MenuQueueTransfer(SEND_TEXT);
    (void)MenuQueueTransfer(SEND_WINDOWS);
}

/*
 * @routine C2:C397 MenuSettingsClose
 * WHAT IT DOES: Takes the settings screen's own things away when the menu's list gets the cursor again.
 * HOW: Only the picture that stands for the setting has to go: four tiles.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSettingsClose(void)
{
    wr8(line_table_marks, 0x1C);
    wr16(layer_1_map + 1606, 0);
    wr16(layer_1_map + 1608, 0);
    wr16(layer_1_map + 1670, 0);
    wr16(layer_1_map + 1672, 0);
    (void)MenuQueueTransfer(SEND_TEXT);
}

/*
 * @routine C2:C3B5 MenuSettingsOpen
 * WHAT IT DOES: Gives the cursor to the settings screen.
 * HOW: The cursor goes to the line it was on last. The number of the text shown is forgotten, so that it is
 * written again. Ends with the cursor's sprite.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSettingsOpen(void)
{
    u8 line = rd8(tech_cursor);

    wr8(menu_cursor, line);
    wr8(menu_cursor + 1, line);
    (void)MenuCommandsRun(WINDOWS_CHOOSE);
    wr16(layer_3_scroll_down, 0x0189);
    wr16(help_text_shown, 0xFFFF);
    inc8(palettes_changed);
    (void)MenuQueueTransfer(SEND_TEXT);
    (void)MenuQueueTransfer(SEND_WINDOWS);
    MenuCursorShow();
}
