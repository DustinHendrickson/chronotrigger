/* The settings themselves: what each line of the settings screen changes, and how the choices are
   shown. */
#include "ct.h"

enum { CONFIRM = 0x80, CANCEL = 0x40 };
enum { PAD_RIGHT = 0x01, PAD_LEFT = 0x02 };
/* Places of the cursor. */
enum { LINE_CURSOR_OF_ITEMS = 0x03, LINE_SPEEDS = 0x05, LINE_BUTTONS = 0x08, LINE_GAUGE_SPEED = 0x0A,
       PLACE_GAUGE = 0x0C, PLACE_BUTTONS = 0x0F };
enum { STEP_GAUGE = 3, BUTTONS = 9, SETTINGS = 10 };
/* The record that sends the tiles of the window's pattern (bank C2). */
enum { SEND_PATTERN = VER(0xC548, 0xC61A) };

/* Confirm turns a setting with two choices round, in the menu's copy and on the screen. */
static void switch_setting(u32 setting, u32 shown)
{
    u8 value;

    if (!(rd8(menu_buttons) & CONFIRM)) {
        return;
    }
    value = (u8)(rd8(setting) + 1) & 1;
    wr8(setting, value);
    wr8(shown, value);
}

/* While one of the two speeds is chosen: confirm and cancel go back to their line. */
static void leave_speeds(void)
{
    if (rd8(menu_buttons) & (CONFIRM | CANCEL)) {
        wr8(menu_cursor, LINE_SPEEDS);
        wr8(tech_cursor, LINE_SPEEDS);
        wr8(speed_chosen_or_song_before, 0);
    }
}

/*
 * @routine C2:C017 MenuSettingStereo
 * WHAT IT DOES: The settings screen's line for stereo or mono sound.
 * HOW: Confirm switches, and the sound program is told at once.
 * WAITS: no.
 * Entry: the buttons at $0D1D. Exit: nothing.
 */
void MenuSettingStereo(void)
{
    u8 value;

    if (!(rd8(menu_buttons) & CONFIRM)) {
        return;
    }
    value = (u8)(rd8(setting_1) + 1) & 1;
    wr8(setting_1, value);
    wr8(settings_shown_or_letter_row, value);
    wr8(sound_command, 0xF3);
    wr8(sound_value_1, rd8(setting_1));
    SoundDoorRequest();
}

/*
 * @routine C2:C038 MenuSettingMenuCursor
 * WHAT IT DOES: The settings screen's line that says whether the menu keeps its cursor's places.
 * HOW: Confirm switches.
 * WAITS: no.
 * Entry: the buttons at $0D1D. Exit: nothing.
 */
void MenuSettingMenuCursor(void)
{
    switch_setting(setting_cursors_kept, setting_shown_or_movable_active);
}

/*
 * @routine C2:C04A MenuSettingBattleCursor
 * WHAT IT DOES: The settings screen's line that says whether battles keep the cursor's place.
 * HOW: Confirm switches.
 * WAITS: no.
 * Entry: the buttons at $0D1D. Exit: nothing.
 */
void MenuSettingBattleCursor(void)
{
    switch_setting(setting_8, save_wave_place);
}

/*
 * @routine C2:C05C MenuSettingSkillCursor
 * WHAT IT DOES: The settings screen's line that says whether battles keep the cursor's place on techs and
 * items.
 * HOW: Confirm switches.
 * WAITS: no.
 * Entry: the buttons at $0D1D. Exit: nothing.
 */
void MenuSettingSkillCursor(void)
{
    switch_setting(setting_9, save_wave_turns);
}

/*
 * @routine C2:C06E MenuSettingBattleMode
 * WHAT IT DOES: The settings screen's line for the battle mode: waiting or active.
 * HOW: Confirm switches.
 * WAITS: no.
 * Entry: the buttons at $0D1D. Exit: nothing.
 */
void MenuSettingBattleMode(void)
{
    switch_setting(setting_4, setting_shown_or_movable_reserve);
}

