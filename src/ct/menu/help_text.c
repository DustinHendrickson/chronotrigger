/*
 * The explaining lines at the bottom of the menus: texts of the game's variable width letters, drawn bit by
 * bit by a task.
 */
#include "ct.h"

enum {
    TEXTS_BANK = 0xCC,
    WORK_BANK = 0x7E,
    LETTERS = 0x5E00,           /* where the drawn letters are kept */
    TEXT_TASK = 2 * 8,          /* its place among the menu's tasks */
    FIRST_TILE = 0x3101,        /* tile word: first tile, priority, palette 4 */
    LINE_ENDED = 5,             /* the text program is at a line's end; 0: at the text's */
    MAP_ROW = 0x40,
    LOWER_HALF = 0x0010         /* a letter's lower tile is 16 behind the upper */
};

/* Copies last + 1 bytes upwards. */
static void copy(u32 to, u32 from, u16 last)
{
    move_up(to, from, (u32)last + 1);
}

/* Notes a transfer to video memory: its address, where from in bank $7E, how many bytes. */
static void queue_transfer(void)
{
    MenuQueueTransferFromRam(PTR(menu_work_block));
}

/*
 * @routine C2:F2F3 MenuHelpShow
 * WHAT IT DOES: Shows a help text at the bottom of the screen, if it is not there already.
 * HOW: Remembers the text's number; bit 7 of the byte beside it asks for the text to be written anew. The
 * texts are one of the lists in bank $CC.
 * WAITS: no.
 * Entry: the text's number. Exit: the high byte is the text program's, or as it came when nothing was done.
 */
u16 MenuHelpShow(u16 text)
{
    if ((rd8(help_text_part) & 0x80) == 0 && LO(text) == rd8(help_text_shown)) {
        return text;
    }
    wr8(help_text_shown, LO(text));
    wr8(help_text_part, 0);
    wr8(text_number, LO(text));
    wr16(help_line, VER(0x4E84, 0x4E86));
    wr16(help_line_target, 0x6840);
    wr16(text_list_pointer, VER(0x2EB1, 0x2E3F));
    wr8(text_list_bank, TEXTS_BANK);
    wr8(help_speed, 1);
    wr16(help_line_bytes, 0x0080);
    return MenuHelpStart().a;
}

/*
 * @routine C2:F905 MenuTextDrawPlain
 * WHAT IT DOES: Draws a text into work RAM all at once.
 * HOW: The American version asks the text program for its second way of drawing; the Japanese has only one.
 * WAITS: no.
 * Entry: which text, and the place for the letters. Exit: nothing.
 */
void MenuTextDrawPlain(void)
{
    MenuTextDrawAll(VER(0x81, 0x80));
}

#if !JP
/*
 * @routine C2:F90C MenuTextDraw
 * WHAT IT DOES: Draws a text into work RAM all at once, the common way.
 * HOW: Goes on into the drawing.
 * WAITS: no.
 * Entry: which text, and the place for the letters. Exit: nothing.
 */
void MenuTextDraw(void)
{
    MenuTextDrawAll(0x80);
}
#endif

/*
 * @routine C2:F911 MenuTextDrawAll
 * WHAT IT DOES: Draws a text into work RAM without a break.
 * HOW: Starts the text program and has it draw more letters than there can be. The American version goes on
 * after the end of a line, 1024 bytes further on; the Japanese has one line.
 * WAITS: no.
 * Entry: the way of drawing; which text, and the place for the letters. Exit: nothing.
 */
void MenuTextDrawAll(u8 way)
{
    enum { ALL_LETTERS = VER(0x20, 0x12) };

    wr8(text_manner, way);
    wr16(text_letters_pointer, rd16(help_line));
    wr8(text_letters_pointer_bank, WORK_BANK);
    (void)WorldTextStartEntry();
#if JP
    wr8(text_letters_per_call, ALL_LETTERS);
    (void)WorldTextStepEntry();
#else
    for (;;) {
        wr8(text_letters_per_call, ALL_LETTERS);
        (void)WorldTextStepEntry();
        if (rd8(text_stop) != LINE_ENDED) {
            break;
        }
        inc8(text_letters_pointer + 1);
        inc8(text_letters_pointer + 1);
        inc8(text_letters_pointer + 1);
        inc8(text_letters_pointer + 1);
    }
#endif
}

/*
 * @routine C2:F943 MenuSettingTextShow
 * WHAT IT DOES: On the settings screen: shows the name of the setting under the cursor and, behind it, what
 * its present choice means.
 * HOW: When the setting is another one both are written, else only the choice, and that only when the task
 * that writes is done. The old line is wiped first, all of it or its second part.
 * WAITS: no.
 * Entry: the two texts' numbers. Exit: the task that writes is started if there is something to write.
 */
