/* Numbers in the menus' texts: decimal, hexadecimal, the time played; and the names of items. */
#include "ct.h"

enum { BLANK = 0xFF, WORK_BANK = 0x7E };

/* Adds two numbers of four decimal digits each, as the processor does in decimal mode. */
static u16 add_decimal(u16 a, u16 b, bool *carry)
{
    u16 sum = 0;
    int shift;

    for (shift = 0; shift < 16; shift += 4) {
        u16 digit = (u16)((a >> shift & 0x0F) + (b >> shift & 0x0F) + *carry);

        *carry = digit > 9;
        if (*carry) {
            digit = (u16)(digit + 6);
        }
        sum |= (u16)((digit & 0x0F) << shift);
    }
    return sum;
}

/*
 * @routine C2:F114 MenuNumberWrite
 * WHAT IT DOES: Writes a number from memory in decimal digits.
 * HOW: Turns it into decimal digits, then writes as many as are asked for.
 * WAITS: no.
 * Entry: how has the bytes of the number in bits 0 and 1, bit 3 to leave a blank for a 0 even in the last
 * place, the digits less one in bits 4 to 6, bit 7 to write leading zeros, and the number's bank in the high
 * byte; at is the place in the tile map, number the offset in the bank. Exit: the high byte of A is 0; the
 * place behind the last digit.
 */
struct r_a16_x16 MenuNumberWrite(u16 how, u16 at, u16 number)
{
    u8 format;
    struct r_a16_y16 end;

    wr16(number_place, at);
    wr8(number_count, LO(how) & 0x03);
    wr8(number_count + 1, 0);
    MenuNumberToDecimal(number, HI(how));
    format = LO(how) ^ 0x80;
    wr8(number_format, format);
    wr8(number_length, format >> 4 & 0x07);
    end = MenuDigitsWrite();
    return (struct r_a16_x16){ end.a, end.y };
}

/*
 * @routine C2:F13F MenuNumberToDecimal
 * WHAT IT DOES: Turns a binary number of up to three bytes into eight decimal digits.
 * HOW: For every bit that is set its value is added from a table of the powers of 2, in the processor's
 * decimal mode.
 * WAITS: no.
 * Entry: the number's offset and bank; how many bytes. Exit: the digits, two in a byte, the lowest first; the
 * count is 0.
 */
void MenuNumberToDecimal(u16 number, u8 bank)
{
    u16 power;

    wr16(block_width, 0);
    wr16(block_height, 0);
    power = rd16(menu_zero);
    do {
        u16 bit;

        wr16(number_length, rd16(AT(bank, 0) + number) & 0x00FF);
        for (bit = 0; bit < 8; bit++) {
            u16 bits = rd16(number_length);

            wr16(number_length, bits >> 1);
            if (bits & 1) {
                bool carry = false;
                u16 value = rd16(bit_values_decimal + power);

                wr16(block_width, add_decimal(value, rd16(block_width), &carry));
                value = rd16(bit_values_decimal + 2 + power);
                wr16(block_height, add_decimal(value, rd16(block_height), &carry));
            }
            power += 4;
        }
        number++;
    } while (dec16(number_count) != 0);
}

/*
 * @routine C2:F1DA MenuDigitsWrite
 * WHAT IT DOES: Writes the decimal digits, the highest first.
 * HOW: Begins in the middle of a byte when the number of digits is odd. At the last byte leading blanks end,
 * unless bit 3 of the format says otherwise, so that a 0 shows.
 * WAITS: no.
 * Entry: the digits, how many less one, the format, the place in the tile map. Exit: the high byte of A is 0;
 * the place behind the last digit.
 */
struct r_a16_y16 MenuDigitsWrite(void)
{
    enum { ZERO_MAY_BE_BLANK = 0x08 };
    u16 at = rd16(number_place);
    u8 last = rd8(number_length);
    u16 pair = last >> 1;
    bool both = last & 1;

    do {
        if (both) {
            at = MenuDigitWrite(rd8(DP(block_width, pair)) >> 4, at);
        }
        both = true;
        if (pair == 0 && (rd8(number_format) & ZERO_MAY_BE_BLANK) == 0) {
            wr8(number_format, 0);
        }
        at = MenuDigitWrite(rd8(DP(block_width, pair)), at);
        pair--;
    } while ((pair & 0x8000) == 0);
    return (struct r_a16_y16){ 0, at };
}

/*
 * @routine C2:F20B MenuDigitWrite
 * WHAT IT DOES: Writes a decimal digit, or a blank for a leading zero.
 * HOW: Bit 7 of the format is set as long as nothing but zeros has come and they are not to be shown.
 * WAITS: no.
 * Entry: the digit in the low four bits; the place in the tile map. Exit: the next place.
 */
u16 MenuDigitWrite(u8 digit, u16 at)
{
    enum { NO_ZEROS = 0x80, FIRST_DIGIT = VER(0xD4, 0x73) };
    u8 tile;

    digit &= 0x0F;
    if (digit == 0 && (rd8(number_format) & NO_ZEROS)) {
        tile = BLANK;
    } else {
        wr8(number_format, 0);
        tile = (u8)(digit + FIRST_DIGIT);
    }
    wr8(menu_work + at, tile);
    wr8(menu_work + 1 + at, rd8(letter_attributes));
    return (u16)(at + 2);
}

