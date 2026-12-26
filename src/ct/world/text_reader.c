/* Reading on in a name, a word or a number that a text code has put into a text. */
#include "ct.h"

/* The text's state when this step has written all its letters. */
enum { TEXT_STEP_DONE = 0x10 };

/* What is over after a letter: the word, the number of letters of this step, or neither. */
enum { WORD_GOES_ON = 1, STEP_GOES_ON = 2 };

enum { FIRST_DIGIT = VER(0xD4, 0x73) };     /* the glyph of 0 */

/* The next letter's glyph: one byte, or two when the first is 1 or 2, the high byte. */
static void read_glyph(u16 a)
{
    u16 glyph = W(HI(a), rd8(rd24(text_word_pointer)));

    inc16(text_word_pointer);
    if (LO(glyph) == 1 || LO(glyph) == 2) {
        glyph = W(glyph, rd8(rd24(text_word_pointer)));
        inc16(text_word_pointer);
    }
    wr16(text_letter, glyph);
}

/* Counts the letter just drawn. The result picks one of the four ways on; its high byte is the drawing's. */
static u16 way_on(u16 a)
{
    u8 on = 0;

    if (dec8(text_word_left) != 0) {
        on |= WORD_GOES_ON;
    }
    if (dec8(text_letters_per_call) != 0) {
        on |= STEP_GOES_ON;
    }
    return W(HI(a), on << 1);
}

/*
 * @routine C2:5BF5 WorldTextWordLetter
 * WHAT IT DOES: Writes the next letter of a name or a word, and goes on as far as this step may.
 * HOW: The letter is read and drawn, then two counts go down: the letters left of the word and
 * those left of the step. A table of four has the way on.
 * WAITS: no.
 * Entry: the high byte of A is that of a one byte glyph's number; it is 0 in the game. Exit: nothing.
 */
void WorldTextWordLetter(u16 a)
{
    u16 way;

    read_glyph(a);
    way = way_on(WorldTextDrawLetter());
    WorldTextAfterWordLetter(way, way);
}

/*
 * @routine C2:5C30 WorldTextWordAndStepOver
 * WHAT IT DOES: The word and the step end with the same letter.
 * HOW: The next step reads the text itself again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldTextWordAndStepOver(void)
{
    wr8(text_reads_from, 0);
    WorldTextWordStepOver();
}

/*
 * @routine C2:5C32 WorldTextWordStepOver
 * WHAT IT DOES: The step is over in the middle of a word.
 * HOW: Notes it in the text's state.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldTextWordStepOver(void)
{
    wr8(text_stop, TEXT_STEP_DONE);
}

/*
 * @routine C2:5C37 WorldTextWordOver
 * WHAT IT DOES: The word is over and the step is not: goes on with the text itself.
 * HOW: A jump into the reader of the text.
 * WAITS: no.
 * Entry: the high byte of A, 0 in the game. Exit: nothing.
 */
void WorldTextWordOver(u16 a)
{
    wr8(text_reads_from, 0);
    TextReadNext(a);
}

/*
 * @routine C2:5C3C WorldTextWordGoesOn
 * WHAT IT DOES: Neither is over: the word's next letter.
 * HOW: Back to the start.
 * WAITS: no.
 * Entry: the high byte of A, 0 in the game. Exit: nothing.
 */
void WorldTextWordGoesOn(u16 a)
{
    WorldTextWordLetter(a);
}

/*
 * @routine C2:5C3E WorldTextDigit
 * WHAT IT DOES: Writes the next digit of a number, and goes on as far as this step may.
 * HOW: The digits are the values 0 to 9; the glyph of 0 is added to them. The rest is as with a word.
 * WAITS: no.
 * Entry: the high byte of A goes into the glyph's number; it is 0 in the game. Exit: nothing.
 */
void WorldTextDigit(u16 a)
{
    u8 digit = rd8(rd24(text_word_pointer));
    u16 way;

    wr16(text_letter, W(HI(a), digit + FIRST_DIGIT));
    inc16(text_word_pointer);
    way = way_on(WorldTextDrawLetter());
    WorldTextAfterNumberDigit(way, way);
}

