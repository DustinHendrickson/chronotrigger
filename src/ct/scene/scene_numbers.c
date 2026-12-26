/* The scenes' arithmetic: products, quotients, a square root, sine and cosine, random numbers. */
#include "ct.h"

enum {
    /* on the page of whoever calls: the numbers a product works with */
    FACTOR = 0xF0,
    OTHER_FACTOR = 0xF2,
    PRODUCT = 0xF4,
    CIRCLE = 0x03FF,            /* a full turn is 1024 */
    HALF_TURN = 0x0200,
    QUARTER_TURN = 0x0100
};

/* A word in memory moved up by a bit, the carry going in below and the top bit coming out. */
static void shift_up(u32 place, bool *carry)
{
    u16 value = rd16(place);

    wr16(place, (u16)(value << 1 | *carry));
    *carry = value >> 15;
}

static u16 shift_word_up(u16 value, bool *carry)
{
    bool top = value >> 15;

    value = (u16)(value << 1 | *carry);
    *carry = top;
    return value;
}

static u16 without_sign(u16 value)
{
    return value & 0x8000 ? (u16)-value : value;
}

/*
 * @routine 7E:31BF SceneMultiply
 * WHAT IT DOES: Multiplies two words into four bytes, without sign.
 * HOW: Four products of the hardware, added with their carries; while one is under way the next numbers are
 * fetched. The byte after the product takes part in the carries, so if its top bit is set the product comes
 * out 256 too large, and it is changed: an original slip.
 * WAITS: no.
 * Entry: the factors on the caller's page. Exit: the product after them.
 */
void SceneMultiply(u16 page)
{
    u8 low, high;
    u16 part;
    bool carry;

    high = rd8(AT(0x00, page + OTHER_FACTOR));
    low = rd8(AT(0x00, page + FACTOR));
    wr8(WRMPYA, high);
    wr8(WRMPYB, low);
    low = rd8(AT(0x00, page + FACTOR + 1));
    wr16(AT(0x00, page + PRODUCT + 2), 0);
    part = rd16(RDMPYL);
    wr8(WRMPYB, low);
    wr16(AT(0x00, page + PRODUCT), part);
    high = rd8(AT(0x00, page + OTHER_FACTOR + 1));
    low = rd8(AT(0x00, page + FACTOR));
    part = rd16(RDMPYL);
    wr8(WRMPYA, high);
    wr8(WRMPYB, low);
    low = rd8(AT(0x00, page + FACTOR + 1));
    carry = false;
    part = add16(part, rd16(RDMPYL), &carry);
    shift_up(AT(0x00, page + PRODUCT + 3), &carry);
    wr8(WRMPYB, low);
    part = add16(part, rd16(AT(0x00, page + PRODUCT + 1)), &carry);
    wr16(AT(0x00, page + PRODUCT + 1), part);
    part = rd16(RDMPYL);
    part = add16(part, rd16(AT(0x00, page + PRODUCT + 2)), &carry);
    wr16(AT(0x00, page + PRODUCT + 2), part);
}

/*
 * @routine 7E:3209 SceneDivide
 * WHAT IT DOES: Divides a word by a word, without sign.
 * HOW: Sixteen steps of long division, written out in the original.
 * WAITS: no.
 * Entry: number what is divided; the divisor in work RAM. Exit: the quotient in work RAM.
 */
void SceneDivide(u16 number)
{
    u16 rest = 0;
    bool carry = false;

    wr16(scene_scratch, number);
    wr16(scene_scratch + 4, 0);
    for (int bit = 0; bit < 16; bit++) {
        shift_up(scene_scratch, &carry);
        rest = shift_word_up(rest, &carry);
        carry = true;
        rest = sub16(rest, rd16(scene_scratch + 2), &carry);
        if (!carry) {
            rest = (u16)(rest + rd16(scene_scratch + 2));
        }
        shift_up(scene_scratch + 4, &carry);
    }
}

