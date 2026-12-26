/* The battle display's sums: multiply, divide and shifts, numbers into digits, sine and angles,
   and the splitting of text into letters and the marks that stand above them. */
#include "ct.h"

enum { BLANK = 0xFF, DIGIT_ZERO = 0x73 };

/*
 * @routine C1:0089 BattleGfxMultiply
 * WHAT IT DOES: Multiplies two bytes.
 * HOW: The machine's multiplier. The two bytes also go to a pair of shadow places, so that an
 * interrupt that multiplies can put them back.
 * WAITS: no.
 * Entry: the two bytes and the product have places of their own in work RAM. Exit: 0.
 */
u16 BattleGfxMultiply(void)
{
    u8 factor = rd8(byte_factor_1);

    wr8(irq_kept_factor_a, factor);
    wr8(WRMPYA, factor);
    factor = rd8(byte_factor_2);
    wr8(irq_kept_factor_b, factor);
    wr8(WRMPYB, factor);
    wr16(byte_product, rd16(RDMPYL));
    return 0;
}

/*
 * @routine C1:00A7 BattleGfxMultiplyWord
 * WHAT IT DOES: Multiplies a word by a byte, giving three bytes.
 * HOW: Two turns of the machine's multiplier: the low byte's product goes down first, then the
 * high byte's is added one place up. The factors also go to the interrupt's shadow places.
 * WAITS: no.
 * Entry: the byte, the word and the product have places of their own. Exit: 0, and the low byte's
 * product.
 */
struct r_a16_x16 BattleGfxMultiplyWord(void)
{
    u8 factor = rd8(product_factor_byte);
    u16 low_product, upper, high_product;

    wr8(irq_kept_factor_a, factor);
    wr8(WRMPYA, factor);
    factor = rd8(product_factor_word);
    wr8(irq_kept_factor_b, factor);
    wr8(WRMPYB, factor);
    factor = rd8(product_factor_word + 1);
    wr8(word_product + 2, 0);
    low_product = rd16(RDMPYL);
    wr8(irq_kept_factor_b, factor);
    wr8(WRMPYB, factor);
    wr16(word_product, low_product);
    upper = rd16(word_product + 1);
    high_product = rd16(RDMPYL);
    wr16(word_product + 1, (u16)(upper + high_product));
    return (struct r_a16_x16){ 0, low_product };
}

/*
 * @routine C1:00D7 BattleGfxDivide
 * WHAT IT DOES: Divides a word by a byte.
 * HOW: The machine's divider. A flag is up meanwhile, and the three bytes go to shadow places as
 * well, for an interrupt that divides.
 * WAITS: no.
 * Entry: dividend, divisor, quotient and remainder have places of their own. Exit: 0.
 */
u16 BattleGfxDivide(void)
{
    u8 part;

    inc8(irq_kept_sum_divides);
    part = rd8(dividend);
    wr8(irq_kept_dividend, part);
    wr8(WRDIVL, part);
    part = rd8(dividend + 1);
    wr8(irq_kept_dividend + 1, part);
    wr8(WRDIVH, part);
    part = rd8(division_divisor);
    wr8(irq_kept_divisor, part);
    wr8(WRDIVB, part);
    wr16(division_quotient, rd16(RDDIVL));
    wr16(division_rest, rd16(RDMPYL));
    wr8(irq_kept_sum_divides, 0);
    return 0;
}

/*
 * @routine C1:010D BattleGfxTimes256
 * WHAT IT DOES: Shifts a word up by eight places.
 * HOW: One place here, the others in the routines it runs on into.
 * WAITS: no.
 * Entry: the word. Exit: the word times 256.
 */
u16 BattleGfxTimes256(u16 a)
{
    return BattleGfxTimes128((u16)(a << 1));
}

/*
 * @routine C1:010E BattleGfxTimes128
 * WHAT IT DOES: Shifts a word up by seven places.
 * HOW: Three places here, four in the routines it runs on into.
 * WAITS: no.
 * Entry: the word. Exit: the word times 128.
 */
