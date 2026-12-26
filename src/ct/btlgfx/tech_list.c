/* The tech window of the battle menu: building its text, its headings, and finding out which of the
   three visible lines can be used. */
#include "ct.h"

enum {
    ROW = 0x40, WHITE = 0x29, GREY = 0x2D, BLANK = 0xFF, WIDE_BLANKS = 18,
    LIST_LINES = 20,
    /* what may stand in the list of techs in place of a number */
    NOT_LEARNED = 0xFB, DOUBLE_HEADING = 0xFC, TRIPLE_HEADING = 0xFD, NO_LINE = 0xFE, LIST_END = 0xFF
};

/*
 * @routine C1:0A88 BattleGfxBuildTechList
 * WHAT IT DOES: Writes lines of the active member's tech list into a buffer, ready to be shown.
 * HOW: Each member has a part of the list of tech numbers. In the US version four lines are built
 * from the one at the top on, 128 bytes each. The Japanese version has two techs a line and
 * builds the list in three calls, each with a first line, a last line and a place from tables.
 * WAITS: no.
 * Entry: the high byte of A. Exit: the high byte of A: that of the next line's place in the US
 * version, 0 in the Japanese.
 */
u16 BattleGfxBuildTechList(u16 a)
{
    u16 member = W(HI(a), rd8(active_menu_member));
    u16 at = 0;
#if JP
    u16 part;
    u8 line;
#endif
    u8 first;

    wr8(byte_product, rd8(tech_list_starts + member));
#if JP
    part = W(HI(a), rd8(tech_list_part));
    wr8(gfx_work_4, rd8(tech_part_first_rows + part));
    wr8(gfx_work_4 + 1, rd8(tech_part_end_rows + part));
    wr8(gfx_work_5 + 1, 0);
    first = rd8(tech_part_first_techs + part);
    wr8(gfx_work_5, first);
#else
    first = rd8(tech_list_tops + member);
    wr8(gfx_work_5, first);
    wr8(gfx_work_4, first);
    wr8(gfx_work_4 + 1, 2);
    wr8(gfx_work_5 + 1, 0);
    first = rd8(gfx_work_5);
#endif
    wr8(gfx_work_1, (u8)(first + rd8(byte_product)));
    wr8(gfx_work_1 + 1, 0);
#if JP
    part = W(HI(a), rd8(tech_list_part) << 1);
    wr8(gfx_work_2, rd8(tech_part_cells + part));
    wr8(gfx_work_2 + 1, rd8(tech_part_cells + 1 + part));
    do {
        BattleGfxBuildTechLine();
        inc8(gfx_work_1);
        wr16(gfx_work_2, (u16)(rd16(gfx_work_2) + 0x14));
        at = BattleGfxBuildTechLine();
        at = W(HI(at), rd8(gfx_work_4));
        wr16(gfx_work_2, BattleGfxTimes128((u16)(at + 1)));
        inc8(gfx_work_1);
        inc8(gfx_work_4);
        line = rd8(gfx_work_4);
    } while (line != rd8(gfx_work_4 + 1));
    at = 0;
#else
    wr8(gfx_work_2, 0);
    wr8(gfx_work_2 + 1, 0);
    do {
        BattleGfxBuildTechLine();
        inc8(gfx_work_1);
        wr16(gfx_work_2, (u16)(rd16(gfx_work_2) + 2 * ROW));
        BattleGfxBuildTechLine();
        at = (u16)(rd16(gfx_work_2) + 2 * ROW);
        wr16(gfx_work_2, at);
        inc8(gfx_work_1);
    } while (dec8(gfx_work_4 + 1) != 0);
#endif
    return at;
}

#if !JP
/*
 * @routine C1:0AD3 BattleGfxMarkTechLines
 * WHAT IT DOES: Notes which lines of the active member's tech list the hand can stop at.
 * HOW: A line that holds a tech's number gets a 1; headings, empty lines and techs that are not
 * learned get a 0. The Japanese version does this while it builds the list.
 * WAITS: no.
 * Entry: nothing. Exit: 0, and the carry: whether the last line was one to pass over.
 */
struct r_a16_c BattleGfxMarkTechLines(void)
{
    u16 line, tech;
    u8 number = 0;

    wr8(gfx_work_1, LIST_LINES);
    tech = rd8(tech_list_starts + rd8(active_menu_member));
    line = 0;
    do {
        number = rd8(tech_lists + tech);
        wr8(tech_line_marks + line, number < NOT_LEARNED);
        line++;
        tech++;
    } while (dec8(gfx_work_1) != 0);
    return (struct r_a16_c){ 0, number >= NOT_LEARNED };
}
#endif

