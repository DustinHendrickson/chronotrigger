/* Scrolling the world map: moving a layer by pixels and preparing the strips that come into view. */
#include "ct.h"

/* A layer in tiles of 8 pixels and in pixels, both ways round. The map wraps. */
enum {
    MAP_COLUMNS = 0xC0, MAP_ROWS = 0x80,
    MAP_WIDTH = 0x600, MAP_HEIGHT = 0x400,
    /* The map as it is stored: one byte for each tile of 16 pixels. */
    BIG_COLUMNS = 0x60, BIG_MAP_BYTES = 0x1800
};

enum { MAP_BANK = 0x7E };

/* The waiting transfers to video memory: 8 bytes each. */
enum {
    TRANSFER_SOURCE = world_transfers, TRANSFER_BANK = world_transfers + 2,
        TRANSFER_TARGET = world_transfers + 3,
    TRANSFER_LENGTH = world_transfers + 5, TRANSFER_STEP = world_transfers + 7,
    SECOND_SOURCE = world_transfers + 8, SECOND_BANK = world_transfers + 10,
        SECOND_TARGET = world_transfers + 11,
    SECOND_LENGTH = world_transfers + 13, SECOND_STEP = world_transfers + 15
};

/* A tile of 16 pixels is four words of the layer's screen, in this order. */
enum { UPPER_LEFT = world_argument_1, UPPER_RIGHT = world_object_state,
    LOWER_LEFT = world_sprite_x_or_work_word, LOWER_RIGHT = world_try_y };

/* One step on or back around a ring of `size`. */
static u16 step_on(u16 value, u16 size)
{
    value++;
    return value >= size ? 0 : value;
}

static u16 step_back(u16 value, u16 size)
{
    value--;
    return value & 0x8000 ? (u16)(size - 1) : value;
}

/* Finds the tables of the layer named at $00 (1 or 2) and leaves its offset, 0 or 2, at $0E.
   Layer 0 has none: the game stops for good. */
static u16 choose_layer(void)
{
    u16 layer = rd16(world_argument_1) & 3;
    u16 offset;

    if (layer == 0) {
        for (;;) { }
    }
    offset = (u16)((layer - 1) * 2);
    wr16(world_other_y_or_animation_wait, offset);
    wr16(world_object_tiles, rd16(world_big_tile_tables + offset));
    wr16(world_tile_kinds_pointer, rd16(world_layer_maps + offset));
    wr16(world_object_y_fraction, rd16(world_layer_screens + offset));
    return offset;
}

/*
 * @routine C2:0568 WorldScrollAcross
 * WHAT IT DOES: Moves one layer of the world map sideways by up to 128 pixels.
 * HOW: Finds the layer's tables (tile pictures, map, screen) and goes left or right by the
 * sign of the distance. With no layer named the original loops for ever.
 * WAITS: no.
 * Entry: the layer at $00, the signed distance at $01. Exit: nothing.
 */
void WorldScrollAcross(void)
{
    u8 distance;

    (void)choose_layer();
    distance = rd8(world_argument_2);
    if (distance == 0) {
        return;
    }
    if (distance & 0x80) {
        WorldScrollLeft(W(HI(rd16(world_object_y_fraction)), distance));
    } else {
        WorldScrollRight(distance);
    }
}

/*
 * @routine C2:059D WorldScrollLeft
 * WHAT IT DOES: Moves a layer left, a pixel at a time, and prepares a column of tiles each
 * time a new one comes into view.
 * HOW: The place in pixels ($20) and in small tiles ($E3) wrap around the map. When the
 * place is on a tile's edge, the column one tile to the left of the picture is built from
 * the map, starting a tile above the picture, and put into the list for the vertical blank.
 * WAITS: no.
 * Entry: a, the negative distance in its low byte; the layer's offset at $0E. Exit: nothing.
 */