u16 BattleGfxTimes128(u16 a)
{
    return BattleGfxTimes16_a16((u16)(a << 3));
}

/*
 * @routine C1:0111 BattleGfxTimes16
 * WHAT IT DOES: Shifts a byte up by four places.
 * HOW: One place here, three in the next routine. With a 16-bit A it does the same to a word.
 * WAITS: no.
 * Entry: the byte. Exit: the byte times 16.
 */
u8 BattleGfxTimes16(u8 a)
{
    return BattleGfxTimes8((u8)(a << 1));
}

u16 BattleGfxTimes16_a16(u16 a)
{
    return BattleGfxTimes8_a16((u16)(a << 1));
}

/*
 * @routine C1:0112 BattleGfxTimes8
 * WHAT IT DOES: Shifts a byte up by three places.
 * HOW: Three shifts. With a 16-bit A it does the same to a word.
 * WAITS: no.
 * Entry: the byte. Exit: the byte times 8.
 */
u8 BattleGfxTimes8(u8 a)
{
    return (u8)(a << 3);
}

u16 BattleGfxTimes8_a16(u16 a)
{
    return (u16)(a << 3);
}

/*
 * @routine C1:0116 BattleGfxHighByte
 * WHAT IT DOES: Shifts a word down by eight places.
 * HOW: Two places here, six in the routines it runs on into.
 * WAITS: no.
 * Entry: the word. Exit: its high byte, and the last bit shifted out as the carry.
 */
struct r_a16_c BattleGfxHighByte(u16 a)
{
    return BattleGfxOver64_a16(a >> 2);
}

/*
 * @routine C1:0118 BattleGfxOver64
 * WHAT IT DOES: Shifts a byte down by six places.
 * HOW: One place here, five in the next routines. With a 16-bit A it does the same to a word.
 * WAITS: no.
 * Entry: the number. Exit: the number over 64, and the last bit shifted out as the carry.
 */
struct r_a8_c BattleGfxOver64(u8 a)
{
    return BattleGfxOver32(a >> 1);
}

struct r_a16_c BattleGfxOver64_a16(u16 a)
{
    return BattleGfxOver32_a16(a >> 1);
}

/*
 * @routine C1:0119 BattleGfxOver32
 * WHAT IT DOES: Shifts a byte down by five places.
 * HOW: One place here, four in the next routines. With a 16-bit A it does the same to a word.
 * WAITS: no.
 * Entry: the number. Exit: the number over 32, and the last bit shifted out as the carry.
 */
struct r_a8_c BattleGfxOver32(u8 a)
{
    return BattleGfxOver16(a >> 1);
}

struct r_a16_c BattleGfxOver32_a16(u16 a)
{
    return BattleGfxOver16_a16(a >> 1);
}

/*
 * @routine C1:011A BattleGfxOver16
 * WHAT IT DOES: Shifts a byte down by four places.
 * HOW: One place here, three in the next routine. With a 16-bit A it does the same to a word.
 * WAITS: no.
 * Entry: the number. Exit: the number over 16, and the last bit shifted out as the carry.
 */
struct r_a8_c BattleGfxOver16(u8 a)
{
    return BattleGfxOver8(a >> 1);
}

struct r_a16_c BattleGfxOver16_a16(u16 a)
{
    return BattleGfxOver8_a16(a >> 1);
}

/*
 * @routine C1:011B BattleGfxOver8
 * WHAT IT DOES: Shifts a byte down by three places.
 * HOW: Three shifts. With a 16-bit A it does the same to a word.
 * WAITS: no.
 * Entry: the number. Exit: the number over 8, and the last bit shifted out as the carry.
 */
struct r_a8_c BattleGfxOver8(u8 a)
{
    return (struct r_a8_c){ a >> 3, (a >> 2 & 1) != 0 };
}

u16 BattleGfxOver8_a16x16(u16 a)
{
    return a >> 3;
}

