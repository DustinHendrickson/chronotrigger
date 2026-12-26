/* The map's tile layers and its properties: unpacked from the ROM, taken apart into planes of 64 by 64 tiles,
   and the map's exits and treasures entered on theirs. The planes lie side by side, 64 bytes of each to a row
   of 256. */
#include "ct.h"

enum {
    UNPACK_TO = 0xB500,             /* the unpacked map, in bank 7E: six bytes of settings, then the layers */
    LAYERS_FROM = 0xB506,
    WORK_BANK = 0x7E,
    LAYER_2_OWN = 0x02,             /* in the layers' switches */
    LAYER_3_OWN = 0x04,
    NOTHING_HERE = 0x80,            /* in the planes of exits and treasures */
    PLANE_SIDE = 0x40,
    MAP_NUMBER = 0x01FF,
    EXIT_BYTES = 7,
    EXIT_DOWN = 0x80,               /* an exit's size: a row of tiles, or with this a column */
    TREASURE_BYTES = 4,
    TREASURE_1_CLOSED = 0xFE,       /* the two pictures a treasure has on layer 1, before and after */
    TREASURE_1_OPEN = 0xFF,
    TREASURE_2_CLOSED = 0xE0,
    TREASURE_2_OPEN = 0xE1
};

/* One direction of a layer's own movement: 1, 2, 4 up to 64 16ths of a pixel a frame, right or down, or with
   the last bit left or up. */
static void drift_one_way(u32 drift, u8 power, u8 back)
{
    wr8(drift, (u8)(1 << (power - 1)));
    if (rd8(layer_scratch_column) & back) {
        wr8(drift, (u8)(-rd8(drift)));
    }
}

/* A layer's setting for its own movement: four bits across, four bits down. 0 leaves everything as it was. */
static void drift_of_layer(u8 setting, u32 across, u32 down, u8 layer)
{
    if (setting == 0) {
        return;
    }
    wr8(layer_scratch_column, setting);
    if (setting & 0x07) {
        drift_one_way(across, setting & 0x07, 0x08);
    }
    setting = rd8(layer_scratch_column) & 0x70;
    if (setting != 0) {
        drift_one_way(down, setting >> 4, 0x80);
    }
    set8(layers_drawn_whole, layer);
}

/*
 * @routine C0:A33B MapLayersLoad
 * WHAT IT DOES: Loads the map's tiles: unpacks them, reads its settings, and builds the planes of tiles,
 * properties, exits and treasures.
 * HOW: The scene's number for its map finds a three byte pointer. The unpacked map begins with six bytes: the
 * sizes of layers 1 and 2, in steps of 16 tiles; layer 3's size and four switches; the drift of layer 2; the
 * drift of layer 3; what the main and the sub screen show; the colour arithmetic. A map without layer 3 has
 * the size of it stored all the same.
 * WAITS: no.
 * Entry: the scene's record is chosen. Exit: nothing.
 */
