/* Event commands that change colours: another palette for an object, and the palette effects that run by
   themselves. */
#include "ct.h"

/* The colours are kept twice in bank $7E: as they are meant to be, and as an effect makes them for the
   screen. */
enum {
    BASE_COLORS = 0x2000,
    OBJECT_COLORS = 0x2100,     /* the palettes of the sprites among them */
    TO_SHOWN = 0x0200,          /* from there to the same colour in the set that is shown */
    PALETTE_BYTES = 24,         /* what an object's palette in the ROM has: 12 colours */
    PALETTE_BANK = 0xE4,
    SCRIPT_START = 0x2001       /* in bank $7F */
};

/*
 * The kinds of effect, in the top four bits of the command's second byte; the first three are whole
 * numbers. Two let the colours change places, one each step; two fade them, in two ways, and what is under
 * the kind says which of red, green and blue take part.
 */
enum {
    EFFECT_STOP = 0x00,
    EFFECT_TURN_DOWN = 0x20,
    EFFECT_TURN_UP = 0x30,
    EFFECT_FADE_A = 0x40,
    EFFECT_FADE_B = 0x50,
    EFFECT_SET_COLORS = 0x80
};

enum { EFFECT_SIZE = 12, EFFECT_LIST_SIZE = 8 * EFFECT_SIZE, NO_EFFECT = 0xFFFF };

static u8 operand(u16 command, u8 n)
{
    return rd8(script_data + (u16)(command + n));
}

static struct r_x16_y8_c result(u16 at, u16 last_y, bool more)
{
    return (struct r_x16_y8_c){ at, (u8)last_y, more };
}

/*
 * Copies the object's palette from the ROM into both sets of colours. palette is the number of the sprite
 * palette, twice. The first two colours of a palette are left alone. Hands back what the copy leaves in Y:
 * the end of the second copy.
 */
static u16 load_object_palette(u16 object, u8 palette)
{
    u16 colors = (u16)((palette << 4) + 2 + OBJECT_COLORS);
    u16 source = rd16(object_colours_address + object);

    move_up(AT(0x7E, colors), AT(PALETTE_BANK, source), PALETTE_BYTES);
    colors = (u16)(colors + TO_SHOWN);
    move_up(AT(0x7E, colors), AT(PALETTE_BANK, source), PALETTE_BYTES);
    return (u16)(colors + PALETTE_BYTES);
}

/*
 * @routine C0:3711 EventObjectPalette
 * WHAT IT DOES: Event command $33: gives the object at work one of the eight sprite palettes and loads its
 * colours there.
 * HOW: Notes the palette with the object, then copies the object's 12 colours from the ROM into both sets
 * of colours.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte as the copy leaves it, carry set.
 */
struct r_x16_y8_c EventObjectPalette(u16 y)
{
    u8 palette;
    u16 object, end;

    set8(field_state_switches, 0x80);
    palette = operand(y, 1);
    wr16(script_position_kept, (u16)(y + 2));
    palette = (u8)(palette << 1) & 0x0E;
    object = rd16(current_object);
    wr8(object_palette + object, palette);
    end = load_object_palette(object, palette);
    return result(rd16(script_position_kept), end, true);
}

/* The first colour of the object's palette, as a number from 0 to 255. */
static u8 first_color(u16 object)
{
    return (u8)((u8)(rd8(object_palette + object) << 3) + 0x80);
}

/* A fade's strength at the start and at the end: each half of the command's byte, doubled into a whole
   byte. */
static void set_effect_strengths(u16 effect)
{
    u8 value;

    wr8(field_scratch_word, (rd8(field_scratch_row) & 0xF0) >> 4);
    value = rd8(field_scratch_row) & 0xF0;
    wr8(palette_slot_level + effect, value | rd8(field_scratch_word));
    wr8(field_scratch_word, (u8)((rd8(field_scratch_row) & 0x0F) << 4));
    value = rd8(field_scratch_row) & 0x0F;
    wr8(palette_slot_end_level + effect, value | rd8(field_scratch_word));
}

