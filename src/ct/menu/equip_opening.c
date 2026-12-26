/* How the parts of the equipment screen open and close: windows that glide in and out, with their shading. */
#include "ct.h"

enum {
    WORK_RAM = 0x7E, PROGRAM = 0xC2,
    SEND_LAYER_1 = VER(0xFBE3, 0xFCC2), SEND_LAYER_2 = VER(0xFBFF, 0xFCDE),
    SEND_WINDOWS = VER(0xFBEA, 0xFCC9), SEND_WINDOWS_2 = VER(0xFC06, 0xFCE5),
    SEND_COLUMNS = VER(0xFC45, 0xFD24),
    COLUMN_BYTES = 0x18,                /* twelve columns, a word each */
    GLIDE_STEP = 6, GLIDE_FRAMES = 24, FRAMES_A_ROW = 8,
    LINE_TABLE = 0x969A                 /* the line table of the shading, in work RAM */
};

/* Fill the rest of a run of words with the first. */
static void spread(u32 first, u16 bytes)
{
    move_up(first + 2, first, (u32)bytes - 2);
}

/* The block move that is done in each frame's blank: from where, to where, how much. */
static void set_frame_move(u16 to, u16 bytes)
{
    wr16(line_table_source, LINE_TABLE);
    wr16(line_table_target, to);
    wr16(line_table_bytes, bytes);
}

/* A column's shift, cut to what the layer can do, with the marks that say which layers it is for. */
static u16 column_word(u16 shift)
{
    return (shift & 0x01FF) | 0x6000;
}

/*
 * @routine C2:A4AF MenuEquipListIn
 * WHAT IT DOES: Lets the window with the list of things glide in.
 * HOW: The window is drawn where it cannot be seen, and its columns are shifted by four lines a frame, eight
 * times; the shading goes along.
 * WAITS: a frame after each step but the last.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipListIn(void)
{
    enum { WINDOWS_LIST = VER(0xBEA4, 0xBCC8), WAY = 0x20 };

    (void)MenuCommandsRun(WINDOWS_LIST);
    wr16(column_shifts_across, 0x60FF);
    spread(column_shifts_across, COLUMN_BYTES);
    set_frame_move(0x9300, 0x0010);
    (void)MenuQueueTransfer(SEND_LAYER_2);
    (void)MenuQueueTransfer(SEND_WINDOWS);
    wr16(menu_work_22, 0x60FF);
    wr16(glide_second_shift, 0x402F);
    wr16(menu_work_26, 4);
    wr8(slide_table + 6, 0x70);
    wr8(slide_table + 9, 0);
    wr16(slide_table + 10, 0x01E0);
    for (;;) {
        MenuEquipListStep();
        if (rd8(slide_table + 9) >= WAY) {
            return;
        }
        (void)MenuTaskPause_x16();
    }
}

/*
 * @routine C2:A518 MenuEquipListStep
 * WHAT IT DOES: One step of the list's window gliding in or out.
 * HOW: Both shifts change by the step at $26, and with them the heights of two strips in the line table of
 * the shading.
 * WAITS: no.
 * Entry: the step and the shifts at $22 to $27. Exit: nothing.
 */
void MenuEquipListStep(void)
{
    u16 shift;
    u8 lines;

    shift = rd16(menu_work_22);
    shift = (u16)(shift + rd16(menu_work_26));
    wr16(menu_work_22, shift);
    wr16(column_shifts_across, shift);
    spread(column_shifts_across, COLUMN_BYTES);
    shift = rd16(glide_second_shift);
    shift = (u16)(shift + rd16(menu_work_26));
    wr16(glide_second_shift, shift);
    wr16(column_shifts_down, shift);
    spread(column_shifts_down, 0x38);
    (void)MenuQueueTransfer(SEND_COLUMNS);
    lines = rd8(slide_table + 6);
    wr8(slide_table + 6, (u8)(lines - rd8(menu_work_26)));
    lines = rd8(slide_table + 9);
    wr8(slide_table + 9, (u8)(lines + rd8(menu_work_26)));
    wr8(line_table_marks, 0xE5);
    wr8(scroll_bar_off, 0xE5);
}

/*
 * @routine C2:A64D MenuEquipCloseList
 * WHAT IT DOES: Closes the list of things and goes back to the four places.
 * HOW: The character's values are drawn as they are now, for he may wear something else; who wears the
 * special accessories is noted again. Then the window glides out and the list is shown beside the places.
 * WAITS: one frame, and those of the glide.
 * Entry: nothing. Exit: the registers as they are left; nobody looks at them.
 */
