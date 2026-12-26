/*
 * The menus' texts: the letters, and the codes among them that place, colour and fill in names and numbers.
 */
#include "ct.h"

enum {
    FIRST_LETTER = 0x10,        /* bytes below are codes */
    BLANK = 0xFF,
    MAP_ROW = 0x40,             /* bytes of a row of 32 tiles */
    ONE_ROW = 0x80,             /* in the text mode: nothing goes in the row above the letters */
    WORK_BANK = 0x7E,
    TEXT_BANK = 0xFF
};

/* Where the text goes on. */
static u32 text_at(u8 bank, u16 offset)
{
    return AT(bank, 0) + offset;
}

/*
 * @routine C2:EF48 MenuCommandText
 * WHAT IT DOES: Window command 6: writes one of the menus' fixed texts.
 * HOW: The number in the record picks the text from a table in the bank of the menus' data.
 * WAITS: no.
 * Entry: the record: text number, column and row, most letters (bit 7: one row only). Exit: nothing.
 */
void MenuCommandText(void)
{
    u16 text;
    u16 at;

    MenuTilePlace();
    text = rd16(menu_texts + (u16)(rd16(window_command) * 2));
    at = rd16(block_place);
    (void)MenuTextWrite(W(TEXT_BANK, rd8(window_command + 4)), at, text);
}

/*
 * @routine C2:EF65 MenuTextWrite
 * WHAT IT DOES: Writes a text into the tile map.
 * HOW: Notes how many letters may be written and where the line begins, then writes letters and follows
 * codes. At the end mirroring and palette of the attributes go back to 0; priority and the tile number's high
 * bits stay.
 * WAITS: no.
 * Entry: how has the most letters in bits 0 to 6 (0: as many as there are), bit 7 to leave the row above
 * alone, and the text's bank in the high byte; at is the place in the tile map, text its offset in the bank.
 * Exit: the places just behind both.
 */
struct r_x16_y16 MenuTextWrite(u16 how, u16 at, u16 text)
{
    struct r_x16_y16 end;

    wr8(text_mode, LO(how));
    wr8(text_length_left, LO(how) & 0x7F);
    wr16(second_block_place, at);
    end = MenuTextRun(at, text, HI(how));
    clear8(letter_attributes, 0xDC);
    return end;
}

/*
 * @routine C2:EF7E MenuTextRun
 * WHAT IT DOES: Writes letters and follows codes until the text ends or enough letters are written.
 * HOW: 0 ends the text, bytes up to $0F are codes, the rest are tiles.
 * WAITS: no.
 * Entry: the place in the tile map, the text's offset, its bank; the letters left. Exit: the places just
 * behind.
 */
struct r_x16_y16 MenuTextRun(u16 at, u16 text, u8 bank)
{
    for (;;) {
        u8 letter = rd8(text_at(bank, text));

        if (letter == 0) {
            break;
        }
        text++;
        if (letter < FIRST_LETTER) {
            struct r_x16_y16 next = MenuTextCode(letter, at, text, bank);

            at = next.x;
            text = next.y;
        } else {
            at = MenuTextLetter(letter, at);
            if (dec8(text_length_left) == 0) {
                break;
            }
        }
    }
    return (struct r_x16_y16){ at, text };
}

/*
 * @routine C2:EF97 MenuTextLetter
 * WHAT IT DOES: Writes one letter's tile with the present attributes.
 * HOW: In the American version a blank also blanks the row above. In the Japanese version the row above gets
 * the letter's voicing mark or a blank, and the letter is written without its mark. Neither is done in the
 * mode for one row only.
 * WAITS: no.
 * Entry: the letter, the place in the tile map. Exit: the next place.
 */