/*
 * Puts colours that stand in the script itself into both sets of colours, the shown one first. first is the
 * first colour; the word at `at` is the length of the rest of the command, the word itself counted in.
 * Hands back where the script goes on.
 */
static struct r_x16_y8_c set_colors(u16 at, u16 first)
{
    u16 colors = (u16)(first * 2);
    u16 target, last, source;

    wr16(field_scratch_row, colors);
    target = (u16)(colors + BASE_COLORS + TO_SHOWN);
    last = (u16)(rd16(script_data + at) - 3);
    wr16(field_scratch_c1, last);
    source = (u16)(at + 2 + SCRIPT_START);
    wr16(field_scratch_count, source);
    move_up(AT(0x7E, target), AT(0x7F, source), (u32)last + 1);
    target = (u16)(rd16(field_scratch_row) + BASE_COLORS);
    source = rd16(field_scratch_count);
    last = rd16(field_scratch_c1);
    move_up(AT(0x7E, target), AT(0x7F, source), (u32)last + 1);
    return result((u16)(source + last + 1 - SCRIPT_START), (u16)(target + last + 1), true);
}

/*
 * @routine C0:4892 EventObjectPaletteEffect
 * WHAT IT DOES: Event command $88: starts or stops a palette effect on the colours of the object at work,
 * or sets some of them.
 * HOW: The second byte is the kind. 0 stops the effect the object has and loads its palette again. $20 and
 * $30 let colours change places; the next byte has the first colour within the palette and how many, the
 * one after it the frames from step to step, and the effect's place in the list is kept with the object.
 * $40 to $5F are fades, with one byte more, for the strength at the start and at the end. $80 to $8F set
 * colours from that number on, out of the script. Any other kind is passed over as two bytes. If all eight
 * places are taken the command is passed over, but the object is done for the frame.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte as the work leaves it; carry clear if
 * the list was full.
 */
struct r_x16_y8_c EventObjectPaletteEffect(u16 y)
{
    struct r_y16_c place;
    u16 object, at, effect;
    u8 kind, value;

    wr16(script_position_kept, y);
    kind = operand(y, 1);
    if (kind == EFFECT_STOP) {
        u16 last_y = y;

        object = rd16(current_object);
        effect = rd16(object_colour_effect + object);
        if (!(effect & 0x8000)) {
            u8 palette;

            wr16(object_colour_effect + object, NO_EFFECT);
            wr8(palette_slot_kind + effect, EFFECT_STOP);
            object = rd16(current_object);
            palette = rd8(object_palette + object);
            last_y = load_object_palette(object, palette);
        }
        return result((u16)(rd16(script_position_kept) + 2), last_y, true);
    }

    wr8(field_scratch_word, kind);
    if (kind == EFFECT_TURN_DOWN || kind == EFFECT_TURN_UP) {
        place = EventFindPaletteEffect();
        effect = place.y;
        if (place.c) {
            return result((u16)(rd16(script_position_kept) + 4), effect, false);
        }
        object = rd16(current_object);
        wr16(object_colour_effect + object, effect);
        wr8(palette_slot_kind + effect, rd8(field_scratch_word));
        object = rd16(current_object);
        wr8(field_scratch_count, first_color(object));
        at = rd16(script_position_kept);
        wr8(field_scratch_word, operand(at, 2));
        wr8(palette_slot_frames + effect, operand(at, 3));
        wr8(palette_slot_clock + effect, 0);
        wr8(palette_slot_count + effect, rd8(field_scratch_word) & 0x0F);
        value = rd8(field_scratch_word) >> 4;
        wr8(palette_slot_first + effect, (u8)(value + rd8(field_scratch_count)));
        return result((u16)(at + 4), effect, true);
    }

