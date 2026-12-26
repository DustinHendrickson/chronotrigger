/* Loading a world: its record in the ROM, and the unpacking of its tiles, colours, maps, places and
   scripts. */
#include "ct.h"

/*
 * A world's record is 23 bytes, pointed at from $ED. Each byte is a number in one of the
 * tables of packed data; one with the top bit set stands for nothing. The tables hold a
 * 24-bit address for each number.
 */
enum {
    RECORD_LAYER_TILES = 0,             /* seven of them, 4 KB each */
    RECORD_TILES_KEPT = 7,
    RECORD_TEXT_TILES = 8,
    RECORD_COLOURS = 10,
    RECORD_COLOURS_KEPT = 11,
    RECORD_SPRITE_TILES = 12,           /* four of them, 4 KB each */
    RECORD_BIG_TILES = 16,
    RECORD_MAPS = 17,
    RECORD_TILE_KINDS = 18,
    RECORD_REGIONS = 19,
    RECORD_LAYER_3 = 20,
    RECORD_PLACES = 21,
    RECORD_SCRIPTS = 22,
    STANDS_FOR_NOTHING = 0x80
};

/* The worlds are the maps from this number on; their records lie in this bank. */
enum { FIRST_WORLD = 0x1F0, RECORD_BANK = 0xC6 };

/* Where packed data is unpacked to before it goes to video memory. */
enum { UNPACK_AT = 0x9000, UNPACK_BANK = 0x7F, WORK_BANK = 0x7E };

/* The world's 256 colours, and the walking characters' own. */
enum { COLOURS_AT = 0x8C00, CHARACTER_COLOURS_AT = 0x8E00, COLOURS_SIZE = 0x200 };

/* The world's scripts; the first one, which starts everything else, is at their start. */
enum { SCRIPTS_AT = 0x0400 };

/* Points the port to work RAM at an address of its first bank. */
static void set_port(u16 address)
{
    wr16(WMADDL, address);
    wr8(WMADDH, WORK_BANK);
}

/* Says where the next block is unpacked to. */
static void unpack_to(u16 address, u8 bank)
{
    wr16(unpack_target, address);
    wr8(unpack_target_bank, bank);
}

/*
 * Unpacks the block that byte `field` of a record names. The record is reached through the
 * pointer at `record`; the table of addresses is given by its first word and its first bank
 * byte. The number is read twice to multiply it by three. Hands back the offset in the table,
 * or `offset` as it came if the byte stands for nothing.
 */
static u16 unpack_field(u32 record, u16 field, u32 addresses, u32 banks, u16 offset)
{
    u8 number = rd8(rd24(record) + field);

    if (number & STANDS_FOR_NOTHING) {
        return offset;
    }
    number = (u8)(number << 1);
    offset = (u8)(number + rd8(rd24(record) + field));
    wr16(unpack_source, rd16(addresses + offset));
    wr8(unpack_source_bank, rd8(banks + offset));
    SystemUnpackDataEntry();
    return offset;
}

/*
 * @routine C2:2703 WorldPlaceLeader
 * WHAT IT DOES: Puts the leader at the place where the party arrives.
 * HOW: The place is given in tiles of 8 pixels, and is kept in pixels.
 * WAITS: no.
 * Entry: the place at $0102 and $0103. Exit: nothing.
 */
void WorldPlaceLeader(void)
{
    wr16(world_walker_places, (u16)((rd16(party_tile_x) & 0xFF) << 3));
    wr16(world_walker_places + 2, (u16)((rd16(party_tile_y) & 0xFF) << 3));
}

/*
 * @routine C2:2720 WorldPlacePicture
 * WHAT IT DOES: Puts the picture's top left corner so that the leader is in the middle.
 * HOW: 16 small tiles to the left and 14 up, round the map's edge if needed, for layers 1 and 2.
 * WAITS: no.
 * Entry: the place at $0102 and $0103. Exit: nothing.
 */
