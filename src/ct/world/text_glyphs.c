/* Drawing one letter of a text into tiles in work RAM.
   A letter is 12 rows of up to 12 dots in four colours. */
#include "ct.h"

enum {
    FONT_BANK = 0xFF,
    WIDE_PART = 0x2060,                 /* the left 8 dots of each letter: 12 rows of two bytes */
    NARROW_PART = VER(0x3860, 0x6860),  /* the right 4 dots, two letters to 24 bytes */
    GLYPH_BYTES = 24,
    ENGINE_BANK = 0xC2
};

/* Eight times a number, noted, and twice that added to it: 24 times, plus the bit shifted out. */
static u16 times_24(u16 n)
{
    u16 eight = (u16)(n << 3);

    wr16(text_long_step, eight);
    return (u16)((u16)(eight << 1) + rd16(text_long_step) + (eight >> 15));
}

/*
 * @routine C2:5DC4 WorldTextDrawLetter
 * WHAT IT DOES: Draws one letter where the text's pen stands, and moves the pen on by the letter's width.
 * HOW: The font is in two parts: 8 dots of every letter, and the 4 dots on their right, of which
 * two letters share a byte. The pen counts dots: its low three bits are the shift inside a
 * tile, the rest the tile. The rows go 8 dots down into the picture. The low four bits of the
 * text's style choose tiles of 16 or 32 bytes. The US version has a table of widths, from
 * letter $A0 on; it is read for smaller numbers too, 256 further on. In the Japanese version every letter is
 * 12 dots wide.
 * WAITS: no.
 * Entry: the glyph's number and the pen are noted. Exit: A, whose high byte is 0.
 */
u16 WorldTextDrawLetter(void)
{
#if !JP
    u8 width;
#endif

    wr16(text_font_wide_part, (u16)(times_24(rd16(text_letter)) + WIDE_PART));
    wr16(text_font_narrow_part, (u16)(times_24(rd16(text_letter) >> 1) + NARROW_PART));
    wr16(text_insert_value_high, rd16(text_pixel_x) & 7);
    wr16(text_draw_place, (u16)(rd16(text_letters_pointer) + 8));
    wr8(text_draw_place + 2, rd8(text_letters_pointer_bank));
    wr8(text_font_wide_part + 2, FONT_BANK);
    wr8(text_font_narrow_part + 2, FONT_BANK);
    wr8(text_tile_index, (rd8(text_pixel_x) & 0xF8) >> 2);
    wr8(text_tile_index + 1, 0);
    wr8(text_letter_low, rd8(text_letter));
    if ((rd8(text_manner) & 0x0F) == 0) {
        WorldTextDrawRows();
    } else {
        WorldTextDrawRowsDeep();
    }
#if !JP
    width = rd8(text_letter_widths + (u8)(rd8(text_letter) - 0xA0));
    wr8(text_pixel_x, (u8)(width + rd8(text_pixel_x)));
#else
    wr8(text_pixel_x, (u8)(rd8(text_pixel_x) + 12));
#endif
    inc8(text_letters_in_line);
    return 0;
}

/* On to the next byte of the letter and of the picture: the other half of a row, or the next row. */
static void next_byte(void)
{
    inc16(text_digits_made);
    inc16(text_draw_place);
}

/*
 * @routine C2:5E36 WorldTextDrawRows
 * WHAT IT DOES: Draws the 12 rows of a letter into tiles of four colours.
 * HOW: Four rows into the lower half of a tile, then on to the tile below, a line of 16 tiles
 * further on, and eight more. A row is two bytes, one for each bit of the colour.
 * WAITS: no.
 * Entry: the places in the font and the picture are noted. Exit: nothing.
 */
void WorldTextDrawRows(void)
{
    wr8(text_insert_value, 4);
    wr8(text_digits_made, 0);
    wr8(text_letter_row_high, 0);
    do {
        WorldTextDrawRow();
        next_byte();
        WorldTextDrawRow();
        next_byte();
    } while (dec8(text_insert_value) != 0);
    wr16(text_draw_place, (u16)(rd16(text_draw_place) + 0xF0));
    wr8(text_insert_value, 8);
    do {
        WorldTextDrawRow();
        next_byte();
        WorldTextDrawRow();
        next_byte();
    } while (dec8(text_insert_value) != 0);
}