    kind &= 0xF0;
    if (kind == EFFECT_FADE_A || kind == EFFECT_FADE_B) {
        place = EventFindPaletteEffect();
        effect = place.y;
        if (place.c) {
            return result((u16)(rd16(script_position_kept) + 5), effect, false);
        }
        wr8(palette_slot_kind + effect, rd8(field_scratch_word) & 0xF0);
        wr8(palette_slot_parts + effect, rd8(field_scratch_word) & 0x0F);
        object = rd16(current_object);
        wr8(field_scratch_count, first_color(object));
        at = rd16(script_position_kept);
        wr8(field_scratch_word, operand(at, 2));
        wr8(field_scratch_row, operand(at, 3));
        wr8(palette_slot_frames + effect, operand(at, 4));
        wr8(palette_slot_clock + effect, 0);
        wr8(palette_slot_step + effect, 8);
        wr8(palette_slot_count + effect, rd8(field_scratch_word) & 0x0F);
        value = rd8(field_scratch_word) >> 4;
        wr8(palette_slot_first + effect, (u8)(value + rd8(field_scratch_count)));
        set_effect_strengths(effect);
        return result((u16)(at + 5), effect, true);
    }
    if (kind == EFFECT_SET_COLORS) {
        object = rd16(current_object);
        wr8(field_scratch_count, first_color(object));
        value = rd8(field_scratch_word) & 0x0F;
        value |= rd8(field_scratch_count);
        return set_colors((u16)(rd16(script_position_kept) + 2), value);
    }
    return result((u16)(y + 2), y, true);
}

/*
 * @routine C0:4A4E EventPaletteEffect
 * WHAT IT DOES: Event command $2E: starts a fade on any colours of the screen, or sets some of them.
 * HOW: The same as the kinds $40 to $5F and $80 of the command for an object's own colours, but the first
 * colour and the number of colours are bytes of the command. Any other kind is passed over as two bytes, a
 * full list as the whole command.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte as the work leaves it; carry clear if
 * the list was full.
 */
struct r_x16_y8_c EventPaletteEffect(u16 y)
{
    struct r_y16_c place;
    u16 at, effect;
    u8 kind;

    wr16(script_position_kept, y);
    kind = operand(y, 1);
    wr8(field_scratch_word, kind);
    kind &= 0xF0;
    if (kind == EFFECT_FADE_A || kind == EFFECT_FADE_B) {
        place = EventFindPaletteEffect();
        effect = place.y;
        if (place.c) {
            return result((u16)(rd16(script_position_kept) + 6), effect, false);
        }
        wr8(palette_slot_kind + effect, rd8(field_scratch_word) & 0xF0);
        wr8(palette_slot_parts + effect, rd8(field_scratch_word) & 0x0F);
        at = rd16(script_position_kept);
        wr8(palette_slot_first + effect, operand(at, 2));
        wr8(palette_slot_count + effect, operand(at, 3));
        wr8(field_scratch_row, operand(at, 4));
        wr8(palette_slot_frames + effect, operand(at, 5));
        wr8(palette_slot_clock + effect, 0);
        wr8(palette_slot_step + effect, 8);
        set_effect_strengths(effect);
        return result((u16)(at + 6), effect, true);
    }
    if (kind == EFFECT_SET_COLORS) {
        at = rd16(script_position_kept);
        return set_colors((u16)(at + 3), operand(at, 2));
    }
    return result((u16)(y + 2), y, true);
}

/*
 * @routine C0:4B2C EventFindPaletteEffect
 * WHAT IT DOES: Looks for a free place in the list of palette effects.
 * HOW: Eight places of 12 bytes; one is free when its kind is 0.
 * WAITS: no.
 * Entry: nothing. Exit: y = the place and carry clear, or carry set when all are taken.
 */
struct r_y16_c EventFindPaletteEffect(void)
{
    u16 effect = 0;

    do {
        if (rd8(palette_slot_kind + effect) == EFFECT_STOP) {
            return (struct r_y16_c){ effect, false };
        }
        effect = (u16)(effect + EFFECT_SIZE);
    } while (effect < EFFECT_LIST_SIZE);
    return (struct r_y16_c){ effect, true };
}