/*
 * @routine C2:F227 MenuHexWrite
 * WHAT IT DOES: Writes a number of up to four bytes in hexadecimal digits.
 * HOW: Copies the number to the place of the decimal digits and writes from there.
 * WAITS: no.
 * Entry: how has the digits less one in the low byte and the number's bank in the high byte; at is the place
 * in the tile map, number the offset in the bank. Exit: the place behind the last digit.
 */
u16 MenuHexWrite(u16 how, u16 at, u16 number)
{
    u32 from = AT(HI(how), 0) + number;

    wr16(number_place, at);
    wr16(number_length, how);
    wr16(block_width, rd16(from));
    wr16(block_height, rd16(from + 2));
    return MenuHexDigitsWrite(rd16(number_place));
}

/*
 * @routine C2:F24C MenuHexDigitsWrite
 * WHAT IT DOES: Writes the hexadecimal digits, the highest first, zeros and all.
 * HOW: Begins in the middle of a byte when the number of digits is odd.
 * WAITS: no.
 * Entry: the place in the tile map; the number, how many digits less one. Exit: the place behind the last
 * digit.
 */
u16 MenuHexDigitsWrite(u16 at)
{
    u8 last = rd8(number_length);
    u16 pair = last >> 1;
    bool both = last & 1;

    do {
        if (both) {
            at = MenuHexDigitWrite(rd8(DP(block_width, pair)) >> 4, at);
        }
        both = true;
        at = MenuHexDigitWrite(rd8(DP(block_width, pair)), at);
        pair--;
    } while ((pair & 0x8000) == 0);
    return at;
}

/*
 * @routine C2:F269 MenuHexDigitWrite
 * WHAT IT DOES: Writes a hexadecimal digit.
 * HOW: A table gives the tiles. It is the Japanese version's in both: in the American letters they are not
 * digits.
 * WAITS: no.
 * Entry: the digit in the low four bits, a high byte of 0; the place in the tile map. Exit: the next place.
 */
u16 MenuHexDigitWrite(u16 digit, u16 at)
{
    wr8(menu_work + at, rd8(hex_digit_tiles + (digit & 0xFF0F)));
    wr8(menu_work + 1 + at, rd8(letter_attributes));
    return (u16)(at + 2);
}

/*
 * @routine C2:F28D MenuTimeWrite
 * WHAT IT DOES: Writes the time played: hours and minutes with a mark between them.
 * HOW: The clock is kept in single decimal digits: minutes, tens of them, hours, tens, hundreds. From a
 * hundred hours on it shows 99 and 59. The two numbers go through the common number writer, two digits each.
 * WAITS: no.
 * Entry: the place in the tile map; the clock's offset in work RAM. Exit: the high byte is 0.
 */
u16 MenuTimeWrite(u16 at, u16 clock)
{
    enum { MOST_HOURS = 99, MOST_MINUTES = 59, COLON = 0x2D, TWO_DIGITS = 0x91 };
    const u16 how = W(WORK_BANK, TWO_DIGITS);

    wr8(menu_work_22, MOST_HOURS);
    wr8(menu_work_22 + 1, MOST_MINUTES);
    if (rd8(menu_work + 4 + clock) == 0) {
        struct r_a8_y16 part = MenuTimeTwoDigits(clock);

        wr8(menu_work_22 + 1, part.a);
        part = MenuTimeTwoDigits(part.y);
        wr8(menu_work_22, part.a);
    }
    at = MenuNumberWrite(how, at, PTR(menu_work_22)).x;
    wr16(menu_work + at, (rd16(text_tile) & 0xFF00) | COLON);
    at += 2;
    return MenuNumberWrite(how, at, PTR(menu_work_22 + 1)).a;
}

/*
 * @routine C2:F2CC MenuTimeTwoDigits
 * WHAT IT DOES: Makes a number of two of the clock's digits.
 * HOW: The second digit times 10, plus the first.
 * WAITS: no.
 * Entry: the first digit's offset in work RAM. Exit: the number; the offset behind the two.
 */
struct r_a8_y16 MenuTimeTwoDigits(u16 clock)
{
    u8 twice = (u8)(rd8(menu_work + 1 + clock) * 2);
    bool carry = twice >> 6 & 1;
    u8 value;

    wr8(block_width, twice);
    value = add8((u8)(twice * 4), rd8(block_width), &carry);
    value = add8(value, rd8(menu_work + clock), &carry);
    return (struct r_a8_y16){ value, (u16)(clock + 2) };
}

/*
 * @routine C2:F2DC MenuItemNameWrite
 * WHAT IT DOES: Writes an item's name.
 * HOW: Finds the name and writes it as a text of its full length.
 * WAITS: no.
 * Entry: the item's number, the place in the tile map. Exit: the place behind the name.
 */
u16 MenuItemNameWrite(u8 item, u16 at)
{
    struct r_a16_y16 name = MenuItemNameFind(item);

    return MenuTextWrite(name.a, at, name.y).x;
}

/*
 * @routine C2:F2E2 MenuItemNameFind
 * WHAT IT DOES: Finds an item's name.
 * HOW: The menu keeps a table of the names' offsets in work RAM.
 * WAITS: no.
 * Entry: the item's number. Exit: the names' bank in the high byte and their length in the low one; the
 * name's offset.
 */
struct r_a16_y16 MenuItemNameFind(u8 item)
{
    enum { NAMES_BANK = 0xCC, NAME_LETTERS = VER(11, 9) };

    return (struct r_a16_y16){ W(NAMES_BANK, NAME_LETTERS), rd16(item_names + item * 2) };
}
