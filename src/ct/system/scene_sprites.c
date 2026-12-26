/* Sprites for the scenes: lists of parts from the scene program's data, put into the sprite table. */
#include "ct.h"

enum {
    BESIDE_SCREEN = 0x9801,     /* column 257 once the ninth bit is set, line 152: not to be seen */
    SPRITES_A_BYTE = 4 * 4      /* bytes of the table one byte of the high table speaks for */
};

/* The next list begins with its number of parts and one more. */
static void open_list(void)
{
    wr8(WMADDH, 0);
    wr8(sprites_left, rd8(WMDATA));
}

static u8 moved(u8 value, u32 by)
{
    return (u8)(value + rd8(by));
}

/*
 * @routine C3:0D0E SceneDrawParts
 * WHAT IT DOES: Puts a list of small sprites into the sprite table, all moved by the same amount.
 * HOW: The list, read through the work RAM port, is a count (parts and one more) and for each part its tile,
 * its attributes, column and line. Each sprite's two bits in the high table are shifted in as 0, that is
 * small and not beyond the left rim.
 * WAITS: no.
 * Entry: list where it lies in bank $7E; the place in both tables and the amounts to move by in work RAM.
 * Exit: the place after the last sprite, also kept in work RAM.
 */
u16 SceneDrawParts(u16 list)
{
    u16 sprite, high;

    wr16(WMADDL, list);
    sprite = rd16(sprite_list_next);
    high = rd16(sprite_bits_next);
    open_list();
    while (dec8(sprites_left) != 0) {
        u8 bits;

        wr8(sprite_table + 2 + sprite, rd8(WMDATA));
        wr8(sprite_table + 3 + sprite, rd8(WMDATA));
        wr8(sprite_table + sprite, moved(rd8(WMDATA), sprite_offset_x));
        wr8(sprite_table + 1 + sprite, moved(rd8(WMDATA), sprite_offset_y));
        bits = rd8(AT(0x00, high));
        if (bits != 0) {
            wr8(AT(0x00, high), bits >> 2);
        }
        sprite += 4;
        if (sprite % SPRITES_A_BYTE == 0) {
            high++;
        }
    }
    wr16(sprite_bits_next, high);
    wr16(sprite_list_next, sprite);
    return sprite;
}

/*
 * @routine C3:0D5E SceneDrawLargeParts
 * WHAT IT DOES: Puts a list of large sprites into the sprite table, moved by the same amount, and hides those
 * that would come in again at the left.
 * HOW: The same list as for the small ones. The column is a word here: a part at column 256 or more is put
 * beside the screen; one below 0 gets its ninth bit set. The size bit is always set.
 * WAITS: no.
 * Entry: list where it lies in bank $7E; the place in both tables and the amounts to move by in work RAM.
 * Exit: the place after the last sprite, also kept in work RAM.
 */
u16 SceneDrawLargeParts(u16 list)
{
    u16 sprite, high;

    wr16(WMADDL, list);
    sprite = rd16(sprite_list_next);
    high = rd16(sprite_bits_next);
    open_list();
    while (dec8(sprites_left) != 0) {
        u16 column;
        u8 bits;

        wr8(sprite_table + 2 + sprite, rd8(WMDATA));
        wr8(sprite_table + 3 + sprite, rd8(WMDATA));
        column = rd8(WMDATA);
        column = (u16)(column + rd16(sprite_offset_x));
        if (((u16)(column - 0x100) & 0x8000) == 0) {
            column = BESIDE_SCREEN;
        }
        wr16(sprite_table + sprite, column);
        bits = rd8(AT(0x00, high));
        bits = (u8)(bits >> 1 | (column >> 15) << 7);
        wr8(AT(0x00, high), bits >> 1 | 0x80);
        wr8(sprite_table + 1 + sprite, moved(rd8(WMDATA), sprite_offset_y));
        sprite += 4;
        if (sprite % SPRITES_A_BYTE == 0) {
            high++;
        }
    }
    wr16(sprite_bits_next, high);
    wr16(sprite_list_next, sprite);
    return sprite;
}

/* Tile, attributes, column and line of one sprite described in bank $7E. */
static u16 place_part(u16 part)
{
    u16 sprite = rd16(sprite_list_next);

    wr16(sprite_table + 2 + sprite, rd16(AT(0x7E, part)));
    wr8(sprite_table + sprite, moved(rd8(AT(0x7E, part) + 2), sprite_offset_x));
    wr8(sprite_table + 1 + sprite, moved(rd8(AT(0x7E, part) + 3), sprite_offset_y));
    return sprite;
}

static u16 next_sprite(u16 sprite)
{
    sprite += 4;
    if (sprite % SPRITES_A_BYTE == 0) {
        (void)inc8(sprite_bits_next);
    }
    wr16(sprite_list_next, sprite);
    return sprite;
}

/*
 * @routine C3:0DBC SceneDrawPart
 * WHAT IT DOES: Puts one small sprite into the sprite table.
 * HOW: Its four bytes in bank $7E are the tile, the attributes, the column and the line; the last two are
 * moved by the amounts in work RAM. Its bits in the high table are shifted in as 0.
 * WAITS: no.
 * Entry: part where it is described. Exit: the place after it in the table, also kept in work RAM.
 */
u16 SceneDrawPart(u16 part)
{
    u16 sprite = place_part(part);
    u8 bits = rd8(AT(0x00, rd16(sprite_bits_next)));

    if (bits != 0) {
        wr8(AT(0x00, rd16(sprite_bits_next)), bits >> 2);
    }
    return next_sprite(sprite);
}

/*
 * @routine C3:0DF3 SceneDrawLargePart
 * WHAT IT DOES: Puts one large sprite into the sprite table. Nothing found calls it.
 * HOW: As for a small one, with the size bit set.
 * WAITS: no.
 * Entry: part where it is described. Exit: the place after it kept in work RAM.
 */
void SceneDrawLargePart(u16 part)
{
    u16 sprite = place_part(part);
    u8 bits = rd8(AT(0x00, rd16(sprite_bits_next)));

    wr8(AT(0x00, rd16(sprite_bits_next)), (u8)(bits >> 2 | 0x80));
    (void)next_sprite(sprite);
}
