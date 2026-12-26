/* The screen at the start of the game: choosing a saved game or a new one, a new game with a finished
   game's things, and deleting a saved game. */
#include "ct.h"

/* The records of what goes to video memory (bank C2) and the window lists (bank FF). */
enum {
    SEND_ALL_TEXT = VER(0xFBCE, 0xFCAD),
    SEND_PARTY = VER(0xFBDC, 0xFCBB),
    SEND_LOWER_TEXT = VER(0xFBEA, 0xFCC9),
    SEND_ALL_WINDOWS = VER(0xFBF8, 0xFCD7),
    SEND_WINDOWS = VER(0xFBFF, 0xFCDE),
    SEND_UPPER_WINDOWS = VER(0xFC0D, 0xFCEC),
    SEND_ALL_TITLES = VER(0xFC14, 0xFCF3),
    SEND_TITLES = VER(0xFC1B, 0xFCFA),
    SEND_SLOTS = VER(0xFC29, 0xFD08),
    SEND_CHAPTERS = VER(0xFC53, 0xFD32),
    WINDOWS_SLOTS = VER(0xC0ED, 0xBF2C),
    WINDOWS_FILES = VER(0xC322, 0xC161),
    WINDOWS_SECOND_KIND = VER(0xC36B, 0xC1AA),
    WINDOWS_DELETE = VER(0xC391, 0xC1DA),
    WINDOWS_DELETE_DONE = VER(0xC191, 0xBFD0)
};
/* Colours in bank FF, and the palettes of the menu's colours that they go to. */
enum { COLOURS_SAVE = VER(0xCC74, 0xCB0E), COLOURS_FILES = VER(0xCE30, 0xCC8A) };
#define PALETTE(n) (menu_colours + 0x20 * (n))
enum { CONFIRM = 0x80, CANCEL = 0x40, PAGE_BUTTONS = 0x03, PAD_UP = 0x08, PAD_LEFT_RIGHT = 0x03 };
enum { SLOTS = 3, PLACE_NEW_GAME = 3 };
/* The cursor's column at the fourth place: for a new game, or for one with a finished game's things. */
enum { COLUMN_NEW_GAME = 0x08, COLUMN_NEW_GAME_PLUS = 0x78 };

/* The cursor's sound if it has moved. */
static void moved_sound(void)
{
    u8 before = rd8(cursor_before);

    if (before != rd8(menu_cursor)) {
        (void)MenuCursorSound(0);
    }
}

/*
 * @routine C2:E613 MenuFileStart
 * WHAT IT DOES: First step of the screen for choosing a game: draws it and lights it up.
 * HOW: Goes on to the next step.
 * WAITS: only in what it calls.
 * Entry: nothing. Exit: nothing.
 */
void MenuFileStart(void)
{
    MenuFileDraw();
    inc8(menu_step);
    MenuStartFadeIn();
}

/*
 * @routine C2:E61B MenuFileStep
 * WHAT IT DOES: Second step of the screen for choosing a game.
 * HOW: The two shoulder buttons alone on a saved game ask whether to delete it. Confirm loads a saved game,
 * or begins a new one; at "New Game +" the finished game is chosen in a step of its own.
 * WAITS: only in what it calls.
 * Entry: nothing. Exit: nothing.
 */
void MenuFileStep(void)
{
    enum { BOTH_SHOULDERS = 0x30, STEP_DELETE = 3 };
    u8 place;

    if (rd8(second_pad + 1) == BOTH_SHOULDERS && rd8(menu_cursor) < SLOTS) {
        wr8(menu_step, STEP_DELETE);
        (void)MenuCursorSound(0);
        MenuFileDeleteAsk(false);
        return;
    }
    (void)MenuReadButtons(0, 0);
    if (!(rd8(menu_buttons) & CONFIRM)) {
        MenuFileShow();
        moved_sound();
        return;
    }
    (void)MenuCursorSound(0);
    place = rd8(menu_cursor);
    if (place < SLOTS) {
        wr8(save_slot, place);
        wr8(last_save_slot, place);
        MenuSaveRead();
        MenuFileBegin();
        return;
    }
    (void)MenuNewGameMemory();
    wr8(game_in_memory, 1);
    wr8(rounds_finished, rd8(saved_rounds));
    if (rd8(saved_new_game_plus) == 0 || rd8(new_game_column) != COLUMN_NEW_GAME_PLUS) {
        MenuFileBeginNew();
        return;
    }
    wr8(new_game_allowed, 0);
    MenuFileAskFinished();
    inc8(menu_step);
}

