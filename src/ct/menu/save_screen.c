/* The screen for saving the game: its steps, the question before an old game is written over, and the
   mark at the slot the cursor is on. */
#include "ct.h"

/* The records of what goes to video memory (bank C2) and the window lists (bank FF). */
enum {
    SEND_TEXT = VER(0xFBE3, 0xFCC2),
    SEND_PARTY = VER(0xFBDC, 0xFCBB),
    SEND_WINDOWS = VER(0xFBFF, 0xFCDE),
    SEND_UPPER_WINDOWS = VER(0xFC0D, 0xFCEC),
    SEND_TITLES = VER(0xFC1B, 0xFCFA),
    SEND_SLOTS = VER(0xFC29, 0xFD08),
    SEND_CHAPTERS = VER(0xFC53, 0xFD32),
    SEND_SLOT_WINDOWS = VER(0xCF30, 0xCFC9),
    WINDOWS_SAVE = VER(0xC0ED, 0xBF2C),
    WINDOWS_CHOOSE = VER(0xC138, 0xBF77),
    WINDOWS_QUESTION = VER(0xC16F, 0xBFAE),
    WINDOWS_QUESTION_DONE = VER(0xC191, 0xBFD0)
};
/* Colours in bank FF, and the palettes of the menu's colours that they go to. */
enum { COLOURS_SAVE = VER(0xCC74, 0xCB0E) };
#define PALETTE(n) (menu_colours + 0x20 * (n))
enum { CONFIRM = 0x80, CANCEL = 0x40 };
/* The steps of the screen, and the cursor's place on the question's first answer. */
enum { STEP_SLOTS = 1, ANSWER_YES = 3 };

/* The cursor's sound if it has moved. */
static void moved_sound(void)
{
    u8 now = rd8(menu_cursor);

    if (now != rd8(cursor_before)) {
        (void)MenuCursorSound(0);
    }
}

/*
 * @routine C2:CEDC MenuSaveStart
 * WHAT IT DOES: First step of the save screen: it gets the cursor, if the game can be saved here.
 * HOW: Four places have a bit that forbids it. Then the sound for no is heard and the menu's list keeps the
 * cursor.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveStart(void)
{
    enum { NO_SAVING = 0x40 };
    u8 marks = rd8(no_shelter_here);

    marks |= rd8(saving_forbidden_1);
    marks |= rd8(saving_forbidden_2);
    marks |= rd8(saving_forbidden_3);
    if (marks & NO_SAVING) {
        wr8(menu_screen, 0);
        wr8(menu_step, 1);
        MenuSoundOne();
        return;
    }
    (void)MenuCursorSound(0);
    inc8(menu_step);
    MenuSaveOpen();
}

/*
 * @routine C2:CEFD MenuSaveSlotStep
 * WHAT IT DOES: Second step of the save screen: choosing one of the three slots.
 * HOW: Confirm saves, or asks first; cancel leaves; all else shows the slot under the cursor.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveSlotStep(void)
{
    u8 buttons;

    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (buttons & CONFIRM) {
        MenuSaveChosen();
    } else if (buttons & CANCEL) {
        MenuSaveLeave();
    } else {
        MenuSaveShow();
    }
}

/*
 * @routine C2:CF0A MenuSaveChosen
 * WHAT IT DOES: A slot was chosen: an empty one is written at once, for one with a game the question comes
 * first.
 * HOW: The question is a step of its own; the cursor's place is kept for the way back.
 * WAITS: for the frames that saving takes.
 * Entry: the slot at $79. Exit: nothing.
 */
void MenuSaveChosen(void)
{
    if (rd8(save_slots_used + rd16(save_slot)) != 0) {
        (void)MenuCursorSound(0);
        wr8(screen_work, rd8(menu_cursor));
        inc8(menu_step);
        MenuSaveQuestionOpen();
        return;
    }
    (void)MenuSaveDo(false);
    MenuSaveShowSlot();
}

/*
 * @routine C2:CF21 MenuSaveShowSlot
 * WHAT IT DOES: Shows the window of a slot in the colour that was saved with it.
 * HOW: Draws the window and sends its map and its tiles.
 * WAITS: no.
 * Entry: the slot at $79. Exit: nothing.
 */
void MenuSaveShowSlot(void)
{
    MenuSlotWindow();
    (void)MenuQueueTransfer(SEND_UPPER_WINDOWS);
    (void)MenuQueueTransfer(SEND_SLOT_WINDOWS);
}

/*
 * @routine C2:CF37 MenuSaveDo
 * WHAT IT DOES: Saves the game, with its sound, and reads back what the screen shows of the slot.
 * HOW: The slot is noted as one with a game before it is written.
 * WAITS: two frames.
 * Entry: the slot at $79; the carry is only handed on. Exit: the carry as it came.
 */