void MenuSettingTextShow(void)
{
    u8 text;
    u16 task;

    wr8(text_manner, 0);
    wr8(text_letters_pointer_bank, WORK_BANK);
    wr8(text_list_bank, 0xFF);
    wr8(help_speed, 1);
    wr16(text_list_pointer, VER(0xD3FE, 0xD0CD));
    wr16(help_line_target, 0x6900);
    text = rd8(setting_name_text);
    if (text != rd8(help_text_shown)) {
        wr8(help_text_shown, text);
        wr8(text_number, text);
        wr16(text_lines_map, 0);
        copy(text_lines_map + 2, text_lines_map, 0x007D);
        task = VER(0xF9B2, 0xFAE6);
    } else {
        u16 at;

        if (rd8(menu_tasks + 16) != 0) {
            return;
        }
        text = rd8(setting_choice_text);
        if (text == rd8(help_text_part)) {
            return;
        }
#if JP
        {
            u16 length = rd16(menu_work_28);
            bool carry = length >> 15;

            at = add16((u16)(length * 2), rd16(menu_work_26), &carry) & 0x003F;
        }
#else
        at = rd16(help_line_place);
#endif
        do {
            wr16(text_lines_map + VER(10, 0) + at, 0);
            wr16(text_lines_map + VER(74, 64) + at, 0);
            at += 2;
        } while (at < MAP_ROW);
        task = at_MenuSettingChoiceTask;
    }
    MenuTaskStart(task, TEXT_TASK);
}

/*
 * @routine C2:F9B2 MenuSettingTextTask
 * WHAT IT DOES: Task: writes the name of a setting, then what its choice means behind it.
 * HOW: Sets up where the letters are drawn, where in video memory they go, and their place in the line,
 * writes the first text a letter a frame, and notes where it ended. Then goes on into the second.
 * WAITS: one frame for each letter.
 * Entry: which text. Exit: does not return.
 */
void MenuSettingTextTask(void)
{
    u8 last;

    wr16(help_line_bytes, 0x0080);
    wr16(help_line, PTR(text_lines_map + 10));
    wr16(help_tiles_shown, 0);
    wr16(help_line_place, 0);
    wr16(text_letters_pointer, LETTERS);
#if !JP
    wr16(help_dots_or_list_rows, 8);
    wr16(help_target_or_list_last_top, 0x7800);
    wr16(help_letters_or_list_last_cursor, LETTERS);
#endif
    wr16(help_tile, FIRST_TILE);
    (void)WorldTextStartEntry();
    MenuHelpWrite();
#if !JP
    wr8(help_line_place, (u8)(((rd8(help_dots_or_list_rows) & 0xF8) >> 2) + 2));
#endif
    wr16(menu_work_26, rd16(help_line));
    last = rd8(help_tile);
    wr8(menu_work_28, (u8)(last - 1) & 0x0F);
    MenuSettingChoiceTask();
}

/*
 * @routine C2:FA06 MenuSettingChoiceTask
 * WHAT IT DOES: Task: writes what a setting's present choice means, behind the setting's name.
 * HOW: Begins in the line where the name ended, with tiles and video memory of its own.
 * WAITS: one frame for each letter.
 * Entry: which text; where the name ended. Exit: the task ends; it does not return.
 */
void MenuSettingChoiceTask(void)
{
    enum { CHOICE_LETTERS = VER(0x6200, 0x6000), CHOICE_TILE = VER(0x3941, 0x3121) };
    u8 text = rd8(setting_choice_text);
    u16 offset;

    wr8(text_number, text);
    wr8(help_text_part, text);
    wr16(help_tiles_shown, 0);
#if JP
    wr16(help_line_place, 0);
#endif
    offset = (u16)((rd16(menu_work_28) & 0x00FF) * 2);
    wr16(help_line, (u16)(offset + rd16(menu_work_26)));
    wr16(help_tile, CHOICE_TILE);
#if !JP
    wr16(help_dots_or_list_rows, 8);
    wr16(help_target_or_list_last_top, 0x7A00);
    wr16(help_letters_or_list_last_cursor, CHOICE_LETTERS);
#endif
    wr16(text_letters_pointer, CHOICE_LETTERS);
    (void)WorldTextStartEntry();
    MenuHelpWrite();
    MenuTaskEnd();
}

/*
 * @routine C2:FA49 MenuHelpStart
 * WHAT IT DOES: Wipes the line of the help text and starts the task that writes the new one.
 * HOW: Wipes from the beginning of the row of tiles on, sets up where the letters are drawn and which tiles
 * they get, and prepares the text program.
 * WAITS: no.
 * Entry: which text, its line in work RAM and that line's length. Exit: the text program's registers.
 */
