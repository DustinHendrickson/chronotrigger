/* A screen effect's tile maps and colours, unpacked into work RAM. */
#include "ct.h"

/* Three colours of a set go to a place among the colours, as they should be and as they are shown. */
static void load_three_colours(u8 set, u32 colours, u32 shown)
{
    u16 from = (u16)(set << 3), i, v;

    for (i = 0; i != 6; i += 2) {
        v = rd16(effect_colour_table + from + i);
        wr16(colours + i, v);
        wr16(shown + i, v);
    }
}

/*
 * @routine CD:1004 BattleGfxLoadEffectColours
 * WHAT IT DOES: Loads the screen effect's colours, two sets of three.
 * HOW: Each set's number is in the effect's record; $FF leaves the colours alone.
 * WAITS: no.
 * Entry: the record is loaded. Exit: 0.
 */
u16 BattleGfxLoadEffectColours(void)
{
    enum { NO_COLOURS = 0xFF };
    u8 set;

    set = rd8(effect_colour_sets);
    if (set != NO_COLOURS) {
        load_three_colours(set, effect_colours + 2, effect_colours_shown + 2);
    }
    set = rd8(effect_colour_sets + 1);
    if (set != NO_COLOURS) {
        load_three_colours(set, effect_colours + 10, effect_colours_shown + 10);
    }
    return 0;
}

/*
 * @routine CD:1052 BattleGfxClearEffectMaps
 * WHAT IT DOES: Fills the room for a screen effect's tile maps with empty tiles.
 * HOW: Three stretches of 4 KB, one after the other.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxClearEffectMaps(void)
{
    BattleGfxClearEffectMapPart(0x0000);
    BattleGfxClearEffectMapPart(0x1000);
    return BattleGfxClearEffectMapPart(0x2000);
}

/*
 * @routine CD:1061 BattleGfxClearEffectMapPart
 * WHAT IT DOES: Fills 4 KB of the tile maps with the empty tile.
 * HOW: Writes the two halves of 2 KB side by side.
 * WAITS: no.
 * Entry: x the offset. Exit: 0.
 */
u16 BattleGfxClearEffectMapPart(u16 x)
{
    enum { EMPTY_TILE = 0x00EE };

    wr16(shake_setting, (u16)(x + 0x0800));
    do {
        wr16(effect_maps + x, EMPTY_TILE);
        wr16(effect_maps + 2048 + x, EMPTY_TILE);
        x = (u16)(x + 2);
    } while (x != rd16(shake_setting));
    return 0;
}

/* Goes on to the packed map's next byte. In the maps of the second kind the bytes lie in rings of 32. */
static void next_map_byte(void)
{
    enum { RING = 0x20 };
    u16 v;

    if (rd8(map_byte_step) & 0x80) {
        inc8(map_ring_count);
        inc16(shake_setting);
        if ((rd16(map_ring_count) & (RING - 1)) == 0) {
            wr16(shake_setting, (u16)(rd16(shake_setting) - RING));
        }
    } else {
        v = rd16(shake_setting);
        wr16(shake_setting, (u16)(v + rd16(map_byte_step)));
    }
}

/* One tile that is not empty: works out its number and marks and puts it into the map. */
static void put_map_tile(void)
{
    u16 at;
    u8 v, tile, bit;

    v = rd8(map_column_or_list_entry);
    v = (u8)(v + rd8(map_column_shift));
    wr16(map_column_offset_or_tile_row, rd8(map_columns + v));
    at = (u16)(rd8(map_row) << 5);
    at = (u16)(at + rd16(map_column_offset_or_tile_row));
    wr8(packed_tile_or_tiles_left, rd8(rd24(shake_setting)));
    next_map_byte();

    wr8(tile_number_low, (u8)((rd8(packed_tile_or_tiles_left) & 0x07) << 1));
    tile = (u8)((rd8(packed_tile_or_tiles_left) & 0x38) << 2);
    tile = (u8)(tile + rd8(tile_number_low));
    wr8(rd24(tile_unpack_pointer) + at, tile);
    tile >>= 1;
    wr8(tile_palette_bit, rd8(battle_bit_masks + (tile & 7)));
    v = (u8)((tile >> 3) + rd8(first_tile_set));
    bit = rd8(effect_tile_colour_bits + v);
    if (bit & rd8(tile_palette_bit)) {
        wr8(tile_palette_bit, 0x04);
    } else {
        wr8(tile_palette_bit, 0);
    }
    v = rd8(packed_tile_or_tiles_left) & 0xC0;
    v ^= rd8(map_turning);
    v |= rd8(map_tile_marks);
    v |= rd8(tile_palette_bit);
    wr8(rd24(tile_unpack_pointer) + (u16)(at + 1), v);
}