void MapLayersLoad(void)
{
    u16 scene = rd16(place_record_offset);
    u16 map = rd16(place_record_layout + scene);
    bool carry = false;
    u8 v;

    wr16(field_scratch_word, map);
    map = add16(map, rd16(field_scratch_word), &carry);
    map = add16(map, rd16(field_scratch_word), &carry);
    wr16(unpack_source, rd16(map_layout_pointers + map));
    wr16(unpack_target, UNPACK_TO);
    wr8(unpack_source_bank, rd8(map_layout_pointers + 2 + map));
    wr8(unpack_target_bank, WORK_BANK);
    SystemUnpackDataEntry();

    wr8(layer1_width_high, 0);
    wr8(layer1_height_high, 0);
    wr8(layer2_width_high, 0);
    wr8(layer2_height_high, 0);
    wr8(layer3_width_high, 0);
    wr8(layer3_height_high, 0);

    /* Switches: is there a layer 3; the other way of layer 2; do the layers go with layer 1. */
    v = rd8(map_data_switches);
    wr8(layer_scratch_word, v);
    wr8(place_layer_settings, v >> 7);
    wr8(layer2_at_half_speed, (rd8(layer_scratch_word) & 0x40) ? 0x80 : 0);
    wr8(layers_on_their_own, (rd8(layer_scratch_word) & 0x20) ? LAYER_3_OWN : 0);
    if (rd8(layer_scratch_word) & 0x10) {
        set8(layers_on_their_own, LAYER_2_OWN);
    }

    /* The sizes, 16 to 64 tiles. */
    wr8(layer3_width, (u8)(((rd8(layer_scratch_word) & 0x03) + 1) << 4));
    wr8(layer3_height, (u8)(((rd8(layer_scratch_word) & 0x0C) + 4) << 2));
    v = rd8(map_data_sizes);
    wr8(layer_scratch_column, v);
    wr8(layer1_width, (u8)(((v & 0x03) + 1) << 4));
    wr8(layer1_height, (u8)(((rd8(layer_scratch_column) & 0x0C) + 4) << 2));
    wr8(layer2_width, (u8)((rd8(layer_scratch_column) & 0x30) + 0x10));
    wr8(layer2_height, (u8)(((rd8(layer_scratch_column) & 0xC0) >> 2) + 0x10));

    v = rd8(map_data_colour_mixing);
    wr8(place_colour_mixing, v);
    wr8(field_colour_mixing, v);

    v = rd8(map_data_screens);
    wr8(layer_scratch_word, v);
    wr8(layer_scratch_column, v & 0x07);
    v = (u8)((rd8(layer_scratch_word) & 0x08) << 1);
    v |= rd8(layer_scratch_column);
    wr8(map_main_layers, v);
    if (rd8(layer_3_given_up) != 0) {
        wr8(map_main_layers, rd8(map_main_layers) & 0x13);
    }
    wr8(layer_scratch_column, (rd8(layer_scratch_word) & 0x70) >> 4);
    v = (rd8(layer_scratch_word) & 0x80) >> 3;
    v |= rd8(layer_scratch_column);
    wr8(map_sub_layers, v);
    if (rd8(layer_3_given_up) != 0) {
        wr8(map_sub_layers, rd8(map_sub_layers) & 0x13);
    }

    wr8(layers_drawn_whole, rd8(layers_on_their_own));
    drift_of_layer(rd8(map_data_drift_2), layer2_drift_x, layer2_drift_y, LAYER_2_OWN);
    drift_of_layer(rd8(map_data_drift_3), layer3_drift_x, layer3_drift_y, LAYER_3_OWN);

    MapSetSizes();
    MapPlanesFromUnpacked();
    MapExitsPlane();
}

/*
 * @routine C0:A508 MapNothing
 * WHAT IT DOES: Nothing. The setting up of a map calls it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapNothing(void)
{
}

/*
 * @routine C0:A509 MapScreenSettings
 * WHAT IT DOES: Gives the picture hardware the map's settings: which layers each screen shows and the colour
 * arithmetic, and no mosaic.
 * HOW: Four registers are written.
 * WAITS: no.
 * Entry: the map's settings are read. Exit: nothing.
 */
void MapScreenSettings(void)
{
    wr8(TM, rd8(map_main_layers));
    wr8(TS, rd8(map_sub_layers));
    wr8(CGADSUB, rd8(place_colour_mixing));
    wr8(MOSAIC, 0);
}

/* A layer's size becomes the two ends of a plane's loops: the first column behind a row, whose high byte then
   counts the rows, and the first row behind the plane. */
static void loop_ends(u32 width, u32 height)
{
    wr16(layer_scratch_column, W(rd8(height), 0));
    wr16(layer_scratch_row, rd8(width));
}

/* The next tile of a plane: on in the row, or to the beginning of the next. False when the plane is over. */
static bool next_tile(u16 *tile)
{
    *tile = (u16)(*tile + 1);
    if (*tile < rd16(layer_scratch_row)) {
        return true;
    }
    *tile = W(inc8(layer_scratch_row_high), 0);
    return *tile < rd16(layer_scratch_column);
}

