/* The start of a text and its steps, for all text windows: the field's, the world's and the
 * battle's. A text is begun with its number and a list; each step then draws some letters. The
 * state of a text is a small block of work RAM. */
#include "ct.h"

/* The left margins letters start at. */
enum { MARGIN_WINDOW = 0x08, MARGIN_SHIFT = 0x08, ONE_LINE = 2 };

/*
 * @routine C2:57DF TextStart
 * WHAT IT DOES: Begins a text: finds it in its list and sets the state so that the next step draws the
 * first letter.
 * HOW: The list holds 16-bit addresses in its own bank. Letters start 8 pixels in, or at the very left
 * where there is one line only or the margin is switched off. The numbers a text can show are
 * taken from the start of the text's own block of work RAM on.
 * WAITS: no.
 * Entry: the text's number, its list and the way of drawing in the text's block. Exit: a: 0; x: 0; y: the
 * low byte of twice the text's number.
 */
struct r_a16_x8_y8 TextStart(void)
{
    enum { NO_MARGIN = 0x80, NEW_PAGE = 4, INSERTS = 0x0200 };
    u16 entry = (u16)((rd16(text_number) & 0x00FF) << 1);

    wr16(text_pointer, rd16(rd24(text_list_pointer) + entry));
    wr8(text_pointer + 2, rd8(text_list_bank));
    wr8(text_reads_from, 0);
    wr8(text_pixel_x, rd8(text_manner) == ONE_LINE ? 0 : MARGIN_WINDOW);
    if ((rd8(text_manner) & NO_MARGIN) != 0) {
        wr8(text_pixel_x, 0);
    }
    wr8(text_stop, NEW_PAGE);
    wr16(text_inserts, INSERTS);
    wr8(text_inserts + 2, 0);
    wr8(text_letters_in_line, 0);
    return (struct r_a16_x8_y8){ 0, 0, LO(entry) };
}

/*
 * @routine C2:5823 TextStep
 * WHAT IT DOES: One step of a text: draws as many letters as it was asked for, or up to the next pause.
 * HOW: What stopped the text last is dealt with first; it can be over. Then the reader goes on where it
 * was: in the text itself, in a common word, in a number, or in a word put in.
 * WAITS: no.
 * Entry: the text's block, with the number of letters. Exit: a: only its high byte means anything, 0; the
 * block says why the step ended.
 */
u16 TextStep(void)
{
    u8 index;

    if (!TextResume(0)) {
        index = (u8)(rd8(text_reads_from) << 1);
        TextReadFrom(index, index);
    }
    return 0;
}

/*
 * @routine C2:584A TextResume
 * WHAT IT DOES: Deals with what stopped the text at the last step: a new line, a new page, a pause, the
 * end.
 * HOW: The reason, which is the code met in the text, picks the handler.
 * WAITS: no.
 * Entry: a: only its high byte means anything, 0. Exit: carry set if the text is over.
 */
bool TextResume(u16 a)
{
    return TextResumeAfter(W(HI(a), rd8(text_stop) << 1));
}

/*
 * @routine C2:5893 TextIsOver
 * WHAT IT DOES: The text is over: nothing more is drawn.
 * HOW: Returns with carry set.
 * WAITS: no.
 * Entry: nothing. Exit: carry set.
 */
bool TextIsOver(void)
{
    return true;
}

/*
 * @routine C2:5895 TextGoesOn
 * WHAT IT DOES: The text goes on where it stopped, on the same line.
 * HOW: Nothing to set.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear.
 */
bool TextGoesOn(void)
{
    return TextLineReady();
}

/*
 * @routine C2:5897 TextNewLine
 * WHAT IT DOES: The text goes on at the start of a new line.
 * HOW: The margin is that of the window.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear.
 */
bool TextNewLine(void)
{
    return TextNewLineAt(MARGIN_WINDOW);
}

#if JP
/*
 * @routine_jp C2:58A4 TextNewLineIndentedJapan
 * WHAT IT DOES: The text goes on at the start of a new line that is set in.
 * HOW: The margin is 32 pixels, wider than in the American version.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear.
 */
bool TextNewLineIndentedJapan(void)
{
    enum { MARGIN_INDENTED = 0x20 };

    return TextNewLineAt(MARGIN_INDENTED);
}
#endif

#if !JP
/*
 * @routine C2:589B TextNewLineIndented
 * WHAT IT DOES: The text goes on at the start of a new line that is set in.
 * HOW: The margin is 20 pixels.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear.
 */
bool TextNewLineIndented(void)
{
    enum { MARGIN_INDENTED = 0x14 };

    return TextNewLineAt(MARGIN_INDENTED);
}
#endif

/*
 * @routine C2:589D TextNewLineAt
 * WHAT IT DOES: The text goes on at the start of a new line.
 * HOW: Sets the margin and the count of letters. Where there is one line only, letters start 8 pixels
 * further left.
 * WAITS: no.
 * Entry: a: the margin in pixels. Exit: carry clear.
 */
bool TextNewLineAt(u8 a)
{
    wr8(text_pixel_x, a);
    wr8(text_letters_in_line, 0);
    if ((rd8(text_manner) & 0x0F) == ONE_LINE) {
        wr8(text_pixel_x, (u8)(rd8(text_pixel_x) - MARGIN_SHIFT));
    }
    return TextLineReady();
}

/*
 * @routine C2:58B0 TextLineReady
 * WHAT IT DOES: The next letter can be drawn.
 * HOW: Returns with carry clear.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear.
 */
bool TextLineReady(void)
{
    return false;
}