/*
 * @routine C2:5C69 WorldTextNumberAndStepOver
 * WHAT IT DOES: The number and the step end with the same digit.
 * HOW: The next step reads the text itself again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldTextNumberAndStepOver(void)
{
    wr8(text_reads_from, 0);
    WorldTextNumberStepOver();
}

/*
 * @routine C2:5C6B WorldTextNumberStepOver
 * WHAT IT DOES: The step is over in the middle of a number.
 * HOW: Notes it in the text's state.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldTextNumberStepOver(void)
{
    wr8(text_stop, TEXT_STEP_DONE);
}

/*
 * @routine C2:5C70 WorldTextNumberOver
 * WHAT IT DOES: The number is over and the step is not: goes on with the text itself.
 * HOW: A jump into the reader of the text.
 * WAITS: no.
 * Entry: the high byte of A, 0 in the game. Exit: nothing.
 */
void WorldTextNumberOver(u16 a)
{
    wr8(text_reads_from, 0);
    TextReadNext(a);
}

/*
 * @routine C2:5C75 WorldTextNumberGoesOn
 * WHAT IT DOES: Neither is over: the number's next digit.
 * HOW: Back to the start.
 * WAITS: no.
 * Entry: the high byte of A, 0 in the game. Exit: nothing.
 */
void WorldTextNumberGoesOn(u16 a)
{
    WorldTextDigit(a);
}

/*
 * @routine C2:5C77 WorldTextHexDigit
 * WHAT IT DOES: Writes the next digit of a number in base 16, and goes on as far as this step may.
 * HOW: The digits stand ready as glyphs. Otherwise it is the same as with a word.
 * WAITS: no.
 * Entry: the high byte of A is that of a one byte glyph's number; it is 0 in the game. Exit: nothing.
 */
void WorldTextHexDigit(u16 a)
{
    u16 way;

    read_glyph(a);
    way = way_on(WorldTextDrawLetter());
    WorldTextAfterHexDigit(way, way);
}

/*
 * @routine C2:5CB2 WorldTextHexAndStepOver
 * WHAT IT DOES: The number in base 16 and the step end with the same digit.
 * HOW: The next step reads the text itself again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldTextHexAndStepOver(void)
{
    wr8(text_reads_from, 0);
    WorldTextHexStepOver();
}

/*
 * @routine C2:5CB4 WorldTextHexStepOver
 * WHAT IT DOES: The step is over in the middle of a number in base 16.
 * HOW: Notes it in the text's state.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldTextHexStepOver(void)
{
    wr8(text_stop, TEXT_STEP_DONE);
}

/*
 * @routine C2:5CB9 WorldTextHexOver
 * WHAT IT DOES: The number in base 16 is over and the step is not: goes on with the text itself.
 * HOW: A jump into the reader of the text.
 * WAITS: no.
 * Entry: the high byte of A, 0 in the game. Exit: nothing.
 */
void WorldTextHexOver(u16 a)
{
    wr8(text_reads_from, 0);
    TextReadNext(a);
}

/*
 * @routine C2:5CBE WorldTextHexGoesOn
 * WHAT IT DOES: Neither is over: the next digit of the number in base 16.
 * HOW: Back to the start.
 * WAITS: no.
 * Entry: the high byte of A, 0 in the game. Exit: nothing.
 */
void WorldTextHexGoesOn(u16 a)
{
    WorldTextHexDigit(a);
}

/* The place, up to `most`, of a byte that ends a name. The pointer is read again for every letter. */
static u8 letters_before(u8 end, u8 most)
{
    u16 n;

    for (n = 0; n < most; n++) {
        if (rd8(rd24(text_word_pointer) + n) == end) {
            break;
        }
    }
    return (u8)n;
}

/*
 * @routine C2:5D23 WorldTextNameLength
 * WHAT IT DOES: Counts the letters of an item's or a technique's name.
 * HOW: Up to the end mark, 10 at most in the US version and 8 in the Japanese one.
 * WAITS: no.
 * Entry: the name's place is noted. Exit: A, the letters.
 */
u8 WorldTextNameLength(void)
{
    return letters_before(VER(0xEF, 0xFF), VER(10, 8));
}

#if !JP
/*
 * @routine C2:5D34 WorldTextLongNameLength
 * WHAT IT DOES: Counts the letters of a technique's name that may have a sign before it.
 * HOW: The same with 11 letters at most. The Japanese version has no such routine.
 * WAITS: no.
 * Entry: the name's place is noted. Exit: A, the letters.
 */
u8 WorldTextLongNameLength(void)
{
    return letters_before(0xEF, 11);
}
#endif

/*
 * @routine C2:5D45 WorldTextGivenNameLength
 * WHAT IT DOES: Counts the letters of a name the player gave.
 * HOW: A 0 ends it; 5 at most.
 * WAITS: no.
 * Entry: the name's place is noted. Exit: A, the letters.
 */
u8 WorldTextGivenNameLength(void)
{
    return letters_before(0, 5);
}
