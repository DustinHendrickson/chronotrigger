/*
 * The tiles of a full-screen effect: unpacks a set of them from the ROM into a buffer, turned the
 * way the set's list asks for, ready for the transfer to video memory.
 */
#include "ct.h"

enum {
    TILES_IN_SET = 0x40,            /* tiles a background set builds at a time */
    TILES_IN_SPRITE_SET = 0x20,
    TILE_NUMBER = 0x1FFF,           /* in a list's word: the tile */
    TILE_TWO_PLANES = 0x2000,       /* the tile has only two bit planes of its own */
    SMALL_TILE = 0x10,              /* bytes of a tile with two bit planes */
    LARGE_TILE = 0x20               /* and with four */
};

/* The two flip bits at the top of a list's word, as an index into a table of routines. */
static u16 flip_index(u16 entry)
{
    return (u16)(entry >> 13 & 0x0006);
}

/* Turns a run of 8 rows upside down: the first row changes places with the last, and so on. */
static u16 swap_rows(u16 tile)
{
    for (u16 row = 0; row < 8; row += 2) {
        u32 upper = effect_tile_buffer + tile + row;
        u32 lower = effect_tile_buffer + 14 + tile - row;

        wr16(map_column_offset_or_tile_row, rd16(upper));
        wr16(upper, rd16(lower));
        wr16(lower, rd16(map_column_offset_or_tile_row));
    }
    return (u16)(tile + SMALL_TILE);
}

/* Mirrors groups of 4 bytes from left to right with a table of bytes in reverse bit order. */
static u16 mirror_bytes(u16 tile, u8 groups)
{
    wr8(mask_byte_or_mirror_groups, groups);
    do {
        for (u16 i = 0; i < 4; i++) {
            u8 bits = rd8(effect_tile_buffer + tile + i);

            wr8(effect_tile_buffer + tile + i, rd8(mirrored_bytes + bits));
        }
        tile += 4;
    } while (dec8(mask_byte_or_mirror_groups) != 0);
    return tile;
}

/*
 * @routine CD:11B8 BattleGfxLoadEffectRecord
 * WHAT IT DOES: Fetches the record that says which tiles, tile map and frames an effect uses.
 * HOW: Six bytes a record. The third word goes to a second place as well, where the script engine
 * keeps what belongs to the first script.
 * WAITS: no.
 * Entry: the effect's number (the top bit is ignored). Exit: always true, left over from the loop.
 */
bool BattleGfxLoadEffectRecord(u16 effect)
{
    u16 twice = (u16)((effect & 0x7FFF) << 1);
    u16 record;

    wr16(effect_map_count, twice);
    record = (u16)((twice << 1) + rd16(effect_map_count));
    for (u16 i = 0; i < 6; i += 2) {
        wr16(effect_map_count + i, rd16(effect_records + (u16)(record + i)));
    }
    wr16(script_map_base, rd16(effect_map_base));
    return true;
}

/*
 * @routine CD:11E4 BattleGfxBuildTileSet
 * WHAT IT DOES: Builds 64 background tiles of four colours in the buffer.
 * HOW: The set's list has a word for each tile; its two top bits choose how the tile is turned.
 * WAITS: no.
 * Entry: the set's number. Exit: 0.
 */
u16 BattleGfxBuildTileSet(u16 set)
{
    u16 tile = 0;

    wr8(screen_scratch_offset, 0xCF);
    wr16(shake_setting, (u16)((set << 6) + 0x8000));
    wr16(packed_tile_or_tiles_left, TILES_IN_SET);
    do {
        tile = BattleGfxCopyTileFlipped(flip_index(rd16(rd24(shake_setting))), tile);
        inc16(shake_setting);
        inc16(shake_setting);
    } while (dec16(packed_tile_or_tiles_left) != 0);
    return 0;
}

/*
 * @routine CD:1221 BattleGfxTileTurned
 * WHAT IT DOES: Copies a background tile turned both ways.
 * HOW: Upside down first, then mirrored where it lies.
 * WAITS: no.
 * Entry: the tile's place in the buffer. Exit: the next tile's.
 */
u16 BattleGfxTileTurned(u16 tile)
{
    BattleGfxTileUpsideDown(tile);
    return BattleGfxMirrorTile(tile);
}

/*
 * @routine CD:1229 BattleGfxTileUpsideDown
 * WHAT IT DOES: Copies a background tile upside down.
 * HOW: A plain copy whose rows then change places.
 * WAITS: no.
 * Entry: the tile's place in the buffer. Exit: the next tile's.
 */