u16 MenuTextLetter(u8 letter, u16 at)
{
    if ((rd8(text_mode) & ONE_ROW) == 0) {
#if JP
        u16 split = MenuTextSplitKana(letter);

        wr8(text_row_above + at, LO(split));
        wr8(text_row_above + 1 + at, rd8(letter_attributes));
        letter = HI(split);
#else
        if (letter == BLANK) {
            wr8(text_row_above + at, BLANK);
            wr8(text_row_above + 1 + at, rd8(letter_attributes));
        }
#endif
    }
    wr8(menu_work + at, letter);
    wr8(menu_work + 1 + at, rd8(letter_attributes));
    return (u16)(at + 2);
}

/*
 * @routine C2:EFBE MenuTextCode
 * WHAT IT DOES: Follows a code in a text.
 * HOW: Takes the code's routine from a table, notes it in work RAM and jumps through it.
 * WAITS: no.
 * Entry: the code, the place in the tile map, the text's next byte, its bank. Exit: both places as the code
 * leaves them.
 */
struct r_x16_y16 MenuTextCode(u8 code, u16 at, u16 text, u8 bank)
{
    wr16(block_width, rd16(text_code_routines + (u16)(code * 2)));
    return MenuTextCodeJump(rd16(block_width), at, text, bank);
}

/*
 * @routine C2:EFD3 MenuTextNothing
 * WHAT IT DOES: Codes 0, 13, 14 and 15: nothing.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTextNothing(void)
{
}

/*
 * @routine C2:EFF4 MenuTextNewLine
 * WHAT IT DOES: Code 1: goes to the beginning of the next line.
 * HOW: Two rows down from where the line began, or one row in the mode for one row only.
 * WAITS: no.
 * Entry: where the line began. Exit: the new line's place, which is also noted.
 */
u16 MenuTextNewLine(void)
{
    u16 mode = rd16(text_length_left);
    u16 step = (mode & 0x8000) ? MAP_ROW : MAP_ROW * 2;
    u16 at = (u16)(step + rd16(second_block_place));

    wr16(second_block_place, at);
    return at;
}

/*
 * @routine C2:F005 MenuTextGoTo
 * WHAT IT DOES: Code 2: goes on at another place in the tile map.
 * HOW: The word behind the code is an offset from the map's own place; lines begin there from now on.
 * WAITS: no.
 * Entry: the text's next byte, its bank. Exit: the new place; the text behind the word.
 */
struct r_x16_y16 MenuTextGoTo(u16 text, u8 bank)
{
    u16 at = rd16(text_at(bank, text));

    at = (u16)(at + rd16(tile_map_place));
    wr16(second_block_place, at);
    return (struct r_x16_y16){ at, MenuTextPastTwo(text) };
}

/*
 * @routine C2:F00E MenuTextPastTwo
 * WHAT IT DOES: Goes past two bytes of the text.
 * HOW: Adds 2.
 * WAITS: no.
 * Entry: the place in the text. Exit: the new one.
 */
u16 MenuTextPastTwo(u16 text)
{
    return (u16)(text + 2);
}

/*
 * @routine C2:F011 MenuTextNumber
 * WHAT IT DOES: Code 3: writes a number from memory.
 * HOW: Behind the code are the number's offset, the way to write it and its bank.
 * WAITS: no.
 * Entry: the place in the tile map, the text's next byte, its bank. Exit: both places behind.
 */
struct r_x16_y16 MenuTextNumber(u16 at, u16 text, u8 bank)
{
    u16 number = rd16(text_at(bank, text));
    u16 how = rd16(text_at(bank, text) + 2);

    at = MenuNumberWrite(how, at, number).x;
    return (struct r_x16_y16){ at, MenuTextPastFour(text) };
}

/*
 * @routine C2:F01E MenuTextPastFour
 * WHAT IT DOES: Goes past four bytes of the text.
 * HOW: Past two, and two more.
 * WAITS: no.
 * Entry: the place in the text. Exit: the new one.
 */
u16 MenuTextPastFour(u16 text)
{
    return MenuTextPastTwo((u16)(text + 2));
}

/*
 * @routine C2:F022 MenuTextInsert
 * WHAT IT DOES: Code 4: writes another text in the middle of this one.
 * HOW: Behind the code are its offset and bank. The letters count against the same limit.
 * WAITS: no.
 * Entry: the place in the tile map, the text's next byte, its bank. Exit: both places behind.
 */
