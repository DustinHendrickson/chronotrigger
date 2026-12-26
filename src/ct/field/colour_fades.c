/*
 * Fades of a run of colours: toward black or toward white, to a level that is then kept, or up and down
 * without end. They belong to the slots of moving colours. The slot's byte 3 is how far the level moves
 * each time, 6 says which of red, green and blue take part, 7 is the level and 8 where it ends (for the
 * endless ones, how strong they are). The level goes into the first factor of the multiplier, where the
 * routines for the colours find it.
 */
#include "ct.h"

/* How far the level went. */
enum passed { ON_THE_WAY, PAST_TOP, PAST_BOTTOM };

/* The number of the slot's first colour as an offset in a palette. */
static u16 first_colour(u16 a, u16 slot)
{
    u16 first = (u16)((a & 0xFF00) | rd8(palette_slot_first + slot));

    return (u16)(first << 1);
}

/* The level is where it should end: the slot is free again. */
static u8 end_fade(u16 slot)
{
    wr8(palette_slot_kind + slot, 0);
    return rd8(palette_slot_end_level + slot);
}

/* Moves the level toward its end. When it passes the end, it stops there. Going past 255 or 0 is told to
   the caller, with the level as it came out. */
static enum passed move_level(u16 slot, u8 *level)
{
    u8 now, step;

    now = rd8(palette_slot_frames + slot);
    if (now & 0x80) {
        *level = now;
        return ON_THE_WAY;
    }
    now = rd8(palette_slot_level + slot);
    if (now < rd8(palette_slot_end_level + slot)) {
        step = rd8(palette_slot_step + slot);
        *level = (u8)(now + step);
        if (*level < step) {
            return PAST_TOP;
        }
        if (*level >= rd8(palette_slot_end_level + slot)) {
            *level = end_fade(slot);
        }
    } else {
        step = rd8(palette_slot_step + slot);
        *level = (u8)(now - step);
        if (now < step) {
            return PAST_BOTTOM;
        }
        if (*level < rd8(palette_slot_end_level + slot)) {
            *level = end_fade(slot);
        }
    }
    return ON_THE_WAY;
}

/* The level of an endless fade: it runs round through 256 numbers and counts up and down again, times the
   strength. */
static u8 wave_level(u16 slot)
{
    u8 level = rd8(palette_slot_level + slot);

    level = (u8)(level + rd8(palette_slot_step + slot));
    wr8(palette_slot_level + slot, level);
    if (level & 0x80) {
        level = (u8)-level;
    }
    wr8(WRMPYA, (u8)(level << 1));
    wr8(WRMPYB, rd8(palette_slot_end_level + slot));
    return rd8(RDMPYH);
}

static void keep_level(u16 slot, u8 level)
{
    wr8(palette_slot_level + slot, level);
    wr8(WRMPYA, rd8(palette_slot_level + slot));
}

/* The colours as they are in the plain palette. */
static void show_plain_colours(u16 a, u16 slot)
{
    u16 at, left;

    wr8(palette_slot_kind + slot, 0);
    at = first_colour(a, slot);
    left = rd8(palette_slot_count + slot);
    do {
        wr16(shown_palettes + at, rd16(screen_palettes + at));
        at += 2;
    } while (--left != 0);
}

/*
 * @routine FD:E57C FieldDarkWave
 * WHAT IT DOES: Lets a run of colours grow darker and lighter again without end.
 * HOW: The level runs up and down, is weakened by the slot's strength and turned round, so that the colours
 * are full at one end.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), and the slot.
 * Exit: nothing.
 */
void FieldDarkWave(u16 a, u16 slot)
{
    u8 level = (u8)-wave_level(slot);

    wr8(WRMPYA, level);
    FieldDarkenColours(W(HI(a), level), slot, slot);
}

/*
 * @routine FD:E5A4 FieldDarkToLevel
 * WHAT IT DOES: Fades a run of colours toward black, or back from it, until a level is reached.
 * HOW: 255 is nearly the full colour, 0 is black. Past 255 the plain colours are shown and the slot is
 * free; at the end level, or past 0, the slot is free too. With the top bit set in the frames of a step,
 * that number itself is the level.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), and the slot.
 * Exit: nothing.
 */
void FieldDarkToLevel(u16 a, u16 slot)
{
    u8 level;
    enum passed passed = move_level(slot, &level);

    if (passed == PAST_TOP) {
        FieldEndDarkFade(W(HI(a), level), slot, slot);
        return;
    }
    if (passed == PAST_BOTTOM) {
        level = end_fade(slot);
    }
    keep_level(slot, level);
    FieldDarkenColours(W(HI(a), level), slot, slot);
}

