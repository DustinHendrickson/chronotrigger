/* A list that slides up or down by a row: the table of lines and scroll values that shows it on the way. */
#include "ct.h"

enum {
    ENTRY = 3,                  /* a table entry: how many lines, and their scroll value */
    ROW_LINES = 0x0C,
    TABLE_CHANGED = 0x80
};

/* Copies last + 1 bytes upwards. */
static void copy(u32 to, u32 from, u16 last)
{
    move_up(to, from, (u32)last + 1);
}

/*
 * @routine C2:EB1F MenuListSlideStep
 * WHAT IT DOES: Shows a sliding list at its present distance and lets a frame go by.
 * HOW: Makes the shown line table from the one kept beside it. The first entry is cut short by the lines that
 * have gone past; the entries after it are copied with the distance added to their scroll values, and the
 * last one is lengthened by what the first lost. When the first entry is used up the table is begun at
 * the next one, or at the one before when the list goes the other way; then the distance starts again at 0.
 * WAITS: one frame.
 * Entry: the distance (signed), the entry to begin with and the number of rows, in work RAM.
 * Exit: the table is made and marked as changed.
 */
void MenuListSlideStep(void)
{
    u8 rows = rd8(slide_rows);
    u16 from;
    u16 to = 0;
    u8 lines;
    bool carry;
    u8 last;

    wr8(menu_work, rows);
    wr8(menu_work + 1, 0);
    from = rd8(slide_first_entry);
    if (rd8(slide_distance + 1) & 0x80) {
        lines = (u8)~rd8(slide_distance);
        if (lines >= rd8(slide_table_kept + from)) {
            wr8(slide_distance, 0);
            wr8(slide_distance + 1, 0);
            lines = (u8)(lines - rd8(slide_table_kept));
            from = (u8)(from - ENTRY);
            wr8(slide_first_entry, (u8)from);
        }
    } else {
        lines = (u8)(rd8(slide_table_kept + from) - 1);
        lines = (u8)(lines - rd8(slide_distance));
        if (lines >= rd8(slide_table_kept + from)) {
            from = (u8)(from + ENTRY);
            wr8(slide_first_entry, (u8)from);
            lines = (u8)(rd8(slide_table_kept + from) - 1);
        }
    }
    wr8(slide_table, (u8)(lines + 1));

    for (;;) {
        u16 scroll = rd16(slide_table_kept + 1 + from);

        wr16(slide_table + 1 + to, (u16)(scroll + rd16(slide_distance)));
        from += ENTRY;
        to += ENTRY;
        if (dec16(menu_work) == 0) {
            break;
        }
        wr16(slide_table + to, rd16(slide_table_kept + from));
    }
    carry = true;
    last = rd8(slide_table_kept + (u16)(from - ENTRY));
    wr8(slide_table + (u16)(to - ENTRY), sub8(last, rd8(slide_table), &carry));
    set8(line_table_marks, TABLE_CHANGED);
    MenuTaskPause_a16x16();
}

/*
 * @routine C2:EB9B MenuListSlideStart
 * WHAT IT DOES: Gets a list ready to slide by one row, up or down as the pad was pressed.
 * HOW: Copies the entries of the rows from the table the screen uses to the kept table, leaving room for one
 * more entry in front, and the whole table aside. The table the steps make is from now on what the vertical
 * blank copies over the screen's; what follows the rows is put into it here. The two new entries, one at each
 * end, are for the rows that come in: the first shows the row past the last, the last goes on 4 lines after
 * the one before. The speed is 3 lines a frame for 4 frames, downwards when bit 2 of the pressed directions
 * is set, else upwards. The wait before a held direction counts again is cut from 5 frames to 4.
 * WAITS: no.
 * Entry: where the screen's table lies, its length, the number of rows. Exit: all is set for the steps.
 */
void MenuListSlideStart(void)
{
    enum { PAD_DOWN = 0x04, SPEED = 3, FRAMES = 4, SPACING = 4 };
    u16 from;
    u16 bytes;
    u16 to;
    u16 scroll;
    u16 rows;
    u8 first;

    wr16(line_table_source, PTR(slide_table));
    from = rd16(line_table_target);
    bytes = (u16)((rd16(slide_rows) & 0x00FF) * ENTRY);
    wr16(menu_work, bytes);
    copy(slide_table_kept + 3, AT(0x7E, from), (u16)(bytes - 1));
    from = rd16(line_table_target);
    copy(slide_table_before, AT(0x7E, from), rd16(line_table_bytes));

    from = rd16(menu_work);
    from = (u16)(from + rd16(line_table_target) - ENTRY);
    to = (u16)(rd16(menu_work) + PTR(slide_table));
    bytes = rd16(line_table_bytes);
    bytes = (u16)(bytes - rd16(menu_work));
    copy(AT(0x7E, to), AT(0x7E, from), bytes);

    bytes = rd16(menu_work);
    wr16(slide_table_kept + 1 + bytes, (u16)(rd16(slide_table_kept + 1 - ENTRY + bytes) + SPACING));
    rows = rd16(slide_rows) & 0x00FF;
    scroll = (u16)(rows * 16 + rd16(slide_table_kept + 4));
    wr16(slide_table_kept + 1, (u16)(scroll - SPACING));
    wr8(slide_table_kept, ROW_LINES);
    wr8(slide_table_kept + bytes, ROW_LINES);

    if (rd8(pressed_directions) & PAD_DOWN) {
        wr16(slide_step, SPEED);
        first = ENTRY;
    } else {
        wr16(slide_step, (u16)-SPEED);
        first = 0;
    }
    wr8(slide_first_entry, first);
    wr16(slide_frames, FRAMES);
    if (rd8(button_repeat_wait) == 5) {
        wr8(button_repeat_wait, 4);
    }
}
