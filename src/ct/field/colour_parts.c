/*
 * The sums behind the fades: they darken or lighten some of the three parts of a run of colours and write
 * the outcome to the palette that is shown. The level is in the first factor of the multiplier already. A
 * colour is 5 bits of red, 5 of green, 5 of blue, from the lowest bit up.
 */
#include "ct.h"

enum {
    RED = 0x001F,
    GREEN = 0x03E0,
    BLUE = 0x7C00,
    BLUE_BYTE = 0x7C,        /* blue in the colour's high byte */
    GREEN_BYTE = 0xF8        /* green after two shifts to the right */
};

/* The number of the slot's colours. */
static u16 colours_of(u16 a, u16 slot)
{
    return (u16)((a & 0xFF00) | rd8(palette_slot_count + slot));
}

/* One part times the level, by 256. */
static u8 darken(u8 part)
{
    wr8(WRMPYB, part);
    return rd8(RDMPYH);
}

/* What is missing to the full part, times the level, on top of it. The part is kept in a working byte
   meanwhile. */
static u8 lighten(u8 part, u8 full, u32 work)
{
    wr8(work, part);
    wr8(WRMPYB, part ^ full);
    part = rd8(work);
    return (u8)(part + rd8(RDMPYH));
}

static u8 blue_of(u16 at)
{
    return rd8(screen_palettes + 1 + at) & BLUE_BYTE;
}

static u8 red_of(u16 at)
{
    return rd8(screen_palettes + at) & RED;
}

static u8 green_of(u16 at)
{
    return (u8)((rd16(screen_palettes + at) & GREEN) >> 2);
}

/* Writes the shown colour: the parts put aside before, and more. */
static void show(u16 at, u16 parts)
{
    wr16(shown_palettes + at, parts | rd16(effect_scratch_colour));
}

static void show_with_green(u16 at, u8 green)
{
    show(at, (u16)((green & GREEN_BYTE) << 2));
}

static void show_with_plain(u16 at, u16 parts)
{
    show(at, rd16(screen_palettes + at) & parts);
}

/*
 * @routine FD:E64F FieldDarkenAll
 * WHAT IT DOES: Darkens red, green and blue of a run of colours.
 * HOW: Each part times the level, by 256. A number of colours of 0 would mean 65536, here and in the
 * routines after it.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
 * first colour, and the slot. Exit: nothing.
 */
void FieldDarkenAll(u16 a, u16 at, u16 slot)
{
    u16 left = colours_of(a, slot);

    do {
        u8 blue = darken(blue_of(at));
        u8 red = darken(red_of(at));

        wr16(effect_scratch_colour, W(blue, red) & (BLUE | RED));
        show_with_green(at, darken(green_of(at)));
        at += 2;
    } while (--left != 0);
}

/*
 * @routine FD:E6A1 FieldDarkenBlue
 * WHAT IT DOES: Darkens the blue of a run of colours.
 * HOW: Blue times the level, by 256; red and green stay.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
 * first colour, and the slot. Exit: nothing.
 */
void FieldDarkenBlue(u16 a, u16 at, u16 slot)
{
    u16 left = colours_of(a, slot);

    do {
        wr16(effect_scratch_colour, W(darken(blue_of(at)), 0) & BLUE);
        show_with_plain(at, GREEN | RED);
        at += 2;
    } while (--left != 0);
}

/*
 * @routine FD:E6D1 FieldDarkenGreen
 * WHAT IT DOES: Darkens the green of a run of colours.
 * HOW: Green times the level, by 256; red and blue stay.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
 * first colour, and the slot. Exit: nothing.
 */
void FieldDarkenGreen(u16 a, u16 at, u16 slot)
{
    u16 left = colours_of(a, slot);

    do {
        wr16(effect_scratch_colour, rd16(screen_palettes + at) & (BLUE | RED));
        show_with_green(at, darken(green_of(at)));
        at += 2;
    } while (--left != 0);
}