u16 BattleGfxTileUpsideDown(u16 tile)
{
    BattleGfxTileAsIs(tile);
    return swap_rows(tile);
}

/*
 * @routine CD:1275 BattleGfxTileMirrored
 * WHAT IT DOES: Copies a background tile mirrored left to right.
 * HOW: A plain copy, then runs on into the mirroring.
 * WAITS: no.
 * Entry: the tile's place in the buffer. Exit: the next tile's.
 */
u16 BattleGfxTileMirrored(u16 tile)
{
    BattleGfxTileAsIs(tile);
    return BattleGfxMirrorTile(tile);
}

/*
 * @routine CD:127A BattleGfxMirrorTile
 * WHAT IT DOES: Mirrors the background tile that lies in the buffer.
 * HOW: Each of its 16 bytes is looked up in a table of bytes in reverse bit order.
 * WAITS: no.
 * Entry: the tile's place in the buffer. Exit: the next tile's.
 */
u16 BattleGfxMirrorTile(u16 tile)
{
    return mirror_bytes(tile, SMALL_TILE / 4);
}

/*
 * @routine CD:12B8 BattleGfxTileAsIs
 * WHAT IT DOES: Copies the background tile the list stands at into the buffer.
 * HOW: Eight words, one from the upper half and one from the lower half by turns.
 * WAITS: no.
 * Entry: the tile's place in the buffer. Exit: the next tile's.
 */
u16 BattleGfxTileAsIs(u16 tile)
{
    u16 from = (u16)((rd16(rd24(shake_setting)) & TILE_NUMBER) << 3);

    for (u16 row = 0; row < 8; row += 2) {
        wr16(effect_tile_buffer + tile + row, rd16(effect_tile_graphics + from + row));
        wr16(effect_tile_buffer + 8 + tile + row, rd16(effect_tile_graphics + 8 + from + row));
    }
    return (u16)(tile + SMALL_TILE);
}

/*
 * @routine CD:1314 BattleGfxLoadTwoSpriteSets
 * WHAT IT DOES: Loads two sets of sprite tiles into the fifth and sixth place in video memory.
 * HOW: Sets the first set and the range of places, and goes on in the common loop.
 * WAITS: for the transfers, a frame or more each.
 * Entry: the first set's number in the low byte. Exit: 0.
 */
u16 BattleGfxLoadTwoSpriteSets(u16 set)
{
    wr8(tile_set_count, LO(set));
    wr8(sprite_set_place, 4);
    wr8(sprite_set_places_end, 6);
    return BattleGfxLoadSpriteSets(W(HI(set), 6));
}

/*
 * @routine CD:1323 BattleGfxLoadFourSpriteSets
 * WHAT IT DOES: Loads four sets of sprite tiles into the first four places in video memory.
 * HOW: Sets the first set and the range of places, and runs on into the common loop.
 * WAITS: for the transfers, a frame or more each.
 * Entry: the first set's number in the low byte. Exit: 0.
 */
u16 BattleGfxLoadFourSpriteSets(u16 set)
{
    wr8(tile_set_count, LO(set));
    wr8(sprite_set_place, 0);
    wr8(sprite_set_places_end, 4);
    return BattleGfxLoadSpriteSets(W(HI(set), 4));
}

/*
 * @routine CD:132E BattleGfxLoadSpriteSets
 * WHAT IT DOES: Builds sets of sprite tiles one after the other and sends each to its place in video
 * memory.
 * HOW: 32 tiles, $400 bytes, a set. A table gives the place of each.
 * WAITS: for the next frame first, then for each transfer.
 * Entry: only the high byte of the argument, which is handed to the wait. Exit: 0.
 */
u16 BattleGfxLoadSpriteSets(u16 kept)
{
    u8 next;

    BattleGfxWaitFrameWithMenus(kept, false);
    do {
        u16 place, target;

        wr16(packed_tile_or_tiles_left, TILES_IN_SPRITE_SET);
        BattleGfxBuildSpriteSet(rd8(tile_set_count));
        place = (u8)(rd8(sprite_set_place) << 1);
        target = rd16(sprite_set_addresses + place);
        wr16(shake_setting, TILES_IN_SPRITE_SET * LARGE_TILE);
        BattleGfxSendInParts(BANK(effect_tile_buffer), PTR(effect_tile_buffer), target);
        inc8(tile_set_count);
        inc8(sprite_set_place);
        next = rd8(sprite_set_place);
    } while (next != rd8(sprite_set_places_end));
    return 0;
}

