/* Copying a block of the map over another place of it, plane by plane, as events do to change the map. */
#include "ct.h"

enum {
    WORK_BANK = 0x7E,
    ROW = 0x0100,

    COPY_LAYER_1 = 0x01,        /* what is copied */
    COPY_LAYER_2 = 0x02,
    COPY_LAYER_3 = 0x04,
    COPY_SHAPES = 0x08,
    COPY_PROPERTIES = 0x10,
    COPY_HEIGHTS = 0x20,
    COPY_LAYER_1_SET = 0x40,
    COPY_LAYER_2_SET = 0x80
};

/* The block's width and height, each less 1. */
static void block_size(void)
{
    u8 last = rd8(map_copy_last_column);

    wr8(field_scratch_count, (u8)(last - rd8(map_copy_first_column)));
    last = rd8(map_copy_last_row);
    wr8(field_scratch_row, (u8)(last - rd8(map_copy_first_row)));
}

/* The same column in the next row. */
static u16 next_row(u16 tile, u32 column)
{
    return ((u16)(tile + ROW) & 0xFF00) | rd16(column);
}

/* Copies one bit of the first property byte for each tile of the block: which of its two tile sets a layer's
   tile is from. Gives where the copy ended. */
static u16 copy_set_bits(u8 bit)
{
    u16 from, to;

    wr8(field_scratch_high, 0);
    wr8(field_scratch_row + 1, 0);
    wr8(field_scratch_place_2 + 1, 0);
    block_size();
    from = rd16(map_copy_first_column);
    wr16(field_scratch_df, from & 0x00FF);
    to = rd16(map_copy_target);
    wr16(field_scratch_e1, to & 0x00FF);
    for (;;) {
        u8 left, v;

        wr8(field_scratch_place_2, rd8(field_scratch_count));
        for (;;) {
            wr8(field_scratch_word, rd8(layer_map_extra_bits + from) & bit);
            v = rd8(layer_map_extra_bits + to) & (u8)~bit;
            v |= rd8(field_scratch_word);
            wr8(layer_map_extra_bits + to, v);
            left = rd8(field_scratch_place_2);
            if (left == 0) {
                break;
            }
            wr8(field_scratch_place_2, (u8)(left - 1));
            from = (u16)(from + 1);
            to = (u16)(to + 1);
        }
        if (rd8(field_scratch_row) == 0) {
            return to;
        }
        dec8(field_scratch_row);
        from = next_row(from, field_scratch_df);
        to = next_row(to, field_scratch_e1);
    }
}

/*
 * @routine C0:AF4E MapCopyBlock
 * WHAT IT DOES: Copies a block of the map's tiles and properties to another place on the same map.
 * HOW: Eight switches say what is copied: the tiles of the three layers, the three property planes, and the
 * bits that say which tile set the tiles of layers 1 and 2 are from. The switches are read again after each
 * part.
 * WAITS: no.
 * Entry: the block's first and last tile, the first tile of the target and the switches are stored; y = the
 * caller's. Exit: y, or the low byte of the place the last copy ended at.
 */
u8 MapCopyBlock(u8 y)
{
    u8 what = rd8(map_copy_layers);

    if (what == 0) {
        return y;
    }
    if (what & COPY_LAYER_1) {
        wr16(way_from_column, PTR(layer1_map));
        y = MapCopyBlockPlane();
        what = rd8(map_copy_layers);
    }
    if (what & COPY_LAYER_2) {
        wr16(way_from_column, PTR(layer2_map));
        y = MapCopyBlockPlane();
        what = rd8(map_copy_layers);
    }
    if (what & COPY_LAYER_3) {
        wr16(way_from_column, PTR(layer3_map));
        y = MapCopyBlockPlane();
        what = rd8(map_copy_layers);
    }
    if (what & COPY_SHAPES) {
        wr16(way_from_column, PTR(layer_map_extra_bits));
        y = MapCopyBlockPlane();
        what = rd8(map_copy_layers);
    }
    if (what & COPY_PROPERTIES) {
        wr16(way_from_column, PTR(map_properties));
        y = MapCopyBlockPlane();
        what = rd8(map_copy_layers);
    }
    if (what & COPY_HEIGHTS) {
        wr16(way_from_column, PTR(map_properties_second));
        y = MapCopyBlockPlane();
        what = rd8(map_copy_layers);
    }
    if (what & COPY_LAYER_1_SET) {
        y = LO(copy_set_bits(0x01));
    }
    if (rd8(map_copy_layers) & COPY_LAYER_2_SET) {
        y = LO(copy_set_bits(0x02));
    }
    return y;
}

/*
 * @routine C0:B096 MapCopyBlockPlane
 * WHAT IT DOES: Copies the block in one plane.
 * HOW: Row by row with a block move, from the first row down and from left to right, so a block that is
 * copied a little to the right or down over itself repeats its beginning.
 * WAITS: no.
 * Entry: the block, the target and the plane's beginning are stored. Exit: the low byte of the place behind
 * the last tile written.
 */
u8 MapCopyBlockPlane(void)
{
    u16 from, to, more;

    wr8(field_scratch_high, 0);
    wr8(field_scratch_row + 1, 0);
    block_size();
    from = rd16(map_copy_first_column);
    from = (u16)(from + rd16(way_from_column));
    wr16(field_scratch_df, from & 0x00FF);
    to = rd16(map_copy_target);
    to = (u16)(to + rd16(way_from_column));
    wr16(field_scratch_e1, to & 0x00FF);
    for (;;) {
        more = rd16(field_scratch_count);
        move_up(AT(WORK_BANK, to), AT(WORK_BANK, from), (u32)more + 1);
        from = (u16)(from + more + 1);
        to = (u16)(to + more + 1);
        if (rd16(field_scratch_row) == 0) {
            return LO(to);
        }
        dec16(field_scratch_row);
        from = (u16)(from - rd16(field_scratch_count) - 1 + ROW);
        to = (u16)(to - rd16(field_scratch_count) - 1 + ROW);
    }
}
