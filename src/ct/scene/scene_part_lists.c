/* Numbers drawn as sprites, and lists of sprites that may lie partly beyond the screen's rims. */
#include "ct.h"

enum {
    ZERO_TILE = 0x20,           /* the digit 0; the others follow it */
    FIVE_DIGITS = 6,            /* the count in a list of sprites is one more than the sprites */
    PROGRAM_BANK = 0x7E,
    LARGE = 0x10,               /* in a part's attributes: a large sprite. The bit is taken out */
    SCREEN_WIDTH = 0x0100,
    OFF_SCREEN = 0x00E0
};

/* How often the unit goes into the rest, as a tile. */
static u8 count_off(u16 *rest, u16 unit)
{
    u8 tile = ZERO_TILE - 1;
    bool carry;

    do {
        carry = true;
        *rest = sub16(*rest, unit, &carry);
        tile++;
    } while (carry);
    *rest = (u16)(*rest + unit);
    return tile;
}

/*
 * @routine 7E:39F5 SceneDrawNumber
 * WHAT IT DOES: Draws a number of up to five digits as sprites.
 * HOW: Counts ten thousands, thousands and hundreds off and leaves the last two digits to the divider. The
 * digits go into a list of sprites in the program, which runs from the last digit to the first; its count is
 * made smaller by the zeros in front, so that those are not drawn.
 * WAITS: no.
 * Entry: the number in work RAM, with the place to draw it at. Exit: the next free place in the sprite table.
 */
u16 SceneDrawNumber(void)
{
    u16 rest = rd16(scene_scratch);
    u8 first, count;

    wr8(digit_sprites + 17, count_off(&rest, 10000));
    wr8(digit_sprites + 13, count_off(&rest, 1000));
    wr8(digit_sprites + 9, count_off(&rest, 100));
    wr16(WRDIVL, rest);
    wr16(WRDIVB, 10);
    first = rd8(digit_sprites + 17);
    count = FIVE_DIGITS;
    wr8(digit_sprites + 5, (u8)(rd8(RDDIVL) + ZERO_TILE));
    wr8(digit_sprites + 1, (u8)(rd8(RDMPYL) + ZERO_TILE));
    if (first == ZERO_TILE) {
        count--;
        if (rd8(digit_sprites + 13) == ZERO_TILE) {
            count--;
            if (rd8(digit_sprites + 9) == ZERO_TILE) {
                count--;
                if (rd8(digit_sprites + 5) == ZERO_TILE) {
                    count--;
                }
            }
        }
    }
    wr8(digit_sprites, count);
    return SceneDrawParts(PTR(digit_sprites));
}

/*
 * @routine 7E:3A92 ScenePartsDone
 * WHAT IT DOES: The end of the routine below: keeps the next free place in the sprite table.
 * HOW: One store.
 * WAITS: no.
 * Entry: sprite the place. Exit: nothing.
 */
void ScenePartsDone(u16 sprite)
{
    wr16(sprite_list_next, sprite);
}

/* A part's distance is a byte with sign. */
static u16 with_sign(u8 distance)
{
    return distance & 0x80 ? 0xFF00 | distance : distance;
}

/*
 * @routine 7E:3A97 SceneDrawPartsClipped
 * WHAT IT DOES: Puts a list of sprites into the sprite table around a point that may lie beyond the screen's
 * rims.
 * HOW: Read through the work RAM port, the list is a count (parts and one more) and for each part tile,
 * attributes and the distances across and down from the point, with sign. A part at column 256 or more, or
 * above or below the screen, is put on line 224, where it is not seen; one to the left of column 0 gets its
 * ninth bit set. The line is read as a word, so the register behind the port is read with it.
 * WAITS: no.
 * Entry: list where it lies in bank $7E; carry the last one; the point and the places in both tables in work
 * RAM. Exit: the last thing worked with, the next free place in the table, and the last carry.
 */
struct r_a16_y16_c SceneDrawPartsClipped(u16 list, bool carry)
{
    u16 sprite;
    u8 low, high = 0;

    wr16(WMADDL, list);
    sprite = rd16(sprite_list_next);
    wr8(WMADDH, PROGRAM_BANK);
    low = rd8(WMDATA);
    wr8(sprites_left, low);
    while (dec8(sprites_left) != 0) {
        u8 looks, bits;
        u16 column, line;

        wr8(sprite_table + 2 + sprite, rd8(WMDATA));
        looks = rd8(WMDATA);
        wr8(part_attributes, looks);
        wr8(sprite_table + 3 + sprite, (u8)(looks & ~LARGE));
        column = with_sign(rd8(WMDATA));
        column = (u16)(column + rd16(sprite_offset_x));
        if ((column & 0x8000) == 0 && ((u16)(column - SCREEN_WIDTH) & 0x8000) == 0) {
            bits = rd8(AT(0x00, rd16(sprite_bits_next)));
            carry = bits >> 1 & 1;
            wr8(AT(0x00, rd16(sprite_bits_next)), bits >> 2);
            (void)rd8(WMDATA);
            high = HI(column);
            line = OFF_SCREEN;
        } else {
            u8 beyond = column & 0x8000 ? 0x80 : 0;     /* the ninth bit of the column */

            wr8(sprite_table + sprite, LO(column));
            looks = rd8(part_attributes);
            bits = rd8(AT(0x00, rd16(sprite_bits_next)));
            bits = (u8)((bits >> 1 | beyond) >> 1);
            if (looks & LARGE) {
                bits |= 0x80;
            }
            wr8(AT(0x00, rd16(sprite_bits_next)), bits);
            line = with_sign(LO(rd16(WMDATA)));
            carry = false;
            line = add16(line, rd16(sprite_offset_y), &carry);
            high = 0;
            if ((line & 0x8000) == 0) {
                carry = line >= OFF_SCREEN;
                if (((u16)(line - OFF_SCREEN) & 0x8000) == 0) {
                    line = OFF_SCREEN;
                }
            } else {
                line = OFF_SCREEN;
            }
        }
        wr8(sprite_table + 1 + sprite, LO(line));
        sprite += 4;
        low = sprite & 0x0F;
        if (low == 0) {
            (void)inc8(sprite_bits_next);
        }
    }
    ScenePartsDone(sprite);
    return (struct r_a16_y16_c){ W(high, low), sprite, carry };
}