bool MenuSaveDo(bool c)
{
    wr8(sound_command, 0x19);
    wr8(sound_value_1, 0x8A);
    wr8(sound_value_2, 0x80);
    SoundDoorRequest();
    wr8(save_slots_used + rd16(save_slot), 0xFF);
    MenuSaveWrite();
    (void)MenuTaskPause_x16();
    MenuSlotKeep();
    (void)MenuTaskPause_x16();
    return c;
}

/*
 * @routine C2:CF5E MenuSaveLeave
 * WHAT IT DOES: Leaves the save screen; the menu's list gets the cursor again.
 * HOW: Goes to the routine all screens leave by.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveLeave(void)
{
    MenuBackToMain();
}

/*
 * @routine C2:CF61 MenuSaveQuestionStep
 * WHAT IT DOES: Third step of the save screen: the question whether the old game may be written over.
 * HOW: The first answer saves; the other one and cancel go back to the slots.
 * WAITS: for the frames that saving takes.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveQuestionStep(void)
{
    u8 buttons;

    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (!(buttons & (CONFIRM | CANCEL))) {
        moved_sound();
        return;
    }
    if (!(buttons & CONFIRM) || rd8(menu_cursor) != ANSWER_YES) {
        MenuSaveQuestionBack();
        return;
    }
    (void)MenuSaveDo(false);
    wr8(menu_step, STEP_SLOTS);
    MenuSaveQuestionClose();
    MenuSaveShowSlot();
}

/*
 * @routine C2:CF88 MenuSaveQuestionBack
 * WHAT IT DOES: Goes back from the question to choosing a slot.
 * HOW: The question's window is taken away again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveQuestionBack(void)
{
    (void)MenuCursorSound(0);
    wr8(menu_step, STEP_SLOTS);
    MenuSaveQuestionClose();
}

/*
 * @routine C2:CF92 MenuSaveNoticeStep
 * WHAT IT DOES: A step that waits for confirm or cancel and then goes back to choosing a slot.
 * HOW: Counts $0D9B down each frame meanwhile.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveNoticeStep(void)
{
    dec8(cursor_hidden);
    (void)MenuReadButtons(0, 0);
    if (rd8(menu_buttons) & (CONFIRM | CANCEL)) {
        MenuSaveQuestionBack();
    }
}

/*
 * @routine C2:CFA2 MenuSaveShow
 * WHAT IT DOES: Shows what the slot under the cursor holds: party, place, time and money.
 * HOW: The mark moves to the slot, the text's lower half is emptied, and only a slot with a game is drawn.
 * WAITS: no.
 * Entry: the cursor at $54. Exit: the slot at $79 and $7F.
 */
void MenuSaveShow(void)
{
    enum { TITLE_BYTES = VER(0x12, 0x0E), PARTY_BYTES = 0x0240, LINE_BYTES = 0x40 };
    u8 slot, before;

    slot = rd8(menu_cursor);
    wr8(save_slot, slot);
    before = rd8(list_scroll_first);
    wr8(list_scroll_first, slot);
    if (slot != before) {
        (void)MenuCursorSound(0);
    }
    MenuSaveMarkSlot();
    wr16(layer_1_map + 1024, 0);
    move_up(layer_1_map + 1024 + 2, layer_1_map + 1024, PARTY_BYTES - 2);
    move_up(VER(text_lines_map + 1096, text_lines_map + 1100), layer_1_map + 1024, TITLE_BYTES);
    move_up(VER(text_lines_map + 1096, text_lines_map + 1100) + LINE_BYTES, layer_1_map + 1024 + TITLE_BYTES,
        TITLE_BYTES);
    if (rd8(save_slots_used + rd16(save_slot)) != 0) {
        MenuSlotParty();
    }
    (void)MenuQueueTransfer(SEND_UPPER_WINDOWS);
    (void)MenuQueueTransfer(SEND_PARTY);
    (void)MenuQueueTransfer(SEND_SLOTS);
}

/*
 * @routine C2:CFFB MenuSaveMarkSlot
 * WHAT IT DOES: Marks the slot under the cursor by the colours of its lines.
 * HOW: Each frame the screen's colours are changed line by line from two tables. The one that says which
 * lines is copied, and the entry of the slot gets another colour table.
 * WAITS: no.
 * Entry: the slot at $7F. Exit: nothing.
 */
void MenuSaveMarkSlot(void)
{
    enum { MARK_COLOURS = VER(0xD044, 0xD0DD) };
    u8 slot, twice, entry;
    bool carry;

    move_up(slide_table_before + 16, AT(0xC2, MARK_COLOURS), 0x21);
    move_up(slide_table, slide_table_before, 0x10);
    wr16(line_table_source, PTR(slide_table));
    wr16(line_table_target, 0x9300);
    wr16(line_table_bytes, 0x0010);
    slot = rd8(list_scroll_first);
    twice = (u8)(slot << 1);
    carry = (slot & 0x80) != 0;
    entry = add8(twice, rd8(list_scroll_first), &carry);
    wr8(slide_table + 3 + entry, 0x20);
    set8(line_table_marks, 0xC0);
    wr16(slide_table + 4 + entry, 0x9740);
}