/*
 * @routine CD:1368 BattleGfxBuildSpriteSet
 * WHAT IT DOES: Builds the tiles of one sprite set, sixteen colours each, in the buffer.
 * HOW: The set's list has a word a tile. Many tiles are stored with two bit planes only: a 2-bit
 * field for each tile says whether the other two planes stay empty, are filled where the tile is
 * drawn, or one of each, and so which colours it gets.
 * WAITS: no.
 * Entry: the set's number; the count of tiles in work RAM. Exit: 0.
 */
u16 BattleGfxBuildSpriteSet(u16 set)
{
    u16 tile = 0;
    u16 planes;

    wr8(screen_scratch_offset, 0xCF);
    wr8(tile_unpack_pointer_bank, 0xCF);
    wr16(tile_unpack_pointer, (u16)(set << 1));
    wr16(shake_setting, (u16)((set << 6) + 0xA000));
    planes = rd16(sprite_set_plane_fields + rd16(tile_unpack_pointer));
    wr16(sprite_set_planes, planes);
    wr16(sprite_set_planes + 2, planes);
    wr16(tiles_built, 0);
    do {
        u8 group = (rd8(tiles_built) & 0x18) >> 3;
        u8 fields = rd8(sprite_set_planes + group);
        u8 field;

        wr8(tile_plane_fields, fields);
        field = BattleGfxTilePlaneField(fields);
        wr16(mask_bits_left_or_plane_mask, rd16(tile_plane_masks + field));
        tile = BattleGfxCopySpriteTileFlipped(flip_index(rd16(rd24(shake_setting))), tile);
        inc16(tiles_built);
        inc16(shake_setting);
        inc16(shake_setting);
    } while (dec16(packed_tile_or_tiles_left) != 0);
    return 0;
}

/*
 * @routine CD:13CA BattleGfxTilePlaneField
 * WHAT IT DOES: Finds the 2-bit field of a sprite tile that says what its upper bit planes hold.
 * HOW: Two tiles side by side share a field, and a byte has four. Which pair it is chooses where to
 * enter a row of shifts.
 * WAITS: no.
 * Entry: only the high byte of the argument. Exit: twice the field.
 */
u8 BattleGfxTilePlaneField(u16 kept)
{
    u8 pair = rd8(tiles_built) & 0x06;

    return BattleGfxPlaneFieldOf(W(HI(kept), pair), rd8(tile_plane_fields));
}

/*
 * @routine CD:13DC BattleGfxPlaneField3
 * WHAT IT DOES: Takes the fourth 2-bit field, the highest.
 * HOW: Two bits down, and on into the next.
 * WAITS: no.
 * Entry: the byte. Exit: twice the field.
 */
u8 BattleGfxPlaneField3(u8 fields)
{
    return BattleGfxPlaneField2(fields >> 2);
}

/*
 * @routine CD:13DE BattleGfxPlaneField2
 * WHAT IT DOES: Takes the third 2-bit field.
 * HOW: Two bits down, and on into the next.
 * WAITS: no.
 * Entry: the byte. Exit: twice the field.
 */
u8 BattleGfxPlaneField2(u8 fields)
{
    return BattleGfxPlaneField1(fields >> 2);
}

/*
 * @routine CD:13E0 BattleGfxPlaneField1
 * WHAT IT DOES: Takes the second 2-bit field.
 * HOW: Two bits down, and on into the next.
 * WAITS: no.
 * Entry: the byte. Exit: twice the field.
 */
u8 BattleGfxPlaneField1(u8 fields)
{
    return BattleGfxPlaneField0(fields >> 2);
}

/*
 * @routine CD:13E2 BattleGfxPlaneField0
 * WHAT IT DOES: Takes the first 2-bit field, the lowest.
 * HOW: Masked, and doubled to index a table of words.
 * WAITS: no.
 * Entry: the byte. Exit: twice the field.
 */
u8 BattleGfxPlaneField0(u8 fields)
{
    return (u8)((fields & 0x03) << 1);
}

/*
 * @routine CD:13EE BattleGfxSpriteTileTurned
 * WHAT IT DOES: Copies a sprite tile turned both ways.
 * HOW: Upside down first, then mirrored where it lies.
 * WAITS: no.
 * Entry: the tile's place in the buffer. Exit: the next tile's.
 */
u16 BattleGfxSpriteTileTurned(u16 tile)
{
    BattleGfxSpriteTileUpsideDown(tile);
    return BattleGfxMirrorSpriteTile(tile);
}

