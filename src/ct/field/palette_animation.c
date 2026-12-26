/*
 * Moving colours. Twelve slots of twelve bytes each run one effect on a run of colours: colours that turn
 * round, colours that go through a list of pictures, and fades to black or white. Two palettes lie in work
 * RAM, 256 colours each: the plain one, and behind it the one that is shown. The field, the world map and
 * the scenes all use this.
 *
 * A slot: kind in the high 4 bits with the number of steps less one in the low 4, first colour, number of
 * colours, step, clock, frames a step, then what the kind needs.
 */
#include "ct.h"

enum {
    SLOT_SIZE = 12,
    SLOTS_END = 0x90,
    MAP_SLOTS = 6,           /* the first six belong to the map */
    PALETTE_BANK = 0x7E,

    TURN_NONE = 0,
    COLOURS_IN_ORDER = 1,    /* the next picture at each step */
    TURN_LEFT = 2,
    TURN_RIGHT = 3,
    LIGHT_TO_LEVEL = 4,
    DARK_TO_LEVEL = 5,
    LIGHT_WAVE = 6,
    DARK_WAVE = 7,           /* 8 and above: pictures in the order of a list */

    KIND_IN_ORDER = 0x10,
    KIND_BY_LIST = 0x80
};

/*
 * @routine FD:E275 FieldClearPaletteSlots
 * WHAT IT DOES: Stops all moving colours.
 * HOW: Clears the kind of each of the twelve slots.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldClearPaletteSlots(void)
{
    u16 slot;

    for (slot = 0; slot != SLOTS_END; slot += SLOT_SIZE) {
        wr8(palette_slot_kind + slot, 0);
    }
}

/* Copies so many bytes of the map's script into a slot. */
static u16 take_bytes(u32 to, u16 at, u8 count)
{
    while (count-- != 0) {
        wr8(to, rd8(moving_colour_scripts + at));
        to++;
        at++;
    }
    return at;
}

/*
 * @routine FD:E292 FieldLoadPaletteAnimations
 * WHAT IT DOES: Gets the moving colours of the map that was just entered ready.
 * HOW: The map's record names a script with six entries, for the first six slots; the other six are
 * cleared. An entry of one byte below $10 leaves its slot empty. Kinds 1 and 8 bring the frames of a step,
 * the address of their colours and one byte more; kind 8 also a list of picture numbers, which stays in the
 * ROM. The original sets the port of work RAM too, though it does not use it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldLoadPaletteAnimations(void)
{
    u16 map, at, slot;
    u8 script;

    map = rd16(place_record_offset);
    script = (u8)(rd8(place_colours_number + map) << 1);
    at = rd16(moving_colour_script_offsets + script);
    wr16(WMADDL, PTR(palette_slot_kind));
    wr16(effect_pointer, 12);
    wr8(WMADDH, 0);
    for (slot = 0; slot != MAP_SLOTS * SLOT_SIZE; slot += SLOT_SIZE) {
        u8 kind = rd8(moving_colour_scripts + at) & 0xF0;

        if (kind == 0) {
            at++;
            wr8(palette_slot_kind + slot, 0);
            continue;
        }
        at = take_bytes(palette_slot_kind + slot, at, 3);
        wr8(palette_slot_step + slot, 0);
        wr8(palette_slot_clock + slot, 0);
        if (kind != KIND_IN_ORDER && kind != KIND_BY_LIST) {
            at = take_bytes(palette_slot_frames + slot, at, 1);
            continue;
        }
        at = take_bytes(palette_slot_frames + slot, at, 4);
        if (kind == KIND_BY_LIST) {
            wr16(palette_slot_list + slot, (u16)(at + PTR(moving_colour_scripts)));
            wr8(palette_slot_list_bank + slot, BANK(moving_colour_scripts));
            wr8(effect_scratch_word, rd8(palette_slot_kind + slot) & 0x0F);
            wr8(effect_scratch_word + 1, 0);
            at = (u16)(at + rd16(effect_scratch_word) + 1);
        }
    }
    for (; slot != SLOTS_END; slot += SLOT_SIZE) {
        wr8(palette_slot_kind + slot, 0);
    }
}

/* The clock of a slot has come round: the next step, back to the first after the last. */
static void next_step(u16 slot)
{
    u8 kind = rd8(palette_slot_kind + slot) & 0xF0;
    u8 steps;

    if (kind != KIND_IN_ORDER && kind != KIND_BY_LIST) {
        return;
    }
    inc8(palette_slot_step + slot);
    steps = (u8)((rd8(palette_slot_kind + slot) & 0x0F) + 1);
    if (steps == rd8(palette_slot_step + slot)) {
        wr8(palette_slot_step + slot, 0);
    }
}

