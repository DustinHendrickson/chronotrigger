/* The colours of the field. The first eight palettes are the background's, the last eight the sprites'.
   Each object that is drawn needs a sprite palette of its own colours; objects with the same colours share
   one, and are linked in a list. Two copies are kept: the colours as they should be, and the ones that are
   sent, which fades and flashes change. */
#include "ct.h"

enum {
    PLACE_COLOURS = 0xD2,       /* a place's colours: seven palettes of 15 */
    COLOURS_BYTES = 0x1E,       /* 15 colours; the first of each palette is clear */
    COLOURS_COUNT = 7,
    OBJECT_COLOURS_BYTES = 0x18,
    PALETTE_BYTES = 0x20,
    SENT_COPY = 0x0200,         /* from the one copy to the other */
    NONE = 0x80,
    AFTER_COPY = 0xFFFF,        /* a, when colours have been copied: the block move counts it down */
    WINDOW_DESIGNS = 0xB212,    /* the colours of the window designs, the same place in both versions */
    WINDOW_DESIGNS_BANK = 0xFF
};

/*
 * @routine C0:7084 MapLoadColours
 * WHAT IT DOES: Fetches the background's colours of the place the player comes to.
 * HOW: The place's record gives the number of the set, and the multiplier its offset. Seven palettes of 15
 * colours go to palettes 1 to 7; the first colour of each is left alone. Only one of the two copies is
 * written.
 * WAITS: no.
 * Entry: the place's record is chosen. Exit: nothing.
 */
void MapLoadColours(void)
{
    u16 from, to;

    wr8(WRMPYA, rd8(place_colours_number + rd16(place_record_offset)));
    wr8(WRMPYB, PLACE_COLOURS);
    from = (u16)(rd16(RDMPYL) + PTR(place_colour_sets));
    to = PTR(place_colours);
    for (int palette = 0; palette < COLOURS_COUNT; palette++) {
        move_up(AT(BANK(place_colours), to), AT(BANK(place_colour_sets), from), COLOURS_BYTES);
        from = (u16)(from + COLOURS_BYTES);
        to = (u16)(to + PALETTE_BYTES);
    }
}

/*
 * @routine C0:70E9 MapLoadWindowColours
 * WHAT IT DOES: Fetches the dialogue window's colours for the window design the player has chosen, and
 * makes the copy of all colours that is sent to the screen.
 * HOW: Eight designs of 16 bytes. 15 colours are copied to palette 0, more than a design has, and three of
 * the ones past its end are then set to fixed greys. All 256 colours go to the second copy.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapLoadWindowColours(void)
{
    u16 design = (rd8(window_design) & 0x07) * 16;

    move_up(window_colours, AT(WINDOW_DESIGNS_BANK, WINDOW_DESIGNS + design), COLOURS_BYTES);
    wr16(window_dark_grey, 0x0C63);
    wr16(window_middle_grey, 0x18C6);
    wr16(window_light_grey, 0x739C);
    move_up(shown_palettes, screen_palettes, 0x0200);
}

/*
 * @routine C0:712E MapSendColours
 * WHAT IT DOES: Sends all 256 colours to the picture unit.
 * HOW: Channel 7, from the second copy.
 * WAITS: no; the transfer holds the processor until it is over.
 * Entry: the screen is off or in its vertical blank. Exit: nothing.
 */
void MapSendColours(void)
{
    wr8(CGADD, 0);
    wr8(DMAP7, 0x00);
    wr8(BBAD7, 0x22);
    wr16(A1T7L, PTR(shown_palettes));
    wr8(A1B7, BANK(shown_palettes));
    wr16(DAS7L, 0x0200);
    wr8(MDMAEN, 0x80);
}

/*
 * @routine C0:7155 ObjectPalettesFree
 * WHAT IT DOES: Marks all eight sprite palettes as used by nobody.
 * HOW: Eight bytes of $80.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectPalettesFree(void)
{
    for (int palette = 0; palette < 8; palette++) {
        wr8(sprite_palette_owners + palette, NONE);
    }
}

/*
 * @routine C0:7170 ObjectTakePalette
 * WHAT IT DOES: Gives the object at work a sprite palette with its colours.
 * HOW: By the object's type: each of the party's three has a palette of his own, others look for one.
 * Nothing is done while the switch that keeps all palettes as they are is on, nor for an object out of
 * play.
 * WAITS: no.
 * Entry: the object, in work RAM; the high byte of a is only handed through. Exit: a; only its high byte
 * means anything.
 */