/*
 * @routine FD:E5E1 FieldDarkenColours
 * WHAT IT DOES: Shows a run of colours darkened to the level in the multiplier.
 * HOW: The slot says which parts take part: 0 all, 1 green and blue, 2 red and blue, 3 blue, 4 red and
 * green, 5 green, anything else red. A routine for each.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), the slot, and
 * the slot once more as the original keeps it. Exit: nothing.
 */
void FieldDarkenColours(u16 a, u16 slot, u16 s1)
{
    u16 first = first_colour(a, slot);

    (void)s1;
    switch (rd8(palette_slot_parts + slot)) {
    case 0:
        FieldDarkenAll(0, first, slot);
        break;
    case 1:
        FieldDarkenGreenBlue(0, first, slot);
        break;
    case 2:
        FieldDarkenRedBlue(0, first, slot);
        break;
    case 3:
        FieldDarkenBlue(0, first, slot);
        break;
    case 4:
        FieldDarkenRedGreen(0, first, slot);
        break;
    case 5:
        FieldDarkenGreen(0, first, slot);
        break;
    default:
        FieldDarkenRed(0, first, slot);
        break;
    }
}

/*
 * @routine FD:E624 FieldEndDarkFade
 * WHAT IT DOES: Ends a fade that has come back from black: the colours are shown as they are.
 * HOW: Frees the slot and copies the run from the plain palette to the shown one. A number of colours of 0
 * would mean 65536.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), the slot, and
 * the slot once more as the original keeps it. Exit: nothing.
 */
void FieldEndDarkFade(u16 a, u16 slot, u16 s1)
{
    (void)s1;
    show_plain_colours(a, slot);
}

/*
 * @routine FD:E807 FieldLightWave
 * WHAT IT DOES: Lets a run of colours grow lighter and darker again without end.
 * HOW: The level runs up and down and is weakened by the slot's strength.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), and the slot.
 * Exit: nothing.
 */
void FieldLightWave(u16 a, u16 slot)
{
    u8 level = wave_level(slot);

    wr8(WRMPYA, level);
    FieldLightenColours(W(HI(a), level), slot, slot);
}

/*
 * @routine FD:E82C FieldLightToLevel
 * WHAT IT DOES: Fades a run of colours toward white, or back from it, until a level is reached.
 * HOW: 0 is the plain colour, 255 nearly white. Past 0 the plain colours are shown and the slot is free; at
 * the end level, or past 255, the slot is free too. With the top bit set in the frames of a step, that
 * number itself is the level.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), and the slot.
 * Exit: nothing.
 */
void FieldLightToLevel(u16 a, u16 slot)
{
    u8 level;
    enum passed passed = move_level(slot, &level);

    if (passed == PAST_BOTTOM) {
        FieldEndLightFade(W(HI(a), level), slot, slot);
        return;
    }
    if (passed == PAST_TOP) {
        level = end_fade(slot);
    }
    keep_level(slot, level);
    FieldLightenColours(W(HI(a), level), slot, slot);
}

/*
 * @routine FD:E869 FieldLightenColours
 * WHAT IT DOES: Shows a run of colours lightened to the level in the multiplier.
 * HOW: The slot says which parts take part: 0 all, 1 red, 2 green, 3 red and green, 4 blue, 5 red and blue,
 * anything else green and blue. A routine for each. The numbers mean other parts than they do for
 * darkening.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), the slot, and
 * the slot once more as the original keeps it. Exit: nothing.
 */
void FieldLightenColours(u16 a, u16 slot, u16 s1)
{
    u16 first = first_colour(a, slot);

    (void)s1;
    switch (rd8(palette_slot_parts + slot)) {
    case 0:
        FieldLightenAll(0, first, slot);
        break;
    case 1:
        FieldLightenRed(0, first, slot);
        break;
    case 2:
        FieldLightenGreen(0, first, slot);
        break;
    case 3:
        FieldLightenRedGreen(0, first, slot);
        break;
    case 4:
        FieldLightenBlue(0, first, slot);
        break;
    case 5:
        FieldLightenRedBlue(0, first, slot);
        break;
    default:
        FieldLightenGreenBlue(0, first, slot);
        break;
    }
}

/*
 * @routine FD:E8AC FieldEndLightFade
 * WHAT IT DOES: Ends a fade that has come back from white: the colours are shown as they are.
 * HOW: The same as at the end of a fade from black.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), the slot, and
 * the slot once more as the original keeps it. Exit: nothing.
 */
void FieldEndLightFade(u16 a, u16 slot, u16 s1)
{
    (void)s1;
    show_plain_colours(a, slot);
}