/*
 * @routine C2:C080 MenuSettingGauge
 * WHAT IT DOES: The settings screen's line for the battle gauge: confirm goes on to its choices.
 * HOW: The cursor goes to the choice that is set, and the screen to the step of its own that the gauge has.
 * WAITS: no.
 * Entry: the buttons at $0D1D. Exit: nothing.
 */
void MenuSettingGauge(void)
{
    if (!(rd8(menu_buttons) & CONFIRM)) {
        return;
    }
    wr8(menu_cursor, (u8)(rd8(setting_5) + PLACE_GAUGE));
    inc8(gauge_chosen_or_order_place);
    wr8(menu_step, STEP_GAUGE);
}

/*
 * @routine C2:C095 MenuSettingExplanations
 * WHAT IT DOES: The settings screen's line that says whether battles explain techs and items.
 * HOW: Confirm switches.
 * WAITS: no.
 * Entry: the buttons at $0D1D. Exit: nothing.
 */
void MenuSettingExplanations(void)
{
    switch_setting(setting_10, setting_shown_or_line_table);
}

/*
 * @routine C2:C0A7 MenuSettingSpeeds
 * WHAT IT DOES: The settings screen's line for the battle's speeds: confirm goes on to the two of them.
 * HOW: The cursor goes to the first one; $0F0E keeps cancel from leaving the screen.
 * WAITS: no.
 * Entry: the buttons at $0D1D. Exit: nothing.
 */
void MenuSettingSpeeds(void)
{
    if (!(rd8(menu_buttons) & CONFIRM)) {
        return;
    }
    wr8(menu_cursor, LINE_GAUGE_SPEED);
    wr8(tech_cursor, LINE_GAUGE_SPEED);
    wr8(speed_chosen_or_song_before, 1);
}

/*
 * @routine C2:C0B9 MenuSettingGaugeSpeed
 * WHAT IT DOES: The choice of how fast the battle gauge fills.
 * HOW: Left and right change it; confirm and cancel go back to the settings.
 * WAITS: no.
 * Entry: the buttons at $0D1D. Exit: nothing.
 */
void MenuSettingGaugeSpeed(void)
{
    MenuSettingOneOfEight(PTR(setting_6));
    leave_speeds();
}

/*
 * @routine C2:C0D1 MenuSettingMessageSpeed
 * WHAT IT DOES: The choice of how long the messages in battle stay.
 * HOW: Left and right change it; confirm and cancel go back to the settings.
 * WAITS: no.
 * Entry: the buttons at $0D1D. Exit: nothing.
 */
void MenuSettingMessageSpeed(void)
{
    MenuSettingOneOfEight(PTR(setting_11));
    leave_speeds();
}

/*
 * @routine C2:C0E9 MenuSettingButtons
 * WHAT IT DOES: The settings screen's line for the control pad: the standard buttons or the player's own.
 * HOW: Confirm switches. When the own ones get chosen, or with right while they are, the cursor goes on to
 * the buttons and a copy of the layout is made to work on. Right with the standard ones moves to the line
 * beside.
 * WAITS: no.
 * Entry: the buttons at $0D1D and $5A. Exit: nothing.
 */
void MenuSettingButtons(void)
{
    bool own = false;

    if (rd8(menu_buttons) & CONFIRM) {
        u8 value = (u8)(rd8(setting_2) + 1) & 1;

        wr8(setting_2, value);
        wr8(setting_shown_or_letter_line, value);
        own = value != 0;
    } else if (rd8(list_scroll_first) == LINE_BUTTONS && (rd8(pressed_directions) & PAD_RIGHT)) {
        own = rd8(setting_2) != 0;
        if (!own) {
            wr8(menu_cursor, LINE_CURSOR_OF_ITEMS);
            wr8(tech_cursor, LINE_CURSOR_OF_ITEMS);
        }
    }
    if (own) {
        wr8(menu_cursor, PLACE_BUTTONS);
        inc8(menu_step);
        move_up(screen_work, button_settings_field, BUTTONS);
    }
    MenuButtonsShow();
}