void WorldPlacePicture(void)
{
    u16 place;

    place = (u16)((rd16(party_tile_x) & 0xFF) - 0x10);
    if (place & 0x8000) {
        place += 0xC0;
    }
    wr16(world_layer_columns, place);
    wr16(world_layer2_column, place);
    place = (u16)((rd16(party_tile_y) & 0xFF) - 0x0E);
    if (place & 0x8000) {
        place += 0x80;
    }
    wr16(world_layer_rows, place);
    wr16(world_layer2_row, place);
}

/*
 * @routine C2:274D WorldFindRecord
 * WHAT IT DOES: Finds the record that says what a world is made of.
 * HOW: The worlds are the maps from $01F0 on; a table holds the address of each one's record.
 * WAITS: no.
 * Entry: the map at $0100. Exit: the record's address at $ED.
 */
void WorldFindRecord(void)
{
    u16 world = (u16)(((rd16(place_number) & 0x1FF) - FIRST_WORLD) * 2);

    wr16(world_record, rd16(world_records + world));
    wr8(world_record + 2, RECORD_BANK);
}

/*
 * @routine C2:2768 WorldUnpackSpriteTiles
 * WHAT IT DOES: Unpacks the four blocks of sprite tiles of a world.
 * HOW: One after the other, 4 KB apart; one the world does not have leaves its room as it was.
 * WAITS: no.
 * Entry: the record at $ED. Exit: nothing.
 */
void WorldUnpackSpriteTiles(void)
{
    wr8(world_object_x_fraction, rd8(world_record + 2));
    wr8(unpack_target_bank, UNPACK_BANK);
    wr16(world_object_tiles, (u16)(rd16(world_record) + RECORD_SPRITE_TILES));
    wr16(unpack_target, UNPACK_AT);
    wr16(world_look_x, 0);
    do {
        u16 block = rd16(world_look_x);

        (void)unpack_field(world_object_tiles, block, world_packed_sprite_tiles, world_packed_sprites_banks,
            0);
        wr16(unpack_target, (u16)(rd16(unpack_target) + 0x1000));
        inc16(world_look_x);
    } while (rd16(world_look_x) != 4);
}

/*
 * @routine C2:27BC WorldUnpackKeptSpriteTiles
 * WHAT IT DOES: Unpacks the second block of the sprite tiles' table to work RAM, for every
 * world the same.
 * HOW: It stays at $C800 in the work RAM's bank and is not sent to video memory here.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldUnpackKeptSpriteTiles(void)
{
    unpack_to(0xC800, WORK_BANK);
    wr16(unpack_source, rd16(world_packed_sprite_tiles + 3));
    wr8(unpack_source_bank, rd8(world_packed_sprite_tiles + 5));
    SystemUnpackDataEntry();
}

/*
 * @routine C2:27DE WorldUnpackLayerTiles
 * WHAT IT DOES: Unpacks the seven blocks of tiles for a world's layers.
 * HOW: One after the other, 4 KB apart; one the world does not have leaves its room as it was.
 * WAITS: no.
 * Entry: the record at $ED. Exit: x, the offset in the table of the last block unpacked, or
 * where they go if there was none; carry set.
 */
struct r_x16_c WorldUnpackLayerTiles(void)
{
    u16 offset = UNPACK_AT;

    unpack_to(UNPACK_AT, UNPACK_BANK);
    wr8(world_look_x, 0);
    wr8(world_object_script_bank, 0);
    do {
        u16 block = rd16(world_look_x);

        offset = unpack_field(world_record, RECORD_LAYER_TILES + block, world_packed_tiles,
            world_packed_tiles_banks, offset);
        wr16(unpack_target, (u16)(rd16(unpack_target) + 0x1000));
        inc16(world_look_x);
    } while (rd16(world_look_x) != 7);
    return (struct r_x16_c){ offset, true };
}