/*
 * @routine CD:13F6 BattleGfxSpriteTileUpsideDown
 * WHAT IT DOES: Copies a sprite tile upside down.
 * HOW: A plain copy; then the rows of the lower and of the upper pair of bit planes change places.
 * WAITS: no.
 * Entry: the tile's place in the buffer. Exit: the next tile's.
 */
u16 BattleGfxSpriteTileUpsideDown(u16 tile)
{
    BattleGfxSpriteTileAsIs(tile);
    return BattleGfxSwapPlaneRows(BattleGfxSwapPlaneRows(tile));
}

/*
 * @routine CD:13FE BattleGfxSwapPlaneRows
 * WHAT IT DOES: Turns one pair of bit planes of the tile in the buffer upside down.
 * HOW: Four pairs of rows change places.
 * WAITS: no.
 * Entry: the pair's place in the buffer. Exit: the place 16 bytes on, where the next pair lies.
 */
u16 BattleGfxSwapPlaneRows(u16 planes)
{
    return swap_rows(planes);
}

/*
 * @routine CD:1445 BattleGfxSpriteTileMirrored
 * WHAT IT DOES: Copies a sprite tile mirrored left to right.
 * HOW: A plain copy, then runs on into the mirroring.
 * WAITS: no.
 * Entry: the tile's place in the buffer. Exit: the next tile's.
 */
u16 BattleGfxSpriteTileMirrored(u16 tile)
{
    BattleGfxSpriteTileAsIs(tile);
    return BattleGfxMirrorSpriteTile(tile);
}

/*
 * @routine CD:144A BattleGfxMirrorSpriteTile
 * WHAT IT DOES: Mirrors the sprite tile that lies in the buffer.
 * HOW: Each of its 32 bytes is looked up in a table of bytes in reverse bit order.
 * WAITS: no.
 * Entry: the tile's place in the buffer. Exit: the next tile's.
 */
u16 BattleGfxMirrorSpriteTile(u16 tile)
{
    return mirror_bytes(tile, LARGE_TILE / 4);
}

/*
 * @routine CD:1488 BattleGfxWidenTile
 * WHAT IT DOES: Copies a tile with two bit planes and makes the other two from it.
 * HOW: Where either plane has a dot, the new planes get one too, as far as the mask of the tile's
 * colour field lets them.
 * WAITS: no.
 * Entry: the tile's place in the ROM and in the buffer. Exit: nothing.
 */
void BattleGfxWidenTile(u16 from, u16 tile)
{
    for (u16 row = 0; row < 16; row += 2) {
        u16 dots = rd16(effect_sprite_graphics + from + row);

        wr16(effect_tile_buffer + tile + row, dots);
        dots = W(LO(dots), HI(dots));
        dots |= rd16(effect_tile_buffer + tile + row);
        dots &= rd16(mask_bits_left_or_plane_mask);
        wr16(effect_tile_buffer + 16 + tile + row, dots);
    }
}

/*
 * @routine CD:1509 BattleGfxSpriteTileAsIs
 * WHAT IT DOES: Copies the sprite tile the list stands at into the buffer.
 * HOW: A bit in the list's word tells a tile stored with two bit planes, which is widened, from one
 * with three. The third plane is a byte a row after the other two; the fourth is again made from all
 * of them and the mask.
 * WAITS: no.
 * Entry: the tile's place in the buffer. Exit: the next tile's.
 */
u16 BattleGfxSpriteTileAsIs(u16 tile)
{
    u16 entry = rd16(rd24(shake_setting));
    u16 from;

    wr16(map_column_or_list_entry, entry);
    from = (u16)((entry & TILE_NUMBER) << 3);
    entry = rd16(rd24(shake_setting));
    BattleGfxWidenTile(from, tile);
    if (entry & TILE_TWO_PLANES) {
        return (u16)(tile + LARGE_TILE);
    }
    from += 0x10;
    for (u16 row = 0; row < 8; row++) {
        u32 upper = effect_tile_buffer + 16 + tile + 2 * row;
        u16 third = rd16(effect_sprite_graphics + from + row) & 0x00FF;
        u16 dots;

        wr16(tile_unpack_pointer, third);
        dots = third | rd16(upper);
        dots &= rd16(mask_bits_left_or_plane_mask);
        dots = W(LO(dots), HI(dots));
        dots |= rd16(tile_unpack_pointer);
        wr16(upper, dots);
    }
    return (u16)(tile + LARGE_TILE);
}