/* Letters, each with the colour of a line that is built, from a list into the buffer. The place in the
   buffer wraps inside 64 KB. */
static void put_letters(u32 to, u32 letters, u16 count)
{
    u16 at = rd16(gfx_work_2);
    u16 i;

    for (i = 0; i != count; i++) {
        wr8(to + at, rd8(letters + i));
        at++;
        wr8(to + at, GREY);
        at++;
    }
}

/*
 * @routine C1:0B0B BattleGfxBuildTechLine
 * WHAT IT DOES: Builds one line of the tech list: a tech's name, a heading, or blanks.
 * HOW: The number in the list tells which: a tech's name is copied from the table of names (11
 * letters; 8 in the Japanese version) and split into letters and marks. The headings are "Double
 * Tech" and "Triple Tech". For $FE or $FF, and for a tech not learned, the line stays blank. The
 * letters go to one row of the buffer and the marks to the one above. In the Japanese version it
 * also counts up the mark that says the hand can stop here.
 * WAITS: no.
 * Entry: the place in the list, in the buffer and the line's number have places of their own.
 * Exit: 0.
 */
u16 BattleGfxBuildTechLine(void)
{
    enum { NAME = VER(11, 8) };
    u16 i;
    u8 tech;

    for (i = 0x1E; !(i & 0x8000); i -= 2) {
        wr16(text_letters + i, 0xFFFF);
    }
    tech = rd8(tech_lists + rd16(gfx_work_1));

    if (tech >= DOUBLE_HEADING) {
        if (tech == DOUBLE_HEADING || tech == TRIPLE_HEADING) {
            u16 heading = tech == DOUBLE_HEADING ? 0 : VER(WIDE_BLANKS, 16);

#if JP
            for (i = 0; i != 8; i++) {
                wr8(text_letters + i, rd8(tech_headings + heading));
                heading++;
            }
            for (i = 0; i != 8; i++) {
                wr8(text_marks + i, rd8(tech_headings + heading));
                heading++;
            }
#else
            for (i = 0; i != WIDE_BLANKS; i++) {
                wr8(text_letters + i, rd8(tech_headings + heading));
                heading++;
            }
#endif
        }
#if JP
        wr8(tech_line_marks + rd16(gfx_work_5), 0);
#else
        BattleGfxBuildTechHeading();
        return 0;
#endif
    } else {
#if JP
        inc8(tech_line_marks + rd16(gfx_work_5));
#endif
        if (tech != NOT_LEARNED) {
#if JP
            u16 name = (u16)(tech * 8 + 0x13E0);
#else
            u16 name = (u16)(tech * 4);

            wr16(gfx_work_11, tech);
            wr16(gfx_work_7, name);
            name = (u16)(name * 2 + rd16(gfx_work_7));
            name = (u16)(name - rd16(gfx_work_11));
            name += 0x15C4;
#endif
            move_up(text_letters, AT(0xCC, name), NAME);
            wr8(text_letters + NAME, 0);
            BattleGfxSplitMarks();
        }
    }
    inc8(gfx_work_5);
#if !JP
    BattleGfxBlankTechLeft();
#endif
    put_letters(list_window_map + VER(76, 70), text_letters, NAME);
    put_letters(list_window_map + VER(12, 6), text_marks, NAME);
#if !JP
    BattleGfxBlankTechRight();
#endif
    return 0;
}

#if !JP
/*
 * @routine C1:0BB5 BattleGfxTechNothing
 * WHAT IT DOES: Nothing. No code is known to come here.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxTechNothing(void)
{
}

/*
 * @routine C1:0BB6 BattleGfxBuildTechHeading
 * WHAT IT DOES: Puts a heading, or a whole blank line, into the buffer of the tech list.
 * HOW: Blanks at the left first, then 18 letters over the line's whole width.
 * WAITS: no.
 * Entry: the letters, the place in the buffer and the line's number have places of their own.
 * Exit: nothing.
 */
void BattleGfxBuildTechHeading(void)
{
    inc8(gfx_work_5);
    BattleGfxBlankTechLeft();
    put_letters(list_window_map + 70, text_letters, WIDE_BLANKS);
}

