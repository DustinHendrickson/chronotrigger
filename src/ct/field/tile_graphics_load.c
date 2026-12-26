/* Fetching the pictures of the background: the tiles a place is made of, those of layer 3, the letters and
   frames of the dialogue window, and a few small sprites. Packed pictures are unpacked in work RAM and sent
   on by channel 7. */
#include "ct.h"

enum {
    NO_GRAPHICS = 0xFF,
    WORDS_TO_VRAM = 0x01        /* transfer mode: two registers in turn */
};

/* Unpacks a set of tiles to work RAM. The table has a 3-byte pointer for each set; `entry` is three times
   the number. */
static void unpack_tiles(u16 entry, u16 to, u8 bank)
{
    wr16(unpack_source, rd16(packed_sheet_addresses + entry));
    wr16(unpack_target, to);
    wr8(unpack_source_bank, rd8(packed_sheet_banks + entry));
    wr8(unpack_target_bank, bank);
    SystemUnpackDataEntry();
}

/* Three times a set's number, which is left in scratch memory on the way. */
static u16 tiles_entry(u8 number)
{
    u16 entry;

    wr16(field_scratch_word, number);
    entry = (u16)(number + rd16(field_scratch_word));
    return (u16)(entry + rd16(field_scratch_word));
}

/* Notes where a transfer reads from and where in video memory it goes, and how long it is. */
static void transfer(u32 from, u16 to, u16 length)
{
    wr16(video_copy_from, PTR(from));
    wr16(video_copy_place, to);
    wr16(video_copy_size, length);
    wr8(video_copy_mode, WORDS_TO_VRAM);
    wr8(video_copy_bank, BANK(from));
    FieldCopyToVideo();
}

/*
 * @routine C0:6D2F MapLoadTiles
 * WHAT IT DOES: Loads one of the six sets of tiles a place is made of into video memory.
 * HOW: The number is at a pointer that goes along the place's list; $FF is an empty entry. The set is
 * unpacked to work RAM and sent where the caller has said.
 * WAITS: no.
 * Entry: the pointer into the list, and the transfer's target, source and length. Exit: nothing.
 */
void MapLoadTiles(void)
{
    u8 number = rd8(rd24(field_list_pointer));

    if (number == NO_GRAPHICS) {
        return;
    }
    unpack_tiles(tiles_entry(number), 0x3000, 0x7E);
    FieldCopyToVideo();
}

/*
 * @routine C0:6D65 MapLoadMovingTiles
 * WHAT IT DOES: Unpacks the last two sets of a place's list. They stay in work RAM, from where the tiles
 * that move are fetched picture by picture.
 * HOW: Each number is read through the pointer, which goes on by one; $FF is an empty entry.
 * WAITS: no.
 * Entry: the pointer into the place's list, at its seventh entry. Exit: nothing.
 */
void MapLoadMovingTiles(void)
{
    u8 number = rd8(rd24(field_list_pointer));

    if (number != NO_GRAPHICS) {
        unpack_tiles(tiles_entry(number), 0x6000, 0x7F);
    }
    inc16(field_list_pointer);
    number = rd8(rd24(field_list_pointer));
    if (number != NO_GRAPHICS) {
        unpack_tiles(tiles_entry(number), 0x7000, 0x7F);
    }
}

/*
 * @routine C0:6DCF MapLoadLayer3Tiles
 * WHAT IT DOES: Loads the tiles of layer 3 of the place the player comes to into video memory.
 * HOW: The place's record gives the number of the set; it is unpacked and sent. With $FF there is none, and
 * a switch notes that the place has no layer 3.
 * WAITS: no.
 * Entry: the place's record is chosen. Exit: nothing.
 */
void MapLoadLayer3Tiles(void)
{
    u8 number = rd8(place_layer_3_set_number + rd16(place_record_offset));
    u16 entry;

    if (number == NO_GRAPHICS) {
        wr8(layer_3_given_up, 1);
        return;
    }
    entry = tiles_entry(number);
    wr16(field_scratch_word, entry);
    unpack_tiles(entry, PTR(layer3_tile_pictures), BANK(layer3_tile_pictures));
    wr16(video_copy_place, 0x5000);
    wr16(video_copy_from, PTR(layer3_tile_pictures));
    wr8(video_copy_bank, BANK(layer3_tile_pictures));
    wr8(video_copy_mode, WORDS_TO_VRAM);
    wr16(video_copy_size, 0x1000);
    FieldCopyToVideo();
}