struct r_a16_x8_y8 MenuEquipCloseList(void)
{
    enum { LINES = 0x0025, HDMA = 0xC5 };

    MenuShowMemberValues();
    MenuCountLowHitPoints();
    wr16(tile_map_place, 0x2E00);
    MenuDrawMemberWindow();
    MenuEquipMarkPlace();
    MenuTaskPause_a16x16();
    MenuEquipListOut();
    MenuEquipPreviewList();
    wr16(column_shifts_across, 0x40FF);
    spread(column_shifts_across, COLUMN_BYTES);
    wr16(line_table_source, 0x9710);
    wr16(line_table_target, 0x9300);
    wr16(line_table_bytes, LINES);
    wr8(line_table_marks, HDMA);
    return (struct r_a16_x8_y8){ W(0xFF, HDMA), LINES, LO(PTR(column_shifts_across) + COLUMN_BYTES) };
}

/*
 * @routine C2:A697 MenuEquipListOut
 * WHAT IT DOES: Lets the window with the list of things glide out.
 * HOW: The way it came in, with the step turned round, until the second strip of the shading has no lines
 * left. Then the line table gets the heights for the screen without the window.
 * WAITS: a frame after each step but the last.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipListOut(void)
{
    enum { WINDOWS_PLACES = VER(0xBEBD, 0xBCE1) };

    (void)MenuCommandsRun(WINDOWS_PLACES);
    (void)MenuQueueTransfer(SEND_LAYER_1);
    (void)MenuQueueTransfer(SEND_LAYER_2);
    set_frame_move(0x9300, 0x0010);
    wr16(menu_work_22, 0x611F);
    wr16(glide_second_shift, 0x404F);
    wr16(menu_work_26, (u16)-4);
    inc8(menu_tasks + 17);
    dec8(scroll_bar_off);
    for (;;) {
        MenuEquipListStep();
        if (rd8(slide_table + 9) == 0) {
            break;
        }
        (void)MenuTaskPause_x16();
    }
    wr8(slide_table + 6, 0x6F);
    inc8(slide_table + 9);
    wr8(slide_table + 10, 0xD0);
}

/*
 * @routine C2:A71E MenuEquipMemberUp
 * WHAT IT DOES: Lets the chosen character's window glide up to the first place while the others leave.
 * HOW: 24 frames. The lower the window stood the sooner it moves: for the eight frames of each row it has to
 * go it is moved, the rest of the time it stands still and only the others go.
 * WAITS: 24 frames.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipMemberUp(void)
{
    enum { WINDOWS_ONE = VER(0xBE26, 0xBC4A), ROWS = 3 };
    u8 frame;

    (void)MenuCommandsRun(WINDOWS_ONE);
    set_frame_move(0x9303, 0x0013);
    (void)MenuQueueTransfer(SEND_WINDOWS);
    (void)MenuQueueTransfer(SEND_WINDOWS_2);
    wr16(column_shifts_across, 0x606F);
    spread(column_shifts_across, COLUMN_BYTES);
    wr16(slide_distance, 0);
    wr8(WRMPYA, FRAMES_A_ROW);
    wr8(WRMPYB, (u8)(ROWS - rd8(member_cursor)));
    dec8(scroll_bar_off);
    wr8(menu_work_22, 0x90);
    wr8(glide_second_shift, 0x30);
    wr8(menu_work_26, 0);
    wr8(glide_frame_change, rd8(RDMPYL));
    wr8(slide_frames, 0);
    for (;;) {
        (void)MenuTaskPause_x16();
        inc8(cursor_hidden);
        (void)MenuQueueTransfer(SEND_COLUMNS);
        MenuEquipUpStep();
        wr8(line_table_marks, 0xE5);
        inc8(slide_frames);
        frame = rd8(slide_frames);
        if (frame < rd8(glide_frame_change)) {
            continue;
        }
        if (rd8(slide_distance) == 0) {
            wr8(slide_distance, GLIDE_STEP);
        }
        if (rd8(slide_frames) >= GLIDE_FRAMES) {
            return;
        }
    }
}

/* Point the work RAM port at the line table, to write it from the beginning. */
static void begin_line_table(void)
{
    wr16(WMADDL, LINE_TABLE);
    wr8(WMADDH, WORK_RAM);
}