/*
 * @routine C2:E683 MenuFileBeginNew
 * WHAT IT DOES: Begins a new game.
 * HOW: The first slot without a game becomes the one the save screen will offer, or the first of all. Goes
 * on into starting the game.
 * WAITS: only in what it calls.
 * Entry: nothing. Exit: it does not come back.
 */
void MenuFileBeginNew(void)
{
    u8 slot = 0;

    while (rd8(save_slots_used + slot) != 0) {
        slot++;
        if (slot >= SLOTS) {
            slot = 0;
            break;
        }
    }
    wr8(last_save_slot, slot);
    MenuFileBegin();
}

/*
 * @routine C2:E694 MenuFileBegin
 * WHAT IT DOES: Starts the game that was loaded or made.
 * HOW: The sound program is told whether the player wants stereo, then the menu gives way to the game.
 * WAITS: only in what it calls.
 * Entry: nothing. Exit: it does not come back.
 */
void MenuFileBegin(void)
{
    wr8(sound_command, 0xF3);
    wr8(sound_value_1, rd8(game_settings) & 0x08);
    SoundDoorRequest();
    wr8(new_game_number, rd8(menu_frame_count));
    MenuLeaveToGame();
}

/*
 * @routine C2:E6AE MenuFileFinishedStep
 * WHAT IT DOES: The step in which a finished game is chosen, for a new game with its things.
 * HOW: Confirm loads what is kept of it and starts; cancel goes back to choosing a game and takes the
 * question away.
 * WAITS: only in what it calls.
 * Entry: nothing. Exit: nothing.
 */
void MenuFileFinishedStep(void)
{
    u8 buttons;

    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (buttons & CONFIRM) {
        u8 place;

        (void)MenuCursorSound(0);
        place = rd8(menu_cursor);
        if (place >= SLOTS) {
            MenuFileBeginNew();
            return;
        }
        wr8(save_slot, place);
        wr8(last_save_slot, place);
        MenuSaveReadNewGame();
        MenuFileBegin();
        return;
    }
    if (buttons & CANCEL) {
        (void)MenuCursorSound(0);
        dec8(menu_step);
        dec8(new_game_allowed);
        wr8(menu_cursor, PLACE_NEW_GAME);
        wr16(text_lines_map + 1216, 0);
        move_up(text_lines_map + 1216 + 2, text_lines_map + 1216, 0xFE);
        wr16(finished_game_asked, 0);
        (void)MenuQueueTransfer(SEND_TITLES);
        return;
    }
    MenuFileShow();
    moved_sound();
}

/*
 * @routine C2:E705 MenuFileDeleteStep
 * WHAT IT DOES: The step with the question whether a saved game is to be deleted.
 * HOW: The first answer deletes it, the other one and cancel do not. Then it goes back to choosing a game.
 * WAITS: only in what it calls.
 * Entry: nothing. Exit: nothing.
 */
void MenuFileDeleteStep(void)
{
    enum { ANSWER_YES = 4, ANSWER_NO = 5, STEP_FILES = 1 };
    u8 buttons;

    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (!(buttons & (CONFIRM | CANCEL))) {
        moved_sound();
        return;
    }
    if (!(buttons & CONFIRM)) {
        wr8(menu_cursor, ANSWER_NO);
    }
    (void)MenuCommandsRun(WINDOWS_DELETE_DONE);
    if (rd8(menu_cursor) == ANSWER_YES) {
        MenuFileDelete();
    }
    wr8(line_table_marks, 0x5B);
    wr8(menu_cursor, rd8(screen_work));
    wr8(menu_step, STEP_FILES);
    (void)MenuCursorSound(0);
    (void)MenuQueueTransfer(SEND_UPPER_WINDOWS);
}