/*
 * @routine C0:6E27 MapLoadOtherLayer3Tiles
 * WHAT IT DOES: Puts a fixed set of tiles in place of layer 3's.
 * HOW: Unpacks it over the copy of layer 3's tiles in work RAM and sends the first 1024 bytes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapLoadOtherLayer3Tiles(void)
{
    wr16(unpack_source, PTR(extra_layer_3_tiles));
    wr16(unpack_target, PTR(layer3_tile_pictures));
    wr8(unpack_source_bank, BANK(extra_layer_3_tiles));
    wr8(unpack_target_bank, BANK(layer3_tile_pictures));
    SystemUnpackDataEntry();
    wr16(video_copy_place, 0x5000);
    wr16(video_copy_from, PTR(layer3_tile_pictures));
    wr8(video_copy_bank, BANK(layer3_tile_pictures));
    wr8(video_copy_mode, WORDS_TO_VRAM);
    wr16(video_copy_size, 0x0400);
    FieldCopyToVideo();
}

/*
 * @routine C0:6E5C WindowLoadFrameTiles
 * WHAT IT DOES: Loads the tiles of the dialogue window's frame, in the design the player has chosen.
 * HOW: A table gives where each of the eight designs lies: 512 bytes for the window itself, and 128 after
 * them for another place in video memory.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WindowLoadFrameTiles(void)
{
    u16 design = (rd8(window_design) & 0x0007) * 2;
    u16 next;

    wr16(video_copy_from, rd16(window_frame_addresses + design));
    wr16(video_copy_place, 0x1F00);
    wr16(video_copy_size, 0x0200);
    wr8(video_copy_mode, WORDS_TO_VRAM);
    wr8(video_copy_bank, 0xFF);
    FieldCopyToVideo();
    next = rd16(video_copy_from);
    wr16(video_copy_from, (u16)(next + rd16(video_copy_size)));
    wr16(video_copy_place, 0x4FC0);
    wr16(video_copy_size, 0x0080);
    FieldCopyToVideo();
}

/* A piece of the buffer the dialogue window's letters are drawn in, to video memory. */
static void send_letters(u16 to, u16 length)
{
    wr8(video_copy_mode, WORDS_TO_VRAM);
    wr16(video_copy_from, PTR(letter_tiles_buffer));
    wr8(video_copy_bank, BANK(letter_tiles_buffer));
    wr16(video_copy_place, to);
    wr16(video_copy_size, length);
    FieldCopyToVideo();
}

/*
 * @routine C0:6EB0 WindowSendTiles
 * WHAT IT DOES: Sends 640 bytes of tiles from the drawing buffer to the part of video memory that lies
 * before the window frame's.
 * HOW: One transfer.
 * WAITS: no.
 * Entry: the buffer is drawn. Exit: nothing.
 */
void WindowSendTiles(void)
{
    send_letters(0x1D00, 0x0280);
}

/*
 * @routine C0:6ECB DialogueSendLine
 * WHAT IT DOES: Sends a drawn line of a dialogue's letters to video memory.
 * HOW: Each of the window's lines has 1024 bytes; the number of the line picks the target.
 * WAITS: no.
 * Entry: the line is drawn, its number is in work RAM. Exit: nothing.
 */
void DialogueSendLine(void)
{
    u32 line;

    wr16(video_copy_from, PTR(letter_tiles_buffer));
    line = (u32)rd8(dialogue_line) << 9;
    /* The bit that a line number above 127 would lose comes back as a carry. */
    wr16(video_copy_place, (u16)(line + 0x5800 + (line >> 16)));
    wr16(video_copy_size, 0x0400);
    wr8(video_copy_mode, WORDS_TO_VRAM);
    wr8(video_copy_bank, BANK(letter_tiles_buffer));
    FieldCopyToVideo();
}

/*
 * @routine C0:6EF1 WindowSendOtherTiles
 * WHAT IT DOES: Sends 512 bytes of tiles from the drawing buffer to the part of video memory before the one
 * above.
 * HOW: One transfer.
 * WAITS: no.
 * Entry: the buffer is drawn. Exit: nothing.
 */
void WindowSendOtherTiles(void)
{
    send_letters(0x1C00, 0x0200);
}

/*
 * @routine C0:6F0C FieldLoadSmallSprites
 * WHAT IT DOES: Loads the tiles of the two small sprites the field always needs into the first rows of the
 * sprites' video memory.
 * HOW: Four pieces of 64 bytes: the upper and the lower half of each, one row of tiles apart.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldLoadSmallSprites(void)
{
    transfer(small_sprite_1_upper, 0x0000, 0x0040);
    wr16(video_copy_from, PTR(small_sprite_1_lower));
    wr16(video_copy_place, 0x0100);
    FieldCopyToVideo();
    transfer(small_sprite_2_upper, 0x0030, 0x0040);
    wr16(video_copy_from, PTR(small_sprite_2_lower));
    wr16(video_copy_place, 0x0130);
    FieldCopyToVideo();
    FieldAfterSmallSprites();
}

/*
 * @routine C0:6F5E WindowLoadPointerTiles
 * WHAT IT DOES: Loads the last four tiles before the dialogue's letters.
 * HOW: 64 bytes in one transfer.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WindowLoadPointerTiles(void)
{
    transfer(window_pointer_tiles, 0x57E0, 0x0040);
}

/*
 * @routine C0:7154 FieldAfterSmallSprites
 * WHAT IT DOES: Nothing. It is called when the small sprites are loaded.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldAfterSmallSprites(void)
{
}
