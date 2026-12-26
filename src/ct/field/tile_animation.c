/*
 * The moving tiles of a map. A map has up to twelve such places in video memory. Each goes
 * through eight pictures of four tiles, and each picture has its own time to stand.
 */
#include "ct.h"

enum {
    SLOTS = 12,
    SLOT_SIZE = 5,           /* clock (2), place in video memory (2), bank of the pictures (1) */
    STEPS = 8,
    LISTS_SIZE = 0x20,       /* for each slot eight clock speeds, then eight addresses */
    NO_ANIMATION = 0x80,
    PICTURES_BANK = 0x7F
};

/* Speeds are stored with 2 bits less than the clock counts. */
static u16 step_speed(u16 at)
{
    return (u16)((rd16(moving_tile_scripts + at) & 0x00FF) << 2);
}

/* A word through the port of work RAM: the original stores 16 bits one register lower, so that only the
   high byte goes in, and turns the word round for the low byte before. */
static void send_word(u16 word)
{
    wr16(WMDATA - 1, W(LO(word), HI(word)));
    wr16(WMDATA - 1, word);
}

static void send_script_byte(u16 at)
{
    wr8(WMDATA, rd8(moving_tile_scripts + at));
}

static void clear_clock(u16 slot)
{
    wr8(tile_slot_clock + slot, 0);
    wr8(tile_slot_clock + 1 + slot, 0);
}

/* Two pictures, taken in turns four times. */
static u16 load_two_pictures(u16 at)
{
    wr8(effect_scratch_end, STEPS / 2);
    do {
        send_word(step_speed(at));
        send_word(step_speed((u16)(at + 1)));
    } while (dec8(effect_scratch_end) != 0);
    at += 2;
    wr8(effect_scratch_end, STEPS / 2);
    do {
        send_script_byte(at);
        send_script_byte((u16)(at + 1));
        send_script_byte((u16)(at + 2));
        send_script_byte((u16)(at + 3));
    } while (dec8(effect_scratch_end) != 0);
    return (u16)(at + 4);
}

/* Four pictures, gone through twice. */
static u16 load_four_pictures(u16 at)
{
    u16 i;

    wr8(effect_scratch_end, STEPS);
    do {
        i = at;
        do {
            send_word(step_speed(i));
            i++;
            dec8(effect_scratch_end);
        } while (rd8(effect_scratch_end) & 0x03);
    } while (rd8(effect_scratch_end) != 0);
    at += 4;
    wr8(effect_scratch_end, STEPS);
    do {
        i = at;
        do {
            send_script_byte(i);
            i++;
            send_script_byte(i);
            i++;
            dec8(effect_scratch_end);
        } while (rd8(effect_scratch_end) & 0x03);
    } while (rd8(effect_scratch_end) != 0);
    return (u16)(at + 8);
}

static u16 load_eight_pictures(u16 at)
{
    wr8(effect_scratch_end, STEPS);
    do {
        u16 speed = step_speed(at);

        wr8(WMDATA, LO(speed));
        wr8(WMDATA, HI(speed));
        at++;
    } while (dec8(effect_scratch_end) != 0);
    wr8(effect_scratch_end, STEPS);
    do {
        send_script_byte(at);
        send_script_byte((u16)(at + 1));
        at += 2;
    } while (dec8(effect_scratch_end) != 0);
    return at;
}

/*
 * @routine FD:DE98 FieldLoadTileAnimations
 * WHAT IT DOES: Gets the moving tiles of the map that was just entered ready.
 * HOW: The map's record names its set of tiles, and the set a script: for each of twelve slots a byte with
 * the number of pictures (2, 4 or 8) or $80 for none, the place in video memory, the speeds and the
 * addresses of the pictures. Two or four pictures are repeated so that every slot has a list of eight. The
 * lists go through the port of work RAM one behind the other. An empty slot sends nothing, so slots after
 * it would find their lists one place too low.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldLoadTileAnimations(void)
{
    u16 map, at, slot = 0;
    u8 set;

    map = rd16(place_record_offset);
    set = rd8(place_tile_set_number + map) & 0x3F;
    at = rd16(moving_tile_script_offsets + (set << 1));
    wr16(WMADDL, PTR(tile_slot_speeds));
    wr16(effect_pointer, SLOTS);
    wr8(WMADDH, BANK(tile_slot_speeds));
    do {
        u8 pictures = rd8(moving_tile_scripts + at);

        at++;
        if (pictures == NO_ANIMATION) {
            wr8(tile_slot_place + 1 + slot, NO_ANIMATION);
        } else {
            wr8(tile_slot_clock + slot, pictures);
            wr8(tile_slot_place + slot, rd8(moving_tile_scripts + at));
            at++;
            wr8(tile_slot_place + 1 + slot, rd8(moving_tile_scripts + at));
            at++;
            wr8(tile_slot_bank + slot, PICTURES_BANK);
            pictures = rd8(tile_slot_clock + slot);
            clear_clock(slot);
            if (pictures == 2) {
                at = load_two_pictures(at);
            } else if (pictures == 4) {
                at = load_four_pictures(at);
            } else {
                at = load_eight_pictures(at);
            }
        }
        slot += SLOT_SIZE;
    } while (dec8(effect_pointer) != 0);
}

/*
 * @routine FD:E022 FieldMoveTiles
 * WHAT IT DOES: Copies the present picture of the map's moving tiles into video memory.
 * HOW: Called while the picture is dark; half of the twelve slots in one frame, the other half in the next.
 * Bits 9 to 11 of a slot's clock are the step; the clock goes on by the speed of the step. Channel 7 copies
 * 128 bytes, four tiles. A slot whose place in video memory has the top bit set is not used.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldMoveTiles(void)
{
    enum { TO_VIDEO_WORDS = 0x41, FOUR_TILES = 0x80, CHANNEL_7 = 0x80 };
    u16 i, last;

    wr8(VMAIN, 0x80);
    wr8(DMAP7, TO_VIDEO_WORDS);
    wr8(BBAD7, LO(VMDATAL));
    inc8(moving_tiles_turn);
    i = rd8(moving_tiles_turn) & 0x01 ? SLOTS / 2 : 0;
    last = (u16)(i + SLOTS / 2);
    for (; i < last; i++) {
        u16 slot = SLOT_SIZE * i, lists = LISTS_SIZE * i;
        u16 place = rd16(tile_slot_place + slot);
        u16 step, clock;

        if (place & 0x8000) {
            continue;
        }
        wr16(VMADDL, place);
        step = (rd16(tile_slot_clock + slot) & 0x0E00) >> 8;
        clock = rd16(tile_slot_clock + slot);
        clock += rd16(tile_slot_speeds + lists + step);
        wr16(tile_slot_clock + slot, clock);
        wr16(A1T7L, rd16(tile_slot_pictures + lists + step));
        wr8(A1B7, rd8(tile_slot_bank + slot));
        wr16(DAS7L, 0);
        wr8(DAS7L, FOUR_TILES);
        wr8(MDMAEN, CHANNEL_7);
    }
}

/*
 * @routine FD:FFFA FieldLoadTileAnimationsEntry
 * WHAT IT DOES: The bank's entry for other banks to the routine that gets a map's moving tiles ready.
 * HOW: Goes straight on to it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldLoadTileAnimationsEntry(void)
{
    FieldLoadTileAnimations();
}

/*
 * @routine FD:FFFD FieldMoveTilesEntry
 * WHAT IT DOES: The bank's entry for other banks to the routine that copies the moving tiles into video
 * memory.
 * HOW: Goes straight on to it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldMoveTilesEntry(void)
{
    FieldMoveTiles();
}
