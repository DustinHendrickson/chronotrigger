/* A fighter's picture: puts the pieces of one animation frame together in work RAM. */
#include "ct.h"

enum { NEVER_DRAWN = 3, TILE = 32 };

/* The pictures are put together in the first bank of work RAM. */
#define BUFFERS 0x7E0000u

/*
 * @routine C1:1C4A BattleGfxBuildPicture
 * WHAT IT DOES: Builds a fighter's picture, unless he is of the size that is not built here.
 * HOW: Looks at his size and runs on into the building.
 * WAITS: no.
 * Entry: the high byte of A; the fighter and the frame have places of their own. Exit: the high
 * byte of A, and the carry, always true.
 */
struct r_a16_c BattleGfxBuildPicture(u16 a)
{
    if (rd8(battler_sizes + rd16(picture_fighter)) != NEVER_DRAWN) {
        return BattleGfxBuildPictureNow(a);
    }
    return (struct r_a16_c){ a, true };
}

/* A tile of nothing. */
static u16 clear_tile(u16 to)
{
    u16 i;

    for (i = 0; i != TILE; i += 2) {
        wr16(BUFFERS + to + i, 0);
    }
    return (u16)(to + TILE);
}

/* A tile as it is, from the bank of the fighter's tiles. */
static u16 copy_tile(u32 bank, u16 to, u16 from)
{
    u16 i;

    for (i = 0; i != TILE; i += 2) {
        wr16(BUFFERS + to + i, rd16(bank + from + i));
    }
    return (u16)(to + TILE);
}

/* A tile turned left to right: the bits of every byte change order, by a table. */
static u16 flip_tile(u8 bank, u16 to, u16 from)
{
    u16 i;

    wr16(gfx_work_10, from);
    wr16(byte_factor_1, to);
    for (i = 0; i != TILE; i++) {
        u8 row = rd8(AT(bank, rd16(gfx_work_10)) + i);

        row = rd8(mirrored_bytes + row);
        wr8(rd24(byte_factor_1) + i, row);
    }
    return (u16)(rd16(byte_factor_1) + TILE);
}

/*
 * @routine C1:1C55 BattleGfxBuildPictureNow
 * WHAT IT DOES: Builds a fighter's picture for one animation frame: gathers its tiles, some turned
 * round, where the vertical blank sends them from, and notes which of its parts lie in front.
 * HOW: Nothing if that frame is there already. The frame's number times the bytes a frame of this
 * size takes finds its list of tiles; the size also gives how many tiles are in a row, how many
 * rows, and where each row goes. A word of the list has the tile's number in 11 bits, 0 for none,
 * and a bit for turning it. Behind the tiles a byte for each part is copied out: with its top bit
 * set the byte after it becomes $FF, else 0. A large fighter other than the first enemy uses a
 * sixth set of rows. In the end a count says that a picture waits to be sent.
 * WAITS: no.
 * Entry: the high byte of A; the fighter and the frame have places of their own. Exit: the high
 * byte of A, and the carry, always true.
 */
struct r_a16_c BattleGfxBuildPictureNow(u16 a)
{
    enum { TILE_NUMBER = 0x7FF, TURNED = 0x4000, LARGE = 2, FIRST_ENEMY = 3, ROW_SET = 14 };
    u16 fighter = rd16(picture_fighter);
    u16 i, at, record;
    u8 frame, bank, size;
    u32 tiles;

    wr16(gfx_work_5, fighter);
    wr8(picture_put_off + fighter, 0);
    frame = rd8(picture_number);
    if (frame == rd8(shown_directions + fighter)) {
        return (struct r_a16_c){ a, true };
    }
    wr8(shown_directions + fighter, frame);

    i = W(HI(a), rd8(battler_sizes + fighter) << 1);
    wr8(product_factor_word, rd8(picture_list_sizes + i));
    wr8(product_factor_word + 1, rd8(picture_list_sizes + 1 + i));
    wr8(product_factor_byte, rd8(picture_number));
    at = BattleGfxMultiplyWord().a;
    record = W(HI(at), rd8(battler_pointer_places + rd16(gfx_work_5)));
    at = rd16(picture_list_pointers + record);
    wr16(picture_list_pointer, (u16)(at + rd16(word_product)));
    wr16(picture_tiles_address, rd16(picture_pointers + record));
    wr8(picture_list_pointer + 2, rd8(picture_list_pointers + 2 + record));
    bank = rd8(picture_pointers + 2 + record);
    tiles = (u32)bank << 16;

    size = rd8(battler_sizes + rd16(gfx_work_5));
    wr8(byte_factor_1, size);
    if (size == LARGE && rd8(picture_fighter) != FIRST_ENEMY) {
        wr8(byte_factor_1, 5);
    }
    wr8(byte_factor_2, ROW_SET);
    BattleGfxMultiply();
    at = rd16(byte_product);
    size = rd8(picture_row_sizes + at);
    wr8(gfx_work_1, size);
    wr8(gfx_work_1 + 1, size);
    wr8(gfx_work_3 + 1, rd8(picture_row_sizes + 1 + at));
    wr16(gfx_work_2, (u16)(at + VER(0xF3B6, 0xF3D1)));
    wr16(gfx_work_5, (u16)(rd16(gfx_work_5) << 1));
    wr8(gfx_work_3, 0xCC);
    wr8(byte_product, 0x7E);

    for (;;) {
        at = rd16(figure_build_places + rd16(gfx_work_5));
        at = (u16)(at + rd16(rd24(gfx_work_2)));
        inc16(gfx_work_2);
        inc16(gfx_work_2);
        do {
            u16 tile = rd16(rd24(picture_list_pointer));

            wr16(gfx_work_10, tile);
            tile &= TILE_NUMBER;
            if (tile == 0) {
                at = clear_tile(at);
            } else {
                u16 from = (u16)(tile * TILE);

                from = (u16)(from + rd16(picture_tiles_address));
                if (rd16(gfx_work_10) & TURNED) {
                    at = flip_tile(bank, at, from);
                } else {
                    at = copy_tile(tiles, at, from);
                }
            }
            inc16(picture_list_pointer);
            inc16(picture_list_pointer);
        } while (dec8(gfx_work_1) != 0);
        if (dec8(gfx_work_3 + 1) == 0) {
            break;
        }
        wr8(gfx_work_1, rd8(gfx_work_1 + 1));
    }

    size = rd8(battler_sizes + rd8(picture_fighter));
    wr16(gfx_work_1, rd8(picture_sprite_counts + size));
    i = rd16(gfx_work_5);
    wr8(gfx_work_2, rd8(figure_offset_places + i));
    wr8(gfx_work_2 + 1, rd8(figure_offset_places + 1 + i));
    at = rd16(gfx_work_2);
    i = 0;
    do {
        u8 part = rd8(rd24(picture_list_pointer) + i);

        wr8(figure_sprite_offsets + at, part);
        wr8(figure_sprite_offsets + 1 + at, (part & 0x80) ? 0xFF : 0);
        at += 2;
        i++;
    } while (i != rd16(gfx_work_1));
    inc8(picture_made);
    return (struct r_a16_c){ 0, true };
}