/*
 * @routine FD:E708 FieldDarkenRed
 * WHAT IT DOES: Darkens the red of a run of colours.
 * HOW: Red times the level, by 256; green and blue stay.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
 * first colour, and the slot. Exit: nothing.
 */
void FieldDarkenRed(u16 a, u16 at, u16 slot)
{
    u16 left = colours_of(a, slot);

    do {
        wr16(effect_scratch_colour, darken(red_of(at)) & RED);
        show_with_plain(at, BLUE | GREEN);
        at += 2;
    } while (--left != 0);
}

/*
 * @routine FD:E73A FieldDarkenRedBlue
 * WHAT IT DOES: Darkens red and blue of a run of colours.
 * HOW: Both times the level, by 256; green stays.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
 * first colour, and the slot. Exit: nothing.
 */
void FieldDarkenRedBlue(u16 a, u16 at, u16 slot)
{
    u16 left = colours_of(a, slot);

    do {
        u8 blue = darken(blue_of(at));
        u8 red = darken(red_of(at));

        wr16(effect_scratch_colour, W(blue, red) & (BLUE | RED));
        show_with_plain(at, GREEN);
        at += 2;
    } while (--left != 0);
}

/*
 * @routine FD:E779 FieldDarkenRedGreen
 * WHAT IT DOES: Darkens red and green of a run of colours.
 * HOW: Both times the level, by 256; blue stays.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
 * first colour, and the slot. Exit: nothing.
 */
void FieldDarkenRedGreen(u16 a, u16 at, u16 slot)
{
    u16 left = colours_of(a, slot);

    do {
        u8 blue = rd8(screen_palettes + 1 + at);
        u8 red = darken(red_of(at));

        wr16(effect_scratch_colour, W(blue, red) & (BLUE | RED));
        show_with_green(at, darken(green_of(at)));
        at += 2;
    } while (--left != 0);
}

/*
 * @routine FD:E7C0 FieldDarkenGreenBlue
 * WHAT IT DOES: Darkens green and blue of a run of colours.
 * HOW: Both times the level, by 256; red stays.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
 * first colour, and the slot. Exit: nothing.
 */
void FieldDarkenGreenBlue(u16 a, u16 at, u16 slot)
{
    u16 left = colours_of(a, slot);

    do {
        u8 blue = darken(blue_of(at));
        u8 red = rd8(screen_palettes + at);

        wr16(effect_scratch_colour, W(blue, red) & (BLUE | RED));
        show_with_green(at, darken(green_of(at)));
        at += 2;
    } while (--left != 0);
}

/*
 * @routine FD:E8D7 FieldLightenAll
 * WHAT IT DOES: Lightens red, green and blue of a run of colours toward white.
 * HOW: To each part comes what it lacks to its full value, times the level, by 256. A number of colours of
 * 0 would mean 65536, here and in the routines after it.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
 * first colour, and the slot. Exit: nothing.
 */
void FieldLightenAll(u16 a, u16 at, u16 slot)
{
    u16 left = colours_of(a, slot);

    do {
        u8 blue = lighten(blue_of(at), BLUE_BYTE, effect_scratch_colour + 1);
        u8 red = lighten(red_of(at), RED, effect_scratch_colour);

        wr16(effect_scratch_colour, W(blue, red) & (BLUE | RED));
        show_with_green(at, lighten(green_of(at), GREEN_BYTE, effect_scratch_word));
        at += 2;
    } while (--left != 0);
}

/*
 * @routine FD:E935 FieldLightenBlue
 * WHAT IT DOES: Lightens the blue of a run of colours.
 * HOW: To blue comes what it lacks to its full value, times the level, by 256. Only the high byte of the
 * shown colour is written: its low byte, red and part of green, stays as it was shown before.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
 * first colour, and the slot. Exit: nothing.
 */
void FieldLightenBlue(u16 a, u16 at, u16 slot)
{
    u16 left = colours_of(a, slot);

    do {
        u8 rest;

        wr8(effect_scratch_colour, lighten(blue_of(at), BLUE_BYTE, effect_scratch_colour) & BLUE_BYTE);
        rest = rd8(screen_palettes + 1 + at) & 0x03;
        wr8(shown_palettes + 1 + at, rest | rd8(effect_scratch_colour));
        at += 2;
    } while (--left != 0);
}