struct r_a16_c BattleGfxOver8_a16(u16 a)
{
    return (struct r_a16_c){ a >> 3, (a >> 2 & 1) != 0 };
}

/* Takes `unit` off the number to print as often as it goes, one time too many, and says how often
   it went. What is left lies one unit too low. */
static u16 count_units(u16 unit)
{
    u16 times = 0;

    for (;;) {
        u16 left = rd16(number_to_print);

        wr16(number_to_print, (u16)(left - unit));
        if (left < unit) {
            return times;
        }
        times++;
    }
}

/*
 * @routine C1:011F BattleGfxThreeDigits
 * WHAT IT DOES: Turns a number into the characters of three digits, for the panel and the menus.
 * HOW: Takes off hundreds and tens until it goes below nothing, then puts the last one back.
 * The characters come from a table of digits; the place before the hundreds is made blank.
 * WAITS: no.
 * Entry: the number has a place of its own, which this uses up. Exit: nothing.
 */
void BattleGfxThreeDigits(void)
{
    u16 hundreds, tens, ones;

    hundreds = count_units(100);
    wr16(number_to_print, (u16)(rd16(number_to_print) + 100));
    tens = count_units(10);
    ones = (u16)(rd16(number_to_print) + 10);
    wr8(printed_digits + 3, rd8(digit_tiles + ones));
    wr8(printed_digits + 2, rd8(digit_tiles + tens));
    wr8(printed_digits + 1, rd8(digit_tiles + hundreds));
    wr8(printed_digits, BLANK);
}

/*
 * @routine C1:0174 BattleGfxTwoDigits
 * WHAT IT DOES: Turns a number into the characters of two digits.
 * HOW: Takes off tens until it goes below nothing, then puts the last one back. The two places
 * before the tens are made blank.
 * WAITS: no.
 * Entry: the number has a place of its own, which this uses up. Exit: 0.
 */
u16 BattleGfxTwoDigits(void)
{
    u16 tens = count_units(10);
    u16 ones = (u16)(rd16(number_to_print) + 10);

    wr8(printed_digits + 3, rd8(digit_tiles + ones));
    wr8(printed_digits + 2, rd8(digit_tiles + tens));
    wr8(printed_digits + 1, BLANK);
    wr8(printed_digits, BLANK);
    return 0;
}

/*
 * @routine C1:01A9 BattleGfxSplitMarks
 * WHAT IT DOES: Splits a name of up to 16 letters into two rows: the letters, and the marks that
 * stand above them. The kana with two small strokes or a small ring have codes of their own; they
 * become the plain kana and the mark.
 * HOW: The name is copied aside and both rows are cleared to blanks. Codes from $40 to $68 are
 * letters with strokes, $69 to $72 those with a ring, all others stand alone. A 0 ends the name.
 * WAITS: no.
 * Entry: the name lies in the row of letters. Exit: 0.
 */
u16 BattleGfxSplitMarks(void)
{
    enum { WITH_STROKES = 0x40, WITH_RING = 0x69, STROKES = 0x71, RING = 0x72 };
    u16 i;

    move_up(text_copy, text_letters, 16);
    for (i = 0x1E; !(i & 0x8000); i -= 2) {
        wr16(text_letters + i, 0xFFFF);
    }
    for (i = 0; i != 16; i++) {
        u8 letter = rd8(text_copy + i);
        u8 mark = BLANK;

        if (letter == 0) {
            break;
        }
        if (letter >= WITH_STROKES && letter < WITH_RING) {
            letter = (u8)(letter + 0x40);
            mark = STROKES;
        } else if (letter >= WITH_RING && letter < DIGIT_ZERO) {
            letter = (u8)(letter + 0x17);
            mark = RING;
        }
        wr8(text_letters + i, letter);
        wr8(text_marks + i, mark);
    }
    return 0;
}