/* A layer's tile numbers, one byte after the other through the port. */
static void read_layer(u32 plane, u32 width, u32 height)
{
    u16 tile = 0;

    loop_ends(width, height);
    do {
        wr8(plane + tile, rd8(WMDATA));
    } while (next_tile(&tile));
}

/*
 * @routine C0:A521 MapPlanesFromUnpacked
 * WHAT IT DOES: Spreads the unpacked map into planes: the tiles of layers 1 and 2, and of 3 if there is one,
 * and three planes of what each tile of layer 1's size is to walk on.
 * HOW: Everything is read in one go through the work RAM port. The properties come as three bytes a tile.
 * With the first one's top bit set a count follows, and that many tiles, 256 for a count of 0, get the same
 * three; such a run goes on over the ends of rows, and stops with the plane.
 * WAITS: no.
 * Entry: the map is unpacked and its sizes are read. Exit: nothing.
 */
void MapPlanesFromUnpacked(void)
{
    u16 tile;

    wr16(WMADDL, LAYERS_FROM);
    wr8(WMADDH, 0);
    read_layer(layer1_map, layer1_width, layer1_height);
    read_layer(layer2_map, layer2_width, layer2_height);
    if (rd8(place_layer_settings) & 0x01) {
        read_layer(layer3_map, layer3_width, layer3_height);
    }

    loop_ends(layer1_width, layer1_height);
    tile = 0;
    do {
        u8 v = rd8(WMDATA);
        u16 count;

        if (!(v & 0x80)) {
            wr8(layer_map_extra_bits + tile, v);
            wr8(map_properties + tile, rd8(WMDATA));
            wr8(map_properties_second + tile, rd8(WMDATA));
            continue;
        }
        v &= 0x7F;
        wr8(strip_column_or_ground_shape, v);
        wr8(layer_map_extra_bits + tile, v);
        v = rd8(WMDATA);
        wr8(strip_row_or_ground_properties, v);
        wr8(map_properties + tile, v);
        v = rd8(WMDATA);
        wr8(strip_tiles_or_ground_heights, v);
        wr8(map_properties_second + tile, v);
        count = rd8(WMDATA);
        if (count == 0) {
            count = 0x0100;
        }
        while (--count != 0) {
            if (!next_tile(&tile)) {
                return;
            }
            wr8(layer_map_extra_bits + tile, rd8(strip_column_or_ground_shape));
            wr8(map_properties + tile, rd8(strip_row_or_ground_properties));
            wr8(map_properties_second + tile, rd8(strip_tiles_or_ground_heights));
        }
    } while (next_tile(&tile));
}

/* Fills a whole plane with the mark for nothing: its first row byte by byte, the 63 others copied from it,
   from the last up. */
static void empty_plane(u32 plane)
{
    u16 i;

    for (i = 0; i < PLANE_SIDE; i++) {
        wr8(plane + i, NOTHING_HERE);
    }
    for (i = PLANE_SIDE - 1; i != 0; i--) {
        move_up(plane + ((u32)i << 8), plane, PLANE_SIDE);
    }
}

/*
 * @routine C0:A66B MapExitsPlane
 * WHAT IT DOES: Enters the map's exits on a plane: each tile gets the number of the exit on it, or $80.
 * HOW: The exits of all maps lie one after the other, found through a table of where each map's begin. A
 * record of seven bytes begins with the first tile and a size less 1; the size's top bit says that the exit
 * goes down instead of right. A tile past the map's edge comes in at the other side.
 * WAITS: no.
 * Entry: the map's number and size. Exit: nothing.
 */