/*
 * @routine C2:2826 WorldUnpackTextTiles
 * WHAT IT DOES: Unpacks the tiles of layer 3, which shows the texts.
 * HOW: The record's byte 8 is the number.
 * WAITS: no.
 * Entry: the record at $ED. Exit: nothing.
 */
void WorldUnpackTextTiles(void)
{
    unpack_to(UNPACK_AT, UNPACK_BANK);
    (void)unpack_field(world_record, RECORD_TEXT_TILES, world_packed_tiles, world_packed_tiles_banks, 0);
}

/*
 * @routine C2:2854 WorldUnpackLayer3
 * WHAT IT DOES: Unpacks the block that goes behind layer 3's tiles in video memory.
 * HOW: The record's byte 20 is the number.
 * WAITS: no.
 * Entry: the record at $ED. Exit: nothing.
 */
void WorldUnpackLayer3(void)
{
    wr8(unpack_target_bank, UNPACK_BANK);
    wr16(unpack_target, UNPACK_AT);
    (void)unpack_field(world_record, RECORD_LAYER_3, world_packed_layer_3, world_packed_second_list_banks, 0);
}

/*
 * @routine C2:2882 WorldUnpackColours
 * WHAT IT DOES: Unpacks a world's 256 colours and puts the three party members' own among them.
 * HOW: The colours of all walking characters are the first block of the table; the members'
 * go to lines 12, 13 and 14, the last one by going on into the copying routine.
 * WAITS: no.
 * Entry: the record at $ED. Exit: nothing.
 */
void WorldUnpackColours(void)
{
    u16 member;

    unpack_to(COLOURS_AT, UNPACK_BANK);
    (void)unpack_field(world_record, RECORD_COLOURS, world_packed_colours, world_packed_colours_banks, 0);
    wr16(unpack_source, rd16(world_packed_colours));
    wr16(unpack_target, CHARACTER_COLOURS_AT);
    wr8(unpack_source_bank, rd8(world_packed_colours_banks));
    wr8(unpack_target_bank, UNPACK_BANK);
    SystemUnpackDataEntry();
    member = rd16(party_members);
    WorldCopyCharacterColours(LO(member), COLOURS_AT + 0x180);
    member = rd16(party_members + 1);
    WorldCopyCharacterColours(LO(member), COLOURS_AT + 0x1A0);
    member = rd16(party_members + 2);
    WorldCopyCharacterColours(LO(member), COLOURS_AT + 0x1C0);
}

/*
 * @routine C2:28ED WorldCopyCharacterColours
 * WHAT IT DOES: Copies one walking character's colours to a line of the world's.
 * HOW: 8 colours of the 16 that there is room for with each character.
 * WAITS: no.
 * Entry: a, the character; y, where they go in bank 7F. Exit: nothing.
 */
void WorldCopyCharacterColours(u8 a, u16 y)
{
    move_up(AT(UNPACK_BANK, y), AT(UNPACK_BANK, CHARACTER_COLOURS_AT + a * 32), 16);
}

/*
 * @routine C2:2902 WorldUnpackKeptTiles
 * WHAT IT DOES: Unpacks a block of layer tiles that stays in work RAM.
 * HOW: The record's byte 7 is the number; the block goes to $B800 in the work RAM's bank.
 * WAITS: no.
 * Entry: the record at $ED. Exit: nothing.
 */
void WorldUnpackKeptTiles(void)
{
    unpack_to(0xB800, WORK_BANK);
    (void)unpack_field(world_record, RECORD_TILES_KEPT, world_packed_tiles, world_packed_tiles_banks, 0);
}

/*
 * @routine C2:2930 WorldUnpackKeptColours
 * WHAT IT DOES: Unpacks a second set of colours that stays in work RAM.
 * HOW: The record's byte 11 is the number; the block goes to $C000 in the work RAM's bank.
 * WAITS: no.
 * Entry: the record at $ED. Exit: nothing.
 */
void WorldUnpackKeptColours(void)
{
    unpack_to(0xC000, WORK_BANK);
    (void)unpack_field(world_record, RECORD_COLOURS_KEPT, world_packed_colours, world_packed_colours_banks,
        0);
}