u16 ObjectTakePalette(u16 a)
{
    u8 switches = rd8(field_state_switches);
    u8 type;

    if (switches & 0x80) {
        return W(HI(a), switches);
    }
    type = rd8(object_type + rd8(current_object));
    if (type & 0x80) {
        return W(HI(a), type);
    }
    type = (u8)(type * 2);
    return ObjectPaletteForType(type, W(HI(a), type));
}

/*
 * @routine C0:7199 ObjectTakePaletteFirst
 * WHAT IT DOES: Gives the party's first member his palette, sprite palette 5.
 * HOW: Leaves the rest to the common part.
 * WAITS: no.
 * Entry: the object, in work RAM. Exit: a; only its high byte means anything.
 */
u16 ObjectTakePaletteFirst(void)
{
    return ObjectTakeOwnPalette(5);
}

/* Writes an object's colours into a palette in both copies, and notes who owns the palette and which one
   the object has. */
static void fill_palette(u8 palette, u8 owner)
{
    u8 shape_bits, object;
    u16 to, from;

    wr8(sprite_palette_owners + palette, owner);
    shape_bits = (u8)(palette * 2) & 0x0E;
    object = rd8(current_object);
    wr8(object_palette + object, shape_bits);
    to = (u16)(PTR(object_colours) + shape_bits * 16);
    from = rd16(object_colours_address + object);
    move_up(AT(BANK(object_colours), to), AT(0xE4, from), OBJECT_COLOURS_BYTES);
    move_up(AT(BANK(object_colours), to + SENT_COPY), AT(0xE4, from), OBJECT_COLOURS_BYTES);
}

/* A free palette: the object has nobody to share it with. */
static void take_free_palette(u8 palette)
{
    u8 object, owner;

    wr8(field_scratch_c3, palette);
    object = rd8(current_object);
    wr8(palette_sharer_before + object, NONE);
    wr8(palette_sharer_after + object, NONE);
    owner = rd8(current_object);
    fill_palette(rd8(field_scratch_c3), owner);
}

/* If the palette's owner has the same colours as the object at work, puts the object before him in the list
   of those who share it. */
static bool join_owner(u8 palette, u8 owner)
{
    u16 colours;
    u8 object;

    wr8(field_scratch_c3, palette);
    wr8(field_scratch_count, owner);
    colours = rd16(object_colours_address + owner);
    object = rd8(current_object);
    if (colours != rd16(object_colours_address + object)) {
        return false;
    }
    wr8(palette_sharer_before + object, rd8(field_scratch_count));
    wr8(palette_sharer_after + object, NONE);
    wr8(palette_sharer_after + rd8(field_scratch_count), object);
    return true;
}

/*
 * @routine C0:719B ObjectTakeOwnPalette
 * WHAT IT DOES: Gives one of the party the palette that is meant for him.
 * HOW: If it is free, his colours are written there. If an object with the same colours has it, the two are
 * linked, but then the game goes on with that object's number where the palette's should be: it marks a
 * wrong byte and writes the colours to the palette that number happens to give. If somebody else has it,
 * nothing is done, and the routine returns with a still 16 bits wide.
 * WAITS: no.
 * Entry: x = the sprite palette; the object, in work RAM. Exit: a; only its high byte means anything.
 */
u16 ObjectTakeOwnPalette(u8 x)
{
    u8 owner = rd8(sprite_palette_owners + x);

    if (owner & 0x80) {
        take_free_palette(x);
    } else if (join_owner(x, owner)) {
        u8 object = rd8(current_object);
        fill_palette(rd8(field_scratch_count), object);
    } else {
        return rd16(object_colours_address + owner);
    }
    return AFTER_COPY;
}

/*
 * @routine C0:7212 ObjectTakePaletteSecond
 * WHAT IT DOES: Gives the party's second member his palette, sprite palette 6.
 * HOW: Leaves the rest to the common part.
 * WAITS: no.
 * Entry: the object, in work RAM. Exit: a; only its high byte means anything.
 */