struct r_a16_x8_y8 MenuHelpStart(void)
{
    u16 line;

    wr8(text_manner, 0);
    wr8(text_letters_pointer_bank, WORK_BANK);
    wr8(help_tiles_shown, 0);
    wr16(help_line_place, 0);
    line = rd16(help_line) & 0xFFC0;
    wr16(menu_work + line, 0);
    copy(AT(WORK_BANK, line + 2), AT(WORK_BANK, line), (u16)(rd16(help_line_bytes) - 3));
    wr16(text_letters_pointer, LETTERS);
    wr16(help_tile, FIRST_TILE);
#if !JP
    wr16(help_dots_or_list_rows, 8);
    wr16(help_target_or_list_last_top, 0x7800);
    wr16(help_letters_or_list_last_cursor, LETTERS);
#endif
    MenuTaskStart(at_MenuHelpTask, TEXT_TASK);
    return WorldTextStartEntry();
}

/*
 * @routine C2:FA9F MenuHelpTask
 * WHAT IT DOES: Task: writes a help text and ends.
 * HOW: Writes a letter a frame, then leaves the list of tasks.
 * WAITS: one frame for each letter.
 * Entry: the text program is ready. Exit: does not return.
 */
void MenuHelpTask(void)
{
    MenuHelpWrite();
    MenuTaskEnd();
}

/*
 * @routine C2:FAA5 MenuHelpNextFrame
 * WHAT IT DOES: Lets a frame go by and writes on.
 * HOW: Goes on into the writing.
 * WAITS: one frame, and one for each letter that follows.
 * Entry: the text program is at work. Exit: the text is written.
 */
void MenuHelpNextFrame(void)
{
    (void)MenuTaskPause_x16();
    MenuHelpWrite();
}

/*
 * @routine C2:FAA8 MenuHelpWrite
 * WHAT IT DOES: Writes a text a few letters a frame until it ends.
 * HOW: Has the text program draw, sends what is new and looks at what it says: 0 is the end. At the end of a
 * line the next one is begun, two rows further down, with the next 64 tiles and, in the American version, the
 * next part of video memory. This routine and the one before it take turns.
 * WAITS: one frame after each step but the last.
 * Entry: the text program is ready. Exit: the text is written.
 */
void MenuHelpWrite(void)
{
    enum { NEXT_LINE = VER(0x80, 0x40) };
    u8 said;

    wr8(text_letters_per_call, rd8(help_speed));
    (void)WorldTextStepEntry();
    MenuHelpSend();
    said = rd8(text_stop);
    if (said == 0) {
        return;
    }
    if (said == LINE_ENDED) {
        wr8(help_line_place, (u8)((rd8(help_line_place) & 0xE0) + NEXT_LINE));
        wr8(help_tile, (u8)((rd8(help_tile) & 0xC0) + 0x41));
        wr8(help_tiles_shown, 0);
#if !JP
        inc8(list_first_cursor_jp);
        inc8(list_first_cursor_jp);
        wr8(help_dots_or_list_rows, 8);
#endif
    }
    MenuHelpNextFrame();
}

/* Puts pairs of tiles, one above the other, into a line of text; hands back the word after the last. */
static u16 put_pairs(u16 at, u16 tile, u16 count)
{
    do {
        tile &= (u16)~LOWER_HALF;
        wr16(menu_work + at, tile);
        tile |= LOWER_HALF;
        wr16(row_below_or_product_middle + at, tile);
        tile++;
#if JP
        inc16(help_line_place);
#endif
        at += 2;
        count--;
    } while (count != 0);
    return tile;
}

/*
 * @routine C2:FAE9 MenuHelpSend
 * WHAT IT DOES: Sends letters that were just drawn, and the line of tiles that shows them, to video memory.
 * HOW: When the text program has begun another tile, the drawn letters go, 1024 bytes in the American
 * version, upper and lower halves of the new ones in the Japanese, and the tiles are entered in the line, in
 * pairs one above the other. The American version counts in dots, eight to a tile, rounded; its letters are
 * of different width. The Japanese has three tiles for two letters. The line is sent every time.
 * WAITS: no.
 * Entry: what the text program has drawn. Exit: the line's state has gone on.
 */