/*
 * @routine C2:295E WorldUnpackBigTiles
 * WHAT IT DOES: Unpacks the tables that say which four small tiles make each big one.
 * HOW: The record's byte 16 is the number.
 * WAITS: no.
 * Entry: the record at $ED. Exit: nothing.
 */
void WorldUnpackBigTiles(void)
{
    unpack_to(0x3000, WORK_BANK);
    (void)unpack_field(world_record, RECORD_BIG_TILES, world_packed_big_tiles, world_packed_big_tiles + 2, 0);
}

/*
 * @routine C2:298C WorldUnpackMaps
 * WHAT IT DOES: Unpacks the maps of layers 1 and 2: 96 by 64 big tiles each.
 * HOW: The record's byte 17 is the number.
 * WAITS: no.
 * Entry: the record at $ED. Exit: nothing.
 */
void WorldUnpackMaps(void)
{
    unpack_to(0x4000, WORK_BANK);
    (void)unpack_field(world_record, RECORD_MAPS, world_packed_maps, world_packed_maps + 2, 0);
}

/*
 * @routine C2:29BA WorldUnpackTileKinds
 * WHAT IT DOES: Unpacks the table that says what kind of ground the big tiles are.
 * HOW: The record's byte 18 is the number; the 512 bytes lie ahead of the regions.
 * WAITS: no.
 * Entry: the record at $ED. Exit: nothing.
 */
void WorldUnpackTileKinds(void)
{
    unpack_to(0x7000, WORK_BANK);
    (void)unpack_field(world_record, RECORD_TILE_KINDS, world_packed_tile_kinds, world_packed_tile_kinds + 2,
        0);
}

/*
 * @routine C2:29E8 WorldUnpackRegions
 * WHAT IT DOES: Unpacks the map of a world's regions, which pick its songs.
 * HOW: The record's byte 19 is the number.
 * WAITS: no.
 * Entry: the record at $ED. Exit: nothing.
 */
void WorldUnpackRegions(void)
{
    unpack_to(0x7200, WORK_BANK);
    (void)unpack_field(world_record, RECORD_REGIONS, world_packed_regions, world_packed_regions + 2, 0);
}

/*
 * @routine C2:2A16 WorldUnpackScripts
 * WHAT IT DOES: Unpacks a world's scripts.
 * HOW: The record's byte 22 is the number.
 * WAITS: no.
 * Entry: the record at $ED. Exit: nothing.
 */
void WorldUnpackScripts(void)
{
    unpack_to(SCRIPTS_AT, UNPACK_BANK);
    (void)unpack_field(world_record, RECORD_SCRIPTS, world_packed_scripts, world_packed_scripts + 2, 0);
}

/* Reads how many records the list at offset `from` of the unpacked block has. */
static u16 list_length(u16 from)
{
    return rd16(world_scripts + from) & 0xFF;
}

/* Copies `count` records of `size` bytes through the port. Hands back where the next list begins. */
static u16 copy_records(u16 from, u16 count, int size)
{
    int i;

    do {
        for (i = 0; i < size; i++) {
            wr8(WMDATA, rd8(world_scripts + from));
            from++;
        }
        count--;
    } while (count != 0);
    return from;
}

/*
 * @routine C2:2A44 WorldUnpackPlaces
 * WHAT IT DOES: Unpacks a world's exits, the two lists of places that start something, and the
 * addresses of its event scripts, and puts them where the engine looks for them.
 * HOW: The record's byte 21 is the number. The block holds four lists, each with its length
 * ahead: exits of 7 bytes, two lists of 3 bytes each, and addresses. The first three
 * lengths are kept. A length of 0 would copy 65536 records.
 * WAITS: no.
 * Entry: the record at $ED. Exit: nothing.
 */