static void add_strip(u16 shade, u8 lines)
{
    wr16(menu_work, shade);
    MenuAddStrip(lines, lines >> 7);
}

/*
 * @routine C2:A7B7 MenuEquipUpStep
 * WHAT IT DOES: One frame of the chosen window gliding up.
 * HOW: The columns of both groups are shifted, and the line table of the shading is written anew: up to four
 * strips whose heights are kept at $22, $24 and $26, and the rest of the screen.
 * WAITS: no.
 * Entry: the shift for the chosen window at $0DAB. Exit: nothing.
 */
void MenuEquipUpStep(void)
{
    enum { LAST_STRIP = 0x90, ALL_LINES = 0xD0 };
    bool carry = false;
    u8 lines, rest;
    u16 shift;

    wr16(column_shifts_across, column_word((u16)(rd16(column_shifts_across) + GLIDE_STEP)));
    spread(column_shifts_across, COLUMN_BYTES);
    shift = rd16(column_shifts_down);
    wr16(column_shifts_down, column_word((u16)(shift + rd16(slide_distance))));
    spread(column_shifts_down, COLUMN_BYTES);
    begin_line_table();

    rest = 0;
    lines = rd8(menu_work_26);
    if (lines < LAST_STRIP) {
        wr8(menu_work_26, (u8)(lines + GLIDE_STEP));
        rest = rd8(glide_second_shift);
        if (rest != 0) {
            wr8(glide_second_shift, (u8)(rest - GLIDE_STEP));
        }
    }
    if (rest == 0) {
        wr8(menu_work_22, (u8)(rd8(menu_work_22) - GLIDE_STEP));
    }

    wr16(menu_work, 0x01E0);
    lines = rd8(menu_work_22);
    MenuAddStrip(lines, lines >> 7);
    wr16(menu_work, 0x01F0);
    lines = rd8(glide_second_shift);
    if (lines != 0) {
        MenuAddStrip(lines, lines >> 7);
    }
    wr16(menu_work, 0x01D0);
    lines = rd8(menu_work_26);
    MenuAddStrip(lines, lines >> 7);
    wr16(menu_work, 0x01F0);
    lines = rd8(menu_work_22);
    lines = add8(lines, rd8(glide_second_shift), &carry);
    lines = add8(lines, rd8(menu_work_26), &carry);
    rest = (u8)(ALL_LINES - lines);
    if (!(rest & 0x80)) {
        MenuAddStrip(rest, false);
    }
    wr8(WMDATA, 0);
}

/*
 * @routine C2:A85C MenuEquipMemberDown
 * WHAT IT DOES: Lets the character's window glide back to its row while the others come again.
 * HOW: All three windows are drawn where they cannot be seen, shifted so that the chosen one still stands at
 * the first place. Then the way up is gone backwards in 24 frames.
 * WAITS: 26 frames.
 * Entry: nothing. Exit: only the high byte counts, and only for a call it is handed on to.
 */