struct r_x16_y16 MenuTextInsert(u16 at, u16 text, u8 bank)
{
    u8 other_bank = HI(rd16(text_at(bank, text) + 1));
    u16 other = rd16(text_at(bank, text));

    at = MenuTextRun(at, other, other_bank).x;
    return (struct r_x16_y16){ at, MenuTextPastTwo((u16)(text + 1)) };
}

/*
 * @routine C2:F036 MenuTextName
 * WHAT IT DOES: Code 5: writes a name from work RAM in a field five letters wide.
 * HOW: Sets the limit to five letters, writes the name and fills up with blanks. The American version leaves
 * the row above alone, the Japanese writes the letters' marks there. Limit and mode come back afterwards.
 * WAITS: no.
 * Entry: the place in the tile map, the text's next byte (the name's offset), its bank. Exit: the place five
 * letters on, the text behind the offset.
 */
struct r_x16_y16 MenuTextName(u16 at, u16 text, u8 bank)
{
    enum { NAME_LETTERS = 5 };
    u16 limit_and_mode = rd16(text_length_left);
    u16 behind = (u16)(at + NAME_LETTERS * 2);
    u16 name;

    wr16(text_length_left, VER(ONE_ROW << 8, 0) | NAME_LETTERS);
    name = rd16(text_at(bank, text));
    at = MenuTextRun(at, name, WORK_BANK).x;
    if (rd8(text_length_left) != 0) {
        do {
            at = MenuTextLetter(BLANK, at);
        } while (dec8(text_length_left) != 0);
    }
    wr16(text_length_left, limit_and_mode);
    return (struct r_x16_y16){ behind, MenuTextPastTwo(text) };
}

/*
 * @routine C2:F068 MenuTextAttributes
 * WHAT IT DOES: Code 10: sets the attributes of the letters that follow.
 * HOW: The byte behind the code is the high byte of their tile words.
 * WAITS: no.
 * Entry: the text's next byte, its bank. Exit: the byte after it.
 */
u16 MenuTextAttributes(u16 text, u8 bank)
{
    wr8(letter_attributes, rd8(text_at(bank, text)));
    return (u16)(text + 1);
}

/*
 * @routine C2:F071 MenuTextTile
 * WHAT IT DOES: Code 7: writes a tile that work RAM holds ready, with attributes of its own.
 * HOW: The word behind the code says where it is. It counts as a letter, but the limit is not tested here.
 * WAITS: no.
 * Entry: the place in the tile map, the text's next byte, its bank. Exit: both places behind.
 */
struct r_x16_y16 MenuTextTile(u16 at, u16 text, u8 bank)
{
    u16 from = rd16(text_at(bank, text));

    wr16(menu_work + at, rd16(menu_work + from));
    dec8(text_length_left);
    return (struct r_x16_y16){ (u16)(at + 2), MenuTextPastTwo(text) };
}

/*
 * @routine C2:F08D MenuTextBlanks
 * WHAT IT DOES: Code 8: writes a number of blanks.
 * HOW: The byte behind the code says how many; they do not count against the limit.
 * WAITS: no.
 * Entry: the place in the tile map, the text's next byte, its bank. Exit: both places behind.
 */
struct r_x16_y16 MenuTextBlanks(u16 at, u16 text, u8 bank)
{
    u16 left = rd16(text_at(bank, text)) & 0x00FF;

    do {
        at = MenuTextLetter(BLANK, at);
        left--;
    } while (left != 0);
    return (struct r_x16_y16){ at, (u16)(text + 1) };
}

/*
 * @routine C2:F0A2 MenuTextPalette
 * WHAT IT DOES: Code 6: takes the palette of the letters that follow from a byte in work RAM.
 * HOW: The word behind the code says where the byte is; only its three palette bits are used.
 * WAITS: no.
 * Entry: the text's next byte, its bank. Exit: the place behind the word.
 */