void WorldUnpackPlaces(void)
{
    u16 from, count;

    unpack_to(SCRIPTS_AT, UNPACK_BANK);
    (void)unpack_field(world_record, RECORD_PLACES, world_packed_places, world_packed_places + 2, 0);
    set_port(0x7E00);
    count = list_length(0);
    wr8(world_exit_count, LO(count));
    from = copy_records(1, count, 7);
    set_port(0x8300);
    count = list_length(from);
    wr8(world_event_count, LO(count));
    from = copy_records(from + 1, count, 3);
    set_port(0x8180);
    count = list_length(from);
    wr8(world_mark_count, LO(count));
    from = copy_records(from + 1, count, 3);
    set_port(0x8480);
    count = list_length(from);
    (void)copy_records(from + 1, count, 2);
}

/*
 * @routine C2:2B61 WorldUnpackCharacters
 * WHAT IT DOES: Unpacks the tiles of all walking characters and puts those of the three party
 * members in the order they are sent in.
 * HOW: Each member has 1 KB of tiles, and four more from a block behind everybody's.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldUnpackCharacters(void)
{
    u16 member;

    wr8(unpack_target_bank, UNPACK_BANK);
    wr16(unpack_target, UNPACK_AT);
    wr8(unpack_source_bank, rd8(world_packed_sprites_banks));
    wr16(unpack_source, rd16(world_packed_sprite_tiles));
    SystemUnpackDataEntry();
    member = rd16(party_members);
    WorldCopyCharacterTiles(LO(member), 0xB000);
    member = rd16(party_members);
    WorldCopyCharacterExtraTiles(LO(member), 0xBC00);
    member = rd16(party_members + 1);
    WorldCopyCharacterTiles(LO(member), 0xB400);
    member = rd16(party_members + 1);
    WorldCopyCharacterExtraTiles(LO(member), 0xBC40);
    member = rd16(party_members + 2);
    WorldCopyCharacterTiles(LO(member), 0xB800);
    member = rd16(party_members + 2);
    WorldCopyCharacterExtraTiles(LO(member), 0xBC80);
}

/*
 * @routine C2:2BBC WorldCopyCharacterTiles
 * WHAT IT DOES: Copies one walking character's 32 tiles.
 * HOW: 1 KB a character. An empty place in the party has the number $80; what is copied for it
 * is some other memory, and nobody shows it.
 * WAITS: no.
 * Entry: a, the character; y, where they go in bank 7F. Exit: nothing.
 */
void WorldCopyCharacterTiles(u8 a, u16 y)
{
    bool carry = (a & 0x40) != 0;       /* the last bit shifted out joins the sum */
    u16 source = add16((u16)(a << 10), UNPACK_AT, &carry);

    move_up(AT(UNPACK_BANK, y), AT(UNPACK_BANK, source), 0x400);
}

/*
 * @routine C2:2BCF WorldCopyCharacterExtraTiles
 * WHAT IT DOES: Copies one walking character's four extra tiles.
 * HOW: Two next to each other and the two below them, which lie 512 bytes on, both in the
 * block and where they go.
 * WAITS: no.
 * Entry: a, the character; y, where they go in bank 7F. Exit: nothing.
 */
void WorldCopyCharacterExtraTiles(u8 a, u16 y)
{
    u16 source = (u16)(a * 64 + 0xAC00);
    u16 target;

    wr16(world_look_x, source);
    wr16(world_look_y_or_script_wait, y);
    move_up(AT(UNPACK_BANK, y), AT(UNPACK_BANK, source), 0x40);
    source = (u16)(rd16(world_look_x) + 0x200);
    target = (u16)(rd16(world_look_y_or_script_wait) + 0x200);
    move_up(AT(UNPACK_BANK, target), AT(UNPACK_BANK, source), 0x40);
}