void WorldScrollLeft(u16 a)
{
    wr16(world_other_x, (u16)(((a | 0xFF00) ^ 0xFFFF) + 1));
    do {
        u16 layer = rd16(world_other_y_or_animation_wait);
        u16 place;

        if ((rd16(DP(world_object_y_speed, layer)) & 7) == 0) {
            wr16(world_layer_columns + layer, step_back(rd16(world_layer_columns + layer), MAP_COLUMNS));
        }
        place = step_back(rd16(DP(world_object_y_speed, layer)), MAP_WIDTH);
        wr16(DP(world_object_y_speed, layer), place);
        if ((place & 7) == 0) {
            wr16(world_look_x, step_back(rd16(world_layer_columns + layer), MAP_COLUMNS) >> 1);
            wr16(world_look_y_or_script_wait, step_back(rd16(world_layer_rows + layer), MAP_ROWS) >> 1);
            if (rd16(DP(world_object_y_speed, layer)) & 8) {
                WorldBuildLeftColumn();
            } else {
                WorldBuildRightColumn();
            }
            layer = rd16(world_other_y_or_animation_wait);
            wr16(world_look_x, (u16)(rd16(DP(world_object_y_speed, layer)) - 8));
            WorldSendColumn();
        }
    } while (dec16(world_other_x) != 0);
}

/*
 * @routine C2:0607 WorldScrollRight
 * WHAT IT DOES: Moves a layer right, a pixel at a time, and prepares a column of tiles each
 * time a new one comes into view.
 * HOW: As to the left; the new column is the one 32 small tiles on.
 * WAITS: no.
 * Entry: a, the distance; the layer's offset at $0E. Exit: nothing.
 */
void WorldScrollRight(u8 a)
{
    wr16(world_other_x, a);
    do {
        u16 layer = rd16(world_other_y_or_animation_wait);
        u16 place = step_on(rd16(DP(world_object_y_speed, layer)), MAP_WIDTH);

        wr16(DP(world_object_y_speed, layer), place);
        if ((place & 7) == 0) {
            u16 column = step_on(rd16(world_layer_columns + layer), MAP_COLUMNS);

            wr16(world_layer_columns + layer, column);
            column += 0x20;
            if (column >= MAP_COLUMNS) {
                column -= MAP_COLUMNS;
            }
            wr16(world_look_x, column >> 1);
            wr16(world_look_y_or_script_wait, step_back(rd16(world_layer_rows + layer), MAP_ROWS) >> 1);
            if (rd16(DP(world_object_y_speed, layer)) & 8) {
                WorldBuildRightColumn();
            } else {
                WorldBuildLeftColumn();
            }
            layer = rd16(world_other_y_or_animation_wait);
            wr16(world_look_x, (u16)(rd16(DP(world_object_y_speed, layer)) + 0x100));
            WorldSendColumn();
        }
    } while (dec16(world_other_x) != 0);
}

/*
 * @routine C2:066C WorldScrollUpOrDown
 * WHAT IT DOES: Moves one layer of the world map up or down by up to 128 pixels.
 * HOW: Finds the layer's tables and goes by the sign of the distance. With no layer named
 * the original loops for ever.
 * WAITS: no.
 * Entry: the layer at $00, the signed distance at $01, positive for down.
 * Exit: x as the last step leaves it: the layer's offset, or the last entry in the list of
 * transfers.
 */
u16 WorldScrollUpOrDown(void)
{
    u16 layer = choose_layer();
    u8 distance = rd8(world_argument_2);

    if (distance == 0) {
        return layer;
    }
    if (distance & 0x80) {
        return WorldScrollUpSteps(W(HI(rd16(world_object_y_fraction)), distance));
    }
    return WorldScrollDownSteps(distance);
}

/*
 * @routine C2:06A1 WorldScrollUpSteps
 * WHAT IT DOES: Moves a layer up, a pixel at a time, and prepares a row of tiles each time a
 * new one comes into view.
 * HOW: As sideways, with $26 and $E7. The row is the one above the picture, and starts a
 * tile to the left of it.
 * WAITS: no.
 * Entry: a, the negative distance in its low byte; the layer's offset at $0E.
 * Exit: x, the layer's offset, or the list entry if the last pixel brought a row.
 */
u16 WorldScrollUpSteps(u16 a)
{
    u16 x;

    wr16(world_other_x, (u16)(((a | 0xFF00) ^ 0xFFFF) + 1));
    do {
        u16 layer = rd16(world_other_y_or_animation_wait);
        u16 place;

        x = layer;
        if ((rd16(DP(world_object_foot_or_limit, layer)) & 7) == 0) {
            wr16(world_layer_rows + layer, step_back(rd16(world_layer_rows + layer), MAP_ROWS));
        }
        place = step_back(rd16(DP(world_object_foot_or_limit, layer)), MAP_HEIGHT);
        wr16(DP(world_object_foot_or_limit, layer), place);
        if ((place & 7) == 0) {
            wr16(world_look_x, step_back(rd16(world_layer_columns + layer), MAP_COLUMNS) >> 1);
            wr16(world_look_y_or_script_wait, step_back(rd16(world_layer_rows + layer), MAP_ROWS) >> 1);
            if (rd16(DP(world_object_foot_or_limit, layer)) & 8) {
                WorldBuildUpperRow();
            } else {
                WorldBuildLowerRow();
            }
            layer = rd16(world_other_y_or_animation_wait);
            wr16(world_look_y_or_script_wait, (u16)(rd16(DP(world_object_foot_or_limit, layer)) - 8));
            x = WorldSendRow();
        }
    } while (dec16(world_other_x) != 0);
    return x;
}