/*
 * @routine FD:E39C FieldMoveColours
 * WHAT IT DOES: Moves all colours that move, once a frame.
 * HOW: Each of the twelve slots counts frames; when its clock comes round, its step goes on and the
 * routine of its kind works on the shown palette.
 * WAITS: no.
 * Entry: nothing. Exit: the accumulator's high byte 0; the second index register behind the last slot.
 */
struct r_a16_y16 FieldMoveColours(void)
{
    u16 slot;

    for (slot = 0; slot != SLOTS_END; slot += SLOT_SIZE) {
        u8 clock = inc8(palette_slot_clock + slot);

        if (clock != rd8(palette_slot_frames + slot)) {
            continue;
        }
        wr8(palette_slot_clock + slot, 0);
        next_step(slot);
        switch (rd8(palette_slot_kind + slot) >> 4) {
        case TURN_NONE:
            break;
        case COLOURS_IN_ORDER:
            FieldColoursInOrder(0, slot);
            break;
        case TURN_LEFT:
            FieldTurnColoursLeft(0, slot);
            break;
        case TURN_RIGHT:
            FieldTurnColoursRight(0, slot);
            break;
        case LIGHT_TO_LEVEL:
            FieldLightToLevel(0, slot);
            break;
        case DARK_TO_LEVEL:
            FieldDarkToLevel(0, slot);
            break;
        case LIGHT_WAVE:
            FieldLightWave(0, slot);
            break;
        case DARK_WAVE:
            FieldDarkWave(0, slot);
            break;
        default:
            FieldColoursByList(0, slot);
            break;
        }
    }
    return (struct r_a16_y16){ SLOTS_END, SLOTS_END };
}

/* Points at the slot's first colour in the shown palette. */
static void point_at_colours(u16 high, u16 slot)
{
    u16 first = (u16)(high | rd8(palette_slot_first + slot));

    wr16(effect_pointer, (u16)((first << 1) + PTR(shown_palettes)));
    wr8(effect_pointer + 2, PALETTE_BANK);
}

/* Copies one picture's colours there. The picture's number is in the multiplier already. */
static void copy_picture(u16 slot)
{
    u16 at, left;

    wr8(WRMPYB, (u8)(rd8(palette_slot_count + slot) << 1));
    at = rd16(palette_slot_parts + slot);
    at += rd16(RDMPYL);
    left = rd8(palette_slot_count + slot);
    do {
        u16 colour = rd16(place_records + at);

        wr16(rd24(effect_pointer), colour);
        inc16(effect_pointer);
        inc16(effect_pointer);
        at += 2;
    } while (--left != 0);
}

/*
 * @routine FD:E437 FieldColoursInOrder
 * WHAT IT DOES: Shows the next picture of a slot's colours, for colours that go through their pictures in
 * order.
 * HOW: The step times the size of a picture, from the address in the slot. A number of colours of 0 would
 * mean 65536.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the place of the first colour (it is 0), and the slot.
 * Exit: nothing.
 */
void FieldColoursInOrder(u16 a, u16 slot)
{
    point_at_colours(a & 0xFF00, slot);
    wr8(WRMPYA, rd8(palette_slot_step + slot));
    copy_picture(slot);
}

/*
 * @routine FD:E485 FieldColoursByList
 * WHAT IT DOES: Shows the next picture of a slot's colours, for colours whose pictures come in the order of
 * a list.
 * HOW: The step picks a number from the slot's list, and that picture is copied.
 * WAITS: no.
 * Entry: the accumulator, whose high byte is added to the place in the list (it is 0), and the slot. Exit:
 * nothing.
 */