/* The 12 dots of one byte row: the left 8 in the high byte, the right 4 below them. */
static u16 row_dots(void)
{
    u16 at = rd16(text_digits_made);
    u8 left = rd8(rd24(text_font_wide_part) + at);
    u8 right;

    if (rd8(text_letter_low) & 1) {
        right = (u8)(rd8(rd24(text_font_narrow_part) + at) << 4);
    } else {
        right = rd8(rd24(text_font_narrow_part) + at) & 0xF0;
    }
    wr16(text_dots_over, 0);
    return W(left, right);
}

/* The shift inside a tile as an index into a table of routines. */
static u16 shift_index(void)
{
    return (u16)((rd16(text_insert_value_high) & 0xFF) << 1);
}

/*
 * @routine C2:5E89 WorldTextDrawRow
 * WHAT IT DOES: Draws one byte row of a letter into tiles of four colours.
 * HOW: Puts the letter's 12 dots together, takes the high or the low half of the shared byte
 * by the letter's number, and leaves the shifting to one of eight routines.
 * WAITS: no.
 * Entry: the places in the font and the picture are noted. Exit: nothing.
 */
void WorldTextDrawRow(void)
{
    u16 dots = row_dots();

    WorldTextRowShift(shift_index(), dots);
}

/* One dot to the left, the bit that falls out going into the byte at $0263. */
static u16 shift_left(u16 dots)
{
    u16 over = rd16(text_dots_over);

    wr16(text_dots_over, (u16)(over << 1 | dots >> 15));
    return (u16)(dots << 1);
}

/*
 * @routine C2:5EBF WorldTextRowShift0
 * WHAT IT DOES: Draws a row that begins at the edge of a tile.
 * HOW: The right part first, then the left one; what was there is written over.
 * WAITS: no.
 * Entry: A, the 12 dots. Exit: nothing.
 */
void WorldTextRowShift0(u16 dots)
{
    u16 at = rd16(text_tile_index);
    u16 column = rd16(text_columns_four_colours_next + at);

    wr8(rd24(text_draw_place) + column, LO(dots));
    column = rd16(text_columns_four_colours + at);
    wr8(rd24(text_draw_place) + column, HI(dots));
}

/*
 * @routine C2:5ECF WorldTextRowShift4
 * WHAT IT DOES: Draws a row that begins 4 dots into a tile.
 * HOW: One shift, and on to the routine for 3.
 * WAITS: no.
 * Entry: A, the 12 dots. Exit: nothing.
 */
void WorldTextRowShift4(u16 dots)
{
    WorldTextRowShift3(dots >> 1);
}

/*
 * @routine C2:5ED0 WorldTextRowShift3
 * WHAT IT DOES: Draws a row that begins 3 dots into a tile.
 * HOW: One shift, and on to the routine for 2.
 * WAITS: no.
 * Entry: A, the 12 dots. Exit: nothing.
 */
void WorldTextRowShift3(u16 dots)
{
    WorldTextRowShift2(dots >> 1);
}

/*
 * @routine C2:5ED1 WorldTextRowShift2
 * WHAT IT DOES: Draws a row that begins 2 dots into a tile.
 * HOW: One shift, and on to the routine for 1.
 * WAITS: no.
 * Entry: A, the 12 dots. Exit: nothing.
 */
void WorldTextRowShift2(u16 dots)
{
    WorldTextRowShift1(dots >> 1);
}

/* Shifted to the right, the letter reaches into two tiles. */
static void put_two(u32 left, u32 right, u16 dots)
{
    u16 at = rd16(text_tile_index);
    u16 column = rd16(right + at);

    wr8(rd24(text_draw_place) + column, LO(dots));
    column = rd16(left + at);
    dots = HI(dots);
    dots |= rd8(rd24(text_draw_place) + column);
    wr8(rd24(text_draw_place) + column, (u8)dots);
}