void MenuHelpSend(void)
{
#if JP
    u8 letters = rd8(help_tiles_shown);

    if (letters != rd8(text_letters_in_line)) {
        u16 tile = rd8(help_tile);
        u16 bytes;
        u16 at;
        u8 count;
        bool carry;

        letters = rd8(help_tiles_shown);
        wr8(help_tiles_shown, letters >> 1);
        if (letters & 1) {
            tile = (u8)(tile - 1);
        }
        wr16(menu_work_block, (u16)(tile * 8 + 0x7800));
        wr16(menu_work_block + 2, (u16)((tile * 16 & 0x03FF) + LETTERS));
        bytes = rd16(help_speed);
        carry = bytes & 1;
        bytes = add16(bytes >> 1, rd16(help_speed), &carry);
        wr16(menu_work_block + 5, (u16)((bytes & 0x00FF) * 16));
        wr8(menu_work_block + 4, WORK_BANK);
        queue_transfer();
        set8(menu_work_block, 0x80);
        inc8(menu_work_block + 3);
        queue_transfer();
        count = rd8(text_letters_in_line);
        wr8(help_tiles_shown, count);
        carry = count & 1;
        count = add8(count >> 1, rd8(text_letters_in_line), &carry);
        count = (u8)(count - rd8(help_line_place));
        at = (u16)(rd16(help_line_place) * 2);
        at = (u16)(at + rd16(help_line));
        tile = put_pairs(at, rd16(help_tile), count & 0x1F);
        wr16(help_tile, tile & (u16)~LOWER_HALF);
    }
#else
    u8 tiles = rd8(text_letters_in_line);

    if (tiles != rd8(help_tiles_shown)) {
        u16 first;
        u16 at;
        u16 count;
        u16 tile;
        bool carry = false;
        int i;

        wr8(help_tiles_shown, tiles);
        wr16(menu_work_block, rd16(help_target_or_list_last_top));
        wr16(menu_work_block + 2, rd16(help_letters_or_list_last_cursor));
        wr16(menu_work_block + 4, WORK_BANK);
        wr16(menu_work_block + 5, 0x0400);
        queue_transfer();
        tiles = rd8(letter_dots_drawn);
        for (i = 0; i < 3; i++) {
            tiles = (u8)((tiles >> 1) + (tiles & 1));
        }
        wr8(menu_work, tiles);
        wr8(menu_work + 1, 0);
        first = (rd16(help_dots_or_list_rows) & 0x00F8) >> 2;
        at = add16(first, rd16(help_line_place), &carry);
        at = add16(at, rd16(help_line), &carry);
        wr16(menu_work + 2, first >> 1);
        count = rd16(menu_work);
        count = (u16)(count - rd16(menu_work + 2));
        tile = (u16)(rd16(menu_work + 2) - 1);
        carry = false;
        tile = add16(tile, rd16(help_tile), &carry);
        tile = add16(tile, LOWER_HALF, &carry);
        (void)put_pairs(at, tile, count);
        wr8(help_dots_or_list_rows, rd8(letter_dots_drawn));
    }
#endif
    wr16(menu_work_block, rd16(help_line_target));
    wr16(menu_work_block + 2, rd16(help_line) & 0xFFC0);
    wr16(menu_work_block + 4, WORK_BANK);
    wr16(menu_work_block + 5, rd16(help_line_bytes));
    queue_transfer();
}

/* Puts numbered pairs of tiles, one above the other, into a tile map. */
static u16 number_tiles(u16 tile, u16 at, u16 count)
{
    do {
        wr16(menu_work + at, tile);
        tile |= LOWER_HALF;
        wr16(row_below_or_product_middle + at, tile);
        tile++;
        tile &= (u16)~LOWER_HALF;
        at += 2;
        count--;
    } while (count != 0);
    return at;
}

/*
 * @routine C2:FB97 MenuTextTilesPlace
 * WHAT IT DOES: Enters the tiles of a drawn text in the tile map.
 * HOW: Pairs of tiles, the lower 16 behind the upper, numbered on; palette 4, priority, second page of tiles.
 * WAITS: no.
 * Entry: the first tile, the place in the tile map, the length in tiles. Exit: the place behind.
 */
u16 MenuTextTilesPlace(u8 tile, u16 at, u16 count)
{
    return number_tiles((tile & 0xEF) | 0x3100, at, count);
}

#if !JP
/*
 * @routine C2:FBB4 MenuTextTilesPlaceIn
 * WHAT IT DOES: Enters the tiles of a drawn text in the tile map, from any page of tiles.
 * HOW: As the routine before it, but the caller gives the high bits; only priority and page are taken.
 * WAITS: no.
 * Entry: the first tile's word, the place in the tile map, the length in tiles. Exit: the place behind.
 */
u16 MenuTextTilesPlaceIn(u16 tile, u16 at, u16 count)
{
    return number_tiles(tile & 0x33EF, at, count);
}
#endif