/*
 * @routine 7E:32E2 SceneDivideHighByte
 * WHAT IT DOES: Divides 256 times the high byte of a word by a word: a quotient with 8 bits of fraction.
 * HOW: Sixteen steps of long division, written out in the original, the last eight of which only bring in
 * zeros. The divisor is kept one smaller, so that the carry that is usually clear needs no setting before
 * each subtraction.
 * WAITS: no.
 * Entry: number, whose high byte is divided; carry any; the divisor in work RAM. Exit: the quotient in work
 * RAM, and the last carry.
 */
bool SceneDivideHighByte(u16 number, bool carry)
{
    u16 rest = 0;

    wr16(scene_scratch, number);
    wr16(scene_scratch + 8, (u16)(rd16(scene_scratch + 2) - 1));
    wr16(scene_scratch + 4, 0);
    for (int bit = 0; bit < 16; bit++) {
        if (bit < 8) {
            shift_up(scene_scratch, &carry);
        } else {
            carry = false;
        }
        rest = shift_word_up(rest, &carry);
        rest = sub16(rest, rd16(scene_scratch + 8), &carry);
        if (!carry) {
            rest = (u16)(rest + rd16(scene_scratch + 2));
        }
        shift_up(scene_scratch + 4, &carry);
    }
    return carry;
}

/*
 * @routine 7E:339F SceneDivideLong
 * WHAT IT DOES: Divides four bytes by four bytes, without sign.
 * HOW: Thirty-two steps of long division, all of it in work RAM.
 * WAITS: no.
 * Entry: carry any; what is divided and the divisor in work RAM. Exit: the quotient and the rest there.
 */
void SceneDivideLong(bool carry)
{
    wr16(scene_scratch + 10, 0);
    wr16(scene_scratch + 8, 0);
    wr16(scene_scratch + 14, 0);
    wr16(scene_scratch + 12, 0);
    for (int bit = 0; bit < 32; bit++) {
        u16 part;

        shift_up(scene_scratch, &carry);
        shift_up(scene_scratch + 2, &carry);
        shift_up(scene_scratch + 12, &carry);
        shift_up(scene_scratch + 14, &carry);
        carry = true;
        part = rd16(scene_scratch + 12);
        wr16(scene_scratch + 12, sub16(part, rd16(scene_scratch + 4), &carry));
        part = rd16(scene_scratch + 14);
        wr16(scene_scratch + 14, sub16(part, rd16(scene_scratch + 6), &carry));
        if (!carry) {
            part = rd16(scene_scratch + 12);
            wr16(scene_scratch + 12, add16(part, rd16(scene_scratch + 4), &carry));
            part = rd16(scene_scratch + 14);
            wr16(scene_scratch + 14, add16(part, rd16(scene_scratch + 6), &carry));
            carry = false;
        }
        shift_up(scene_scratch + 8, &carry);
        shift_up(scene_scratch + 10, &carry);
    }
}

/*
 * @routine 7E:33D6 SceneMultiplySignedWords
 * WHAT IT DOES: Multiplies two words into four bytes, with sign.
 * HOW: Takes the signs off, multiplies, and turns the product round if they differed.
 * WAITS: no.
 * Entry: the factors on the caller's page. Exit: the product after them; the factors are left without sign.
 */
void SceneMultiplySignedWords(u16 page)
{
    u32 factor = AT(0x00, page + FACTOR), other = AT(0x00, page + OTHER_FACTOR);
    u32 product = AT(0x00, page + PRODUCT), upper = AT(0x00, page + PRODUCT + 2);
    u16 signs;

    signs = rd16(factor);
    signs ^= rd16(other);
    wr16(factor, without_sign(rd16(factor)));
    wr16(other, without_sign(rd16(other)));
    SceneMultiply(page);
    if (signs & 0x8000) {
        bool carry = false;

        wr16(product, add16((u16)~rd16(product), 1, &carry));
        wr16(upper, add16((u16)~rd16(upper), 0, &carry));
    }
}

