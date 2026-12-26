/*
 * choice_pointer.c: the pointer beside the lines of the text window when the
 * player has to choose. It is two by two tiles at the left edge of one of the
 * four lines; the other lines get back the letters' tiles that stand there.
 * A copy of the same small routines from an older state of the game is left
 * over at the end.
 */
#include "ct.h"

enum {
    LINE_1 = 0x1C02,            /* video RAM: the first tile inside the window */
    LINE_2 = 0x1C42,
    LINE_3 = 0x1C82,
    LINE_4 = 0x1CC2,
    TILE_ROW = 0x20,
    LETTERS_1 = 0x2902,         /* the tile that belongs there, with its look */
    LETTERS_2 = 0x2942,
    LETTERS_3 = 0x2982,
    LETTERS_4 = 0x29C2,
    LETTERS_ROW = 0x10,
    POINTER = 0x28FC,
    POINTER_DONE = 0x80
};

/* Two tiles side by side. */
static void put_pair(u32 place_at, u32 data_at, u16 place, u16 tile)
{
    wr16(place_at, place);
    wr16(data_at, tile);
    wr16(data_at, (u16)(tile + 1));
}

static void put_pointer(u16 line)
{
    put_pair(VMADDL, VMDATAL, line, POINTER);
    put_pair(VMADDL, VMDATAL, line + TILE_ROW, POINTER + 2);
}

/*
 * @routine C0:F05E FieldShowChoicePointer
 * WHAT IT DOES: Shows the pointer at the line of the text window that is chosen now, and
 * takes it away from the others.
 * HOW: Lines 0 to 3 have the pointer. Any other number means that the choice is made: all
 * four lines get their letters back, and the number is set so that this is not done again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldShowChoicePointer(void)
{
    wr8(VMAIN, 0x80);
    switch (rd8(choice_line)) {
    case 0:
        FieldClearChoiceLine2();
        FieldClearChoiceLine3();
        FieldClearChoiceLine4();
        put_pointer(LINE_1);
        break;
    case 1:
        FieldClearChoiceLine1();
        FieldClearChoiceLine3();
        FieldClearChoiceLine4();
        put_pointer(LINE_2);
        break;
    case 2:
        FieldClearChoiceLine1();
        FieldClearChoiceLine2();
        FieldClearChoiceLine4();
        put_pointer(LINE_3);
        break;
    case 3:
        FieldClearChoiceLine1();
        FieldClearChoiceLine2();
        FieldClearChoiceLine3();
        put_pointer(LINE_4);
        break;
    default:
        FieldClearChoiceLine1();
        FieldClearChoiceLine2();
        FieldClearChoiceLine3();
        FieldClearChoiceLine4();
        wr8(choice_line, POINTER_DONE);
        break;
    }
}

/* The upper two tiles of a line's start, and the place of the lower two,
   which the routine at the end writes. */
static void clear_line(u16 line, u16 letters)
{
    put_pair(VMADDL, VMDATAL, line, letters);
    wr16(VMADDL, line + TILE_ROW);
    FieldPutLowerPair(letters + LETTERS_ROW);
}

/*
 * @routine C0:F110 FieldClearChoiceLine4
 * WHAT IT DOES: Gives the start of the window's fourth line its letters back.
 * HOW: Two tiles above two; the tile numbers follow the letters' layout.
 * WAITS: no.
 * Entry: the video RAM port counts by words. Exit: nothing.
 */
void FieldClearChoiceLine4(void)
{
    clear_line(LINE_4, LETTERS_4);
}

/*
 * @routine C0:F125 FieldPutLowerPair
 * WHAT IT DOES: Writes the lower two tiles of a line's start in the text window.
 * HOW: A tile and the one after it, to the video RAM port. The four routines that clear a
 * line all end here.
 * WAITS: no.
 * Entry: X the first tile, the port at its place. Exit: nothing.
 */
void FieldPutLowerPair(u16 tile)
{
    wr16(VMDATAL, tile);
    wr16(VMDATAL, (u16)(tile + 1));
}

/*
 * @routine C0:F12B FieldClearChoiceLine3
 * WHAT IT DOES: Gives the start of the window's third line its letters back.
 * HOW: As for the fourth line.
 * WAITS: no.
 * Entry: the video RAM port counts by words. Exit: nothing.
 */
void FieldClearChoiceLine3(void)
{
    clear_line(LINE_3, LETTERS_3);
}

/*
 * @routine C0:F142 FieldClearChoiceLine2
 * WHAT IT DOES: Gives the start of the window's second line its letters back.
 * HOW: As for the fourth line.
 * WAITS: no.
 * Entry: the video RAM port counts by words. Exit: nothing.
 */
void FieldClearChoiceLine2(void)
{
    clear_line(LINE_2, LETTERS_2);
}

/*
 * @routine C0:F159 FieldClearChoiceLine1
 * WHAT IT DOES: Gives the start of the window's first line its letters back.
 * HOW: As for the fourth line.
 * WAITS: no.
 * Entry: the video RAM port counts by words. Exit: nothing.
 */
void FieldClearChoiceLine1(void)
{
    clear_line(LINE_1, LETTERS_1);
}

/* The same in the leftover copy. It names the ports by their low byte, which
   is right only for code that has set the direct page to the ports; as the
   copy stands, it writes to work RAM. */
static void old_clear_line(u16 line, u16 letters)
{
    put_pair(stray_port_address, stray_port_data, line, letters);
    wr16(stray_port_address, line + TILE_ROW);
    FieldOldPutLowerPair(letters + LETTERS_ROW);
}

/*
 * @routine C0:F18B FieldOldClearChoiceLine4
 * WHAT IT DOES: A leftover copy of the routine that clears the fourth line. Nothing is
 * known to call it.
 * HOW: The same values; without the direct page of the ports they go to work RAM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldOldClearChoiceLine4(void)
{
    old_clear_line(LINE_4, LETTERS_4);
}

/*
 * @routine C0:F1A0 FieldOldPutLowerPair
 * WHAT IT DOES: The end of the leftover copies: a tile and the one after it. Only they
 * come here.
 * HOW: Both are written to the same place.
 * WAITS: no.
 * Entry: X the first tile. Exit: nothing.
 */
void FieldOldPutLowerPair(u16 tile)
{
    wr16(stray_port_data, tile);
    wr16(stray_port_data, (u16)(tile + 1));
}

/*
 * @routine C0:F1A6 FieldOldClearChoiceLine3
 * WHAT IT DOES: A leftover copy of the routine that clears the third line. Nothing is
 * known to call it.
 * HOW: The same values; without the direct page of the ports they go to work RAM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldOldClearChoiceLine3(void)
{
    old_clear_line(LINE_3, LETTERS_3);
}

/*
 * @routine C0:F1BD FieldOldClearChoiceLine2
 * WHAT IT DOES: A leftover copy of the routine that clears the second line. Nothing is
 * known to call it.
 * HOW: The same values; without the direct page of the ports they go to work RAM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldOldClearChoiceLine2(void)
{
    old_clear_line(LINE_2, LETTERS_2);
}

/*
 * @routine C0:F1D4 FieldOldClearChoiceLine1
 * WHAT IT DOES: A leftover copy of the routine that clears the first line. Nothing is
 * known to call it.
 * HOW: The same values; without the direct page of the ports they go to work RAM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldOldClearChoiceLine1(void)
{
    old_clear_line(LINE_1, LETTERS_1);
}
