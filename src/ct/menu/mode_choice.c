/* The choice of the battle mode at the beginning of a new game, active or waiting: its screen, the cursor
   and the text about each mode. It comes before the screen for the first name. */
#include "ct.h"

/* The records of what goes to video memory (bank C2) and the window list (bank FF). */
enum {
    SEND_ALL_TEXT = VER(0xFBCE, 0xFCAD),
    SEND_ALL_WINDOWS = VER(0xFBF8, 0xFCD7),
    SEND_MODE_PICTURES = VER(0xFC61, 0xFD40),
    WINDOWS_MODE = VER(0xC429, 0xC272)
};
enum { MENU_TEXTS = VER(0xCF3B, 0xCD95) };  /* in bank FF; the second and the third are about the modes */
enum { CONFIRM = 0x80 };

/*
 * @routine C2:E236 MenuModeStep
 * WHAT IT DOES: The step of a new game in which the battle mode is chosen: active or waiting.
 * HOW: The cursor's text is shown while it moves. Confirm keeps the choice in the settings and fades out;
 * the name's screen comes next.
 * WAITS: for the fading.
 * Entry: Y is only handed on. Exit: nothing.
 */
void MenuModeStep(u8 y)
{
    enum { MODE_WAIT = 0x40, STEP_FADED = 3, TASKS = 0x74 };
    struct r_a16_x16_y16 pad = MenuReadButtons(0, y);
    struct r_a8_x8_y8 text = MenuModeExplain(LO(pad.x), LO(pad.y));
    struct r_x16_y16 stopped;

    if (!(rd8(menu_buttons) & CONFIRM)) {
        u8 before = rd8(cursor_before);

        if (before != rd8(menu_cursor)) {
            (void)MenuCursorSound(text.a);
        }
        return;
    }
    if (rd8(menu_cursor) & 1) {
        clear8(game_settings, MODE_WAIT);
    } else {
        set8(game_settings, MODE_WAIT);
    }
    wr8(menu_step, STEP_FADED);
    stopped = MenuTasksStop(TASKS, text.x);
    MenuFadeOut(stopped.x, W(HI(stopped.y), text.y));
}

/*
 * @routine C2:E576 MenuModeDraw
 * WHAT IT DOES: Draws the screen of a new game in which the battle mode is chosen.
 * HOW: The tiles come from the ROM, the last twelve with only half of their bytes there; then a window list
 * and the colours.
 * WAITS: only in what it calls.
 * Entry: nothing. Exit: nothing.
 */
void MenuModeDraw(void)
{
    enum { TILES = VER(0xF008, 0xE83C), COLOURS = VER(0xCE9A, 0xCCF4) };
    enum { WHOLE_BYTES = 0x0480, HALF_TILE = 0x10 };
    u16 from = TILES + WHOLE_BYTES, to = 0x3600 + WHOLE_BYTES;

    move_up(layer_1_map_right, AT(0xFF, TILES), WHOLE_BYTES);
    wr16(menu_work, 12);
    do {
        move_up(AT(0x7E, to), AT(0xFF, from), HALF_TILE);
        from = (u16)(from + HALF_TILE);
        to = (u16)(to + 2 * HALF_TILE);
    } while (dec16(menu_work) != 0);
    (void)MenuCommandsRun(WINDOWS_MODE);
    MenuBuildWindowShading();
    move_up(menu_colours + 128, AT(0xFF, COLOURS), 0x20);
    wr16(layer_3_scroll_down, 0x0001);
    inc8(palettes_changed);
    wr8(line_table_marks, 0x05);
    (void)MenuQueueTransfer(SEND_ALL_TEXT);
    (void)MenuQueueTransfer(SEND_ALL_WINDOWS);
    (void)MenuQueueTransfer(SEND_MODE_PICTURES);
}

/*
 * @routine C2:E5D3 MenuModeExplain
 * WHAT IT DOES: Shows the text about the battle mode the cursor is on.
 * HOW: A task writes it; nothing is done while the same text stands there.
 * WAITS: no.
 * Entry: X and Y are only handed on; the cursor at $54. Exit: A is the text's number, or what starting the
 * task left in the registers.
 */
struct r_a8_x8_y8 MenuModeExplain(u8 x, u8 y)
{
    struct r_a16_x8_y8 task;
    u8 text = (u8)(rd8(menu_cursor) + 1);

    if (text == rd8(help_text_shown)) {
        return (struct r_a8_x8_y8){ text, x, y };
    }
    wr8(help_text_shown, text);
    wr8(text_number, text);
    wr16(help_line, 0x5248);
    wr16(help_line_target, 0x6A20);
    wr16(text_list_pointer, MENU_TEXTS);
    wr8(text_list_bank, 0xFF);
    wr8(help_speed, 2);
    wr16(help_line_bytes, 0x0200);
    task = MenuHelpStart();
    return (struct r_a8_x8_y8){ LO(task.a), task.x, task.y };
}