/*
 * @routine C2:E743 MenuFileShow
 * WHAT IT DOES: Keeps the cursor on the slots with a game and the new game, and shows what the slot under
 * it holds.
 * HOW: Goes on in the direction pressed until there is something. At the fourth place left and right change
 * between the new game and the one with a finished game's things, once a game has been finished. The rest
 * is as on the save screen.
 * WAITS: only in what it calls.
 * Entry: the cursor at $54, the direction at $5A. Exit: the slot at $79.
 */
void MenuFileShow(void)
{
    enum { TITLE_BYTES = VER(0x12, 0x0E), PARTY_BYTES = 0x0240, LINE_BYTES = 0x40 };
    u8 place;

    for (;;) {
        place = rd8(menu_cursor);
        if (rd8(save_slots_used + place) != 0) {
            break;
        }
        if (rd8(pressed_directions) & PAD_UP) {
            place--;
        } else {
            place++;
        }
        wr8(menu_cursor, place & 3);
    }
    if (rd8(saved_new_game_plus) != 0 && rd8(menu_cursor) == PLACE_NEW_GAME
        && (rd8(pressed_directions) & PAD_LEFT_RIGHT)) {
        wr8(new_game_column, rd8(new_game_column) ^ (COLUMN_NEW_GAME ^ COLUMN_NEW_GAME_PLUS));
        (void)MenuCursorSound(0);
    }
    place = rd8(menu_cursor);
    wr8(save_slot, place);
    wr8(list_scroll_first, (u8)(place + 1) & 3);
    MenuSaveMarkSlot();
    wr16(layer_1_map + 1024, 0);
    move_up(layer_1_map + 1024 + 2, layer_1_map + 1024, PARTY_BYTES - 2);
    move_up(VER(text_lines_map + 1096, text_lines_map + 1100), layer_1_map + 1024, TITLE_BYTES);
    move_up(VER(text_lines_map + 1096, text_lines_map + 1100) + LINE_BYTES, layer_1_map + 1024 + TITLE_BYTES,
        TITLE_BYTES);
    MenuSlotParty();
    (void)MenuQueueTransfer(SEND_PARTY);
    (void)MenuQueueTransfer(SEND_UPPER_WINDOWS);
    (void)MenuQueueTransfer(SEND_SLOTS);
}

/*
 * @routine C2:E7C3 MenuFileDraw
 * WHAT IT DOES: Draws the screen for choosing a game.
 * HOW: The slots as on the save screen, with the cursor on the one saved last, or on the new game if there
 * is none. A second choice beside the new game is only drawn once a game has been finished.
 * WAITS: only in what it calls.
 * Entry: nothing. Exit: nothing.
 */
void MenuFileDraw(void)
{
    u8 good;

    (void)MenuCommandsRun(WINDOWS_SLOTS);
    MenuSlotsDraw();
    wr8(save_slot, rd8(saved_last_slot));
    good = rd8(save_slots_used);
    good |= rd8(save_slots_used + 1);
    good |= rd8(save_slots_used + 2);
    if (good == 0) {
        wr8(save_slot, PLACE_NEW_GAME);
    }
    wr8(menu_cursor, rd8(save_slot));
    MenuSlotParty();
    wr8(letter_attributes, 0);
    (void)MenuCommandsRun(WINDOWS_FILES);
    MenuFileShow();
    MenuBuildWindowShading();
    if (rd8(saved_new_game_plus) != 0) {
        (void)MenuCommandsRun(WINDOWS_SECOND_KIND);
    }
    inc8(palettes_changed);
    wr8(line_table_marks, 0x1B);
    move_up(PALETTE(2), AT(0xFF, COLOURS_SAVE), 0x10);
    move_up(PALETTE(7), AT(0xFF, COLOURS_FILES), 0x20);
    (void)MenuQueueTransfer(SEND_CHAPTERS);
    (void)MenuQueueTransfer(SEND_ALL_TEXT);
    (void)MenuQueueTransfer(SEND_ALL_WINDOWS);
    (void)MenuQueueTransfer(SEND_ALL_TITLES);
}

/*
 * @routine C2:E841 MenuFileAskFinished
 * WHAT IT DOES: Writes the question which game's things the new game is to start with.
 * HOW: In the US version the text is drawn with its own letters and gets its place in the map here; in the
 * Japanese version it is a window list.
 * WAITS: no.
 * Entry: nothing. Exit: $0D84 is not 0 while the question stands there.
 */
