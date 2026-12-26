/* Small services for the scene program: a product, a search for a divisor, block moves out of the ROM, and
   the writer of its copy routine. */
#include "ct.h"

enum {
    DATA_BANK = 0xFE,
    /* the instructions the copy routine is made of */
    LOAD_NUMBER = 0xA9,
    TO_DIRECT_PAGE = 0x5B,
    LOAD_WORD = 0xAD,
    STORE_WORD = 0x85,
    RETURN = 0x60
};

/*
 * @routine C3:094C SceneMultiplySigned
 * WHAT IT DOES: Multiplies a signed word by a signed byte.
 * HOW: Two products of the hardware on the numbers without their signs, added, then turned round if the signs
 * differ. The product's third byte is not cleared before the sum, so what stood there is added to it: an
 * original slip.
 * WAITS: no.
 * Entry: the word and the byte in work RAM. Exit: the product there, four bytes; the low byte of the first
 * product.
 */
u8 SceneMultiplySigned(void)
{
    u8 factor, sign;
    u16 number, low, high;
    bool carry;

    sign = rd8(system_scene_scratch + 1);
    sign ^= rd8(system_scene_scratch + 2);
    factor = rd8(system_scene_scratch + 2);
    if (factor & 0x80) {
        factor = (u8)-factor;
    }
    wr8(WRMPYA, factor);
    number = rd16(system_scene_scratch);
    if (number & 0x8000) {
        number = (u16)-number;
    }
    wr8(WRMPYB, LO(number));
    wr8(system_scene_scratch + 7, 0);
    low = rd16(RDMPYL);
    wr8(WRMPYB, HI(number));
    wr16(system_scene_scratch + 4, low);
    high = rd16(RDMPYL);
    wr16(system_scene_scratch + 5, (u16)(high + rd16(system_scene_scratch + 5)));
    if (sign & 0x80) {
        carry = false;
        wr16(system_scene_scratch + 4, add16((u16)~rd16(system_scene_scratch + 4), 1, &carry));
        wr16(system_scene_scratch + 6, add16((u16)~rd16(system_scene_scratch + 6), 0, &carry));
    }
    return LO(low);
}

/*
 * @routine C3:099C SceneCopyFromRom
 * WHAT IT DOES: Copies data of bank $FE to work RAM bank $7E.
 * HOW: A block move.
 * WAITS: no.
 * Entry: count the bytes less one, from and to the places. Exit: the place after the last byte written.
 */
u16 SceneCopyFromRom(u16 count, u16 from, u16 to)
{
    move_up(AT(0x7E, to), AT(DATA_BANK, from), (u32)count + 1);
    return (u16)(to + count + 1);
}

/*
 * @routine C3:09A0 SceneCopyFromRomToSecondBank
 * WHAT IT DOES: Copies data of bank $FE to work RAM bank $7F.
 * HOW: A block move.
 * WAITS: no.
 * Entry: count the bytes less one, from and to the places. Exit: the place after the last byte written.
 */
u16 SceneCopyFromRomToSecondBank(u16 count, u16 from, u16 to)
{
    move_up(AT(0x7F, to), AT(DATA_BANK, from), (u32)count + 1);
    return (u16)(to + count + 1);
}

/*
 * @routine C3:09E9 SceneWriteCopyRoutine
 * WHAT IT DOES: Writes the scene program's fastest routine: 1024 loads and stores in a row that put a drawn
 * picture of 64 by 64 points into the order of sprite tiles.
 * HOW: The instructions go out through the work RAM port. The addresses run over the eight rows of tiles in
 * an order from a small table, the eight tiles of a row, the two pairs of planes and the eight lines of a
 * tile. The stores use one byte each: before every 128th, instructions that move the direct page on to the
 * next 256 bytes. A return ends it.
 * WAITS: no.
 * Entry: page_and_place the first store's page in the high byte and its place in the low; picture where the
 * drawn picture lies; the port already at the place the routine goes to. Exit: nothing.
 */
void SceneWriteCopyRoutine(u16 page_and_place, u16 picture)
{
    wr16(system_scene_scratch + 10, page_and_place);
    wr16(system_scene_scratch + 8, picture);
    wr16(system_scene_scratch, 0);
    wr16(system_scene_scratch + 2, 0);
    wr16(system_scene_scratch + 4, 0);
    wr16(system_scene_scratch + 6, 0);
    for (u16 row = 0; row != 0x10; row += 2) {
        wr16(system_scene_scratch, rd16(copy_routine_rows + row));
        wr8(system_scene_scratch + 2, 0);
        for (int tile = 0; tile < 8; tile++) {
            wr8(system_scene_scratch + 4, 0);
            for (int planes = 0; planes < 2; planes++) {
                wr8(system_scene_scratch + 6, 0);
                for (int line = 0; line < 8; line++) {
                    u16 from;

                    if (LO(page_and_place) == 0) {
                        wr8(WMDATA, LOAD_NUMBER);
                        wr8(WMDATA, 0);
                        wr8(WMDATA, rd8(system_scene_scratch + 11));
                        (void)inc8(system_scene_scratch + 11);
                        wr8(WMDATA, TO_DIRECT_PAGE);
                    }
                    wr8(WMDATA, LOAD_WORD);
                    from = rd16(system_scene_scratch);
                    from = (u16)(from + rd16(system_scene_scratch + 2));
                    from = (u16)(from + rd16(system_scene_scratch + 4));
                    from = (u16)(from + rd16(system_scene_scratch + 6));
                    from = (u16)(from + rd16(system_scene_scratch + 8));
                    wr8(WMDATA, LO(from));
                    wr8(WMDATA, HI(from));
                    wr8(WMDATA, STORE_WORD);
                    wr8(WMDATA, LO(page_and_place));
                    page_and_place += 2;
                    wr8(system_scene_scratch + 6, (u8)(rd8(system_scene_scratch + 6) + 0x20));
                }
                (void)inc8(system_scene_scratch + 4);
                (void)inc8(system_scene_scratch + 4);
            }
            wr8(system_scene_scratch + 2, (u8)(rd8(system_scene_scratch + 2) + 4));
        }
    }
    wr8(WMDATA, RETURN);
}

/*
 * @routine C3:0E29 SceneFindDivisor
 * WHAT IT DOES: Finds the first divisor that makes a quotient small enough: on which line of the race's road
 * a distance lies.
 * HOW: Tries one divisor after the other. Each quotient read is that of the divisor before, whose division
 * has ended meanwhile, so the result is one past the one that was found.
 * WAITS: no.
 * Entry: divisor the one before the first to try, its division under way; the limit in work RAM. Exit: the
 * last divisor given out, carry clear.
 */
struct r_x8_c SceneFindDivisor(u8 divisor)
{
    u16 quotient;

    do {
        divisor++;
        quotient = rd16(RDDIVL);
        wr8(WRDIVB, divisor);
    } while (quotient >= rd16(system_scene_scratch + 4));
    return (struct r_x8_c){ divisor, false };
}
