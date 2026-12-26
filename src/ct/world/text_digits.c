/* Numbers for the texts: taken apart into digits, and their leading zeros left out. */
#include "ct.h"

/* Adds one base 16 digit to the glyphs of a number. The index is twice the digit. */
static void add_digit(u16 index)
{
    u16 glyph = rd16(text_hex_digit_letters + index);
    u16 at = rd16(text_insert_value_high);

    if (glyph >= 0x100) {
        wr16(DP(text_digits, at), W(LO(glyph), HI(glyph)));
        inc16(text_insert_value_high);
        inc16(text_insert_value_high);
    } else {
        wr16(DP(text_digits, at), glyph);
        inc16(text_insert_value_high);
    }
}

/*
 * @routine C2:5CC0 WorldTextHexPair
 * WHAT IT DOES: Adds the two base 16 digits of a byte to the glyphs of a number.
 * HOW: A table gives each digit's glyph; one whose number needs two bytes is written high byte
 * first. The place in the list moves on with it.
 * WAITS: no.
 * Entry: the byte and the place in the list are noted. Exit: nothing.
 */
void WorldTextHexPair(void)
{
    add_digit((rd16(text_digits_made) & 0xF0) >> 3);
    add_digit((u16)((rd16(text_digits_made) & 0x0F) << 1));
}

/* Moves the digits one place to the front, two at a time after the first `single` ones. */
static void digits_forward(bool single, u8 pairs)
{
    u32 at = text_digits;

    if (single) {
        wr8(at, rd8(at + 1));
        at++;
    }
    for (; pairs != 0; pairs--) {
        wr16(at, rd16(at + 1));
        at += 2;
    }
}

/*
 * @routine C2:5D56 WorldTextTrimEight
 * WHAT IT DOES: Leaves out the leading zeros of a number of eight digits.
 * HOW: While the first digit is 0 the others move to the front. After three it goes on in the
 * routine for five digits. The last digit stays, even if it is 0.
 * WAITS: no.
 * Entry: the digits stand at $0240. Exit: A, how many are left.
 */
u8 WorldTextTrimEight(void)
{
    if (rd8(text_digits) != 0) {
        return WorldTextTrimCount(8);
    }
    digits_forward(true, 3);
    if (rd8(text_digits) != 0) {
        return WorldTextTrimCount(7);
    }
    digits_forward(false, 3);
    if (rd8(text_digits) != 0) {
        return WorldTextTrimCount(6);
    }
    digits_forward(true, 2);
    return WorldTextTrimFive();
}

/*
 * @routine C2:5D91 WorldTextTrimFive
 * WHAT IT DOES: Leaves out the leading zeros of a number of five digits.
 * HOW: The same twice, and on in the routine for three digits.
 * WAITS: no.
 * Entry: the digits stand at $0240. Exit: A, how many are left.
 */
u8 WorldTextTrimFive(void)
{
    if (rd8(text_digits) != 0) {
        return WorldTextTrimCount(5);
    }
    digits_forward(false, 2);
    if (rd8(text_digits) != 0) {
        return WorldTextTrimCount(4);
    }
    digits_forward(true, 1);
    return WorldTextTrimThree();
}

/*
 * @routine C2:5DAD WorldTextTrimThree
 * WHAT IT DOES: Leaves out the leading zeros of a number of three digits.
 * HOW: The same twice. One digit always stays.
 * WAITS: no.
 * Entry: the digits stand at $0240. Exit: A, how many are left.
 */
u8 WorldTextTrimThree(void)
{
    if (rd8(text_digits) != 0) {
        return WorldTextTrimCount(3);
    }
    digits_forward(false, 1);
    if (rd8(text_digits) != 0) {
        return WorldTextTrimCount(2);
    }
    digits_forward(true, 0);
    return WorldTextTrimCount(1);
}

/*
 * @routine C2:5DC2 WorldTextTrimCount
 * WHAT IT DOES: Hands back how many digits are left.
 * HOW: The common end of the three routines before it.
 * WAITS: no.
 * Entry: Y, the digits. Exit: A, the same.
 */
u8 WorldTextTrimCount(u8 digits)
{
    return digits;
}

/*
 * @routine C2:614B WorldDivideByBits
 * WHAT IT DOES: Finds one decimal digit of a number, or two: how often a step fits into it.
 * HOW: Subtracts the step if it fits, shifts the answer into the result, halves the step and
 * goes on for as many bits as asked. The step is begun at the digit's value times 8, 4 or 2.
 * With a 16-bit A everything is a word: the number, the step and the result.
 * WAITS: no.
 * Entry: A, the number; Y, the bits; the step is noted. Exit: A, what is left; Y is 4, for the next digit.
 */
struct r_a8_y16 WorldDivideByBits(u8 number, u16 bits)
{
    wr8(text_digit_found, 0);
    do {
        u8 fits = number >= rd8(text_insert_value_high);

        if (fits) {
            number = (u8)(number - rd8(text_insert_value_high));
        }
        wr8(text_digit_found, (u8)(rd8(text_digit_found) << 1 | fits));
        wr8(text_insert_value_high, rd8(text_insert_value_high) >> 1);
        bits--;
    } while (bits != 0);
    return (struct r_a8_y16){ number, 4 };
}