/*
 * @routine C2:5ED2 WorldTextRowShift1
 * WHAT IT DOES: Draws a row that begins 1 dot into a tile, or further in after the shifts of
 * the routines before it.
 * HOW: The tile on the right is written over, the one on the left keeps the dots it has.
 * WAITS: no.
 * Entry: A, the 12 dots. Exit: nothing.
 */
void WorldTextRowShift1(u16 dots)
{
    put_two(text_columns_four_colours, text_columns_four_colours_next, dots >> 1);
}

/*
 * @routine C2:5EE5 WorldTextRowShift5
 * WHAT IT DOES: Draws a row that begins 5 dots into a tile.
 * HOW: Shifts to the left instead, three times in all, and starts a tile further on: one
 * shift here, and on to the routine for 6.
 * WAITS: no.
 * Entry: A, the 12 dots. Exit: nothing.
 */
void WorldTextRowShift5(u16 dots)
{
    WorldTextRowShift6(shift_left(dots));
}

/*
 * @routine C2:5EE8 WorldTextRowShift6
 * WHAT IT DOES: Draws a row that begins 6 dots into a tile.
 * HOW: One shift to the left, and on to the routine for 7.
 * WAITS: no.
 * Entry: A, the 12 dots. Exit: nothing.
 */
void WorldTextRowShift6(u16 dots)
{
    WorldTextRowShift7(shift_left(dots));
}

/* Shifted to the left, the letter reaches into three tiles. */
static void put_three(u32 left, u32 middle, u32 right, u16 dots)
{
    u16 at = rd16(text_tile_index);
    u16 column = rd16(right + at);
    u8 first;

    wr8(rd24(text_draw_place) + column, LO(dots));
    column = rd16(middle + at);
    wr8(rd24(text_draw_place) + column, HI(dots));
    column = rd16(left + at);
    first = rd8(text_dots_over);
    first |= rd8(rd24(text_draw_place) + column);
    wr8(rd24(text_draw_place) + column, first);
}

/*
 * @routine C2:5EEB WorldTextRowShift7
 * WHAT IT DOES: Draws a row that begins 7 dots into a tile, or less far in after the shifts of
 * the routines before it.
 * HOW: The row reaches into three tiles. The first keeps the dots it has.
 * WAITS: no.
 * Entry: A, the 12 dots. Exit: nothing.
 */
void WorldTextRowShift7(u16 dots)
{
    put_three(text_columns_four_colours, text_columns_four_colours_next, text_columns_four_colours_after,
        shift_left(dots));
}

/*
 * @routine C2:5F07 WorldTextDrawRowsDeep
 * WHAT IT DOES: Draws the 12 rows of a letter into tiles of 16 colours, of which it uses the first four.
 * HOW: As for tiles of four colours, with a line of tiles twice as long.
 * WAITS: no.
 * Entry: the places in the font and the picture are noted. Exit: nothing.
 */
void WorldTextDrawRowsDeep(void)
{
    wr8(text_insert_value, 4);
    wr8(text_digits_made, 0);
    wr8(text_letter_row_high, 0);
    do {
        WorldTextDrawRowDeep();
        next_byte();
        WorldTextDrawRowDeep();
        next_byte();
    } while (dec8(text_insert_value) != 0);
    wr16(text_draw_place, (u16)(rd16(text_draw_place) + 0x1F0));
    wr8(text_insert_value, 8);
    do {
        WorldTextDrawRowDeep();
        next_byte();
        WorldTextDrawRowDeep();
        next_byte();
    } while (dec8(text_insert_value) != 0);
}

/*
 * @routine C2:5F5A WorldTextDrawRowDeep
 * WHAT IT DOES: Draws one byte row of a letter into tiles of 16 colours.
 * HOW: As for tiles of four colours, with eight routines of its own.
 * WAITS: no.
 * Entry: the places in the font and the picture are noted. Exit: nothing.
 */
void WorldTextDrawRowDeep(void)
{
    u16 dots = row_dots();

    WorldTextDeepShift(shift_index(), dots);
}