u16 MenuTextPalette(u16 text, u8 bank)
{
    enum { PALETTE_BITS = 0x1C };
    u16 from = rd16(text_at(bank, text));

    clear8(letter_attributes, PALETTE_BITS);
    set8(letter_attributes, rd8(menu_work + from) & PALETTE_BITS);
    return (u16)(text + 2);
}

/*
 * @routine C2:F0B8 MenuTextMode
 * WHAT IT DOES: Code 9: sets whether the row above the letters is written too.
 * HOW: The byte behind the code is the mode; bit 7 leaves that row alone.
 * WAITS: no.
 * Entry: the text's next byte, its bank. Exit: the byte after it.
 */
u16 MenuTextMode(u16 text, u8 bank)
{
    wr8(text_mode, rd8(text_at(bank, text)));
    return (u16)(text + 1);
}

/*
 * @routine C2:F0C1 MenuTextHex
 * WHAT IT DOES: Code 11: writes a number from memory in hexadecimal digits.
 * HOW: Behind the code are the number's offset, how many digits less one, and its bank.
 * WAITS: no.
 * Entry: the place in the tile map, the text's next byte, its bank. Exit: both places behind.
 */
struct r_x16_y16 MenuTextHex(u16 at, u16 text, u8 bank)
{
    u16 number = rd16(text_at(bank, text));
    u16 how = rd16(text_at(bank, text) + 2);

    at = MenuHexWrite(how, at, number);
    return (struct r_x16_y16){ at, MenuTextPastFour(text) };
}

/*
 * @routine C2:F0D1 MenuTextNumberBelow
 * WHAT IT DOES: Code 12: writes a byte of work RAM as two digits, or two marks when it is too high to be
 * shown.
 * HOW: The first byte behind the code picks the lowest value that gives the marks from a table, the word
 * after it says where the number is.
 * WAITS: no.
 * Entry: the place in the tile map, the text's next byte, its bank. Exit: both places behind.
 */
struct r_x16_y16 MenuTextNumberBelow(u16 at, u16 text, u8 bank)
{
    enum { MARK = 0x2F, TWO_DIGITS = 0x11 };
    u16 limit = rd16(text_at(bank, text)) & 0x00FF;
    u16 number = rd16(text_at(bank, text) + 1);
    u8 value = rd8(menu_work + number);

    if (value < rd8(number_limits + limit)) {
        at = MenuNumberWrite(W(WORK_BANK, TWO_DIGITS), at, number).x;
    } else {
        u8 attributes;

        wr8(menu_work + at, MARK);
        wr8(menu_work + 2 + at, MARK);
        attributes = rd8(letter_attributes);
        wr8(menu_work + 1 + at, attributes);
        wr8(menu_work + 3 + at, attributes);
        at += 4;
    }
    return (struct r_x16_y16){ at, (u16)(text + 3) };
}

#if JP
/*
 * @routine_jp C2:F242 MenuTextSplitKana
 * WHAT IT DOES: Splits a kana with a voicing mark into the plain kana and the mark.
 * HOW: Letters $40 to $68 are voiced: the plain one is $80 higher and the mark is $71. $69 to $72 are the
 * half voiced ones: the plain one is $E9 lower, modulo 256, and the mark is $72. All others have a blank
 * above them.
 * WAITS: no.
 * Entry: the letter. Exit: the high byte is the letter to write, the low byte what goes above it.
 */
u16 MenuTextSplitKana(u8 letter)
{
    enum { VOICED = 0x40, HALF_VOICED = 0x69, OTHERS = 0x73, MARK_VOICED = 0x71, MARK_HALF_VOICED = 0x72 };

    if (letter >= OTHERS || letter < VOICED) {
        return W(letter, BLANK);
    }
    if (letter >= HALF_VOICED) {
        return W(letter - 0xE9, MARK_HALF_VOICED);
    }
    return W(letter - 0xC0, MARK_VOICED);
}
#endif