struct r_a16_y16 WorldDivideByBits_a16(u16 number, u16 bits)
{
    wr16(text_digit_found, 0);
    do {
        u16 fits = number >= rd16(text_insert_value_high);

        if (fits) {
            number = (u16)(number - rd16(text_insert_value_high));
        }
        wr16(text_digit_found, (u16)(rd16(text_digit_found) << 1 | fits));
        wr16(text_insert_value_high, rd16(text_insert_value_high) >> 1);
        bits--;
    } while (bits != 0);
    return (struct r_a16_y16){ number, 4 };
}

/*
 * @routine C2:615E WorldTextDigitsOfByte
 * WHAT IT DOES: Takes a byte apart into its three decimal digits.
 * HOW: Two bits of answer for the hundreds, four for the tens; what is left is the units. Each
 * answer is stored as a word, whose second byte the next one writes over.
 * WAITS: no.
 * Entry: the number is noted. Exit: nothing.
 */
void WorldTextDigitsOfByte(void)
{
    struct r_a8_y16 r;
    u8 number = rd8(text_insert_value);

    wr16(text_insert_value_high, 200);
    r = WorldDivideByBits(number, 2);
    wr16(text_digits_made, rd16(text_digit_found));
    wr16(text_insert_value_high, 80);
    r = WorldDivideByBits(r.a, r.y);
    wr16(text_letter_row_high, rd16(text_digit_found));
    wr8(text_letter_low, r.a);
}

/*
 * @routine C2:6180 WorldTextDigitsOfWord
 * WHAT IT DOES: Takes a 16-bit number apart into its five decimal digits.
 * HOW: Three bits of answer for the ten thousands and four for each digit after it; what is left
 * is the units.
 * WAITS: no.
 * Entry: the number is noted. Exit: nothing.
 */
void WorldTextDigitsOfWord(void)
{
    static const u16 steps[] = { 40000, 8000, 800, 80 };
    u16 number = rd16(text_insert_value);
    u16 bits = 3;
    struct r_a16_y16 r;
    u16 i;

    for (i = 0; i < 4; i++) {
        wr16(text_insert_value_high, steps[i]);
        r = WorldDivideByBits_a16(number, bits);
        bits = r.y;
        wr16(text_digits_made + i, rd16(text_digit_found));
        number = r.a;
    }
    wr16(text_dots_over + 1, number);
}

/*
 * @routine C2:61BD WorldTextDigitsOfLong
 * WHAT IT DOES: Takes a 24-bit number apart into its eight decimal digits.
 * HOW: One bit of answer for the ten millions and four for each digit after it; what is left is
 * the units.
 * WAITS: no.
 * Entry: the number is noted. Exit: nothing.
 */
void WorldTextDigitsOfLong(void)
{
    /* 8 times each digit's value; for the first, the value itself. */
    static const u32 steps[] = { 10000000, 8000000, 800000, 80000, 8000, 800, 80 };
    u16 bits = 1;
    u16 i;

    for (i = 0; i < 7; i++) {
        wr16(text_long_step, (u16)steps[i]);
        wr8(text_tile_index, (u8)(steps[i] >> 16));
        bits = WorldDivideLongByBits(bits);
        wr16(text_digits_made + i, rd16(text_long_digit_found));
    }
    wr8(text_digits_made + 7, rd8(text_insert_value));
}

/* Takes the step off the number, a byte at a time, and says whether it fits. */
static bool subtract_step(bool keep)
{
    bool c = true;
    u16 i;

    for (i = 0; i < 3; i++) {
        u8 number = rd8(text_insert_value + i);
        u8 rest = sub8(number, rd8(text_long_step + i), &c);

        if (keep) {
            wr8(text_insert_value + i, rest);
        }
    }
    return c;
}

/*
 * @routine C2:6231 WorldDivideLongByBits
 * WHAT IT DOES: Finds one decimal digit of a 24-bit number.
 * HOW: Tries whether the step fits, subtracts it if so, shifts the answer into the result, halves the
 * step and goes on for as many bits as asked.
 * WAITS: no.
 * Entry: Y, the bits; the number and the step are noted. Exit: Y is 4, for the next digit.
 */
u16 WorldDivideLongByBits(u16 bits)
{
    wr8(text_long_digit_found, 0);
    do {
        bool fits = subtract_step(false);
        u8 high, middle, low;

        if (fits) {
            subtract_step(true);
        }
        wr8(text_long_digit_found, (u8)(rd8(text_long_digit_found) << 1 | fits));
        high = rd8(text_tile_index);
        wr8(text_tile_index, high >> 1);
        middle = rd8(text_long_step + 1);
        wr8(text_long_step + 1, (u8)(middle >> 1 | high << 7));
        low = rd8(text_long_step);
        wr8(text_long_step, (u8)(low >> 1 | middle << 7));
        bits--;
    } while (bits != 0);
    return 4;
}