/* Blanks in one row of a line. */
static void put_blanks(u32 to, u16 count)
{
    u16 at = rd16(gfx_work_2);
    u16 i;

    for (i = 0; i != count; i++) {
        wr8(to + at, BLANK);
        at++;
        wr8(to + at, GREY);
        at++;
    }
}

/*
 * @routine C1:0BD3 BattleGfxBlankTechLeft
 * WHAT IT DOES: Puts three blanks at the left of both rows of a tech line.
 * HOW: The letters' row first, then the marks'.
 * WAITS: no.
 * Entry: the place in the buffer has a place of its own. Exit: nothing.
 */
void BattleGfxBlankTechLeft(void)
{
    put_blanks(list_window_map + 70, 3);
    put_blanks(list_window_map + 6, 3);
}

/*
 * @routine C1:0C00 BattleGfxBlankTechRight
 * WHAT IT DOES: Puts four blanks at the right of both rows of a tech line.
 * HOW: The letters' row first, then the marks'.
 * WAITS: no.
 * Entry: the place in the buffer has a place of its own. Exit: nothing.
 */
void BattleGfxBlankTechRight(void)
{
    put_blanks(list_window_map + 98, 4);
    put_blanks(list_window_map + 34, 4);
}
#endif

/*
 * @routine C1:0EBA BattleGfxClearTechHand
 * WHAT IT DOES: Takes the pointing hand off all lines of the tech window.
 * HOW: Two blanks in each of six rows; in the Japanese version, with two techs a line, for the
 * right half too.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxClearTechHand(void)
{
    u16 half, row;

    for (half = 0; half != VER(1, 2); half++) {
        for (row = 0; row != 6 * ROW; row += ROW) {
            wr8(shown_list_map + 2 + half * 0x14 + row, BLANK);
            wr8(shown_list_map + 4 + half * 0x14 + row, BLANK);
        }
    }
}

/* Does a member lack the magic points? A cost with its top bit set is none. `costs` is the tech's
   record and `points` where his own were put. */
static bool lacks_points(u32 cost, u32 points)
{
    u8 needed, low, high;

    if (rd8(cost) & 0x80) {
        return false;
    }
    low = rd8(points);
    needed = rd8(cost);
    high = rd8(points + 1);
    return W(high, low) < needed;
}

/* Can the active member use the tech whose record was found? Those who help must have an open
   window and be fit to act, he himself must be, and one tech needs a certain thing worn. */
static bool can_use_tech(u16 *a)
{
    enum { ACTIVE_NEEDS_ITEM = 0x74, THE_ITEM = 0x42, NOBODY = 0xF0 };
    u16 tech = rd16(gfx_work_5);
    u8 helpers;

    if (lacks_points(battle_tech_records + 3 + tech, members_magic_points)
        || lacks_points(battle_tech_records + 5 + tech, members_magic_points + 2)
        || lacks_points(battle_tech_records + 6 + tech, members_magic_points + 4)) {
        return false;
    }
    helpers = rd8(battle_tech_records + 4 + tech);
    wr8(gfx_work_1 + 1, helpers);
    if (helpers != 0xFF) {
        struct r_a16_z helper;

        wr8(gfx_work_1, helpers & 0x0F);
        helper = BattleGfxIsHelperReady(*a);
        *a = helper.a;
        if (!helper.z) {
            return false;
        }
        helpers = rd8(gfx_work_1 + 1) & 0xF0;
        if (helpers != NOBODY) {
            wr8(gfx_work_1, BattleGfxOver16(helpers).a);
            helper = BattleGfxIsHelperReady(*a);
            *a = helper.a;
            if (!helper.z) {
                return false;
            }
        }
    }
    if (rd8(member_techs_locked + W(HI(*a), rd8(active_menu_member))) != 0) {
        return false;
    }
    if (rd8(battle_tech_records + rd16(gfx_work_5)) == ACTIVE_NEEDS_ITEM) {
        return rd8(party_equipment + rd16(frog_equipment_offset)) == THE_ITEM;
    }
    return true;
}

/*
 * @routine C1:0EE1 BattleGfxCheckTechs
 * WHAT IT DOES: Finds out which techs on the visible lines can be used now, and colours them:
 * white if so, grey if not.
 * HOW: For each line in view the tech's record is looked up. All who take part must have enough
 * magic points, the helpers must be ready to choose and nobody held back. The answer also goes to
 * the top bit of a flag byte in the record, which is looked at when the tech is picked. The
 * headings are grey while too few members are ready for such techs. In the end the list is noted
 * as checked. The US version has three lines, the Japanese six techs.
 * WAITS: no.
 * Entry: the high byte of A. Exit: the high byte of A.
 */