u16 MenuEquipMemberDown(void)
{
    enum { WINDOWS_MEMBERS = VER(0xBE5B, 0xBC7F), STRIPS = VER(0xAA06, 0xA9D9), STRIP_BYTES = 0x13 };
    u16 row, a;
    u8 frame, member;

    MenuTaskPause_a16x16();
    (void)MenuCommandsRun(WINDOWS_MEMBERS);
    wr16(layer_1_map + 580, 0);
    spread(layer_1_map + 580, COLUMN_BYTES);
    wr16(layer_1_map + 644, 0);
    spread(layer_1_map + 644, COLUMN_BYTES);
    MenuDrawMembers();
    (void)MenuQueueTransfer(SEND_WINDOWS);
    MenuTaskPause_a16x16();
    wr16(column_shifts_line, 0);
    spread(column_shifts_line, 0x80);
    MenuMarkMember();
    set_frame_move(0x9300, 0x0013);
    move_up(AT(WORK_RAM, LINE_TABLE), AT(PROGRAM, STRIPS), STRIP_BYTES);
    wr16(column_shifts_across, 0x60FF);
    spread(column_shifts_across, COLUMN_BYTES);
    /* 48 lines for each row, taken from the high byte of the word */
    row = (rd16(main_choice) & 0xFF00) >> 3;
    wr16(column_shifts_down, column_word((u16)(row + (row >> 1) - 1)));
    spread(column_shifts_down, COLUMN_BYTES);
    (void)MenuQueueTransfer(SEND_COLUMNS);
    (void)MenuQueueTransfer(SEND_LAYER_1);

    wr16(slide_distance, 0);
    wr16(slide_frames, 0);
    dec16(scroll_bar_off);
    wr8(line_table_marks, 0xE5);
    wr8(menu_work_22, 0x30);
    wr8(glide_second_shift, 0x90);
    wr8(menu_work_26, 0x10);
    member = rd8(member_cursor);
    if (member == 0) {
        wr8(glide_frame_change, GLIDE_FRAMES);
    } else {
        wr8(WRMPYA, FRAMES_A_ROW);
        wr8(WRMPYB, rd8(member_cursor));
        wr8(slide_distance, GLIDE_STEP);
        wr8(glide_frame_change, rd8(RDMPYL));
    }
    for (;;) {
        (void)MenuTaskPause_x16();
        inc8(cursor_hidden);
        (void)MenuQueueTransfer(SEND_COLUMNS);
        a = MenuEquipDownStep();
        wr8(line_table_marks, 0xE5);
        inc8(slide_frames);
        frame = rd8(slide_frames);
        if (frame < rd8(glide_frame_change)) {
            continue;
        }
        wr8(slide_distance, 0);
        frame = rd8(slide_frames);
        if (frame >= GLIDE_FRAMES) {
            return W(HI(a), frame);
        }
    }
}

/*
 * @routine C2:A970 MenuEquipDownStep
 * WHAT IT DOES: One frame of the window gliding back.
 * HOW: The shifts and the strips' heights change the other way than on the way up; the line table has four
 * strips.
 * WAITS: no.
 * Entry: the shift for the chosen window at $0DAB. Exit: only the high byte counts, and only for calls it is
 * handed on to.
 */
u16 MenuEquipDownStep(void)
{
    enum { TWO_STRIPS = 0xC0 };
    u16 shift;
    u8 lines;

    wr16(column_shifts_across, column_word((u16)(rd16(column_shifts_across) - GLIDE_STEP)));
    spread(column_shifts_across, COLUMN_BYTES);
    shift = rd16(column_shifts_down);
    wr16(column_shifts_down, column_word((u16)(shift - rd16(slide_distance))));
    spread(column_shifts_down, COLUMN_BYTES);
    begin_line_table();
    wr8(menu_work_22, (u8)(rd8(menu_work_22) + GLIDE_STEP));
    lines = rd8(menu_work_26);
    if (lines != 0) {
        wr8(menu_work_26, (u8)(lines - GLIDE_STEP));
    } else {
        wr8(glide_second_shift, (u8)(rd8(glide_second_shift) - GLIDE_STEP));
    }
    add_strip(0x01FF, 0x10);
    wr16(menu_work, 0x01E0);
    lines = rd8(menu_work_22);
    MenuAddStrip(lines, lines >> 7);
    wr16(menu_work, 0x01D0);
    lines = (u8)(TWO_STRIPS - rd8(menu_work_22));
    MenuAddStrip(lines, lines >> 7);
    add_strip(0x01F0, 0x10);
    wr8(WMDATA, 0);
    return W(HI(LINE_TABLE), 0);
}

/*
 * @routine C2:AA19 MenuAddStrip
 * WHAT IT DOES: Adds a strip of any height to the line table of the shading.
 * HOW: A part of a line table can have 127 lines; a higher strip is written as two.
 * WAITS: no.
 * Entry: the lines, and whether they are 128 or more; the shade at $00. Exit: nothing.
 */
void MenuAddStrip(u8 lines, bool high)
{
    enum { MOST_LINES = 0x7F };

    if (high) {
        MenuAddStripPart((u8)(lines + 1) & MOST_LINES);
        lines = MOST_LINES;
    }
    MenuAddStripPart(lines);
}

/*
 * @routine C2:AA23 MenuAddStripPart
 * WHAT IT DOES: Writes one part of the line table: how many lines, and the word for them.
 * HOW: Through the work RAM port, which goes on by itself.
 * WAITS: no.
 * Entry: the lines; the shade at $00. Exit: nothing.
 */
void MenuAddStripPart(u8 lines)
{
    wr8(WMDATA, lines);
    wr8(WMDATA, rd8(menu_work));
    wr8(WMDATA, rd8(menu_work + 1));
}
