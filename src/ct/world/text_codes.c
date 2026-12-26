/* Reading a text: letters, common words written as one byte, and codes. A code can stop the step or
 * put a number in, which is turned into digits first and then drawn like a word. */
#include "ct.h"

/* Where the reader is. */
enum { IN_COMMON_WORD = 1, IN_DIGITS = 2, IN_SMALL_DIGITS = 3 };

/* The text's pointer goes on by one; it does not leave its bank. */
static void text_goes_on(void)
{
    inc16(text_pointer);
}

/*
 * @routine C2:58B2 TextReadNext
 * WHAT IT DOES: Reads the next byte of the text and does what it says.
 * HOW: The upper byte values are letters, drawn at once; the rest are common words and codes.
 * WAITS: no.
 * Entry: a: only its high byte means anything, 0. Exit: nothing.
 */
void TextReadNext(u16 a)
{
    enum { FIRST_LETTER = VER(0xA0, 0x40) };
    u8 code = rd8(rd24(text_pointer));

    text_goes_on();
    if (code < FIRST_LETTER) {
        TextWordOrCode(W(HI(a), code));
    } else {
        TextDrawLetter(W(HI(a), code));
    }
}

/*
 * @routine C2:58BE TextDrawLetter
 * WHAT IT DOES: Draws one letter and reads on, until the step has drawn as many as it was asked for.
 * HOW: The count goes down with every letter; at 0 the step ends and says that there is more to come.
 * WAITS: no.
 * Entry: a: the letter. Exit: nothing.
 */
void TextDrawLetter(u16 a)
{
    enum { MORE_TO_COME = 0x10 };
    u16 rest;

    wr16(text_letter, a);
    rest = WorldTextDrawLetter();
    if (dec8(text_letters_per_call) != 0) {
        TextReadNext(rest);
        return;
    }
    wr8(text_stop, MORE_TO_COME);
}

/*
 * @routine C2:58D0 TextWordOrCode
 * WHAT IT DOES: A byte that is no letter: a common word is begun, or a code is done.
 * HOW: From 33 on it is a word: a list gives its address, the word's first byte is its length, and the
 * reader goes on in the word. Below that the code picks its handler.
 * WAITS: no.
 * Entry: a: the byte. Exit: nothing.
 */
void TextWordOrCode(u16 a)
{
    enum { FIRST_WORD = 0x21, WORDS_BANK = VER(0xDE, 0xF6) };
    u8 code = LO(a);
    u16 index;

    if (code < FIRST_WORD) {
        index = W(HI(a), code << 1);
        TextCode(index, index, code);
        return;
    }
    wr8(text_word_code, code);
    index = W(HI(a), (code - FIRST_WORD) << 1);
    wr16(text_word_pointer, rd16(text_common_words + index));
    wr8(text_word_bank, WORDS_BANK);
    wr8(text_word_left, rd8(rd24(text_word_pointer)));
    inc16(text_word_pointer);
    wr8(text_reads_from, IN_COMMON_WORD);
    WorldTextWordLetter(1);
}

/*
 * @routine C2:5945 TextCodePause
 * WHAT IT DOES: A code with a number behind it stops the step.
 * HOW: The number, a length of time, is left for the caller to read.
 * WAITS: no; the caller does the waiting.
 * Entry: y: the code. Exit: nothing.
 */
void TextCodePause(u8 y)
{
    wr8(text_pause_length, rd8(rd24(text_pointer)));
    text_goes_on();
    TextCodeStop(y);
}

/*
 * @routine C2:594F TextCodeStop
 * WHAT IT DOES: A code that stops the step: the end, a new line, a new page or a wait for a button.
 * HOW: The code itself is the reason the caller finds, and the next step goes on by it.
 * WAITS: no.
 * Entry: y: the code. Exit: nothing.
 */
void TextCodeStop(u8 y)
{
    wr8(text_stop, y);
}

/*
 * @routine C2:5953 TextCodeNumber8
 * WHAT IT DOES: Puts an 8-bit number into the text.
 * HOW: The number is the next byte of the list of inserts. It becomes decimal digits without leading
 * noughts, or, where a switch asks for it, two hexadecimal digits.
 * WAITS: no.
 * Entry: the text's block. Exit: nothing.
 */
void TextCodeNumber8(void)
{
    wr8(text_insert_value, rd8(rd24(text_inserts)));
    inc16(text_inserts);
    if (rd8(text_numbers_in_hex) == 0) {
        WorldTextDigitsOfByte();
        wr16(text_digits, rd16(text_digits_made));
        wr8(text_digits + 2, rd8(text_letter_low));
        TextDigitsStart(WorldTextTrimThree());
        return;
    }
    wr16(text_insert_value_high, 0);
    wr16(text_digits_made, rd16(text_insert_value));
    WorldTextHexPair();
    WorldTextSayHexNumber(2);
}

/*
 * @routine C2:5985 TextCodeNumber16
 * WHAT IT DOES: Puts a 16-bit number into the text.
 * HOW: The number is the next word of the list of inserts. It becomes decimal digits without leading
 * noughts, or, where a switch asks for it, four hexadecimal digits, the high byte's first.
 * WAITS: no.
 * Entry: the text's block. Exit: nothing.
 */
void TextCodeNumber16(void)
{
    u16 number;

    wr16(text_insert_value, rd16(rd24(text_inserts)));
    inc16(text_inserts);
    inc16(text_inserts);
    if (rd8(text_numbers_in_hex) == 0) {
        WorldTextDigitsOfWord();
        wr16(text_digits, rd16(text_digits_made));
        wr16(text_digits + 2, rd16(text_letter_low));
        wr8(text_digits + 4, rd8(text_dots_over + 1));
        TextDigitsStart(WorldTextTrimFive());
        return;
    }
    wr16(text_insert_value_high, 0);
    number = rd16(text_insert_value);
    wr16(text_digits_made, (u16)(number << 8 | number >> 8));
    WorldTextHexPair();
    wr16(text_digits_made, rd16(text_insert_value));
    WorldTextHexPair();
    WorldTextSayHexNumber(4);
}

/*
 * @routine C2:59C8 TextCodeNumber24
 * WHAT IT DOES: Puts a 24-bit number into the text, always in decimal.
 * HOW: The number is the next three bytes of the list of inserts. Its eight digits are copied and the
 * leading noughts dropped.
 * WAITS: no.
 * Entry: the text's block. Exit: nothing.
 */
void TextCodeNumber24(void)
{
    wr16(text_insert_value, rd16(rd24(text_inserts)));
    wr8(text_insert_value_high, rd8(rd24(text_inserts) + 2));
    wr16(text_inserts, (u16)(rd16(text_inserts) + 3));
    WorldTextDigitsOfLong();
    wr16(text_digits, rd16(text_digits_made));
    wr16(text_digits + 2, rd16(text_letter_low));
    wr16(text_digits + 4, rd16(text_dots_over + 1));
    wr16(text_digits + 6, rd16(text_digit_found + 1));
    TextDigitsStart(WorldTextTrimEight());
}

/*
 * @routine C2:59FC TextDigitsStart
 * WHAT IT DOES: The reader goes on in the digits of a number.
 * HOW: Sets how many there are, where they lie and what kind they are, and draws the first.
 * WAITS: no.
 * Entry: a: how many digits. Exit: nothing.
 */
void TextDigitsStart(u8 a)
{
    enum { DIGITS = 0x0240 };

    wr8(text_word_left, a);
    wr16(text_word_pointer, DIGITS);
    wr8(text_word_bank, 0);
    wr8(text_reads_from, IN_DIGITS);
    WorldTextDigit(0);
}