u16 BattleGfxCheckTechs(u16 a)
{
    enum { IN_VIEW = VER(3, 6), CELLS = VER(18, 8), CANNOT_USE = 0x80 };
    u16 member, i, line;
    u8 first;

    i = W(HI(a), rd8(active_menu_member) << 1);
    wr8(byte_product, rd8(tech_record_starts + i));
    wr8(byte_product + 1, rd8(tech_record_starts + 1 + i));
    member = W(HI(a), rd8(active_menu_member));
    wr8(gfx_work_4, rd8(tech_list_starts + member));
    first = rd8(tech_list_tops + member);
#if JP
    first = (u8)(first << 1);
#endif
    first = (u8)(first + rd8(gfx_work_4));
    wr16(gfx_work_4, W(HI(a), first));
    wr8(members_magic_points, rd8(fighter_mp));
    wr8(members_magic_points + 1, rd8(fighter_mp + 1));
    wr8(members_magic_points + 2, rd8(second_member_mp));
    wr8(members_magic_points + 3, rd8(second_member_mp + 1));
    wr8(members_magic_points + 4, rd8(third_member_mp));
    wr8(members_magic_points + 5, rd8(third_member_mp + 1));

    a = 0;
    wr16(gfx_work_2, 0);
    do {
        u8 number, colour;

        i = W(HI(a), rd8(gfx_work_2) << 1);
        wr8(gfx_work_3, rd8(tech_line_cells + i));
        wr8(gfx_work_3 + 1, rd8(tech_line_cells + 1 + i));
        wr8(gfx_work_9, WHITE);
        line = rd16(gfx_work_4);
        if ((rd8(tech_lists + line) & 0xF0) == 0xF0) {
            number = rd8(tech_lists + line);
            if ((number == DOUBLE_HEADING && rd8(open_window_count) < 2)
                || (number == TRIPLE_HEADING && rd8(open_window_count) < 3)) {
                wr8(gfx_work_9, GREY);
            }
        } else {
            u16 which = W(HI(a), rd8(tech_list_places + line));
            u16 sum = rd8(tech_record_offsets + which);
            u16 record;
            bool usable;

            sum = (u16)(sum + rd8(byte_product));
            wr8(gfx_work_5, LO(sum));
            wr8(gfx_work_5 + 1, (u8)(rd8(byte_product + 1) + HI(sum)));
            usable = can_use_tech(&a);
            record = rd16(gfx_work_5);
            if (usable) {
                clear8(battle_tech_records + 2 + record, CANNOT_USE);
                wr8(gfx_work_9, WHITE);
            } else {
                set8(battle_tech_records + 2 + record, CANNOT_USE);
                wr8(gfx_work_9, GREY);
            }
        }

        line = rd16(gfx_work_3);
        colour = rd8(gfx_work_9);
        for (i = 0; i != CELLS; i++) {
            wr8(shown_list_map + 1 + line + i * 2, colour);
        }
        line = rd16(gfx_work_3);
        for (i = 0; i != CELLS; i++) {
            wr8(shown_list_map + 65 + line + i * 2, colour);
        }
        inc8(gfx_work_4);
        inc8(gfx_work_2);
    } while (rd8(gfx_work_2) != IN_VIEW);
    wr8(techs_checked, 1);
    BattleGfxTechDone();
    return a;
}

/*
 * @routine C1:103D BattleGfxTechDone
 * WHAT IT DOES: Nothing: the return that the drawing of the menus shares.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxTechDone(void)
{
}

/*
 * @routine C1:103E BattleGfxIsHelperReady
 * WHAT IT DOES: Tells whether a member can take part in a combined tech now.
 * HOW: The member's window must be open, and he must not be held back.
 * WAITS: no.
 * Entry: the high byte of A; the member has a place of its own. Exit: true if he is ready, and
 * then 0; else the high byte as it came.
 */
struct r_a16_z BattleGfxIsHelperReady(u16 a)
{
    u8 window = rd8(command_window_members + W(HI(a), rd8(gfx_work_1)));

    if (window & 0x80) {
        return (struct r_a16_z){ a, false };
    }
    if (rd8(member_techs_locked + W(HI(a), window)) != 0) {
        return (struct r_a16_z){ a, false };
    }
    return (struct r_a16_z){ 0, true };
}