/*
 * @routine C2:C12C MenuSettingWindowColour
 * WHAT IT DOES: The settings screen's line for the window colour.
 * HOW: Confirm and cancel both begin and end the choosing, and the cursor's place on the line changes with
 * it. While it goes on, left and right change the colour and the windows get it at once.
 * WAITS: no.
 * Entry: the buttons at $0D1D. Exit: nothing.
 */
void MenuSettingWindowColour(void)
{
    if (rd8(colour_chosen_or_song_changed) != 0) {
        MenuSettingOneOfEight(PTR(window_design_chosen));
        wr16(frame_first_tile, 0x0010);
        MenuSettingsLoadWindow();
    }
    if (rd8(menu_buttons) & (CONFIRM | CANCEL)) {
        u8 choosing = rd8(colour_chosen_or_song_changed) ^ 1;

        wr8(colour_chosen_or_song_changed, choosing);
        wr16(button_setting_place, choosing != 0 ? 0x3788 : 0x3B38);
        (void)MenuCursorSound(0);
    }
    wr8(cursor_stays, rd8(colour_chosen_or_song_changed));
}

/*
 * @routine C2:C164 MenuSettingOneOfEight
 * WHAT IT DOES: Changes a setting with eight choices by left and right.
 * HOW: Goes round at both ends. The marks are drawn again.
 * WAITS: no.
 * Entry: X is the setting's address; the direction at $5A. Exit: nothing.
 */
void MenuSettingOneOfEight(u16 x)
{
    u8 value = rd8(menu_work + x);
    u8 direction = rd8(pressed_directions) & (PAD_RIGHT | PAD_LEFT);

    if (direction == 0) {
        return;
    }
    if (direction & PAD_RIGHT) {
        value++;
    } else {
        value--;
    }
    wr8(menu_work + x, value & 7);
    MenuSettingsMarkNumbers();
    (void)MenuCursorSound(0);
}

/*
 * @routine C2:C3E4 MenuSettingsMark
 * WHAT IT DOES: Draws the mark at each setting that says whether it is on.
 * HOW: A mark is four tiles. A table has their places, another one which settings are the other way round:
 * only the first, where 0 is stereo.
 * WAITS: no.
 * Entry: the settings as shown at $0F09. Exit: nothing.
 */
void MenuSettingsMark(void)
{
    enum { MARK_TILES = VER(0x1530, 0x1510) };

    wr16(menu_work, SETTINGS - 1);
    do {
        u16 place = rd16(setting_mark_places + (u16)(rd16(menu_work) << 1));
        u16 setting = rd16(menu_work);
        u16 on = rd16(setting_mark_turned + setting);
        u16 tile;

        on = (on ^ rd16(settings_shown_or_letter_row + setting)) & 1;
        tile = (u16)(MARK_TILES + 4 * on);
        wr16(menu_work + place, tile);
        wr16(menu_work + 2 + place, (u16)(tile + 1));
        wr16(row_below_or_product_middle + place, (u16)(tile + 2));
        wr16(tile_row_below_second + place, (u16)(tile + 3));
    } while (!(dec16(menu_work) & 0x8000));
}

/*
 * @routine C2:C43A MenuSettingsCopy
 * WHAT IT DOES: Copies the ten settings to where the marks are drawn from.
 * HOW: Three of them have more than two choices. Their places are cleared: there it stands whether the
 * gauge, a speed or the window colour is being chosen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSettingsCopy(void)
{
    move_up(settings_shown_or_letter_row, setting_1, SETTINGS);
    wr8(gauge_chosen_or_order_place, 0);
    wr8(speed_chosen_or_song_before, 0);
    wr8(colour_chosen_or_song_changed, 0);
}

/*
 * @routine C2:C456 MenuSettingsMarkNumbers
 * WHAT IT DOES: Marks the chosen one of eight at the gauge's speed, the messages' speed and the window
 * colour.
 * HOW: The same three times; the last one goes on into the routine for one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSettingsMarkNumbers(void)
{
    wr16(tile_map_place, 0x2EA6);
    wr16(menu_work, rd16(setting_6));
    MenuSettingsMarkOneOfEight();
    wr16(tile_map_place, 0x2F66);
    wr16(menu_work, rd16(setting_11));
    MenuSettingsMarkOneOfEight();
    wr16(tile_map_place, 0x2FE6);
    wr16(menu_work, rd16(window_design_chosen));
    MenuSettingsMarkOneOfEight();
}

/*
 * @routine C2:C47A MenuSettingsMarkOneOfEight
 * WHAT IT DOES: Marks one of eight choices in a line.
 * HOW: The eight letters get the plain colours of a choice, then the chosen one that of plain text.
 * WAITS: no.
 * Entry: the choice at $00, the place in the map at $61. Exit: nothing.
 */