void FieldColoursByList(u16 a, u16 slot)
{
    u16 at = (u16)((a & 0xFF00) | rd8(palette_slot_step + slot));
    u8 picture;

    at += rd16(palette_slot_list + slot);
    wr16(effect_pointer, at);
    wr8(effect_pointer + 2, rd8(palette_slot_list_bank + slot));
    picture = rd8(rd24(effect_pointer));
    point_at_colours(0, slot);
    wr8(WRMPYA, picture);
    copy_picture(slot);
}

/* The slot's number of colours, in bytes. */
static void keep_size(u16 slot)
{
    wr8(effect_scratch_size, (u8)(rd8(palette_slot_count + slot) << 1));
    wr8(effect_scratch_size + 1, 0);
}

/* The offset of the slot's first colour. The top bit of the number falls into the carry of the next sum. */
static u16 first_colour(u16 a, u16 slot, bool *c)
{
    u16 first = (u16)((a & 0xFF00) | rd8(palette_slot_first + slot));

    *c = first >> 15;
    return (u16)(first << 1);
}

/*
 * @routine FD:E4E8 FieldTurnColoursRight
 * WHAT IT DOES: Moves a run of colours one place on, the last to the front, in both palettes.
 * HOW: Goes down from the last colour. The run is one colour longer than the slot's number says: the colour
 * behind the counted ones turns too.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), and the slot.
 * Exit: nothing.
 */
void FieldTurnColoursRight(u16 a, u16 slot)
{
    u16 at;
    bool c;

    keep_size(slot);
    at = first_colour(a, slot, &c);
    wr16(effect_scratch_end, at);
    at = add16(at, rd16(effect_scratch_size), &c);
    wr16(effect_scratch_colour, rd16(screen_palettes + at));
    wr16(effect_scratch_word, rd16(shown_palettes + at));
    do {
        wr16(screen_palettes + at, rd16(screen_palettes - 2 + at));
        wr16(shown_palettes + at, rd16(shown_palettes - 2 + at));
        at -= 2;
    } while (at != rd16(effect_scratch_end));
    wr16(screen_palettes + at, rd16(effect_scratch_colour));
    wr16(shown_palettes + at, rd16(effect_scratch_word));
}

/*
 * @routine FD:E532 FieldTurnColoursLeft
 * WHAT IT DOES: Moves a run of colours one place back, the first to the end, in both palettes.
 * HOW: Goes up from the first colour. As the other way round, the run is one colour longer than the slot's
 * number says.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), and the slot.
 * Exit: nothing.
 */
void FieldTurnColoursLeft(u16 a, u16 slot)
{
    u16 at;
    bool c;

    keep_size(slot);
    at = first_colour(a, slot, &c);
    wr16(effect_scratch_end, add16(at, rd16(effect_scratch_size), &c));
    wr16(effect_scratch_colour, rd16(screen_palettes + at));
    wr16(effect_scratch_word, rd16(shown_palettes + at));
    do {
        wr16(screen_palettes + at, rd16(window_colours + at));
        wr16(shown_palettes + at, rd16(shown_palettes + 2 + at));
        at += 2;
    } while (at != rd16(effect_scratch_end));
    wr16(screen_palettes + at, rd16(effect_scratch_colour));
    wr16(shown_palettes + at, rd16(effect_scratch_word));
}

/*
 * @routine FD:FFEE FieldClearPaletteSlotsEntry
 * WHAT IT DOES: The bank's entry for other banks to the routine that stops all moving colours.
 * HOW: Goes straight on to it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldClearPaletteSlotsEntry(void)
{
    FieldClearPaletteSlots();
}

/*
 * @routine FD:FFF4 FieldLoadPaletteAnimationsEntry
 * WHAT IT DOES: The bank's entry for other banks to the routine that gets a map's moving colours ready.
 * HOW: Goes straight on to it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldLoadPaletteAnimationsEntry(void)
{
    FieldLoadPaletteAnimations();
}

/*
 * @routine FD:FFF7 FieldMoveColoursEntry
 * WHAT IT DOES: The bank's entry for other banks to the routine that moves all colours that move.
 * HOW: Goes straight on to it.
 * WAITS: no.
 * Entry: nothing. Exit: what that routine hands back.
 */
struct r_a16_y16 FieldMoveColoursEntry(void)
{
    return FieldMoveColours();
}