void MapExitsPlane(void)
{
    u16 record;

    empty_plane(map_exit_numbers);
    record = (u16)((rd16(place_number) & MAP_NUMBER) << 1);
    wr16(place_exits_first, rd16(map_exit_records + record));
    wr16(layer_scratch_end, rd16(map_exit_records + (u16)(record + 2)));
    record = rd16(place_exits_first);
    wr16(layer_scratch_row, 0);
    while (record < rd16(layer_scratch_end)) {
        u8 size = rd8(exit_record_size + record);
        u8 number;
        u16 tile = rd16(map_exit_records + record);

        wr16(layer_scratch_column, record);
        tile &= rd16(layer1_column_mask);
        if (size & EXIT_DOWN) {
            size &= 0x7F;
            for (;;) {
                number = rd8(layer_scratch_row);
                wr8(map_exit_numbers + tile, number);
                if (size == 0) {
                    break;
                }
                size--;
                tile = (u16)(tile + 0x0100);
                tile &= rd16(layer1_column_mask);
            }
        } else {
            for (;;) {
                number = rd8(layer_scratch_row);
                wr8(map_exit_numbers + tile, number);
                if (size == 0) {
                    break;
                }
                size--;
                tile = W(HI(tile), LO(tile + 1) & rd8(layer1_column_mask));
            }
        }
        wr8(layer_scratch_row, (u8)(number + 1));
        record = (u16)(rd16(layer_scratch_column) + EXIT_BYTES);
    }
}

/*
 * @routine C0:A712 MapTreasuresPlane
 * WHAT IT DOES: Enters the map's treasures on a plane: each tile gets the number of the treasure on it, or
 * $80. Those already taken are shown open.
 * HOW: As for the exits, with records of four bytes. A list that begins with 0 stands for that of another
 * map, whose number follows. Where the treasure is taken, the tile of layer 1 is changed from closed to open,
 * for the two pictures of closed treasures, if the tile is one of the second tile set.
 * WAITS: no.
 * Entry: the map's number and size; the tiles are loaded. Exit: nothing.
 */
void MapTreasuresPlane(void)
{
    u16 map, record;

    empty_plane(map_chest_numbers);
    wr16(chest_records_begin, rd16(place_chest_offsets));
    map = rd16(place_number) & MAP_NUMBER;
    for (;;) {
        u16 other;

        map = (u16)(map << 1);
        wr16(layer_scratch_end, rd16(place_chest_offsets + 2 + map));
        record = rd16(place_chest_offsets + map);
        if (record == rd16(layer_scratch_end)) {
            return;
        }
        wr16(place_chests_begin, record);
        wr16(layer_scratch_word, map);
        other = rd16(chest_positions + record);
        if (other != 0) {
            break;
        }
        map = rd16(chest_contents + record);
    }

    record = rd16(place_chests_begin);
    wr16(layer_scratch_row, 0);
    while (record < rd16(layer_scratch_end)) {
        u16 tile = rd16(chest_positions + record);

        wr16(layer_scratch_column, record);
        tile &= rd16(layer1_column_mask);
        wr8(map_chest_numbers + tile, rd8(layer_scratch_row));
        if (MapTreasureTaken() && (rd8(layer_map_extra_bits + tile) & 0x01)) {
            u8 picture = rd8(layer1_map + tile);

            if (picture == TREASURE_1_CLOSED) {
                wr8(layer1_map + tile, TREASURE_1_OPEN);
            } else if (picture == TREASURE_2_CLOSED) {
                wr8(layer1_map + tile, TREASURE_2_OPEN);
            }
        }
        inc8(layer_scratch_row);
        record = (u16)(rd16(layer_scratch_column) + TREASURE_BYTES);
    }
}

/*
 * @routine C0:A7BC MapTreasureTaken
 * WHAT IT DOES: Tells whether the party has already taken the treasure being looked at.
 * HOW: The record's place counted from the first treasure of the game is its number, and the number is that
 * of a bit among the 512 kept for treasures.
 * WAITS: no.
 * Entry: the record's place is stored. Exit: true if it is taken.
 */
bool MapTreasureTaken(void)
{
    u16 number = rd16(layer_scratch_column);
    u16 place;
    u8 taken;

    number = (u16)(number - rd16(chest_records_begin)) >> 2;
    wr16(layer_scratch_word, number);
    place = (number >> 3) & 0x3F;
    wr8(layer_scratch_word, rd8(bit_masks + (rd8(layer_scratch_word) & 0x07)));
    taken = rd8(chests_opened + place);
    return (taken & rd8(layer_scratch_word)) != 0;
}