/*
 * @routine C2:D065 MenuSaveDraw
 * WHAT IT DOES: Draws the save screen.
 * HOW: The three slots with their chapters, then the party of the slot that was used last.
 * WAITS: two frames.
 * Entry: the slot used last at $0414. Exit: nothing.
 */
void MenuSaveDraw(void)
{
    u8 slot;

    (void)MenuCommandsRun(WINDOWS_SAVE);
    MenuSlotsDraw();
    (void)MenuQueueTransfer(SEND_CHAPTERS);
    wr8(palettes_changed, 0);
    wr8(menu_tasks + 25, 3);
    (void)MenuTaskPause_x16();
    wr16(layer_1_map + 512, 0);
    move_up(layer_1_map + 512 + 2, layer_1_map + 512, 0x05FE);
#if !JP
    wr16(help_text_shown, 0xFFFF);
#endif
    slot = rd8(last_save_slot);
    wr8(save_slot, slot);
    wr8(list_scroll_first, slot);
    MenuSlotParty();
    (void)MenuQueueTransfer(SEND_TITLES);
    wr8(palettes_changed, 0);
    (void)MenuTaskPause_x16();
    wr16(layer_3_scroll_down, 0xFFFF);
    move_up(PALETTE(2), AT(0xFF, COLOURS_SAVE), 0x10);
    inc8(palettes_changed);
    MenuHideSprites();
    MenuBuildWindowShading();
    wr8(line_table_marks, 0x19);
    (void)MenuQueueTransfer(SEND_TEXT);
    (void)MenuQueueTransfer(SEND_WINDOWS);
}

/*
 * @routine C2:D0DB MenuSaveClose
 * WHAT IT DOES: Takes the save screen's mark away when the menu's list gets the cursor again.
 * HOW: Switches the line tables for the colours off.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveClose(void)
{
    wr8(line_table_marks, 0x19);
}

/*
 * @routine C2:D0E5 MenuSaveOpen
 * WHAT IT DOES: Gives the cursor to the save screen.
 * HOW: The choosing window, the mark at the slot, and at the end the cursor's sprite.
 * WAITS: no.
 * Entry: the slot at $7F. Exit: nothing.
 */
void MenuSaveOpen(void)
{
    wr8(menu_cursor, rd8(list_scroll_first));
    (void)MenuCommandsRun(WINDOWS_CHOOSE);
    inc8(palettes_changed);
    wr8(line_table_marks, 0x19);
    MenuSaveMarkSlot();
    (void)MenuQueueTransfer(SEND_TEXT);
    (void)MenuQueueTransfer(SEND_WINDOWS);
    MenuCursorShow();
}

/*
 * @routine C2:D4BB MenuSaveQuestionOpen
 * WHAT IT DOES: Shows the question whether the old game may be written over, with the cursor on the first
 * answer.
 * HOW: A window list.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveQuestionOpen(void)
{
    wr8(menu_cursor, ANSWER_YES);
    (void)MenuCommandsRun(WINDOWS_QUESTION);
    wr8(line_table_marks, 0x75);
    (void)MenuQueueTransfer(SEND_WINDOWS);
}

/*
 * @routine C2:D4D5 MenuSaveQuestionClose
 * WHAT IT DOES: Takes the question away and puts the cursor back on the slot.
 * HOW: A window list.
 * WAITS: no.
 * Entry: the cursor's place on the slots at $0F00. Exit: nothing.
 */
void MenuSaveQuestionClose(void)
{
    (void)MenuCommandsRun(WINDOWS_QUESTION_DONE);
    wr8(line_table_marks, 0x59);
    wr8(menu_cursor, rd8(screen_work));
    (void)MenuQueueTransfer(SEND_WINDOWS);
}

/*
 * @routine C2:D4F8 MenuSaveAloneStart
 * WHAT IT DOES: First step of the save screen when the game opens it by itself, without the menu.
 * HOW: Draws it, gives it the cursor and lights the screen up.
 * WAITS: for the frames of the drawing.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveAloneStart(void)
{
    MenuDrawBackground();
    MenuSaveDraw();
    MenuSaveOpen();
    inc8(menu_step);
    MenuStartFadeIn();
}

/*
 * @routine C2:D506 MenuSaveAloneStep
 * WHAT IT DOES: Second step of the save screen when the game opened it by itself.
 * HOW: As in the menu, but cancel goes back to the game.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveAloneStep(void)
{
    u8 buttons;

    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (buttons & CONFIRM) {
        MenuSaveChosen();
    } else if (buttons & CANCEL) {
        MenuLeave();
    } else {
        MenuSaveShow();
    }
}