/*
 * @routine C1:01F9 BattleGfxSineTimes
 * WHAT IT DOES: Works out the sine of an angle times a distance: how far to go down for a step of
 * that length. With the angle a quarter turn on it is how far to go across.
 * HOW: A turn has 256 parts. The table is looked up at four times the angle, and its number is
 * made negative for the second half turn. The product's middle byte is the answer.
 * WAITS: no.
 * Entry: a, the angle in its low byte; the distance has a place of its own. Exit: the answer in
 * the low byte, and what the multiplication leaves of X.
 */
struct r_a16_x16 BattleGfxSineTimes(u16 a)
{
    u16 at = (u16)(a << 2) & 0x3FF;
    u16 sine = rd16(fine_sine_table + at) & 0xFF;
    struct r_a16_x16 out;

    if (at >= 0x200) {
        sine = (u16)-sine;
    }
    wr16(product_factor_word, sine);
    wr16(product_factor_byte, rd16(byte_factor_2) & 0xFF);
    out = BattleGfxMultiplyWord();
    out.a = W(HI(out.a), rd8(word_product + 1));
    return out;
}

/* The difference of two places on the screen: the low byte, and $FF or 0 for its sign. */
static void signed_difference(u32 from, u32 to, u32 result)
{
    u8 a = rd8(from);
    u8 b = rd8(to);

    wr8(result, (u8)(a - b));
    wr8(result + 1, a < b ? 0xFF : 0);
}

/* The size of such a difference, as a word. */
static void size_of(u32 difference, u32 result)
{
    u8 low = rd8(difference);
    u8 sign = rd8(difference + 1);

    low ^= sign;
    sign = rd8(difference + 1);
    wr8(result, (u8)(low - sign));
    wr8(result + 1, 0);
}

/*
 * @routine C1:0222 BattleGfxAngleBetween
 * WHAT IT DOES: Finds the angle from one point of the screen to another, in 256 parts of a turn.
 * HOW: The size of both differences, in steps of eight dots, picks an angle within a quarter turn
 * from a table of 32 by 32; their signs say which quarter it is.
 * WAITS: no.
 * Entry: the two points have places of their own. Exit: the angle, which is kept as well.
 */
u16 BattleGfxAngleBetween(void)
{
    u16 across, down, at;
    u8 angle, left, up;

    signed_difference(way_start_x, way_end_x, way_difference_x);
    signed_difference(way_start_y, way_end_y, way_difference_y);
    size_of(way_difference_x, way_length_x);
    size_of(way_difference_y, way_length_y);
    wr16(way_angle_work, rd16(way_length_x) >> 3);
    down = (u16)((rd16(way_length_y) & 0xFFF8) << 2);
    across = rd16(way_angle_work);
    wr16(way_angle_work_2, (u16)(down + across));
    at = rd16(way_angle_work_2);
    wr8(way_angle, rd8(quarter_directions + at));

    left = rd8(way_difference_x + 1);
    up = rd8(way_difference_y + 1);
    angle = rd8(way_angle);
    if (!(left & 0x80)) {
        angle = (up & 0x80) ? (u8)(0x80 - angle) : (u8)(0x80 + angle);
        wr8(way_angle, angle);
    } else if (!(up & 0x80)) {
        angle = (u8)-angle;
        wr8(way_angle, angle);
    }
    return angle;
}

/*
 * @routine C1:104E BattleGfxBlankZeros
 * WHAT IT DOES: Makes the zeros at the front of a three digit number blank.
 * HOW: The hundreds if they are 0; then the tens if they are 0 and the hundreds are blank.
 * WAITS: no.
 * Entry: the digits have places of their own. Exit: the carry of the last compare: false when a
 * digit's code was below what it was compared with.
 */
bool BattleGfxBlankZeros(void)
{
    u8 digit;

    if (rd8(printed_digits + 1) == DIGIT_ZERO) {
        wr8(printed_digits + 1, BLANK);
    }
    digit = rd8(printed_digits + 2);
    if (digit != DIGIT_ZERO) {
        return digit >= DIGIT_ZERO;
    }
    if (rd8(printed_digits + 1) != BLANK) {
        return false;
    }
    wr8(printed_digits + 2, BLANK);
    return true;
}