/*
 * @routine 7E:340D SceneDivideSigned
 * WHAT IT DOES: Was meant to divide a word by a word with sign. Nothing found calls it.
 * HOW: Takes the signs off and divides. When they differed it takes the sign off the quotient and the word
 * after it instead of giving them one, so the result is never negative: an original slip.
 * WAITS: no.
 * Entry: both numbers in work RAM. Exit: the quotient there.
 */
void SceneDivideSigned(void)
{
    u16 signs;

    signs = rd16(scene_scratch);
    signs ^= rd16(scene_scratch + 2);
    wr16(scene_scratch + 2, without_sign(rd16(scene_scratch + 2)));
    SceneDivide(without_sign(rd16(scene_scratch)));
    (void)rd16(scene_scratch + 6);
    if (signs & 0x8000) {
        wr16(scene_scratch + 4, without_sign(rd16(scene_scratch + 4)));
        wr16(scene_scratch + 6, without_sign(rd16(scene_scratch + 6)));
    }
}

/*
 * @routine 7E:3443 SceneRandom
 * WHAT IT DOES: Gives a random number.
 * HOW: The door to the generator in the ROM. Entered with 16-bit registers it hands them on as they are.
 * WAITS: no.
 * Entry: number and noise any numbers, carry any, the caller's data bank. Exit: the number and the last
 * carry.
 */
struct r_a8_c SceneRandom(u8 number, u8 noise, bool carry, u8 bank)
{
    return SystemRandom(number, noise, carry, bank);
}

struct r_a16_c SceneRandom_a16(u16 number, u16 noise, bool carry, u8 bank)
{
    return SystemRandom_a16(number, noise, carry, bank);
}

/*
 * @routine 7E:3448 SceneRandomByte
 * WHAT IT DOES: Gives the next number of a fixed row of 256 random ones.
 * HOW: Counts a place up and reads the table in bank $C0 there.
 * WAITS: no.
 * Entry: nothing. Exit: the number.
 */
u8 SceneRandomByte(void)
{
    u8 at = (u8)(rd8(random_place) + 1);

    wr8(random_place, at);
    return rd8(random_numbers + at);
}

/*
 * @routine 7E:3461 SceneCosine
 * WHAT IT DOES: The cosine of an angle, times 255 or so.
 * HOW: The sine a quarter turn on.
 * WAITS: no.
 * Entry: angle, 1024 to a turn. Exit: the cosine, whether the angle looked up lies in the second half turn,
 * and whether the cosine is negative.
 */
struct r_a16_c_n SceneCosine(u16 angle)
{
    return SceneSine((u16)(angle + QUARTER_TURN));
}

/*
 * @routine 7E:3465 SceneSine
 * WHAT IT DOES: The sine of an angle, times 255 or so.
 * HOW: A table of 1024 sizes without sign; the first half turn is the negative one here.
 * WAITS: no.
 * Entry: angle, 1024 to a turn. Exit: the sine, whether the angle lies in the second half turn, and whether
 * the sine is negative.
 */
struct r_a16_c_n SceneSine(u16 angle)
{
    u16 at = angle & CIRCLE;
    u16 size = LO(rd16(fine_sine_table + at));
    bool second_half = at >= HALF_TURN;

    if (!second_half) {
        size = (u16)-size;
    }
    return (struct r_a16_c_n){ size, second_half, size >> 15 };
}

/*
 * @routine 7E:34FB SceneSquareRoot
 * WHAT IT DOES: The square root of a word.
 * HOW: Takes 0, 0, 1, 1, 2, 2 and so on away until there is no more to take. Up to n that is n times n + 1,
 * close enough to a square.
 * WAITS: no.
 * Entry: number; carry the last one. Exit: the root in work RAM.
 */
void SceneSquareRoot(u16 number, bool carry)
{
    wr16(scene_scratch, 0);
    for (;;) {
        number = sub16(number, rd16(scene_scratch), &carry);
        if (!carry) {
            return;
        }
        number = sub16(number, rd16(scene_scratch), &carry);
        if (!carry) {
            return;
        }
        (void)inc16(scene_scratch);
    }
}