void MenuSettingsMarkOneOfEight(void)
{
    u16 place;

    MenuTextLineAttributes(0x0C08);
    place = (u16)((rd16(menu_work) & 7) << 1);
    place = (u16)(place + rd16(tile_map_place));
    wr16(tile_map_place, place);
    MenuTextLineAttributes(0x0001);
}

/*
 * @routine C2:C495 MenuSettingsMarkGauge
 * WHAT IT DOES: Marks how the battle gauge is set.
 * HOW: The choices are three letters wide.
 * WAITS: no.
 * Entry: the setting at $0D8A. Exit: nothing.
 */
void MenuSettingsMarkGauge(void)
{
    enum { FIRST = VER(0x3064, 0x3066) };
    u16 choice, place;

    wr16(tile_map_place, FIRST);
    MenuTextLineAttributes(VER(0x0C09, 0x0C08));
    choice = (u16)((rd16(setting_5) & 3) << 1);
    wr16(menu_work, choice);
    place = (u16)((choice << 1) + rd16(menu_work));
    wr16(tile_map_place, (u16)(place + FIRST));
    MenuTextLineAttributes(0x0003);
}

/*
 * @routine C2:C4BC MenuSettingsExplain
 * WHAT IT DOES: Shows what the line under the cursor is about: its picture, its name and how it is set.
 * HOW: The picture is four tiles from a table. Two more tables have the setting that belongs to the line
 * and the text of its first choice; a task writes the texts.
 * WAITS: no.
 * Entry: the line at $0417. Exit: nothing.
 */
void MenuSettingsExplain(void)
{
    u16 tile;
    u8 line, choice;

    tile = rd16(setting_picture_tiles + ((rd16(tech_cursor) & 0x00FF) << 1));
    wr16(layer_1_map + 1606, tile);
    wr16(layer_1_map + 1608, (u16)(tile + 1));
    wr16(layer_1_map + 1670, (u16)(tile + 2));
    wr16(layer_1_map + 1672, (u16)(tile + 3));
    line = rd8(tech_cursor);
    wr8(setting_name_text, line);
    choice = rd8(setting_1 + rd8(setting_of_line + line));
    wr8(setting_choice_text, (u8)(choice + rd8(setting_first_texts + line)));
    MenuSettingTextShow();
}

/*
 * @routine C2:C511 MenuSettingsLoadWindow
 * WHAT IT DOES: Loads the pattern and the colours of the windows for the chosen window colour.
 * HOW: Each pattern has 640 bytes; one byte more is copied. The tiles get their shadow, go to video memory
 * in the next frame, and the colours follow.
 * WAITS: no.
 * Entry: the choice at $0D8C, the tiles' first colours at $0D47. Exit: nothing.
 */
void MenuSettingsLoadWindow(void)
{
    enum { PATTERNS = 0x9E10, PATTERN_BYTES = 0x0280, TILES = 0x8800 };
    u16 colour;

    wr16(menu_work_block, 0x3DC0);
    colour = (rd16(setting_6) & 0x0700) >> 8;
    move_up(AT(0x7E, TILES), AT(0xFF, PATTERNS + colour * PATTERN_BYTES), PATTERN_BYTES + 1);
    MenuFillFourthPlane(TILES, 0x0014);
    (void)MenuQueueTransfer(SEND_PATTERN);
    MenuWindowDesignColours();
}