/*
 * @routine C2:5F90 WorldTextDeepShift0
 * WHAT IT DOES: Draws a row that begins at the edge of a tile of 16 colours.
 * HOW: The right part first, then the left one; what was there is written over.
 * WAITS: no.
 * Entry: A, the 12 dots. Exit: nothing.
 */
void WorldTextDeepShift0(u16 dots)
{
    u16 at = rd16(text_tile_index);
    u16 column = rd16(text_columns_sixteen_colours_next + at);

    wr8(rd24(text_draw_place) + column, LO(dots));
    column = rd16(text_columns_sixteen_colours + at);
    wr8(rd24(text_draw_place) + column, HI(dots));
}

/*
 * @routine C2:5FA0 WorldTextDeepShift4
 * WHAT IT DOES: Draws a row that begins 4 dots into a tile of 16 colours.
 * HOW: One shift, and on to the routine for 3.
 * WAITS: no.
 * Entry: A, the 12 dots. Exit: nothing.
 */
void WorldTextDeepShift4(u16 dots)
{
    WorldTextDeepShift3(dots >> 1);
}

/*
 * @routine C2:5FA1 WorldTextDeepShift3
 * WHAT IT DOES: Draws a row that begins 3 dots into a tile of 16 colours.
 * HOW: One shift, and on to the routine for 2.
 * WAITS: no.
 * Entry: A, the 12 dots. Exit: nothing.
 */
void WorldTextDeepShift3(u16 dots)
{
    WorldTextDeepShift2(dots >> 1);
}

/*
 * @routine C2:5FA2 WorldTextDeepShift2
 * WHAT IT DOES: Draws a row that begins 2 dots into a tile of 16 colours.
 * HOW: One shift, and on to the routine for 1.
 * WAITS: no.
 * Entry: A, the 12 dots. Exit: nothing.
 */
void WorldTextDeepShift2(u16 dots)
{
    WorldTextDeepShift1(dots >> 1);
}

/*
 * @routine C2:5FA3 WorldTextDeepShift1
 * WHAT IT DOES: Draws a row that begins 1 dot into a tile of 16 colours, or further in after
 * the shifts of the routines before it.
 * HOW: The tile on the right is written over, the one on the left keeps the dots it has.
 * WAITS: no.
 * Entry: A, the 12 dots. Exit: nothing.
 */
void WorldTextDeepShift1(u16 dots)
{
    put_two(text_columns_sixteen_colours, text_columns_sixteen_colours_next, dots >> 1);
}

/*
 * @routine C2:5FB6 WorldTextDeepShift5
 * WHAT IT DOES: Draws a row that begins 5 dots into a tile of 16 colours.
 * HOW: Shifts to the left instead, three times in all, and starts a tile further on: one
 * shift here, and on to the routine for 6.
 * WAITS: no.
 * Entry: A, the 12 dots. Exit: nothing.
 */
void WorldTextDeepShift5(u16 dots)
{
    WorldTextDeepShift6(shift_left(dots));
}

/*
 * @routine C2:5FB9 WorldTextDeepShift6
 * WHAT IT DOES: Draws a row that begins 6 dots into a tile of 16 colours.
 * HOW: One shift to the left, and on to the routine for 7.
 * WAITS: no.
 * Entry: A, the 12 dots. Exit: nothing.
 */
void WorldTextDeepShift6(u16 dots)
{
    WorldTextDeepShift7(shift_left(dots));
}

/*
 * @routine C2:5FBC WorldTextDeepShift7
 * WHAT IT DOES: Draws a row that begins 7 dots into a tile of 16 colours, or less far in after
 * the shifts of the routines before it.
 * HOW: The row reaches into three tiles. The first keeps the dots it has.
 * WAITS: no.
 * Entry: A, the 12 dots. Exit: nothing.
 */
void WorldTextDeepShift7(u16 dots)
{
    put_three(text_columns_sixteen_colours, text_columns_sixteen_colours_next,
        text_columns_sixteen_colours_after, shift_left(dots));
}