/*
 * @routine FD:E962 FieldLightenRed
 * WHAT IT DOES: Lightens the red of a run of colours.
 * HOW: To red comes what it lacks to its full value, times the level, by 256. Only the low byte of the
 * shown colour is written.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
 * first colour, and the slot. Exit: nothing.
 */
void FieldLightenRed(u16 a, u16 at, u16 slot)
{
    u16 left = colours_of(a, slot);

    do {
        u8 rest;

        wr8(effect_scratch_colour, lighten(red_of(at), RED, effect_scratch_colour) & RED);
        rest = rd8(screen_palettes + at) & 0xE0;
        wr8(shown_palettes + at, rest | rd8(effect_scratch_colour));
        at += 2;
    } while (--left != 0);
}

/*
 * @routine FD:E98F FieldLightenGreen
 * WHAT IT DOES: Lightens the green of a run of colours.
 * HOW: To green comes what it lacks to its full value, times the level, by 256; red and blue stay.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
 * first colour, and the slot. Exit: nothing.
 */
void FieldLightenGreen(u16 a, u16 at, u16 slot)
{
    u16 left = colours_of(a, slot);

    do {
        u8 green = lighten(green_of(at), GREEN_BYTE, effect_scratch_colour) & GREEN_BYTE;

        wr16(effect_scratch_colour, (u16)(green << 2));
        show_with_plain(at, BLUE | RED);
        at += 2;
    } while (--left != 0);
}

/*
 * @routine FD:E9CA FieldLightenRedBlue
 * WHAT IT DOES: Lightens red and blue of a run of colours.
 * HOW: To each comes what it lacks to its full value, times the level, by 256; green stays.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
 * first colour, and the slot. Exit: nothing.
 */
void FieldLightenRedBlue(u16 a, u16 at, u16 slot)
{
    u16 left = colours_of(a, slot);

    do {
        u8 blue = lighten(blue_of(at), BLUE_BYTE, effect_scratch_colour);
        u8 red = lighten(red_of(at), RED, effect_scratch_colour);

        wr16(effect_scratch_colour, W(blue, red) & (BLUE | RED));
        show_with_plain(at, GREEN);
        at += 2;
    } while (--left != 0);
}

/*
 * @routine FD:EA11 FieldLightenGreenBlue
 * WHAT IT DOES: Lightens green and blue of a run of colours. Red is lost.
 * HOW: To each comes what it lacks to its full value, times the level, by 256. The original never puts red
 * back in, so the colours show without any; blue and red together have it right.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
 * first colour, and the slot. Exit: nothing.
 */
void FieldLightenGreenBlue(u16 a, u16 at, u16 slot)
{
    u16 left = colours_of(a, slot);

    do {
        u8 blue = lighten(blue_of(at), BLUE_BYTE, effect_scratch_colour);

        wr16(effect_scratch_colour, W(blue, 0) & BLUE);
        show_with_green(at, lighten(green_of(at), GREEN_BYTE, effect_scratch_word));
        at += 2;
    } while (--left != 0);
}

/*
 * @routine FD:EA5C FieldLightenRedGreen
 * WHAT IT DOES: Lightens red and green of a run of colours. Blue is lost.
 * HOW: To each comes what it lacks to its full value, times the level, by 256. The original never puts blue
 * back in, so the colours show without any.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
 * first colour, and the slot. Exit: nothing.
 */
void FieldLightenRedGreen(u16 a, u16 at, u16 slot)
{
    u16 left = colours_of(a, slot);

    do {
        u8 red = lighten(red_of(at), RED, effect_scratch_colour);

        wr16(effect_scratch_colour, red & RED);
        show_with_green(at, lighten(green_of(at), GREEN_BYTE, effect_scratch_word));
        at += 2;
    } while (--left != 0);
}