u16 ObjectTakePaletteSecond(void)
{
    return ObjectTakeOwnPalette(6);
}

/*
 * @routine C0:7217 ObjectTakePaletteThird
 * WHAT IT DOES: Gives the party's third member his palette, sprite palette 7.
 * HOW: Leaves the rest to the common part.
 * WAITS: no.
 * Entry: the object, in work RAM. Exit: a; only its high byte means anything.
 */
u16 ObjectTakePaletteThird(void)
{
    return ObjectTakeOwnPalette(7);
}

/* Shares a palette with an object of the same colours, or takes the first free one, among those from
   `first` up to but without `end`. With neither, the object keeps what it had, and the high byte of a is
   that of the last colours compared, if there were any. */
static u16 find_palette(u16 a, u8 first, u8 end)
{
    u8 palette = first;

    while (palette < end) {
        u8 owner = rd8(sprite_palette_owners + palette);
        if (!(owner & 0x80)) {
            if (join_owner(palette, owner)) {
                u8 object = rd8(current_object);
                fill_palette(rd8(field_scratch_c3), object);
                return AFTER_COPY;
            }
            a = rd16(object_colours_address + owner);
            palette = rd8(field_scratch_c3);
        }
        palette++;
    }
    for (palette = first; palette < end; palette++) {
        if (rd8(sprite_palette_owners + palette) & 0x80) {
            take_free_palette(palette);
            return AFTER_COPY;
        }
    }
    return a;
}

/*
 * @routine C0:721C ObjectFindPalette
 * WHAT IT DOES: Finds a sprite palette for a character who is not in the party.
 * HOW: Looks through palettes 0 to 4: first for one with the same colours, then for a free one. If there is
 * neither, the object is shown in whatever its palette number says.
 * WAITS: no.
 * Entry: the object, in work RAM; the high byte of a is only handed through. Exit: a; only its high byte
 * means anything.
 */
u16 ObjectFindPalette(u16 a)
{
    return find_palette(a, 0, 5);
}

/*
 * @routine C0:72B4 ObjectFindEnemyPalette
 * WHAT IT DOES: Finds a sprite palette for an enemy.
 * HOW: As for other characters, but only among palettes 1 to 3.
 * WAITS: no.
 * Entry: the object, in work RAM; the high byte of a is only handed through. Exit: a; only its high byte
 * means anything.
 */
u16 ObjectFindEnemyPalette(u16 a)
{
    return find_palette(a, 1, 4);
}

/*
 * @routine C0:734C ObjectReleasePalette
 * WHAT IT DOES: Gives back the sprite palette of an object that is no longer drawn.
 * HOW: Takes the object out of the list of those who share the palette. Each has a link to the one that
 * came before it and to the one that came after; the last to come is the palette's owner. When nobody is
 * left the palette is free. Nothing is done while the switch that keeps all palettes as they are is on.
 * WAITS: no.
 * Entry: the object, in work RAM. Exit: nothing.
 */
void ObjectReleasePalette(void)
{
    u8 object, earlier, later, palette;

    if (rd8(field_state_switches) & 0x80) {
        return;
    }
    object = rd8(current_object);
    later = rd8(palette_sharer_after + object);
    if (later & 0x80) {
        earlier = rd8(palette_sharer_before + object);
        if (earlier & 0x80) {
            palette = rd8(object_palette + object) >> 1;
            wr8(sprite_palette_owners + palette, NONE);
            return;
        }
        wr8(field_scratch_word, earlier);
        palette = rd8(object_palette + object) >> 1;
        earlier = rd8(field_scratch_word);
        wr8(sprite_palette_owners + palette, earlier);
        wr8(palette_sharer_after + earlier, NONE);
        return;
    }
    wr8(field_scratch_word, later);
    earlier = rd8(palette_sharer_before + object);
    if (earlier & 0x80) {
        later = rd8(field_scratch_word);
        wr8(palette_sharer_before + later, NONE);
        return;
    }
    later = rd8(field_scratch_word);
    wr8(palette_sharer_before + later, earlier);
    wr8(palette_sharer_after + earlier, rd8(field_scratch_word));
}