/*
 * @routine C2:070B WorldScrollDownSteps
 * WHAT IT DOES: Moves a layer down, a pixel at a time, and prepares a row of tiles each time
 * a new one comes into view.
 * HOW: As upwards; the new row is the one 28 small tiles below the picture's top.
 * WAITS: no.
 * Entry: a, the distance; the layer's offset at $0E.
 * Exit: x, the layer's offset, or the list entry if the last pixel brought a row.
 */
u16 WorldScrollDownSteps(u8 a)
{
    u16 x;

    wr16(world_other_x, a);
    do {
        u16 layer = rd16(world_other_y_or_animation_wait);
        u16 place = step_on(rd16(DP(world_object_foot_or_limit, layer)), MAP_HEIGHT);

        x = layer;
        wr16(DP(world_object_foot_or_limit, layer), place);
        if ((place & 7) == 0) {
            u16 row;

            wr16(world_layer_rows + layer, step_on(rd16(world_layer_rows + layer), MAP_ROWS));
            wr16(world_look_x, step_back(rd16(world_layer_columns + layer), MAP_COLUMNS) >> 1);
            row = (u16)(rd16(world_layer_rows + layer) + 0x1C);
            if (row >= MAP_ROWS) {
                row -= MAP_ROWS;
            }
            wr16(world_look_y_or_script_wait, row >> 1);
            if (rd16(DP(world_object_foot_or_limit, layer)) & 8) {
                WorldBuildLowerRow();
            } else {
                WorldBuildUpperRow();
            }
            layer = rd16(world_other_y_or_animation_wait);
            wr16(world_look_y_or_script_wait, (u16)(rd16(DP(world_object_foot_or_limit, layer)) + 0xE0));
            x = WorldSendRow();
        }
    } while (dec16(world_other_x) != 0);
    return x;
}

/* The big tile of the map that the strip has come to, as the address of its four words. */
static u16 next_big_tile(void)
{
    u16 along = rd16(world_sprite_x_or_work_word);
    u16 line = rd16(world_object_state);
    u16 tile = rd16(AT(MAP_BANK, line) + along) & 0xFF;

    return (u16)(tile * 8 + rd16(world_object_tiles));
}

/* Puts one word into the strip buffer. */
static void put_in_strip(u16 place, u32 word_at)
{
    u16 word = rd16(word_at);
    u16 strip = rd16(world_try_y);

    wr16(AT(MAP_BANK, strip) + place, word);
}

/* A column of 30 small tiles: the upper and lower word of one side of each big tile. */
static void build_column(u32 upper, u32 lower)
{
    WorldColumnPlaces();
    wr16(world_trail_try, 30);
    do {
        u16 tile = next_big_tile();
        u16 place = rd16(world_look_y_or_script_wait);

        if (rd16(world_look_x) & 1) {
            u16 along;

            put_in_strip(place, lower + tile);
            along = (u16)(rd16(world_sprite_x_or_work_word) + BIG_COLUMNS);
            wr16(world_sprite_x_or_work_word, along >= BIG_MAP_BYTES ? 0 : along);
        } else {
            put_in_strip(place, upper + tile);
        }
        wr16(world_look_y_or_script_wait, (place + 2) & 0x3F);
        inc16(world_look_x);
    } while (dec16(world_trail_try) != 0);
}

/* A row of 34 small tiles: the left and right word of one half of each big tile. */
static void build_row(u32 left, u32 right)
{
    WorldRowPlaces();
    wr16(world_trail_try, 34);
    do {
        u16 tile = next_big_tile();
        u16 place = rd16(world_look_y_or_script_wait);

        if (rd16(world_look_x) & 1) {
            u16 along;

            put_in_strip(place, right + tile);
            along = (u16)(rd16(world_sprite_x_or_work_word) + 1);
            wr16(world_sprite_x_or_work_word, along >= BIG_COLUMNS ? 0 : along);
        } else {
            put_in_strip(place, left + tile);
        }
        wr16(world_look_y_or_script_wait, (place + 2) & 0x7F);
        inc16(world_look_x);
    } while (dec16(world_trail_try) != 0);
}