/*
 * @routine C2:2BFB WorldClearLineTables
 * WHAT IT DOES: Clears 2 KB of work RAM from $8621 on, behind the table that the line effects
 * begin with.
 * HOW: Through the port to work RAM, four bytes a turn.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldClearLineTables(void)
{
    int left;

    set_port(0x8621);
    for (left = 0x800; left != 0; left--) {
        wr8(WMDATA, 0);
    }
}

/* Draws the whole picture of layers 1 and 2. */
static void draw_both_layers(void)
{
    wr8(world_argument_1, 1);
    (void)WorldDrawLayer();
    wr8(world_argument_1, 2);
    (void)WorldDrawLayer();
}

/*
 * @routine C2:2C1D WorldLoad
 * WHAT IT DOES: Loads a world when the map opens: variables, graphics, maps, places and
 * scripts, draws both layers, and starts the world's first script.
 * HOW: The song that plays is taken over from the game's data. No exit and no place is
 * stood on yet.
 * WAITS: no.
 * Entry: the map at $0100; the screen off. Exit: nothing.
 */
void WorldLoad(void)
{
    wr8(world_main_state, 0);
    wr8(world_spare_state, 0);
    wr8(world_fixed_blue, 0);
    wr8(world_fixed_red, 0);
    wr8(world_fixed_green, 0);
    wr8(world_guidance, 0);
    wr8(world_guidance_before, 0);
    wr8(world_place_signs, 0);
    wr8(world_place_name, 0);
    wr8(world_place_name_again, 0);
    wr8(world_step_flag, 0);
    wr8(world_idle_frames, 0);
    wr8(world_idle_frames + 1, 0);
    wr8(world_idle_frames + 2, 0);
    wr16(world_exit_found, 0xFFFF);
    wr16(world_event_found, 0xFFFF);
    wr16(world_mark_found, 0xFFFF);
    wr8(world_song, rd8(song_playing));
    clear8(world_epoch_status, 0x04);
    WorldFindRecord();
    WorldLoadGraphics();
    WorldUnpackBigTiles();
    WorldUnpackMaps();
    WorldUnpackTileKinds();
    WorldUnpackRegions();
    WorldUnpackPlaces();
    WorldUnpackScripts();
    WorldUnpackKeptTiles();
    WorldUnpackKeptColours();
    WorldClearLineTables();
    draw_both_layers();
    (void)WorldStartScript(UNPACK_BANK, SCRIPTS_AT);
}

/*
 * @routine C2:2C93 WorldLoadAgain
 * WHAT IT DOES: Loads what another screen has overwritten, when the world map comes back.
 * HOW: Graphics and the tables that never change; the maps, places and scripts are the ones
 * that were kept. Both layers are drawn again.
 * WAITS: no.
 * Entry: the record at $ED; the screen off. Exit: nothing.
 */
void WorldLoadAgain(void)
{
    WorldPlaceNameBuildPicture();
    WorldClearLineTables();
    wr16(world_wave_list, 0xA925);
    WorldLoadGraphics();
    WorldUnpackBigTiles();
    WorldUnpackTileKinds();
    WorldUnpackKeptTiles();
    WorldUnpackKeptColours();
    draw_both_layers();
}

/*
 * @routine C2:2CC1 WorldLoadGraphics
 * WHAT IT DOES: Unpacks all tiles and colours of a world and sends them to video memory.
 * HOW: Sprites go to $0000, with the party's own over the second quarter; the layers' tiles to
 * $2000, layer 3's to $7000 and the block behind them to $7800. The four colours of the text
 * are set here. The colours go to the copy in work RAM, whose last line is then taken from the
 * ROM, and to the hardware; both copies take one byte too many. Last come the changes the
 * story has made.
 * WAITS: no.
 * Entry: the record at $ED; the screen off. Exit: nothing.
 */