/*
 * @routine CD:107D BattleGfxUnpackEffectMaps
 * WHAT IT DOES: Unpacks all tile maps of a screen effect.
 * HOW: A map is 16 tiles wide and as many rows high as the record says. It begins with a step byte, then come
 * two bytes a row whose bits say which tiles are not empty, then a byte for each of those: 6 bits of number,
 * 2 for the tile's turning. The bytes are read with the step between them; a step with bit 7 set means one
 * after the other in a ring of 32. A bit table by tile number, chosen by the effect's first tile set, says
 * which tiles take the second set of colours. Each map goes 512 bytes behind the one before.
 * WAITS: no.
 * Entry: x the effect's first tile set. Exit: nothing.
 */
void BattleGfxUnpackEffectMaps(u16 x)
{
    enum { WIDTH = 16, MASK_BYTES = 0x20, MAP_SIZE = 0x0200, MAP_COUNT_BITS = 0x3F };
    u16 i, v;
    u8 bits;

    wr16(first_tile_set, x);
    wr8(map_ring_count, 0);
    wr8(map_tile_marks, 0x38);
    wr8(map_column_shift, 0);
    wr8(map_turning, 0);
    wr8(screen_scratch_offset, BANK(packed_map_pointers));
    wr16(tile_unpack_pointer, PTR(effect_maps));
    wr8(tile_unpack_pointer_bank, BANK(effect_maps));
    wr8(effect_map_count, rd8(effect_map_count) & MAP_COUNT_BITS);
    do {
        wr8(map_rows_left, rd8(effect_map_rows));
        v = (u16)(rd16(effect_map_number) << 1);
        wr16(shake_setting, rd16(packed_map_pointers + v));
        wr16(map_byte_step, rd16(rd24(shake_setting)) & 0x00FF);
        for (i = 1; i != MASK_BYTES + 1; i += 2) {
            wr16(map_ring_count + i, rd16(rd24(shake_setting) + i));
        }
        v = (u16)(((rd16(effect_map_rows) & 0x00FF) << 1) + 1);
        wr16(shake_setting, (u16)(v + rd16(shake_setting)));
        wr16(map_column_or_list_entry, 0);
        wr16(mask_byte_or_mirror_groups, 0);
        wr8(mask_bits_left_or_plane_mask, 1);
        do {
            do {
                if (dec8(mask_bits_left_or_plane_mask) == 0) {
                    wr8(mask_bits_left_or_plane_mask, 8);
                    v = rd16(mask_byte_or_mirror_groups);
                    inc8(mask_byte_or_mirror_groups);
                    wr8(mask_bits, rd8(map_masks + v));
                }
                bits = rd8(mask_bits);
                wr8(mask_bits, (u8)(bits << 1));
                if (bits & 0x80) {
                    put_map_tile();
                }
                inc8(map_column_or_list_entry);
            } while (rd8(map_column_or_list_entry) != WIDTH);
            wr8(map_column_or_list_entry, 0);
            inc8(map_row);
        } while (dec8(map_rows_left) != 0);
        wr16(tile_unpack_pointer, (u16)(rd16(tile_unpack_pointer) + MAP_SIZE));
        inc16(effect_map_number);
    } while (dec8(effect_map_count) != 0);
}