void MenuFileAskFinished(void)
{
#if !JP
    enum { MENU_TEXTS = 0xCF3B, WHICH_DATA = 3, SEND_QUESTION = 0xE88A };

    inc8(finished_game_asked);
    wr8(text_number, WHICH_DATA);
    wr16(help_line, 0x5E00);
    wr16(text_list_pointer, MENU_TEXTS);
    wr8(text_list_bank, 0xFF);
    MenuTextDraw();
    (void)MenuTextTilesPlaceIn(0x3021, 0x52C8, 8);
    (void)MenuTextTilesPlaceIn(0x3062, 0x5348, 9);
    (void)MenuQueueTransfer(SEND_QUESTION);
#else
    enum { WINDOWS_WHICH_DATA = 0xC1D0 };

    (void)MenuCommandsRun(WINDOWS_WHICH_DATA);
    inc16(finished_game_asked);
#endif
    (void)MenuQueueTransfer(SEND_TITLES);
}

/*
 * @routine C2:E891 MenuFileDeleteAsk
 * WHAT IT DOES: Shows the question whether the saved game under the cursor is to be deleted.
 * HOW: The cursor goes to the first answer, its place on the slots is kept. The only caller has made sure
 * that the cursor is on a slot, which is what the carry says.
 * WAITS: no.
 * Entry: the carry set for no slot, the cursor at $54. Exit: the slot at $79.
 */
void MenuFileDeleteAsk(bool c)
{
    enum { FIRST_ANSWER = 4 };
    u8 slot = rd8(menu_cursor);

    wr8(save_slot, slot);
    if (c) {
        return;
    }
    wr8(screen_work, slot);
    wr8(menu_cursor, FIRST_ANSWER);
    wr8(line_table_marks, 0x7F);
    (void)MenuCommandsRun(WINDOWS_DELETE);
    (void)MenuQueueTransfer(SEND_LOWER_TEXT);
    (void)MenuQueueTransfer(SEND_WINDOWS);
}

/*
 * @routine C2:E8B7 MenuFileDelete
 * WHAT IT DOES: Deletes a saved game.
 * HOW: One byte of the slot's mark in the cartridge is written over, so the slot does not count any more.
 * Without any game left the choice of a finished game's things goes away too. The slot is drawn with "no
 * data" in a plain window.
 * WAITS: one frame.
 * Entry: the slot at $79. Exit: nothing.
 */
void MenuFileDelete(void)
{
    enum { SLOT_NUMBER = 0x0300, CHAPTER_LETTERS = 0x7000, CHAPTER_BYTES = 0x0200, CHAPTER_TILES = 0x7900 };
    u16 slot, letters;
    u8 good;

    slot = rd8(save_slot);
    wr8(save_slots_used + slot, 0);
    wr8(save_slot_colours + slot, 0);
    good = (u8)(rd8(save_slot) << 1);
    wr8(saved_marks + good, good);
    wr8(menu_work_block + 4, 0x7E);
    good = rd8(save_slots_used);
    good |= rd8(save_slots_used + 1);
    good |= rd8(save_slots_used + 2);
    if (good == 0) {
        wr8(saved_new_game_plus, 0);
        wr8(new_game_column, COLUMN_NEW_GAME);
    }
    wr16(menu_work_block + 5, CHAPTER_BYTES);
    slot = rd16(member_is_waiting) & SLOT_NUMBER;
    wr16(menu_work, slot);
    letters = (u16)((slot << 1) + CHAPTER_LETTERS);
    wr16(menu_work_block + 2, letters);
    wr16(menu_work_block, (u16)(CHAPTER_TILES + rd16(menu_work)));
#if !JP
    MenuSlotNoData();
    MenuTaskPause_a16x16();
    MenuQueueTransferFromRam(PTR(menu_work_block));
    MenuSlotWindow();
#else
    wr16(menu_work + letters, 0);
    move_up(AT(0x7E, letters + 2), AT(0x7E, letters), CHAPTER_BYTES - 2);
    MenuSlotNumber();
    MenuQueueTransferFromRam(PTR(menu_work_block));
    MenuTaskPause_a16x16();
    MenuSlotWindow();
    (void)MenuQueueTransfer(0xEA46);
#endif
}