/*
 * @routine C2:0773 WorldBuildLeftColumn
 * WHAT IT DOES: Builds in the strip buffer a column of 30 small tiles, taken from the left
 * halves of a column of the map's big tiles.
 * HOW: Two small tiles come from each byte of the map; the map's bottom goes on at its top
 * and the strip wraps at 32 tiles like the screen it is for. $0008 counts the small tiles
 * and says by its lowest bit which half of a big tile is next.
 * WAITS: no.
 * Entry: the map's column and row at $08 and $0A, the layer's tables at $10 and $13.
 * Exit: nothing.
 */
void WorldBuildLeftColumn(void)
{
    build_column(UPPER_LEFT, LOWER_LEFT);
}

/*
 * @routine C2:07C2 WorldBuildRightColumn
 * WHAT IT DOES: Builds in the strip buffer a column of 30 small tiles, taken from the right
 * halves of a column of the map's big tiles.
 * HOW: As for the left halves.
 * WAITS: no.
 * Entry: the map's column and row at $08 and $0A, the layer's tables at $10 and $13.
 * Exit: nothing.
 */
void WorldBuildRightColumn(void)
{
    build_column(UPPER_RIGHT, LOWER_RIGHT);
}

/* The offset in the map of the row at $0A: 96 bytes a row, made with shifts. */
static u16 row_offset(void)
{
    u16 row = rd16(world_look_y_or_script_wait);
    u16 times_64 = (u16)(W(LO(row), HI(row)) >> 2);
    bool carry = times_64 & 1;

    wr16(world_trail_try, times_64);
    return add16(times_64 >> 1, rd16(world_trail_try), &carry);
}

/*
 * @routine C2:0811 WorldColumnPlaces
 * WHAT IT DOES: Works out where a column starts in the map, in the big tile and in the strip.
 * HOW: $02 gets the address of the column in the map's first row, $04 the offset of the row,
 * $06 the place in the strip buffer. $08 becomes 1 if the strip starts with the lower half
 * of a big tile, and $0A the place in the strip by the layer's height on the screen.
 * WAITS: no.
 * Entry: the map's column and row at $08 and $0A, the map at $13, the layer's offset at $0E.
 * Exit: nothing.
 */
void WorldColumnPlaces(void)
{
    u16 map, layer, place;

    wr16(world_sprite_x_or_work_word, row_offset());
    map = rd16(world_tile_kinds_pointer);
    wr16(world_object_state, (u16)(map + rd16(world_look_x)));
    wr16(world_try_y, rd16(world_strip_pointer));
    layer = rd16(world_other_y_or_animation_wait);
    wr16(world_look_x, 0);
    if (!(rd16(world_layer_rows + layer) & 1)) {
        inc16(world_look_x);
    }
    place = (u16)(rd16(DP(world_object_foot_or_limit, layer)) - 8) & 0xF8;
    wr16(world_look_y_or_script_wait, place >> 2);
}

/*
 * @routine C2:0843 WorldBuildUpperRow
 * WHAT IT DOES: Builds in the strip buffer a row of 34 small tiles, taken from the upper
 * halves of a row of the map's big tiles.
 * HOW: As a column, but along the row: the map's right edge goes on at its left one, and the
 * strip wraps at the 64 tiles of the screen.
 * WAITS: no.
 * Entry: the map's column and row at $08 and $0A, the layer's tables at $10 and $13.
 * Exit: nothing.
 */
void WorldBuildUpperRow(void)
{
    build_row(UPPER_LEFT, UPPER_RIGHT);
}

/*
 * @routine C2:088F WorldBuildLowerRow
 * WHAT IT DOES: Builds in the strip buffer a row of 34 small tiles, taken from the lower
 * halves of a row of the map's big tiles.
 * HOW: As for the upper halves.
 * WAITS: no.
 * Entry: the map's column and row at $08 and $0A, the layer's tables at $10 and $13.
 * Exit: nothing.
 */
void WorldBuildLowerRow(void)
{
    build_row(LOWER_LEFT, LOWER_RIGHT);
}