void WorldLoadGraphics(void)
{
    enum { FIXED_COLOURS = 0xF620, COLOUR_COPY = 0x0920, FIXED_COLOUR_COPY = 0x0B00 };

    WorldUnpackSpriteTiles();
    WorldSendUnpacked(0x4000, UNPACK_AT, 0x0000);
    WorldUnpackCharacters();
    WorldSendUnpacked(0x1000, 0xB000, 0x1000);
    (void)WorldUnpackLayerTiles();
    WorldSendUnpacked(0x7000, UNPACK_AT, 0x2000);
    WorldUnpackTextTiles();
    WorldSendUnpacked(0x1000, UNPACK_AT, 0x7000);
    WorldUnpackLayer3();
    WorldSendUnpacked(0x1000, UNPACK_AT, 0x7800);
    WorldUnpackColours();
    wr16(world_text_colours, 0x0000);
    wr16(world_text_colours + 2, 0x14A5);
    wr16(world_text_colours + 4, 0x294A);
    wr16(world_text_colours + 6, 0x6B5A);
    move_up(AT(0x00, COLOUR_COPY), AT(UNPACK_BANK, COLOURS_AT), COLOURS_SIZE + 1);
    move_up(AT(0x00, FIXED_COLOUR_COPY), AT(RECORD_BANK, FIXED_COLOURS), 0x20 + 1);
    wr8(CGADD, 0);
    wr16(DMAP7, 0x2200);
    wr16(A1T7L, COLOURS_AT);
    wr8(A1B7, UNPACK_BANK);
    wr16(DAS7L, COLOURS_SIZE);
    wr8(MDMAEN, 0x80);
    WorldLoadStoryGraphics();
    WorldUnpackKeptSpriteTiles();
}

/*
 * @routine C2:2D70 WorldSendUnpacked
 * WHAT IT DOES: Sends a block of what was unpacked to video memory.
 * HOW: One DMA of words from bank 7F on channel 7.
 * WAITS: no.
 * Entry: a, the bytes; x, where they are in bank 7F; y, the place in video memory; the screen
 * off. Exit: nothing.
 */
void WorldSendUnpacked(u16 a, u16 x, u16 y)
{
    wr16(A1T7L, x);
    wr16(VMADDL, y);
    wr16(DAS7L, a);
    wr8(VMAIN, 0x80);
    wr16(DMAP7, 0x1801);
    wr8(A1B7, UNPACK_BANK);
    wr8(MDMAEN, 0x80);
}

/*
 * @routine C2:2D91 WorldLoadStoryGraphics
 * WHAT IT DOES: From a late point of the story on, replaces some sprite tiles and colours in
 * four of the worlds.
 * HOW: The story's counter has to be at least $D4. In three worlds the tiles go to $0C00 and
 * one line of colours is replaced; in the second world an event flag picks the line. In the
 * seventh the tiles go to $0000 and no colours change. The other worlds stay as they are.
 * WAITS: no.
 * Entry: the map at $0100; the screen off. Exit: nothing.
 */
void WorldLoadStoryGraphics(void)
{
    enum { LATE_IN_THE_STORY = 0xD4, TILES_SIZE = 0x0800 };
    enum { WORLD_1 = 0x1F0, WORLD_2 = 0x1F1, WORLD_3 = 0x1F2, WORLD_7 = 0x1F6 };
    u16 world, colours_to;

    if (rd8(story_progress) < LATE_IN_THE_STORY) {
        return;
    }
    world = rd16(place_number);
    if (world == WORLD_7) {
        (void)WorldUnpackFourthSprites();
        WorldSendUnpacked(TILES_SIZE, UNPACK_AT, 0x0000);
        (void)WorldUnpackNineteenthColours();
        return;
    }
    if (world != WORLD_1 && world != WORLD_2 && world != WORLD_3) {
        return;
    }
    (void)WorldUnpackFourthSprites();
    WorldSendUnpacked(TILES_SIZE, UNPACK_AT, 0x0C00);
    colours_to = 0x0A40;
    if (world == WORLD_2) {
        colours_to = rd8(world_event_flags + 1) & 0x80 ? 0x0A60 : 0x0A80;
    }
    WorldUnpackFourthColours(0, colours_to);
    (void)WorldUnpackNineteenthColours();
}