/*
 * @routine C2:08DB WorldRowPlaces
 * WHAT IT DOES: Works out where a row starts in the map, in the big tile and in the strip.
 * HOW: $02 gets the address of the row in the map, $04 the column in it, $06 the place in
 * the strip buffer. $08 becomes 1 if the strip starts with the right half of a big tile,
 * and $0A the place in the strip by the layer's sideways place on the screen.
 * WAITS: no.
 * Entry: the map's column and row at $08 and $0A, the map at $13, the layer's offset at $0E.
 * Exit: nothing.
 */
void WorldRowPlaces(void)
{
    u16 offset, layer, place;

    wr16(world_sprite_x_or_work_word, rd16(world_look_x));
    offset = row_offset();
    wr16(world_object_state, (u16)(offset + rd16(world_tile_kinds_pointer)));
    wr16(world_try_y, rd16(world_strip_pointer));
    layer = rd16(world_other_y_or_animation_wait);
    wr16(world_look_x, 0);
    if (!(rd16(world_layer_columns + layer) & 1)) {
        inc16(world_look_x);
    }
    place = (u16)(rd16(DP(world_object_y_speed, layer)) - 8) & 0x1F8;
    wr16(world_look_y_or_script_wait, place >> 2);
}

/*
 * @routine C2:090D WorldSendColumn
 * WHAT IT DOES: Puts the column just built into the list of transfers for the vertical blank.
 * HOW: The screen is two screens of 32 columns side by side; the second one's columns lie
 * $400 words on. The list is locked while the entry is written. The data goes down the
 * screen, 32 words, and the strip buffer moves on behind it.
 * WAITS: no.
 * Entry: the column's place in pixels at $08, the layer's screen at $16. Exit: nothing.
 */
void WorldSendColumn(void)
{
    u16 column = (rd16(world_look_x) >> 3) & 0x3F;
    u8 entry;

    if (column >= 0x20) {
        column += 0x3E0;
    }
    wr16(world_look_x, (u16)(column + rd16(world_object_y_fraction)));
    inc8(world_transfers_being_listed);
    entry = rd8(world_transfers_end);
    wr8(TRANSFER_BANK + entry, MAP_BANK);
    wr8(TRANSFER_STEP + entry, 0x81);
    wr16(TRANSFER_SOURCE + entry, rd16(world_strip_pointer));
    wr16(TRANSFER_TARGET + entry, rd16(world_look_x));
    wr16(TRANSFER_LENGTH + entry, 0x40);
    wr8(world_transfers_end, (u8)(entry + 8));
    wr8(world_transfers_being_listed, 0);
    wr16(world_strip_pointer, (u16)(rd16(world_strip_pointer) + 0x40));
}

/*
 * @routine C2:0961 WorldSendRow
 * WHAT IT DOES: Puts the row just built into the list of transfers for the vertical blank.
 * HOW: Two entries, as the row crosses the two screens that lie side by side: 32 words each.
 * WAITS: no.
 * Entry: the row's place in pixels at $0A, the layer's screen at $16.
 * Exit: x, the first of the two entries in the list.
 */
u16 WorldSendRow(void)
{
    u16 row = (rd16(world_look_y_or_script_wait) & 0xF8) << 2;
    u16 target = (u16)(row + rd16(world_object_y_fraction));
    u16 source;
    u8 entry;

    wr16(world_look_x, target);
    wr16(world_look_y_or_script_wait, (u16)(target + 0x400));
    inc8(world_transfers_being_listed);
    entry = rd8(world_transfers_end);
    wr8(TRANSFER_BANK + entry, MAP_BANK);
    wr8(SECOND_BANK + entry, MAP_BANK);
    wr8(TRANSFER_STEP + entry, 0x80);
    wr8(SECOND_STEP + entry, 0x80);
    wr16(TRANSFER_LENGTH + entry, 0x40);
    wr16(SECOND_LENGTH + entry, 0x40);
    source = rd16(world_strip_pointer);
    wr16(TRANSFER_SOURCE + entry, source);
    wr16(SECOND_SOURCE + entry, (u16)(source + 0x40));
    wr16(TRANSFER_TARGET + entry, rd16(world_look_x));
    wr16(SECOND_TARGET + entry, rd16(world_look_y_or_script_wait));
    wr8(world_transfers_end, (u8)(entry + 16));
    wr8(world_transfers_being_listed, 0);
    wr16(world_strip_pointer, (u16)(rd16(world_strip_pointer) + 0x80));
    return entry;
}
